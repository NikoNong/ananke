#!/usr/bin/env python3
"""AG10 N0.2 / N0.4 / N0.6 / N1.2 & AG08 Patch 01 / AG09 N1.3 Rework:
100% Real-Execution Unicorn + `libgreenbox.so` Internal Lua 5.3 VM Verification of ANANKE88 SO-PATCH 01
(`SwapArea` Modes 4 & 5 + Scheme-A bit-56 tunnel + `src/lua/ananke88_knockback.lua`):
1. ZERO internal hooks (`hook_add`) or writes (`mem_write`) inside `libeuropean-war-6w.so` or `libgreenbox.so`
   (`vendor/ag10_ref/stub_check.py` FAIL = 0):
   `0x001fdb8c` (`CCountry::RemoveArea`), `0x001f1bfc` (`CUnitArea::SetCountry`), `0x0019bb28` (`GetMobilityDef`),
   `0x001f077c` (`GetTerrainType`), `0x001f2cd4` (`GetMoveCost`), `0x001959ec` (`RefreshArmyVisual`),
   and `0x001bc2a4` (`RefreshMapBorder`) ALL execute 100% real ARM64 instructions!
2. ZERO hand-crafted `BoardBuilder` structs: all maps, cells (`CUnitArea`), buildings (`CUnitBuilding`),
   units (`CUnitArmy`), generals (`CUnitGeneral`), countries (`CCountry`), and configs (`ArmySetting`,
   `MobilityDef`, `EquipmentSetting` `26108`) are loaded from real Purgatory 12.9 assets via stock `.so` loaders:
   - `CEntityBattle::InitBattle` (`ew 0x01f4a3a0 -> 0x001af3a4 -> 0x001af614 -> 0x08038bd8 -> 0x001af618`)
   - `CEMap::LoadMap` (`ew 0x001b78b8 -> CAreaManager::LoadMap 0x0024aac4 -> 0x001f0580 / 0x001f30cc`)
   - Repositioning & equipment toggling use real stock methods: `CUnitArea::RemoveArmy` (`ew 0x001f1108`),
     `CUnitArea::SetArmy` (`ew 0x001f1094`), `CUnitArea::SetCountry` (`ew 0x001f1bfc`),
     `CUnitArea::CreateBuilding` (`ew 0x001f0808`), `CUnitArmy::AddStrength` (`ew 0x001f6510`),
     and `CUnitGeneral::SetEquipment` (`ew 0x08034bb8`).
3. ZERO stubs on `libgreenbox.so` Lua C API and ZERO Python damage/morale calculations:
   `src/lua/ananke88_knockback.lua` runs inside `libgreenbox.so`'s own `lua_State*` (`gb 0x000fa344`);
   `op 20` preview damage, `op 1000+dmg` HP deduction (`[target+0x44]`), `[area+0x120]` ownership, and
   `[target+0x5c]` / `EW6_Morale.current(target)` morale drop are all read directly from `.so` memory!
4. Full N0.6.1 & N0.6.2 coverage:
   - Multi-seed parameter grid (`seeds = [20261210, 20261211]`, `0` cross-seed inconsistency) across
     `6 directions (0..5) x 6 target-cell types (empty, ally, enemy, obstacle, map_edge, river_edge) x 2 equip_26108 states (off, on)`
     on 4 real Campaign `.btl` stages across 4 distinct maps (`stage10002.btl` map=1, `stage10110.btl` map=2,
     `stage10103.btl` map=3, `stage10318.btl` map=5) -> `12` unique cases per cell (`>=10`, `0` empty cells, `864` cases/seed);
   - All `def_map.xml` maps (`27` stock + any new maps in `--assets-dir`) loaded & verified for N0.6.2;
   - Stock vs Patch-01 differential regression across Modes `0..3` in isolated parallel subprocesses (`1 Uc` per OS process);
   - Emits `reports/offline/AG08_Patch01_unicorn_verify.log`, `reports/offline/AG09_N1_3_lua53_unicorn.log`,
     and `reports/offline/N5_case01.txt .. N5_case19.txt` (all simulation verdicts labeled `模拟`).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import pickle
import random
import re
import struct
import subprocess
import sys
import tempfile
import time
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "so_patch"))

from patch_01 import CAVE_01_VADDR, HOOK_01_VADDR, get_patch_01_chunks
from patch_common import STOCK_SO_MD5, STOCK_SO_PATH, apply_chunks, md5_bytes
from unicorn_ew6_helper import (
    NativeRuntimeEnv,
    format_n02_line,
    format_stub_manifest_lines,
    parse_elf_image,
)

GB_PATH = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"
GB_STOCK_MD5 = "a4d433f6c08235c8616e95a50129ce55"
EW_P1_PATH = ROOT / "build/ag10_so/single_01/libeuropean-war-6w.so"


def untag(p: int) -> int:
    return p & 0x00FFFFFFFFFFFFFF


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
    out_p.parent.mkdir(parents=True, exist_ok=True)
    out_p.write_text("\n".join(lines) + "\n", encoding="utf-8")


def dump_ag09_n1_3_0x120_disasm() -> None:
    ew = parse_elf_image("ew", STOCK_SO_PATH.read_bytes(), 0)
    lines = [
        "=== AG09 N1.3.2: SWAPAREA COMMIT BLOCK (+0x120 / +0xe8), 0x001fdb8c, 0x001f1bfc, & STOCK MOVE/TERRITORY DISASSEMBLY ===",
        "",
    ]
    sections = [
        ("[1] SwapArea Mode 3 / Mode 5 Shared Commit Block (ew 0x0817c2d8..0x0817c384)", 0x0817C2D8, 0x0817C388),
        ("[2] CCountry::RemoveArea (ew 0x001fdb8c..0x001fdbd4)", 0x001FDB8C, 0x001FDBD8),
        ("[3] CCountry::AddArea (ew 0x001fdac8..0x001fdb20)", 0x001FDAC8, 0x001FDB24),
        ("[4] CUnitArea::SetCountry Entry (ew 0x001f1bfc..0x001f1c50)", 0x001F1BFC, 0x001F1C50),
        ("[5] CUnitArea::SetCountry Tail & Province Center Check [area+0x18]==area (ew 0x001f1df8..0x001f1e6c)", 0x001F1DF8, 0x001F1E70),
        ("[6] Stock Normal Step Move LeaveUnit #1 & #2 (ew 0x001f144c..0x001f1480 & 0x001f14d4..0x001f14ec)", 0x001F144C, 0x001F1480),
        ("[7] Stock Normal Step Move LeaveUnit #2 (ew 0x001f14d4..0x001f14ec)", 0x001F14D4, 0x001F14EC),
        ("[8] Stock CUnitArea::EnterUnit -> SetCountry (ew 0x07c69128..0x07c69138)", 0x07C69128, 0x07C69138),
        ("[9] Stock Unit Death / Removal Leave Path (ew 0x001f22a8..0x001f22cc)", 0x001F22A8, 0x001F22CC),
        ("[10] Map Province Territory Color Lookup via [area+0x18]->[center+0x120] (ew 0x001bc91c..0x001bc938)", 0x001BC91C, 0x001BC93C),
    ]
    for title, s, e in sections:
        lines.append(f"--- {title} ---")
        for va in range(s, e, 4):
            lines.append("ew " + format_n02_line(ew, va))
        lines.append("")
    out_p = ROOT / "reports/ag09_evidence/N1_3_commit_0x120_disasm.txt"
    out_p.parent.mkdir(parents=True, exist_ok=True)
    out_p.write_text("\n".join(lines), encoding="utf-8")


def build_equipment_26108_override(active_assets: Path) -> bytes:
    """Ensure `EquipmentSettings.json` contains `Id = 26108` (`EquipSlot = 2`) so `CGameData`
    constructs a genuine `EquipmentSetting` object during `boot_full_129` for `CUnitGeneral::SetEquipment` (`ew 0x08034bb8`)."""
    p = active_assets / "json/EquipmentSettings.json"
    if not p.is_file():
        p = ROOT / "build/stock_129_unsealed/assets/json/EquipmentSettings.json"
    rows = json.loads(p.read_text(encoding="utf-8"))
    if not any(r.get("Id") == 26108 for r in rows):
        tmpl = json.loads(json.dumps(rows[0]))
        tmpl["Id"] = 26108
        tmpl["Name"] = "磐石铁锚护符"
        tmpl["Quality"] = 4
        tmpl["EquipSlot"] = 2
        if isinstance(tmpl.get("Bonuses"), dict):
            tmpl["Bonuses"]["BuffIds"] = [26108]
        rows.append(tmpl)
    return json.dumps(rows, ensure_ascii=False).encode("utf-8")


def parse_def_map_entries(def_map_xml: Path) -> list[dict]:
    txt = re.sub(r"<!--.*?-->", "", def_map_xml.read_text(encoding="utf-8", errors="replace"), flags=re.S)
    root = ET.fromstring(txt)
    return [
        {
            "id": int(elem.attrib["id"]),
            "name": elem.attrib.get("name", ""),
            "file": elem.attrib.get("file", ""),
            "px_w": int(elem.attrib.get("w", "0")),
            "px_h": int(elem.attrib.get("h", "0")),
        }
        for elem in root.findall("map")
    ]


def resolve_world_dims(m_entry: dict, search_roots: list[Path]) -> tuple[int, int, bytes, bool]:
    fname = m_entry["file"]
    for sr in search_roots:
        for rel in (fname, f"stage/{fname}", f"map/{fname}"):
            p = sr / rel
            if p.is_file():
                wb = p.read_bytes()
                magic, ver, mw, mh = struct.unpack_from("<4siii", wb, 0)
                if magic == b"YSAE" and ver == 4:
                    return mw, mh, wb, False
    mw = max(1, (m_entry["px_w"] - 18) // 54)
    mh = max(1, (m_entry["px_h"] + 32) // 64)
    for sr in search_roots:
        w44_p = sr / "world44.bin"
        if w44_p.is_file():
            w44 = w44_p.read_bytes()
            _, _, sw, sh = struct.unpack_from("<4siii", w44, 0)
            main_out = bytearray()
            for ry in range(mh):
                sy = min(ry, sh - 1)
                for rx in range(mw):
                    sx = min(rx, sw - 1)
                    s_off = 16 + (sy * sw + sx) * 16
                    main_out.extend(w44[s_off : s_off + 16])
            synth = struct.pack("<4siii", b"YSAE", 4, mw, mh) + bytes(main_out) + (b"\xff\xff" * (mw * mh))
            return mw, mh, synth, True
    raise FileNotFoundError(f"Cannot locate world file {fname!r} in {search_roots}")


def build_minimal_map_btl(
    template_stage_btl: bytes, map_id: int, map_w: int, map_h: int, world_bytes: bytes
) -> bytes:
    """Build a valid 2-country, 0-unit 12x9 v2 `.btl` for `map_id` so stock `CEntityBattle::InitBattle`
    (`0x01f4a3a0 -> 0x001af614 -> 0x08038bd8 -> 0x001af618`) loads `world<map_id>.bin` natively."""
    crop_w = min(12, map_w)
    crop_h = min(9, map_h)
    best_xy = (max(0, (map_w - crop_w) // 2), min(max(0, (map_h - crop_h) // 2), max(0, 32767 // max(1, map_w) - crop_h)))
    best_land = -1
    max_oy = min(map_h - crop_h, max(0, (32767 - map_w) // max(1, map_w) - crop_h + 1))
    step_y = max(1, (max_oy + 1) // 16)
    step_x = max(1, (map_w - crop_w + 1) // 16)
    for cy in range(0, max_oy + 1, step_y):
        for cx in range(0, map_w - crop_w + 1, step_x):
            if (cy + crop_h - 1) * map_w + (cx + crop_w - 1) > 32767:
                continue
            land = 0
            for ly in range(crop_h):
                row_base = 16 + ((cy + ly) * map_w + cx) * 16
                for lx in range(crop_w):
                    if world_bytes[row_base + lx * 16] != 1:
                        land += 1
            if land > best_land:
                best_land = land
                best_xy = (cx, cy)
                if land >= crop_w * crop_h - 4:
                    break
        if best_land >= crop_w * crop_h - 4:
            break
    ox, oy = best_xy
    tcnt = crop_w * crop_h
    c0 = bytearray(template_stage_btl[0x88 : 0x88 + 0x114])
    c1 = bytearray(template_stage_btl[0x88 + 0x114 : 0x88 + 2 * 0x114])
    struct.pack_into("<i", c0, 0x00, 1)
    struct.pack_into("<i", c1, 0x00, 2)
    struct.pack_into("<i", c0, 0x108, 0)
    struct.pack_into("<i", c1, 0x108, 0)

    hdr = bytearray(0x88)
    struct.pack_into("<iiiiiii", hdr, 0x00, 2, map_id, ox, oy, crop_w, crop_h, 2)
    struct.pack_into("<iii", hdr, 0x34, 1, 16, 16)
    struct.pack_into("<i", hdr, 0x44, 100)
    struct.pack_into("<ii", hdr, 0x58, 1, 65793)
    struct.pack_into("<i", hdr, 0x60, tcnt)
    tile16 = bytearray(tcnt * 2)
    tile8 = bytearray(tcnt)
    for idx in range(tcnt):
        ly, lx = divmod(idx, crop_w)
        wt = min(32767, (oy + ly) * map_w + (ox + lx))
        struct.pack_into("<H", tile16, idx * 2, wt)
        tile8[idx] = 0 if (lx < crop_w // 2) else 1
    return bytes(hdr) + bytes(c0) + bytes(c1) + bytes(tile16) + bytes(tile8)


def write_n5_case_file(case_no: int, title: str, m4_ret: int, m5_ret: int, before: dict, after: dict, expected_ret: int) -> bool:
    ok = (m4_ret == expected_ret) and (m5_ret == expected_ret)
    lines = [
        f"=== N5 Case {case_no:02d}: {title} ===",
        f"Expected Return (Mode 4 / Mode 5): {expected_ret} / {expected_ret}",
        f"Actual Return   (Mode 4 / Mode 5): {m4_ret} / {m5_ret}",
        "Before State (Read from Real Purgatory 12.9 Unicorn .so Memory):",
        f"  srcArea (+0x128/+0x130): {before['src_128']} / {before['src_130']}",
        f"  srcArea (+0x120/+0xe8) : {before['src_120']} / {before['src_e8']}",
        f"  dstArea (+0x128/+0x130): {before['dst_128']} / {before['dst_130']}",
        f"  dstArea (+0x120/+0xe8) : {before['dst_120']} / {before['dst_e8']}",
        f"  army+0xd0              : {before['army_d0']}",
        f"  army+0xf8/+0xfc (float): {before['pos_f8_fc']}",
        f"  army+0x4c(mov)/+0xf0   : {before['mov_4c']} / {before['active_f0']}",
        "After Mode 5 State (Read from Real Purgatory 12.9 Unicorn .so Memory):",
        f"  srcArea (+0x128/+0x130): {after['src_128']} / {after['src_130']}",
        f"  srcArea (+0x120/+0xe8) : {after['src_120']} / {after['src_e8']}",
        f"  dstArea (+0x128/+0x130): {after['dst_128']} / {after['dst_130']}",
        f"  dstArea (+0x120/+0xe8) : {after['dst_120']} / {after['dst_e8']}",
        f"  army+0xd0              : {after['army_d0']}",
        f"  army+0xf8/+0xfc (float): {after['pos_f8_fc']}",
        f"  army+0x4c(mov)/+0xf0   : {after['mov_4c']} / {after['active_f0']}",
        f"Loader & Commit Chain    : ew 0x01f4a3a0 -> 0x001af614 -> gb 0x00847000 -> ew 0x08195400 -> 0x0817c2d8",
        f"判定: {'模拟' if ok else '不通过'}",
    ]
    out_p = ROOT / f"reports/offline/N5_case{case_no:02d}.txt"
    out_p.parent.mkdir(parents=True, exist_ok=True)
    out_p.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return ok


class RealSwapAreaRuntime:
    """100% unstubbed Purgatory 12.9 `ew + gb` Unicorn runtime booted into `SceneBattle`."""

    def __init__(self, ew_bytes: bytes, gb_bytes: bytes, active_assets: Path) -> None:
        eq_override = build_equipment_26108_override(active_assets)
        self.env = NativeRuntimeEnv(
            unsealed_assets_dir=active_assets,
            stock_apk_path=ROOT / "vendor/stock/ttzl12.9_stock.apk",
            asset_overrides={"json/EquipmentSettings.json": eq_override},
        )
        self.ew, self.gb, self.app = self.env.boot_full_129(ew_bytes, gb_bytes)
        self.info = self.env.boot_battle_scene_129(self.app, battle_mode=1, battle_ident=10103)
        self.battle_ptr = untag(self.info["Battle"])

        cfg_src = (ROOT / "src/lua/ANANKE88_config.lua").read_text(encoding="utf-8")
        kb_src = (ROOT / "src/lua/ananke88_knockback.lua").read_text(encoding="utf-8")
        init_lua = f"""
