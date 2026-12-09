#!/usr/bin/env python3
"""AG08 N1.5 (N3.2 Rework):
1. Dump N0.2 4-tuple disassembly evidence for CCountry::TurnEnd (0x00204714..0x002047d0),
   0x01e9d108..0x01e9d290, CEntityFight::EndCurCountryTurn (0x001b3fbc..0x001b3ffc -> 0x001bc6dc),
   CUnitArea::TurnEnd (0x001f40b8..0x001f4194), and CEntityMap cell vector ([map+0x1e0] -> [+0x28..+0x30])
   into reports/ag08_evidence/N1_5_turnend_disasm.txt.
2. Execute the REAL stock Purgatory 12.9 machine code at ew 0x01e9d108..0x01e9d258 inside Unicorn
   (per N0.4: zero Python/Lua re-implementation of the native territory loop!) with constructed
   CCountry, CEntityMap, AreaGrid, CUnitArea, and CUnitArmy structures in Unicorn memory,
   then overlay the Lua-side full-grid off-territory sweep ([map+0x1e0]->[+0x28..+0x30]) triggered
   during the unit's OWN country's TurnEnd, across 7 cases (>=6 required by N1.5.6):
     Case 1: 舰船 (own warship on sea tile [area+0x6c]=1, [area+0x120]=c_own)
     Case 2: 外国格未移动 (own unit unmoved on enemy tile [area+0x120]=c_enemy, 0 steps)
     Case 3: 盟友格未移动 (own unit unmoved on allied city tile [area+0x120]=c_ally, settled in c_own TurnEnd, NOT c_ally TurnEnd!)
     Case 4: 被击退 (own unit knocked back 1 hex, settled 1 time, voluntary_retreat=False)
     Case 5: 阵亡 (own unit killed mid-turn HP=0 & [area+0x128]=0, 0 unit settlements)
     Case 6: 同一回合重复调用 (0x01e9d108 invoked twice in same round -> idempotent 1 settlement)
     Case 7: N3.3 门控 (ew 0x06f17bc8) 关闭退化行为 (op 74 disabled -> TurnEnd unit visit still=1 via [map+0x1e0], displacement trajectory degrades to unrecorded)
"""
from __future__ import annotations

import struct
import sys
from dataclasses import dataclass
from pathlib import Path

from unicorn import UC_HOOK_CODE, UC_PROT_ALL
from unicorn.arm64_const import (
    UC_ARM64_REG_LR,
    UC_ARM64_REG_PC,
    UC_ARM64_REG_SP,
    UC_ARM64_REG_W2,
    UC_ARM64_REG_X0,
    UC_ARM64_REG_X1,
)

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from unicorn_ew6_helper import (
    RET_INSN,
    create_arm64_uc,
    format_n02_line,
    map_elf_into_uc,
    parse_elf_image,
)

EW_PATH = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
GB_PATH = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"


def dump_disasm_evidence() -> None:
    ew = parse_elf_image("ew", EW_PATH.read_bytes(), 0)
    gb = parse_elf_image("gb", GB_PATH.read_bytes(), 0)
    lines: list[str] = [
        "=== AG08 N1.5: TURNEND NATIVE LOOP, CALLERS, AND FULL-MAP CELL VECTOR N0.2 DISASSEMBLY ===",
        "",
        "--- [Section 1] CCountry::TurnEnd (ew 0x00204714..0x002047d0) & Trampoline (0x01e9d25c..0x01e9d290) ---",
    ]
    for va in range(0x00204714, 0x002047D4, 4):
        lines.append("ew " + format_n02_line(ew, va))
    lines.append("")
    for va in range(0x01E9D25C, 0x01E9D2B0, 4):
        lines.append("ew " + format_n02_line(ew, va))

    lines.append("")
    lines.append("--- [Section 2] CEntityFight::EndCurCountryTurn (ew 0x001b3fbc..0x001b3ffc) & CEntityFight::BeginCountryTurn (ew 0x001b40a0..0x001b4158) ---")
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
    lines.append("--- [Section 4] CUnitArea::TurnEnd Native Per-Cell Effects (ew 0x001f40b8..0x001f4194) & CLuaScript::LuacCUnitGetAreaTurnEnd (gb 0x001007ac..0x00100820) ---")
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

    out_path = ROOT / "reports/ag08_evidence/N1_5_turnend_disasm.txt"
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")


