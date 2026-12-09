#!/usr/bin/env python3
"""ANANKE88 SO-PATCH 02 (工单 05 N7 / 工单 08 N0.A & N1.10): TownVisual 512 entries, 2048x2048 atlas & Style 17..24 -> 6..13."""
from __future__ import annotations

import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "so_patch"))
sys.path.insert(0, str(ROOT / "tools"))

from patch_common import (
    PatchChunk,
    STOCK_SO_MD5,
    STOCK_SO_PATH,
    apply_chunks,
    assemble_arm64_at,
    encode_b,
    format_chunk_diff_rows,
    md5_bytes,
    revert_chunks,
)
from unicorn_ew6_helper import ElfImage, parse_elf_image

CAVE_02_VADDR = 0x01E9E4C4


def get_patch_02_chunks(stock_img: ElfImage) -> list[PatchChunk]:
    def raw_at(va: int, n: int = 4) -> tuple[int, bytes]:
        foff = stock_img.vaddr_to_file_off(va)
        if foff is None:
            raise ValueError(f"Unmapped vaddr 0x{va:08x}")
        return foff, stock_img.raw[foff : foff + n]

    # 1. UV constant 1/1024.0f (0x3a800000) -> 1/2048.0f (0x3a000000) at 0x01e9d4ec
    foff_uv, bef_uv = raw_at(0x01E9D4EC, 4)
    aft_uv = assemble_arm64_at(0x01E9D4EC, ["mov w8, #0x3a000000"])

    # 2. Entry count limit 1..128 (#0x7f) -> 1..512 (#0x1ff) at 0x01e9dcfc
    foff_cnt, bef_cnt = raw_at(0x01E9DCFC, 4)
    aft_cnt = assemble_arm64_at(0x01E9DCFC, ["cmp w8, #0x1ff"])

    # 3. X+W coordinate upper bound 1024 (#0x400) -> 2048 (#0x800) at 0x01e9de28
    foff_x, bef_x = raw_at(0x01E9DE28, 4)
    aft_x = assemble_arm64_at(0x01E9DE28, ["cmp w9, #0x800"])

    # 4. Y+H coordinate upper bound 1024 (#0x400) -> 2048 (#0x800) at 0x01e9de34
    foff_y, bef_y = raw_at(0x01E9DE34, 4)
    aft_y = assemble_arm64_at(0x01E9DE34, ["cmp w8, #0x800"])

    # 5 & 6. Style clamp #1 at 0x01e9e190 -> cave 0x01e9e4c4 (preserving live w9 = 4 for 0x01e9e1a4)
    foff_s1, bef_s1 = raw_at(0x01E9E190, 4)
    aft_s1 = encode_b(0x01E9E190, CAVE_02_VADDR)

    cave_asm = [
        "sub w9, w8, #1",
        "cmp w9, #4",
        "b.ls 1f",
        "sub w9, w8, #17",
        "cmp w9, #7",
        "b.hi 2f",
        "sub w27, w8, #11",
        "mov w9, #4",
        "b ret_01e9e1a0",
        "1:",
        "mov w27, w8",
        "mov w9, #4",
        "b ret_01e9e1a0",
        "2:",
        "mov w27, #1",
        "mov w9, #4",
        "b ret_01e9e1a0",
    ]
    aft_cave = assemble_arm64_at(CAVE_02_VADDR, cave_asm, symbols={"ret_01e9e1a0": 0x01E9E1A0})
    foff_cave, bef_cave = raw_at(CAVE_02_VADDR, len(aft_cave))
    if any(b != 0 for b in bef_cave):
        raise ValueError("Patch 02 cave 0x01e9e4c4 is not zero-filled in baseline .so")

    # 7. Style clamp #2 (outer ring 0x081c47e0..0x081c47e4): accept low-4-bit TownVisual styles 1..13
    foff_s2, bef_s2 = raw_at(0x081C47E0, 8)
    aft_s2 = assemble_arm64_at(0x081C47E0, ["sub w9, w9, #0xe", "cmn w9, #0xd"])

    return [
        PatchChunk("②", "TownVisual UV 1/1024 -> 1/2048", 0x01E9D4EC, foff_uv, bef_uv, aft_uv),
        PatchChunk("②", "TownVisual entry cap 128 -> 512", 0x01E9DCFC, foff_cnt, bef_cnt, aft_cnt),
        PatchChunk("②", "TownVisual X+W cap 1024 -> 2048", 0x01E9DE28, foff_x, bef_x, aft_x),
        PatchChunk("②", "TownVisual Y+H cap 1024 -> 2048", 0x01E9DE34, foff_y, bef_y, aft_y),
        PatchChunk("②", "RebuildStyleGrid jump to style mapper cave", 0x01E9E190, foff_s1, bef_s1, aft_s1),
        PatchChunk("②", "RebuildStyleGrid style mapper code cave", CAVE_02_VADDR, foff_cave, bef_cave, aft_cave, is_cave=True),
        PatchChunk("②", "Outer-ring TownVisual style range 1..5 -> 1..13", 0x081C47E0, foff_s2, bef_s2, aft_s2),
    ]


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--in-so", type=Path, default=STOCK_SO_PATH)
    ap.add_argument("--out-so", type=Path, required=True)
    args = ap.parse_args()

    stock_img = parse_elf_image("libeuropean-war-6w.so", STOCK_SO_PATH.read_bytes(), 0x10000000)
    chunks = get_patch_02_chunks(stock_img)
    patched = apply_chunks(args.in_so.read_bytes(), chunks)
    args.out_so.parent.mkdir(parents=True, exist_ok=True)
    args.out_so.write_bytes(patched)
    reverted = revert_chunks(patched, chunks)
    print(f"Applied Patch 02 -> {args.out_so} (md5={md5_bytes(patched)}, roundtrip_revert_md5={md5_bytes(reverted)})")


if __name__ == "__main__":
    main()