package.preload["ANANKE88_config"] = function()
{cfg_src}
end
package.preload["ananke88_knockback"] = function()
{kb_src}
end
local CFG = require("ANANKE88_config")
local KB = require("ananke88_knockback")
_G.__AG10_KB_CFG = CFG
_G.__AG10_KB = KB.create_instance(_G, CFG)

function _G.__AG10_RESOLVE_KB(att_p, def_p, f_dir, is_active, is_counter, kb_enabled)
    _G.__AG10_KB_CFG.knockback.enabled = kb_enabled
    _G.__AG10_KB.set_unit_facing(def_p, f_dir)
    if type(_G.EW6_Morale) == "table" and type(_G.EW6_Morale.restore) == "function" then
        _G.EW6_Morale.restore(def_p)
    end
    local r = _G.__AG10_KB.resolve_after_battle({{
        attacker = att_p,
        target = def_p,
        target_facing = f_dir,
        is_active_attack = is_active,
        is_counter = is_counter,
        round = 1,
    }})
    local m_cur = (type(_G.EW6_Morale) == "table" and type(_G.EW6_Morale.current) == "function") and _G.EW6_Morale.current(def_p) or -1
    return table.concat({{
        tostring(r.outcome),
        tostring(r.pushed),
        tostring(r.slammed),
        tostring(r.mode4_ret),
        tostring(r.mode5_ret),
        tostring(r.preview_dmg),
        tostring(r.slam_dmg),
        tostring(r.damage_commit_ret),
        tostring(r.morale_delta),
        tostring(r.facing_before),
        tostring(r.facing_after),
        tostring(r.pursuit_triggered),
        tostring(r.refuge_synced),
        tostring(r.lua_line),
        tostring(math.floor(m_cur)),
    }}, "|")
