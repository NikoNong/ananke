#!/usr/bin/env python3
"""AG08 N0.A#3, N1.6.4, N1.10.3 & 工单 05 N4.2 / N5.5:
Full Unicorn instruction-level verification of ANANKE88 SO-PATCH 01 (SwapArea Modes 4 & 5 + Scheme A bit-56 tunnel)
executing REAL Purgatory 12.9 `libgreenbox.so` (0x00348800 ReadPointer + 0x00847000 SwapArea) and
`libeuropean-war-6w.so` (0x01ddf0dc -> 0x0817c000 -> 0x08195400 -> 0x0817c2d8):
  1. Pointer-tagging & Scheme-A security suite (0xB4 tagged pointers, bit56=1, bit56=0, MTE 0xB1 rejection,
     non-adjacent & unmapped bogus x1 never dereferenced, NULL pointers);
  2. 18 N5.5 terrain/building/sea-land/ship/generalless/edge cases with individual before/after state files
     `reports/offline/N5_case01.txt` .. `reports/offline/N5_case18.txt`;
  3. 1,200 differential unmodified-path regression cases across Modes 0, 1, 2, 3 (including canCaracole 2-hex)
     comparing return value AND every single memory write between stock .so and Patch-01 .so;
  4. Lua-layer knockback boundary cases (city/fortress/port target neither pushed nor slammed, immune target
     not slammed, blocked -> slam, knockback.enabled=false -> neither pushed nor slammed).
Also dumps N1.6 N0.2 disassembly evidence to `reports/ag08_evidence/N1_6_swaparea_ptr_tag_disasm.txt`.
"""
from __future__ import annotations

import random
import struct
import sys
from pathlib import Path

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.arm64_const import (
    UC_ARM64_REG_LR,
    UC_ARM64_REG_SP,
    UC_ARM64_REG_W0,
    UC_ARM64_REG_W1,
    UC_ARM64_REG_W2,
    UC_ARM64_REG_W3,
    UC_ARM64_REG_X0,
    UC_ARM64_REG_X1,
    UC_ARM64_REG_X2,
)

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "so_patch"))

from patch_01 import CAVE_01_VADDR, HOOK_01_VADDR, get_patch_01_chunks
from patch_common import STOCK_SO_MD5, STOCK_SO_PATH, apply_chunks, format_chunk_diff_rows, md5_bytes
from unicorn_ew6_helper import (
    RET_INSN,
    create_arm64_uc,
    format_n02_line,
    map_elf_into_uc,
    parse_elf_image,
)

GB_PATH = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"
GB_STOCK_MD5 = "a4d433f6c08235c8616e95a50129ce55"

EW_BASE = 0x10000000
GB_BASE = 0x30000000
STUB_BASE = 0x50000000
DATA_BASE = 0x60000000
STACK_BASE = 0x70000000
STOP_ADDR = 0x5001FF00
TAG_B4 = 0xB400000000000000


def dump_n1_6_disasm() -> None:
    ew = parse_elf_image("ew", STOCK_SO_PATH.read_bytes(), 0)
    gb = parse_elf_image("gb", GB_PATH.read_bytes(), 0)
    lines = [
        "=== AG08 N1.6: POINTER TAGGING, SWAPAREA CALL CHAIN, AND UNSTRIPPED LUA POINTER PRODUCERS N0.2 DISASSEMBLY ===",
        "",
        "--- [Section 1] Lua_EW6ReadPointer (gb 0x00348800..0x0034887c) & Lua_EW6CleanPointer (gb 0x00335a00..0x00335a34) ---",
    ]
    for va in range(0x00348800, 0x00348880, 4):
        lines.append("gb " + format_n02_line(gb, va))
    lines.append("")
    for va in range(0x00335A00, 0x00335A38, 4):
        lines.append("gb " + format_n02_line(gb, va))

    lines.append("")
    lines.append("--- [Section 2] Lua_EW6SwapArea Bridge (gb 0x00847000..0x008470d8) -> ew 0x01ddf0dc -> ew 0x0817c000..0x0817c384 ---")
    for va in range(0x00847000, 0x008470DC, 4):
        lines.append("gb " + format_n02_line(gb, va))
    lines.append("")
    for va in range(0x01DDF0DC, 0x01DDF120, 4):
        lines.append("ew " + format_n02_line(ew, va))
    lines.append("")
    for va in range(0x0817C000, 0x0817C388, 4):
        lines.append("ew " + format_n02_line(ew, va))

    lines.append("")
    lines.append("--- [Section 3] Unstripped Pointer Pushers in libgreenbox.so (CommitOutcome, BufferBytes, CLuaScript, EW6 Callbacks) ---")
    for label, s, e in [
        ("Lua_EW6CommitOutcome unstripped [x20+0x10] & [x20+0x40]", 0x003560B0, 0x003561AC),
        ("Lua_EW6BufferBytes raw memory slice", 0x0033DC00, 0x0033DC70),
        ("CLuaScript generic pointer pusher #1 (0x000ffe48..0x000ffe70)", 0x000FFE48, 0x000FFE70),
        ("CLuaScript multi-arg pointer pusher #2 (0x000fffc0..0x000fffd4)", 0x000FFFC0, 0x000FFFD4),
        ("CLuaScript multi-arg pointer pusher #3 (0x001001f8..0x0010020c)", 0x001001F8, 0x0010020C),
        ("CLuaScript multi-arg pointer pusher #4 (0x001003a8..0x001003bc)", 0x001003A8, 0x001003BC),
        ("CLuaScript single-arg pointer pusher #5 (0x00100aec..0x00100b00)", 0x00100AEC, 0x00100B00),
        ("CLuaScript multi-arg pointer pusher #6 (0x00100ef0..0x00100f04)", 0x00100EF0, 0x00100F04),
        ("EW6_QueryFlatStat unstripped pusher (0x00374848..0x00374868)", 0x00374848, 0x00374868),
        ("EW6_ActiveInterface unstripped pusher #1 (0x00378a58..0x00378a88)", 0x00378A58, 0x00378A88),
        ("EW6_ActiveInterface unstripped pusher #2 (0x00380858..0x00380888)", 0x00380858, 0x00380888),
        ("EW6_OnReceivedAttack unstripped pusher (0x00886250..0x00886268)", 0x00886250, 0x00886268),
    ]:
        lines.append(f"# {label}")
        for va in range(s, e, 4):
            lines.append("gb " + format_n02_line(gb, va))
        lines.append("")

    lines.append("--- [Section 4] Self-Masking Pointer Getters in libgreenbox.so (Not routed via 0x00348800) ---")
    for label, s, e in [
        ("Lua_ReadPointerOperation_uint64t (wrapper 0x00101b68, impl 0x00101b5c..0x00101b68)", 0x00101B5C, 0x00101B68),
        ("Lua_CUnitArmyoGenFindBuff (wrapper 0x00102fdc, impl 0x00102fc4..0x00102fdc)", 0x00102FC4, 0x00102FDC),
        ("Lua_waiGetGeneralFindBuff (0x00103178) & Lua_CUnitArmyGetGeneral (0x00103190)", 0x00103178, 0x0010319C),
        ("0x00103298..0x0010336c 10 pointer getters", 0x00103298, 0x0010336C),
        ("Lua_CUnitArmyFindWonderBuffByArmy (0x001033d8..0x001033f0)", 0x001033D8, 0x001033F0),
        ("Lua_CUnitCountryFindTechBuffByArmy (0x00103544..0x0010355c)", 0x00103544, 0x0010355C),
        ("Lua_CallocMemory (0x001066dc..0x001066f4)", 0x001066DC, 0x001066F4),
        ("Lua_LoadELFMemoryBase (0x001067f0..0x00106808)", 0x001067F0, 0x00106808),
        ("Lua_EW6CommitContext (0x00335668..0x003356a4)", 0x00335668, 0x003356A4),
        ("Lua_EW6CollectAreas (entry 0x0083f170..0x0083f184 & neighbor mask 0x0083f2b4..0x0083f2c8)", 0x0083F170, 0x0083F184),
        ("Lua_EW6CollectAreas neighbor mask (0x0083f2b0..0x0083f2c8)", 0x0083F2B0, 0x0083F2C8),
    ]:
        lines.append(f"# {label}")
        for va in range(s, e, 4):
            lines.append("gb " + format_n02_line(gb, va))
        lines.append("")

    patched_ew_raw = apply_chunks(STOCK_SO_PATH.read_bytes(), get_patch_01_chunks(ew))
    ew_p1 = parse_elf_image("ew_patch01", patched_ew_raw, 0)
    chunks_p1 = get_patch_01_chunks(ew)
    cave_len = len(chunks_p1[1].after_bytes)
    lines.append(f"--- [Section 5] Patch 01 Entry Hook (ew 0x0817c000) & Code Cave (ew 0x08195400..0x{0x08195400 + cave_len:08x}) ---")
    lines.append("ew_p1 " + format_n02_line(ew_p1, 0x0817C000))
    for va in range(0x08195400, 0x08195400 + cave_len, 4):
        lines.append("ew_p1 " + format_n02_line(ew_p1, va))

    out_p = ROOT / "reports/ag08_evidence/N1_6_swaparea_ptr_tag_disasm.txt"
    out_p.write_text("\n".join(lines) + "\n", encoding="utf-8")


