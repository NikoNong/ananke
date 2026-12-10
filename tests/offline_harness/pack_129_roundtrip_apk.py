#!/usr/bin/env python3
"""工单 02 N1 Step 2：原样往返 12.9 文件打包 + 16KB 对齐 + 签名 + 解包校验脚本。

流程：
1. 以原版 vendor/stock/ttzl12.9_stock.apk 为基底，不做任何业务内容修改；
2. 将 N1 Step 1 产出的 46 个原样往返 EW6GRD1 文件写回对应 assets/* 路径；
3. 按原版 ANANKE/12.9 守卫机制绑定 libew6guard.so、unit_while.bin 与 runtime.gidx；
4. 经 zipalign -P 16 -f 4 与 apksigner sign 签名，并通过 apksigner verify 与 zipalign -c 验收；
5. 输出签名 APK 的 sha256sum，再从签名 APK 解出全部 46 个 assets/* 文件（及 3 个 so/*）
   验签解封并逐个比对 MD5，确认与解出前及引擎基线包 100% 一致。
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZIP_STORED, ZipFile, ZipInfo

from cryptography.hazmat.primitives import padding as sym_padding
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey, Ed25519PublicKey
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va

BUILD_TOOLS = Path(os.environ.get("ANDROID_HOME", "/opt/android-sdk")) / "build-tools" / "35.0.0"
ZIPALIGN = BUILD_TOOLS / "zipalign"
APKSIGNER = BUILD_TOOLS / "apksigner"

SLOT_MARKER = b"PUF82_DEVICE_INDEX_PUBLIC_KEY___"
ORIGINAL_CERT_HEX = "6bd00cb101c71c0287a64652dc8e1f53f0074e0c570368ea928060ac47cd9ab0"
ENVELOPE_SHA = "b2ae7b09de1f44aefa1a6ef48bcb709326d3e8fefceba70654627d8bd42a8433"

GUARD_PATH = "lib/arm64-v8a/libew6guard.so"
RECORD_PATH = "assets/unit_while.bin"
INDEX_PATH = "assets/ew6guard/runtime.gidx"


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        while True:
            b = f.read(1024 * 1024)
            if not b:
                break
            h.update(b)
    return h.hexdigest()


def md5_hex(data: bytes) -> str:
    return hashlib.md5(data).hexdigest()


def blake2b256(data: bytes) -> bytes:
    return hashlib.blake2b(data, digest_size=32).digest()


def require_ks_pass_env() -> None:
    if not os.environ.get("ANANKE_KS_PASS"):
        raise SystemExit("ERROR: Environment variable ANANKE_KS_PASS is required for keystore access.")


def extract_cert_der_from_keystore(ks_path: Path, alias: str) -> tuple[bytes, bytes]:
    """用 keytool (-storepass:env ANANKE_KS_PASS) 提取证书 DER（用于派生本地 runtime.gidx 绑定标识）。"""
    require_ks_pass_env()
    cert_der = subprocess.check_output([
        "keytool", "-exportcert",
        "-keystore", str(ks_path),
        "-alias", alias,
        "-storepass:env", "ANANKE_KS_PASS",
    ], stderr=subprocess.DEVNULL)
    # Derive deterministic local Ed25519 seed for runtime.gidx (matches AnankeCertBinder structure)
    seed = hashlib.sha256(b"PUF82 local index signing v1\x00" + cert_der).digest()
    return cert_der, seed


def build_unit_while_bin(envelope_recipe: bytes, cert_der: bytes) -> bytes:
    if len(envelope_recipe) != 184:
        raise ValueError(f"Unexpected certificate-envelope.bin size: {len(envelope_recipe)}")
    original = envelope_recipe[:136]
    material = envelope_recipe[136:184]
    aes_key, aes_iv = material[:32], material[32:48]
    if hashlib.sha256(original).hexdigest() != ENVELOPE_SHA:
        raise ValueError("Stock envelope SHA-256 mismatch")

    dec = Cipher(algorithms.AES(aes_key), modes.CBC(aes_iv)).decryptor()
    padded = dec.update(original[56:136]) + dec.finalize()
    unpadder = sym_padding.PKCS7(128).unpadder()
    old_hex = (unpadder.update(padded) + unpadder.finalize()).decode("ascii")
    if old_hex != ORIGINAL_CERT_HEX:
        raise ValueError(f"Unexpected stock cert hex in envelope: {old_hex}")

    new_hex = hashlib.sha256(cert_der).hexdigest().encode("ascii")
    padder = sym_padding.PKCS7(128).padder()
    enc = Cipher(algorithms.AES(aes_key), modes.CBC(aes_iv)).encryptor()
    encrypted = enc.update(padder.update(new_hex) + padder.finalize()) + enc.finalize()
    out = original[:56] + encrypted
    if len(out) != 136:
        raise ValueError(f"Bound unit_while.bin length mismatch: {len(out)}")
    return out


def update_runtime_gidx(
    stock_gidx: bytes,
    guard_template: bytes,
    envelope_recipe: bytes,
    cert_der: bytes,
    local_ed_seed: bytes,
    overrides: dict[str, bytes],
) -> tuple[bytes, bytes, bytes]:
    if stock_gidx[:8] != b"EW6GIDX1":
        raise ValueError("Invalid stock runtime.gidx magic")
    header = bytearray(stock_gidx[:56])
    count = struct.unpack_from("<I", stock_gidx, 12)[0]
    payload_len = struct.unpack_from("<Q", stock_gidx, 40)[0]
    if payload_len != len(stock_gidx) - 112:
        raise ValueError("Stock runtime.gidx payload length mismatch")

    rows: dict[str, bytes] = {}
    at = 56
    limit = len(stock_gidx) - 64
    for _ in range(count):
        plen = struct.unpack_from("<H", stock_gidx, at)[0]
        end = at + 44 + plen
        path = stock_gidx[at + 44 : end].decode("utf-8")
        rows[path] = stock_gidx[at:end]
        at = end
    if at != limit:
        raise ValueError("Stock runtime.gidx parse did not terminate cleanly")

    def record(path: str, data: bytes) -> None:
        if path == INDEX_PATH:
            return
        utf = path.encode("utf-8")
        is_sealed = data.startswith(b"EW6GRD1\x00")
        prev = rows.get(path)
        if prev is not None:
            flags = struct.unpack_from("<H", prev, 2)[0]
        else:
            flags = (3 if is_sealed else 2) if path.startswith("assets/") else 4
        if path.startswith("assets/"):
            flags = (flags & ~1) | (1 if is_sealed else 0)
        rows[path] = struct.pack("<HHQ", len(utf), flags, len(data)) + blake2b256(data) + utf

    for p, data in overrides.items():
        record(p, data)

    local_signer = Ed25519PrivateKey.from_private_bytes(local_ed_seed)
    local_pub = local_signer.public_key().public_bytes(Encoding.Raw, PublicFormat.Raw)

    slot_pos = guard_template.find(SLOT_MARKER)
    if slot_pos < 0:
        raise ValueError("PUF82 key slot missing in guard template")
    bound_guard = guard_template[:slot_pos] + local_pub + guard_template[slot_pos + 32 :]
    bound_record = build_unit_while_bin(envelope_recipe, cert_der)

    record(GUARD_PATH, bound_guard)
    record(RECORD_PATH, bound_record)

    sorted_paths = sorted(rows.keys(), key=lambda s: s.encode("utf-8"))
    body = bytearray(header)
    for p in sorted_paths:
        body.extend(rows[p])
    total_len = len(body) + 64
    struct.pack_into("<I", body, 12, len(rows))
    struct.pack_into("<Q", body, 40, total_len - 112)
    sig = local_signer.sign(bytes(body))
    local_signer.public_key().verify(sig, bytes(body))
    return bound_guard, bound_record, bytes(body) + sig


def parse_md5sums(path: Path) -> list[tuple[str, str]]:
    rows = []
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line:
            continue
        digest, rel = line.split(None, 1)
        rows.append((digest.lower(), rel.strip()))
    return rows


HOUSES_APK_PATH = "assets/ew7_visuals/towns/houses.png"
EW_SO_APK_PATH = "lib/arm64-v8a/libeuropean-war-6w.so"
PATCH02_UV_FILE_OFF = 0x0191D4EC
PATCH02_UV_1024_LE = b"\x08\x50\xa7\x52"  # mov w8, #0x3a800000 (1/1024)
PATCH02_UV_2048_LE = b"\x08\x40\xa7\x52"  # mov w8, #0x3a000000 (1/2048)


def enforce_patch02_houses_2048_pairing(ew_so_bytes: bytes, houses_png_bytes: bytes) -> tuple[int, int]:
    """AG09 N1.4.2 hard pairing gate:
    Patch 02 changes the shared UV scale constant at vaddr 0x01e9d4ec (file_off 0x0191d4ec) from
    1/1024 (0x3a800000) to 1/2048 (0x3a000000), affecting ALL TownVisual style entries (including stock 1..5).
    Therefore:
      - If ew_so_bytes has Patch 02 UV (1/2048), houses.png MUST be a 2048x2048 PNG;
      - If ew_so_bytes has stock UV (1/1024), houses.png MUST be a 1024x1024 PNG.
    """
    if len(ew_so_bytes) < PATCH02_UV_FILE_OFF + 4:
        raise ValueError("libeuropean-war-6w.so truncated before 0x0191d4ec")
    if houses_png_bytes[:8] != b"\x89PNG\r\n\x1a\n" or houses_png_bytes[12:16] != b"IHDR":
        raise ValueError("assets/ew7_visuals/towns/houses.png is not a valid PNG with IHDR")
    width, height = struct.unpack(">II", houses_png_bytes[16:24])
    uv_insn = ew_so_bytes[PATCH02_UV_FILE_OFF : PATCH02_UV_FILE_OFF + 4]
    if uv_insn == PATCH02_UV_2048_LE:
        if (width, height) != (2048, 2048):
            raise ValueError(
                f"FATAL [AG09 N1.4.2]: Patch-02 libeuropean-war-6w.so (UV=1/2048 at file_off 0x0191d4ec) "
                f"MUST NOT be packaged with {width}x{height} houses.png (expected 2048x2048)!"
            )
    elif uv_insn == PATCH02_UV_1024_LE:
        if (width, height) != (1024, 1024):
            raise ValueError(
                f"FATAL [AG09 N1.4.2]: Stock-UV libeuropean-war-6w.so (UV=1/1024 at file_off 0x0191d4ec) "
                f"MUST NOT be packaged with {width}x{height} houses.png (expected 1024x1024)!"
            )
    else:
        raise ValueError(f"Unexpected instruction {uv_insn.hex()} at file_off 0x0191d4ec")
    return width, height


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stock", type=Path, default=ROOT / "vendor/stock/ttzl12.9_stock.apk")
    ap.add_argument("--baseline", type=Path, default=ROOT / "vendor/engine_baseline_12.9")
    ap.add_argument("--sealed-dir", type=Path, default=ROOT / "build/n1_roundtrip_129/sealed_assets")
    ap.add_argument("--guard-template", type=Path, default=ROOT / "build/toolchain/guard/original-guard-template.bin")
    ap.add_argument("--cert-envelope", type=Path, default=ROOT / "build/toolchain/guard/certificate-envelope.bin")
    ap.add_argument("--keystore", type=Path, default=ROOT / "build/keystore/ananke-dev.jks")
    ap.add_argument("--ks-alias", default="ananke_dev")
    ap.add_argument("--out-apk", type=Path, default=ROOT / "build/n1_roundtrip_129/ttzl12.9_roundtrip_signed.apk")
    args = ap.parse_args()

    md5_rows = parse_md5sums(args.baseline / "MD5SUMS.txt")
    asset_rows = [(h, r) for h, r in md5_rows if r.startswith("assets/")]
    so_rows = [(h, r) for h, r in md5_rows if r.startswith("so/")]

    overrides: dict[str, bytes] = {}
    for _, rel in asset_rows:
        p = args.sealed_dir / rel
        if not p.is_file():
            raise FileNotFoundError(f"Missing Step 1 round-tripped asset: {p}")
        overrides[rel] = p.read_bytes()

    require_ks_pass_env()
    cert_der, local_ed_seed = extract_cert_der_from_keystore(args.keystore, args.ks_alias)

    print("=== N1 Step 2: Purgatory 12.9 Unmodified Round-Trip APK Build & Verify ===")
    print(f"Stock APK      : {args.stock}")
    print(f"Roundtrip files: {len(overrides)} assets/*")
    print(f"Output APK     : {args.out_apk}")

    with ZipFile(args.stock) as sz:
        stock_gidx = sz.read(INDEX_PATH)
        stock_guard = sz.read(GUARD_PATH)
        eff_ew_so = overrides.get(EW_SO_APK_PATH) or sz.read(EW_SO_APK_PATH)
        eff_houses = overrides.get(HOUSES_APK_PATH) or sz.read(HOUSES_APK_PATH)
        enforce_patch02_houses_2048_pairing(eff_ew_so, eff_houses)
        chacha_key = elf_va(stock_guard, 0x12A0, 16) + elf_va(stock_guard, 0x1310, 16)

    guard_tmpl = args.guard_template.read_bytes()
    issuer_pub = Ed25519PublicKey.from_public_bytes(guard_tmpl[0x91030:0x91050])
    bound_guard, bound_record, bound_gidx = update_runtime_gidx(
        stock_gidx, guard_tmpl, args.cert_envelope.read_bytes(), cert_der, local_ed_seed, overrides
    )
    overrides[GUARD_PATH] = bound_guard
    overrides[RECORD_PATH] = bound_record
    overrides[INDEX_PATH] = bound_gidx

    args.out_apk.parent.mkdir(parents=True, exist_ok=True)
    unaligned_apk = args.out_apk.with_suffix(".unaligned.apk")
    aligned_apk = args.out_apk.with_suffix(".aligned.apk")
    for p in (unaligned_apk, aligned_apk, args.out_apk):
        if p.exists():
            p.unlink()

    # Pure ZIP32 raw-passthrough writer (supports up to 4 GiB unsigned 32-bit offsets without ZIP64,
    # avoiding Python zipfile's 2 GiB ZIP64_LIMIT that breaks Android zipalign, and avoiding re-deflating 2.5 GB)
    copied = 0
    replaced = 0
    skipped_meta = 0
    central_records: list[bytes] = []

    def dos_date_time(dt: tuple[int, int, int, int, int, int]) -> tuple[int, int]:
        y, mo, d, h, mi, s = dt
        dos_date = ((max(1980, y) - 1980) << 9) | (mo << 5) | d
        dos_time = (h << 11) | (mi << 5) | (s // 2)
        return dos_time, dos_date

    with ZipFile(args.stock, "r") as zin, args.stock.open("rb") as raw_in, unaligned_apk.open("wb") as raw_out:
        written: set[str] = set()

        def emit_entry(name: str, method: int, crc: int, comp_bytes: bytes | None,
                       uncomp_size: int, comp_size: int, dos_t: int, dos_d: int,
                       src_data_off: int | None = None) -> None:
            name_b = name.encode("utf-8")
            flag = 0x0800  # UTF-8 filename flag, NO data descriptor (flag bit 3 = 0)
            local_off = raw_out.tell()
            # Pre-align STORED entries (.so -> 16 KiB, others -> 4 bytes)
            extra = b""
            if method == ZIP_STORED:
                align = 16384 if name.endswith(".so") else 4
                data_pos = local_off + 30 + len(name_b)
                rem = data_pos % align
                if rem != 0:
                    pad_len = align - rem
                    extra = b"\x00" * pad_len
            lh = struct.pack(
                "<IHHHHHIIIHH",
                0x04034B50, 20, flag, method, dos_t, dos_d, crc & 0xFFFFFFFF,
                comp_size, uncomp_size, len(name_b), len(extra),
            )
            raw_out.write(lh)
            raw_out.write(name_b)
            if extra:
                raw_out.write(extra)
            if comp_bytes is not None:
                raw_out.write(comp_bytes)
            else:
                assert src_data_off is not None
                raw_in.seek(src_data_off)
                left = comp_size
                while left > 0:
                    chunk = raw_in.read(min(1024 * 1024, left))
                    if not chunk:
                        raise EOFError(f"Unexpected EOF reading {name}")
                    raw_out.write(chunk)
                    left -= len(chunk)
            cd = struct.pack(
                "<IHHHHHHIIIHHHHHII",
                0x02014B50, 20, 20, flag, method, dos_t, dos_d, crc & 0xFFFFFFFF,
                comp_size, uncomp_size, len(name_b), 0, 0, 0, 0, 0, local_off,
            ) + name_b
            central_records.append(cd)

        import zlib
        for info in zin.infolist():
            name = info.filename
            if name.startswith("META-INF/") and (
                name.endswith((".SF", ".RSA", ".DSA", ".EC")) or name == "META-INF/MANIFEST.MF"
            ):
                skipped_meta += 1
                continue
            dos_t, dos_d = dos_date_time(info.date_time)
            if name in overrides:
                data = overrides[name]
                crc = zlib.crc32(data) & 0xFFFFFFFF
                if name.endswith(".so") or name == "resources.arsc" or info.compress_type == ZIP_STORED:
                    method = ZIP_STORED
                    payload = data
                else:
                    method = ZIP_DEFLATED
                    co = zlib.compressobj(level=6, method=zlib.DEFLATED, wbits=-zlib.MAX_WBITS)
                    payload = co.compress(data) + co.flush()
                emit_entry(name, method, crc, payload, len(data), len(payload), dos_t, dos_d)
                written.add(name)
                replaced += 1
            else:
                # Read source local header to find exact start of raw compressed bytes
                raw_in.seek(info.header_offset)
                lh_raw = raw_in.read(30)
                sig, _, _, _, _, _, _, _, _, nlen, elen = struct.unpack("<IHHHHHIIIHH", lh_raw)
                if sig != 0x04034B50:
                    raise ValueError(f"Bad local header signature for {name}")
                src_data_off = info.header_offset + 30 + nlen + elen
                emit_entry(
                    name, info.compress_type, info.CRC, None,
                    info.file_size, info.compress_size, dos_t, dos_d, src_data_off=src_data_off,
                )
                written.add(name)
                copied += 1

        for name, data in overrides.items():
            if name not in written:
                crc = zlib.crc32(data) & 0xFFFFFFFF
                dos_t, dos_d = dos_date_time((2026, 12, 9, 0, 0, 0))
                if name.endswith(".so"):
                    method, payload = ZIP_STORED, data
                else:
                    method = ZIP_DEFLATED
                    co = zlib.compressobj(level=6, method=zlib.DEFLATED, wbits=-zlib.MAX_WBITS)
                    payload = co.compress(data) + co.flush()
                emit_entry(name, method, crc, payload, len(data), len(payload), dos_t, dos_d)
                replaced += 1

        cd_offset = raw_out.tell()
        for rec in central_records:
            raw_out.write(rec)
        cd_size = raw_out.tell() - cd_offset
        if cd_offset >= 0xFFFFFFFF or len(central_records) >= 0xFFFF:
            raise ValueError(f"ZIP32 overflow: cd_offset={cd_offset}, entries={len(central_records)}")
        eocd = struct.pack(
            "<IHHHHIIH",
            0x06054B50, 0, 0, len(central_records), len(central_records), cd_size, cd_offset, 0,
        )
        raw_out.write(eocd)

    print(f"Repack complete: copied={copied}, replaced={replaced}, stripped_old_meta={skipped_meta}")

    # zipalign 16KB page alignment for native libs
    subprocess.check_call([str(ZIPALIGN), "-P", "16", "-f", "4", str(unaligned_apk), str(aligned_apk)])
    unaligned_apk.unlink()

    # apksigner sign
    subprocess.check_call([
        str(APKSIGNER), "sign",
        "--min-sdk-version", "26",
        "--ks", str(args.keystore),
        "--ks-key-alias", args.ks_alias,
        "--ks-pass", "env:ANANKE_KS_PASS",
        "--key-pass", "env:ANANKE_KS_PASS",
        "--out", str(args.out_apk),
        str(aligned_apk),
    ])
    aligned_apk.unlink()

    # Verify zipalign & apksigner
    subprocess.check_call([str(ZIPALIGN), "-c", "-P", "16", "4", str(args.out_apk)], stdout=subprocess.DEVNULL)
    verify_out = subprocess.check_output(
        [str(APKSIGNER), "verify", "--verbose", "--print-certs", str(args.out_apk)], text=True
    )
    apk_sha = sha256_file(args.out_apk)
    apk_size = args.out_apk.stat().st_size

    print(f"zipalign -c -P 16 4 : OK")
    print(f"Signed APK size     : {apk_size} bytes")
    print(f"Signed APK sha256sum: {apk_sha}")
    print("--- apksigner verify --verbose --print-certs ---")
    print(verify_out.strip())
    print("--- Post-pack extraction & EW6GRD1 unseal MD5 verification ---")

    ok_assets = 0
    fail_assets = 0
    ok_so = 0
    fail_so = 0
    with ZipFile(args.out_apk, "r") as zf:
        # Verify runtime.gidx signature using embedded libew6guard.so device pubkey
        g_bytes = zf.read(GUARD_PATH)
        slot_pos = guard_tmpl.find(SLOT_MARKER)
        dev_pub = Ed25519PublicKey.from_public_bytes(g_bytes[slot_pos : slot_pos + 32])
        gidx_bytes = zf.read(INDEX_PATH)
        dev_pub.verify(gidx_bytes[-64:], gidx_bytes[:-64])
        print(f"runtime.gidx Ed25519 verify: OK ({len(gidx_bytes)} bytes, entries={struct.unpack_from('<I', gidx_bytes, 12)[0]})")

        print(f"{'STATUS':<8} {'MD5(baseline)':<34} {'MD5(from_signed_apk)':<34} {'PLAIN_B':>8}  PATH")
        for expected_md5, rel in asset_rows:
            rel_after = rel[len("assets/"):]
            pkt = zf.read(rel)
            plain = decrypt_ew6grd1(pkt, rel_after, chacha_key, issuer_pub)
            actual_md5 = md5_hex(plain)
            ok = (actual_md5 == expected_md5)
            if ok:
                ok_assets += 1
            else:
                fail_assets += 1
            print(f"{'OK' if ok else 'FAIL':<8} {expected_md5:<34} {actual_md5:<34} {len(plain):>8}  {rel}")

        for expected_md5, rel in so_rows:
            apk_so = "lib/arm64-v8a/" + rel[len("so/"):]
            so_bytes = zf.read(apk_so)
            actual_md5 = md5_hex(so_bytes)
            ok = (actual_md5 == expected_md5)
            if ok:
                ok_so += 1
            else:
                fail_so += 1
            print(f"{'OK(SO)' if ok else 'FAIL(SO)':<8} {expected_md5:<34} {actual_md5:<34} {len(so_bytes):>8}  {rel}")

    print("")
    print(f"SUMMARY: signed_apk_assets={ok_assets}/{ok_assets + fail_assets} OK, signed_apk_so={ok_so}/{ok_so + fail_so} OK")
    return 0 if (fail_assets == 0 and fail_so == 0) else 1


if __name__ == "__main__":
    raise SystemExit(main())