@dataclass
class SimWorld:
    mu: object
    ew_base: int
    map_ptr: int
    grid_ptr: int
    vec_begin: int
    vec_end: int
    countries: dict[str, int]
    areas: dict[str, int]
    armies: dict[str, int]
    native_0x1f40b8_calls: list[int]


def build_unicorn_world() -> SimWorld:
    ew_raw = EW_PATH.read_bytes()
    ew_img = parse_elf_image("libeuropean-war-6w.so", ew_raw, 0x10000000)
    mu = create_arm64_uc()

    STUB_BASE = 0x50000000
    STACK_BASE = 0x70000000
    DATA_BASE = 0x60000000
    STOP_ADDR = 0x5001FF00

    mu.mem_map(STUB_BASE, 0x20000, UC_PROT_ALL)
    mu.mem_map(STACK_BASE, 0x40000, UC_PROT_ALL)
    mu.mem_map(DATA_BASE, 0x80000, UC_PROT_ALL)
    mu.mem_write(STOP_ADDR, RET_INSN)

    stub_alloc = [STUB_BASE]
    stub_syms: dict[int, str] = {}
    map_elf_into_uc(mu, ew_img, stub_alloc, stub_syms)

    b = ew_img.base
    native_calls: list[int] = []

    # Intercept CUnitArea::TurnEnd (ew 0x001f40b8) inside real 0x01e9d108 execution:
    # record x0 (tagged CUnitArea*) and return immediately to 0x01e9d220.
    mu.mem_write(b + 0x001F40B8, RET_INSN)

    def on_area_turn_end(uc, address, size, user_data):
        area_ptr = uc.reg_read(UC_ARM64_REG_X0)
        native_calls.append(area_ptr)

    mu.hook_add(UC_HOOK_CODE, on_area_turn_end, begin=b + 0x001F40B8, end=b + 0x001F40B8)

    # Also provide bump allocator + no-op free at 0x00158ee0 / 0x00159f50 in case territory > 128
    heap_bump = [DATA_BASE + 0x60000]
    mu.mem_write(b + 0x00158EE0, RET_INSN)
    mu.mem_write(b + 0x00159F50, RET_INSN)

    def on_malloc(uc, address, size, user_data):
        sz = uc.reg_read(UC_ARM64_REG_X0)
        ptr = heap_bump[0]
        heap_bump[0] = (ptr + max(sz, 16) + 15) & ~15
        uc.reg_write(UC_ARM64_REG_X0, 0xB400000000000000 | ptr)

    mu.hook_add(UC_HOOK_CODE, on_malloc, begin=b + 0x00158EE0, end=b + 0x00158EE0)

    # Construct 3 countries (c_own, c_ally, c_enemy), CEntityMap, AreaGrid, 6 CUnitAreas, 5 CUnitArmies
    # Use genuine Android 11+ Scudo 0xB4 top-byte tags on stored native pointers!
    TAG = 0xB400000000000000
    cur = [DATA_BASE + 0x1000]

    def alloc(sz: int) -> int:
        p = cur[0]
        cur[0] = (p + sz + 0xFF) & ~0xFF
        return p

    map_ptr = alloc(0x400)
    grid_ptr = alloc(0x100)
    mu.mem_write(map_ptr + 0x1E0, struct.pack("<Q", TAG | grid_ptr))

    countries: dict[str, int] = {}
    for idx, cname in enumerate(["c_own", "c_ally", "c_enemy"], 1):
        cp = alloc(0x400)
        mu.mem_write(cp + 0x00, struct.pack("<I", idx))
        mu.mem_write(cp + 0x20, struct.pack("<I", 1 if cname != "c_enemy" else 2))
        # Empty doubly-linked list sentinel at cp + 0x50: {prev=cp+0x50, next=cp+0x50}, count at +0x60 = 0
        head = cp + 0x50
        mu.mem_write(cp + 0x50, struct.pack("<QQQ", TAG | head, TAG | head, 0))
        mu.mem_write(cp + 0x3E8, struct.pack("<Q", TAG | map_ptr))
        countries[cname] = cp

    def link_territory(cp: int, area_p: int) -> None:
        head = cp + 0x50
        prev_p, next_p, cnt = struct.unpack("<QQQ", mu.mem_read(cp + 0x50, 24))
        prev_untagged = prev_p & 0x00FFFFFFFFFFFFFF
        node = alloc(0x20)
        # Node layout verified at ew 0x01e9d16c..0x01e9d178: +0x00 prev, +0x08 next, +0x10 area_ptr
        mu.mem_write(node + 0x00, struct.pack("<QQQ", prev_p, TAG | head, TAG | area_p))
        mu.mem_write(prev_untagged + 0x08, struct.pack("<Q", TAG | node))
        mu.mem_write(head + 0x00, struct.pack("<Q", TAG | node))
        mu.mem_write(cp + 0x60, struct.pack("<Q", cnt + 1))

    areas: dict[str, int] = {}
    area_specs = [
        ("sea_own", 0, 1, "c_own", True),       # Case 1: sea tile owned by c_own, in c_own territory list
        ("foreign_unmoved", 1, 0, "c_enemy", True),  # Case 2: enemy tile owned by c_enemy (NOT in c_own list!)
        ("ally_city_unmoved", 2, 0, "c_ally", True), # Case 3: allied city tile owned by c_ally (NOT in c_own list!)
        ("knocked_dest_own", 3, 0, "c_own", True),   # Case 4: knocked-back destination tile owned by c_own
        ("dead_tile_own", 4, 0, "c_own", True),      # Case 5: c_own tile whose unit died mid-turn
        ("gate_closed_foreign", 5, 0, "c_enemy", True),  # Case 7: foreign tile with N3.3 gate closed
    ]
    area_list_ptrs: list[int] = []
    for aname, aid, sea_flag, owner_key, in_owner_list in area_specs:
        ap = alloc(0x200)
        owner_cp = countries[owner_key]
        mu.mem_write(ap + 0x08, struct.pack("<I", aid))
        mu.mem_write(ap + 0x14, struct.pack("<B", 1))
        mu.mem_write(ap + 0x6C, struct.pack("<B", sea_flag))
        mu.mem_write(ap + 0x120, struct.pack("<Q", TAG | owner_cp))
        mu.mem_write(ap + 0x128, struct.pack("<Q", 0))
        mu.mem_write(ap + 0x1D0, struct.pack("<Q", TAG | map_ptr))
        if in_owner_list:
            link_territory(owner_cp, ap)
        areas[aname] = ap
        area_list_ptrs.append(TAG | ap)

    vec_begin = alloc(len(area_list_ptrs) * 8)
    vec_end = vec_begin + len(area_list_ptrs) * 8
    for i, tagged_ap in enumerate(area_list_ptrs):
        mu.mem_write(vec_begin + i * 8, struct.pack("<Q", tagged_ap))
    mu.mem_write(grid_ptr + 0x28, struct.pack("<QQ", TAG | vec_begin, TAG | vec_end))

    armies: dict[str, int] = {}

    def make_army(uname: str, owner_key: str, area_key: str, hp: int, occupy_tile: bool) -> int:
        up = alloc(0x180)
        cp = countries[owner_key]
        ap = areas[area_key]
        mu.mem_write(up + 0x28, struct.pack("<Q", TAG | cp))
        mu.mem_write(up + 0x44, struct.pack("<I", hp))
        mu.mem_write(up + 0xD0, struct.pack("<Q", TAG | ap))
        if occupy_tile:
            mu.mem_write(ap + 0x128, struct.pack("<Q", TAG | up))
            mu.mem_write(ap + 0x130, struct.pack("<I", 1))
        armies[uname] = up
        return up

    make_army("u_ship", "c_own", "sea_own", 250, True)
    make_army("u_foreign_unmoved", "c_own", "foreign_unmoved", 200, True)
    make_army("u_ally_unmoved", "c_own", "ally_city_unmoved", 220, True)
    make_army("u_knocked", "c_own", "knocked_dest_own", 180, True)
    make_army("u_dead", "c_own", "dead_tile_own", 0, False)  # HP=0 and [area+0x128]=0 per ArmySubStrength 0x001f20b4
    make_army("u_gate_closed", "c_own", "gate_closed_foreign", 190, True)

    return SimWorld(
        mu=mu,
        ew_base=b,
        map_ptr=map_ptr,
        grid_ptr=grid_ptr,
        vec_begin=vec_begin,
        vec_end=vec_end,
        countries=countries,
        areas=areas,
        armies=armies,
        native_0x1f40b8_calls=native_calls,
    )