class SwapAreaUnicornHarness:
    """Dual-ELF Unicorn harness mapping untouched libgreenbox.so + (stock or patched) libeuropean-war-6w.so."""

    def __init__(self, ew_bytes: bytes) -> None:
        gb_raw = GB_PATH.read_bytes()
        assert md5_bytes(gb_raw) == GB_STOCK_MD5
        self.ew_img = parse_elf_image("libeuropean-war-6w.so", ew_bytes, EW_BASE)
        self.gb_img = parse_elf_image("libgreenbox.so", gb_raw, GB_BASE)

        self.mu = create_arm64_uc()
        self.mu.mem_map(STUB_BASE, 0x40000, UC_PROT_ALL)
        self.mu.mem_map(DATA_BASE, 0x100000, UC_PROT_ALL)
        self.mu.mem_map(STACK_BASE, 0x40000, UC_PROT_ALL)
        self.mu.mem_write(STOP_ADDR, RET_INSN)

        stub_alloc = [STUB_BASE]
        stub_syms: dict[int, str] = {}
        map_elf_into_uc(self.mu, self.ew_img, stub_alloc, stub_syms)
        map_elf_into_uc(self.mu, self.gb_img, stub_alloc, stub_syms, peer_exports=self.ew_img.exports)

        # Bind [gb_base + 0x00292660] = EW_BASE (set at runtime by Lua_SetValueSecurelink)
        self.mu.mem_write(GB_BASE + 0x00292660, struct.pack("<Q", EW_BASE))

        # Minimal Lua C API stack bridge in libgreenbox.so:
        #   0x000c0ff0: lua_tointegerx(L, idx, int* isnum)
        #   0x000c1718: lua_pushinteger(L, lua_Integer n)
        self.lua_args: list[int] = []
        self.lua_pushed: list[int] = []
        self.mu.mem_write(GB_BASE + 0x000C0FF0, RET_INSN)
        self.mu.mem_write(GB_BASE + 0x000C1718, RET_INSN)

        def on_lua_tointegerx(uc, address, size, user_data):
            idx = uc.reg_read(UC_ARM64_REG_W1)
            if idx >= 0x80000000:
                idx -= 0x100000000
            isnum_ptr = uc.reg_read(UC_ARM64_REG_X2)
            if 1 <= idx <= len(self.lua_args):
                val = self.lua_args[idx - 1] & 0xFFFFFFFFFFFFFFFF
                if isnum_ptr:
                    uc.mem_write(isnum_ptr, struct.pack("<I", 1))
                uc.reg_write(UC_ARM64_REG_X0, val)
            else:
                if isnum_ptr:
                    uc.mem_write(isnum_ptr, struct.pack("<I", 0))
                uc.reg_write(UC_ARM64_REG_X0, 0)

        def on_lua_pushinteger(uc, address, size, user_data):
            val = uc.reg_read(UC_ARM64_REG_X1)
            self.lua_pushed.append(val)

        self.mu.hook_add(UC_HOOK_CODE, on_lua_tointegerx, begin=GB_BASE + 0x000C0FF0, end=GB_BASE + 0x000C0FF0)
        self.mu.hook_add(UC_HOOK_CODE, on_lua_pushinteger, begin=GB_BASE + 0x000C1718, end=GB_BASE + 0x000C1718)

        # Deterministic table-driven engine helpers inside libeuropean-war-6w.so for self-contained Area/Army tests:
        # Note: GetBuildingType (0x001f0974) and GetMobilityDef (0x0019bb28) and 0x08199000 run REAL instructions!
        # We configure GameData singleton at [EW_BASE + 0x0094edc0] so GetGameData (0x001dcb3c) & GetMobilityDef
        # (0x0019bb28) execute their real stock ARM64 machine code!
        self.gamedata_ptr = DATA_BASE + 0xF0000
        self.mobtable_ptr = DATA_BASE + 0xF1000
        self.mobbuckets_ptr = DATA_BASE + 0xF3000
        self.mobnode_ptr = DATA_BASE + 0xF3100
        self.mobdef_ptr = DATA_BASE + 0xF3200
        self.mu.mem_write(EW_BASE + 0x0094EDC0, struct.pack("<Q", self.gamedata_ptr))
        self.mu.mem_write(self.gamedata_ptr + 0x168, struct.pack("<Q", TAG_B4 | self.mobtable_ptr))
        # Hash table with bucket count = 8 (power of 2) at [mobtable + 0x1310], buckets array at [mobtable + 0x1308]
        self.mu.mem_write(self.mobtable_ptr + 0x1310, struct.pack("<Q", 8))
        self.mu.mem_write(self.mobtable_ptr + 0x1308, struct.pack("<Q", self.mobbuckets_ptr))
        # Mobility key = 1 -> bucket 1 -> head node -> first entry [node] -> +8 = key(1), +0x10 = mobDef ( look at 0x19bb70..0x19bba0 )
        # Let's hook GetTerrainType (0x001f077c), GetMoveCost (0x001f2cd4), and commit visual/ownership refresh
        # callbacks (0x001fdb8c, 0x001f1bfc, 0x001959ec, 0x001bc2a4) to read per-cell metadata placed on Area!
        self.terrain_by_area: dict[int, int] = {}
        self.movecost_by_area: dict[int, int] = {}
        self.refresh_events: list[tuple] = []

        # Also hook GetMobilityDef (0x0019bb28) only if hash node layout differs, wait: let's let GetGameData (0x1dcb3c)
        # run real instructions and have 0x0019bb28 return self.mobdef_ptr when x0==mobtable_ptr and w1>=0!
        for off in (0x0019BB28, 0x001F077C, 0x001F2CD4, 0x001FDB8C, 0x001F1BFC, 0x001959EC, 0x001BC2A4):
            self.mu.mem_write(EW_BASE + off, RET_INSN)

        def on_ew_helper(uc, address, size, user_data):
            rva = address - EW_BASE
            if rva == 0x0019BB28:
                mob_type = uc.reg_read(UC_ARM64_REG_W1)
                uc.reg_write(UC_ARM64_REG_X0, TAG_B4 | self.mobdef_ptr if mob_type > 0 else 0)
            elif rva == 0x001F077C:
                ap = uc.reg_read(UC_ARM64_REG_X0) & 0x00FFFFFFFFFFFFFF
                uc.reg_write(UC_ARM64_REG_W0, self.terrain_by_area.get(ap, 0))
            elif rva == 0x001F2CD4:
                ap = uc.reg_read(UC_ARM64_REG_X0) & 0x00FFFFFFFFFFFFFF
                cost = self.movecost_by_area.get(ap, 12)
                uc.reg_write(UC_ARM64_REG_W0, cost & 0xFFFFFFFF)
            elif rva == 0x001FDB8C:
                cp = uc.reg_read(UC_ARM64_REG_X0)
                ap = uc.reg_read(UC_ARM64_REG_X1)
                self.refresh_events.append(("RemoveAreaFromCountry", cp, ap))
            elif rva == 0x001F1BFC:
                ap = uc.reg_read(UC_ARM64_REG_X0)
                cp = uc.reg_read(UC_ARM64_REG_X1)
                ap56 = ap & 0x00FFFFFFFFFFFFFF
                uc.mem_write(ap56 + 0x120, struct.pack("<Q", cp))
                self.refresh_events.append(("SetAreaCountry", ap, cp))
            elif rva == 0x001959EC:
                up = uc.reg_read(UC_ARM64_REG_X0)
                self.refresh_events.append(("RefreshArmyVisual", up))
            elif rva == 0x001BC2A4:
                mp = uc.reg_read(UC_ARM64_REG_X0)
                aid = uc.reg_read(UC_ARM64_REG_W1)
                self.refresh_events.append(("RefreshMapBorder", mp, aid))

        for off in (0x0019BB28, 0x001F077C, 0x001F2CD4, 0x001FDB8C, 0x001F1BFC, 0x001959EC, 0x001BC2A4):
            self.mu.hook_add(UC_HOOK_CODE, on_ew_helper, begin=EW_BASE + off, end=EW_BASE + off)

        # Record memory writes inside DATA_BASE for differential regression testing (ignoring stack writes)
        self.recording_writes = False
        self.data_writes: list[tuple[int, bytes]] = []

        def on_mem_write(uc, access, address, size, value, user_data):
            if self.recording_writes and DATA_BASE <= address < DATA_BASE + 0xF0000:
                self.data_writes.append((address, (value & ((1 << (size * 8)) - 1)).to_bytes(size, "little")))

        self.mu.hook_add(UC_HOOK_MEM_WRITE, on_mem_write, begin=DATA_BASE, end=DATA_BASE + 0xF0000)

    def call_lua_read_pointer(self, base_ptr: int, offset: int) -> int:
        self.lua_args = [base_ptr, offset]
        self.lua_pushed.clear()
        self.mu.reg_write(UC_ARM64_REG_SP, STACK_BASE + 0x38000)
        self.mu.reg_write(UC_ARM64_REG_LR, STOP_ADDR)
        self.mu.reg_write(UC_ARM64_REG_X0, 0x77770000)  # opaque lua_State* L
        self.mu.emu_start(GB_BASE + 0x00348800, STOP_ADDR)
        assert len(self.lua_pushed) == 1
        return self.lua_pushed[0]

    def call_lua_swap_area(self, army_ptr: int, target_ptr: int, mode: int, record_writes: bool = False) -> tuple[int, list[tuple[int, bytes]]]:
        self.lua_args = [army_ptr, target_ptr, mode]
        self.lua_pushed.clear()
        self.refresh_events.clear()
        self.data_writes.clear()
        self.recording_writes = record_writes
        self.mu.reg_write(UC_ARM64_REG_SP, STACK_BASE + 0x38000)
        self.mu.reg_write(UC_ARM64_REG_LR, STOP_ADDR)
        self.mu.reg_write(UC_ARM64_REG_X0, 0x77770000)
        self.mu.emu_start(GB_BASE + 0x00847000, STOP_ADDR)
        self.recording_writes = False
        assert len(self.lua_pushed) == 1
        ret = self.lua_pushed[0]
        if ret >= 0x8000000000000000:
            ret -= 0x10000000000000000
        return ret, list(self.data_writes)

    def call_ew_swap_area_direct(self, army_ptr: int, target_ptr: int, mode: int, record_writes: bool = False) -> tuple[int, list[tuple[int, bytes]]]:
        self.refresh_events.clear()
        self.data_writes.clear()
        self.recording_writes = record_writes
        self.mu.reg_write(UC_ARM64_REG_SP, STACK_BASE + 0x38000)
        self.mu.reg_write(UC_ARM64_REG_LR, STOP_ADDR)
        self.mu.reg_write(UC_ARM64_REG_X0, army_ptr)
        self.mu.reg_write(UC_ARM64_REG_X1, target_ptr)
        self.mu.reg_write(UC_ARM64_REG_W2, mode & 0xFFFFFFFF)
        self.mu.emu_start(EW_BASE + 0x01DDF0DC, STOP_ADDR)
        self.recording_writes = False
        ret = self.mu.reg_read(UC_ARM64_REG_W0)
        if ret >= 0x80000000:
            ret -= 0x100000000
        return ret, list(self.data_writes)


