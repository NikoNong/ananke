#!/usr/bin/env python3
"""工单 02 N1 Step 1：12.9 原版资产 EW6GRD1 原样往返校验脚本（只读，不改任何基线或工程文件）。

流程：
1. 读取引擎基线包 vendor/engine_baseline_12.9/MD5SUMS.txt 全部条目；
2. 对其中 46 个 assets/* 文件，从 vendor/stock/ttzl12.9_stock.apk 提取原始 EW6GRD1 包，
   用 12.9 libew6guard.so 密钥 + 公钥解封验签 -> 得到明文；
3. 将明文用 12.9 ChaCha20 密钥 + ANANKE/Crownless 发行私钥（仅内存加载，绝不落盘或打印）
   重新封装为 EW6GRD1；
4. 立刻将重封后的 EW6GRD1 解封验签，逐文件比对：
   - 12.9 原包解封明文 MD5
   - 重封后再解封明文 MD5
   - 基线包明文文件 MD5 与 MD5SUMS.txt 登记值
   要求 46/46 全部一致，同时核对 3 个 so/* 与 12.9 原包一致。
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey, Ed25519PublicKey
from cryptography.hazmat.primitives.ciphers.aead import ChaCha20Poly1305
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va, hchacha

EW6GRD1_HEADER_CONST = bytes.fromhex("65d00d55de27a719dd49e788d4c9f2db1e25cbe1d1242155")


def md5_hex(data: bytes) -> str:
    return hashlib.md5(data).hexdigest()


def load_issuer_signer_in_memory(legacy_zip: Path, guard_template: Path) -> Ed25519PrivateKey:
    """严格仅在内存读取 32 字节发行私钥并核对 guard 模板公钥，绝不打印或写盘。"""
    with ZipFile(legacy_zip) as zf:
        proj = json.loads(zf.read("PROJECT.json"))
        seed = None
        for item in proj["files"]:
            if item.get("restorePath", "").endswith("resource_ed25519.seed"):
                seed = zf.read("objects/" + item["sha256"])
                break
        if not seed or len(seed) != 32:
            raise RuntimeError("Missing valid 32-byte issuer seed inside legacy archive")
    signer = Ed25519PrivateKey.from_private_bytes(seed)
    del seed
    pub_raw = signer.public_key().public_bytes(Encoding.Raw, PublicFormat.Raw)
    tmpl = guard_template.read_bytes()
    if pub_raw != tmpl[0x91030:0x91050]:
        raise ValueError("Issuer public key does not match original-guard-template.bin[0x91030:0x91050]")
    return signer


def seal_ew6grd1(plain: bytes, rel_after_assets: str, chacha_key: bytes, signer: Ed25519PrivateKey) -> bytes:
    nonce = os.urandom(24)
    path_digest = hashlib.blake2b(rel_after_assets.encode("utf-8"), digest_size=32).digest()
    header_112 = (
        b"EW6GRD1\x00"
        + struct.pack("<HHIQQ", 1, 128, 0, len(plain), len(plain))
        + EW6GRD1_HEADER_CONST
        + nonce
        + path_digest
    )
    assert len(header_112) == 112
    subkey = hchacha(chacha_key, nonce[:16])
    ct_and_tag = ChaCha20Poly1305(subkey).encrypt(b"\x00" * 4 + nonce[16:], plain, header_112)
    ciphertext, tag16 = ct_and_tag[:-16], ct_and_tag[-16:]
    body = header_112 + tag16 + ciphertext
    sig = signer.sign(body)
    return body + sig


def parse_md5sums(path: Path) -> list[tuple[str, str]]:
    rows = []
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line:
            continue
        digest, rel = line.split(None, 1)
        rows.append((digest.lower(), rel.strip()))
    return rows


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stock", type=Path, default=ROOT / "vendor/stock/ttzl12.9_stock.apk")
    ap.add_argument("--baseline", type=Path, default=ROOT / "vendor/engine_baseline_12.9")
    ap.add_argument("--legacy-zip", type=Path, default=ROOT / "vendor/legacy/Crownless-2.9.37-Source.zip")
    ap.add_argument("--guard-template", type=Path, default=ROOT / "build/toolchain/guard/original-guard-template.bin")
    ap.add_argument("--out-sealed", type=Path, default=ROOT / "build/n1_roundtrip_129/sealed_assets")
    args = ap.parse_args()

    md5_rows = parse_md5sums(args.baseline / "MD5SUMS.txt")
    signer = load_issuer_signer_in_memory(args.legacy_zip, args.guard_template)
    issuer_pub = signer.public_key()

    args.out_sealed.mkdir(parents=True, exist_ok=True)

    asset_ok = 0
    asset_fail = 0
    so_ok = 0
    so_fail = 0
    doc_skipped = 0

    print("=== N1 Step 1: Purgatory 12.9 EW6GRD1 Unmodified Round-Trip Verification ===")
    print(f"Stock APK   : {args.stock}")
    print(f"Baseline Dir: {args.baseline}")
    print(f"Total MD5SUMS.txt entries: {len(md5_rows)}")

    with ZipFile(args.stock) as zf:
        guard = zf.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        stock_pub = Ed25519PublicKey.from_public_bytes(elf_va(guard, 0x13B0, 32))
        print(f"12.9 libew6guard.so size={len(guard)}, sha256={hashlib.sha256(guard).hexdigest()}")
        print("")
        print(f"{'STATUS':<8} {'MD5(baseline)':<34} {'MD5(stock_unseal)':<34} {'MD5(roundtrip)':<34} {'PLAIN_B':>8} {'SEALED_B':>8}  PATH")

        for expected_md5, rel in md5_rows:
            base_file = args.baseline / rel
            base_md5 = md5_hex(base_file.read_bytes())
            if base_md5 != expected_md5:
                raise RuntimeError(f"Baseline file mismatch against MD5SUMS.txt: {rel}")

            if rel.startswith("assets/"):
                rel_after = rel[len("assets/"):]
                raw_pkt = zf.read(rel)
                if not raw_pkt.startswith(b"EW6GRD1\x00"):
                    raise RuntimeError(f"Expected EW6GRD1 packet in 12.9 APK: {rel}")
                plain_stock = decrypt_ew6grd1(raw_pkt, rel_after, chacha_key, stock_pub)
                resealed_pkt = seal_ew6grd1(plain_stock, rel_after, chacha_key, signer)
                plain_rt = decrypt_ew6grd1(resealed_pkt, rel_after, chacha_key, issuer_pub)

                m_stock = md5_hex(plain_stock)
                m_rt = md5_hex(plain_rt)
                ok = (m_stock == expected_md5) and (m_rt == expected_md5)
                if ok:
                    asset_ok += 1
                    dst = args.out_sealed / rel
                    dst.parent.mkdir(parents=True, exist_ok=True)
                    dst.write_bytes(resealed_pkt)
                else:
                    asset_fail += 1
                print(f"{'OK' if ok else 'FAIL':<8} {expected_md5:<34} {m_stock:<34} {m_rt:<34} {len(plain_rt):>8} {len(resealed_pkt):>8}  {rel}")
            elif rel.startswith("so/"):
                apk_so_path = "lib/arm64-v8a/" + rel[len("so/"):]
                so_bytes = zf.read(apk_so_path)
                m_so = md5_hex(so_bytes)
                ok = (m_so == expected_md5)
                if ok:
                    so_ok += 1
                else:
                    so_fail += 1
                print(f"{'OK(SO)' if ok else 'FAIL(SO)':<8} {expected_md5:<34} {m_so:<34} {'(unmodified SO)':<34} {len(so_bytes):>8} {'-':>8}  {rel}")
            else:
                doc_skipped += 1
                print(f"{'DOC':<8} {expected_md5:<34} {'(analysis doc, not in APK)':<34} {'-':<34} {base_file.stat().st_size:>8} {'-':>8}  {rel}")

    print("")
    print(f"SUMMARY: assets_roundtrip={asset_ok}/{asset_ok + asset_fail} OK, so_match={so_ok}/{so_ok + so_fail} OK, docs_not_in_apk={doc_skipped}")
    if asset_fail > 0 or so_fail > 0:
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
