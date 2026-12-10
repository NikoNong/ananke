#!/usr/bin/env python3
"""ANANKE88 SO-PATCH 04 (补充工单 10 N3.2 & N3.4.7):
1. Unsigned 16-bit world tile index readers (`0..65,534`, with `0xffff` = `-1` sentinel) across
   `.btl`/`.sav` `unit+0x00`, `tile16[i]`, `s48`/`s4c` bookmark slots, and `worldN.bin` `YSAE` v4
   trailing `2*N` array, lifting the signed `int16` (`32,767`) ceiling so `map 92` (`~375x151 = 56,625`
   tiles) works natively without touching `map 91` (`N3.2.3`).
2. `SceneConquest` card cover (`0x002b3bf0`) indexed by `def->Id` (`[x19]`) instead of `row_idx + 1`,
   and `SceneSelectCountry::OnEnter` initial camera (`0x002bdba8`) guarded for `conquest_id > 8`
   (centering on `[CEMap+0x178]*27, [CEMap+0x17c]*32` instead of reading out-of-bounds past the
   8-entry `0x006f41e0` table, `N3.4.7`).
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

SITE_UNIT_STOCK_VA = 0x001B01E8
SITE_UNIT_129_VA = 0x0714009C
SITE_TILE16_129_VA = 0x081F00BC
SITE_WORLD_TRAIL_VA = 0x001B8710

SITE_S48_INIT_VA = 0x001B1F3C
SITE_S48_FIND_VA = 0x001B2F88
SITE_S48_SET_VA = 0x001B317C
SITE_S48_GET_VA = 0x001B332C
SITE_S48_CLR_VA = 0x001B3334

SITE_CONQ_COVER_VA = 0x002B3BF0
SITE_CONQ_CAM_VA = 0x002BDBA8

SITE_ARMY_CLR_VA = 0x00182CA8
SITE_ARMY_PUSH_VA = 0x0018E818
SITE_ARMY_GET_VA = 0x0019D38C
SITE_ARMY_DTOR_VA = 0x001A2B9C
BSS_EXT_ARMY_GROUPS_VA = 0x016D8000

CAVE_04_VADDR = 0x01F18400


def get_patch_04_chunks(stock_img: ElfImage) -> list[PatchChunk]:
    def raw_at(va: int, n: int = 4) -> tuple[int, bytes]:
        foff = stock_img.vaddr_to_file_off(va)
        if foff is None:
            raise ValueError(f"Unmapped vaddr 0x{va:08x}")
        return foff, stock_img.raw[foff : foff + n]

    # Direct 1-instruction `ldrsh -> ldrh` sites whose result flows into `CAreaManager::GetAreaById`
    # (`0x0024aa90`), where `0xffff` (`65,535 >= W*H`) returns `0` (`NULL`) identically to `-1`.
    fo_u0, bef_u0 = raw_at(SITE_UNIT_STOCK_VA, 4)
    aft_u0 = assemble_arm64_at(SITE_UNIT_STOCK_VA, ["ldrh w1, [x23]"])

    fo_u1, bef_u1 = raw_at(SITE_UNIT_129_VA, 4)
    aft_u1 = assemble_arm64_at(SITE_UNIT_129_VA, ["ldrh w1, [x21]"])

    fo_t16, bef_t16 = raw_at(SITE_TILE16_129_VA, 4)
    aft_t16 = assemble_arm64_at(SITE_TILE16_129_VA, ["ldrh w1, [x22, x21, lsl #1]"])

    fo_wt, bef_wt = raw_at(SITE_WORLD_TRAIL_VA, 4)
    aft_wt = assemble_arm64_at(SITE_WORLD_TRAIL_VA, ["ldrh w1, [x21, x22, lsl #1]"])

    # Direct 1-instruction `SceneConquest` card cover `def->Id` (`[x19]`) instead of `w24 + 1`
    fo_cov, bef_cov = raw_at(SITE_CONQ_COVER_VA, 4)
    aft_cov = assemble_arm64_at(SITE_CONQ_COVER_VA, ["ldr w1, [x19]"])

    # Code cave helpers for `s48`/`s4c` (`0x0000..0xfffe` -> unsigned, `0xffff` -> `-1`), Conquest camera,
    # and `CGameData` `Army` group vector extension (`81..256` -> `.bss` `0x016d8000`, preventing `Z06`
    # `Army = 101 / 102` from overflowing `CGameData + 0x1e10..0x258f` into `m_citiesVec / m_citiesMap`).
    cave_asm = [
        # 0x01f18400 (+0x00): cave_s48_init (from 0x001b1f3c)
        "cave_s48_init:",
        "ldrh w1, [x22, x21]",
        "mov w8, #0xffff",
        "cmp w1, w8",
        "b.ne 1f",
        "b ret_001b1f78",
        "1: b ret_001b1f44",

        # cave_s48_find (from 0x001b2f88; x0 = base+0xb0, x9 = 0, w1 = target tile_id)
        "cave_s48_find:",
        "tbnz w1, #31, .Lfind_none",
        "mov w12, #0xffff",
        "cmp w1, w12",
        "b.hs .Lfind_none",
        ".Lfind_player:",
        "mov x11, xzr",
        ".Lfind_slot:",
        "add x13, x0, x11, lsl #3",
        "ldrh w12, [x13]",
        "cmp w12, w1",
        "b.eq .Lfind_hit",
        "add x11, x11, #1",
        "cmp x11, #20",
        "b.lo .Lfind_slot",
        "add x0, x0, #0xa0",
        "add x9, x9, #1",
        "cmp x9, #2",
        "b.lo .Lfind_player",
        ".Lfind_none:",
        "mov x0, xzr",
        "ret",
        ".Lfind_hit:",
        "mov x0, x13",
        "ret",

        # cave_s48_set (from 0x001b317c; x0 = this, w1 = player, w2 = slot, w3 = tile_id)
        "cave_s48_set:",
        "tbnz w3, #31, .Lset_write",
        "add x9, x0, #0xb0",
        "mov w10, #0xffff",
        "mov x8, xzr",
        ".Lset_p:",
        "mov x11, xzr",
        ".Lset_s:",
        "add x13, x9, x11, lsl #3",
        "ldrh w12, [x13]",
        "cmp w12, w3",
        "b.ne .Lset_next",
        "strh w10, [x13]",
        ".Lset_next:",
        "add x11, x11, #1",
        "cmp x11, #20",
        "b.lo .Lset_s",
        "add x9, x9, #0xa0",
        "add x8, x8, #1",
        "cmp x8, #2",
        "b.lo .Lset_p",
        ".Lset_write:",
        "b ret_001b32fc",

        # cave_s48_get (from 0x001b332c; x8 = slot_base - 0xb0)
        "cave_s48_get:",
        "ldrh w0, [x8, #0xb0]",
        "mov w9, #0xffff",
        "cmp w0, w9",
        "csinv w0, w0, wzr, ne",
        "ret",

        # cave_s48_clr (from 0x001b3334; x0 = this, w1 = tile_id)
        "cave_s48_clr:",
        "tbnz w1, #31, .Lclr_done",
        "add x9, x0, #0xb0",
        "mov w10, #0xffff",
        "mov x8, xzr",
        ".Lclr_p:",
        "mov x11, xzr",
        ".Lclr_s:",
        "add x13, x9, x11, lsl #3",
        "ldrh w12, [x13]",
        "cmp w12, w1",
        "b.ne .Lclr_next",
        "strh w10, [x13]",
        ".Lclr_next:",
        "add x11, x11, #1",
        "cmp x11, #20",
        "b.lo .Lclr_s",
        "add x9, x9, #0xa0",
        "add x8, x8, #1",
        "cmp x8, #2",
        "b.lo .Lclr_p",
        ".Lclr_done:",
        "ret",

        # cave_conq_cam (from 0x002bdba8; x0 = CEMap*, x19 = SceneSelectCountry*, s8 = zoom)
        "cave_conq_cam:",
        "ldrsw x8, [x19, #0x294]",
        "mov v2.16b, v8.16b",
        "sub x10, x8, #1",
        "cmp x10, #8",
        "b.hs .Lcam_center_crop",
        "adrp x9, tbl_006f4000",
        "add x9, x9, #0x1e0",
        "add x8, x9, x8, lsl #3",
        "ldp s0, s1, [x8, #-8]",
        "scvtf s0, s0",
        "scvtf s1, s1",
        "b ret_002bdbc8",
        ".Lcam_center_crop:",
        "ldr w8, [x0, #0x178]",
        "ldr w9, [x0, #0x17c]",
        "mov w10, #27",
        "mul w8, w8, w10",
        "lsl w9, w9, #5",
        "scvtf s0, w8",
        "scvtf s1, w9",
        "b ret_002bdbc8",

        # cave_army_clear (from 0x00182ca8; resets begin==end on extended Army 81..256 vectors)
        "cave_army_clear:",
        "adrp x8, bss_016d8000",
        "mov w9, #176",
        ".Larmy_clr_loop:",
        "ldr x10, [x8]",
        "str x10, [x8, #8]",
        "add x8, x8, #0x18",
        "subs w9, w9, #1",
        "b.ne .Larmy_clr_loop",
        "ldp x29, x30, [sp, #0x20]",
        "b ret_00182cac",

        # cave_army_push (from 0x0018e818; x8 = ArmySetting*, x13 = 0x18, x19 = CGameData*)
        "cave_army_push:",
        "ldrsw x9, [x8, #0x58]",
        "sub x10, x9, #1",
        "cmp x10, #80",
        "b.hs .Larmy_push_ext",
        "madd x11, x10, x13, x19",
        "b ret_0018e824",
        ".Larmy_push_ext:",
        "sub x10, x9, #81",
        "cmp x10, #176",
        "b.hs .Larmy_push_done",
        "adrp x11, bss_016d8000",
        "madd x0, x10, x13, x11",
        "ldr x9, [x0, #8]",
        "ldr x12, [x0, #0x10]",
        "cmp x9, x12",
        "b.ne .Larmy_push_fast",
        "b ret_0018e864",
        ".Larmy_push_fast:",
        "str x8, [x9], #8",
        "str x9, [x0, #8]",
        ".Larmy_push_done:",
        "b ret_0018e84c",

        # cave_army_get (from 0x0019d38c; x0 = CGameData*, w1 = Army 1..256)
        "cave_army_get:",
        "mov w8, #0x18",
        "sub w9, w1, #1",
        "cmp w9, #80",
        "b.hs .Larmy_get_ext",
        "smaddl x8, w1, w8, x0",
        "mov w9, #0x1df8",
        "add x0, x8, x9",
        "ret",
        ".Larmy_get_ext:",
        "sub w9, w1, #81",
        "cmp w9, #176",
        "mov w10, #176",
        "csel w9, w9, w10, lo",
        "adrp x10, bss_016d8000",
        "umaddl x0, w9, w8, x10",
        "ret",

        # cave_army_dtor (from 0x001a2b9c; x19 = CGameData*)
        "cave_army_dtor:",
        "sub sp, sp, #0x20",
        "stp x20, x21, [sp]",
        "stp x22, x30, [sp, #0x10]",
        "adrp x20, bss_016d8000",
        "mov w21, #176",
        ".Larmy_dtor_loop:",
        "ldr x0, [x20]",
        "cbz x0, .Larmy_dtor_next",
        "stp xzr, xzr, [x20]",
        "str xzr, [x20, #0x10]",
        "bl fn_op_delete_00159f50",
        ".Larmy_dtor_next:",
        "add x20, x20, #0x18",
        "subs w21, w21, #1",
        "b.ne .Larmy_dtor_loop",
        "ldp x22, x30, [sp, #0x10]",
        "ldp x20, x21, [sp], #0x20",
        "ldr x0, [x19, #0x1df8]",
        "b ret_001a2ba0",
    ]
    syms = {
        "ret_001b1f78": 0x001B1F78,
        "ret_001b1f44": 0x001B1F44,
        "ret_001b32fc": 0x001B32FC,
        "tbl_006f4000": 0x006F4000,
        "ret_002bdbc8": 0x002BDBC8,
        "bss_016d8000": BSS_EXT_ARMY_GROUPS_VA,
        "ret_00182cac": 0x00182CAC,
        "ret_0018e824": 0x0018E824,
        "ret_0018e84c": 0x0018E84C,
        "ret_0018e864": 0x0018E864,
        "fn_op_delete_00159f50": 0x00159F50,
        "ret_001a2ba0": 0x001A2BA0,
    }
    import subprocess, tempfile
    src = ".text\n.global _start\n_start:\n" + "\n".join(cave_asm) + "\n"
    with tempfile.TemporaryDirectory() as td:
        obj = Path(td) / "c.o"
        elf = Path(td) / "c.elf"
        raw = Path(td) / "c.bin"
        subprocess.run(["aarch64-linux-gnu-as", "-o", str(obj)], input=src.encode(), check=True)
        ld_cmd = ["aarch64-linux-gnu-ld", "-e", f"0x{CAVE_04_VADDR:x}", "-Ttext", f"0x{CAVE_04_VADDR:x}", "--oformat=elf64-littleaarch64"]
        for sn, sv in syms.items():
            ld_cmd.append(f"--defsym={sn}=0x{sv:x}")
        ld_cmd.extend(["-o", str(elf), str(obj)])
        subprocess.run(ld_cmd, check=True)
        subprocess.run(["aarch64-linux-gnu-objcopy", "-O", "binary", "-j", ".text", str(elf), str(raw)], check=True)
        aft_cave = raw.read_bytes()
        lbls: dict[str, int] = {}
        for ln in subprocess.check_output(["aarch64-linux-gnu-nm", str(elf)], text=True).splitlines():
            ps = ln.split()
            if len(ps) == 3:
                lbls[ps[2]] = int(ps[0], 16)

    fo_cave, bef_cave = raw_at(CAVE_04_VADDR, len(aft_cave))
    if any(b != 0 for b in bef_cave):
        raise ValueError("Patch 04 cave 0x01f18400 is not zero-filled in baseline .so")

    fo_ac, bef_ac = raw_at(SITE_ARMY_CLR_VA, 4)
    fo_ap, bef_ap = raw_at(SITE_ARMY_PUSH_VA, 4)
    fo_ag, bef_ag = raw_at(SITE_ARMY_GET_VA, 4)
    fo_ad, bef_ad = raw_at(SITE_ARMY_DTOR_VA, 4)
    fo_si, bef_si = raw_at(SITE_S48_INIT_VA, 4)
    fo_sf, bef_sf = raw_at(SITE_S48_FIND_VA, 4)
    fo_ss, bef_ss = raw_at(SITE_S48_SET_VA, 4)
    fo_sg, bef_sg = raw_at(SITE_S48_GET_VA, 4)
    fo_sc, bef_sc = raw_at(SITE_S48_CLR_VA, 4)
    fo_cm, bef_cm = raw_at(SITE_CONQ_CAM_VA, 4)

    return [
        PatchChunk("④", "ClearArmySettings extended Army 81..256 .bss reset jump", SITE_ARMY_CLR_VA, fo_ac, bef_ac, encode_b(SITE_ARMY_CLR_VA, lbls["cave_army_clear"])),
        PatchChunk("④", "LoadArmySettings extended Army 81..256 .bss push jump", SITE_ARMY_PUSH_VA, fo_ap, bef_ap, encode_b(SITE_ARMY_PUSH_VA, lbls["cave_army_push"])),
        PatchChunk("④", "GetArmySettingsByArmy extended Army 81..256 .bss lookup jump", SITE_ARMY_GET_VA, fo_ag, bef_ag, encode_b(SITE_ARMY_GET_VA, lbls["cave_army_get"])),
        PatchChunk("④", "CGameData dtor extended Army 81..256 .bss free jump", SITE_ARMY_DTOR_VA, fo_ad, bef_ad, encode_b(SITE_ARMY_DTOR_VA, lbls["cave_army_dtor"])),
        PatchChunk("④", "LoadBtl unit+0x00 unsigned 16-bit tile reader (stock)", SITE_UNIT_STOCK_VA, fo_u0, bef_u0, aft_u0),
        PatchChunk("④", "LoadBtl s48/s4c init unsigned 16-bit tile reader jump", SITE_S48_INIT_VA, fo_si, bef_si, encode_b(SITE_S48_INIT_VA, lbls["cave_s48_init"])),
        PatchChunk("④", "s48/s4c find_slot unsigned 16-bit tile reader jump", SITE_S48_FIND_VA, fo_sf, bef_sf, encode_b(SITE_S48_FIND_VA, lbls["cave_s48_find"])),
        PatchChunk("④", "s48/s4c set_slot unsigned 16-bit tile reader jump", SITE_S48_SET_VA, fo_ss, bef_ss, encode_b(SITE_S48_SET_VA, lbls["cave_s48_set"])),
        PatchChunk("④", "s48/s4c get_slot unsigned 16-bit tile reader jump", SITE_S48_GET_VA, fo_sg, bef_sg, encode_b(SITE_S48_GET_VA, lbls["cave_s48_get"])),
        PatchChunk("④", "s48/s4c clear_tile unsigned 16-bit tile reader jump", SITE_S48_CLR_VA, fo_sc, bef_sc, encode_b(SITE_S48_CLR_VA, lbls["cave_s48_clr"])),
        PatchChunk("④", "LoadWorld YSAE v4 trailing array unsigned 16-bit reader", SITE_WORLD_TRAIL_VA, fo_wt, bef_wt, aft_wt),
        PatchChunk("④", "SceneConquest card cover def->Id index", SITE_CONQ_COVER_VA, fo_cov, bef_cov, aft_cov),
        PatchChunk("④", "SceneSelectCountry initial camera guard jump", SITE_CONQ_CAM_VA, fo_cm, bef_cm, encode_b(SITE_CONQ_CAM_VA, lbls["cave_conq_cam"])),
        PatchChunk("④", "World tile unsigned 16-bit, Conquest camera & Army 81..256 code cave", CAVE_04_VADDR, fo_cave, bef_cave, aft_cave, is_cave=True),
        PatchChunk("④", "LoadBtl unit+0x00 unsigned 16-bit tile reader (12.9 hook)", SITE_UNIT_129_VA, fo_u1, bef_u1, aft_u1),
        PatchChunk("④", "LoadBtl tile16[i] unsigned 16-bit host reader (12.9 hook)", SITE_TILE16_129_VA, fo_t16, bef_t16, aft_t16),
    ]


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--in-so", type=Path, default=STOCK_SO_PATH)
    ap.add_argument("--out-so", type=Path, required=True)
    args = ap.parse_args()

    stock_img = parse_elf_image("libeuropean-war-6w.so", STOCK_SO_PATH.read_bytes(), 0x10000000)
    chunks = get_patch_04_chunks(stock_img)
    cave_ch = [c for c in chunks if c.is_cave][0]
    patched = apply_chunks(args.in_so.read_bytes(), chunks)
    args.out_so.parent.mkdir(parents=True, exist_ok=True)
    args.out_so.write_bytes(patched)
    reverted = revert_chunks(patched, chunks)
    print(
        f"Applied Patch 04 ({len(cave_ch.after_bytes)}B cave) -> {args.out_so} "
        f"(md5={md5_bytes(patched)}, roundtrip_revert_md5={md5_bytes(reverted)})"
    )


if __name__ == "__main__":
    main()
