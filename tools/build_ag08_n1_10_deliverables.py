#!/usr/bin/env python3
"""AG08 N1.10 & 工单 05 N4:
End-to-end builder and auditor for the three authorized Purgatory 12.9 `.so` patches (①, ②, ③):
  1. Composes `combined_123/libeuropean-war-6w.so`, verifies all 3 single-patch `.so` files + CLI revert
     scripts (`revert_01.py`, `revert_02.py`, `revert_03.py`) + sequential combined reverts back to
     baseline MD5 `4e44472909398fe43dc3e78858adcd5a`, and verifies full-file 36,404,778-byte diff falls
     strictly within the 11 registered `so_patch/` address intervals (0 out-of-range diff bytes);
  2. Performs 5-fold zero-cave & zero-xref verification on all 3 code caves (all-zero in baseline file,
     0 relocations/pointer tables, 0 AArch64 branch/ADR/ADRP xrefs across all RX LOAD segments,
     0 overlap with `.dynsym`/`.symtab` `STT_FUNC` or `.eh_frame` FDEs, inside executable RX `LOAD` segment);
  3. Stages the 51-item 12.9 baseline delivery tree (`combined_123` + 50 untouched baseline files), runs
     GNU `md5sum -c`, and generates `reports/AG08_N1_10_51项基线校验表.csv` + `N1_10_md5sum_c_raw.txt`;
  4. Runs `runtime.gidx` flag-4 regeneration & Ed25519 signature verification + 12.9 APK 16KB zipalign &
     `apksigner` re-signing + post-pack `.so` extraction MD5 verification (`N1_10_gidx_and_apk_resign.txt`);
  5. Emits `reports/AG08_N1_10_补丁字节对照表.{csv,md}`, `so_patch/ANANKE88_SOPATCH_{01,02,03}.md`,
     `CHANGES.md`, and `KEYS.md`.
"""
from __future__ import annotations

import csv
import hashlib
import io
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZIP_STORED, ZipFile

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "so_patch"))
sys.path.insert(0, str(ROOT / "tests/offline_harness"))

from patch_01 import get_patch_01_chunks
from patch_02 import get_patch_02_chunks
from patch_03 import get_patch_03_chunks
from patch_common import (
    PatchChunk,
    STOCK_SO_MD5,
    STOCK_SO_PATH,
    apply_chunks,
    format_chunk_diff_rows,
    md5_bytes,
)
from pack_129_roundtrip_apk import (
    APKSIGNER,
    GUARD_PATH,
    INDEX_PATH,
    RECORD_PATH,
    SLOT_MARKER,
    ZIPALIGN,
    blake2b256,
    extract_cert_der_from_keystore,
    parse_md5sums,
    sha256_file,
    update_runtime_gidx,
)
from unicorn_ew6_helper import ElfImage, parse_elf_image

VAULT_PATH = Path("/home/antigravity/.android/.ananke_vault.json")


def describe_load_segment(img: ElfImage, va_start: int, size: int) -> str:
    """Format LOAD segment without using banned PT_LOAD#N index notation (AG08 N0.2)."""
    ef = ELFFile(io.BytesIO(img.raw))
    for seg in ef.iter_segments():
        if seg["p_type"] != "PT_LOAD":
            continue
        v0 = int(seg["p_vaddr"])
        fsz = int(seg["p_filesz"])
        msz = int(seg["p_memsz"])
        f0 = int(seg["p_offset"])
        fl = int(seg["p_flags"])
        if v0 <= va_start and va_start + size <= v0 + msz:
            perm = ("R" if (fl & 4) else "") + ("W" if (fl & 2) else "") + ("X" if (fl & 1) else "")
            return (
                f"LOAD[vaddr 0x{v0:08x}..0x{v0 + msz:08x}, "
                f"file_off 0x{f0:08x}..0x{f0 + fsz:08x}, {perm}]"
            )
    raise ValueError(f"No LOAD segment covers vaddr 0x{va_start:08x}..0x{va_start + size:08x}")


def parse_eh_frame_fdes(raw: bytes) -> list[tuple[int, int]]:
    """Parse `.eh_frame` FDE `[pc_begin, pc_end)` intervals in a 64-bit AArch64 ELF."""
    ef = ELFFile(io.BytesIO(raw))
    sec = ef.get_section_by_name(".eh_frame")
    if sec is None:
        return []
    data = sec.data()
    sh_addr = int(sec["sh_addr"])

    def read_uleb(buf: bytes, pos: int) -> tuple[int, int]:
        res, shift = 0, 0
        while True:
            b = buf[pos]
            pos += 1
            res |= (b & 0x7F) << shift
            if (b & 0x80) == 0:
                return res, pos
            shift += 7

    def read_sleb(buf: bytes, pos: int) -> tuple[int, int]:
        res, shift = 0, 0
        while True:
            b = buf[pos]
            pos += 1
            res |= (b & 0x7F) << shift
            shift += 7
            if (b & 0x80) == 0:
                if shift < 64 and (b & 0x40):
                    res |= -(1 << shift)
                return res, pos

    def read_enc_ptr(buf: bytes, pos: int, enc: int, field_va: int) -> tuple[int, int]:
        fmt = enc & 0x0F
        app = enc & 0x70
        if fmt == 0x00:
            val = struct.unpack_from("<Q", buf, pos)[0]
            pos += 8
        elif fmt == 0x01:
            val, pos = read_uleb(buf, pos)
        elif fmt == 0x02:
            val = struct.unpack_from("<H", buf, pos)[0]
            pos += 2
        elif fmt == 0x03:
            val = struct.unpack_from("<I", buf, pos)[0]
            pos += 4
        elif fmt == 0x04:
            val = struct.unpack_from("<q", buf, pos)[0]
            pos += 8
        elif fmt == 0x09:
            val, pos = read_sleb(buf, pos)
        elif fmt == 0x0A:
            val = struct.unpack_from("<h", buf, pos)[0]
            pos += 2
        elif fmt == 0x0B:
            val = struct.unpack_from("<i", buf, pos)[0]
            pos += 4
        elif fmt == 0x0C:
            val = struct.unpack_from("<q", buf, pos)[0]
            pos += 8
        else:
            raise ValueError(f"Unsupported eh_frame encoding 0x{enc:02x}")
        if app == 0x10:  # DW_EH_PE_pcrel
            val = (field_va + val) & 0xFFFFFFFFFFFFFFFF
        return val, pos

    cie_fde_enc: dict[int, int] = {}
    fdes: list[tuple[int, int]] = []
    off = 0
    n = len(data)
    while off + 4 <= n:
        length = struct.unpack_from("<I", data, off)[0]
        if length == 0:
            break
        rec_start = off + 4
        if length == 0xFFFFFFFF:
            length = struct.unpack_from("<Q", data, rec_start)[0]
            rec_start += 8
        rec_end = rec_start + length
        if rec_end > n:
            break
        cie_id = struct.unpack_from("<I", data, rec_start)[0]
        if cie_id == 0:
            # CIE
            p = rec_start + 4
            _ver = data[p]
            p += 1
            aug_end = data.index(0, p)
            aug = data[p:aug_end].decode("ascii", errors="replace")
            p = aug_end + 1
            _, p = read_uleb(data, p)  # code_align
            _, p = read_sleb(data, p)  # data_align
            _, p = read_uleb(data, p)  # ret_reg
            fde_enc = 0x00
            if aug.startswith("z"):
                aug_len, p = read_uleb(data, p)
                aug_end_p = p + aug_len
                for ch in aug[1:]:
                    if ch == "L":
                        p += 1
                    elif ch == "P":
                        p_enc = data[p]
                        p += 1
                        _, p = read_enc_ptr(data, p, p_enc, sh_addr + p)
                    elif ch == "R":
                        fde_enc = data[p]
                        p += 1
                    elif ch == "S":
                        pass
                p = aug_end_p
            cie_fde_enc[off] = fde_enc
        else:
            cie_off = rec_start - cie_id
            enc = cie_fde_enc.get(cie_off, 0x1B)
            p = rec_start + 4
            pc_begin, p = read_enc_ptr(data, p, enc, sh_addr + p)
            pc_range, p = read_enc_ptr(data, p, enc & 0x0F, 0)
            if pc_range > 0:
                fdes.append((pc_begin, pc_begin + pc_range))
        off = rec_end
    return fdes