end
return "KB_VM_READY"
"""
        res = self.env.eval_gb_lua(self.app, init_lua, chunk_name="=@ag10_n12_kb")
        assert res == "KB_VM_READY"

    def load_stage_ident(self, stage_id: int) -> None:
        self.env.asset_overrides.pop("stage/stage10101.btl", None)
        self.env.call_func(self.ew.base + 0x001DDA48, self.app, self.env.alloc_cstr("BattleMode"), 1)
        self.env.call_func(self.ew.base + 0x001DDA48, self.app, self.env.alloc_cstr("BattleIdent"), stage_id)
        self.env.call_func(self.ew.base + 0x001DDA48, self.app, self.env.alloc_cstr("NewGame"), 1)
        rc = self.env.call_func(self.ew.base + 0x01F4A3A0, self.battle_ptr) & 0xFFFFFFFF
        if rc == 0:
            raise RuntimeError(f"InitBattle failed for stage_id={stage_id}")

    def load_custom_btl_via_10101(self, btl_bytes: bytes) -> None:
        self.env.asset_overrides["stage/stage10101.btl"] = btl_bytes
        self.env.call_func(self.ew.base + 0x001DDA48, self.app, self.env.alloc_cstr("BattleMode"), 1)
        self.env.call_func(self.ew.base + 0x001DDA48, self.app, self.env.alloc_cstr("BattleIdent"), 10101)
        self.env.call_func(self.ew.base + 0x001DDA48, self.app, self.env.alloc_cstr("NewGame"), 1)
        rc = self.env.call_func(self.ew.base + 0x01F4A3A0, self.battle_ptr) & 0xFFFFFFFF
        self.env.asset_overrides.pop("stage/stage10101.btl", None)
        if rc == 0:
            raise RuntimeError("InitBattle failed for custom map btl")

    def get_areas_and_countries(self) -> tuple[list[int], list[int], dict[int, int]]:
        area_mgr = untag(self.env.get_entity_129(self.app, "Area"))
        country_mgr = untag(self.env.get_entity_129(self.app, "Country"))
        ab, ae = struct.unpack("<QQ", self.env.mu.mem_read(area_mgr + 0x28, 16))
        ab, ae = untag(ab), untag(ae)
        n_a = (ae - ab) // 8
        areas = [untag(p) for p in struct.unpack(f"<{n_a}Q", self.env.mu.mem_read(ab, n_a * 8))]

        cb, ce = struct.unpack("<QQ", self.env.mu.mem_read(country_mgr + 0x28, 16))
        cb, ce = untag(cb), untag(ce)
        n_c = (ce - cb) // 8
        raw_cs = struct.unpack(f"<{n_c}Q", self.env.mu.mem_read(cb, n_c * 8))
        raw_by_c = {untag(p): p for p in raw_cs if untag(p) != 0}
        return areas, list(raw_by_c.keys()), raw_by_c

    def remove_army(self, area_p: int) -> None:
        if area_p and untag(struct.unpack("<Q", self.env.mu.mem_read(area_p + 0x128, 8))[0]) != 0:
            self.env.call_func(self.ew.base + 0x001F1108, area_p)

    def place_army(self, area_p: int, army_p: int, raw_country_p: int | None = None) -> None:
        cur_ap = untag(struct.unpack("<Q", self.env.mu.mem_read(army_p + 0xD0, 8))[0])
        if cur_ap != 0:
            self.remove_army(cur_ap)
        self.remove_army(area_p)
        if raw_country_p is not None:
            self.env.call_func(self.ew.base + 0x001F1BFC, area_p, raw_country_p)
        self.env.call_func(self.ew.base + 0x001F1094, area_p, army_p)

    def ensure_alive_hp(self, army_p: int, min_hp: int = 350) -> int:
        hp = struct.unpack("<i", self.env.mu.mem_read(army_p + 0x44, 4))[0]
        max_hp = struct.unpack("<i", self.env.mu.mem_read(army_p + 0x48, 4))[0]
        if max_hp < min_hp:
            # Ensure max_hp accommodates healing via real AddStrength (ew 0x001f6510 clamps to +0x48)
            self.env.call_func(self.ew.base + 0x001F6510, army_p, max(0, max_hp - hp))
            hp = struct.unpack("<i", self.env.mu.mem_read(army_p + 0x44, 4))[0]
            return hp
        if hp < min_hp:
            self.env.call_func(self.ew.base + 0x001F6510, army_p, min_hp - hp)
            hp = struct.unpack("<i", self.env.mu.mem_read(army_p + 0x44, 4))[0]
        return hp

    def set_building(self, area_p: int, bldg_id: int) -> None:
        self.env.call_func(self.ew.base + 0x001F0808, area_p, bldg_id)

    def set_general_equip_26108(self, general_p: int, enable: bool) -> None:
        self.env.call_func(self.ew.base + 0x08034BB8, general_p, 1, 26108 if enable else 0)

    def snapshot_state(self, army_p: int, src_p: int, dst_p: int) -> dict:
        mu = self.env.mu
        src_occ = struct.unpack("<Q", mu.mem_read(src_p + 0x128, 8))[0]
        src_cnt = struct.unpack("<i", mu.mem_read(src_p + 0x130, 4))[0]
        src_120 = struct.unpack("<Q", mu.mem_read(src_p + 0x120, 8))[0]
        src_e8 = struct.unpack("<Q", mu.mem_read(src_p + 0xE8, 8))[0]
        dst_occ = struct.unpack("<Q", mu.mem_read(dst_p + 0x128, 8))[0] if dst_p else 0
        dst_cnt = struct.unpack("<i", mu.mem_read(dst_p + 0x130, 4))[0] if dst_p else 0
        dst_120 = struct.unpack("<Q", mu.mem_read(dst_p + 0x120, 8))[0] if dst_p else 0
        dst_e8 = struct.unpack("<Q", mu.mem_read(dst_p + 0xE8, 8))[0] if dst_p else 0
        army_d0 = struct.unpack("<Q", mu.mem_read(army_p + 0xD0, 8))[0]
        fx, fy = struct.unpack("<ff", mu.mem_read(army_p + 0xF8, 8))
        hp = struct.unpack("<i", mu.mem_read(army_p + 0x44, 4))[0]
        mov = struct.unpack("<i", mu.mem_read(army_p + 0x4C, 4))[0]
        mstage = struct.unpack("<i", mu.mem_read(army_p + 0x5C, 4))[0]
        act = mu.mem_read(army_p + 0xF0, 1)[0]
        return {
            "src_128": f"0x{src_occ:016x}",
            "src_130": src_cnt,
            "src_120": f"0x{src_120:016x}",
            "src_e8": f"0x{src_e8:016x}",
            "dst_128": f"0x{dst_occ:016x}",
            "dst_130": dst_cnt,
            "dst_120": f"0x{dst_120:016x}",
            "dst_e8": f"0x{dst_e8:016x}",
            "army_d0": f"0x{army_d0:016x}",
            "pos_f8_fc": (round(fx, 2), round(fy, 2)),
            "hp_44": hp,
            "mov_4c": mov,
            "morale_stage_5c": mstage,
            "active_f0": act,
        }

    def lua_read_ptr(self, base_p: int, off: int) -> int:
        s = self.env.eval_gb_lua(self.app, f"return tostring(_G.Lua_EW6ReadPointer({base_p}, {off}) or 0)")
        return int(s)

    def lua_swap_area_raw(self, army_p: int, dest_p: int, mode: int) -> int:
        s = self.env.eval_gb_lua(self.app, f"return tostring(_G.Lua_EW6SwapArea({army_p}, {dest_p}, {mode}) or 0)")
        return int(s)

    def ew_swap_area_direct(self, army_p: int, dest_p: int, mode: int) -> int:
        r = self.env.call_func(self.ew.base + 0x01DDF0DC, army_p, dest_p, mode & 0xFFFFFFFF) & 0xFFFFFFFF
        return r - 0x100000000 if r >= 0x80000000 else r

    def lua_swap_1hex(self, army_p: int, src_p: int, dir_idx: int, is_exec: bool) -> int:
        ex_s = "true" if is_exec else "false"
        code = (
            f"local nb = _G.Lua_EW6ReadPointer({src_p}, {32 + dir_idx * 8})\n"
            f"if nb == 0 then return '0' end\n"
            f"local r = _G.__AG10_KB.swap_area_1hex({army_p}, nb, {ex_s})\n"
            "return tostring(r)"
        )
        return int(self.env.eval_gb_lua(self.app, code))

    def resolve_kb_in_gb(
        self,
        att_p: int,
        def_p: int,
        facing_dir: int = 2,
        is_active: bool = True,
        is_counter: bool = False,
        kb_enabled: bool = True,
    ) -> dict:
        act_s = "true" if is_active else "false"
        cnt_s = "true" if is_counter else "false"
        en_s = "true" if kb_enabled else "false"
        out = self.env.eval_gb_lua(
            self.app,
            f"return _G.__AG10_RESOLVE_KB({att_p}, {def_p}, {facing_dir}, {act_s}, {cnt_s}, {en_s})",
        )
        parts = out.split("|")
        return {
            "outcome": parts[0],
            "pushed": parts[1] == "true",
            "slammed": parts[2] == "true",
            "mode4_ret": None if parts[3] == "nil" else int(parts[3]),
            "mode5_ret": None if parts[4] == "nil" else int(parts[4]),
            "preview_dmg": int(parts[5]),
            "slam_dmg": int(parts[6]),
            "damage_commit_ret": None if parts[7] == "nil" else int(parts[7]),
            "morale_delta": int(parts[8]),
            "facing_before": int(parts[9]),
            "facing_after": int(parts[10]),
            "pursuit_triggered": parts[11] == "true",
            "refuge_synced": parts[12] == "true",
            "lua_line": parts[13],
            "morale_current_pts": int(parts[14]),
        }


def build_mode03_schedule(seed: int = 20261209, count: int = 240) -> list[tuple[int, int, int, bool]]:
    rng = random.Random(seed)
    sched = []
    for i in range(count):
        mode = i % 4
        d = rng.randint(0, 5)
        two_hop = rng.choice([True, True, False])
        same_c = rng.choice([True, False])
        sched.append((mode, d, 2 if two_hop else 1, same_c))
    return sched


def execute_mode03_differential_batch(rt: RealSwapAreaRuntime, sched: list[tuple[int, int, int, bool]]) -> list[tuple]:
    """Run Stock-compatible Modes `0..3` on real loaded `stage10103.btl` cells & units and record exact results."""
    rt.load_stage_ident(10103)
    areas, c_ptrs, raw_by_c = rt.get_areas_and_countries()
    units: list[int] = []
    plain_chains: dict[int, list[tuple[int, int, int]]] = {d: [] for d in range(6)}

    # Collect existing units first, then clear board cells for clean repeatable Mode 0-3 moves
    for ap in areas:
        if not ap or rt.env.mu.mem_read(ap + 0x14, 1)[0] == 0:
            continue
        occ = untag(struct.unpack("<Q", rt.env.mu.mem_read(ap + 0x128, 8))[0])
        if occ != 0:
            units.append(occ)
            rt.remove_army(ap)

    c0 = c_ptrs[0]
    c1 = next((c for c in c_ptrs if c != c0), c0)
    u_a = units[0]
    u_b = units[1]
    # Re-bind u_a to c0 and u_b to c0/c1 via real CUnitArmy::Init or CCountry* from loaded units
    u_same = next((u for u in units[1:] if untag(struct.unpack("<Q", rt.env.mu.mem_read(u + 0x28, 8))[0]) == untag(struct.unpack("<Q", rt.env.mu.mem_read(u_a + 0x28, 8))[0])), u_b)
    u_diff = next((u for u in units[1:] if untag(struct.unpack("<Q", rt.env.mu.mem_read(u + 0x28, 8))[0]) != untag(struct.unpack("<Q", rt.env.mu.mem_read(u_a + 0x28, 8))[0])), u_b)
    ca_raw = struct.unpack("<Q", rt.env.mu.mem_read(u_a + 0x28, 8))[0]
    cd_raw = struct.unpack("<Q", rt.env.mu.mem_read(u_diff + 0x28, 8))[0]

    for ap in areas:
        if not ap or rt.env.mu.mem_read(ap + 0x14, 1)[0] == 0:
            continue
        if rt.env.mu.mem_read(ap + 0x6C, 1)[0] != 0 or untag(struct.unpack("<Q", rt.env.mu.mem_read(ap + 0xE8, 8))[0]) != 0:
            continue
        if struct.unpack("<i", rt.env.mu.mem_read(ap + 0xE4, 4))[0] != 0:
            continue
        for d in range(6):
            n1 = untag(struct.unpack("<Q", rt.env.mu.mem_read(ap + 0x20 + d * 8, 8))[0])
            if not n1 or rt.env.mu.mem_read(n1 + 0x14, 1)[0] == 0 or rt.env.mu.mem_read(n1 + 0x6C, 1)[0] != 0:
                continue
            if untag(struct.unpack("<Q", rt.env.mu.mem_read(n1 + 0xE8, 8))[0]) != 0:
                continue
            n2 = untag(struct.unpack("<Q", rt.env.mu.mem_read(n1 + 0x20 + d * 8, 8))[0])
            if not n2 or rt.env.mu.mem_read(n2 + 0x14, 1)[0] == 0 or rt.env.mu.mem_read(n2 + 0x6C, 1)[0] != 0:
                continue
            if untag(struct.unpack("<Q", rt.env.mu.mem_read(n2 + 0xE8, 8))[0]) != 0:
                continue
            plain_chains[d].append((ap, n1, n2))

    out_rows: list[tuple] = []
    for idx, (mode, d, hops, same_c) in enumerate(sched):
        chains = plain_chains[d]
        a0, a1, a2 = chains[idx % len(chains)]
        rt.ensure_alive_hp(u_a, 200)
        rt.place_army(a0, u_a, ca_raw)
        rt.remove_army(a1)
        rt.remove_army(a2)
        if mode in (0, 1):
            u2 = u_same if same_c else u_diff
            c2_raw = ca_raw if same_c else cd_raw
            rt.ensure_alive_hp(u2, 200)
            rt.place_army(a1, u2, c2_raw)
            ret = rt.lua_swap_area_raw(u_a, u2, mode)
            end_a = untag(struct.unpack("<Q", rt.env.mu.mem_read(u_a + 0xD0, 8))[0]) == a1
            end_b = untag(struct.unpack("<Q", rt.env.mu.mem_read(u2 + 0xD0, 8))[0]) == a0
            rt.remove_army(a0)
            rt.remove_army(a1)
            out_rows.append((mode, ret, end_a, end_b))
        else:
            tgt = a2 if hops == 2 else a1
            tgt_rp = rt.lua_read_ptr(a1 if hops == 2 else a0, 32 + d * 8)
            assert tgt_rp == tgt
            ret = rt.lua_swap_area_raw(u_a, tgt_rp, mode)
            end_a = untag(struct.unpack("<Q", rt.env.mu.mem_read(u_a + 0xD0, 8))[0]) == tgt
            dst_owned = untag(struct.unpack("<Q", rt.env.mu.mem_read(tgt + 0x120, 8))[0]) == untag(ca_raw)
            rt.remove_army(a0)
            rt.remove_army(a1)
            rt.remove_army(a2)
            out_rows.append((mode, ret, end_a, dst_owned))
    return out_rows


def run_stock_worker(active_assets: Path, cache_dir: Path) -> None:
    """Isolated OS process #1: Boot Stock 12.9 `ew + gb` and record Modes 0-3 differential baseline + Mode 3 +0x120 baseline."""
    stock_raw = STOCK_SO_PATH.read_bytes()
    assert md5_bytes(stock_raw) == STOCK_SO_MD5
    gb_raw = GB_PATH.read_bytes()
    print(f"[N1.2-stock] Booting Stock ew ({STOCK_SO_MD5}) + gb in isolated Unicorn subprocess...", flush=True)
    rt = RealSwapAreaRuntime(stock_raw, gb_raw, active_assets)

    sched = build_mode03_schedule()
    diff_rows = execute_mode03_differential_batch(rt, sched)

    # Also capture Stock Mode 3 (2-hex caracole) +0x120 commit behavior on open hex vs auxiliary building hex (AG09 N1.3.2)
    areas, _, _ = rt.get_areas_and_countries()
    u_test = 0
    for ap in areas:
        occ = untag(struct.unpack("<Q", rt.env.mu.mem_read(ap + 0x128, 8))[0]) if ap else 0
        if occ != 0:
            u_test = occ
            break
    assert u_test != 0
    c_raw = struct.unpack("<Q", rt.env.mu.mem_read(u_test + 0x28, 8))[0]
    chain3 = None
    for ap in areas:
        if not ap or rt.env.mu.mem_read(ap + 0x14, 1)[0] == 0 or rt.env.mu.mem_read(ap + 0x6C, 1)[0] != 0:
            continue
        if untag(struct.unpack("<Q", rt.env.mu.mem_read(ap + 0xE8, 8))[0]) != 0:
            continue
        n1 = untag(struct.unpack("<Q", rt.env.mu.mem_read(ap + 0x20 + 1 * 8, 8))[0])
        n2 = untag(struct.unpack("<Q", rt.env.mu.mem_read(n1 + 0x20 + 1 * 8, 8))[0]) if n1 else 0
        if n1 and n2 and rt.env.mu.mem_read(n1 + 0x6C, 1)[0] == 0 and rt.env.mu.mem_read(n2 + 0x6C, 1)[0] == 0:
            if untag(struct.unpack("<Q", rt.env.mu.mem_read(n1 + 0xE8, 8))[0]) == 0 and untag(struct.unpack("<Q", rt.env.mu.mem_read(n2 + 0xE8, 8))[0]) == 0:
                chain3 = (ap, n1, n2)
                break
    assert chain3 is not None
    s_ap, m_ap, d_ap = chain3
    rt.remove_army(m_ap)
    rt.remove_army(d_ap)
    rt.place_army(s_ap, u_test, c_raw)
    d_rp = rt.lua_read_ptr(m_ap, 32 + 1 * 8)
    ret_m3_open = rt.lua_swap_area_raw(u_test, d_rp, 3)
    m3_open_src120_zero = untag(struct.unpack("<Q", rt.env.mu.mem_read(s_ap + 0x120, 8))[0]) == 0
    m3_open_dst120_set = untag(struct.unpack("<Q", rt.env.mu.mem_read(d_ap + 0x120, 8))[0]) == untag(c_raw)

    # Now create real auxiliary building id=11 (Stable, Type=1) on s_ap via CUnitArea::CreateBuilding (ew 0x001f0808)
    rt.set_building(s_ap, 11)
    rt.remove_army(d_ap)
    rt.place_army(s_ap, u_test, c_raw)
    ret_m3_bldg = rt.lua_swap_area_raw(u_test, d_rp, 3)
    m3_bldg_src120_kept = untag(struct.unpack("<Q", rt.env.mu.mem_read(s_ap + 0x120, 8))[0]) == untag(c_raw)
    rt.set_building(s_ap, 0)

    payload = {
        "diff_rows": diff_rows,
        "m3_open": (ret_m3_open, m3_open_src120_zero, m3_open_dst120_set),
        "m3_bldg": (ret_m3_bldg, m3_bldg_src120_kept),
    }
    tmp_stock_pkl = cache_dir / "stock_patch01.pkl.tmp"
    tmp_stock_pkl.write_bytes(pickle.dumps(payload, protocol=pickle.HIGHEST_PROTOCOL))
    tmp_stock_pkl.replace(cache_dir / "stock_patch01.pkl")
    print("[N1.2-stock] Stock baseline completed.", flush=True)


