#!/usr/bin/env python3
"""ANANKE88 SO-PATCH 01 (工单 05 N5 / 工单 08 N0.A#3, N1.6 & N1.10):
SwapArea 1-hex knockback Modes 4 (check) & 5 (execute) + Scheme A bit-56 Lua tunnel
with all 4 mandatory conditions of AG08 N0.A#3 & N1.6.2:
  1. Clear bit 56 of x1 BEFORE any pointer comparison or dereference;
  2. Obtain destArea (x22 tagged, x19 untagged) EXCLUSIVELY from [startArea + 32 + dir*8],
     poisoning/discarding Lua's x1 immediately;
  3. Only accept top-byte == 0x01 on the (mode 2/3 + bit 56) Lua tunnel (i.e. pointers returned by
     Lua_EW6ReadPointer gb 0x00348800 whose bits 63:56 were 0x00 before setting bit 56);
  4. Merge Mode 5 commit directly into Mode 3's commit block at ew 0x0817c2d8 (`str x22, [x20, #0xd0]`).
"""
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

HOOK_01_VADDR = 0x0817C000
ORIG_0817C004 = 0x0817C004
ORIG_EPILOGUE_0817C104 = 0x0817C104
ORIG_COMMIT_0817C2D8 = 0x0817C2D8
FN_GET_EW_BASE_08199000 = 0x08199000
CAVE_01_VADDR = 0x08195400