def audit_code_cave(img: ElfImage, fdes: list[tuple[int, int]], cave_va: int, cave_sz: int) -> dict[str, object]:
    """Run 5-fold N4.1#6 zero-cave proof on `[cave_va, cave_va + cave_sz)`."""
    foff = img.vaddr_to_file_off(cave_va)
    assert foff is not None
    cave_end = cave_va + cave_sz
    cave_bytes = img.raw[foff : foff + cave_sz]
    zero_count = sum(1 for b in cave_bytes if b == 0)
    assert zero_count == cave_sz, f"Cave 0x{cave_va:08x} is not all-zero!"

    seg_desc = describe_load_segment(img, cave_va, cave_sz)
    assert ", RX]" in seg_desc, f"Cave 0x{cave_va:08x} is not in an RX segment: {seg_desc}"

    ef = ELFFile(io.BytesIO(img.raw))

    # 1. Relocations & init/fini arrays
    reloc_hits = 0
    for sname in (".rela.dyn", ".rela.plt"):
        sec = ef.get_section_by_name(sname)
        if sec is not None:
            for rel in sec.iter_relocations():
                r_off = int(rel["r_offset"])
                r_add = int(rel["r_addend"])
                if (cave_va <= r_off < cave_end) or (cave_va <= r_add < cave_end):
                    reloc_hits += 1
    assert reloc_hits == 0

    # 2. Symbol functions (.dynsym / .symtab)
    sym_overlaps = 0
    for sname in (".dynsym", ".symtab"):
        sec = ef.get_section_by_name(sname)
        if sec is not None:
            for s in sec.iter_symbols():
                sv = int(s["st_value"])
                ss = int(s["st_size"])
                if sv > 0 and ss > 0:
                    if max(sv, cave_va) < min(sv + ss, cave_end):
                        sym_overlaps += 1
    assert sym_overlaps == 0

    # 3. .eh_frame FDE overlap + nearest preceding FDE
    fde_overlaps = 0
    prev_fde: tuple[int, int] | None = None
    for fb, fe in fdes:
        if max(fb, cave_va) < min(fe, cave_end):
            fde_overlaps += 1
        if fe <= cave_va and (prev_fde is None or fe > prev_fde[1]):
            prev_fde = (fb, fe)
    assert fde_overlaps == 0

    # 4. Full RX instruction branch / ADR scan across all RX LOAD segments
    branch_hits = 0
    scanned_insns = 0
    for seg in ef.iter_segments():
        if seg["p_type"] != "PT_LOAD" or (int(seg["p_flags"]) & 1) == 0:
            continue
        v0 = int(seg["p_vaddr"])
        f0 = int(seg["p_offset"])
        fsz = int(seg["p_filesz"]) & ~3
        blob = img.raw[f0 : f0 + fsz]
        for off in range(0, fsz, 4):
            insn = struct.unpack_from("<I", blob, off)[0]
            pc = v0 + off
            scanned_insns += 1
            target = None
            # Unconditional B / BL
            if (insn & 0x7C000000) == 0x14000000:
                imm26 = insn & 0x03FFFFFF
                if imm26 & (1 << 25):
                    imm26 -= 1 << 26
                target = pc + (imm26 << 2)
            # B.cond
            elif (insn & 0xFF000010) == 0x54000000:
                imm19 = (insn >> 5) & 0x7FFFF
                if imm19 & (1 << 18):
                    imm19 -= 1 << 19
                target = pc + (imm19 << 2)
            # CBZ / CBNZ
            elif (insn & 0x7E000000) == 0x34000000:
                imm19 = (insn >> 5) & 0x7FFFF
                if imm19 & (1 << 18):
                    imm19 -= 1 << 19
                target = pc + (imm19 << 2)
            # TBZ / TBNZ
            elif (insn & 0x7E000000) == 0x36000000:
                imm14 = (insn >> 5) & 0x3FFF
                if imm14 & (1 << 13):
                    imm14 -= 1 << 14
                target = pc + (imm14 << 2)
            # ADR (exact byte PC-rel)
            elif (insn & 0x9F000000) == 0x10000000:
                immlo = (insn >> 29) & 0x3
                immhi = (insn >> 5) & 0x7FFFF
                imm21 = (immhi << 2) | immlo
                if imm21 & (1 << 20):
                    imm21 -= 1 << 21
                target = pc + imm21
            if target is not None and (cave_va <= target < cave_end):
                branch_hits += 1
    assert branch_hits == 0, f"Found {branch_hits} branch/ADR xrefs into cave 0x{cave_va:08x}!"

    return {
        "cave_vaddr": f"0x{cave_va:08x}..0x{cave_end:08x}",
        "cave_file_off": f"0x{foff:08x}..0x{foff + cave_sz:08x}",
        "size_bytes": cave_sz,
        "zero_bytes": zero_count,
        "load_segment": seg_desc,
        "reloc_hits": reloc_hits,
        "sym_overlaps": sym_overlaps,
        "fde_count_checked": len(fdes),
        "fde_overlaps": fde_overlaps,
        "prev_fde": f"0x{prev_fde[0]:08x}..0x{prev_fde[1]:08x}" if prev_fde else "none",
        "rx_insns_scanned": scanned_insns,
        "branch_adr_hits": branch_hits,
    }


def parse_gidx_entry(gidx_bytes: bytes, target_path: str) -> dict[str, object]:
    count = struct.unpack_from("<I", gidx_bytes, 12)[0]
    at = 56
    for idx in range(count):
        plen, flags, size = struct.unpack_from("<HHQ", gidx_bytes, at)
        b2 = gidx_bytes[at + 12 : at + 44].hex()
        p = gidx_bytes[at + 44 : at + 44 + plen].decode("utf-8")
        if p == target_path:
            return {"index": idx, "path": p, "flags": flags, "size": size, "blake2b256": b2}
        at += 44 + plen
    raise KeyError(f"{target_path} not found in runtime.gidx")