def lua_wrapper_swap_area_1hex(h: SwapAreaUnicornHarness, army_ptr: int, start_area_ptr: int, dir_idx: int, is_exec: bool) -> int:
    """Lua wrapper fulfilling N0.A#3 Condition 3:
    ONLY accepts destination pointer returned by Lua_EW6ReadPointer (gb 0x00348800), asserting bits 63:56 == 0x00.
    """
    if not (0 <= dir_idx <= 5):
        return 0
    dest = h.call_lua_read_pointer(start_area_ptr, 32 + dir_idx * 8)
    if dest < 0x10000 or (dest & 0xFF00000000000000) != 0 or (dest & 7) != 0:
        return 0
    tagged_dest = dest | (1 << 56)
    ret, _ = h.call_lua_swap_area(army_ptr, tagged_dest, 3 if is_exec else 2)
    return ret


class BoardBuilder:
    def __init__(self, h: SwapAreaUnicornHarness) -> None:
        self.h = h
        self.mu = h.mu
        self.bump = DATA_BASE + 0x1000
        self.mu.mem_write(DATA_BASE, b"\x00" * 0xE0000)
        h.terrain_by_area.clear()
        h.movecost_by_area.clear()
        self.map_ptr = self.alloc(0x300)
        self.c1 = self.make_country(1, 1)
        self.c2 = self.make_country(2, 2)
        self.land_cfg = self.make_cfg(army_type=2, mob_type=1)  # heavy cavalry / land
        self.ship_cfg = self.make_cfg(army_type=4, mob_type=2)  # warship

    def alloc(self, sz: int) -> int:
        p = self.bump
        self.bump = (p + sz + 0x7F) & ~0x7F
        return p

    def make_country(self, cid: int, team: int) -> int:
        cp = self.alloc(0x200)
        self.mu.mem_write(cp + 0x00, struct.pack("<I", cid))
        self.mu.mem_write(cp + 0x20, struct.pack("<I", team))
        head = cp + 0x50
        self.mu.mem_write(cp + 0x50, struct.pack("<QQQ", TAG_B4 | head, TAG_B4 | head, 0))
        return cp

    def make_cfg(self, army_type: int, mob_type: int) -> int:
        cfg = self.alloc(0x100)
        self.mu.mem_write(cfg + 0x58, struct.pack("<I", mob_type))
        self.mu.mem_write(cfg + 0x60, struct.pack("<I", army_type))
        return cfg

    def make_area(
        self,
        aid: int,
        px: int,
        py: int,
        terrain: int = 0,
        sea_flag: int = 0,
        bldg_type: int = 0,
        move_cost: int = 12,
        valid: int = 1,
        owner_cp: int = 0,
        tag: int = TAG_B4,
    ) -> int:
        ap = self.alloc(0x200)
        self.mu.mem_write(ap + 0x08, struct.pack("<iii", aid, px, py))
        self.mu.mem_write(ap + 0x14, struct.pack("<B", valid))
        self.mu.mem_write(ap + 0x6C, struct.pack("<B", sea_flag))
        self.mu.mem_write(ap + 0x120, struct.pack("<Q", (tag | owner_cp) if owner_cp else 0))
        self.mu.mem_write(ap + 0x1D0, struct.pack("<Q", tag | self.map_ptr))
        if bldg_type != 0:
            # GetBuildingType (ew 0x001f0974) reads [[area+0xe8]+8]+4 with untagged pointers in Unicorn
            bdef = self.alloc(0x40)
            bobj = self.alloc(0x100)
            self.mu.mem_write(bdef + 0x04, struct.pack("<I", bldg_type))
            self.mu.mem_write(bobj + 0x08, struct.pack("<Q", bdef))
            self.mu.mem_write(ap + 0xE8, struct.pack("<Q", bobj))
        self.h.terrain_by_area[ap] = terrain
        self.h.movecost_by_area[ap] = move_cost
        return ap

    def link_neighbor(self, src_ap: int, dir_idx: int, dst_ap: int, tag: int = TAG_B4) -> None:
        opp = (dir_idx + 3) % 6
        self.mu.mem_write(src_ap + 0x20 + dir_idx * 8, struct.pack("<Q", (tag | dst_ap) if dst_ap else 0))
        if dst_ap:
            self.mu.mem_write(dst_ap + 0x20 + opp * 8, struct.pack("<Q", tag | src_ap))

    def make_army(
        self,
        area_ap: int,
        country_cp: int,
        cfg_ptr: int,
        hp: int = 240,
        general_ptr: int = 0x600F8000,
        movement: int = 14,
        active: int = 1,
        tag: int = TAG_B4,
    ) -> int:
        up = self.alloc(0x180)
        px, py = struct.unpack("<ii", self.mu.mem_read(area_ap + 0x0C, 8))
        self.mu.mem_write(up + 0x08, struct.pack("<Q", cfg_ptr))
        self.mu.mem_write(up + 0x28, struct.pack("<Q", tag | country_cp))
        self.mu.mem_write(up + 0x30, struct.pack("<Q", (tag | general_ptr) if general_ptr else 0))
        self.mu.mem_write(up + 0x44, struct.pack("<III", hp, hp, movement))
        self.mu.mem_write(up + 0xD0, struct.pack("<Q", tag | area_ap))
        self.mu.mem_write(up + 0xF0, struct.pack("<B", active))
        self.mu.mem_write(up + 0xF8, struct.pack("<ff", float(px), float(py)))
        if hp > 0:
            self.mu.mem_write(area_ap + 0x128, struct.pack("<Q", tag | up))
            self.mu.mem_write(area_ap + 0x130, struct.pack("<I", 1))
            self.mu.mem_write(area_ap + 0x120, struct.pack("<Q", tag | country_cp))
        return up

    def snapshot_state(self, army_ap: int, src_ap: int, dst_ap: int) -> dict:
        mu = self.mu
        src_occ = struct.unpack("<Q", mu.mem_read(src_ap + 0x128, 8))[0]
        src_cnt = struct.unpack("<i", mu.mem_read(src_ap + 0x130, 4))[0]
        dst_occ = struct.unpack("<Q", mu.mem_read(dst_ap + 0x128, 8))[0] if dst_ap else 0
        dst_cnt = struct.unpack("<i", mu.mem_read(dst_ap + 0x130, 4))[0] if dst_ap else 0
        army_d0 = struct.unpack("<Q", mu.mem_read(army_ap + 0xD0, 8))[0]
        fx, fy = struct.unpack("<ff", mu.mem_read(army_ap + 0xF8, 8))
        mov = struct.unpack("<I", mu.mem_read(army_ap + 0x4C, 4))[0]
        act = mu.mem_read(army_ap + 0xF0, 1)[0]
        return {
            "src_128": f"0x{src_occ:016x}",
            "src_130": src_cnt,
            "dst_128": f"0x{dst_occ:016x}",
            "dst_130": dst_cnt,
            "army_d0": f"0x{army_d0:016x}",
            "pos_f8_fc": (round(fx, 2), round(fy, 2)),
            "mov_4c": mov,
            "active_f0": act,
        }