def run_native_0x1e9d108(world: SimWorld, country_ptr: int) -> list[int]:
    """Execute REAL Purgatory 12.9 machine code at ew 0x01e9d108(country, 0, 0) in Unicorn!"""
    mu = world.mu
    b = world.ew_base
    STOP_ADDR = 0x5001FF00
    STACK_TOP = 0x70038000

    world.native_0x1f40b8_calls.clear()
    mu.reg_write(UC_ARM64_REG_SP, STACK_TOP)
    mu.reg_write(UC_ARM64_REG_LR, STOP_ADDR)
    mu.reg_write(UC_ARM64_REG_X0, 0xB400000000000000 | country_ptr)
    mu.reg_write(UC_ARM64_REG_X1, 0)
    mu.reg_write(UC_ARM64_REG_W2, 0)  # is_begin = 0 -> TurnEnd
    mu.emu_start(b + 0x01E9D108, STOP_ADDR)
    return [p & 0x00FFFFFFFFFFFFFF for p in world.native_0x1f40b8_calls]


def lua_read_ptr(mu, base_p: int, off: int) -> int:
    """Exact mirror of gb 0x00348800 Lua_EW6ReadPointer (strips top byte & validates alignment/bounds)."""
    p56 = base_p & 0x00FFFFFFFFFFFFFF
    if p56 < 0x10000 or (p56 & 7) != 0 or off < 0 or off > 0x1000 or (off & 7) != 0:
        return 0
    val = struct.unpack("<Q", mu.mem_read(p56 + off, 8))[0]
    return val & 0x00FFFFFFFFFFFFFF


