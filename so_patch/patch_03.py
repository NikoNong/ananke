#!/usr/bin/env python3
"""ANANKE88 SO-PATCH 03 (工单 05 N6 / 工单 08 N0.A & N1.10): Map-layer facing arrow & rear-3-cell highlight overlay hook."""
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
    md5_bytes,
    revert_chunks,
)
from unicorn_ew6_helper import ElfImage, parse_elf_image

HOOK_03_VADDR = 0x001B9694
RET_03_VADDR = 0x001B9698
CAVE_03_VADDR = 0x01F18000
BUF_03_VADDR = 0x01F32000


def get_patch_03_chunks(stock_img: ElfImage) -> list[PatchChunk]:
    def raw_at(va: int, n: int = 4) -> tuple[int, bytes]:
        foff = stock_img.vaddr_to_file_off(va)
        if foff is None:
            raise ValueError(f"Unmapped vaddr 0x{va:08x}")
        return foff, stock_img.raw[foff : foff + n]

    foff_hook, bef_hook = raw_at(HOOK_03_VADDR, 4)
    aft_hook = encode_b(HOOK_03_VADDR, CAVE_03_VADDR)

    # Buffer at 0x01f32000 (page 0x01f32000, page_off 0):
    #   +0x00: uint32 magic == 0x46414345 ('FACE')
    #   +0x04: uint32 count (0..508)
    #   +0x08: uint32 flags (bit 0 = facing.arrow, bit 1 = facing.rear_highlight)
    #   +0x0c: uint32 reserved
    #   +0x10 + i*8: int32 area_id, uint32 packed (bits[7:0]=kind 1=arrow/2=rear, bits[15:8]=dir 0..5)
    cave_asm = [
        # Fast path: check magic, count, flags using only scratch x8, w9, w10 (zero stack/callee touches)
        "adrp x8, buf_01f32000",
        "ldp w9, w10, [x8]",            # w9 = magic, w10 = count
        "mov w11, #0x4345",
        "movk w11, #0x4641, lsl #16",   # 0x46414345 ('FACE')
        "cmp w9, w11",
        "b.ne .Lfast_exit",
        "cbz w10, .Lfast_exit",
        "ldr w11, [x8, #8]",            # w11 = flags
        "ands w11, w11, #3",
        "b.eq .Lfast_exit",

        # Active path: save callee-saved GPRs (including x27/x28 for saved color) & FP d8..d15
        "sub sp, sp, #0xa0",
        "stp x29, x30, [sp, #0x00]",
        "stp x19, x20, [sp, #0x10]",
        "stp x21, x22, [sp, #0x20]",
        "stp x23, x24, [sp, #0x30]",
        "stp x25, x26, [sp, #0x40]",
        "stp x27, x28, [sp, #0x50]",
        "stp d8,  d9,  [sp, #0x60]",
        "stp d10, d11, [sp, #0x70]",
        "stp d12, d13, [sp, #0x80]",
        "stp d14, d15, [sp, #0x90]",

        # Clamp count <= 508 (max entries in 4096B page)
        "mov w9, #508",
        "cmp w10, w9",
        "csel w22, w10, w9, ls",        # w22 = clamped count
        "mov w24, w11",                 # w24 = flags & 3
        "add x21, x8, #0x10",           # x21 = entry cursor

        # Fetch [CEMap+0x38] (CLayerOutline*) -> [outline+0x70] (boundary_inner ecSprite*) and [CEMap+0x1e0] (CAreaManager*)
        "ldr x8, [x19, #0x38]",
        "cbz x8, .Lrestore_exit",
        "ldr x20, [x8, #0x70]",         # x20 = ecSprite* boundary_inner.png
        "cbz x20, .Lrestore_exit",
        "ldr x25, [x19, #0x1e0]",       # x25 = CAreaManager*
        "cbz x25, .Lrestore_exit",

        # Save entry sprite vertex 0 color [x20 + 0x5c] in w27 before any SetColor call (N1.4.2)
        "ldr w27, [x20, #0x5c]",

        # SetZ(sprite, 0.0f) once for ground layer
        "mov x0, x20",
        "fmov s0, wzr",
        "bl fn_ecSprite_SetZ",

        "mov w26, wzr",                 # w26 = loop index i
        ".Lloop:",
        "cmp w26, w22",
        "b.hs .Ldone_loop",
        "ldp w1, w23, [x21], #8",       # w1 = area_id, w23 = packed
        "add w26, w26, #1",

        "and w8, w23, #0xff",           # w8 = kind (1=arrow, 2=rear)
        "cmp w8, #1",
        "b.eq .Lcheck_arrow",
        "cmp w8, #2",
        "b.ne .Lloop",
        # kind == 2: check bit 1 (facing.rear_highlight)
        "tbz w24, #1, .Lloop",
        "b .Lfetch_area",

        ".Lcheck_arrow:",
        "tbz w24, #0, .Lloop",
        "ubfx w9, w23, #8, #8",         # w9 = dir
        "cmp w9, #5",
        "b.hi .Lloop",

        ".Lfetch_area:",
        "mov x0, x25",
        "bl fn_CAreaMgr_GetAreaById",   # returns x0 = CArea* or 0
        "cbz x0, .Lloop",
        "ldrb w8, [x0, #0x14]",         # [CArea + 0x14] valid flag
        "cbz w8, .Lloop",
        "ldp w8, w9, [x0, #0x0c]",      # w8 = world_x, w9 = world_y
        "scvtf s8, w8",
        "scvtf s9, w9",

        "and w8, w23, #0xff",
        "cmp w8, #2",
        "b.eq .Ldraw_rear",

        # Draw facing arrow (kind == 1): SetColor(0xFFE4C78D, -1) + RenderEx(x, y, dir*(pi/3), 1.0, 1.0)
        "mov x0, x20",
        "mov w1, #0xc78d",
        "movk w1, #0xffe4, lsl #16",
        "mov w2, #-1",
        "bl fn_ecSprite_SetColor",

        "ubfx w9, w23, #8, #8",
        "ucvtf s2, w9",
        "mov w8, #0x0a92",
        "movk w8, #0x3f86, lsl #16",    # 0x3f860a92 = 1.04719755f (pi / 3 = 60 deg)
        "fmov s3, w8",
        "fmul s2, s2, s3",              # s2 = rot_rad
        "fmov s0, s8",
        "fmov s1, s9",
        "fmov s3, #1.0",
        "fmov s4, #1.0",
        "mov x0, x20",
        "bl fn_ecSprite_RenderEx",
        "b .Lloop",

        ".Ldraw_rear:",
        # Draw rear highlight (kind == 2): SetColor(0xB0FF5040, -1) + Render(x, y)
        "mov x0, x20",
        "mov w1, #0x5040",
        "movk w1, #0xb0ff, lsl #16",
        "mov w2, #-1",
        "bl fn_ecSprite_SetColor",

        "fmov s0, s8",
        "fmov s1, s9",
        "mov x0, x20",
        "bl fn_ecSprite_Render",
        "b .Lloop",

        ".Ldone_loop:",
        # Restore sprite vertex color to exact saved entry value w27 (N1.4.2)
        "mov x0, x20",
        "mov w1, w27",
        "mov w2, #-1",
        "bl fn_ecSprite_SetColor",

        ".Lrestore_exit:",
        "ldp d14, d15, [sp, #0x90]",
        "ldp d12, d13, [sp, #0x80]",
        "ldp d10, d11, [sp, #0x70]",
        "ldp d8,  d9,  [sp, #0x60]",
        "ldp x27, x28, [sp, #0x50]",
        "ldp x25, x26, [sp, #0x40]",
        "ldp x23, x24, [sp, #0x30]",
        "ldp x21, x22, [sp, #0x20]",
        "ldp x19, x20, [sp, #0x10]",
        "ldp x29, x30, [sp, #0x00]",
        "add sp, sp, #0xa0",

        ".Lfast_exit:",
        "ldr x0, [x19, #0x48]",         # original displaced instruction at 0x001b9694
        "b ret_001b9698",
    ]
    syms = {
        "buf_01f32000": BUF_03_VADDR,
        "ret_001b9698": RET_03_VADDR,
        "fn_CAreaMgr_GetAreaById": 0x0024AA90,
        "fn_ecSprite_SetZ": 0x003CFE68,
        "fn_ecSprite_Render": 0x003CFF2C,
        "fn_ecSprite_RenderEx": 0x003D002C,
        "fn_ecSprite_SetColor": 0x003D1F2C,
    }
    aft_cave = assemble_arm64_at(CAVE_03_VADDR, cave_asm, symbols=syms)
    foff_cave, bef_cave = raw_at(CAVE_03_VADDR, len(aft_cave))
    if any(b != 0 for b in bef_cave):
        raise ValueError("Patch 03 cave 0x01f18000 is not zero-filled in baseline .so")

    return [
        PatchChunk("③", "CEMap::Render ground-layer tail jump to facing overlay cave", HOOK_03_VADDR, foff_hook, bef_hook, aft_hook),
        PatchChunk("③", "Facing arrow & rear-3-cell overlay code cave", CAVE_03_VADDR, foff_cave, bef_cave, aft_cave, is_cave=True),
    ]


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--in-so", type=Path, default=STOCK_SO_PATH)
    ap.add_argument("--out-so", type=Path, required=True)
    args = ap.parse_args()

    stock_img = parse_elf_image("libeuropean-war-6w.so", STOCK_SO_PATH.read_bytes(), 0x10000000)
    chunks = get_patch_03_chunks(stock_img)
    patched = apply_chunks(args.in_so.read_bytes(), chunks)
    args.out_so.parent.mkdir(parents=True, exist_ok=True)
    args.out_so.write_bytes(patched)
    reverted = revert_chunks(patched, chunks)
    print(
        f"Applied Patch 03 ({len(chunks[1].after_bytes)}B cave) -> {args.out_so} "
        f"(md5={md5_bytes(patched)}, roundtrip_revert_md5={md5_bytes(reverted)})"
    )


if __name__ == "__main__":
    main()