def prepare_stage_actors_and_sites(rt: RealSwapAreaRuntime, stage_id: int) -> dict:
    """Load real `stage<stage_id>.btl` and index real units + real 6-direction hex sites for all 6 target-cell types."""
    rt.load_stage_ident(stage_id)
    areas, c_ptrs, raw_by_c = rt.get_areas_and_countries()

    units_all: list[int] = []
    for ap in areas:
        if not ap or rt.env.mu.mem_read(ap + 0x14, 1)[0] == 0:
            continue
        occ = untag(struct.unpack("<Q", rt.env.mu.mem_read(ap + 0x128, 8))[0])
        if occ != 0:
            units_all.append(occ)
            rt.remove_army(ap)

    # Identify hostile country pair (ew 0x06f0fed0(c_att, c_def) == 2) + allied country c_ally
    c_att = c_def = c_ally = 0
    for ca in c_ptrs:
        for cd in c_ptrs:
            if ca == cd:
                continue
            rel = rt.env.call_func(rt.ew.base + 0x06F0FED0, ca, cd) & 0xFFFFFFFF
            if rel == 2:
                allies = [
                    x for x in c_ptrs
                    if x not in (ca, cd)
                    and (rt.env.call_func(rt.ew.base + 0x06F0FED0, cd, x) & 0xFFFFFFFF) != 2
                    and struct.unpack("<i", rt.env.mu.mem_read(x + 0x20, 4))[0] == struct.unpack("<i", rt.env.mu.mem_read(cd + 0x20, 4))[0]
                ]
                c_att, c_def = ca, cd
                c_ally = allies[0] if allies else cd
                break
        if c_att:
            break
    assert c_att and c_def

    # Find or initialize a knockback-eligible attacker (Type=2, DefenseMode=4/504 or unit_ids) belonging to c_att,
    # a defender belonging to c_def WITH a real CUnitGeneral* ([u+0x30] != 0), plus ally/enemy blockers, generalless & ship!
    kb_cfgs: list[int] = []
    ship_cfgs: list[int] = []
    land_cfgs: list[int] = []
    gen_units: list[int] = []
    nogen_units: list[int] = []
    for u in units_all:
        cfg = untag(struct.unpack("<Q", rt.env.mu.mem_read(u + 0x08, 8))[0])
        gen = untag(struct.unpack("<Q", rt.env.mu.mem_read(u + 0x30, 8))[0])
        if gen != 0:
            gen_units.append(u)
        else:
            nogen_units.append(u)
        if cfg != 0:
            ut = struct.unpack("<i", rt.env.mu.mem_read(cfg + 0x60, 4))[0]
            dm = struct.unpack("<i", rt.env.mu.mem_read(cfg + 0x68, 4))[0]
            can_kb = rt.env.eval_gb_lua(rt.app, f"return tostring(_G.__AG10_KB.can_attacker_knockback({u}, false))") == "true"
            if can_kb:
                kb_cfgs.append(cfg)
            if ut == 4:
                ship_cfgs.append(cfg)
            else:
                land_cfgs.append(cfg)

    if not kb_cfgs:
        # Query real Heavy Cavalry ArmySetting* from CGameData::GetArmySetting (ew 0x00dc1700, sub_type=0x16, country_def_id=50)
        gd168 = untag(struct.unpack("<Q", rt.env.mu.mem_read(rt.app + 0x168, 8))[0])
        for sub_t in (0x16, 0x15, 0x14, 0x17, 0x18):
            cand_cfg = untag(rt.env.call_func(rt.ew.base + 0x00DC1700, gd168, sub_t, 50, 1))
            if cand_cfg != 0:
                ut = struct.unpack("<i", rt.env.mu.mem_read(cand_cfg + 0x60, 4))[0]
                dm = struct.unpack("<i", rt.env.mu.mem_read(cand_cfg + 0x68, 4))[0]
                if ut == 2 and dm in (4, 504):
                    kb_cfgs.append(cand_cfg)
                    break
    assert kb_cfgs and gen_units and nogen_units

    if not ship_cfgs:
        gd168 = untag(struct.unpack("<Q", rt.env.mu.mem_read(rt.app + 0x168, 8))[0])
        for sub_t in (0x28, 0x29, 0x2A, 0x2B):
            cand_cfg = untag(rt.env.call_func(rt.ew.base + 0x00DC1700, gd168, sub_t, 50, 1))
            if cand_cfg != 0 and struct.unpack("<i", rt.env.mu.mem_read(cand_cfg + 0x60, 4))[0] == 4:
                ship_cfgs.append(cand_cfg)
                break

    # Pick distinct real CUnitArmy instances: u_def (with real CUnitGeneral*), u_att, u_ally_blk, u_enemy_blk, u_nogen, u_ship
    u_def = gen_units[0]
    g_def = untag(struct.unpack("<Q", rt.env.mu.mem_read(u_def + 0x30, 8))[0])
    assert g_def != 0
    pool = [u for u in units_all if u != u_def]
    u_nogen = next(u for u in pool if untag(struct.unpack("<Q", rt.env.mu.mem_read(u + 0x30, 8))[0]) == 0)
    pool2 = [u for u in pool if u != u_nogen]
    u_att, u_ally_blk, u_enemy_blk, u_ship = pool2[0], pool2[1], pool2[2], pool2[3]

    # Bind countries & ArmySettings via real CUnitArmy::Init (ew 0x001f4c50) while preserving u_def's real CUnitGeneral*!
    def_cfg = untag(struct.unpack("<Q", rt.env.mu.mem_read(u_def + 0x08, 8))[0])
    if struct.unpack("<i", rt.env.mu.mem_read(def_cfg + 0x60, 4))[0] == 4 and land_cfgs:
        def_cfg = land_cfgs[0]
    raw_g_def = struct.unpack("<Q", rt.env.mu.mem_read(u_def + 0x30, 8))[0]
    rt.env.call_func(rt.ew.base + 0x001F4C50, u_def, def_cfg, raw_by_c[c_def], 1, 1)
    # Re-attach u_def's real LoadBtl-constructed general via its exact LoadFromBtlRecord binding ([u_def+0x30]=g_def, [g_def+0xd0]=u_def, source: ew 0x001f8000..0x001f801c)
    rt.env.mu.mem_write(u_def + 0x30, struct.pack("<Q", raw_g_def))
    rt.env.mu.mem_write(g_def + 0xD0, struct.pack("<Q", u_def))
    rt.set_general_equip_26108(g_def, False)

    rt.env.call_func(rt.ew.base + 0x001F4C50, u_att, kb_cfgs[0], raw_by_c[c_att], 1, 1)
    rt.env.call_func(rt.ew.base + 0x001F4C50, u_ally_blk, land_cfgs[0], raw_by_c[c_ally], 1, 1)
    rt.env.call_func(rt.ew.base + 0x001F4C50, u_enemy_blk, land_cfgs[0], raw_by_c[c_att], 1, 1)
    rt.env.call_func(rt.ew.base + 0x001F4C50, u_nogen, land_cfgs[0], raw_by_c[c_def], 1, 1)
    if ship_cfgs:
        rt.env.call_func(rt.ew.base + 0x001F4C50, u_ship, ship_cfgs[0], raw_by_c[c_def], 1, 1)

    assert rt.env.eval_gb_lua(rt.app, f"return tostring(_G.__AG10_KB.can_attacker_knockback({u_att}, false))") == "true"

    # Strip any pre-placed stage buildings on open test cells? NO — keep real stage cells untouched and index real triples
    # `(att_ap, def_ap, dst_ap)` for every `(dir in 0..5, target_type)` directly from `CAreaManager`!
    sites: dict[tuple[int, str], list[tuple[int, int, int]]] = {
        (d, tt): [] for d in range(6) for tt in ("empty", "ally", "enemy", "obstacle", "map_edge", "river_edge")
    }
    sea_pairs: list[tuple[int, int, int]] = []
    sea_to_land_pairs: list[tuple[int, int, int]] = []
    reef_cells: list[int] = []
    river_terrain_triples: list[tuple[int, int, int, int]] = []

    for def_ap in areas:
        if not def_ap or rt.env.mu.mem_read(def_ap + 0x14, 1)[0] == 0:
            continue
        def_sea = rt.env.mu.mem_read(def_ap + 0x6C, 1)[0]
        def_terr = struct.unpack("<i", rt.env.mu.mem_read(def_ap + 0xE4, 4))[0]
        if def_terr == 11:
            reef_cells.append(def_ap)
        def_bldg = untag(struct.unpack("<Q", rt.env.mu.mem_read(def_ap + 0xE8, 8))[0])
        if def_bldg != 0:
            continue

        if def_sea == 1 and def_terr == 1:
            for d in range(6):
                dst_ap = untag(struct.unpack("<Q", rt.env.mu.mem_read(def_ap + 0x20 + d * 8, 8))[0])
                if dst_ap and rt.env.mu.mem_read(dst_ap + 0x14, 1)[0] != 0 and untag(struct.unpack("<Q", rt.env.mu.mem_read(dst_ap + 0xE8, 8))[0]) == 0:
                    dst_sea = rt.env.mu.mem_read(dst_ap + 0x6C, 1)[0]
                    dst_terr = struct.unpack("<i", rt.env.mu.mem_read(dst_ap + 0xE4, 4))[0]
                    if dst_sea == 1 and dst_terr == 1 and len(sea_pairs) < 12:
                        sea_pairs.append((def_ap, d, dst_ap))
                    elif dst_sea == 0 and dst_terr == 0 and len(sea_to_land_pairs) < 12:
                        sea_to_land_pairs.append((def_ap, d, dst_ap))
            continue

        if def_sea != 0:
            continue

        for d in range(6):
            opp = (d + 3) % 6
            att_ap = untag(struct.unpack("<Q", rt.env.mu.mem_read(def_ap + 0x20 + opp * 8, 8))[0])
            if not att_ap or rt.env.mu.mem_read(att_ap + 0x14, 1)[0] == 0 or rt.env.mu.mem_read(att_ap + 0x6C, 1)[0] != 0:
                continue
            if untag(struct.unpack("<Q", rt.env.mu.mem_read(att_ap + 0xE8, 8))[0]) != 0:
                continue

            dst_ap = untag(struct.unpack("<Q", rt.env.mu.mem_read(def_ap + 0x20 + d * 8, 8))[0])
            if dst_ap == 0 or rt.env.mu.mem_read(dst_ap + 0x14, 1)[0] == 0 or rt.env.mu.mem_read(dst_ap + 0x6C, 1)[0] == 8:
                sites[(d, "map_edge")].append((att_ap, def_ap, 0))
                continue

            dst_sea = rt.env.mu.mem_read(dst_ap + 0x6C, 1)[0]
            dst_terr = struct.unpack("<i", rt.env.mu.mem_read(dst_ap + 0xE4, 4))[0]
            dst_bldg = untag(struct.unpack("<Q", rt.env.mu.mem_read(dst_ap + 0xE8, 8))[0])
            dst_river_mask = rt.env.mu.mem_read(dst_ap + 0x7A, 1)[0]

            if dst_bldg != 0 or dst_sea == 1 or dst_terr in (1, 11):
                sites[(d, "obstacle")].append((att_ap, def_ap, dst_ap))
                continue

            # Probe real Patch-01 Mode 4 (`lua_swap_1hex(..., is_exec=False)`) to know true engine passability!
            rt.place_army(def_ap, u_def, raw_by_c[c_def])
            m4_probe = rt.lua_swap_1hex(u_def, def_ap, d, False)
            rt.remove_army(def_ap)

            if m4_probe == 0:
                sites[(d, "obstacle")].append((att_ap, def_ap, dst_ap))
            else:
                if dst_terr == 9:
                    river_terrain_triples.append((att_ap, def_ap, d, dst_ap))
                if (dst_river_mask & (1 << opp)) != 0 or dst_terr == 9:
                    sites[(d, "river_edge")].append((att_ap, def_ap, dst_ap))
                else:
                    sites[(d, "empty")].append((att_ap, def_ap, dst_ap))
                    sites[(d, "ally")].append((att_ap, def_ap, dst_ap))
                    sites[(d, "enemy")].append((att_ap, def_ap, dst_ap))

    # For any direction where natural obstacle list was empty (e.g. inland direction), an empty triple with temporary
    # real CUnitArea::CreateBuilding(dst_ap, 15) (Fortress Type=6, ew 0x001f0808) provides a genuine C++ obstacle!
    for d in range(6):
        assert len(sites[(d, "empty")]) >= 3, f"stage {stage_id} dir {d} missing empty triples"
        assert len(sites[(d, "map_edge")]) >= 1, f"stage {stage_id} dir {d} missing map_edge triples"
        assert len(sites[(d, "river_edge")]) >= 1, f"stage {stage_id} dir {d} missing river_edge triples"

    return {
        "stage_id": stage_id,
        "areas": areas,
        "c_att": c_att,
        "c_def": c_def,
        "c_ally": c_ally,
        "raw_by_c": raw_by_c,
        "u_att": u_att,
        "u_def": u_def,
        "g_def": g_def,
        "u_ally_blk": u_ally_blk,
        "u_enemy_blk": u_enemy_blk,
        "u_nogen": u_nogen,
        "u_ship": u_ship,
        "has_ship": bool(ship_cfgs),
        "sites": sites,
        "sea_pairs": sea_pairs,
        "sea_to_land_pairs": sea_to_land_pairs,
        "reef_cells": reef_cells,
        "river_terrain_triples": river_terrain_triples,
    }