def get_patch_01_chunks(stock_img: ElfImage) -> list[PatchChunk]:
    def raw_at(va: int, n: int = 4) -> tuple[int, bytes]:
        foff = stock_img.vaddr_to_file_off(va)
        if foff is None:
            raise ValueError(f"Unmapped vaddr 0x{va:08x}")
        return foff, stock_img.raw[foff : foff + n]

    foff_hook, bef_hook = raw_at(HOOK_01_VADDR, 4)
    aft_hook = encode_b(HOOK_01_VADDR, CAVE_01_VADDR)

    cave_asm = [
        # --- Entry mode & Scheme-A bit-56 routing (zero GPR clobbers on stock Mode 0-3 path) ---
        "cmp w2, #4",
        "b.eq .Lenter_mode4",
        "cmp w2, #5",
        "b.eq .Lenter_mode5",
        "tbz x1, #56, .Lstock_dispatch",
        "cmp w2, #2",
        "b.eq .Lchk_tunnel_m4",
        "cmp w2, #3",
        "b.ne .Lstock_dispatch",
        "lsr x9, x1, #57",
        "cbnz x9, .Lstock_dispatch",
        "b .Lenter_mode5",

        ".Lchk_tunnel_m4:",
        "lsr x9, x1, #57",
        "cbnz x9, .Lstock_dispatch",
        "b .Lenter_mode4",

        ".Lstock_dispatch:",
        "cmp w2, #2",
        "b orig_0817c004",

        ".Lenter_mode4:",
        "mov w10, wzr",
        "b .Lmode45_frame",

        ".Lenter_mode5:",
        "mov w10, #1",

        # --- Exact 0x50-byte stack frame matching 0x0817c018..0x0817c038 / 0x0817c104..0x0817c118 ---
        ".Lmode45_frame:",
        "str x30, [sp, #-0x50]!",
        "stp x26, x25, [sp, #0x10]",
        "stp x24, x23, [sp, #0x20]",
        "stp x22, x21, [sp, #0x30]",
        "stp x20, x19, [sp, #0x40]",
        "mov w26, w10",                     # w26 = is_exec (0 = Mode 4, 1 = Mode 5)

        # --- Condition 1 (N0.A#3): Clear bit 56 FIRST before ANY pointer comparison or dereference ---
        "and x1, x1, #0xfeffffffffffffff",  # clear bit 56 explicitly
        "and x9, x1, #0x00ffffffffffffff",  # x9 = 56-bit untagged lookup key only
        "mov x1, xzr",                      # discard Lua's x1 immediately so it can never be dereferenced/stored
        "cmp x9, #0x10, lsl #12",
        "b.lo .Lret0",
        "tst x9, #7",
        "b.ne .Lret0",

        # --- Validate army (x0), startArea = [army+0xd0], country = [army+0x28], occupant & HP >= 1 ---
        "and x20, x0, #0x00ffffffffffffff",
        "cmp x20, #0x10, lsl #12",
        "b.lo .Lret0",
        "tst x0, #7",
        "b.ne .Lret0",

        "ldr x8, [x20, #0xd0]",             # raw startArea
        "and x25, x8, #0x00ffffffffffffff", # x25 = stripped startArea (matches Mode 3 commit x25)
        "cmp x25, #0x10, lsl #12",
        "b.lo .Lret0",
        "tst x8, #7",
        "b.ne .Lret0",
        "cmp x25, x9",
        "b.eq .Lret0",

        "ldr x8, [x20, #0x28]",             # raw country
        "and x10, x8, #0x00ffffffffff0000",
        "cbz x10, .Lret0",
        "tst x8, #7",
        "b.ne .Lret0",

        "ldr x8, [x25, #0x128]",            # [startArea + 0x128] == army
        "and x8, x8, #0x00ffffffffffffff",
        "cmp x8, x20",
        "b.ne .Lret0",

        "ldr w8, [x20, #0x44]",             # [army + 0x44] >= 1 (alive)
        "cmp w8, #1",
        "b.lt .Lret0",

        # --- Condition 2 (N0.A#3): Search [startArea + 0x20 + dir*8] and take destArea EXCLUSIVELY from neighbor table ---
        "add x10, x25, #0x20",
        "mov w24, wzr",
        ".Lnb_loop:",
        "ldr x22, [x10, x24, lsl #3]",      # x22 = raw tagged nb_ptr from [startArea + 32 + dir*8]
        "ands x19, x22, #0x00ffffffffffffff",
        "b.eq .Lnb_next",
        "cmp x19, x9",
        "b.eq .Lnb_found",
        ".Lnb_next:",
        "add w24, w24, #1",
        "cmp w24, #6",
        "b.lo .Lnb_loop",
        "b .Lret0",

        ".Lnb_found:",
        "mov x9, xzr",
        "cmp x19, #0x10, lsl #12",
        "b.lo .Lret0",
        "tst x22, #7",
        "b.ne .Lret0",

        # oppDir = (dir + 3) % 6 -> w23
        "add w23, w24, #3",
        "cmp w23, #6",
        "sub w8, w23, #6",
        "csel w23, w8, w23, hs",

        # --- Same map ([+0x1d0]), valid playable cell ([+0x14]!=0, [+0x6c]!=8), and empty ([+0x128]==0, [+0x130]<=0) ---
        "ldr x8, [x25, #0x1d0]",
        "ands x8, x8, #0x00ffffffffffffff",
        "b.eq .Lret0",
        "ldr x9, [x19, #0x1d0]",
        "and x9, x9, #0x00ffffffffffffff",
        "cmp x9, x8",
        "b.ne .Lret0",

        "ldrb w8, [x19, #0x14]",
        "cbz w8, .Lret0",
        "ldrb w8, [x19, #0x6c]",
        "cmp w8, #8",
        "b.eq .Lret0",

        "ldr x8, [x19, #0x128]",
        "tst x8, #0x00ffffffffffffff",
        "b.ne .Lret0",
        "ldr w8, [x19, #0x130]",
        "cmp w8, #0",
        "b.gt .Lret0",

        # --- Destination cell has NO building ([dest+0xe8]==0 AND GetBuildingType==0, per N5.2) ---
        "ldr x8, [x19, #0xe8]",
        "tst x8, #0x00ffffffffffffff",
        "b.ne .Lret0",

        "bl fn_get_ew_base",
        "mov x21, x0",                      # x21 = ew_base (also required by 0x0817c2d8 commit block)

        # Call GetBuildingType(x19) @ ew_base + 0x001f0974
        "mov w8, #0x0974",
        "movk w8, #0x001f, lsl #16",
        "add x8, x21, x8",
        "mov x0, x19",
        "blr x8",
        "cbnz w0, .Lret0",

        # --- Terrain & Sea/Land/Reef/River compatibility (N5.2) ---
        # Call GetTerrainType(x19) @ ew_base + 0x001f077c
        "mov w8, #0x077c",
        "movk w8, #0x001f, lsl #16",
        "add x8, x21, x8",
        "mov x0, x19",
        "blr x8",
        "mov w24, w0",                      # w24 = destTerrain
        "cmp w24, #11",                     # 11 = Reef: blocks both land and ships
        "b.eq .Lret0",

        "ldr x8, [x20, #8]",                # [army + 8] = ArmySetting*
        "ands x8, x8, #0x00ffffffffffffff",
        "b.eq .Lret0",
        "ldr w12, [x8, #0x60]",             # w12 = ArmyType (4 = Navy warship)

        "ldrb w9, [x25, #0x6c]",            # w9 = startSea
        "ldrb w10, [x19, #0x6c]",           # w10 = destSea
        "cmp w12, #4",
        "b.eq .Lmust_be_sea",
        "cmp w9, #1",
        "b.eq .Lmust_be_sea",

        # Land unit on land: reject sea (destTerrain == 1 or destSea == 1); river (9, destSea=0) passes
        "cmp w24, #1",
        "b.eq .Lret0",
        "cmp w10, #1",
        "b.eq .Lret0",
        "b .Lcheck_movecost",

        ".Lmust_be_sea:",
        # Warship or embarked unit on sea: require pure sea (destTerrain == 1 AND destSea == 1)
        "cmp w24, #1",
        "b.ne .Lret0",
        "cmp w10, #1",
        "b.ne .Lret0",

        ".Lcheck_movecost:",
        # --- Passability check via GetMoveCost >= 0 without deducting movement (N5.2) ---
        # GetGameData() @ ew_base + 0x001dcb3c
        "mov w8, #0xcb3c",
        "movk w8, #0x001d, lsl #16",
        "add x8, x21, x8",
        "blr x8",
        "ands x0, x0, #0x00ffffffffffffff",
        "b.eq .Lret0",
        "ldr x10, [x0, #0x168]",
        "ands x0, x10, #0x00ffffffffffffff",
        "b.eq .Lret0",

        "ldr x8, [x20, #8]",
        "and x8, x8, #0x00ffffffffffffff",
        "ldr w1, [x8, #0x58]",              # MobilityType
        # GetMobilityDef(table, mobType) @ ew_base + 0x0019bb28
        "mov w8, #0xbb28",
        "movk w8, #0x0019, lsl #16",
        "add x8, x21, x8",
        "blr x8",
        "ands x1, x0, #0x00ffffffffffffff",
        "b.eq .Lret0",

        "ldr x8, [x20, #8]",
        "and x8, x8, #0x00ffffffffffffff",
        "ldr w3, [x8, #0x60]",              # w3 = ArmyType
        "mov x0, x19",                      # x0 = destArea (untagged nb_ptr)
        "mov w2, w23",                      # w2 = oppDir
        "mov w4, #1",
        "mov w5, wzr",
        "mov w6, wzr",
        "mov x7, xzr",
        # GetMoveCost(destArea, mobDef, oppDir, armyType, 1, 0, 0, 0) @ ew_base + 0x001f2cd4
        "mov w8, #0x2cd4",
        "movk w8, #0x001f, lsl #16",
        "add x8, x21, x8",
        "blr x8",
        "tbnz w0, #31, .Lret0",             # cost < 0 -> impassable -> return 0

        # --- Condition 4 (N1.6.2): Mode 4 returns 1; Mode 5 merges directly into Mode 3 commit 0x0817c2d8 ---
        "mov w0, #1",
        "cbz w26, .Lexit_pop",
        "b orig_commit_0817c2d8",

        ".Lret0:",
        "mov w0, wzr",
        ".Lexit_pop:",
        "b orig_epilogue_0817c104",
    ]

    symbols = {
        "orig_0817c004": ORIG_0817C004,
        "orig_epilogue_0817c104": ORIG_EPILOGUE_0817C104,
        "orig_commit_0817c2d8": ORIG_COMMIT_0817C2D8,
        "fn_get_ew_base": FN_GET_EW_BASE_08199000,
    }
    aft_cave = assemble_arm64_at(CAVE_01_VADDR, cave_asm, symbols=symbols)
    foff_cave, bef_cave = raw_at(CAVE_01_VADDR, len(aft_cave))
    if any(b != 0 for b in bef_cave):
        raise ValueError(f"Cave at 0x{CAVE_01_VADDR:08x} is not all-zero in stock .so!")

    return [
        PatchChunk("①", "SwapArea_entry_hook_0817c000", HOOK_01_VADDR, foff_hook, bef_hook, aft_hook, is_cave=False),
        PatchChunk("①", "SwapArea_mode45_cave_08195400", CAVE_01_VADDR, foff_cave, bef_cave, aft_cave, is_cave=True),
    ]


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--in-so", type=Path, default=STOCK_SO_PATH, help="Input libeuropean-war-6w.so")
    ap.add_argument(
        "--out-so",
        type=Path,
        default=ROOT / "build/ag08_so/single_01/libeuropean-war-6w.so",
        help="Output patched libeuropean-war-6w.so",
    )
    args = ap.parse_args()

    stock_raw = STOCK_SO_PATH.read_bytes()
    assert md5_bytes(stock_raw) == STOCK_SO_MD5
    stock_img = parse_elf_image("libeuropean-war-6w.so", stock_raw, 0x10000000)
    chunks = get_patch_01_chunks(stock_img)

    in_raw = args.in_so.read_bytes()
    patched = apply_chunks(in_raw, chunks)
    args.out_so.parent.mkdir(parents=True, exist_ok=True)
    args.out_so.write_bytes(patched)
    print(
        f"Applied Patch 01 -> {args.out_so} | md5={md5_bytes(patched)} | "
        f"cave_bytes={len(chunks[1].after_bytes)} ({len(chunks[1].after_bytes)//4} insns)"
    )


if __name__ == "__main__":
    main()