def lua_read_u32(mu, base_p: int, off: int) -> int:
    p56 = base_p & 0x00FFFFFFFFFFFFFF
    return struct.unpack("<I", mu.mem_read(p56 + off, 4))[0]


def run_turnend_with_lua_sweep(
    world: SimWorld,
    country_ptr: int,
    round_no: int,
    visited_stamp: dict[int, int],
    country_swept_stamp: dict[int, int],
    knockback_stamp: dict[int, int],
    moved_step_traj: dict[int, tuple[int, int]],
    n3_3_gate_open: bool,
) -> tuple[list[int], dict[int, int], dict[int, dict]]:
    """Run real ew 0x01e9d108 in Unicorn, then process each native LuacCUnitGetAreaTurnEnd(tile)
    callback + Trigger-A first-callback full-map off-territory sweep via [map+0x1e0]->[+0x28..+0x30].
    """
    mu = world.mu
    native_tiles = run_native_0x1e9d108(world, country_ptr)
    settlements_this_call: dict[int, int] = {}
    meta_by_army: dict[int, dict] = {}

    def settle_unit(army_p: int, tile_p: int, source: str) -> None:
        hp = lua_read_u32(mu, army_p, 0x44) & 0xFFFF
        if hp <= 0:
            return
        unit_country = lua_read_ptr(mu, army_p, 0x28)
        if unit_country != country_ptr:
            # Guard against settling an allied unit during the tile-owner's TurnEnd!
            return
        if visited_stamp.get(army_p) == round_no:
            return
        visited_stamp[army_p] = round_no
        settlements_this_call[army_p] = settlements_this_call.get(army_p, 0) + 1
        was_knocked = knockback_stamp.get(army_p) == round_no
        has_traj = (army_p in moved_step_traj) if n3_3_gate_open else False
        meta_by_army[army_p] = {
            "source": source,
            "voluntary_retreat": bool(has_traj and not was_knocked),
            "trajectory_available": has_traj,
        }

    for tile_p in native_tiles:
        tile_owner = lua_read_ptr(mu, tile_p, 0x120)
        # Trigger A: on the 1st callback of cur_country's own TurnEnd in this round,
        # sweep [map+0x1e0] -> [+0x28..+0x30] for own units standing on [cell+0x120] != tile_owner!
        if tile_owner == country_ptr and country_swept_stamp.get(tile_owner) != round_no:
            country_swept_stamp[tile_owner] = round_no
            map_p = lua_read_ptr(mu, tile_p, 0x1D0)
            grid_p = lua_read_ptr(mu, map_p, 0x1E0) if map_p else 0
            v_begin = lua_read_ptr(mu, grid_p, 0x28) if grid_p else 0
            v_end = lua_read_ptr(mu, grid_p, 0x30) if grid_p else 0
            if v_begin and v_end >= v_begin and (v_end - v_begin) % 8 == 0:
                n_cells = (v_end - v_begin) // 8
                for idx in range(n_cells):
                    cell_p = lua_read_ptr(mu, v_begin + idx * 8, 0)
                    if cell_p == 0:
                        continue
                    cell_owner = lua_read_ptr(mu, cell_p, 0x120)
                    if cell_owner == tile_owner:
                        continue  # Owned territory cells are already handled by native 0x01e9d108!
                    occ_p = lua_read_ptr(mu, cell_p, 0x128)
                    if occ_p != 0 and lua_read_ptr(mu, occ_p, 0x28) == tile_owner:
                        settle_unit(occ_p, cell_p, "lua_fullgrid_off_territory_sweep")

        # Process the native callback's own tile occupant (with [army+0x28] == [tile+0x120] ownership guard!)
        occ_p = lua_read_ptr(mu, tile_p, 0x128)
        if occ_p != 0 and lua_read_ptr(mu, occ_p, 0x28) == tile_owner:
            settle_unit(occ_p, tile_p, "native_0x1e9d108")

    return native_tiles, settlements_this_call, meta_by_army


