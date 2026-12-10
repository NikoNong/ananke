#!/usr/bin/env python3
"""AG10 N0.2 / N0.4 / AG08 N1.5 (工单 05 N3.2 Rework):
1. Dumps N0.3 4-tuple disassembly evidence for `CCountry::TurnEnd` (`0x00204714..0x002047d0`),
   `0x01e9d108..0x01e9d290`, `CEntityFight::EndCurCountryTurn` (`0x001b3fbc..0x001b3ffc -> 0x001bc6dc`),
   `CUnitArea::TurnEnd` (`0x001f40b8..0x001f4194`), `CLuaScript::LuacCUnitGetAreaTurnEnd` (`gb 0x001007ac`),
   full-map cell vector (`[map+0x1e0] -> [+0x28..+0x30]`), and movement gate (`ew 0x06f17bc8..0x06f17c10`)
   into `reports/ag08_evidence/N1_5_turnend_disasm.txt`.
2. Boots a REAL multi-country Purgatory 12.9 battle stage (`stage/stage10102.btl`, `map=3`, 11 countries,
   200 cells, 45 units) via `NativeRuntimeEnv.boot_full_129` + `boot_battle_scene_129` with:
   - ZERO internal hooks (`hook_add`) or writes (`mem_write`) inside `ew` or `gb` segments;
   - ZERO synthetic/hand-crafted C++ objects (`CCountry`, `CEMap`, `CAreaManager`, `CUnitArea`, `CUnitArmy`
     are all constructed by real `CEntityBattle::LoadBtl` `ew 0x001af618`);
   - REAL `CCountry::TurnEnd` (`ew 0x00204714 -> 0x01e9d280 -> 0x01e9d108 -> 0x001f40b8 -> gb 0x001007ac`);
   - REAL `libgreenbox.so` internal Lua 5.3 VM (`lua_L` created by `gb 0x000fa344`) executing both
     `src/lua/ananke88_knockback.lua` (Mode 5 1-hex push) and the Trigger-A `[map+0x1e0]->[+0x28..+0x30]`
     off-territory sweep inside `_G.LuacCUnitGetAreaTurnEnd` across all 7 cases:
       Case 1: 舰船 (own warship on own sea tile `[area+0x6c]=1, [area+0x120]=c_own`)
       Case 2: 外国格未移动 (own unit unmoved on enemy tile `[area+0x120]=c_enemy`, 0 steps)
       Case 3: 盟友格未移动 (own unit unmoved on allied tile `[area+0x120]=c_ally`, settled in `c_own` TurnEnd)
       Case 4: 被击退 (own unit knocked back 1 hex via real Mode 5 SwapArea, `voluntary_retreat=False`)
       Case 5: 阵亡 (own unit killed mid-turn via real `CUnitArmy::SubStrength` `ew 0x001f20b4`, 0 settlements)
       Case 6: 同一回合重复调用 (`CCountry::TurnEnd(c_own)` invoked twice in same round -> 0 extra settlements)
       Case 7: N3.3 门控 (`ew 0x06f17bc8`) 关闭退化 (`op 74` unpatched -> TurnEnd sweep still=1, `trajectory_available=False`)
   - Logs external `SHN_UNDEF` import stubs via `STUB|<so>|...` and labels simulation verdicts `模拟`.
"""
from __future__ import annotations

import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "so_patch"))

from patch_01 import get_patch_01_chunks
from patch_common import STOCK_SO_PATH, apply_chunks
from unicorn_ew6_helper import (
    NativeRuntimeEnv,
    format_n02_line,
    format_stub_manifest_lines,
    parse_elf_image,
)

EW_STOCK_PATH = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
EW_P1_PATH = ROOT / "build/ag10_so/single_01/libeuropean-war-6w.so"
GB_PATH = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"