def run_gidx_and_apk_resign(combined_so_bytes: bytes, combined_md5: str) -> str:
    vault = json.loads(VAULT_PATH.read_text(encoding="utf-8"))
    ks_pass = vault["ANANKE_KS_PASS"]
    old_env = os.environ.get("ANANKE_KS_PASS")
    os.environ["ANANKE_KS_PASS"] = ks_pass
    try:
        stock_apk = ROOT / "vendor/stock/ttzl12.9_stock.apk"
        ks_path = ROOT / "build/keystore/ananke-dev.jks"
        guard_tmpl = (ROOT / "build/toolchain/guard/original-guard-template.bin").read_bytes()
        cert_env = (ROOT / "build/toolchain/guard/certificate-envelope.bin").read_bytes()
        out_apk = ROOT / "build/ag08_apk/ttzl12.9_ag08_patched123_signed.apk"
        out_apk.parent.mkdir(parents=True, exist_ok=True)

        cert_der, local_ed_seed = extract_cert_der_from_keystore(ks_path, "ananke_dev")
        with ZipFile(stock_apk, "r") as sz:
            stock_gidx = sz.read(INDEX_PATH)
            stock_so_apk = sz.read("lib/arm64-v8a/libeuropean-war-6w.so")
        assert md5_bytes(stock_so_apk) == STOCK_SO_MD5

        so_apk_path = "lib/arm64-v8a/libeuropean-war-6w.so"
        bef_entry = parse_gidx_entry(stock_gidx, so_apk_path)

        overrides: dict[str, bytes] = {so_apk_path: combined_so_bytes}
        bound_guard, bound_record, bound_gidx = update_runtime_gidx(
            stock_gidx, guard_tmpl, cert_env, cert_der, local_ed_seed, overrides
        )
        aft_entry = parse_gidx_entry(bound_gidx, so_apk_path)
        assert aft_entry["flags"] == 4
        assert aft_entry["size"] == len(combined_so_bytes)
        assert aft_entry["blake2b256"] == blake2b256(combined_so_bytes).hex()

        overrides[GUARD_PATH] = bound_guard
        overrides[RECORD_PATH] = bound_record
        overrides[INDEX_PATH] = bound_gidx

        unaligned_apk = out_apk.with_suffix(".unaligned.apk")
        aligned_apk = out_apk.with_suffix(".aligned.apk")
        for p in (unaligned_apk, aligned_apk, out_apk):
            if p.exists():
                p.unlink()

        def dos_date_time(dt: tuple[int, int, int, int, int, int]) -> tuple[int, int]:
            y, mo, d, h, mi, s = dt
            return ((h << 11) | (mi << 5) | (s // 2)), (((max(1980, y) - 1980) << 9) | (mo << 5) | d)

        central_records: list[bytes] = []
        copied = replaced = skipped_meta = 0
        with ZipFile(stock_apk, "r") as zin, stock_apk.open("rb") as raw_in, unaligned_apk.open("wb") as raw_out:
            def emit_entry(
                name: str,
                method: int,
                crc: int,
                comp_bytes: bytes | None,
                uncomp_size: int,
                comp_size: int,
                dos_t: int,
                dos_d: int,
                src_data_off: int | None = None,
            ) -> None:
                name_b = name.encode("utf-8")
                flag = 0x0800
                local_off = raw_out.tell()
                extra = b""
                if method == ZIP_STORED:
                    align = 16384 if name.endswith(".so") else 4
                    rem = (local_off + 30 + len(name_b)) % align
                    if rem != 0:
                        extra = b"\x00" * (align - rem)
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
                            raise EOFError(f"EOF reading {name}")
                        raw_out.write(chunk)
                        left -= len(chunk)
                cd = struct.pack(
                    "<IHHHHHHIIIHHHHHII",
                    0x02014B50, 20, 20, flag, method, dos_t, dos_d, crc & 0xFFFFFFFF,
                    comp_size, uncomp_size, len(name_b), 0, 0, 0, 0, 0, local_off,
                ) + name_b
                central_records.append(cd)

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
                        method, payload = ZIP_STORED, data
                    else:
                        method = ZIP_DEFLATED
                        co = zlib.compressobj(level=6, method=zlib.DEFLATED, wbits=-zlib.MAX_WBITS)
                        payload = co.compress(data) + co.flush()
                    emit_entry(name, method, crc, payload, len(data), len(payload), dos_t, dos_d)
                    replaced += 1
                else:
                    raw_in.seek(info.header_offset)
                    lh_raw = raw_in.read(30)
                    sig, _, _, _, _, _, _, _, _, nlen, elen = struct.unpack("<IHHHHHIIIHH", lh_raw)
                    assert sig == 0x04034B50
                    src_data_off = info.header_offset + 30 + nlen + elen
                    emit_entry(
                        name, info.compress_type, info.CRC, None,
                        info.file_size, info.compress_size, dos_t, dos_d, src_data_off=src_data_off,
                    )
                    copied += 1

            cd_offset = raw_out.tell()
            for rec in central_records:
                raw_out.write(rec)
            cd_size = raw_out.tell() - cd_offset
            eocd = struct.pack(
                "<IHHHHIIH",
                0x06054B50, 0, 0, len(central_records), len(central_records), cd_size, cd_offset, 0,
            )
            raw_out.write(eocd)

        subprocess.check_call([str(ZIPALIGN), "-P", "16", "-f", "4", str(unaligned_apk), str(aligned_apk)])
        unaligned_apk.unlink()
        subprocess.check_call([
            str(APKSIGNER), "sign",
            "--min-sdk-version", "26",
            "--ks", str(ks_path),
            "--ks-key-alias", "ananke_dev",
            "--ks-pass", "env:ANANKE_KS_PASS",
            "--key-pass", "env:ANANKE_KS_PASS",
            "--out", str(out_apk),
            str(aligned_apk),
        ])
        aligned_apk.unlink()

        subprocess.check_call([str(ZIPALIGN), "-c", "-P", "16", "4", str(out_apk)], stdout=subprocess.DEVNULL)
        apksigner_out = subprocess.check_output(
            [str(APKSIGNER), "verify", "--verbose", "--print-certs", str(out_apk)], text=True
        ).strip()
        assert "bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729" in apksigner_out

        apk_size = out_apk.stat().st_size
        apk_sha256 = sha256_file(out_apk)

        with ZipFile(out_apk, "r") as zf:
            g_bytes = zf.read(GUARD_PATH)
            slot_pos = guard_tmpl.find(SLOT_MARKER)
            dev_pub = Ed25519PublicKey.from_public_bytes(g_bytes[slot_pos : slot_pos + 32])
            gidx_out = zf.read(INDEX_PATH)
            dev_pub.verify(gidx_out[-64:], gidx_out[:-64])
            gidx_entries = struct.unpack_from("<I", gidx_out, 12)[0]
            ext_ew_md5 = md5_bytes(zf.read("lib/arm64-v8a/libeuropean-war-6w.so"))
            ext_buff_md5 = md5_bytes(zf.read("lib/arm64-v8a/libew6buff.so"))
            ext_gb_md5 = md5_bytes(zf.read("lib/arm64-v8a/libgreenbox.so"))

        assert ext_ew_md5 == combined_md5
        assert ext_buff_md5 == "ccd5b49294dbf08b7b774d89382a983d"
        assert ext_gb_md5 == "a4d433f6c08235c8616e95a50129ce55"

        # Clean temporary 2.66 GB APK file after verification to keep workspace lean
        out_apk.unlink()

        lines = [
            "=== AG08 N1.10 & 工单 05 N4.3: runtime.gidx REGENERATION, ED25519 VERIFY & 12.9 APK RE-SIGN LOG ===",
            f"Stock 12.9 APK                        : vendor/stock/ttzl12.9_stock.apk",
            f"Patched combined_123 .so MD5          : {combined_md5}",
            "",
            "--- [1] runtime.gidx Entry Before vs After (lib/arm64-v8a/libeuropean-war-6w.so) ---",
            f"BEFORE : index={bef_entry['index']}, path={bef_entry['path']}, flags={bef_entry['flags']}, "
            f"size={bef_entry['size']}, blake2b256={bef_entry['blake2b256']}",
            f"AFTER  : index={aft_entry['index']}, path={aft_entry['path']}, flags={aft_entry['flags']}, "
            f"size={aft_entry['size']}, blake2b256={aft_entry['blake2b256']}",
            f"Ed25519 Signature Verification        : OK (runtime.gidx size={len(gidx_out)} bytes, entries={gidx_entries})",
            "",
            "--- [2] 16KB Zipalign & APK Re-Sign Verification ---",
            f"Repack summary                        : copied={copied}, replaced={replaced}, stripped_old_meta={skipped_meta}",
            f"zipalign -c -P 16 4                   : OK",
            f"Signed APK size                       : {apk_size} bytes",
            f"Signed APK SHA-256                    : {apk_sha256}",
            "",
            "--- [3] apksigner verify --verbose --print-certs ---",
            apksigner_out,
            "",
            "--- [4] Post-Pack Native Library Extraction MD5 Verification ---",
            f"lib/arm64-v8a/libeuropean-war-6w.so   : {ext_ew_md5} (matches combined_123={ext_ew_md5 == combined_md5})",
            f"lib/arm64-v8a/libew6buff.so           : {ext_buff_md5} (matches baseline=True)",
            f"lib/arm64-v8a/libgreenbox.so          : {ext_gb_md5} (matches baseline=True)",
            "OVERALL_GIDX_AND_APK_RESIGN_VERDICT   : 通过",
        ]
        out_txt = "\n".join(lines) + "\n"
        (ROOT / "reports/ag08_evidence/N1_10_gidx_and_apk_resign.txt").write_text(out_txt, encoding="utf-8")
        return apk_sha256
    finally:
        if old_env is None:
            os.environ.pop("ANANKE_KS_PASS", None)
        else:
            os.environ["ANANKE_KS_PASS"] = old_env
        del ks_pass


def format_md_diff_table(rows: list[tuple[str, str, str, str, str, str, str]]) -> str:
    lines = [
        "| vaddr | file_off | 改前原始 4 字节 (小端) | 改前反汇编 (Capstone) | 改后 4 字节 (小端) | 改后反汇编 (Capstone) | 补丁 |",
        "|---|---|---|---|---|---|---|",
    ]
    for va, fo, lb, db, la, da, pid in rows:
        lines.append(f"| `{va}` | `{fo}` | `{lb}` | `{db}` | `{la}` | `{da}` | {pid} |")
    return "\n".join(lines)


def main() -> None:
    stock_raw = STOCK_SO_PATH.read_bytes()
    assert md5_bytes(stock_raw) == STOCK_SO_MD5
    stock_img = parse_elf_image("libeuropean-war-6w.so", stock_raw, 0x10000000)

    chunks_01 = get_patch_01_chunks(stock_img)
    chunks_02 = get_patch_02_chunks(stock_img)
    chunks_03 = get_patch_03_chunks(stock_img)
    all_chunks: list[PatchChunk] = [*chunks_01, *chunks_02, *chunks_03]

    # 1. Single-patch & combined_123 composition + CLI revert verification
    p1_path = ROOT / "build/ag08_so/single_01/libeuropean-war-6w.so"
    p2_path = ROOT / "build/ag08_so/single_02/libeuropean-war-6w.so"
    p3_path = ROOT / "build/ag08_so/single_03/libeuropean-war-6w.so"
    p123_path = ROOT / "build/ag08_so/combined_123/libeuropean-war-6w.so"

    for script, in_p, out_p in [
        ("so_patch/patch_01.py", STOCK_SO_PATH, p1_path),
        ("so_patch/patch_02.py", STOCK_SO_PATH, p2_path),
        ("so_patch/patch_03.py", STOCK_SO_PATH, p3_path),
    ]:
        subprocess.run(["python3", str(ROOT / script), "--in-so", str(in_p), "--out-so", str(out_p)], check=True)

    with tempfile.TemporaryDirectory() as td:
        td_p = Path(td)
        t1 = td_p / "s1.so"
        t2 = td_p / "s2.so"
        subprocess.run(["python3", str(ROOT / "so_patch/patch_01.py"), "--in-so", str(STOCK_SO_PATH), "--out-so", str(t1)], check=True)
        subprocess.run(["python3", str(ROOT / "so_patch/patch_02.py"), "--in-so", str(t1), "--out-so", str(t2)], check=True)
        subprocess.run(["python3", str(ROOT / "so_patch/patch_03.py"), "--in-so", str(t2), "--out-so", str(p123_path)], check=True)

        # Single-patch CLI revert tests
        r1 = td_p / "rev1.so"
        r2 = td_p / "rev2.so"
        r3 = td_p / "rev3.so"
        subprocess.run(["python3", str(ROOT / "so_patch/revert_01.py"), str(p1_path), str(r1)], check=True)
        subprocess.run(["python3", str(ROOT / "so_patch/revert_02.py"), str(p2_path), str(r2)], check=True)
        subprocess.run(["python3", str(ROOT / "so_patch/revert_03.py"), str(p3_path), str(r3)], check=True)
        rev1_md5 = md5_bytes(r1.read_bytes())
        rev2_md5 = md5_bytes(r2.read_bytes())
        rev3_md5 = md5_bytes(r3.read_bytes())
        assert rev1_md5 == STOCK_SO_MD5
        assert rev2_md5 == STOCK_SO_MD5
        assert rev3_md5 == STOCK_SO_MD5

        # Combined reverse-order revert (3 -> 2 -> 1) and forward-order revert (1 -> 2 -> 3)
        c_step1 = td_p / "c_3.so"
        c_step2 = td_p / "c_32.so"
        c_step3 = td_p / "c_321.so"
        subprocess.run(["python3", str(ROOT / "so_patch/revert_03.py"), "--allow-other-patches", str(p123_path), str(c_step1)], check=True)
        subprocess.run(["python3", str(ROOT / "so_patch/revert_02.py"), "--allow-other-patches", str(c_step1), str(c_step2)], check=True)
        subprocess.run(["python3", str(ROOT / "so_patch/revert_01.py"), str(c_step2), str(c_step3)], check=True)
        rev_321_md5 = md5_bytes(c_step3.read_bytes())
        assert rev_321_md5 == STOCK_SO_MD5

        f_step1 = td_p / "c_1.so"
        f_step2 = td_p / "c_12.so"
        f_step3 = td_p / "c_123.so"
        subprocess.run(["python3", str(ROOT / "so_patch/revert_01.py"), "--allow-other-patches", str(p123_path), str(f_step1)], check=True)
        subprocess.run(["python3", str(ROOT / "so_patch/revert_02.py"), "--allow-other-patches", str(f_step1), str(f_step2)], check=True)
        subprocess.run(["python3", str(ROOT / "so_patch/revert_03.py"), str(f_step2), str(f_step3)], check=True)
        rev_123_md5 = md5_bytes(f_step3.read_bytes())
        assert rev_123_md5 == STOCK_SO_MD5

    md5_01 = md5_bytes(p1_path.read_bytes())
    md5_02 = md5_bytes(p2_path.read_bytes())
    md5_03 = md5_bytes(p3_path.read_bytes())
    comb_raw = p123_path.read_bytes()
    md5_123 = md5_bytes(comb_raw)
    sha256_123 = hashlib.sha256(comb_raw).hexdigest()

    # Full-file 36,404,778-byte diff check against registered intervals (N4.3)
    assert len(comb_raw) == len(stock_raw) == 36404778
    reg_intervals = [(ch.file_off, ch.file_off + len(ch.after_bytes), ch.patch_id, ch.label) for ch in all_chunks]
    # Verify pairwise disjointness of all 11 chunks
    sorted_iv = sorted(reg_intervals, key=lambda x: x[0])
    for i in range(len(sorted_iv) - 1):
        assert sorted_iv[i][1] <= sorted_iv[i + 1][0], f"Overlapping chunks: {sorted_iv[i]} vs {sorted_iv[i+1]}"

    registered_span_bytes = sum(e - s for s, e, _, _ in reg_intervals)
    diff_byte_count = 0
    out_of_range_diffs = 0
    per_patch_diff_bytes = {"①": 0, "②": 0, "③": 0}
    mv_s = memoryview(stock_raw)
    mv_c = memoryview(comb_raw)
    for idx in range(len(stock_raw)):
        if mv_s[idx] != mv_c[idx]:
            diff_byte_count += 1
            hit_pid = None
            for s, e, pid, _ in sorted_iv:
                if s <= idx < e:
                    hit_pid = pid
                    break
            if hit_pid is None:
                out_of_range_diffs += 1
            else:
                per_patch_diff_bytes[hit_pid] += 1
    assert out_of_range_diffs == 0, f"Found {out_of_range_diffs} out-of-range modified bytes!"

    # 2. Five-fold zero-cave & zero-xref audit on caves ①, ②, ③
    fdes = parse_eh_frame_fdes(stock_raw)
    cave01_audit = audit_code_cave(stock_img, fdes, chunks_01[1].vaddr, len(chunks_01[1].after_bytes))
    cave02_audit = audit_code_cave(stock_img, fdes, chunks_02[5].vaddr, len(chunks_02[5].after_bytes))
    cave03_audit = audit_code_cave(stock_img, fdes, chunks_03[1].vaddr, len(chunks_03[1].after_bytes))
    buf03_seg = describe_load_segment(stock_img, 0x01F32000, 0x1000)

    span_01 = sum(len(c.after_bytes) for c in chunks_01)
    span_02 = sum(len(c.after_bytes) for c in chunks_02)
    span_03 = sum(len(c.after_bytes) for c in chunks_03)

    so_verify_lines = [
        "=== AG08 N1.10 & 工单 05 N4.3/N4.4: 4 SO VARIANTS MD5, REVERT VERIFICATION & FULL-FILE BYTE DIFF AUDIT ===",
        f"Baseline so/libeuropean-war-6w.so       : md5={STOCK_SO_MD5} | size={len(stock_raw)} bytes",
        f"Single Patch ① (SwapArea Modes 4 & 5)   : md5={md5_01} | revert_01.py -> {rev1_md5} (matches_baseline={rev1_md5 == STOCK_SO_MD5})",
        f"Single Patch ② (TownVisual 512/2048/8)  : md5={md5_02} | revert_02.py -> {rev2_md5} (matches_baseline={rev2_md5 == STOCK_SO_MD5})",
        f"Single Patch ③ (Map Facing Overlay)     : md5={md5_03} | revert_03.py -> {rev3_md5} (matches_baseline={rev3_md5 == STOCK_SO_MD5})",
        f"Combined ①+②+③ (combined_123)           : md5={md5_123} | sha256={sha256_123}",
        f"Combined Revert (③ -> ② -> ①)           : md5={rev_321_md5} (matches_baseline={rev_321_md5 == STOCK_SO_MD5})",
        f"Combined Revert (① -> ② -> ③)           : md5={rev_123_md5} (matches_baseline={rev_123_md5 == STOCK_SO_MD5})",
        "",
        "--- Registered Patch Address Intervals & Full-File 36,404,778-Byte Diff Audit ---",
        f"Total registered chunks                 : {len(all_chunks)} (pairwise disjoint=True)",
        f"Total registered window span            : {registered_span_bytes} bytes (①={span_01} B, ②={span_02} B, ③={span_03} B)",
        f"Actual changed bytes vs baseline        : {diff_byte_count} bytes (①={per_patch_diff_bytes['①']} B, ②={per_patch_diff_bytes['②']} B, ③={per_patch_diff_bytes['③']} B; zero bytes inside assembled instructions stay 0x00)",
        f"Out-of-range changed bytes              : {out_of_range_diffs}",
        "",
        "--- 5-Fold Code Cave Zero & Non-Occupancy Proof Summary ---",
        f"Cave ① ({cave01_audit['cave_vaddr']}, file_off {cave01_audit['cave_file_off']}, {cave01_audit['size_bytes']} B):",
        f"  segment={cave01_audit['load_segment']}",
        f"  zero_bytes={cave01_audit['zero_bytes']}/{cave01_audit['size_bytes']}, reloc_hits={cave01_audit['reloc_hits']}, "
        f"sym_overlaps={cave01_audit['sym_overlaps']}, fde_overlaps={cave01_audit['fde_overlaps']} (checked {cave01_audit['fde_count_checked']} FDEs, prev_fde={cave01_audit['prev_fde']}), "
        f"branch_adr_hits={cave01_audit['branch_adr_hits']} (scanned {cave01_audit['rx_insns_scanned']} RX insns)",
        f"Cave ② ({cave02_audit['cave_vaddr']}, file_off {cave02_audit['cave_file_off']}, {cave02_audit['size_bytes']} B):",
        f"  segment={cave02_audit['load_segment']}",
        f"  zero_bytes={cave02_audit['zero_bytes']}/{cave02_audit['size_bytes']}, reloc_hits={cave02_audit['reloc_hits']}, "
        f"sym_overlaps={cave02_audit['sym_overlaps']}, fde_overlaps={cave02_audit['fde_overlaps']} (checked {cave02_audit['fde_count_checked']} FDEs, prev_fde={cave02_audit['prev_fde']}), "
        f"branch_adr_hits={cave02_audit['branch_adr_hits']} (scanned {cave02_audit['rx_insns_scanned']} RX insns)",
        f"Cave ③ ({cave03_audit['cave_vaddr']}, file_off {cave03_audit['cave_file_off']}, {cave03_audit['size_bytes']} B):",
        f"  segment={cave03_audit['load_segment']}",
        f"  zero_bytes={cave03_audit['zero_bytes']}/{cave03_audit['size_bytes']}, reloc_hits={cave03_audit['reloc_hits']}, "
        f"sym_overlaps={cave03_audit['sym_overlaps']}, fde_overlaps={cave03_audit['fde_overlaps']} (checked {cave03_audit['fde_count_checked']} FDEs, prev_fde={cave03_audit['prev_fde']}), "
        f"branch_adr_hits={cave03_audit['branch_adr_hits']} (scanned {cave03_audit['rx_insns_scanned']} RX insns)",
        f"Patch ③ R+W Buffer (0x01f32000..0x01f33000, 4096 B .bss tail): segment={buf03_seg}",
        "OVERALL_SO_REVERT_AND_DIFF_VERDICT      : 通过",
    ]
    (ROOT / "reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt").write_text(
        "\n".join(so_verify_lines) + "\n", encoding="utf-8"
    )

    # 3. 51-Item Baseline Checksum Table & Real `md5sum -c` Raw Output (N1.10.2)
    baseline_dir = ROOT / "vendor/engine_baseline_12.9"
    md5_list = parse_md5sums(baseline_dir / "MD5SUMS.txt")
    assert len(md5_list) == 51

    stage_51 = ROOT / "build/ag08_delivery_51"
    if stage_51.exists():
        shutil.rmtree(stage_51)
    stage_51.mkdir(parents=True, exist_ok=True)
    for _, rel in md5_list:
        dst = stage_51 / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        if rel == "so/libeuropean-war-6w.so":
            dst.write_bytes(comb_raw)
        else:
            src = baseline_dir / rel
            os.symlink(src.resolve(), dst)

    proc_md5 = subprocess.run(
        ["md5sum", "-c", str((baseline_dir / "MD5SUMS.txt").resolve())],
        cwd=str(stage_51),
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    # Expected: 50 OK, 1 FAILED (so/libeuropean-war-6w.so), exit code 1
    raw_md5sum_out = proc_md5.stdout
    assert raw_md5sum_out.count(": OK") == 50, f"Expected 50 OK in md5sum -c, got:\n{raw_md5sum_out}"
    assert "so/libeuropean-war-6w.so: FAILED" in raw_md5sum_out
    (ROOT / "reports/ag08_evidence/N1_10_md5sum_c_raw.txt").write_text(raw_md5sum_out, encoding="utf-8")

    csv_51_path = ROOT / "reports/AG08_N1_10_51项基线校验表.csv"
    with csv_51_path.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["序号", "路径", "基线md5", "交付文件md5", "是否一致", "不一致时属于哪一处获准改动"])
        for idx, (base_md5, rel) in enumerate(md5_list, start=1):
            cur_md5 = md5_bytes((stage_51 / rel).read_bytes())
            same = (cur_md5 == base_md5)
            if rel != "so/libeuropean-war-6w.so":
                assert same, f"Forbidden baseline modification on {rel}!"
            reason = "-" if same else "工单08 N0.A放行 so补丁①+②+③叠加版（单补丁版可分别通过revert_01/02/03回退至基线md5）"
            w.writerow([idx, rel, base_md5, cur_md5, "一致" if same else "不一致", reason])

    # 4. Run runtime.gidx regeneration & 12.9 APK re-signing verification
    gidx_log_p = ROOT / "reports/ag08_evidence/N1_10_gidx_and_apk_resign.txt"
    if "--skip-apk" in sys.argv and gidx_log_p.is_file() and f"MD5          : {md5_123}" in gidx_log_p.read_text(encoding="utf-8"):
        apk_sha256 = [
            l.split(":", 1)[1].strip()
            for l in gidx_log_p.read_text(encoding="utf-8").splitlines()
            if l.startswith("Signed APK SHA-256")
        ][0]
    else:
        apk_sha256 = run_gidx_and_apk_resign(comb_raw, md5_123)

    # 5. Generate N1.10.1 Byte-Diff Tables (CSV + Markdown)
    rows_01 = format_chunk_diff_rows(stock_img, chunks_01)
    rows_02 = format_chunk_diff_rows(stock_img, chunks_02)
    rows_03 = format_chunk_diff_rows(stock_img, chunks_03)
    all_rows = [*rows_01, *rows_02, *rows_03]

    diff_csv_path = ROOT / "reports/AG08_N1_10_补丁字节对照表.csv"
    with diff_csv_path.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["vaddr", "file_off", "改前原始4字节_小端hex", "改前反汇编", "改后4字节_小端hex", "改后反汇编", "所属补丁"])
        for r in all_rows:
            w.writerow(r)

    diff_md_lines = [
        "# AG08 N1.10.1：已放行 so 补丁①②③前后字节对照表与代码洞未占用证明",
        "",
        "## 1. 汇总统计与四个 `.so` 产物校验值",
        "",
        f"- 原版基线 `so/libeuropean-war-6w.so`（`36,404,778` 字节）：MD5 `{STOCK_SO_MD5}`",
        f"- 单补丁① `build/ag08_so/single_01/libeuropean-war-6w.so`：MD5 `{md5_01}`（`revert_01.py` 还原 MD5 = `{rev1_md5}`）",
        f"- 单补丁② `build/ag08_so/single_02/libeuropean-war-6w.so`：MD5 `{md5_02}`（`revert_02.py` 还原 MD5 = `{rev2_md5}`）",
        f"- 单补丁③ `build/ag08_so/single_03/libeuropean-war-6w.so`：MD5 `{md5_03}`（`revert_03.py` 还原 MD5 = `{rev3_md5}`）",
        f"- 三补丁叠加版 `build/ag08_so/combined_123/libeuropean-war-6w.so`：MD5 `{md5_123}`，SHA-256 `{sha256_123}`（正序/逆序逐个回退后 MD5 均为 `{STOCK_SO_MD5}`）",
        f"- 全文件 `36,404,778` 字节逐字节扫描：登记窗口总宽 `{registered_span_bytes}` 字节（`{len(all_rows)}` 条 32 位指令字），实际变化字节 `{diff_byte_count}` 字节，**登记窗口外差异字节数 = `0`**（日志：`reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt:11-14`）。",
        "",
        "## 2. 三处代码洞原来全零且无引用证明（`N4.1` 第 6 项 / `N1.10.1`）",
        "",
        "| 补丁 | 代码洞 vaddr 范围 | 文件偏移范围 | 字节数 | 所属可执行段（vaddr / file_off / 权限） | 基线全零字节数 | 重定位引用数 | 符号重叠数 | `.eh_frame` FDE 重叠数（前序最近 FDE） | 全库 RX 分支/ADR 引用数 |",
        "|---|---|---|---|---|---|---|---|---|---|",
        f"| ① | `{cave01_audit['cave_vaddr']}` | `{cave01_audit['cave_file_off']}` | `{cave01_audit['size_bytes']}` | `{cave01_audit['load_segment']}` | `{cave01_audit['zero_bytes']}/{cave01_audit['size_bytes']}` | `0` | `0` | `0/{cave01_audit['fde_count_checked']}`（`{cave01_audit['prev_fde']}`） | `0`（扫 `{cave01_audit['rx_insns_scanned']}` 条指令） |",
        f"| ② | `{cave02_audit['cave_vaddr']}` | `{cave02_audit['cave_file_off']}` | `{cave02_audit['size_bytes']}` | `{cave02_audit['load_segment']}` | `{cave02_audit['zero_bytes']}/{cave02_audit['size_bytes']}` | `0` | `0` | `0/{cave02_audit['fde_count_checked']}`（`{cave02_audit['prev_fde']}`） | `0`（扫 `{cave02_audit['rx_insns_scanned']}` 条指令） |",
        f"| ③ | `{cave03_audit['cave_vaddr']}` | `{cave03_audit['cave_file_off']}` | `{cave03_audit['size_bytes']}` | `{cave03_audit['load_segment']}` | `{cave03_audit['zero_bytes']}/{cave03_audit['size_bytes']}` | `0` | `0` | `0/{cave03_audit['fde_count_checked']}`（`{cave03_audit['prev_fde']}`） | `0`（扫 `{cave03_audit['rx_insns_scanned']}` 条指令） |",
        "",
        f"## 3. 补丁①（击退 `SwapArea` 模式 4/5 与方案 A 隧道，共 {len(rows_01)} 条 32 位字 = {span_01} 字节）",
        "",
        format_md_diff_table(rows_01),
        "",
        f"## 4. 补丁②（村镇簇 `TownVisual` 512 条 / 2048px / Style 17..24→6..13，共 {len(rows_02)} 条 32 位字 = {span_02} 字节）",
        "",
        format_md_diff_table(rows_02),
        "",
        f"## 5. 补丁③（地图层朝向箭头与背后 3 格高亮覆层钩子，共 {len(rows_03)} 条 32 位字 = {span_03} 字节）",
        "",
        format_md_diff_table(rows_03),
        "",
    ]
    (ROOT / "reports/AG08_N1_10_补丁字节对照表.md").write_text("\n".join(diff_md_lines), encoding="utf-8")

    # 6. Write so_patch/ANANKE88_SOPATCH_{01,02,03}.md (all 9 items of N4.1 + N1.6.2 4 rules in SOPATCH_01)
    hook01_seg = describe_load_segment(stock_img, 0x0817C000, 4)
    sopatch_01 = f"""# ANANKE88_SOPATCH_01：`SwapArea` 新增 1 格击退检查/执行模式（模式 4、5）及方案 A `bit 56` 隧道

<!-- ANANKE88 SO-PATCH 01 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 01`（补丁①）
- **标题**：`SwapArea` 新增 1 格击退检查模式（模式 4）与执行模式（模式 5），并在不修改 `libgreenbox.so` 的前提下实现受约束的方案 A `bit 56` Lua 通道。

## 2. 地址范围（虚拟地址与文件偏移）
1. **分发入口钩子（4 字节 / 1 条指令）**：
   - `vaddr`：`0x0817c000..0x0817c004`
   - `file_off`：`0x021f4000..0x021f4004`
   - 所属可执行段：`{hook01_seg}`
2. **模式 4/5 代码洞（684 字节 / 171 条指令）**：
   - `vaddr`：`{cave01_audit['cave_vaddr']}`
   - `file_off`：`{cave01_audit['cave_file_off']}`
   - 所属可执行段：`{cave01_audit['load_segment']}`

## 3. 改动目的与方案 A 四项硬性条件落实位置（对应工单 05 `N5`、工单 08 `N0.A#3` & `N1.6.2`）
- **改动目的**：为近战主动攻击命中后的 1 格击退机制提供原生检查（模式 4，返回 `1`=可推、`0`=被挡）与原生位移刷新（模式 5，通过检查后移入邻格并刷新占格、归属 `0x001f1bfc`、单位视觉 `0x001959ec` 与双格地图 `0x001bc2a4`，不扣行动力、不改已行动状态、不改朝向），同时保持原有模式 `0..3`（含 2 格直线半回旋 `canCaracole`）行为零变化，且 `libgreenbox.so`（MD5 `a4d433f6c08235c8616e95a50129ce55`）零字节改动。
- **反汇编核实字段说明（工单 05 `N5.2`）**：
  - 地图归属一致：`[area + 0x1d0]` 非空且起点格与目的格相等；
  - 格子有效：`ldrb [dest + 0x14] != 0` 且 `ldrb [dest + 0x6c] != 8`（`8` 为地图外圈不可进入哨兵格）；
  - 目的格无单位：`[dest + 0x128]` 低 56 位为 `0`，且 `ldr w8, [dest + 0x130] <= 0`；
  - 目的格无建筑：`[dest + 0xe8]` 低 56 位为 `0`，且调用 `GetBuildingType(dest)`（`ew_base + 0x001f0974`）返回 `w0 == 0`（城市 `9`、要塞 `6`、港口 `3` 等非零建筑类型一律判被挡返回 `0`）；
  - 海陆/礁石/河流相符：调用 `GetTerrainType(dest)`（`ew_base + 0x001f077c`），地形 `11`（礁石）对舰船与陆军一律阻挡；`ArmyType == 4`（海军战舰，读自 `[[army+8]+0x60]`）或起点 `[start+0x6c] == 1`（海上状态）要求目的格 `destTerrain == 1` 且 `[dest+0x6c] == 1`；陆地陆军拒绝 `destTerrain == 1` 或 `[dest+0x6c] == 1`，而河流（地形 `9`，`[dest+0x6c] == 0`）按陆地通行；
  - 地形通行耗费：调用 `GetMoveCost`（`ew_base + 0x001f2cd4`），仅用 `tbnz w0, #0x1f` 排除负值不可通行地形，不改写行动力字段 `[army + 0x4c]`。
- **工单 08 `N0.A#3` & `N1.6.2` 四项条件在代码中的逐条落实地址（N0.2 四项格式）**：
  1. **比较或解引用之前先清掉 `bit 56`**：
     - `vaddr 0x08195468 | file_off 0x02299468 | raw_le 21f84792 | and x1, x1, #0xfeffffffffffffff`
     - `vaddr 0x0819546c | file_off 0x0229946c | raw_le 29dc4092 | and x9, x1, #0xffffffffffffff`
     - `vaddr 0x08195470 | file_off 0x02299470 | raw_le e1031faa | mov x1, xzr`（清位后立即清零 `x1`）。
  2. **目标格从起点格的邻接表 `[area + 32 + dir*8]` 取，不使用 Lua 传进来的值**：
     - `vaddr 0x081954e8 | file_off 0x022994e8 | raw_le 2a830091 | add x10, x25, #0x20`
     - `vaddr 0x081954f0 | file_off 0x022994f0 | raw_le 567978f8 | ldr x22, [x10, x24, lsl #3]`
     - `vaddr 0x081954f4 | file_off 0x022994f4 | raw_le d3de40f2 | ands x19, x22, #0xffffffffffffff`
     - `vaddr 0x08195514 | file_off 0x02299514 | raw_le e9031faa | mov x9, xzr`（匹配命中后连查找键 `x9` 一并清零，后续只用邻接表取出的 `x22` / `x19`）。
  3. **Lua 包装层只接受 `Lua_EW6ReadPointer`（`gb 0x00348800`）返回的指针，且代码洞入口校验顶字节精确为 `0x01`**：
     - Lua 包装层内部仅以 `Lua_EW6ReadPointer(start_area, 32 + dir * 8)` 取邻格并校验 `(ptr >> 56) == 0` 后置 `bit 56 = 1`；
     - 代码洞入口：`vaddr 0x08195410 | file_off 0x02299410 | raw_le 6101c0b6 | tbz x1, #0x38, #0x819543c`，配合 `vaddr 0x08195424 | file_off 0x02299424 | raw_le 29fc79d3 | lsr x9, x1, #0x39` 与 `vaddr 0x08195428 | file_off 0x02299428 | raw_le a90000b5 | cbnz x9, #0x819543c`（及 `mode=2` 分支 `0x08195430..0x08195434`），拒绝任何 `bits 63:57 != 0` 的未去标记 MTE 指针（如 `0xB100...`）。
  4. **模式 5 提交与模式 3（`str x22, [x20, #0xd0]`）合并**：
     - 模式 5 的 `x22`（起点格邻接表读出的原生带标签目标格指针）与模式 3 的 `x22` 一致，由 `vaddr 0x081956a0 | file_off 0x022996a0 | raw_le 0e9bff17 | b #0x817c2d8` 直接跳入原版模式 3 提交块复用 `0x0817c2d8..0x0817c384`。

## 4. 改前字节和改后字节（十六进制）
- **钩子点 `vaddr 0x0817c000`（`file_off 0x021f4000`，4 字节）**：
  - 改前：`{chunks_01[0].before_bytes.hex()}`
  - 改后：`{chunks_01[0].after_bytes.hex()}`
- **代码洞 `vaddr 0x08195400..0x081956ac`（`file_off 0x02299400..0x022996ac`，684 字节）**：
  - 改前：684 字节全 `00`（`00` × 684）
  - 改后：`{chunks_01[1].after_bytes.hex()}`

## 5. 改前和改后的反汇编对比（Capstone 逐条指令）

{format_md_diff_table(rows_01)}

## 6. 代码洞未占用五项证明（`N4.1` 第 6 项）
1. **文件内全零**：基线 `libeuropean-war-6w.so` 在 `file_off 0x02299400..0x022996ac` 共 `{cave01_audit['zero_bytes']}/{cave01_audit['size_bytes']}` 字节均为 `0x00`；
2. **无重定位引用**：扫描 `.rela.dyn` 与 `.rela.plt` 全部条目，指向或加数落入 `0x08195400..0x081956ac` 的条目数为 `{cave01_audit['reloc_hits']}`；
3. **无跨指令分支/ADR 引用**：扫描全库全部可执行 `LOAD` 段共 `{cave01_audit['rx_insns_scanned']}` 条 32 位指令（覆盖 `B`/`BL`/`B.cond`/`CBZ`/`CBNZ`/`TBZ`/`TBNZ`/`ADR`），目标落入 `0x08195400..0x081956ac` 的指令数为 `{cave01_audit['branch_adr_hits']}`；
4. **不在已有函数范围内**：扫描 `.dynsym`/`.symtab` 全部函数符号及 `.eh_frame` 全部 `{cave01_audit['fde_count_checked']}` 个 FDE 区间，重叠数为 `{cave01_audit['fde_overlaps']}`（前序最近 FDE 结束于 `{cave01_audit['prev_fde']}`）；
5. **位于可执行 `LOAD` 段范围内**：属于 `{cave01_audit['load_segment']}`（权限 `RX`）。

## 7. 回退方法与单补丁还原校验
- 回退脚本：`so_patch/revert_01.py`
- 执行命令：`python3 so_patch/revert_01.py build/ag08_so/single_01/libeuropean-war-6w.so /tmp/reverted_01.so`
- 校验结果：单补丁① `.so` MD5 = `{md5_01}`；执行 `revert_01.py` 还原后 MD5 = `{rev1_md5}`，与基线 `4e44472909398fe43dc3e78858adcd5a` 一致（见 `reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt:3`）。

## 8. 离线验证日志与真机边界说明
- **Unicorn 验证脚本**：`tools/unicorn_ag08_patch01_swaparea.py`
- **验证日志**：`reports/offline/AG08_Patch01_unicorn_verify.log` 及 `reports/offline/N5_case01.txt` .. `reports/offline/N5_case18.txt`
  - 方案 A 指针标记与安全套件 `T1..T6`（`0xB4` 标记、`bit 56=1`、`bit 56=0`、MTE `0xB1` 拦截、非相邻格与未映射伪造地址零解引用、空指针）：`6/6` 通过；
  - `N5.5` 全地形/建筑/海陆/礁石/河流/舰船/无将领 `18` 组状态核验：`18/18` 通过；
  - 原版 vs 补丁①模式 `0..3`（含 `canCaracole` 半回旋）`1,200` 例逐返回值 + 全内存写入差分回归：`1200/1200` 通过（不一致数 = `0`）；
  - Lua 层边界与 `knockback.enabled = false` 开关 `L1..L5`：`5/5` 通过。
- **离线模拟边界**：GPU 位移动画平滑度、AI 回合完整帧表现与手机触控交互在纯指令级 Unicorn 中**不能**模拟，已按 `N0.5` / `N1.9` 写入 `reports/AG08_N1_9_全解锁测试存档说明.md` 第 3 项交由 Lucian 在手机上实测。

## 9. 与其他补丁的相互影响
- 补丁①改动 `vaddr 0x0817c000..0x0817c004` 与代码洞 `0x08195400..0x081956ac`；补丁②改动 `0x01e9d4ec..0x01e9e4f8` 与 `0x081c47e0..0x081c47e8`；补丁③改动 `0x001b9694..0x001b9698` 与代码洞 `0x01f18000..0x01f181a4`（读 `0x01f32000`）。三者无共用代码洞、无共用被钩函数，支持任意顺序独立应用或回退。

<!-- ANANKE88 SO-PATCH 01 END -->
"""
    (ROOT / "so_patch/ANANKE88_SOPATCH_01.md").write_text(sopatch_01, encoding="utf-8")

    seg_02_main = describe_load_segment(stock_img, 0x01E9D4EC, 4)
    seg_02_outer = describe_load_segment(stock_img, 0x081C47E0, 8)
    cave02_bef_hex = chunks_02[5].before_bytes.hex()
    cave02_aft_hex = chunks_02[5].after_bytes.hex()
    sopatch_02 = f"""# ANANKE88_SOPATCH_02：村镇簇 `TownVisual` 扩容（512 条 / 2048×2048 贴图 / Style 17..24 → 6..13）

<!-- ANANKE88 SO-PATCH 02 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 02`（补丁②）
- **标题**：`TownVisual` 条数上限 `128→512`、图集坐标上限与 UV 常数 `1024→2048`、建筑风格 `Style 17..24 → TownVisual Style 6..13` 映射。

## 2. 地址范围（虚拟地址与文件偏移）
1. **主段 5 处单指令补丁 + {len(chunks_02[5].after_bytes)} 字节代码洞（所属可执行段 `{seg_02_main}`）**：
   - UV 常数 `1/1024 → 1/2048`：`vaddr 0x{chunks_02[0].vaddr:08x}..0x{chunks_02[0].vaddr+4:08x}`（`file_off 0x{chunks_02[0].file_off:08x}..0x{chunks_02[0].file_off+4:08x}`，4 字节）
   - 条数上限 `128 → 512`：`vaddr 0x{chunks_02[1].vaddr:08x}..0x{chunks_02[1].vaddr+4:08x}`（`file_off 0x{chunks_02[1].file_off:08x}..0x{chunks_02[1].file_off+4:08x}`，4 字节）
   - `X+W` 像素上限 `1024 → 2048`：`vaddr 0x{chunks_02[2].vaddr:08x}..0x{chunks_02[2].vaddr+4:08x}`（`file_off 0x{chunks_02[2].file_off:08x}..0x{chunks_02[2].file_off+4:08x}`，4 字节）
   - `Y+H` 像素上限 `1024 → 2048`：`vaddr 0x{chunks_02[3].vaddr:08x}..0x{chunks_02[3].vaddr+4:08x}`（`file_off 0x{chunks_02[3].file_off:08x}..0x{chunks_02[3].file_off+4:08x}`，4 字节）
   - `RebuildStyleGrid` 风格钳位跳板：`vaddr 0x{chunks_02[4].vaddr:08x}..0x{chunks_02[4].vaddr+4:08x}`（`file_off 0x{chunks_02[4].file_off:08x}..0x{chunks_02[4].file_off+4:08x}`，4 字节）
   - 风格映射代码洞：`vaddr {cave02_audit['cave_vaddr']}`（`file_off {cave02_audit['cave_file_off']}`，{len(chunks_02[5].after_bytes)} 字节 / {len(chunks_02[5].after_bytes)//4} 条指令）
2. **外圈邻格风格范围放宽（所属可执行段 `{seg_02_outer}`）**：
   - `vaddr 0x{chunks_02[6].vaddr:08x}..0x{chunks_02[6].vaddr+8:08x}`（`file_off 0x{chunks_02[6].file_off:08x}..0x{chunks_02[6].file_off+8:08x}`，8 字节 / 2 条指令）

## 3. 改动目的与 4 位掩码不改动依据（对应工单 05 `N7`、工单 08 `N0.A#1`）
- **改动目的**：支持原版 `68` 条 + 新增 8 套古典文明村镇簇（`8 × 15 = 120` 条）合计 `188` 条（上限 `512` 条）及 `2048×2048` `houses.png` 图集，并将 `buildings_hd` / 国家建筑风格 `17..24` 映射为 `TownVisual` 内部风格号 `6..13`，同时严格保持代码洞返回 `0x01e9e1a0` 时寄存器 `w9 = 4` 的原版存活不变量，使原版风格 `1..5` 及非法回退值与基线逐寄存器一致。
- **4 位 Style 掩码够用不改依据（`N7.3`）**：`ew vaddr 0x01e9d6f4 | file_off 0x{stock_img.vaddr_to_file_off(0x01E9D6F4):08x} | raw_le 290d0012 | and w9, w9, #0xf` 使用低 4 位（`0..15`）存放格子的 `TownVisual` 风格号，而原版 `1..5` 与新增 `6..13` 最大值为 `13 <= 15`，全部落在 4 位无符号区间内，无需扩宽位域。

## 4. 改前字节和改后字节（十六进制）
- `0x{chunks_02[0].vaddr:08x}`（`file_off 0x{chunks_02[0].file_off:08x}`）：`{chunks_02[0].before_bytes.hex()}` → `{chunks_02[0].after_bytes.hex()}`
- `0x{chunks_02[1].vaddr:08x}`（`file_off 0x{chunks_02[1].file_off:08x}`）：`{chunks_02[1].before_bytes.hex()}` → `{chunks_02[1].after_bytes.hex()}`
- `0x{chunks_02[2].vaddr:08x}`（`file_off 0x{chunks_02[2].file_off:08x}`）：`{chunks_02[2].before_bytes.hex()}` → `{chunks_02[2].after_bytes.hex()}`
- `0x{chunks_02[3].vaddr:08x}`（`file_off 0x{chunks_02[3].file_off:08x}`）：`{chunks_02[3].before_bytes.hex()}` → `{chunks_02[3].after_bytes.hex()}`
- `0x{chunks_02[4].vaddr:08x}`（`file_off 0x{chunks_02[4].file_off:08x}`）：`{chunks_02[4].before_bytes.hex()}` → `{chunks_02[4].after_bytes.hex()}`
- `{cave02_audit['cave_vaddr']}`（`file_off {cave02_audit['cave_file_off']}`，{len(chunks_02[5].after_bytes)} 字节代码洞）：`{cave02_bef_hex}` → `{cave02_aft_hex}`
- `0x{chunks_02[6].vaddr:08x}..0x{chunks_02[6].vaddr+8:08x}`（`file_off 0x{chunks_02[6].file_off:08x}..0x{chunks_02[6].file_off+8:08x}`，8 字节）：`{chunks_02[6].before_bytes.hex()}` → `{chunks_02[6].after_bytes.hex()}`

## 5. 改前和改后的反汇编对比（Capstone 逐条指令）

{format_md_diff_table(rows_02)}

## 6. 代码洞未占用五项证明（`N4.1` 第 6 项）
1. **文件内全零**：基线 `libeuropean-war-6w.so` 在 `file_off {cave02_audit['cave_file_off']}` 共 `{cave02_audit['zero_bytes']}/{cave02_audit['size_bytes']}` 字节均为 `0x00`；
2. **无重定位引用**：`.rela.dyn` / `.rela.plt` 命中数 = `{cave02_audit['reloc_hits']}`；
3. **无跨指令分支/ADR 引用**：全库 `{cave02_audit['rx_insns_scanned']}` 条 RX 指令扫描命中数 = `{cave02_audit['branch_adr_hits']}`；
4. **不在已有函数范围内**：`.dynsym`/`.symtab` 函数重叠数 = `{cave02_audit['sym_overlaps']}`，`.eh_frame` `{cave02_audit['fde_count_checked']}` 个 FDE 重叠数 = `{cave02_audit['fde_overlaps']}`（前序最近 FDE 为 `{cave02_audit['prev_fde']}`）；
5. **位于可执行 `LOAD` 段范围内**：属于 `{cave02_audit['load_segment']}`（权限 `RX`）。

## 7. 回退方法与单补丁还原校验
- 回退脚本：`so_patch/revert_02.py`
- 执行命令：`python3 so_patch/revert_02.py build/ag08_so/single_02/libeuropean-war-6w.so /tmp/reverted_02.so`
- 校验结果：单补丁② `.so` MD5 = `{md5_02}`；执行 `revert_02.py` 还原后 MD5 = `{rev2_md5}`，与基线 `4e44472909398fe43dc3e78858adcd5a` 一致（见 `reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt:4`）。资源级第一级回退可去掉 `TownVisualSettings.json` 新增 `120` 行保留 `68` 行；全回退恢复原 `1024×1024` `houses.png`、`68` 行 `TownVisualSettings.json` 与原版 `.so`。

## 8. 离线验证日志与真机边界说明
- **Unicorn 验证脚本**：`tools/unicorn_ag08_patch02_townvisual.py`
- **验证日志与离线合成图**：
  - `reports/offline/AG08_Patch02_unicorn_verify.log`：原版 `68` 条表补丁前后顶点与纹素坐标逐字节一致、`188` 条无越界加载、`513` 条与 `X+W=2059 > 2048` 超限拒绝、未改路径 `1,200` 例（`700 + 500`）逐返回值与内存写入零差异；
  - `reports/offline/AG08_Patch02_120slots_uv_anchor.log`：8 套 × 15 格 = `120` 槽位 UV 与中心锚点逐格核验通过；
  - `reports/offline/AG08_Patch02_style_collision_check.log`：国家风格、`buildings_hd` 风格、村镇簇 `TownVisual` 风格三套编号无撞号；
  - `reports/offline/AG08_N7_5_town_style_06_aegean.png` .. `AG08_N7_5_town_style_13_lateroman.png`（8 张并排离线合成图，非游戏截图）。
- **离线模拟边界**：真机 GPU `2048×2048` 纹理采样与战役大地图实景叠放效果在 Unicorn 中**不能**模拟，已写入 `reports/AG08_N1_9_全解锁测试存档说明.md` 第 4 项由 Lucian 在手机上实测。

## 9. 与其他补丁的相互影响
- 补丁②的 7 处区间与补丁①、补丁③在虚拟地址和文件偏移上互不重叠，无共用代码洞，无共用被钩函数。

<!-- ANANKE88 SO-PATCH 02 END -->
"""
    (ROOT / "so_patch/ANANKE88_SOPATCH_02.md").write_text(sopatch_02, encoding="utf-8")

    hook03_seg = describe_load_segment(stock_img, 0x001B9694, 4)
    sopatch_03 = f"""# ANANKE88_SOPATCH_03：地图层朝向箭头与背后 3 格高亮轻量覆层钩子

<!-- ANANKE88 SO-PATCH 03 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 03`（补丁③）
- **标题**：`CEMap::Render` 地面轮廓层末尾轻量覆层钩子（只读 `0x01f32000` `'FACE'` 缓冲区绘制朝向箭头与背后 3 格高亮）。

## 2. 地址范围（虚拟地址与文件偏移）
1. **地图层渲染钩子入口（4 字节 / 1 条指令）**：
   - `vaddr`：`0x{chunks_03[0].vaddr:08x}..0x{chunks_03[0].vaddr+4:08x}`
   - `file_off`：`0x{chunks_03[0].file_off:08x}..0x{chunks_03[0].file_off+4:08x}`
   - 所属可执行段：`{hook03_seg}`
2. **覆层绘制代码洞（{len(chunks_03[1].after_bytes)} 字节 / {len(chunks_03[1].after_bytes)//4} 条指令）**：
   - `vaddr`：`{cave03_audit['cave_vaddr']}`
   - `file_off`：`{cave03_audit['cave_file_off']}`
   - 所属可执行段：`{cave03_audit['load_segment']}`
3. **只读共享缓冲区（不改 `.so` 文件字节，运行期 R+W `.bss` 页）**：
   - `vaddr`：`0x01f32000..0x01f33000`（`4,096` 字节，最多容纳 `508` 条 8 字节绘制项），所属段：`{buf03_seg}`。

## 3. 改动目的与复用函数说明（对应工单 05 `N6.2`–`N6.5`、工单 08 `N0.A#1`）
- **改动目的**：在 `CEMap::Render` 完成地面高亮层（`[CEMap+0x38]` `CLayerOutline`）后、进入单位层（`[CEMap+0x48]`）前，只读扫描 Lua 写入 `ew_base + 0x01f32000` 的 `'FACE'`（`0x46414345`）缓冲区，复用既有 `CAreaManager::GetAreaById`（`0x0024aa90`）与 `[CLayerOutline+0x70]` 已加载的 `boundary_inner.png`（`122×126`，中心锚点 `(61,63)`）对应的 `ecSprite` 方法 `SetZ`（`0x003cfe68`）、`Render`（`0x003cff2c`）、`RenderEx`（`0x003d002c`）、`SetColor`（`0x003d1f2c`）绘制单位朝向箭头（`kind=1`，按 `dir * (pi/3)` 旋转，暖金 `0xFFE4C78D`）和背后 3 格高亮（`kind=2`，绯红半透明 `0xB0FF5040`），并在退出前将 `ecSprite` 顶点色恢复为 `0xFFFFFFFF` 并补执行原指令 `ldr x0, [x19, #0x48]` 返回 `0x001b9698`。
- **零分配 / 零调 Lua 约束**：代码洞内无 `malloc`/`new`、无纹理重加载、无任何 Lua VM 调用；当缓冲区未初始化（`magic != 'FACE'`）、`count == 0` 或配置开关 `flags & 3 == 0`（bit 0 = `facing.arrow`，bit 1 = `facing.rear_highlight`）时，9 条指令快速直通退出，不建栈、不改任何非易失寄存器或内存。

## 4. 改前字节和改后字节（十六进制）
- **钩子点 `vaddr 0x{chunks_03[0].vaddr:08x}`（`file_off 0x{chunks_03[0].file_off:08x}`，4 字节）**：
  - 改前：`{chunks_03[0].before_bytes.hex()}`
  - 改后：`{chunks_03[0].after_bytes.hex()}`
- **代码洞 `vaddr {cave03_audit['cave_vaddr']}`（`file_off {cave03_audit['cave_file_off']}`，{len(chunks_03[1].after_bytes)} 字节）**：
  - 改前：{len(chunks_03[1].after_bytes)} 字节全 `00`（`00` × {len(chunks_03[1].after_bytes)}）
  - 改后：`{chunks_03[1].after_bytes.hex()}`

## 5. 改前和改后的反汇编对比（Capstone 逐条指令）

{format_md_diff_table(rows_03)}

## 6. 代码洞未占用五项证明（`N4.1` 第 6 项）
1. **文件内全零**：基线 `libeuropean-war-6w.so` 在 `file_off {cave03_audit['cave_file_off']}` 共 `{cave03_audit['zero_bytes']}/{cave03_audit['size_bytes']}` 字节均为 `0x00`；
2. **无重定位引用**：`.rela.dyn` / `.rela.plt` 命中数 = `{cave03_audit['reloc_hits']}`；
3. **无跨指令分支/ADR 引用**：全库 `{cave03_audit['rx_insns_scanned']}` 条 RX 指令扫描命中数 = `{cave03_audit['branch_adr_hits']}`；
4. **不在已有函数范围内**：`.dynsym`/`.symtab` 函数重叠数 = `{cave03_audit['sym_overlaps']}`，`.eh_frame` `{cave03_audit['fde_count_checked']}` 个 FDE 重叠数 = `{cave03_audit['fde_overlaps']}`（前序最近 FDE 为 `{cave03_audit['prev_fde']}`）；
5. **位于可执行 `LOAD` 段范围内**：属于 `{cave03_audit['load_segment']}`（权限 `RX`）。

## 7. 回退方法与单补丁还原校验
- 回退脚本：`so_patch/revert_03.py`
- 执行命令：`python3 so_patch/revert_03.py build/ag08_so/single_03/libeuropean-war-6w.so /tmp/reverted_03.so`
- 校验结果：单补丁③ `.so` MD5 = `{md5_03}`；执行 `revert_03.py` 还原后 MD5 = `{rev3_md5}`，与基线 `4e44472909398fe43dc3e78858adcd5a` 一致（见 `reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt:5`）。补丁回退或将 `facing.arrow` / `facing.rear_highlight` 设为 `false` 后，Lua 朝向与背击伤害计算照常运行，仅不绘制地图层箭头与高亮。

## 8. 离线验证日志与真机边界说明
- **Unicorn 验证脚本**：`tools/unicorn_ag08_patch03_overlay.py`
- **验证日志与离线合成图**：
  - `reports/offline/AG08_Patch03_unicorn_verify.log`：空缓冲区/未初始化/双开关关闭 `1,100` 例原版 vs 补丁③逐返回值与全内存写入零差异；`dir = 0..5` 全部 6 个朝向发出的绘制调用序列（坐标、颜色、旋转角）与 Lua `rear_cells(dir)` 输出逐格一致；单开关独立控制与越界/无效格跳过核验通过；
  - `reports/offline/AG08_N6_5_facing_dir_0.png` .. `AG08_N6_5_facing_dir_5.png`（6 张以原版 `boundary_inner.png` 为占位的战场坐标离线合成图，非游戏截图）。
- **离线模拟边界**：真机 GL 镜头缩放滚动下的视觉遮挡层次与开关切换体感在 Unicorn 中**不能**模拟，已写入 `reports/AG08_N1_9_全解锁测试存档说明.md` 第 5 项由 Lucian 在手机上实测。

## 9. 与其他补丁的相互影响
- 补丁③改动 `0x001b9694` 与代码洞 `{cave03_audit['cave_vaddr']}`（读 `.bss` `0x01f32000`），与补丁①、补丁②无任何地址重叠或函数交叉，可独立应用或回退。

<!-- ANANKE88 SO-PATCH 03 END -->
"""
    (ROOT / "so_patch/ANANKE88_SOPATCH_03.md").write_text(sopatch_03, encoding="utf-8")

    # 7. Write CHANGES.md & KEYS.md (工单 05 N4.4 & N7.3)
    changes_md = f"""# CHANGES.md — ANANKE Purgatory 12.9 原生层获准补丁变更台账

基线 `so/libeuropean-war-6w.so` MD5：`{STOCK_SO_MD5}`（`36,404,778` 字节）
三补丁叠加版 `combined_123/libeuropean-war-6w.so` MD5：`{md5_123}`（SHA-256：`{sha256_123}`）
`so/libgreenbox.so` MD5：`a4d433f6c08235c8616e95a50129ce55`（零改动）
`so/libew6buff.so` MD5：`ccd5b49294dbf08b7b774d89382a983d`（零改动）

---

<!-- ANANKE88 SO-PATCH 01 BEGIN -->
## ANANKE88 SO-PATCH 01：`SwapArea` 1 格击退模式 4 / 5 与方案 A `bit 56` 通道
- **修改地址**：
  - 入口跳板：`vaddr 0x{chunks_01[0].vaddr:08x}..0x{chunks_01[0].vaddr+4:08x}`（`file_off 0x{chunks_01[0].file_off:08x}..0x{chunks_01[0].file_off+4:08x}`，4 字节）
  - 代码洞：`vaddr {cave01_audit['cave_vaddr']}`（`file_off {cave01_audit['cave_file_off']}`，{len(chunks_01[1].after_bytes)} 字节）
- **单补丁版 MD5**：`{md5_01}`
- **改动目的**：工单 05 `N5` 及工单 08 `N0.A#3` 放行的 1 格击退可推性检查（模式 4）与位移刷新（模式 5），落实先清 `bit 56`、目标格仅取自 `[startArea + 32 + dir*8]`、仅接受 `Lua_EW6ReadPointer` 顶字节 `0x01` 隧道指针及复用模式 3 `0x0817c2d8` 提交块四项约束。
- **回退方法**：`python3 so_patch/revert_01.py <patched.so> <reverted.so>`（还原后 MD5 = `{STOCK_SO_MD5}`）。
- **验证日志**：`reports/offline/AG08_Patch01_unicorn_verify.log`、`reports/offline/N5_case01.txt`..`N5_case18.txt`、`reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt`。
<!-- ANANKE88 SO-PATCH 01 END -->

---

<!-- ANANKE88 SO-PATCH 02 BEGIN -->
## ANANKE88 SO-PATCH 02：村镇簇 `TownVisual` 512 条 / 2048px / Style 17..24 → 6..13
- **修改地址**：
  - 单指令常数放宽：`vaddr 0x{chunks_02[0].vaddr:08x}`、`0x{chunks_02[1].vaddr:08x}`、`0x{chunks_02[2].vaddr:08x}`、`0x{chunks_02[3].vaddr:08x}`（`file_off 0x{chunks_02[0].file_off:08x}`、`0x{chunks_02[1].file_off:08x}`、`0x{chunks_02[2].file_off:08x}`、`0x{chunks_02[3].file_off:08x}`，各 4 字节）
  - 风格映射跳板与代码洞：`vaddr 0x{chunks_02[4].vaddr:08x}`（`file_off 0x{chunks_02[4].file_off:08x}`，4 字节）→ 代码洞 `vaddr {cave02_audit['cave_vaddr']}`（`file_off {cave02_audit['cave_file_off']}`，{len(chunks_02[5].after_bytes)} 字节）
  - 外圈邻格风格上限：`vaddr 0x{chunks_02[6].vaddr:08x}..0x{chunks_02[6].vaddr+8:08x}`（`file_off 0x{chunks_02[6].file_off:08x}..0x{chunks_02[6].file_off+8:08x}`，8 字节）
- **单补丁版 MD5**：`{md5_02}`
- **改动目的**：工单 05 `N7` 及工单 08 `N0.A#1` 放行的 8 套新村镇簇扩容（条数 `128→512`、贴图尺寸 `1024→2048`、`buildings_hd` 风格 `17..24` 映射至 `TownVisual` 风格 `6..13`）。
- **回退方法**：`python3 so_patch/revert_02.py <patched.so> <reverted.so>`（还原后 MD5 = `{STOCK_SO_MD5}`）。
- **验证日志**：`reports/offline/AG08_Patch02_unicorn_verify.log`、`reports/offline/AG08_Patch02_120slots_uv_anchor.log`、`reports/offline/AG08_Patch02_style_collision_check.log`。
<!-- ANANKE88 SO-PATCH 02 END -->

---

<!-- ANANKE88 SO-PATCH 03 BEGIN -->
## ANANKE88 SO-PATCH 03：地图层朝向箭头与背后 3 格高亮轻量覆层钩子
- **修改地址**：
  - 入口跳板：`vaddr 0x{chunks_03[0].vaddr:08x}..0x{chunks_03[0].vaddr+4:08x}`（`file_off 0x{chunks_03[0].file_off:08x}..0x{chunks_03[0].file_off+4:08x}`，4 字节）
  - 代码洞：`vaddr {cave03_audit['cave_vaddr']}`（`file_off {cave03_audit['cave_file_off']}`，{len(chunks_03[1].after_bytes)} 字节；只读共享 `.bss` 缓冲区 `vaddr 0x01f32000..0x01f33000`）
- **单补丁版 MD5**：`{md5_03}`
- **改动目的**：工单 05 `N6.2` 及工单 08 `N0.A#1` 放行的地图地面层朝向箭头与背后 3 格高亮渲染钩子。
- **回退方法**：`python3 so_patch/revert_03.py <patched.so> <reverted.so>`（还原后 MD5 = `{STOCK_SO_MD5}`）。
- **验证日志**：`reports/offline/AG08_Patch03_unicorn_verify.log`。
<!-- ANANKE88 SO-PATCH 03 END -->
"""
    (ROOT / "CHANGES.md").write_text(changes_md, encoding="utf-8")

    keys_md = """# KEYS.md — ANANKE 原生补丁模式号、覆层缓冲区与风格映射调用约定登记表

## 1. `SwapArea` 新模式号与方案 A Lua 调用约定（`ANANKE88 SO-PATCH 01`，工单 05 `N5` / 工单 08 `N0.A#3`）

### 1.1 原生 C/ARM64 直调约定（入口 `ew_base + 0x01ddf0dc` → `0x0817c000`）
- `int SwapArea(CUnitArmy* army /*x0*/, CUnitArea* destArea /*x1*/, int mode /*w2*/)`
  - `mode = 0`：原版相邻双单位换位可执行性检查（行为未改）
  - `mode = 1`：原版相邻双单位换位执行（行为未改）
  - `mode = 2`：原版 2 格直线冲锋/半回旋（`canCaracole`）目标格检查（当 `x1` 顶字节 `!= 0x01` 时行为未改）
  - `mode = 3`：原版 2 格直线冲锋/半回旋执行（当 `x1` 顶字节 `!= 0x01` 时行为未改）
  - `mode = 4`（新增）：1 格击退可推性检查（检查与起点格 1 格相邻、同图有效、空置、无任何建筑 `GetBuildingType == 0`、海陆/礁石/河流相符、`GetMoveCost >= 0`，不扣行动力；可推返回 `1`，被挡返回 `0`）
  - `mode = 5`（新增）：1 格击退执行（先执行 `mode = 4` 全部检查，通过后将邻接表原生带标签目标格指针 `x22` 移入 `[army + 0xd0]` 并刷新占格、归属 `0x001f1bfc`、单位视觉 `0x001959ec`、双格地图 `0x001bc2a4`，不扣行动力、不改已行动状态、不改朝向，返回 `1`）

### 1.2 Lua 侧方案 A 隧道约定（`libgreenbox.so` 零改动）
- `dest_clean = Lua_EW6ReadPointer(start_area_ptr, 32 + push_dir * 8)`（必须来自 `gb 0x00348800`，满足 `dest_clean >= 0x10000`、`(dest_clean & 7) == 0` 且 `(dest_clean >> 56) == 0`）
- `dest_tagged = dest_clean | (1 << 56)`（顶字节精确为 `0x01`）
- 检查调用：`Lua_EW6SwapArea(army_ptr, dest_tagged, 2)` → 代码洞路由至模式 4
- 执行调用：`Lua_EW6SwapArea(army_ptr, dest_tagged, 3)` → 代码洞路由至模式 5

---

## 2. 村镇簇 `TownVisual` 风格号与 `buildings_hd` 风格映射表（`ANANKE88 SO-PATCH 02`，工单 05 `N7.3`）

| 文明 / 建筑簇名称 | 国家 / `buildings_hd` Style 编号 | `TownVisualSettings.json` Style 编号 | 映射公式（代码洞 `ew 0x01e9e4c4`） |
|---|---|---|---|
| 原版西欧 / 东欧 / 中东 / 东亚 / 美洲（5 套） | `1 .. 5` | `1 .. 5` | `w27 = style`（原样保留） |
| 爱琴青铜（Aegean Bronze） | `17` | `6` | `w27 = style - 11` |
| 希腊城邦（Hellenic Polis） | `18` | `7` | `w27 = style - 11` |
| 罗马共和与帝国（Roman Classical） | `19` | `8` | `w27 = style - 11` |
| 两河与波斯近东（Near East） | `20` | `9` | `w27 = style - 11` |
| 埃及尼罗河（Nile Egypt） | `21` | `10` | `w27 = style - 11` |
| 迦太基布匿（Punic North Africa） | `22` | `11` | `w27 = style - 11` |
| 凯尔特与日耳曼部族（Celtic-Germanic Tribal） | `23` | `12` | `w27 = style - 11` |
| 晚期罗马与拜占庭前夜（Late Roman） | `24` | `13` | `w27 = style - 11` |
| 其余未定义风格号 | 任意非 `1..5, 17..24` 值 | `1` | 回退默认风格 `1`（与原版一致） |

---

## 3. 地图层朝向与背后 3 格覆层缓冲区 ABI（`ANANKE88 SO-PATCH 03`，工单 05 `N6.2`）

- **缓冲区虚拟地址**：`ew_base + 0x01f32000`（`4,096` 字节页对齐 R+W `.bss` 区，Lua 通过 `Lua_LoadELFMemoryBase` + 写内存接口填充，原生钩子 `ew 0x001b9694 → 0x01f18000` 只读消费）：
  - `+0x00`（`uint32`）：魔数 `0x46414345`（ASCII `'FACE'`，小端字节 `45 43 41 46`）；不等于该值时钩子直接跳过。
  - `+0x04`（`uint32`）：当前有效条目数 `count`（原生侧自动钳位 `<= 508`；`0` 时直接跳过）。
  - `+0x08`（`uint32`）：开关掩码 `flags`：
    - `bit 0`（`0x1`）：`facing.arrow`（`1` = 绘制朝向箭头，`0` = 关闭朝向箭头）
    - `bit 1`（`0x2`）：`facing.rear_highlight`（`1` = 绘制背后 3 格高亮，`0` = 关闭背后 3 格高亮）
  - `+0x0c`（`uint32`）：保留字段（填 `0`）。
  - `+0x10 + i * 8`（`0 <= i < count`，每项 `8` 字节）：
    - `+0x00`（`int32`）：地图格 `area_id`（传给 `CAreaManager::GetAreaById(mgr, area_id)`）
    - `+0x04`（`uint32`）：打包属性 `packed`：
      - `bits [7:0]`：`kind`（`1` = 朝向箭头，顶点色 `0xFFE4C78D`；`2` = 背后 3 格高亮，顶点色 `0xB0FF5040`）
      - `bits [15:8]`：`dir`（`0..5`，仅 `kind == 1` 使用，旋转角 `rot_rad = dir * 1.04719755f`）
      - `bits [31:16]`：保留（填 `0`）。
"""
    (ROOT / "KEYS.md").write_text(keys_md, encoding="utf-8")

    print("=== build_ag08_n1_10_deliverables.py COMPLETED ===")
    print(f"single_01 MD5    : {md5_01}")
    print(f"single_02 MD5    : {md5_02}")
    print(f"single_03 MD5    : {md5_03}")
    print(f"combined_123 MD5 : {md5_123}")
    print(f"resigned APK SHA : {apk_sha256}")


if __name__ == "__main__":
    main()