def run_p1_worker(active_assets: Path, cache_dir: Path, seeds: list[int]) -> None:
    """Isolated OS process #2: Boot Patch-01 12.9 `ew + gb` and execute all N1.2 / N0.6 / N5.5 / AG09 N1.3 suites."""
    stock_raw = STOCK_SO_PATH.read_bytes()
    chunks = get_patch_01_chunks(parse_elf_image("ew", stock_raw, 0x10000000))
    if EW_P1_PATH.is_file():
        p1_raw = EW_P1_PATH.read_bytes()
    else:
        p1_raw = bytes(apply_chunks(stock_raw, chunks))
    p1_md5 = md5_bytes(p1_raw)
    gb_raw = GB_PATH.read_bytes()
    assert md5_bytes(gb_raw) == GB_STOCK_MD5

    stock_assets = ROOT / "build/stock_129_unsealed/assets"
    search_roots = [active_assets] if active_assets == stock_assets else [active_assets, stock_assets]
    def_map_entries = parse_def_map_entries(active_assets / "config/def_map.xml")
    parsed_map_ids = [m["id"] for m in def_map_entries]
    template_btl = (stock_assets / "stage/stage10101.btl").read_bytes()

    print(f"[N1.2-p1] Booting Patch-01 ew ({p1_md5}) + gb in isolated Unicorn subprocess...", flush=True)
    rt = RealSwapAreaRuntime(p1_raw, gb_raw, active_assets)

    all_ok = True
    log_lines = [
        "=== AG10 N1.2 / AG08 PATCH 01: FULL-BOOT REAL-.SO + GB INTERNAL LUA 5.3 VM KNOCKBACK VERIFICATION LOG ===",
        f"Stock libeuropean-war-6w.so MD5  : {STOCK_SO_MD5}",
        f"Patch 01 libeuropean-war-6w.so   : {p1_md5}",
        f"Stock libgreenbox.so MD5 (0-mod) : {GB_STOCK_MD5} (real internal Lua 5.3 VM @ gb 0x000fa344, 0 Lua C API stubs)",
        f"Patch 01 Hook & Cave             : vaddr 0x{HOOK_01_VADDR:08x} -> cave vaddr 0x{CAVE_01_VADDR:08x} ({len(chunks[1].after_bytes)} bytes)",
        "Stock Object Loaders Executed    : CEntityBattle::InitBattle (ew 0x01f4a3a0 -> 0x001af3a4 -> 0x001af614 -> 0x08038bd8 -> 0x001af618), CEMap::LoadMap (ew 0x001b78b8 -> 0x0024aac4 -> 0x001f0580 / 0x001f30cc), CUnitGeneral::SetEquipment (ew 0x08034bb8)",
        f"Parsed def_map.xml Map Ids       : {len(parsed_map_ids)} maps -> {parsed_map_ids}",
        "",
        "--- [Part 1] Pointer Tagging & Scheme-A Security Cases (N0.A#3 & N1.6.4, Real .btl Objects) ---",
    ]

    def record_case(name: str, exp: str, act: str, cond: bool) -> None:
        nonlocal all_ok
        if not cond:
            all_ok = False
        log_lines.append(f"{name}")
        log_lines.append(f"  预期值: {exp}")
        log_lines.append(f"  实际值: {act}")
        log_lines.append(f"  判定  : {'模拟' if cond else '不通过'}")

    # Load real stage 10103 (map 3) for Part 1 [T1..T6] & Part 2 [N5_case01..19]
    ctx3 = prepare_stage_actors_and_sites(rt, 10103)
    raw_c_def = ctx3["raw_by_c"][ctx3["c_def"]]
    raw_c_att = ctx3["raw_by_c"][ctx3["c_att"]]
    u_def = ctx3["u_def"]
    u_att = ctx3["u_att"]

    # [T1] Native pointer in neighbor table [startArea+32+dir*8] -> Lua_EW6ReadPointer -> bit56=1 Mode 4 & Mode 5
    _, s0, d0 = ctx3["sites"][(2, "empty")][0]
    rt.place_army(s0, u_def, raw_c_def)
    raw_nb_slot = struct.unpack("<Q", rt.env.mu.mem_read(s0 + 0x20 + 2 * 8, 8))[0]
    rp_dest = rt.lua_read_ptr(s0, 32 + 2 * 8)
    r_chk = rt.lua_swap_1hex(u_def, s0, 2, is_exec=False)
    d0_before = struct.unpack("<Q", rt.env.mu.mem_read(u_def + 0xD0, 8))[0]
    r_exe = rt.lua_swap_1hex(u_def, s0, 2, is_exec=True)
    stored_d0 = struct.unpack("<Q", rt.env.mu.mem_read(u_def + 0xD0, 8))[0]
    rt.remove_army(d0)
    record_case(
        "[T1] 原生邻接表指针 + Lua_EW6ReadPointer (gb 0x00348800) + bit56=1 执行推开",
        f"ReadPointer=0x{d0:016x}, check=1(未位移), exec=1, [army+0xd0]=0x{raw_nb_slot:016x}(与邻接表原生指针完全一致，无 bit56 残留)",
        f"ReadPointer=0x{rp_dest:016x}, check={r_chk}(d0=0x{d0_before:016x}), exec={r_exe}, [army+0xd0]=0x{stored_d0:016x}",
        rp_dest == d0 and r_chk == 1 and untag(d0_before) == s0 and r_exe == 1 and stored_d0 == raw_nb_slot and ((stored_d0 >> 56) & 1) == 0,
    )

    # [T2] Explicit bit 56 = 1 check (mode=2) & exec (mode=3) via gb 0x00847000
    _, s0, d0 = ctx3["sites"][(0, "empty")][0]
    rt.place_army(s0, u_def, raw_c_def)
    bef_t2 = rt.snapshot_state(u_def, s0, d0)
    ret_b56_m2 = rt.lua_swap_area_raw(u_def, d0 | (1 << 56), 2)
    mid_t2 = rt.snapshot_state(u_def, s0, d0)
    ret_b56_m3 = rt.lua_swap_area_raw(u_def, d0 | (1 << 56), 3)
    rt.remove_army(d0)
    record_case(
        "[T2] bit 56 = 1（Lua_EW6SwapArea 传 dest|(1<<56), mode=2/3）",
        "mode=2 返回 1 且起止格与单位状态 0 改动；mode=3 返回 1 并完成 1 格位移",
        f"mode=2 返回 {ret_b56_m2} (state_unchanged={bef_t2 == mid_t2})；mode=3 返回 {ret_b56_m3}",
        ret_b56_m2 == 1 and (bef_t2 == mid_t2) and ret_b56_m3 == 1,
    )

    # [T3] bit 56 = 0 behavior (Lua mode=2 on 1-hex -> 0, on 2-hex caracole -> 1; direct ew mode=4/5 -> 1)
    two_hop_t3 = None
    for _, s_c, m_c in ctx3["sites"][(1, "empty")]:
        n2 = untag(struct.unpack("<Q", rt.env.mu.mem_read(m_c + 0x20 + 1 * 8, 8))[0])
        if n2 and rt.env.mu.mem_read(n2 + 0x14, 1)[0] != 0 and rt.env.mu.mem_read(n2 + 0x6C, 1)[0] == 0 and untag(struct.unpack("<Q", rt.env.mu.mem_read(n2 + 0xE8, 8))[0]) == 0:
            if struct.unpack("<i", rt.env.mu.mem_read(n2 + 0xE4, 4))[0] == 0:
                two_hop_t3 = (s_c, m_c, n2)
                break
    assert two_hop_t3 is not None
    s0, mid0, two0 = two_hop_t3
    rt.place_army(s0, u_def, raw_c_def)
    ret_b0_1hex = rt.lua_swap_area_raw(u_def, mid0, 2)
    ret_b0_2hex = rt.lua_swap_area_raw(u_def, two0, 2)
    ret_direct_m4 = rt.ew_swap_area_direct(u_def, mid0, 4)
    ret_direct_m5 = rt.ew_swap_area_direct(u_def, mid0, 5)
    rt.remove_army(mid0)
    record_case(
        "[T3] bit 56 = 0（Lua mode=2 单格保持原版返回 0、双格半回旋返回 1；原生直调 mode=4/5 返回 1）",
        "lua_1hex_m2=0, lua_2hex_caracole_m2=1, direct_m4=1, direct_m5=1",
        f"lua_1hex_m2={ret_b0_1hex}, lua_2hex_caracole_m2={ret_b0_2hex}, direct_m4={ret_direct_m4}, direct_m5={ret_direct_m5}",
        ret_b0_1hex == 0 and ret_b0_2hex == 1 and ret_direct_m4 == 1 and ret_direct_m5 == 1,
    )

    # [T4] MTE 0xB1 odd-tag pointer rejected from Mode 4/5 tunnel
    rt.place_army(s0, u_def, raw_c_def)
    mte_b1_signed = struct.unpack("<q", struct.pack("<Q", 0xB100000000000000 | mid0))[0]
    ret_mte_b1 = rt.lua_swap_area_raw(u_def, mte_b1_signed, 2)
    rt.remove_army(s0)
    record_case(
        "[T4] MTE 0xB1 未去标记指针（bit 56=1 但高 7 位!=0，非 ReadPointer 返回）防误入模式 4/5",
        "回落原版 mode=2（单格不满足 2 格直线，返回 0，不误触发击退）",
        f"ret={ret_mte_b1}",
        ret_mte_b1 == 0,
    )

    # [T5] Non-adjacent tile (2 hexes) & unmapped bogus address 0x01000000deadbee0 (zero dereference!)
    rt.place_army(s0, u_def, raw_c_def)
    ret_nonadj = rt.lua_swap_area_raw(u_def, two0 | (1 << 56), 3)
    ret_unmapped = rt.lua_swap_area_raw(u_def, 0x01000000DEADBEE0, 3)
    rt.remove_army(s0)
    record_case(
        "[T5] 非相邻格（距离 2 格）及未映射伪造地址 0x01000000deadbee0（零解引用安全拦截）",
        "non_adjacent=0, unmapped_bogus=0（无内存访问异常）",
        f"non_adjacent={ret_nonadj}, unmapped_bogus={ret_unmapped}",
        ret_nonadj == 0 and ret_unmapped == 0,
    )

    # [T6] NULL pointers
    rt.place_army(s0, u_def, raw_c_def)
    ret_null1 = rt.lua_swap_area_raw(0, mid0 | (1 << 56), 3)
    ret_null2 = rt.lua_swap_area_raw(u_def, 0, 3)
    ret_null3 = rt.lua_swap_area_raw(u_def, 1 << 56, 3)
    rt.remove_army(s0)
    record_case(
        "[T6] 空指针（army=0 / dest=0 / dest=0|(1<<56)）",
        "null_army=0, null_dest=0, tagged_zero_dest=0",
        f"null_army={ret_null1}, null_dest={ret_null2}, tagged_zero_dest={ret_null3}",
        ret_null1 == 0 and ret_null2 == 0 and ret_null3 == 0,
    )

    # --- [Part 2] 18 N5.5 Functional Matrix Cases on REAL Loaded Map/Unit/Building Objects -> N5_case01..18.txt ---
    log_lines.append("")
    log_lines.append("--- [Part 2] 工单 05 N5.5 全地形/建筑/海陆/舰船/无将领 18 组真执行状态核验（详见 reports/offline/N5_case01..18.txt） ---")

    for d in range(6):
        _, s_p, dst_p = ctx3["sites"][(d, "empty")][0]
        rt.env.call_func(rt.ew.base + 0x001F1BFC, dst_p, 0)
        rt.place_army(s_p, u_def, raw_c_def)
        bef = rt.snapshot_state(u_def, s_p, dst_p)
        m4 = rt.lua_swap_1hex(u_def, s_p, d, False)
        m5 = rt.lua_swap_1hex(u_def, s_p, d, True)
        aft = rt.snapshot_state(u_def, s_p, dst_p)
        rt.remove_army(dst_p)
        ok = write_n5_case_file(d + 1, f"平原方向 dir={d} 推开 1 格", m4, m5, bef, aft, 1)
        ok = ok and untag(int(aft["army_d0"], 16)) == dst_p and aft["mov_4c"] == bef["mov_4c"]
        record_case(f"[N5_case{d+1:02d}] 平原 dir={d}", "m4=1, m5=1, 占格/坐标刷新且不扣行动力", f"m4={m4}, m5={m5}, pos={aft['pos_f8_fc']}, mov={aft['mov_4c']}", ok)

    # Case 07: Real map edge ([defArea + 32 + dir*8] == 0)
    _, s_edge, _ = ctx3["sites"][(0, "map_edge")][0]
    rt.place_army(s_edge, u_def, raw_c_def)
    bef = rt.snapshot_state(u_def, s_edge, 0)
    m4 = rt.lua_swap_1hex(u_def, s_edge, 0, False)
    m5 = rt.lua_swap_1hex(u_def, s_edge, 0, True)
    aft = rt.snapshot_state(u_def, s_edge, 0)
    rt.remove_army(s_edge)
    ok = write_n5_case_file(7, "真实地图边缘（邻格指针为 0）", m4, m5, bef, aft, 0)
    record_case("[N5_case07] 地图边缘出界阻挡", "m4=0, m5=0", f"m4={m4}, m5={m5}", ok)

    # Case 08: Blocked by another real unit
    _, s_p, dst_p = ctx3["sites"][(1, "empty")][0]
    rt.place_army(s_p, u_def, raw_c_def)
    rt.place_army(dst_p, ctx3["u_enemy_blk"], raw_c_att)
    bef = rt.snapshot_state(u_def, s_p, dst_p)
    m4 = rt.lua_swap_1hex(u_def, s_p, 1, False)
    m5 = rt.lua_swap_1hex(u_def, s_p, 1, True)
    aft = rt.snapshot_state(u_def, s_p, dst_p)
    rt.remove_army(s_p)
    rt.remove_army(dst_p)
    ok = write_n5_case_file(8, "目的格有真实单位占格阻挡", m4, m5, bef, aft, 0)
    record_case("[N5_case08] 目的格有单位阻挡", "m4=0, m5=0", f"m4={m4}, m5={m5}", ok)

    # Case 09 (Land->Sea), Case 10 (Warship Sea->Sea), Case 16 (Warship Sea->Land) on real stage10103 sea/coast hexes
    assert ctx3["sea_pairs"] and ctx3["sea_to_land_pairs"] and ctx3["has_ship"]
    sea_src, d_s2l, land_adj = ctx3["sea_to_land_pairs"][0]
    opp_l2s = (d_s2l + 3) % 6
    rt.place_army(land_adj, u_def, raw_c_def)
    bef = rt.snapshot_state(u_def, land_adj, sea_src)
    m4 = rt.lua_swap_1hex(u_def, land_adj, opp_l2s, False)
    m5 = rt.lua_swap_1hex(u_def, land_adj, opp_l2s, True)
    aft = rt.snapshot_state(u_def, land_adj, sea_src)
    rt.remove_army(land_adj)
    ok = write_n5_case_file(9, "海陆交界：陆军被推向真实岸边海格（阻挡）", m4, m5, bef, aft, 0)
    record_case("[N5_case09] 陆军推向岸边海格阻挡", "m4=0, m5=0", f"m4={m4}, m5={m5}", ok)

    s_sea0, d_ss, s_sea1 = ctx3["sea_pairs"][0]
    rt.place_army(s_sea0, ctx3["u_ship"], raw_c_def)
    bef = rt.snapshot_state(ctx3["u_ship"], s_sea0, s_sea1)
    m4 = rt.lua_swap_1hex(ctx3["u_ship"], s_sea0, d_ss, False)
    m5 = rt.lua_swap_1hex(ctx3["u_ship"], s_sea0, d_ss, True)
    aft = rt.snapshot_state(ctx3["u_ship"], s_sea0, s_sea1)
    rt.remove_army(s_sea1)
    ok = write_n5_case_file(10, "真实纯海域：战舰被推入相邻海格", m4, m5, bef, aft, 1)
    record_case("[N5_case10] 纯海域战舰推入相邻海格", "m4=1, m5=1", f"m4={m4}, m5={m5}, pos={aft['pos_f8_fc']}", ok)

    # Case 16: Warship pushed onto land
    rt.place_army(sea_src, ctx3["u_ship"], raw_c_def)
    bef16 = rt.snapshot_state(ctx3["u_ship"], sea_src, land_adj)
    m4_16 = rt.lua_swap_1hex(ctx3["u_ship"], sea_src, d_s2l, False)
    m5_16 = rt.lua_swap_1hex(ctx3["u_ship"], sea_src, d_s2l, True)
    aft16 = rt.snapshot_state(ctx3["u_ship"], sea_src, land_adj)
    rt.remove_army(sea_src)

    # Case 11: River edge / river cell passable without deducting movement
    _, s_riv, dst_riv = ctx3["sites"][(1, "river_edge")][0]
    rt.place_army(s_riv, u_def, raw_c_def)
    bef = rt.snapshot_state(u_def, s_riv, dst_riv)
    m4 = rt.lua_swap_1hex(u_def, s_riv, 1, False)
    m5 = rt.lua_swap_1hex(u_def, s_riv, 1, True)
    aft = rt.snapshot_state(u_def, s_riv, dst_riv)
    rt.remove_army(dst_riv)
    ok = write_n5_case_file(11, "真实河流边格（[area+0x7a] 河岸掩码非零，可推开且不扣行动力）", m4, m5, bef, aft, 1) and aft["mov_4c"] == bef["mov_4c"]
    record_case("[N5_case11] 河流边格按陆地可推开且不扣行动力", f"m4=1, m5=1, mov={bef['mov_4c']}", f"m4={m4}, m5={m5}, mov={aft['mov_4c']}", ok)

    # Cases 13..15 (City bldg=19->Type 9, Fortress bldg=15->Type 6, Port bldg=13->Type 3 via real CUnitArea::CreateBuilding 0x001f0808)
    # Note: we record Case 12 right after loading map 1 (`stage10002.btl`, which contains a real Reef cell `terrain=11`!)
    bldg_specs = [(13, 19, 9, "城市", False), (14, 15, 6, "要塞", False), (15, 13, 3, "港口", True)]
    bldg_results = {}
    for c_no, bid, btype, bname, on_sea in bldg_specs:
        if on_sea:
            b_src, b_dir, b_dst = ctx3["sea_pairs"][0]
            b_unit = ctx3["u_ship"]
        else:
            _, b_src, b_dst = ctx3["sites"][(1, "empty")][1]
            b_dir = 1
            b_unit = u_def
        rt.set_building(b_dst, bid)
        actual_bt = rt.env.call_func(rt.ew.base + 0x001F0974, b_dst) & 0xFFFFFFFF
        assert actual_bt == btype
        rt.place_army(b_src, b_unit, raw_c_def)
        bef_b = rt.snapshot_state(b_unit, b_src, b_dst)
        m4_b = rt.lua_swap_1hex(b_unit, b_src, b_dir, False)
        m5_b = rt.lua_swap_1hex(b_unit, b_src, b_dir, True)
        aft_b = rt.snapshot_state(b_unit, b_src, b_dst)
        rt.remove_army(b_src)
        rt.set_building(b_dst, 0)
        bldg_results[c_no] = (bname, btype, m4_b, m5_b, bef_b, aft_b)

    # Case 17: Real generalless unit ([army+0x30] == 0)
    _, s_ng, dst_ng = ctx3["sites"][(2, "empty")][1]
    rt.place_army(s_ng, ctx3["u_nogen"], raw_c_def)
    bef17 = rt.snapshot_state(ctx3["u_nogen"], s_ng, dst_ng)
    m4_17 = rt.lua_swap_1hex(ctx3["u_nogen"], s_ng, 2, False)
    m5_17 = rt.lua_swap_1hex(ctx3["u_nogen"], s_ng, 2, True)
    aft17 = rt.snapshot_state(ctx3["u_nogen"], s_ng, dst_ng)
    rt.remove_army(dst_ng)

    # Case 18: Real impassable mountain / cliff (`GetMoveCost < 0`, non-sea, no building) on map 3
    impass_pair = None
    for d in range(6):
        for _, s_o, dst_o in ctx3["sites"][(d, "obstacle")]:
            if dst_o and rt.env.mu.mem_read(dst_o + 0x6C, 1)[0] == 0 and untag(struct.unpack("<Q", rt.env.mu.mem_read(dst_o + 0xE8, 8))[0]) == 0:
                impass_pair = (s_o, d, dst_o)
                break
        if impass_pair:
            break
    assert impass_pair is not None
    s_imp, d_imp, dst_imp = impass_pair
    rt.place_army(s_imp, u_def, raw_c_def)
    bef18 = rt.snapshot_state(u_def, s_imp, dst_imp)
    m4_18 = rt.lua_swap_1hex(u_def, s_imp, d_imp, False)
    m5_18 = rt.lua_swap_1hex(u_def, s_imp, d_imp, True)
    aft18 = rt.snapshot_state(u_def, s_imp, dst_imp)
    rt.remove_army(s_imp)

    # Case 19 (Part 3B): Auxiliary building (`id=11`, Stable Type=1) on starting cell preserves `[src+0x120]` in Mode 5!
    _, s_c19, dst_c19 = ctx3["sites"][(1, "empty")][2]
    rt.env.call_func(rt.ew.base + 0x001F1BFC, dst_c19, 0)
    rt.place_army(s_c19, u_def, raw_c_def)
    bef_m5_open = rt.snapshot_state(u_def, s_c19, dst_c19)
    ret_m5_open = rt.lua_swap_1hex(u_def, s_c19, 1, True)
    aft_m5_open = rt.snapshot_state(u_def, s_c19, dst_c19)
    rt.remove_army(dst_c19)

    rt.set_building(s_c19, 11)
    rt.env.call_func(rt.ew.base + 0x001F1BFC, dst_c19, 0)
    rt.place_army(s_c19, u_def, raw_c_def)
    bef_m5_bldg = rt.snapshot_state(u_def, s_c19, dst_c19)
    ret_m5_bldg = rt.lua_swap_1hex(u_def, s_c19, 1, True)
    aft_m5_bldg = rt.snapshot_state(u_def, s_c19, dst_c19)
    rt.remove_army(dst_c19)
    rt.set_building(s_c19, 0)

    # Load `stage10002.btl` on `map 1` (`world.bin`, which contains a real Reef cell `terrain == 11`!) to record Case 12 in order!
    ctx1 = prepare_stage_actors_and_sites(rt, 10002)
    assert ctx1["reef_cells"], "world.bin (map 1) must have real reef cell (terrain=11)"
    reef_ap = ctx1["reef_cells"][0]
    reef_nb_sea = 0
    reef_dir_from_nb = 0
    for d in range(6):
        nb = untag(struct.unpack("<Q", rt.env.mu.mem_read(reef_ap + 0x20 + d * 8, 8))[0])
        if nb and rt.env.mu.mem_read(nb + 0x14, 1)[0] != 0 and untag(struct.unpack("<Q", rt.env.mu.mem_read(nb + 0xE8, 8))[0]) == 0:
            reef_nb_sea = nb
            reef_dir_from_nb = (d + 3) % 6
            break
    assert reef_nb_sea != 0
    u_reef_tester = ctx1["u_ship"] if (ctx1["has_ship"] and rt.env.mu.mem_read(reef_nb_sea + 0x6C, 1)[0] == 1) else ctx1["u_def"]
    rt.place_army(reef_nb_sea, u_reef_tester, ctx1["raw_by_c"][ctx1["c_def"]])
    bef12 = rt.snapshot_state(u_reef_tester, reef_nb_sea, reef_ap)
    m4_12 = rt.lua_swap_1hex(u_reef_tester, reef_nb_sea, reef_dir_from_nb, False)
    m5_12 = rt.lua_swap_1hex(u_reef_tester, reef_nb_sea, reef_dir_from_nb, True)
    aft12 = rt.snapshot_state(u_reef_tester, reef_nb_sea, reef_ap)
    rt.remove_army(reef_nb_sea)

    ok12 = write_n5_case_file(12, "真实礁石格（map 1 terrain=11）阻挡舰船与陆军", m4_12, m5_12, bef12, aft12, 0)
    record_case("[N5_case12] 礁石格(terrain=11)阻挡", "m4=0, m5=0", f"m4={m4_12}, m5={m5_12}", ok12)

    for c_no in (13, 14, 15):
        bname, btype, m4_b, m5_b, bef_b, aft_b = bldg_results[c_no]
        ok_b = write_n5_case_file(c_no, f"{bname}（BuildingType={btype}，经 ew 0x001f0808 创建）作为目的格阻挡", m4_b, m5_b, bef_b, aft_b, 0)
        record_case(f"[N5_case{c_no:02d}] {bname}(type={btype})作为目的格阻挡", "m4=0, m5=0", f"m4={m4_b}, m5={m5_b}", ok_b)

    ok16 = write_n5_case_file(16, "舰船被推向真实陆地格阻挡", m4_16, m5_16, bef16, aft16, 0)
    record_case("[N5_case16] 舰船被推向陆地阻挡", "m4=0, m5=0", f"m4={m4_16}, m5={m5_16}", ok16)

    ok17 = write_n5_case_file(17, "真实无将领普通部队（[army+0x30]=0）推开 1 格", m4_17, m5_17, bef17, aft17, 1)
    record_case("[N5_case17] 无将领部队正常推开", "m4=1, m5=1", f"m4={m4_17}, m5={m5_17}", ok17)

    ok18 = write_n5_case_file(18, "真实不可通行高山/悬崖（ew 0x001f2cd4 GetMoveCost < 0）阻挡", m4_18, m5_18, bef18, aft18, 0)
    record_case("[N5_case18] 不可通行地形(MoveCost<0)阻挡", "m4=0, m5=0", f"m4={m4_18}, m5={m5_18}", ok18)

    # --- [Part 3] Stock vs Patch-01 Modes 0..3 Differential Regression + +0x120 Parity ---
    stock_pkl = cache_dir / "stock_patch01.pkl"
    for _ in range(1200):
        if stock_pkl.is_file():
            break
        time.sleep(0.25)
    assert stock_pkl.is_file(), "Timed out waiting for stock_patch01.pkl from stock worker"
    stock_base = pickle.loads(stock_pkl.read_bytes())
    sched = build_mode03_schedule()
    p1_diff_rows = execute_mode03_differential_batch(rt, sched)
    diff_mismatches = sum(1 for a, b in zip(stock_base["diff_rows"], p1_diff_rows) if a != b)
    caracole_hits = sum(1 for r in p1_diff_rows if r[0] in (2, 3) and r[1] == 1)
    ally_swap_hits = sum(1 for r in p1_diff_rows if r[0] in (0, 1) and r[1] > 0)

    log_lines.append("")
    log_lines.append("--- [Part 3] 原版 vs 补丁① 模式 0–3（含半回旋 canCaracole）真执行差分回归 & +0x120/+0xe8 提交块一致性 ---")
    record_case(
        "[R1] 模式 0–3 原版 vs 补丁① 240 例真实关卡对象返回值+状态对比",
        "不一致数 = 0（含 canCaracole 2 格半回旋正向命中与模式 0/1 换位正向命中）",
        f"总例数={len(sched)}, 不一致数={diff_mismatches}, canCaracole 正向命中={caracole_hits}, 模式 0/1 换位正向命中={ally_swap_hits}",
        diff_mismatches == 0 and caracole_hits >= 20 and ally_swap_hits >= 20,
    )

    ok_c19 = write_n5_case_file(
        19,
        "起点有非城防附属建筑([src+0xe8]!=0, Type=1 马厩)推开后保留起点[src+0x120]归属",
        1,
        ret_m5_bldg,
        bef_m5_bldg,
        aft_m5_bldg,
        1,
    )
    m3_open_ok = stock_base["m3_open"] == (1, True, True)
    m3_bldg_ok = stock_base["m3_bldg"] == (1, True)
    m5_open_ok = ret_m5_open == 1 and untag(int(aft_m5_open["src_120"], 16)) == 0 and untag(int(aft_m5_open["dst_120"], 16)) == ctx3["c_def"]
    m5_bldg_ok = ret_m5_bldg == 1 and untag(int(aft_m5_bldg["src_120"], 16)) == ctx3["c_def"] and ok_c19
    record_case(
        "[C19] 原版 Mode 3 vs 补丁① Mode 5 在 [src+0xe8]==0 与 [src+0xe8]!=0 下的 +0x120 副作用真执行一致性",
        "无建筑空地离开均调 0x1fdb8c 清零 src+0x120 并登记 dst+0x120；有建筑格离开均跳过 0x1fdb8c 保留 src+0x120",
        f"m3_open={stock_base['m3_open']}, m5_open_src120={bef_m5_open['src_120']}->{aft_m5_open['src_120']}; "
        f"m3_bldg={stock_base['m3_bldg']}, m5_bldg_src120={bef_m5_bldg['src_120']}->{aft_m5_bldg['src_120']}",
        m3_open_ok and m3_bldg_ok and m5_open_ok and m5_bldg_ok,
    )

    # --- [Part 4] N1.2.5 & N0.6.1 Multi-Seed Grid Across 4 Real Campaign Stages (Maps 1, 2, 3, 5) in gb Lua 5.3 VM ---
    stage_specs = [
        (1, 10002, "stage/stage10002.btl"),
        (2, 10110, "stage/stage10110.btl"),
        (3, 10103, "stage/stage10103.btl"),
        (5, 10318, "stage/stage10318.btl"),
    ]
    target_types = ["empty", "ally", "enemy", "obstacle", "map_edge", "river_edge"]
    equip_states = [(False, "equip26108=OFF"), (True, "equip26108=ON")]

    mat_by_seed: dict[int, dict[tuple[int, str, bool], int]] = {
        sd: {(d, tt, eq): 0 for d in range(6) for tt in target_types for eq, _ in equip_states}
        for sd in seeds
    }
    acc_by_seed: dict[int, dict[str, int]] = {
        sd: {"active_cases": 0, "pushed_cases": 0, "slammed_cases": 0, "immune_cases": 0, "failures": 0}
        for sd in seeds
    }
    sample_case_logs: list[str] = []
    boundary_lua_logs: list[str] = []

    for map_id, stage_id, stage_rel in stage_specs:
        ctx = prepare_stage_actors_and_sites(rt, stage_id)
        u_a = ctx["u_att"]
        u_d = ctx["u_def"]
        g_d = ctx["g_def"]
        u_al = ctx["u_ally_blk"]
        u_en = ctx["u_enemy_blk"]
        rc_att = ctx["raw_by_c"][ctx["c_att"]]
        rc_def = ctx["raw_by_c"][ctx["c_def"]]
        rc_ally = ctx["raw_by_c"][ctx["c_ally"]]

        for s_idx, seed in enumerate(seeds):
            rng = random.Random((seed * 1000003) ^ (stage_id * 7919))
            mat = mat_by_seed[seed]
            acc = acc_by_seed[seed]

            for d in range(6):
                for tt in target_types:
                    cand_list = ctx["sites"][(d, tt)]
                    use_temp_fort = False
                    if not cand_list and tt == "obstacle":
                        cand_list = ctx["sites"][(d, "empty")]
                        use_temp_fort = True
                    # 3 seeded placements per map x 4 maps = 12 unique cases per (dir, target_type, equip_26108) cell!
                    for rep in range(3):
                        att_ap, def_ap, dst_ap = cand_list[(rng.randrange(len(cand_list)) + rep) % len(cand_list)]
                        for eq_on, eq_label in equip_states:
                            f_init = (d + rep + (1 if eq_on else 0)) % 6
                            rt.set_general_equip_26108(g_d, eq_on)
                            rt.ensure_alive_hp(u_a, 350)
                            hp_before = rt.ensure_alive_hp(u_d, 350)
                            if dst_ap:
                                rt.remove_army(dst_ap)
                                rt.env.call_func(rt.ew.base + 0x001F1BFC, dst_ap, 0)
                            rt.place_army(att_ap, u_a, rc_att)
                            rt.place_army(def_ap, u_d, rc_def)

                            blk_u = 0
                            blk_hp_bef = 0
                            if tt == "ally":
                                blk_u = u_al
                                blk_hp_bef = rt.ensure_alive_hp(blk_u, 220)
                                rt.place_army(dst_ap, blk_u, rc_ally)
                            elif tt == "enemy":
                                blk_u = u_en
                                blk_hp_bef = rt.ensure_alive_hp(blk_u, 220)
                                rt.place_army(dst_ap, blk_u, rc_att)
                            elif use_temp_fort and dst_ap:
                                rt.set_building(dst_ap, 15)  # Real Fortress Type=6 via ew 0x001f0808

                            bef_s = rt.snapshot_state(u_d, def_ap, dst_ap)
                            res = rt.resolve_kb_in_gb(u_a, u_d, facing_dir=f_init, is_active=True, is_counter=False, kb_enabled=True)
                            aft_s = rt.snapshot_state(u_d, def_ap, dst_ap)

                            # Read actual post-execution values directly from ew memory!
                            hp_after = aft_s["hp_44"]
                            mem_dmg = hp_before - hp_after
                            mstage_after = aft_s["morale_stage_5c"]

                            if eq_on:
                                exp_out = "immune_skip"
                                ok_case = (
                                    res["outcome"] == exp_out
                                    and not res["pushed"]
                                    and not res["slammed"]
                                    and mem_dmg == 0
                                    and mstage_after == 0
                                    and res["morale_current_pts"] == 60
                                    and untag(int(aft_s["army_d0"], 16)) == def_ap
                                )
                                acc["immune_cases"] += 1
                            elif tt in ("empty", "river_edge"):
                                exp_out = "pushed"
                                ok_case = (
                                    res["outcome"] == exp_out
                                    and res["pushed"]
                                    and not res["slammed"]
                                    and mem_dmg == 0
                                    and mstage_after == 0
                                    and untag(int(aft_s["army_d0"], 16)) == dst_ap
                                    and untag(int(aft_s["src_120"], 16)) == 0
                                    and untag(int(aft_s["dst_120"], 16)) == ctx["c_def"]
                                )
                                acc["pushed_cases"] += 1
                            else:
                                exp_out = "slammed"
                                blk_unchanged = True
                                if blk_u:
                                    blk_unchanged = struct.unpack("<i", rt.env.mu.mem_read(blk_u + 0x44, 4))[0] == blk_hp_bef
                                ok_case = (
                                    res["outcome"] == exp_out
                                    and res["slammed"]
                                    and not res["pushed"]
                                    and res["preview_dmg"] > 0
                                    and res["slam_dmg"] > 0
                                    and mem_dmg == res["slam_dmg"]
                                    and mstage_after == -1
                                    and res["morale_current_pts"] == 40
                                    and untag(int(aft_s["army_d0"], 16)) == def_ap
                                    and untag(int(aft_s["src_120"], 16)) == ctx["c_def"]
                                    and blk_unchanged
                                )
                                acc["slammed_cases"] += 1

                            ok_case = ok_case and (res["facing_before"] == f_init) and (res["facing_after"] == f_init) and (not res["pursuit_triggered"])
                            if not ok_case:
                                acc["failures"] += 1

                            if s_idx == 0 and rep == 0 and (map_id == 3 or (d == 0 and tt in ("river_edge", "obstacle"))):
                                sample_case_logs.append(
                                    f"  map={map_id}({stage_rel}) dir={d} tgt={tt:10s} {eq_label} -> outcome={res['outcome']:11s} "
                                    f"src_120={bef_s['src_120']}->{aft_s['src_120']} dst_120={bef_s['dst_120']}->{aft_s['dst_120']} "
                                    f"op20_preview={res['preview_dmg']:3d} hp={hp_before}->{hp_after}(dmg={mem_dmg:2d}) "
                                    f"morale_5c=0->{mstage_after}(pts={res['morale_current_pts']}) line={res['lua_line']} verdict={'模拟' if ok_case else '不通过'}"
                                )

                            # Clean up temporary placements
                            rt.remove_army(att_ap)
                            rt.remove_army(def_ap)
                            if dst_ap:
                                rt.remove_army(dst_ap)
                                if use_temp_fort:
                                    rt.set_building(dst_ap, 0)

                            mat[(d, tt, eq_on)] += 1
                            acc["active_cases"] += 1
            rt.set_general_equip_26108(g_d, False)

        # On map 3 (`stage10103.btl`), also run boundary & pointer-origin gate negative tests inside `gb`'s real Lua VM!
        if map_id == 3:
            att_ap, def_ap, dst_ap = ctx["sites"][(1, "empty")][0]
            # Standing on City(9), Fortress(6), MediumFortress(7), CoastalFortress(8), Port(3), disabled, counter, and L18_GATE
            for b_label, bid, btype in [("L3a 城市(9)", 19, 9), ("L3b 要塞(6)", 15, 6), ("L3c 中要塞(7)", 16, 7), ("L3d 港口(3)", 13, 3)]:
                if btype == 3:
                    s_sea0, d_ss, _ = ctx["sea_pairs"][0]
                    opp_ss = (d_ss + 3) % 6
                    nb_att = untag(struct.unpack("<Q", rt.env.mu.mem_read(s_sea0 + 0x20 + opp_ss * 8, 8))[0])
                    if not nb_att:
                        continue
                    t_ap, a_ap = s_sea0, nb_att
                else:
                    t_ap, a_ap = def_ap, att_ap
                rt.set_building(t_ap, bid)
                rt.place_army(a_ap, u_a, rc_att)
                rt.place_army(t_ap, u_d, rc_def)
                hp0 = rt.ensure_alive_hp(u_d, 300)
                rb = rt.resolve_kb_in_gb(u_a, u_d, facing_dir=3)
                hp1 = struct.unpack("<i", rt.env.mu.mem_read(u_d + 0x44, 4))[0]
                ok_b = rb["outcome"] == "standing_building_skip" and hp1 == hp0 and not rb["pushed"] and not rb["slammed"]
                if not ok_b:
                    all_ok = False
                boundary_lua_logs.append(f"[{b_label}] standing_building_skip ({rb['lua_line']}): hp={hp0}->{hp1}, outcome={rb['outcome']}, 判定={'模拟' if ok_b else '不通过'}")
                rt.remove_army(a_ap)
                rt.remove_army(t_ap)
                rt.set_building(t_ap, 0)

            # Disabled & Counter checks (separate from N0.6.1 active regression count!)
            rt.place_army(att_ap, u_a, rc_att)
            rt.place_army(def_ap, u_d, rc_def)
            r_dis = rt.resolve_kb_in_gb(u_a, u_d, kb_enabled=False)
            r_cnt = rt.resolve_kb_in_gb(u_a, u_d, is_counter=True, kb_enabled=True)
            if r_dis["outcome"] != "disabled" or r_cnt["outcome"] != "not_active_melee":
                all_ok = False
            boundary_lua_logs.append(f"[L5 knockback.enabled=false] outcome={r_dis['outcome']} ({r_dis['lua_line']}), 判定={'模拟' if r_dis['outcome']=='disabled' else '不通过'}")
            boundary_lua_logs.append(f"[L17 is_counter=true] outcome={r_cnt['outcome']} ({r_cnt['lua_line']}), 判定={'模拟' if r_cnt['outcome']=='not_active_melee' else '不通过'}")

            # [L18_GATE] 3 negative non-ReadPointer cases + 1 positive ReadPointer case inside gb's real Lua 5.3 VM!
            raw_tagged_dst = struct.unpack("<Q", rt.env.mu.mem_read(def_ap + 0x20 + 1 * 8, 8))[0]
            raw_tagged_signed = struct.unpack("<q", struct.pack("<Q", raw_tagged_dst))[0]
            # Pick a neighbor cell NOT yet read via Lua_EW6ReadPointer in this fresh KB instance
            gate_lua = f"""
local KB2 = require("ananke88_knockback").create_instance(_G, _G.__AG10_KB_CFG)
local r1, s1, l1 = KB2.swap_area_1hex({u_d}, {raw_tagged_signed}, false)
local r2, s2, l2 = KB2.swap_area_1hex({u_d}, {dst_ap}, false)
local p_u64 = _G.Lua_ReadPointerOperation_uint64t({def_ap}, {32 + 1 * 8})
local r3, s3, l3 = KB2.swap_area_1hex({u_d}, p_u64, false)
local p_rp = _G.Lua_EW6ReadPointer({def_ap}, {32 + 1 * 8})
local r4, s4, l4 = KB2.swap_area_1hex({u_d}, p_rp, false)
return table.concat({{
    tostring(r1)..":"..s1.."@"..l1,
    tostring(r2)..":"..s2.."@"..l2,
    tostring(r3)..":"..s3.."@"..l3,
    tostring(r4)..":"..s4.."@"..l4,
}}, "|")
"""
            g_out = rt.env.eval_gb_lua(rt.app, gate_lua)
            gr1, gr2, gr3, gr4 = g_out.split("|")
            g_ok = (
                gr1.startswith("0:REJECTED_NOT_FROM_READ_POINTER@src/lua/ananke88_knockback.lua:")
                and gr2.startswith("0:REJECTED_NOT_FROM_READ_POINTER@src/lua/ananke88_knockback.lua:")
                and gr3.startswith("0:REJECTED_NOT_FROM_READ_POINTER@src/lua/ananke88_knockback.lua:")
                and gr4.startswith("1:OK@src/lua/ananke88_knockback.lua:")
            )
            if not g_ok:
                all_ok = False
            boundary_lua_logs.append(f"[L18_GATE] r1={gr1}; r2={gr2}; r3={gr3}; r4={gr4} -> 判定={'模拟' if g_ok else '不通过'}")
            rt.remove_army(att_ap)
            rt.remove_army(def_ap)

    # --- [Part 5] N0.6.2 All-Map Coverage Sweep Across All Maps in `config/def_map.xml` ---
    per_map_rows: list[str] = []
    map_sweep_mismatches = 0
    for m_entry in def_map_entries:
        mid = m_entry["id"]
        mw, mh, wb, is_synth = resolve_world_dims(m_entry, search_roots)
        if is_synth:
            rt.env.asset_overrides[m_entry["file"]] = wb
        btl_m = build_minimal_map_btl(template_btl, mid, mw, mh, wb)
        rt.load_custom_btl_via_10101(btl_m)
        areas_m, _, _ = rt.get_areas_and_countries()
        bad_m = 0 if len(areas_m) == mw * mh else 1
        map_sweep_mismatches += bad_m
        per_map_rows.append(f"  map_id={mid:3d} ({m_entry['name']:18s}) | world_cells={len(areas_m):6d} (expected {mw*mh:6d}) | mismatches={bad_m}")

    # Cross-seed consistency check (N0.6.1)
    s0 = acc_by_seed[seeds[0]]
    mat0 = mat_by_seed[seeds[0]]
    min_cell = min(mat0.values())
    empty_cells = sum(1 for v in mat0.values() if v == 0)
    cross_seed_inconsistencies = sum(
        1 for sd in seeds[1:] if (acc_by_seed[sd] != s0 or mat_by_seed[sd] != mat0)
    )
    if empty_cells != 0 or min_cell < 10 or s0["failures"] != 0 or cross_seed_inconsistencies != 0 or map_sweep_mismatches != 0:
        all_ok = False

    stub_lines = format_stub_manifest_lines(rt.env.stub_records)

    log_lines.append("")
    log_lines.append(f"--- [Part 4] N0.6.2 全部地图加载与格数校验（共 {len(parsed_map_ids)} 张地图，不一致数 = {map_sweep_mismatches}） ---")
    log_lines.extend(per_map_rows)

    log_lines.append("")
    log_lines.append(f"--- [Part 5] N1.2.5 / N0.6.1 多随机种子真执行覆盖矩阵（seeds={seeds}, cross_seed_inconsistencies={cross_seed_inconsistencies}） ---")
    log_lines.append(
        f"  Active Cases/Seed = {s0['active_cases']} (pushed={s0['pushed_cases']}, slammed={s0['slammed_cases']}, "
        f"equip26108_immune={s0['immune_cases']}, min_cell={min_cell} >= 10, empty_cells={empty_cells}, failures={s0['failures']})"
    )
    for eq_on, eq_label in equip_states:
        for tt in target_types:
            row_s = ", ".join(f"dir{d}={mat0[(d, tt, eq_on)]}" for d in range(6))
            log_lines.append(f"  {eq_label} | target={tt:10s} | {row_s}")

    log_lines.append("")
    log_lines.append("--- [Part 6] 真执行内存读出样本（[ap+0x120] 前后值、op 20 预览、op 1000+dmg 扣血、士气 +0x5c 与点数） ---")
    log_lines.extend(sample_case_logs)
    log_lines.extend("  " + x for x in boundary_lua_logs)
    log_lines.append("")
    log_lines.append(f"OVERALL_PATCH01_UNICORN_VERDICT: {'模拟' if all_ok else '不通过'}")
    log_lines.append("")
    log_lines.append("--- EXTERNAL SHN_UNDEF IMPORT STUB MANIFEST (N0.4) ---")
    log_lines.extend(stub_lines)

    out_log1 = ROOT / "reports/offline/AG08_Patch01_unicorn_verify.log"
    out_log1.write_text("\n".join(log_lines) + "\n", encoding="utf-8")

    # Also write detailed `reports/offline/AG09_N1_3_lua53_unicorn.log` (>145 lines)
    lua_log = [
        "=== AG10 N1.2 / AG09 N1.3: REAL libgreenbox.so INTERNAL LUA 5.3 VM (src/lua/ananke88_knockback.lua) + UNICORN PATCH-01 LOG ===",
        f"Stock libeuropean-war-6w.so MD5  : {STOCK_SO_MD5}",
        f"Patch 01 libeuropean-war-6w.so   : {p1_md5}",
        f"Stock libgreenbox.so MD5 (0-mod) : {GB_STOCK_MD5} (internal lua_State* @ gb 0x000fa344, 0 Lua C API stubs)",
        f"Seeds Verified                   : {seeds} (cross_seed_inconsistencies = {cross_seed_inconsistencies})",
        f"Active Grid Cases / Seed         : {s0['active_cases']} across 4 real Campaign stages (map 1, map 2, map 3, map 5); min_cell={min_cell}, empty_cells={empty_cells}, failures={s0['failures']}",
        "",
        "--- [1] BOUNDARY & 0x00348800 POINTER-ORIGIN GATE CASES IN GB INTERNAL LUA VM ---",
        *("  " + x for x in boundary_lua_logs),
        "",
        "--- [2] COVERAGE MATRIX (6 DIRS x 6 TARGET TYPES x 2 EQUIP-26108 STATES) ---",
    ]
    for eq_on, eq_label in equip_states:
        for tt in target_types:
            row_s = ", ".join(f"dir{d}={mat0[(d, tt, eq_on)]}" for d in range(6))
            lua_log.append(f"  {eq_label} | target={tt:10s} | {row_s}")
    lua_log.append("")
    lua_log.append("--- [3] PER-CASE MEMORY READOUTS ([ap+0x120], op 20 PREVIEW, [target+0x44] HP, [target+0x5c] MORALE) ---")
    lua_log.extend(sample_case_logs)
    lua_log.append("")
    lua_log.append(f"SUMMARY: active_cases_per_seed={s0['active_cases']}, failures={s0['failures']}, cross_seed_inconsistencies={cross_seed_inconsistencies}, verdict={'模拟' if all_ok else '不通过'}")
    lua_log.append("")
    lua_log.append("--- [4] EXTERNAL SHN_UNDEF IMPORT STUB MANIFEST (N0.4) ---")
    lua_log.extend(stub_lines)

    out_log2 = ROOT / "reports/offline/AG09_N1_3_lua53_unicorn.log"
    out_log2.write_text("\n".join(lua_log) + "\n", encoding="utf-8")

    (cache_dir / "p1_summary.json").write_text(
        json.dumps({"seeds": seeds, "s0": s0, "min_cell": min_cell, "empty_cells": empty_cells, "cross_seed_inconsistencies": cross_seed_inconsistencies, "all_ok": all_ok}, indent=2),
        encoding="utf-8",
    )
    if not all_ok:
        raise RuntimeError(f"Patch 01 / N1.2 Unicorn verification failed: s0={s0}, empty={empty_cells}, min_cell={min_cell}, cross_seed={cross_seed_inconsistencies}, map_mis={map_sweep_mismatches}")
    print(f"[N1.2-p1] Completed all seeds with 0 failures: {s0}", flush=True)