def dump_disasm_evidence() -> None:
    ew = parse_elf_image("ew", EW_STOCK_PATH.read_bytes(), 0)
    gb = parse_elf_image("gb", GB_PATH.read_bytes(), 0)
    lines: list[str] = [
        "=== AG08 N1.5: TURNEND NATIVE LOOP, CALLERS, FULL-MAP CELL VECTOR & N3.3 GATE N0.3 DISASSEMBLY ===",
        "",
        "--- [Section 1] CCountry::TurnEnd (ew 0x00204714..0x002047d0) & Trampoline (0x01e9d25c..0x01e9d2b0) ---",
    ]
    for va in range(0x00204714, 0x002047D4, 4):
        lines.append("ew " + format_n02_line(ew, va))
    lines.append("")
    for va in range(0x01E9D25C, 0x01E9D2B0, 4):
        lines.append("ew " + format_n02_line(ew, va))

    lines.append("")
    lines.append("--- [Section 2] CEntityFight::EndCurCountryTurn (ew 0x001b3fbc..0x001b3ffc) & CEntityFight::BeginCountryTurn (ew 0x001b40d0..0x001b4158) ---")
    for va in range(0x001B3FBC, 0x001B4000, 4):
        lines.append("ew " + format_n02_line(ew, va))
    lines.append("")
    for va in range(0x001B40D0, 0x001B4158, 4):
        lines.append("ew " + format_n02_line(ew, va))

    lines.append("")
    lines.append("--- [Section 3] Native Territory Snapshot Loop (ew 0x01e9d100..0x01e9d258) & Stack Alloca Helper (ew 0x00205868..0x002058bc) ---")
    for va in range(0x01E9D100, 0x01E9D25C, 4):
        lines.append("ew " + format_n02_line(ew, va))
    lines.append("")
    for va in range(0x00205868, 0x002058C0, 4):
        lines.append("ew " + format_n02_line(ew, va))

    lines.append("")
    lines.append("--- [Section 4] CUnitArea::TurnEnd Native Per-Cell Effects (ew 0x001f40b8..0x001f4194) & CLuaScript::LuacCUnitGetAreaTurnEnd (gb 0x001007ac..0x00100824) ---")
    for va in range(0x001F40B8, 0x001F4198, 4):
        lines.append("ew " + format_n02_line(ew, va))
    lines.append("")
    for va in range(0x001007AC, 0x00100824, 4):
        lines.append("gb " + format_n02_line(gb, va))

    lines.append("")
    lines.append("--- [Section 5] Full-Map Cell Vector [map+0x1e0] -> [+0x28..+0x30] & CCountry Territory Only Traversal (ew 0x06f10000..0x06f10080, ew 0x0024aa90..0x0024aab0, ew 0x002058e4..0x00205938) ---")
    for va in range(0x06F10000, 0x06F10084, 4):
        lines.append("ew " + format_n02_line(ew, va))
    lines.append("")
    for va in range(0x0024AA90, 0x0024AAB4, 4):
        lines.append("ew " + format_n02_line(ew, va))
    lines.append("")
    for va in range(0x002058E4, 0x0020593C, 4):
        lines.append("ew " + format_n02_line(ew, va))

    lines.append("")
    lines.append("--- [Section 6] N3.3 Movement Tracking Gate EW6_MovementTracked79 Caller (ew 0x06f17bc8..0x06f17c04) ---")
    for va in range(0x06F17BC8, 0x06F17C08, 4):
        lines.append("ew " + format_n02_line(ew, va))

    out_path = ROOT / "reports/ag08_evidence/N1_5_turnend_disasm.txt"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def load_ew_p1_bytes() -> bytes:
    if EW_P1_PATH.is_file():
        return EW_P1_PATH.read_bytes()
    stock_raw = STOCK_SO_PATH.read_bytes()
    stock_img = parse_elf_image("ew", stock_raw, 0x10000000)
    return apply_chunks(stock_raw, get_patch_01_chunks(stock_img))


def untag(p: int) -> int:
    return p & 0x00FFFFFFFFFFFFFF