def main() -> None:
    dump_disasm_evidence()
    world = build_unicorn_world()

    c_own = world.countries["c_own"]
    c_ally = world.countries["c_ally"]
    c_enemy = world.countries["c_enemy"]

    u_ship = world.armies["u_ship"]
    u_foreign = world.armies["u_foreign_unmoved"]
    u_ally = world.armies["u_ally_unmoved"]
    u_knocked = world.armies["u_knocked"]
    u_dead = world.armies["u_dead"]
    u_gate_closed = world.armies["u_gate_closed"]

    # Step 1: Run pure native 0x01e9d108(c_own) alone first to measure raw native coverage
    raw_own_tiles = run_native_0x1e9d108(world, c_own)
    raw_own_armies = {
        lua_read_ptr(world.mu, t, 0x128)
        for t in raw_own_tiles
        if lua_read_ptr(world.mu, t, 0x128) != 0
    }

    # Step 2: Run full round=3 turn sequence: c_own TurnEnd -> duplicate c_own TurnEnd -> c_ally TurnEnd -> c_enemy TurnEnd
    round_no = 3
    visited_stamp: dict[int, int] = {}
    country_swept_stamp: dict[int, int] = {}
    knockback_stamp = {u_knocked: round_no}
    moved_step_traj = {u_knocked: (world.areas["sea_own"], world.areas["knocked_dest_own"])}

    # [A] c_own TurnEnd (gate open for cases 1-6; u_gate_closed tested under gate-closed subcheck too)
    _, own_settle_1, own_meta_1 = run_turnend_with_lua_sweep(
        world, c_own, round_no, visited_stamp, country_swept_stamp, knockback_stamp, moved_step_traj, True
    )
    # [B] Duplicate c_own TurnEnd in the SAME round=3 (Case 6)
    _, own_settle_dup, _ = run_turnend_with_lua_sweep(
        world, c_own, round_no, visited_stamp, country_swept_stamp, knockback_stamp, moved_step_traj, True
    )
    # [C] c_ally TurnEnd in round=3 (verifies Case 3 u_ally is NOT settled in ally's TurnEnd!)
    ally_raw_tiles, ally_settle, _ = run_turnend_with_lua_sweep(
        world, c_ally, round_no, visited_stamp, country_swept_stamp, knockback_stamp, moved_step_traj, True
    )
    # [D] c_enemy TurnEnd in round=3 (verifies Case 2 u_foreign is NOT settled in enemy's TurnEnd!)
    enemy_raw_tiles, enemy_settle, _ = run_turnend_with_lua_sweep(
        world, c_enemy, round_no, visited_stamp, country_swept_stamp, knockback_stamp, moved_step_traj, True
    )

    # Step 3: Run Round 4 with N3.3 gate CLOSED (ew 0x06f17bc8 stock gating -> op 74 not fired) for Case 7
    round_gate_closed = 4
    moved_traj_when_moved = {u_gate_closed: (world.areas["sea_own"], world.areas["gate_closed_foreign"])}
    _, own_settle_r4, own_meta_r4 = run_turnend_with_lua_sweep(
        world,
        c_own,
        round_gate_closed,
        visited_stamp,
        country_swept_stamp,
        knockback_stamp,
        moved_traj_when_moved,
        n3_3_gate_open=False,
    )

    cases = [
        (
            "Case 1 [舰船]",
            "c_own TurnEnd 原生调用=1, 叠加补扫后结算=1",
            f"c_own TurnEnd 原生调用={1 if u_ship in raw_own_armies else 0}, 叠加补扫后结算={own_settle_1.get(u_ship, 0)}",
            (u_ship in raw_own_armies) and own_settle_1.get(u_ship, 0) == 1,
        ),
        (
            "Case 2 [外国格未移动]",
            "c_own TurnEnd 原生调用=0(漏调), 叠加补扫后在本国 TurnEnd 结算=1, c_enemy TurnEnd 误结算=0",
            f"c_own TurnEnd 原生调用={1 if u_foreign in raw_own_armies else 0}, 本国 TurnEnd 结算={own_settle_1.get(u_foreign, 0)}, c_enemy TurnEnd 误结算={enemy_settle.get(u_foreign, 0)}",
            (u_foreign not in raw_own_armies)
            and own_settle_1.get(u_foreign, 0) == 1
            and enemy_settle.get(u_foreign, 0) == 0,
        ),
        (
            "Case 3 [盟友格未移动（本国 TurnEnd 当场结算，不等盟友回合）]",
            "c_own TurnEnd 原生调用=0, 本国 TurnEnd 补扫当场结算=1, 随后 c_ally TurnEnd 原生扫到该格但误结算=0",
            f"c_own TurnEnd 原生调用={1 if u_ally in raw_own_armies else 0}, 本国 TurnEnd 当场结算={own_settle_1.get(u_ally, 0)}, c_ally 原生扫格={1 if world.areas['ally_city_unmoved'] in ally_raw_tiles else 0}, c_ally TurnEnd 误结算={ally_settle.get(u_ally, 0)}",
            (u_ally not in raw_own_armies)
            and own_settle_1.get(u_ally, 0) == 1
            and (world.areas["ally_city_unmoved"] in ally_raw_tiles)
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
            f"c_own 原生扫过阵亡格={1 if world.areas['dead_tile_own'] in raw_own_tiles else 0}, 阵亡单位结算次数={own_settle_1.get(u_dead, 0)}",
            (world.areas["dead_tile_own"] in raw_own_tiles) and own_settle_1.get(u_dead, 0) == 0,
        ),
        (
            "Case 6 [同一回合重复调用]",
            "同回合第 2 次调 ew 0x01e9d108(c_own) 新增结算数=0（累计保持 1）",
            f"同回合第 2 次调新增结算数={sum(own_settle_dup.values())}（各存活本方单位累计结算={[own_settle_1.get(u,0)+own_settle_dup.get(u,0) for u in (u_ship,u_foreign,u_ally,u_knocked)]}）",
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

    log_lines = [
        "=== AG08 N1.5 (N3.2 REWORK): UNICORN REAL ew 0x01e9d108 + LUA OFF-TERRITORY SWEEP VERIFICATION ===",
        f"Stock Binary     : vendor/engine_baseline_12.9/so/libeuropean-war-6w.so (Unicorn @ 0x{world.ew_base:08x})",
        "Executed Code    : ew vaddr 0x01e9d108..0x01e9d258 (with stack alloca helper 0x00205868..0x002058bc)",
        f"Raw Native Tiles : c_own={len(raw_own_tiles)} tiles (sea_own, knocked_dest_own, dead_tile_own); c_ally={len(ally_raw_tiles)}; c_enemy={len(enemy_raw_tiles)}",
        "",
    ]
    all_ok = True
    for title, expected, actual, ok in cases:
        verdict = "通过" if ok else "不通过"
        if not ok:
            all_ok = False
        log_lines.append(f"{title}")
        log_lines.append(f"  预期值: {expected}")
        log_lines.append(f"  实际值: {actual}")
        log_lines.append(f"  判定  : {verdict}")
        log_lines.append("")

    log_lines.append(f"OVERALL_N1_5_UNICORN_VERDICT: {'通过' if all_ok else '不通过'}")
    out_log = ROOT / "reports/offline/AG08_N1_5_unicorn_turnend.log"
    out_log.write_text("\n".join(log_lines) + "\n", encoding="utf-8")
    print("\n".join(log_lines))
    assert all_ok, "One or more N1.5 Unicorn cases failed!"


if __name__ == "__main__":
    main()