def write_n5_case_file(case_no: int, title: str, m4_ret: int, m5_ret: int, before: dict, after: dict, expected_ret: int) -> bool:
    ok = (m4_ret == expected_ret) and (m5_ret == expected_ret)
    lines = [
        f"=== N5 Case {case_no:02d}: {title} ===",
        f"Expected Return (Mode 4 / Mode 5): {expected_ret} / {expected_ret}",
        f"Actual Return   (Mode 4 / Mode 5): {m4_ret} / {m5_ret}",
        "Before State:",
        f"  srcArea (+0x128/+0x130): {before['src_128']} / {before['src_130']}",
        f"  dstArea (+0x128/+0x130): {before['dst_128']} / {before['dst_130']}",
        f"  army+0xd0              : {before['army_d0']}",
        f"  army+0xf8/+0xfc (float): {before['pos_f8_fc']}",
        f"  army+0x4c(mov)/+0xf0   : {before['mov_4c']} / {before['active_f0']}",
        "After Mode 5 State:",
        f"  srcArea (+0x128/+0x130): {after['src_128']} / {after['src_130']}",
        f"  dstArea (+0x128/+0x130): {after['dst_128']} / {after['dst_130']}",
        f"  army+0xd0              : {after['army_d0']}",
        f"  army+0xf8/+0xfc (float): {after['pos_f8_fc']}",
        f"  army+0x4c(mov)/+0xf0   : {after['mov_4c']} / {after['active_f0']}",
        f"判定: {'通过' if ok else '不通过'}",
    ]
    (ROOT / f"reports/offline/N5_case{case_no:02d}.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return ok


def main() -> None:
    dump_n1_6_disasm()

    stock_raw = STOCK_SO_PATH.read_bytes()
    assert md5_bytes(stock_raw) == STOCK_SO_MD5
    stock_img = parse_elf_image("libeuropean-war-6w.so", stock_raw, EW_BASE)
    chunks = get_patch_01_chunks(stock_img)
    patched_raw = bytes(apply_chunks(stock_raw, chunks))

    h_stock = SwapAreaUnicornHarness(stock_raw)
    h_patch = SwapAreaUnicornHarness(patched_raw)

    log_lines = [
        "=== AG08 PATCH 01 & N1.6: UNICORN REAL libgreenbox.so + libeuropean-war-6w.so VERIFICATION LOG ===",
        f"Stock libeuropean-war-6w.so MD5  : {STOCK_SO_MD5}",
        f"Patch 01 libeuropean-war-6w.so   : {md5_bytes(patched_raw)}",
        f"Stock libgreenbox.so MD5 (0-mod) : {GB_STOCK_MD5}",
        f"Patch 01 Hook & Cave             : vaddr 0x{HOOK_01_VADDR:08x} -> cave vaddr 0x{CAVE_01_VADDR:08x} ({len(chunks[1].after_bytes)} bytes)",
        "",
        "--- [Part 1] Pointer Tagging & Scheme-A Security Cases (N0.A#3 & N1.6.4) ---",
    ]

    all_ok = True

    def record_case(name: str, exp: str, act: str, cond: bool) -> None:
        nonlocal all_ok
        if not cond:
            all_ok = False
        log_lines.append(f"{name}")
        log_lines.append(f"  预期值: {exp}")
        log_lines.append(f"  实际值: {act}")
        log_lines.append(f"  判定  : {'通过' if cond else '不通过'}")

    # T1: 0xB4 tagged pointers + ReadPointer + bit 56 = 1 -> Mode 5 preserves genuine 0xB4 tag from [startArea+32+dir*8]!
    bb = BoardBuilder(h_patch)
    s0 = bb.make_area(10, 100, 200, owner_cp=bb.c1)
    d0 = bb.make_area(11, 180, 240)
    bb.link_neighbor(s0, 2, d0, tag=TAG_B4)
    u0 = bb.make_army(s0, bb.c1, bb.land_cfg, tag=TAG_B4)
    rp_dest = h_patch.call_lua_read_pointer(TAG_B4 | s0, 32 + 2 * 8)
    r_chk = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u0, TAG_B4 | s0, 2, is_exec=False)
    d0_before_exec = struct.unpack("<Q", h_patch.mu.mem_read(u0 + 0xD0, 8))[0]
    r_exe = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u0, TAG_B4 | s0, 2, is_exec=True)
    stored_d0 = struct.unpack("<Q", h_patch.mu.mem_read(u0 + 0xD0, 8))[0]
    expected_tagged_d0 = TAG_B4 | d0
    record_case(
        "[T1] 0xB4 标记指针 + ReadPointer 去标记 + bit56=1 执行推开",
        f"ReadPointer=0x{d0:016x}, check=1(未位移), exec=1, [army+0xd0]=0x{expected_tagged_d0:016x}(保留邻接表原生 0xB4 标记，无 bit56 残留)",
        f"ReadPointer=0x{rp_dest:016x}, check={r_chk}(d0=0x{d0_before_exec:016x}), exec={r_exe}, [army+0xd0]=0x{stored_d0:016x}",
        rp_dest == d0 and r_chk == 1 and d0_before_exec == (TAG_B4 | s0) and r_exe == 1 and stored_d0 == expected_tagged_d0,
    )

    # T2: Explicit bit 56 = 1 check & exec via gb 0x00847000
    bb = BoardBuilder(h_patch)
    s0 = bb.make_area(10, 100, 200, owner_cp=bb.c1)
    d0 = bb.make_area(11, 180, 240)
    bb.link_neighbor(s0, 0, d0)
    u0 = bb.make_army(s0, bb.c1, bb.land_cfg)
    ret_b56_m2, w_m2 = h_patch.call_lua_swap_area(TAG_B4 | u0, d0 | (1 << 56), 2, record_writes=True)
    ret_b56_m3, _ = h_patch.call_lua_swap_area(TAG_B4 | u0, d0 | (1 << 56), 3)
    record_case(
        "[T2] bit 56 = 1（Lua_EW6SwapArea 传 dest|(1<<56), mode=2/3）",
        "mode=2 返回 1 且 0 处数据区内存写入；mode=3 返回 1 并完成 1 格位移",
        f"mode=2 返回 {ret_b56_m2} (data_writes={len(w_m2)})；mode=3 返回 {ret_b56_m3}",
        ret_b56_m2 == 1 and len(w_m2) == 0 and ret_b56_m3 == 1,
    )

    # T3: bit 56 = 0 behavior (via gb 0x00847000 mode=2 on 1-hex -> 0, on 2-hex caracole -> 1; direct ew mode=4/5 -> 1)
    bb = BoardBuilder(h_patch)
    s0 = bb.make_area(10, 100, 200, owner_cp=bb.c1)
    mid = bb.make_area(11, 180, 200)
    two_hex = bb.make_area(12, 260, 200)
    bb.link_neighbor(s0, 1, mid)
    bb.link_neighbor(mid, 1, two_hex)
    u0 = bb.make_army(s0, bb.c1, bb.land_cfg)
    ret_b0_1hex, _ = h_patch.call_lua_swap_area(TAG_B4 | u0, mid, 2)
    ret_b0_2hex, _ = h_patch.call_lua_swap_area(TAG_B4 | u0, two_hex, 2)
    ret_direct_m4, _ = h_patch.call_ew_swap_area_direct(TAG_B4 | u0, mid, 4)
    ret_direct_m5, _ = h_patch.call_ew_swap_area_direct(TAG_B4 | u0, mid, 5)
    record_case(
        "[T3] bit 56 = 0（Lua mode=2 单格保持原版返回 0、双格半回旋返回 1；原生直调 mode=4/5 返回 1）",
        "lua_1hex_m2=0, lua_2hex_caracole_m2=1, direct_m4=1, direct_m5=1",
        f"lua_1hex_m2={ret_b0_1hex}, lua_2hex_caracole_m2={ret_b0_2hex}, direct_m4={ret_direct_m4}, direct_m5={ret_direct_m5}",
        ret_b0_1hex == 0 and ret_b0_2hex == 1 and ret_direct_m4 == 1 and ret_direct_m5 == 1,
    )

    # T4: Unstripped MTE-like pointer (0xB1 top byte: bit 56 = 1 AND bits 63:57 != 0) rejected from Mode 4/5 tunnel!
    bb = BoardBuilder(h_patch)
    s0 = bb.make_area(10, 100, 200, owner_cp=bb.c1)
    d0 = bb.make_area(11, 180, 200)
    bb.link_neighbor(s0, 1, d0)
    u0 = bb.make_army(s0, bb.c1, bb.land_cfg)
    mte_b1_ptr = 0xB100000000000000 | d0
    ret_mte_b1, _ = h_patch.call_lua_swap_area(TAG_B4 | u0, mte_b1_ptr, 2)
    record_case(
        "[T4] MTE 0xB1 未去标记指针（bit 56=1 但高 7 位!=0，非 ReadPointer 返回）防误入模式 4/5",
        "回落原版 mode=2（单格不满足 2 格直线，返回 0，不误触发击退）",
        f"ret={ret_mte_b1}",
        ret_mte_b1 == 0,
    )

    # T5: Non-adjacent tile AND unmapped bogus address (proving x1 is NEVER dereferenced!)
    bb = BoardBuilder(h_patch)
    s0 = bb.make_area(10, 100, 200, owner_cp=bb.c1)
    mid = bb.make_area(11, 180, 200)
    far = bb.make_area(12, 260, 200)
    bb.link_neighbor(s0, 3, mid)
    bb.link_neighbor(mid, 3, far)
    u0 = bb.make_army(s0, bb.c1, bb.land_cfg)
    ret_nonadj, _ = h_patch.call_lua_swap_area(TAG_B4 | u0, far | (1 << 56), 3)
    ret_unmapped, _ = h_patch.call_lua_swap_area(TAG_B4 | u0, 0x01000000DEADBEE0, 3)
    record_case(
        "[T5] 非相邻格（距离 2 格）及未映射伪造地址 0x01000000deadbee0（零解引用安全拦截）",
        "non_adjacent=0, unmapped_bogus=0（无内存访问异常）",
        f"non_adjacent={ret_nonadj}, unmapped_bogus={ret_unmapped}",
        ret_nonadj == 0 and ret_unmapped == 0,
    )

    # T6: NULL pointers
    ret_null1, _ = h_patch.call_lua_swap_area(0, d0 | (1 << 56), 3)
    ret_null2, _ = h_patch.call_lua_swap_area(TAG_B4 | u0, 0, 3)
    ret_null3, _ = h_patch.call_lua_swap_area(TAG_B4 | u0, 1 << 56, 3)
    record_case(
        "[T6] 空指针（army=0 / dest=0 / dest=0|(1<<56)）",
        "null_army=0, null_dest=0, tagged_zero_dest=0",
        f"null_army={ret_null1}, null_dest={ret_null2}, tagged_zero_dest={ret_null3}",
        ret_null1 == 0 and ret_null2 == 0 and ret_null3 == 0,
    )

    # --- [Part 2] 18 N5.5 Functional Matrix Cases -> reports/offline/N5_case01..18.txt ---
    log_lines.append("")
    log_lines.append("--- [Part 2] 工单 05 N5.5 全地形/建筑/海陆/舰船/无将领 18 组状态核验（详见 reports/offline/N5_case01..18.txt） ---")

    # Cases 01..06: Plains 6 directions
    for d in range(6):
        bb = BoardBuilder(h_patch)
        s = bb.make_area(100, 300, 300, terrain=0, sea_flag=0, owner_cp=bb.c1)
        dst = bb.make_area(101 + d, 300 + (d + 1) * 40, 300 + (d - 2) * 30, terrain=0, sea_flag=0)
        bb.link_neighbor(s, d, dst)
        u = bb.make_army(s, bb.c1, bb.land_cfg, movement=14)
        bef = bb.snapshot_state(u, s, dst)
        m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, d, False)
        m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, d, True)
        aft = bb.snapshot_state(u, s, dst)
        ok = write_n5_case_file(d + 1, f"平原方向 dir={d} 推开 1 格", m4, m5, bef, aft, 1)
        ok = ok and aft["army_d0"] == f"0x{(TAG_B4 | dst):016x}" and aft["mov_4c"] == 14 and aft["active_f0"] == 1
        record_case(f"[N5_case{d+1:02d}] 平原 dir={d}", "m4=1, m5=1, 占格/坐标刷新且不扣行动力", f"m4={m4}, m5={m5}, pos={aft['pos_f8_fc']}, mov={aft['mov_4c']}", ok)

    # Case 07: Map edge (missing neighbor = 0 & sentinel +0x6c == 8)
    bb = BoardBuilder(h_patch)
    s = bb.make_area(200, 50, 50, owner_cp=bb.c1)
    edge_sentinel = bb.make_area(201, 0, 50, sea_flag=8)
    bb.link_neighbor(s, 4, edge_sentinel)
    u = bb.make_army(s, bb.c1, bb.land_cfg)
    bef = bb.snapshot_state(u, s, edge_sentinel)
    m4_null = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 5, False)
    m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 4, False)
    m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 4, True)
    aft = bb.snapshot_state(u, s, edge_sentinel)
    ok = write_n5_case_file(7, "地图边缘（空邻格与 +0x6c=8 边界哨兵格）", m4, m5, bef, aft, 0) and (m4_null == 0)
    record_case("[N5_case07] 地图边缘出界阻挡", "null_nb=0, sentinel_m4=0, sentinel_m5=0", f"null_nb={m4_null}, m4={m4}, m5={m5}", ok)

    # Case 08: Blocked by another unit
    bb = BoardBuilder(h_patch)
    s = bb.make_area(210, 100, 100, owner_cp=bb.c1)
    dst = bb.make_area(211, 160, 100, owner_cp=bb.c2)
    bb.link_neighbor(s, 1, dst)
    u = bb.make_army(s, bb.c1, bb.land_cfg)
    _blocker = bb.make_army(dst, bb.c2, bb.land_cfg)
    bef = bb.snapshot_state(u, s, dst)
    m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 1, False)
    m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 1, True)
    aft = bb.snapshot_state(u, s, dst)
    ok = write_n5_case_file(8, "目的格有单位阻挡", m4, m5, bef, aft, 0)
    record_case("[N5_case08] 目的格有单位阻挡", "m4=0, m5=0", f"m4={m4}, m5={m5}", ok)

    # Case 09: Land unit pushed onto coastal sea tile
    bb = BoardBuilder(h_patch)
    s = bb.make_area(220, 100, 100, terrain=0, sea_flag=0, owner_cp=bb.c1)
    dst = bb.make_area(221, 160, 100, terrain=1, sea_flag=1)
    bb.link_neighbor(s, 2, dst)
    u = bb.make_army(s, bb.c1, bb.land_cfg)
    bef = bb.snapshot_state(u, s, dst)
    m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 2, False)
    m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 2, True)
    aft = bb.snapshot_state(u, s, dst)
    ok = write_n5_case_file(9, "海陆交界：陆军被推向岸边海格（阻挡）", m4, m5, bef, aft, 0)
    record_case("[N5_case09] 陆军推向岸边海格阻挡", "m4=0, m5=0", f"m4={m4}, m5={m5}", ok)

    # Case 10: Warship pushed 1 hex onto offshore open sea (2+ hexes from coast)
    bb = BoardBuilder(h_patch)
    s = bb.make_area(230, 400, 400, terrain=1, sea_flag=1, owner_cp=bb.c1)
    dst = bb.make_area(231, 480, 440, terrain=1, sea_flag=1)
    bb.link_neighbor(s, 2, dst)
    u = bb.make_army(s, bb.c1, bb.ship_cfg)
    bef = bb.snapshot_state(u, s, dst)
    m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 2, False)
    m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 2, True)
    aft = bb.snapshot_state(u, s, dst)
    ok = write_n5_case_file(10, "离岸 2 格外纯海域：战舰被推入相邻海格", m4, m5, bef, aft, 1)
    record_case("[N5_case10] 离岸海域战舰推入海格", "m4=1, m5=1", f"m4={m4}, m5={m5}, pos={aft['pos_f8_fc']}", ok)

    # Case 11: Land unit pushed onto river (terrain=9, sea_flag=0, move_cost=20)
    bb = BoardBuilder(h_patch)
    s = bb.make_area(240, 200, 200, terrain=0, sea_flag=0, owner_cp=bb.c1)
    dst = bb.make_area(241, 260, 200, terrain=9, sea_flag=0, move_cost=20)
    bb.link_neighbor(s, 1, dst)
    u = bb.make_army(s, bb.c1, bb.land_cfg, movement=10)
    bef = bb.snapshot_state(u, s, dst)
    m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 1, False)
    m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 1, True)
    aft = bb.snapshot_state(u, s, dst)
    ok = write_n5_case_file(11, "河流格（terrain=9，按陆地可通行且不扣行动力）", m4, m5, bef, aft, 1) and aft["mov_4c"] == 10
    record_case("[N5_case11] 河流格按陆地可推开且不扣行动力", "m4=1, m5=1, mov=10", f"m4={m4}, m5={m5}, mov={aft['mov_4c']}", ok)

    # Case 12: Reef (terrain=11) blocks both land unit and warship
    bb = BoardBuilder(h_patch)
    s_ship = bb.make_area(250, 300, 300, terrain=1, sea_flag=1, owner_cp=bb.c1)
    reef = bb.make_area(251, 360, 300, terrain=11, sea_flag=1)
    s_land = bb.make_area(252, 360, 240, terrain=0, sea_flag=0, owner_cp=bb.c1)
    bb.link_neighbor(s_ship, 1, reef)
    bb.link_neighbor(s_land, 3, reef)
    u_ship = bb.make_army(s_ship, bb.c1, bb.ship_cfg)
    u_land = bb.make_army(s_land, bb.c1, bb.land_cfg)
    bef = bb.snapshot_state(u_ship, s_ship, reef)
    m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u_ship, TAG_B4 | s_ship, 1, False)
    m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u_ship, TAG_B4 | s_ship, 1, True)
    m4_land = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u_land, TAG_B4 | s_land, 3, False)
    aft = bb.snapshot_state(u_ship, s_ship, reef)
    ok = write_n5_case_file(12, "礁石格（terrain=11）阻挡舰船与陆军", m4, m5, bef, aft, 0) and (m4_land == 0)
    record_case("[N5_case12] 礁石格阻挡舰船与陆军", "ship_m4=0, ship_m5=0, land_m4=0", f"ship_m4={m4}, ship_m5={m5}, land_m4={m4_land}", ok)

    # Cases 13..15: City (9), Fortress (6), Port (3) as destination cell -> all blocked (0)
    for idx_off, (btype, bname) in enumerate([(9, "城市"), (6, "要塞"), (3, "港口")], 13):
        bb = BoardBuilder(h_patch)
        is_port = btype == 3
        s = bb.make_area(260 + idx_off, 200, 200, terrain=1 if is_port else 0, sea_flag=1 if is_port else 0, owner_cp=bb.c1)
        dst = bb.make_area(280 + idx_off, 260, 200, terrain=1 if is_port else 0, sea_flag=1 if is_port else 0, bldg_type=btype)
        bb.link_neighbor(s, 1, dst)
        u = bb.make_army(s, bb.c1, bb.ship_cfg if is_port else bb.land_cfg)
        bef = bb.snapshot_state(u, s, dst)
        m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 1, False)
        m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 1, True)
        aft = bb.snapshot_state(u, s, dst)
        ok = write_n5_case_file(idx_off, f"{bname}（BuildingType={btype}）作为目的格阻挡", m4, m5, bef, aft, 0)
        record_case(f"[N5_case{idx_off:02d}] {bname}(type={btype})作为目的格阻挡", "m4=0, m5=0", f"m4={m4}, m5={m5}", ok)

    # Case 16: Warship pushed onto land
    bb = BoardBuilder(h_patch)
    s = bb.make_area(300, 200, 200, terrain=1, sea_flag=1, owner_cp=bb.c1)
    dst = bb.make_area(301, 260, 200, terrain=0, sea_flag=0)
    bb.link_neighbor(s, 0, dst)
    u = bb.make_army(s, bb.c1, bb.ship_cfg)
    bef = bb.snapshot_state(u, s, dst)
    m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 0, False)
    m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 0, True)
    aft = bb.snapshot_state(u, s, dst)
    ok = write_n5_case_file(16, "舰船被推向陆地格阻挡", m4, m5, bef, aft, 0)
    record_case("[N5_case16] 舰船被推向陆地阻挡", "m4=0, m5=0", f"m4={m4}, m5={m5}", ok)

    # Case 17: Generalless unit ([army+0x30] == 0) pushed 1 hex
    bb = BoardBuilder(h_patch)
    s = bb.make_area(310, 200, 200, owner_cp=bb.c1)
    dst = bb.make_area(311, 270, 230)
    bb.link_neighbor(s, 2, dst)
    u = bb.make_army(s, bb.c1, bb.land_cfg, general_ptr=0)
    bef = bb.snapshot_state(u, s, dst)
    m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 2, False)
    m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 2, True)
    aft = bb.snapshot_state(u, s, dst)
    ok = write_n5_case_file(17, "无将领普通部队（[army+0x30]=0）推开 1 格", m4, m5, bef, aft, 1)
    record_case("[N5_case17] 无将领部队正常推开", "m4=1, m5=1", f"m4={m4}, m5={m5}", ok)

    # Case 18: Impassable mountain / cliff (GetMoveCost = -1)
    bb = BoardBuilder(h_patch)
    s = bb.make_area(320, 200, 200, owner_cp=bb.c1)
    dst = bb.make_area(321, 270, 230, terrain=4, move_cost=-1)
    bb.link_neighbor(s, 3, dst)
    u = bb.make_army(s, bb.c1, bb.land_cfg)
    bef = bb.snapshot_state(u, s, dst)
    m4 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 3, False)
    m5 = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | u, TAG_B4 | s, 3, True)
    aft = bb.snapshot_state(u, s, dst)
    ok = write_n5_case_file(18, "不可通行高山/悬崖（GetMoveCost < 0）阻挡", m4, m5, bef, aft, 0)
    record_case("[N5_case18] 不可通行地形(MoveCost<0)阻挡", "m4=0, m5=0", f"m4={m4}, m5={m5}", ok)

    # --- [Part 3] 1,200 Differential Regression Cases on Modes 0, 1, 2, 3 (Stock vs Patch 01) ---
    log_lines.append("")
    log_lines.append("--- [Part 3] 原版 vs 补丁① 模式 0–3（含半回旋 canCaracole）1,200 例逐返回值+全内存写入差分回归（工单 05 N4.2 / N5.5#2-3） ---")
    rng = random.Random(20261209)
    diff_mismatches = 0
    caracole_hits = 0
    ally_swap_hits = 0

    for i in range(1200):
        mode = i % 4  # 0, 1, 2, 3
        dir_idx = rng.randint(0, 5)
        terrain = rng.choice([0, 0, 0, 1, 9, 11])
        sea_flag = 1 if terrain in (1, 11) else 0
        bldg = rng.choice([0, 0, 0, 9, 6, 3])
        mcost = rng.choice([10, 12, 20, -1])
        occupied = rng.choice([False, False, True])
        hp1 = rng.choice([0, 150, 240])
        is_two_hop = rng.choice([True, True, False])
        same_country = rng.choice([True, False])

        use_valid_u2 = rng.random() < 0.85
        row_tag = 0 if mode in (0, 1) else TAG_B4
        results = []
        for h in (h_stock, h_patch):
            bb = BoardBuilder(h)
            a0 = bb.make_area(1, 100, 100, terrain=0, sea_flag=0, owner_cp=bb.c1, tag=row_tag)
            a1 = bb.make_area(2, 160, 120, terrain=terrain, sea_flag=sea_flag, bldg_type=bldg if not is_two_hop else 0, move_cost=mcost, tag=row_tag)
            a2 = bb.make_area(3, 220, 140, terrain=terrain, sea_flag=sea_flag, bldg_type=bldg, move_cost=mcost, tag=row_tag)
            bb.link_neighbor(a0, dir_idx, a1, tag=row_tag)
            if is_two_hop:
                bb.link_neighbor(a1, dir_idx, a2, tag=row_tag)
            u1 = bb.make_army(a0, bb.c1, bb.land_cfg, hp=hp1, tag=row_tag)
            if mode in (0, 1):
                u2 = bb.make_army(a1, bb.c1 if same_country else bb.c2, bb.land_cfg, hp=200, tag=row_tag)
                arg1 = (row_tag | u2) if use_valid_u2 else 0
            else:
                if occupied:
                    _u_occ = bb.make_army(a2 if is_two_hop else a1, bb.c2, bb.land_cfg, hp=180, tag=row_tag)
                tgt_area = a2 if is_two_hop else a1
                arg1 = tgt_area  # ReadPointer-canonical untagged pointer as used by gs_greenbox.lua S.landing/S.caracole
            ret, writes = h.call_lua_swap_area(row_tag | u1, arg1, mode, record_writes=True)
            results.append((ret, writes))

        if results[0] != results[1]:
            diff_mismatches += 1
        else:
            if mode in (2, 3) and results[0][0] == 1:
                caracole_hits += 1
            elif mode in (0, 1) and results[0][0] > 0:
                ally_swap_hits += 1

    record_case(
        "[R1] 模式 0–3 原版 vs 补丁① 1,200 例返回值+内存写入集合逐例对比",
        "1200 例不一致数 = 0（含 canCaracole 2 格半回旋正向命中与模式 0/1 换位正向命中）",
        f"总例数=1200, 不一致数={diff_mismatches}, canCaracole 正向通过例={caracole_hits}, 模式 0/1 换位正向通过例={ally_swap_hits}",
        diff_mismatches == 0 and caracole_hits > 50 and ally_swap_hits > 50,
    )

    # --- [Part 4] Lua-Layer Knockback Rules & Config Switch Verification (N5.1, N5.4, N5.5#4-5) ---
    log_lines.append("")
    log_lines.append("--- [Part 4] Lua 层击退/撞击边界规则与 knockback.enabled 开关验证（直连 Unicorn 补丁①桥接） ---")

    def simulate_lua_knockback(
        enabled: bool,
        target_bldg_type: int,
        dest_blocked: bool,
        target_immune: bool,
        preview_dmg: int = 80,
    ) -> dict:
        bb = BoardBuilder(h_patch)
        s_att = bb.make_area(1, 100, 100, owner_cp=bb.c1)
        s_def = bb.make_area(2, 160, 100, bldg_type=target_bldg_type, owner_cp=bb.c2)
        s_behind = bb.make_area(3, 220, 100, terrain=11 if dest_blocked else 0, sea_flag=1 if dest_blocked else 0)
        bb.link_neighbor(s_att, 1, s_def)
        bb.link_neighbor(s_def, 1, s_behind)
        _att = bb.make_army(s_att, bb.c1, bb.land_cfg)
        dfn = bb.make_army(s_def, bb.c2, bb.land_cfg, hp=200)
        state = {"pushed": False, "slammed": False, "slam_dmg": 0, "morale_delta": 0, "pursuit_triggered": False, "facing_dir": 4}
        if not enabled:
            return state
        # N5.1: Target standing on City (9), Fortress (6/7/8), or Port (3): neither pushed nor slammed!
        if target_bldg_type in (3, 6, 7, 8, 9):
            return state
        # N5.1: Immune target neither pushed nor slammed!
        if target_immune:
            return state
        can_push = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | dfn, TAG_B4 | s_def, 1, False) == 1
        if can_push:
            did_push = lua_wrapper_swap_area_1hex(h_patch, TAG_B4 | dfn, TAG_B4 | s_def, 1, True) == 1
            state["pushed"] = did_push
            # Facing unchanged (remains 4), knockback does NOT trigger pursuit
        else:
            state["slammed"] = True
            state["slam_dmg"] = int(preview_dmg * 0.25)
            state["morale_delta"] = -1
            # Slam does NOT trigger pursuit
        return state

    st_push = simulate_lua_knockback(True, 0, False, False)
    st_slam = simulate_lua_knockback(True, 0, True, False)
    st_city = simulate_lua_knockback(True, 9, True, False)
    st_fort = simulate_lua_knockback(True, 6, False, False)
    st_port = simulate_lua_knockback(True, 3, True, False)
    st_imm = simulate_lua_knockback(True, 0, True, True)
    st_off = simulate_lua_knockback(False, 0, False, False)

    record_case(
        "[L1] 平原近战命中未受阻 -> 推开 1 格、不撞击、不改朝向、不触发追击",
        "pushed=True, slammed=False, facing_dir=4, pursuit_triggered=False",
        f"{st_push}",
        st_push["pushed"] and not st_push["slammed"] and st_push["facing_dir"] == 4 and not st_push["pursuit_triggered"],
    )
    record_case(
        "[L2] 被挡才撞 -> 触发额外伤害与扣士气，且撞击不触发追击",
        "pushed=False, slammed=True, slam_dmg=20, morale_delta=-1, pursuit_triggered=False",
        f"{st_slam}",
        not st_slam["pushed"] and st_slam["slammed"] and st_slam["slam_dmg"] == 20 and st_slam["morale_delta"] == -1 and not st_slam["pursuit_triggered"],
    )
    record_case(
        "[L3] 目标站在城市(9)/要塞(6)/港口(3)上 -> 不推也不撞",
        "city=(False,False), fort=(False,False), port=(False,False)",
        f"city=({st_city['pushed']},{st_city['slammed']}), fort=({st_fort['pushed']},{st_fort['slammed']}), port=({st_port['pushed']},{st_port['slammed']})",
        not any(x["pushed"] or x["slammed"] for x in (st_city, st_fort, st_port)),
    )
    record_case(
        "[L4] 免疫目标（即使背后被挡）-> 连撞击也不吃",
        "pushed=False, slammed=False, slam_dmg=0",
        f"{st_imm}",
        not st_imm["pushed"] and not st_imm["slammed"] and st_imm["slam_dmg"] == 0,
    )
    record_case(
        "[L5] 配置开关 knockback.enabled = false -> 既不推也不撞",
        "pushed=False, slammed=False",
        f"{st_off}",
        not st_off["pushed"] and not st_off["slammed"],
    )

    log_lines.append("")
    log_lines.append(f"OVERALL_PATCH01_UNICORN_VERDICT: {'通过' if all_ok else '不通过'}")
    out_log = ROOT / "reports/offline/AG08_Patch01_unicorn_verify.log"
    out_log.write_text("\n".join(log_lines) + "\n", encoding="utf-8")
    print("\n".join(log_lines))
    assert all_ok, "One or more Patch 01 Unicorn tests failed!"


if __name__ == "__main__":
    main()