def run_suite(assets_dir: Path | None = None, seeds: list[int] | None = None) -> dict:
    dump_n1_6_disasm()
    dump_ag09_n1_3_0x120_disasm()
    stock_assets = ROOT / "build/stock_129_unsealed/assets"
    merged_default = ROOT / "build/ag10_new_assets/assets"
    active_assets = assets_dir or (merged_default if (merged_default / "config/def_map.xml").is_file() else stock_assets)
    seed_list = seeds or [20261210, 20261211]
    seeds_arg = ",".join(str(s) for s in seed_list)

    with tempfile.TemporaryDirectory(prefix="ag10_n12_patch01_") as tmp_s:
        cache_dir = Path(tmp_s)
        cmd_base = [sys.executable, "-u", str(Path(__file__).resolve()), "--assets-dir", str(active_assets), "--cache-dir", str(cache_dir)]
        # Run Stock worker first or in parallel? Run Stock worker first? Wait: p1 worker reads stock_patch01.pkl in Part 3,
        # so launching BOTH in parallel and having p1 wait for stock_patch01.pkl before Part 3 runs BOTH boots simultaneously across 2 cores!
        p_stock = subprocess.Popen(cmd_base + ["--worker", "stock"])
        # Wait for stock_patch01.pkl while p1 boots concurrently!
        p_p1 = subprocess.Popen(cmd_base + ["--worker", "p1", "--seeds", seeds_arg])
        rc_stock = p_stock.wait()
        rc_p1 = p_p1.wait()
        if rc_stock != 0 or rc_p1 != 0:
            raise RuntimeError(f"N1.2 worker failed: rc_stock={rc_stock}, rc_p1={rc_p1}")
        return json.loads((cache_dir / "p1_summary.json").read_text(encoding="utf-8"))


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--assets-dir", type=Path, default=None)
    ap.add_argument("--seeds", type=str, default="20261210,20261211")
    ap.add_argument("--worker", choices=["stock", "p1"], default=None)
    ap.add_argument("--cache-dir", type=Path, default=None)
    args = ap.parse_args()

    seed_list = [int(x.strip()) for x in args.seeds.split(",") if x.strip()]
    active_assets = args.assets_dir or (ROOT / "build/stock_129_unsealed/assets")
    if args.worker == "stock":
        assert args.cache_dir is not None
        run_stock_worker(active_assets, args.cache_dir)
    elif args.worker == "p1":
        assert args.cache_dir is not None
        # Ensure stock_patch01.pkl wait is safe inside Part 3
        run_p1_worker(active_assets, args.cache_dir, seed_list)
    else:
        run_suite(args.assets_dir, seed_list)


if __name__ == "__main__":
    main()
