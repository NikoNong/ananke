#!/usr/bin/env python3
"""Generate AG08 N1.8 complete N0.2 disassembly evidence for layout.xml, data/ui/layout.xml, and data/layout.xml."""
from __future__ import annotations

import hashlib
import struct
import sys
import zipfile
from pathlib import Path

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from unicorn_ew6_helper import format_n02_line, parse_elf_image
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va


def main() -> None:
    so_path = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
    gb_path = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"
    apk_path = ROOT / "vendor/stock/ttzl12.9_stock.apk"

    raw_ew = so_path.read_bytes()
    raw_gb = gb_path.read_bytes()
    ew = parse_elf_image("libeuropean-war-6w.so", raw_ew, 0x10000000)

    lines = [
        "=== AG08 N1.8: layout.xml / data/ui/layout.xml / data/layout.xml XREFS & LOOKUP ORDER (N0.2 FORMAT) ===",
        f"libeuropean-war-6w.so md5={hashlib.md5(raw_ew).hexdigest()}",
        f"libgreenbox.so        md5={hashlib.md5(raw_gb).hexdigest()}",
        "",
        "--- [1] Exact String Locations Across libeuropean-war-6w.so & libgreenbox.so ---",
    ]

    for img_name, raw, img in (("libeuropean-war-6w.so", raw_ew, ew), ("libgreenbox.so", raw_gb, None)):
        for s in (b"data/ui/layout.xml\x00", b"data/layout.xml\x00", b"ui/layout.xml\x00", b"layout.xml\x00"):
            pos = 0
            found = []
            while True:
                idx = raw.find(s, pos)
                if idx < 0:
                    break
                pos = idx + 1
                # Also note substring matches vs exact null-bounded start
                prev = raw[idx - 1 : idx] if idx > 0 else b"\x00"
                vas = []
                if img is not None:
                    vas = [
                        seg_va + (idx - seg_off)
                        for seg_va, _, seg_off, seg_fsz, _ in img.loads
                        if seg_off <= idx < seg_off + seg_fsz
                    ]
                found.append((idx, prev, vas))
            lines.append(f"  {img_name} query {s[:-1].decode()!r}: {len(found)} raw byte matches")
            for idx, prev, vas in found:
                va_str = ", ".join(f"0x{v:08x}" for v in vas) if vas else "n/a"
                seg_str = ew.segment_desc_for_vaddr(vas[0]) if vas else "n/a"
                lines.append(
                    f"    file_off 0x{idx:08x} | vaddr {va_str} | prev_byte={prev!r} | {seg_str}"
                )

    lines.extend(["", "--- [2] APK Presence & SHA-256 of Candidate layout.xml Paths in ttzl12.9_stock.apk ---"])
    with zipfile.ZipFile(apk_path, "r") as zf:
        guard = zf.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        stock_pub = Ed25519PublicKey.from_public_bytes(elf_va(guard, 0x13B0, 32))
        names = set(zf.namelist())
        for cand in (
            "assets/layout.xml",
            "assets/ui/layout.xml",
            "assets/data/layout.xml",
            "assets/data/ui/layout.xml",
            "assets/assets/layout.xml",
            "assets/cg/layout.xml",
        ):
            if cand in names:
                b = zf.read(cand)
                sealed = b.startswith(b"EW6GRD1\x00")
                plain = decrypt_ew6grd1(b, cand[len("assets/") :], chacha_key, stock_pub) if sealed else b
                lines.append(
                    f"  {cand}: PRESENT | sealed={sealed} | plain_bytes={len(plain)} | sha256={hashlib.sha256(plain).hexdigest()}"
                )
            else:
                lines.append(f"  {cand}: ABSENT in stock APK")

    def dump_range(title: str, start_va: int, end_va: int) -> None:
        lines.append("")
        lines.append(f"--- {title} ({ew.segment_desc_for_vaddr(start_va)}) ---")
        for va in range(start_va, end_va, 4):
            lines.append(format_n02_line(ew, va))

    dump_range("[3] Engine UI Loader Passing 'layout.xml' (0x006e9ef8) at 0x001dcc48..0x001dcc90", 0x001DCC48, 0x001DCC90)
    dump_range("[4] AAssetManager_open PLT Intercept at 0x0015b2a0", 0x0015B298, 0x0015B2B0)
    dump_range("[5] Canonicalizer 0x06f0cb50..0x06f0cc0c (maps ui/layout.xml, data/layout.xml, data/ui/layout.xml -> layout.xml)", 0x06F0CB50, 0x06F0CC10)
    dump_range("[6] Hooked AAssetManager_open Wrapper 0x06f0cc10..0x06f0cf44 (Lookup Order Proof)", 0x06F0CC10, 0x06F0CF48)
    dump_range("[7] Secondary Wrapper 0x06f0d060..0x06f0d078 & Trampoline 0x06f09bb4..0x06f09bbc", 0x06F0D060, 0x06F0D078)
    dump_range("[8] Trampoline 0x06f09bb4..0x06f09bbc", 0x06F09BB4, 0x06F09BBC)
    dump_range("[9] Asset File Reader 0x003665e8..0x00366660 & 0x017a3de8..0x017a3e18", 0x003665E8, 0x00366660)
    dump_range("[10] Caller 0x017a3de8..0x017a3e18", 0x017A3DE8, 0x017A3E18)

    out_path = ROOT / "reports/ag08_evidence/N1_8_layout_override_disasm.txt"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Wrote {out_path} ({len(lines)} lines)")


if __name__ == "__main__":
    main()