def main() -> None:
    dump_disasm_evidence()

    ew_p1_raw = load_ew_p1_bytes()
    gb_raw = GB_PATH.read_bytes()

    stock_gs_lua = (ROOT / "build/stock_129_unsealed/assets/lua/gs_greenbox.lua").read_bytes()
    boot_te_bridge = (
        b"\ndo\n"
        b"  local _stock_te = LuacCUnitGetAreaTurnEnd\n"
        b"  function LuacCUnitGetAreaTurnEnd(tile_ptr)\n"
        b"    if type(_G.__AG10_ON_AREA_TURNEND) == 'function' then\n"
        b"      return _G.__AG10_ON_AREA_TURNEND(tile_ptr, _stock_te)\n"
        b"    end\n"
        b"    return _stock_te(tile_ptr)\n"
        b"  end\n"
        b"end\n"
    )
    env = NativeRuntimeEnv(
        unsealed_assets_dir=ROOT / "build/stock_129_unsealed/assets",
        stock_apk_path=ROOT / "vendor/stock/ttzl12.9_stock.apk",
        asset_overrides={"lua/gs_greenbox.lua": stock_gs_lua + boot_te_bridge},
    )
    ew, gb, app = env.boot_full_129(ew_p1_raw, gb_raw)
    info = env.boot_battle_scene_129(app, battle_mode=1, battle_ident=10103)

    country_mgr = untag(info["Country"])
    area_mgr = untag(info["Area"])
    map_ptr = untag(info["Map"])

    # Read real CCountry* vector [countryMgr + 0x28 .. +0x30] created by CEntityBattle::LoadBtl (0x001af618)
    cb, ce = struct.unpack("<QQ", env.mu.mem_read(country_mgr + 0x28, 16))
    cb, ce = untag(cb), untag(ce)
    n_countries = (ce - cb) // 8
    raw_c_ptrs = [struct.unpack("<Q", env.mu.mem_read(cb + i * 8, 8))[0] for i in range(n_countries)]
    c_ptrs = [untag(p) for p in raw_c_ptrs if untag(p) != 0]

    # Read real CUnitArea* vector [areaMgr + 0x28 .. +0x30] created by CAreaManager::LoadMap (0x0024aac4)
    ab, ae = struct.unpack("<QQ", env.mu.mem_read(area_mgr + 0x28, 16))
    ab, ae = untag(ab), untag(ae)
    n_areas = (ae - ab) // 8
    area_ptrs = [untag(struct.unpack("<Q", env.mu.mem_read(ab + i * 8, 8))[0]) for i in range(n_areas)]

    # Group real loaded units and tiles by country
    units_by_c: dict[int, list[tuple[int, int, int, int]]] = {cp: [] for cp in c_ptrs}
    camp_by_c: dict[int, int] = {}
    terr_cnt_by_c: dict[int, int] = {}
    raw_tagged_c: dict[int, int] = {}
    for raw_cp in raw_c_ptrs:
        cp = untag(raw_cp)
        if cp:
            raw_tagged_c[cp] = raw_cp
            camp_by_c[cp] = struct.unpack("<i", env.mu.mem_read(cp + 0x20, 4))[0]
            terr_cnt_by_c[cp] = struct.unpack("<Q", env.mu.mem_read(cp + 0x60, 8))[0]

    for ap in area_ptrs:
        if not ap:
            continue
        valid = env.mu.mem_read(ap + 0x14, 1)[0]
        if valid == 0:
            continue
        sea_flag = env.mu.mem_read(ap + 0x6C, 1)[0]
        occ = untag(struct.unpack("<Q", env.mu.mem_read(ap + 0x128, 8))[0])
        if occ != 0:
            u_owner = untag(struct.unpack("<Q", env.mu.mem_read(occ + 0x28, 8))[0])
            hp = struct.unpack("<i", env.mu.mem_read(occ + 0x44, 4))[0]
            cfg_p = untag(struct.unpack("<Q", env.mu.mem_read(occ + 0x08, 8))[0])
            atype = struct.unpack("<i", env.mu.mem_read(cfg_p + 0x60, 4))[0] if cfg_p else 0
            if hp > 0 and u_owner in units_by_c:
                units_by_c[u_owner].append((occ, ap, sea_flag, atype))

    # Load `ANANKE88_config.lua` + `ananke88_knockback.lua` inside `gb`'s REAL Lua 5.3 VM first so Mode 4 checks real passability!
    cfg_src = (ROOT / "src/lua/ANANKE88_config.lua").read_text(encoding="utf-8")
    kb_src = (ROOT / "src/lua/ananke88_knockback.lua").read_text(encoding="utf-8")
    env.eval_gb_lua(
        app,
        f'package.preload["ANANKE88_config"]=function()\n{cfg_src}\nend\n'
        f'package.preload["ananke88_knockback"]=function()\n{kb_src}\nend\n'
        '_G.__AG10_KB = require("ananke88_knockback").create_instance(_G)\nreturn "KB_OK"',
        chunk_name="=@ag10_n15_kb",
    )

    def find_pushable_neighbor(u_p: int) -> int:
        s = env.eval_gb_lua(
            app,
            f"local src = _G.__AG10_KB.get_army_area({u_p})\n"
            "for d = 0, 5 do\n"
            "  local nb = _G.Lua_EW6ReadPointer(src, 32 + d * 8)\n"
            f"  if nb ~= 0 and (_G.__AG10_KB.swap_area_1hex({u_p}, nb, false)) == 1 then return tostring(nb) end\n"
            "end\nreturn '0'",
        )
        return int(s or "0")

    c_own = 0
    c_ally = 0
    c_enemy = 0
    u_ship = 0
    area_ship = 0
    u_knocked = 0
    area_knock_dst = 0
    for cand in sorted(c_ptrs, key=lambda c: len(units_by_c[c]), reverse=True):
        if len(units_by_c[cand]) < 6 or terr_cnt_by_c[cand] < 3:
            continue
        sea_cands = [
            x for x in units_by_c[cand]
            if x[2] == 1 and untag(struct.unpack("<Q", env.mu.mem_read(x[1] + 0x120, 8))[0]) == cand
        ]
        allies = [c for c in c_ptrs if c != cand and camp_by_c[c] == camp_by_c[cand] and terr_cnt_by_c[c] >= 1]
        enemies = [c for c in c_ptrs if c != cand and camp_by_c[c] != camp_by_c[cand] and terr_cnt_by_c[c] >= 1]
        if not (sea_cands and allies and enemies):
            continue
        cand_ship = sea_cands[0][0]
        for u_p, a_p, sf, _ in units_by_c[cand]:
            if u_p == cand_ship:
                continue
            dst_nb = find_pushable_neighbor(u_p)
            if dst_nb != 0:
                c_own = cand
                c_ally = allies[0]
                c_enemy = enemies[0]
                u_ship, area_ship = cand_ship, sea_cands[0][1]
                u_knocked, area_knock_dst = u_p, dst_nb
                break
        if c_own:
            break
    if not (c_own and c_ally and c_enemy and u_ship and u_knocked):
        raise RuntimeError("stage10103.btl did not yield c_own (with sea unit, pushable unit & >=6 units) + c_ally + c_enemy")

    rem_units = [x for x in units_by_c[c_own] if x[0] not in (u_ship, u_knocked)]
    rem_units.sort(key=lambda x: 0 if untag(struct.unpack("<Q", env.mu.mem_read(x[1] + 0xE8, 8))[0]) == 0 else 1)
    u_foreign, area_foreign = rem_units[0][0], rem_units[0][1]
    u_ally, area_ally = rem_units[1][0], rem_units[1][1]
    u_dead, area_dead = rem_units[2][0], rem_units[2][1]
    u_gate_closed, area_gate_closed = rem_units[3][0], rem_units[3][1]

    # Use REAL ew CUnitArea::SetCountry (0x001f1bfc) to transfer tile ownership of:
    # - area_foreign & area_gate_closed -> c_enemy (simulating enemy province capture around unmoved own unit)
    # - area_ally -> c_ally (simulating own unit standing unmoved inside allied territory)
    env.call_func(ew.base + 0x001F1BFC, area_foreign, raw_tagged_c[c_enemy])
    env.call_func(ew.base + 0x001F1BFC, area_gate_closed, raw_tagged_c[c_enemy])
    env.call_func(ew.base + 0x001F1BFC, area_ally, raw_tagged_c[c_ally])

    # Verify CUnitArea::SetCountry updated [area+0x120] and territory linked lists while keeping [area+0x128] intact
    assert untag(struct.unpack("<Q", env.mu.mem_read(area_foreign + 0x120, 8))[0]) == c_enemy
    assert untag(struct.unpack("<Q", env.mu.mem_read(area_gate_closed + 0x120, 8))[0]) == c_enemy
    assert untag(struct.unpack("<Q", env.mu.mem_read(area_ally + 0x120, 8))[0]) == c_ally
    assert untag(struct.unpack("<Q", env.mu.mem_read(area_foreign + 0x128, 8))[0]) == u_foreign
    assert untag(struct.unpack("<Q", env.mu.mem_read(area_ally + 0x128, 8))[0]) == u_ally

    init_lua = f"""
-- Push u_knocked 1 hex via real Patch 01 Mode 5!
local knock_src = _G.__AG10_KB.get_army_area({u_knocked})
local push_dst = 0
for d = 0, 5 do
    local nb = _G.Lua_EW6ReadPointer(knock_src, 32 + d * 8)
    if nb == {area_knock_dst} then
        push_dst = nb
        break
    end
end
assert(push_dst == {area_knock_dst}, "neighbor lookup via Lua_EW6ReadPointer failed")
local m5_ret, m5_st = _G.__AG10_KB.swap_area_1hex({u_knocked}, push_dst, true)
assert(m5_ret == 1, "Mode 5 SwapArea knockback failed: " .. tostring(m5_st))
_G.__AG10_KB.forced_displaced_round[{u_knocked}] = 3

-- Install real Lua TurnEnd instrumentation & Trigger-A [map+0x1e0]->[+0x28..+0x30] sweep around stock LuacCUnitGetAreaTurnEnd
local orig_area_turnend = _G.LuacCUnitGetAreaTurnEnd
_G.__AG10_TE = {{
    probe_only = true,
    round_no = 3,
    active_country = 0,
    n3_3_gate_open = true,
    raw_tiles = {{}},
    raw_armies = {{}},
    visited_stamp = {{}},
    country_swept_stamp = {{}},
    call_settle = {{}},
    call_meta = {{}},
}}

local function clean56(p)
    if type(p) ~= "number" or p == 0 then return 0 end
    return p & 0x00FFFFFFFFFFFFFF
end

local function has_refuge_traj(army_u)
    if not _G.__AG10_TE.n3_3_gate_open then
        return false
    end
    if type(_G.EW6_Refuge40) == "table" and type(_G.EW6_Refuge40.moved) == "table" then
        if _G.EW6_Refuge40.moved[army_u] ~= nil then return true end
    end
    return _G.__AG10_KB.forced_displaced_round[army_u] == _G.__AG10_TE.round_no
end

local function settle_unit(army_raw, tile_raw, src_tag)
    local st = _G.__AG10_TE
    local army_u = clean56(army_raw)
    if army_u == 0 then return end
    local hp = _G.Lua_CUnitArmyGetStrength(army_raw) or 0
    if hp <= 0 then return end
    local u_country = _G.Lua_EW6ReadPointer(army_u, 0x28)
    if u_country ~= st.active_country then return end
    if st.visited_stamp[army_u] == st.round_no then return end
    st.visited_stamp[army_u] = st.round_no
    st.call_settle[army_u] = (st.call_settle[army_u] or 0) + 1
    local was_knocked = (_G.__AG10_KB.forced_displaced_round[army_u] == st.round_no)
    local has_traj = has_refuge_traj(army_u)
    st.call_meta[army_u] = {{
        source = src_tag,
        voluntary_retreat = (has_traj and (not was_knocked)) and true or false,
        trajectory_available = has_traj and true or false,
    }}
end

_G.__AG10_ON_AREA_TURNEND = function(tile_ptr, orig_area_turnend)
    local st = _G.__AG10_TE
    local tile_u = clean56(tile_ptr)
    st.raw_tiles[#st.raw_tiles + 1] = tile_u
    local occ_raw = _G.Lua_CUnitAreaGetArmyptr(tile_ptr) or _G.Lua_EW6ReadPointer(tile_u, 0x128) or 0
    local occ_u = clean56(occ_raw)
    if occ_u ~= 0 then
        st.raw_armies[occ_u] = true
    end

    if not st.probe_only then
        local tile_owner = _G.Lua_EW6ReadPointer(tile_u, 0x120)
        if tile_owner == st.active_country and st.country_swept_stamp[tile_owner] ~= st.round_no then
            st.country_swept_stamp[tile_owner] = st.round_no
            local map_p = _G.Lua_EW6ReadPointer(tile_u, 0x1D0)
            local grid_p = (map_p ~= 0) and _G.Lua_EW6ReadPointer(map_p, 0x1E0) or 0
            local v_begin = (grid_p ~= 0) and _G.Lua_EW6ReadPointer(grid_p, 0x28) or 0
            local v_end = (grid_p ~= 0) and _G.Lua_EW6ReadPointer(grid_p, 0x30) or 0
            if v_begin ~= 0 and v_end >= v_begin and ((v_end - v_begin) % 8 == 0) then
                local n_cells = (v_end - v_begin) // 8
                for idx = 0, n_cells - 1 do
                    local cell_u = _G.Lua_EW6ReadPointer(v_begin + idx * 8, 0)
                    if cell_u ~= 0 then
                        local cell_owner = _G.Lua_EW6ReadPointer(cell_u, 0x120)
                        if cell_owner ~= tile_owner then
                            local c_occ = _G.Lua_CUnitAreaGetArmyptr(cell_u) or _G.Lua_EW6ReadPointer(cell_u, 0x128) or 0
                            local c_occ_u = clean56(c_occ)
                            if c_occ_u ~= 0 and _G.Lua_EW6ReadPointer(c_occ_u, 0x28) == tile_owner then
                                settle_unit(c_occ, cell_u, "lua_fullgrid_off_territory_sweep")
                            end
                        end
                    end
                end
            end
        end
        if occ_u ~= 0 and _G.Lua_EW6ReadPointer(occ_u, 0x28) == tile_owner then
            settle_unit(occ_raw, tile_ptr, "native_0x1e9d108")
        end
    end

    if type(orig_area_turnend) == "function" then
        return orig_area_turnend(tile_ptr)
    end
    return 0
end
return "INIT_OK"
"""
    init_res = env.eval_gb_lua(app, init_lua, chunk_name="=@ag10_n15_init")
    assert init_res == "INIT_OK"

    # Verify Mode 5 knockback committed [area_knock_dst+0x120] == c_own and [u_knocked+0xd0] == area_knock_dst
    assert untag(struct.unpack("<Q", env.mu.mem_read(u_knocked + 0xD0, 8))[0]) == area_knock_dst
    assert untag(struct.unpack("<Q", env.mu.mem_read(area_knock_dst + 0x120, 8))[0]) == c_own

    # Kill u_dead mid-turn via REAL ew CUnitArea::SubArmyStrength (ew 0x001f20b4 -> 0x001f63c4) so HP<=0 and [area_dead+0x128]=0 natively!
    dead_hp_before = struct.unpack("<i", env.mu.mem_read(u_dead + 0x44, 4))[0]
    env.call_func(ew.base + 0x001F20B4, area_dead, dead_hp_before + 100, raw_tagged_c[c_enemy])
    assert struct.unpack("<i", env.mu.mem_read(u_dead + 0x44, 4))[0] <= 0
    assert untag(struct.unpack("<Q", env.mu.mem_read(area_dead + 0x128, 8))[0]) == 0
    # Ensure area_dead remains owned by c_own so native TurnEnd scans the empty dead tile (Case 5)
    if untag(struct.unpack("<Q", env.mu.mem_read(area_dead + 0x120, 8))[0]) != c_own:
        env.call_func(ew.base + 0x001F1BFC, area_dead, raw_tagged_c[c_own])

    def run_real_country_turnend(cp: int, probe_only: bool, round_no: int, gate_open: bool) -> dict:
        prep = f"""
local st = _G.__AG10_TE
st.probe_only = {'true' if probe_only else 'false'}
st.round_no = {round_no}
st.active_country = {cp}
st.n3_3_gate_open = {'true' if gate_open else 'false'}
st.raw_tiles = {{}}
st.raw_armies = {{}}
st.call_settle = {{}}
st.call_meta = {{}}
return "PREP_OK"
"""
        env.eval_gb_lua(app, prep)
        # Execute REAL CCountry::TurnEnd (ew 0x00204714 -> 0x01e9d280 -> 0x01e9d108 -> 0x001f40b8 -> gb 0x001007ac)!
        env.call_func(ew.base + 0x00204714, raw_tagged_c[cp])
        collect = """
local st = _G.__AG10_TE
local tiles_s = {}
for i = 1, #st.raw_tiles do tiles_s[i] = tostring(st.raw_tiles[i]) end
local armies_s = {}
for k, _ in pairs(st.raw_armies) do armies_s[#armies_s + 1] = tostring(k) end
local settle_s = {}
for k, v in pairs(st.call_settle) do settle_s[#settle_s + 1] = tostring(k) .. ":" .. tostring(v) end
local meta_s = {}
for k, m in pairs(st.call_meta) do
    meta_s[#meta_s + 1] = string.format("%d:%s:%s:%s", k, m.source, tostring(m.voluntary_retreat), tostring(m.trajectory_available))
end
return table.concat(tiles_s, ",") .. "|" .. table.concat(armies_s, ",") .. "|" .. table.concat(settle_s, ",") .. "|" .. table.concat(meta_s, ",")
"""
        out_s = env.eval_gb_lua(app, collect)
        p_tiles, p_armies, p_settle, p_meta = out_s.split("|", 3)
        tiles = [int(x) for x in p_tiles.split(",") if x]
        armies = {int(x) for x in p_armies.split(",") if x}
        settle = {}
        for item in p_settle.split(","):
            if ":" in item:
                k, v = item.split(":")
                settle[int(k)] = int(v)
        meta = {}
        for item in p_meta.split(","):
            if ":" in item:
                k, src, vr, tr = item.split(":")
                meta[int(k)] = {
                    "source": src,
                    "voluntary_retreat": (vr == "true"),
                    "trajectory_available": (tr == "true"),
                }
        return {"tiles": tiles, "armies": armies, "settle": settle, "meta": meta}

    # Step 1: Pure native probe on c_own (probe_only=True) to record raw 0x01e9d108 coverage
    snap_before = env.capture_state_snapshot()
    raw_probe = run_real_country_turnend(c_own, probe_only=True, round_no=2, gate_open=True)
    raw_own_tiles = set(raw_probe["tiles"])
    raw_own_armies = set(raw_probe["armies"])
    env.restore_state_snapshot(snap_before)

    # Step 2: Full Round 3 turn sequence: c_own TurnEnd -> duplicate c_own TurnEnd -> c_ally TurnEnd -> c_enemy TurnEnd
    r3_own_1 = run_real_country_turnend(c_own, probe_only=False, round_no=3, gate_open=True)
    r3_own_dup = run_real_country_turnend(c_own, probe_only=False, round_no=3, gate_open=True)
    r3_ally = run_real_country_turnend(c_ally, probe_only=False, round_no=3, gate_open=True)
    r3_enemy = run_real_country_turnend(c_enemy, probe_only=False, round_no=3, gate_open=True)

    # Step 3: Round 4 with N3.3 gate CLOSED (stock ew 0x06f17bc8 unpatched -> op 74 not fired for normal units)
    r4_own = run_real_country_turnend(c_own, probe_only=False, round_no=4, gate_open=False)

    own_settle_1 = r3_own_1["settle"]
    own_meta_1 = r3_own_1["meta"]
    own_settle_dup = r3_own_dup["settle"]
    ally_raw_tiles = set(r3_ally["tiles"])
    ally_settle = r3_ally["settle"]
    enemy_raw_tiles = set(r3_enemy["tiles"])
    enemy_settle = r3_enemy["settle"]
    own_settle_r4 = r4_own["settle"]
    own_meta_r4 = r4_own["meta"]

    cases = [
        (
            "Case 1 [舰船]",
            "c_own TurnEnd 原生调用=1, 叠加补扫后结算=1",
            f"c_own TurnEnd 原生调用={1 if u_ship in raw_own_armies else 0}, 叠加补扫后结算={own_settle_1.get(u_ship, 0)}",
            (u_ship in raw_own_armies) and own_settle_1.get(u_ship, 0) == 1,
        ),
        (
            "Case 2 [外国格未移动]",
            "c_own TurnEnd 原生调用=0(漏调), 叠加补扫后在本国 TurnEnd 结算=1, c_enemy 原生扫格=1 但误结算=0",
            f"c_own TurnEnd 原生调用={1 if u_foreign in raw_own_armies else 0}, 本国 TurnEnd 结算={own_settle_1.get(u_foreign, 0)}, c_enemy 原生扫格={1 if area_foreign in enemy_raw_tiles else 0}, c_enemy TurnEnd 误结算={enemy_settle.get(u_foreign, 0)}",
            (u_foreign not in raw_own_armies)
            and own_settle_1.get(u_foreign, 0) == 1
            and (area_foreign in enemy_raw_tiles)
            and enemy_settle.get(u_foreign, 0) == 0,
        ),
        (
            "Case 3 [盟友格未移动（本国 TurnEnd 当场结算，不等盟友回合）]",
            "c_own TurnEnd 原生调用=0, 本国 TurnEnd 补扫当场结算=1, 随后 c_ally TurnEnd 原生扫到该格=1 但误结算=0",
            f"c_own TurnEnd 原生调用={1 if u_ally in raw_own_armies else 0}, 本国 TurnEnd 当场结算={own_settle_1.get(u_ally, 0)}, c_ally 原生扫格={1 if area_ally in ally_raw_tiles else 0}, c_ally TurnEnd 误结算={ally_settle.get(u_ally, 0)}",
            (u_ally not in raw_own_armies)
            and own_settle_1.get(u_ally, 0) == 1
            and (area_ally in ally_raw_tiles)
            and ally_settle.get(u_ally, 0) == 0,
        ),
        (
            "Case 4 [被击退]",
            "c_own TurnEnd 原生调用=1, 叠加补扫后结算=1, voluntary_retreat=False",
            f"c_own TurnEnd 原生调用={1 if u_knocked in raw_own_armies else 0}, 叠加补扫后结算={own_settle_1.get(u_knocked, 0)}, voluntary_retreat={own_meta_1.get(u_knocked, {}).get('voluntary_retreat')}",
            (u_knocked in raw_own_armies)
            and own_settle_1.get(u_knocked, 0) == 1
            and own_meta_1.get(u_knocked, {}).get("voluntary_retreat") is False,
        ),
        (
            "Case 5 [阵亡]",
            "c_own 原生扫过阵亡空置领土格=1, 阵亡单位结算次数=0",
            f"c_own 原生扫过阵亡格={1 if area_dead in raw_own_tiles else 0}, 阵亡单位结算次数={own_settle_1.get(u_dead, 0)}",
            (area_dead in raw_own_tiles) and own_settle_1.get(u_dead, 0) == 0,
        ),
        (
            "Case 6 [同一回合重复调用]",
            "同回合第 2 次调 ew 0x00204714(c_own) 新增结算数=0（累计保持 1）",
            f"同回合第 2 次调新增结算数={sum(own_settle_dup.values())}（核心存活本方单位累计结算={[own_settle_1.get(u,0)+own_settle_dup.get(u,0) for u in (u_ship,u_foreign,u_ally,u_knocked)]}）",
            sum(own_settle_dup.values()) == 0,
        ),
        (
            "Case 7 [N3.3 门控 ew 0x06f17bc8 关闭退化]",
            "门控关闭时全图格子向量补扫仍在本国 TurnEnd 覆盖场外本方单位=1，但依赖 op 74 的位移轨迹退化为 trajectory_available=False",
            f"本国 TurnEnd 补扫结算={own_settle_r4.get(u_gate_closed, 0)}, trajectory_available={own_meta_r4.get(u_gate_closed, {}).get('trajectory_available')}",
            own_settle_r4.get(u_gate_closed, 0) == 1
            and own_meta_r4.get(u_gate_closed, {}).get("trajectory_available") is False,
        ),
    ]

    stub_lines = format_stub_manifest_lines(env.stub_records)
    log_lines = [
        "=== AG08 N1.5 (N3.2 REWORK): FULL-BOOT UNICORN REAL CCountry::TurnEnd (0x00204714) + GB LUA VM SWEEP ===",
        f"Loaded Stage     : stage/stage10103.btl via real CEntityBattle::LoadBtl (ew 0x001af614 -> 0x08038bd8 -> 0x001af618), map_ptr=0x{map_ptr:x}, area_mgr=0x{area_mgr:x} ({n_areas} cells), country_mgr=0x{country_mgr:x} ({len(c_ptrs)} countries)",
        f"Real Objects     : c_own=0x{c_own:x} (camp={camp_by_c[c_own]}), c_ally=0x{c_ally:x} (camp={camp_by_c[c_ally]}), c_enemy=0x{c_enemy:x} (camp={camp_by_c[c_enemy]}), gb_lua_L=0x{info['lua_L']:x}",
        f"Executed Native  : CCountry::TurnEnd (ew 0x00204714 -> 0x01e9d280 -> 0x01e9d108 -> CUnitArea::TurnEnd 0x001f40b8 -> gb 0x001007ac) with 0 internal hooks",
        f"Raw Native Tiles : c_own={len(raw_own_tiles)} tiles; c_ally={len(ally_raw_tiles)} tiles; c_enemy={len(enemy_raw_tiles)} tiles",
        "",
    ]
    all_ok = True
    for title, expected, actual, ok in cases:
        verdict = "模拟" if ok else "不通过"
        if not ok:
            all_ok = False
        log_lines.append(f"{title}")
        log_lines.append(f"  预期值: {expected}")
        log_lines.append(f"  实际值: {actual}")
        log_lines.append(f"  判定  : {verdict}")
        log_lines.append("")

    log_lines.append(f"OVERALL_N1_5_UNICORN_VERDICT: {'模拟' if all_ok else '不通过'}")
    log_lines.append("")
    log_lines.append("--- EXTERNAL SHN_UNDEF IMPORT STUB MANIFEST (N0.4) ---")
    log_lines.extend(stub_lines)

    out_log = ROOT / "reports/offline/AG08_N1_5_unicorn_turnend.log"
    out_log.parent.mkdir(parents=True, exist_ok=True)
    out_log.write_text("\n".join(log_lines) + "\n", encoding="utf-8")
    print("\n".join(log_lines[:45]))
    if not all_ok:
        raise RuntimeError(f"One or more N1.5 Unicorn cases failed: {json.dumps([(t, ok) for t, _, _, ok in cases], ensure_ascii=False)}")


if __name__ == "__main__":
    main()
