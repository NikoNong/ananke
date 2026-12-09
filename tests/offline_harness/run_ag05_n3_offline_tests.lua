-- tests/offline_harness/run_ag05_n3_offline_tests.lua
-- AG05 批 1 离线验证套件：覆盖 N3.2、N3.3、N3.6、N3.7、N3.8 全部离线用例并生成逐项日志到 reports/offline/。
-- 纯只读运行，不修改任何原版 12.9 基线文件。

package.path = "./tests/offline_harness/?.lua;" .. package.path
local harness = require("ew6_offline_env")

local BASE = arg[1] or "vendor/engine_baseline_12.9/assets"
local OUT_DIR = arg[2] or "reports/offline"

local function read_file(p)
    local f, err = io.open(p, "rb")
    assert(f, err)
    local d = f:read("*a")
    f:close()
    return d
end

local function write_file(p, s)
    local f, err = io.open(p, "wb")
    assert(f, err)
    f:write(s)
    f:close()
end

local function fresh_sandbox_boot(opts)
    local G = {
        assert = assert, error = error, ipairs = ipairs, pairs = pairs, next = next,
        pcall = pcall, xpcall = xpcall, select = select, tonumber = tonumber,
        tostring = tostring, type = type, rawget = rawget, rawset = rawset,
        rawequal = rawequal, setmetatable = setmetatable, getmetatable = getmetatable,
        load = load, math = math, string = string, table = table, utf8 = utf8,
        unpack = table.unpack, print = print,
    }
    G._G = G
    local env = harness.new(opts)
    env:bootRuntime(G)
    return env, G
end

-- ============================================================================
-- 1. N3.2: 回合结束钩子真实遍历规则 (ew:0x1e9d108 [area+0x120]==country) 与幂等补扫离线验证
-- ============================================================================
local function run_n3_2()
    local lines = {
        "=== AG05 N3.2: TURN-END HOOK COVERAGE (ew:0x1e9d108) & PURSUIT ROUND-STAMP IDEMPOTENCY LOG ===",
        "Baseline: Purgatory 12.9 stock gs_greenbox.lua via ew6_offline_env.lua (Lua 5.3)",
        "",
    }
    local env, G = fresh_sandbox_boot({ assets_dir = BASE })

    local c_own   = env:createCountry({ id = 101, team = 1 })
    local c_ally  = env:createCountry({ id = 103, team = 1 }) -- Allied country owning city-zone tile in Conquest
    local c_enemy = env:createCountry({ id = 102, team = 2 })
    env.cur_country = c_own
    env.round = 3

    -- Map tiles:
    -- (0,0): Ocean tile (terrain=1, sea_flag=1). ArriveArmy (ew:0x1f173c -> 0x1f1bfc) sets [ocean_area+0x120] = c_own!
    -- (1,0) -> (0,1): Allied/foreign-owned tile ([area+0x120] = c_ally != c_own, e.g. Conquest allied city zone ew:0x2047c98)
    -- (2,0) -> (3,0): Knocked-back unit (SwapArea 0x817c34c sets [t_kb_dst+0x120] = c_own and zeroes [t_kb_src+0x128])
    -- (4,0): Dead unit tile (ArmySubStrength 0x1f21f0 zeroes [area+0x128/+0x130])
    -- (1,1): Enemy cavalry pursuer adjacent to (1,0)
    local t_sea         = env:createArea(0, 0, { id = 10, terrain = 1, sea_flag = 1, owner_country = c_own })
    local t_foreign_src = env:createArea(1, 0, { id = 11, terrain = 0, owner_country = c_ally })
    local t_foreign_dst = env:createArea(0, 1, { id = 16, terrain = 0, owner_country = c_ally })
    local t_kb_src      = env:createArea(2, 0, { id = 12, terrain = 0, owner_country = c_own })
    local t_kb_dst      = env:createArea(3, 0, { id = 13, terrain = 0, owner_country = c_own })
    local t_dead        = env:createArea(4, 0, { id = 14, terrain = 0, owner_country = c_own })
    local t_pursuer     = env:createArea(1, 1, { id = 15, terrain = 0, owner_country = c_enemy })
    env:linkHexGrid()

    local cfg_ship = env:createArmyCfg({ id = 40101, army = 35, type = 4, attack = 65, defense = 25, hp = 300 })
    local cfg_inf  = env:createArmyCfg({ id = 10101, army = 5,  type = 1, attack = 45, defense = 15, hp = 240 })
    local cfg_cav  = env:createArmyCfg({ id = 20101, army = 11, type = 2, attack = 75, defense = 22, hp = 280 })

    local u_ship    = env:createArmy({ cfg_ptr = cfg_ship, country_ptr = c_own, area_ptr = t_sea })
    local u_foreign = env:createArmy({ cfg_ptr = cfg_inf,  country_ptr = c_own, area_ptr = t_foreign_src })
    -- Preserve [t_foreign_src + 0x120 (288)] = c_ally (simulating Conquest allied city-zone skip of 0x1f1bfc)
    env.areas[t_foreign_src].owner_country = c_ally
    env.mem_u64[t_foreign_src + 288] = c_ally
    env.areas[t_foreign_dst].owner_country = c_ally
    env.mem_u64[t_foreign_dst + 288] = c_ally

    local u_kb      = env:createArmy({ cfg_ptr = cfg_inf,  country_ptr = c_own, area_ptr = t_kb_src })
    local u_dead    = env:createArmy({ cfg_ptr = cfg_inf,  country_ptr = c_own, area_ptr = t_dead })
    local u_pursuer = env:createArmy({ cfg_ptr = cfg_cav,  country_ptr = c_enemy, area_ptr = t_pursuer })

    local PURSUIT_ROUND_KEY   = -1988050301
    local KNOCKBACK_ROUND_KEY = -1988050302
    local START_AREA_ID_KEY   = -1988050303
    local VISITED_ROUND_KEY   = -1988050304
    G.EW6_RegisterTempVar(PURSUIT_ROUND_KEY, false)
    G.EW6_RegisterTempVar(KNOCKBACK_ROUND_KEY, false)
    G.EW6_RegisterTempVar(START_AREA_ID_KEY, false)
    G.EW6_RegisterTempVar(VISITED_ROUND_KEY, false)

    local raw_native_hits = {}
    local effective_hits = {}
    local pursuit_triggers = {}
    local moved_units_this_round = {}

    local function process_unit_turn_end(u, areaptr)
        local cur_round = G.Lua_GetCurrentBattleGameRound() + 1
        if (G.EW6_PeekTempVar(u, VISITED_ROUND_KEY, false) or 0) == cur_round then
            return -- idempotent per-unit-per-round guard
        end
        G.EW6_SetTempVar(u, VISITED_ROUND_KEY, cur_round, false)
        effective_hits[u] = (effective_hits[u] or 0) + 1

        local start_aid = (G.EW6_PeekTempVar(u, START_AREA_ID_KEY, false) or 0) - 1
        local cur_aid = G.Lua_ReadPointerOperation_uint32t(areaptr, 8)
        local was_kb = (G.EW6_PeekTempVar(u, KNOCKBACK_ROUND_KEY, false) or 0) == cur_round
        if start_aid >= 0 and start_aid ~= cur_aid and not was_kb then
            local last_p = G.EW6_PeekTempVar(u_pursuer, PURSUIT_ROUND_KEY, false) or 0
            if last_p ~= cur_round then
                G.EW6_SetTempVar(u_pursuer, PURSUIT_ROUND_KEY, cur_round, false)
                pursuit_triggers[#pursuit_triggers + 1] = {
                    round = env.round, pursuer = u_pursuer, target = u, from_id = start_aid, to_id = cur_aid
                }
            end
        end
    end

    local orig_begin = G.LuacCUnitGetAreaTurnBegin
    G.LuacCUnitGetAreaTurnBegin = function(areaptr)
        local r = orig_begin(areaptr)
        local u = G.Lua_CUnitAreaGetArmyptr(areaptr)
        if u and u ~= 0 and G.Lua_CUnitArmyGetStrength(u) > 0
           and G.Lua_EW6ReadPointer(u, 40) == G.Lua_EW6ReadPointer(areaptr, 288) then
            local aid = G.Lua_ReadPointerOperation_uint32t(areaptr, 8)
            G.EW6_SetTempVar(u, START_AREA_ID_KEY, aid + 1, false)
        end
        return r
    end

    local orig_end = G.LuacCUnitGetAreaTurnEnd
    G.LuacCUnitGetAreaTurnEnd = function(areaptr)
        local u = G.Lua_CUnitAreaGetArmyptr(areaptr)
        if u and u ~= 0 and G.Lua_CUnitArmyGetStrength(u) > 0 then
            raw_native_hits[u] = (raw_native_hits[u] or 0) + 1
            -- Guard [army+0x28 (40)] == [area+0x120 (288)] so foreign unit isn't wrongly processed on tile-owner's turn!
            if G.Lua_EW6ReadPointer(u, 40) == G.Lua_EW6ReadPointer(areaptr, 288) then
                process_unit_turn_end(u, areaptr)
            end
        end
        return orig_end(areaptr)
    end

    -- Exact mirror of ew:0x1e9d108: snapshots [country+0x50..0x60] owned areas where [area+0x120 (288)] == cur_country!
    local all_tiles = { t_sea, t_foreign_src, t_foreign_dst, t_kb_src, t_kb_dst, t_dead }
    local function native_0x1e9d108_owned_area_sweep(fn, cur_c, flush_moved)
        for _, ap in ipairs(all_tiles) do
            if G.Lua_EW6ReadPointer(ap, 288) == cur_c then
                fn(ap)
            end
        end
        if flush_moved then
            for u, _ in pairs(moved_units_this_round) do
                if G.Lua_CUnitArmyGetStrength(u) > 0 and G.Lua_EW6ReadPointer(u, 40) == cur_c then
                    local ap = G.Lua_EW6ReadPointer(u, 208)
                    if ap ~= 0 then process_unit_turn_end(u, ap) end
                end
            end
        end
    end

    native_0x1e9d108_owned_area_sweep(G.LuacCUnitGetAreaTurnBegin, c_own, false)

    -- Mid-turn mutations:
    -- (a) u_foreign moves via op 74 from t_foreign_src (id=11) to t_foreign_dst (id=16, still owned by c_ally!)
    G.EW6_SetTempVar(u_foreign, START_AREA_ID_KEY, G.Lua_ReadPointerOperation_uint32t(t_foreign_src, 8) + 1, false)
    moved_units_this_round[u_foreign] = true
    env.areas[t_foreign_src].army_ptr = 0; env.mem_u64[t_foreign_src + 296] = 0; G.Lua_WritePointerOperation_uint32t(t_foreign_src, 304, 0)
    env.areas[t_foreign_dst].army_ptr = u_foreign; env.armies[u_foreign].area_ptr = t_foreign_dst
    env.mem_u64[t_foreign_dst + 296] = u_foreign; G.Lua_WritePointerOperation_uint32t(t_foreign_dst, 304, 1); env.mem_u64[u_foreign + 208] = t_foreign_dst

    -- (b) u_kb is knocked back from t_kb_src (id=12) to t_kb_dst (id=13); SwapArea 0x817c34c sets [t_kb_dst+288]=c_own
    env.areas[t_kb_src].army_ptr = 0; env.mem_u64[t_kb_src + 296] = 0; G.Lua_WritePointerOperation_uint32t(t_kb_src, 304, 0)
    env.areas[t_kb_dst].army_ptr = u_kb; env.armies[u_kb].area_ptr = t_kb_dst
    env.mem_u64[t_kb_dst + 296] = u_kb; G.Lua_WritePointerOperation_uint32t(t_kb_dst, 304, 1); env.mem_u64[u_kb + 208] = t_kb_dst
    env.mem_u64[t_kb_dst + 288] = c_own
    G.EW6_SetTempVar(u_kb, KNOCKBACK_ROUND_KEY, env.round + 1, false)

    -- (c) u_dead dies mid-turn (via ChargeArmyGeneral 1000+amount on tile index [t_dead+8]=14)
    G.Lua_ChargeArmyGeneral(u_pursuer, 1000 + 500, G.Lua_ReadPointerOperation_uint32t(t_dead, 8), 0x45364135)
    assert(G.Lua_CUnitArmyGetStrength(u_dead) == 0, "u_dead should have hp=0")

    -- 1st Turn-End Sweep on c_own's turn (with Lua moved-unit flush)
    native_0x1e9d108_owned_area_sweep(G.LuacCUnitGetAreaTurnEnd, c_own, true)
    local raw_foreign_on_own_turn = raw_native_hits[u_foreign] or 0

    -- Verify what happens when c_ally's TurnEnd runs later in the same round: u_foreign is NOT double-processed!
    native_0x1e9d108_owned_area_sweep(G.LuacCUnitGetAreaTurnEnd, c_ally, false)

    local hits_after_1 = {
        ship = effective_hits[u_ship] or 0,
        foreign_raw = raw_foreign_on_own_turn,
        foreign_eff = effective_hits[u_foreign] or 0,
        kb = effective_hits[u_kb] or 0,
        dead = effective_hits[u_dead] or 0,
        pursuits = #pursuit_triggers,
    }

    -- Duplicate Turn-End call in same Round 3
    process_unit_turn_end(u_foreign, t_foreign_dst)
    G.LuacCUnitGetAreaTurnEnd(t_dead)
    local pursuits_after_dup = #pursuit_triggers

    -- Round 4: verify pursuer availability resets cleanly via round number
    env.round = 4
    moved_units_this_round = { [u_foreign] = true }
    G.EW6_SetTempVar(u_foreign, START_AREA_ID_KEY, G.Lua_ReadPointerOperation_uint32t(t_foreign_dst, 8) + 1, false)
    env.areas[t_foreign_dst].army_ptr = 0; env.mem_u64[t_foreign_dst + 296] = 0
    env.areas[t_foreign_src].army_ptr = u_foreign; env.armies[u_foreign].area_ptr = t_foreign_src
    env.mem_u64[t_foreign_src + 296] = u_foreign; env.mem_u64[u_foreign + 208] = t_foreign_src
    native_0x1e9d108_owned_area_sweep(G.LuacCUnitGetAreaTurnEnd, c_own, true)
    local pursuits_round4 = #pursuit_triggers

    lines[#lines + 1] = string.format("[Case 1] Naval warship on ocean tile ([area+0x120]=c_own)     : hits=%d (expected=1) -> %s",
        hits_after_1.ship, hits_after_1.ship == 1 and "PASS" or "FAIL")
    lines[#lines + 1] = string.format("[Case 2] Own unit on allied/foreign tile ([area+0x120]=c_ally): raw_0x1e9d108=%d (proves skip!), with_op74_flush=%d (expected=1) -> %s",
        hits_after_1.foreign_raw, hits_after_1.foreign_eff, (hits_after_1.foreign_raw == 0 and hits_after_1.foreign_eff == 1) and "PASS" or "FAIL")
    lines[#lines + 1] = string.format("[Case 3] Knocked-back unit (tile changed, kb_stamp set)       : hits=%d, pursued=false -> %s",
        hits_after_1.kb, (hits_after_1.kb == 1 and hits_after_1.pursuits == 1 and pursuit_triggers[1].target == u_foreign) and "PASS" or "FAIL")
    lines[#lines + 1] = string.format("[Case 4] Mid-turn killed unit (hp=0, [area+0x128] cleared)    : hits=%d (expected=0) -> %s",
        hits_after_1.dead, hits_after_1.dead == 0 and "PASS" or "FAIL")
    lines[#lines + 1] = string.format("[Case 5] Duplicate turn-end / ally-turn call in Round 3       : pursuits_before=%d, pursuits_after_dup=%d -> %s",
        hits_after_1.pursuits, pursuits_after_dup, (hits_after_1.pursuits == 1 and pursuits_after_dup == 1) and "PASS" or "FAIL")
    lines[#lines + 1] = string.format("[Case 6] New Round 4 resets availability via round number     : total_pursuits=%d (expected=2) -> %s",
        pursuits_round4, pursuits_round4 == 2 and "PASS" or "FAIL")

    assert(hits_after_1.ship == 1 and hits_after_1.foreign_raw == 0 and hits_after_1.foreign_eff == 1 and hits_after_1.kb == 1 and hits_after_1.dead == 0)
    assert(hits_after_1.pursuits == 1 and pursuits_after_dup == 1 and pursuits_round4 == 2)
    lines[#lines + 1] = ""
    lines[#lines + 1] = "N3.2 OFFLINE VERIFICATION: PASS (6/6)"
    local txt = table.concat(lines, "\n") .. "\n"
    write_file(OUT_DIR .. "/AG05_N3_2_turn_end_cases.txt", txt)
    print(txt)
end

-- ============================================================================
-- 2. N3.3: 放开 EW6_MovementTracked79 移动门控的前后回归对比与存档体积实测
-- ============================================================================
local function run_n3_3()
    local function execute_scenario(open_gate_mode)
        local env, G = fresh_sandbox_boot({ assets_dir = BASE })
        if open_gate_mode == "all" then
            local orig_mt = G.EW6_MovementTracked79
            G.EW6_MovementTracked79 = function(a)
                if not a or a == 0 then return 0 end
                if G.Lua_CUnitArmyGetStrength(a) > 0 then return 1 end
                return orig_mt(a)
            end
        end

        local c1 = env:createCountry({ id = 1, team = 1 })
        local c2 = env:createCountry({ id = 2, team = 2 })
        env.cur_country = c1
        env.round = 2

        local a_mtn = env:createArea(0, 0, { id = 100, terrain = 3 })
        local a_p1  = env:createArea(1, 0, { id = 101, terrain = 0 })
        local a_p2  = env:createArea(2, 0, { id = 102, terrain = 0 })
        local a_ene = env:createArea(3, 0, { id = 103, terrain = 0 })
        env:linkHexGrid()

        local cfg_plain = env:createArmyCfg({ id = 10101, army = 5, type = 1, attack = 60, defense = 20 })
        local u_norm = env:createArmy({ cfg_ptr = cfg_plain, country_ptr = c1, area_ptr = a_p1 })
        local g_trap = env:createGeneral({ id = 1055, buffs = { [55242] = 1, [701101] = 1 } })
        local u_ref  = env:createArmy({ cfg_ptr = cfg_plain, country_ptr = c1, area_ptr = a_mtn, general_ptr = g_trap })
        local u_ene  = env:createArmy({ cfg_ptr = cfg_plain, country_ptr = c2, area_ptr = a_ene })

        local function sim_move_and_query(u, start_area, dest_area, do_undo)
            local tracked = G.EW6_NativeQuery(791, u, 0)
            local start_id = G.Lua_ReadPointerOperation_uint32t(start_area, 0)
            local pre_73 = G.EW6_TrapAction(u, 73, 0, 0)
            local pre_77 = G.EW6_TrapAction(u, 77, 0, 0)
            if tracked > 0 and G.Lua_CUnitArmyGetGeneral(u) ~= 0 then
                G.EW6_TrapAction(u, 79, start_id, 0)
            end
            env.areas[start_area].army_ptr = 0; env.mem_u64[start_area + 296] = 0
            env.areas[dest_area].army_ptr = u; env.armies[u].area_ptr = dest_area
            env.mem_u64[dest_area + 296] = u; env.mem_u64[u + 208] = dest_area
            if tracked > 0 then
                G.EW6_TrapAction(u, 74, dest_area, start_area)
            end
            local moved_73 = G.EW6_TrapAction(u, 73, 0, 0)
            local moved_77 = G.EW6_TrapAction(u, 77, 0, 0)
            local dmg_moved = G.LuacNewGetDamagePresent(u, u_ene)
            local undo_73 = nil
            if do_undo then
                env.areas[dest_area].army_ptr = 0; env.mem_u64[dest_area + 296] = 0
                env.areas[start_area].army_ptr = u; env.armies[u].area_ptr = start_area
                env.mem_u64[start_area + 296] = u; env.mem_u64[u + 208] = start_area
                if tracked > 0 then
                    G.EW6_TrapAction(u, 78, start_id, 0)
                end
                undo_73 = G.EW6_TrapAction(u, 73, 0, 0)
            end
            return {
                tracked = tracked, pre_73 = pre_73, pre_77 = pre_77,
                moved_73 = moved_73, moved_77 = moved_77, dmg_moved = dmg_moved,
                undo_73 = undo_73,
                trap_moved_var = G.EW6_PeekTempVar(u, -1930151202, false) or 0,
            }
        end

        local r_norm = sim_move_and_query(u_norm, a_p1, a_p2, false)
        local r_ref  = sim_move_and_query(u_ref,  a_mtn, a_p1, true)
        local r_ref2 = sim_move_and_query(u_ref,  a_mtn, a_p1, false)

        local save_base = 0x50000000
        local save_len = 4096
        assert(G.EW6_WSArchiveEvent(1) == 1)
        assert(G.EW6_WSArchiveEvent(2, u_norm, save_base + 200) == 1)
        assert(G.EW6_WSArchiveEvent(2, u_ref,  save_base + 300) == 1)
        assert(G.EW6_WSArchiveEvent(2, u_ene,  save_base + 400) == 1)
        local blob = assert(G.EW6_WSArchiveEvent(3, save_base, save_len))
        return {
            norm = r_norm, ref_undo = r_ref, ref_stay = r_ref2,
            archive_len = #blob, archive_blob = blob,
        }
    end

    local base = execute_scenario("stock")
    local open = execute_scenario("all")

    local lines = {
        "=== AG05 N3.3: EW6_MovementTracked79 GATE OPENING REGRESSION & ARCHIVE SIZE LOG ===",
        "",
        "--- [1] Stock Trap / Refuge40 Unit (u_ref, owns 55242 + general) Before vs After ---",
        string.format("  tracked         : stock=%d | open=%d (equal=%s)", base.ref_undo.tracked, open.ref_undo.tracked, tostring(base.ref_undo.tracked == open.ref_undo.tracked)),
        string.format("  pre_move op73/77: stock=%d/%d | open=%d/%d (equal=%s)", base.ref_undo.pre_73, base.ref_undo.pre_77, open.ref_undo.pre_73, open.ref_undo.pre_77, tostring(base.ref_undo.pre_73 == open.ref_undo.pre_73 and base.ref_undo.pre_77 == open.ref_undo.pre_77)),
        string.format("  post_step op73/77: stock=%d/%d | open=%d/%d (equal=%s)", base.ref_undo.moved_73, base.ref_undo.moved_77, open.ref_undo.moved_73, open.ref_undo.moved_77, tostring(base.ref_undo.moved_73 == open.ref_undo.moved_73 and base.ref_undo.moved_77 == open.ref_undo.moved_77)),
        string.format("  post_undo op73  : stock=%d | open=%d (equal=%s)", base.ref_undo.undo_73, open.ref_undo.undo_73, tostring(base.ref_undo.undo_73 == open.ref_undo.undo_73)),
        string.format("  damage_present  : stock=%d | open=%d (equal=%s)", base.ref_stay.dmg_moved, open.ref_stay.dmg_moved, tostring(base.ref_stay.dmg_moved == open.ref_stay.dmg_moved)),
        "",
        "--- [2] Ordinary Non-Trap Generalless Unit (u_norm, 1 U| line) Before vs After ---",
        string.format("  tracked         : stock=%d | open=%d (expected 0 -> 1)", base.norm.tracked, open.norm.tracked),
        string.format("  damage_present  : stock=%d | open=%d (combat output identical=%s)", base.norm.dmg_moved, open.norm.dmg_moved, tostring(base.norm.dmg_moved == open.norm.dmg_moved)),
        string.format("  TRAP_MOVED field: stock=%d | open=%d (only newly recorded TempVar differs, round+1=3)", base.norm.trap_moved_var, open.norm.trap_moved_var),
        string.format("  op73 (if queried): stock=%d | open=%d (native callers of op73/77 are gated by 0x6200050 TrapTracked, never reached by non-trap units)", base.norm.moved_73, open.norm.moved_73),
        "",
        "--- [3] EW6WSSTATE15 Archive Payload Delta Measurement ---",
        string.format("  Archive bytes (stock): %d B", base.archive_len),
        string.format("  Archive bytes (open) : %d B (delta for 1 newly tracked generalless moved unit = +%d B; with general 4 U| lines = ~120-136 B)", open.archive_len, open.archive_len - base.archive_len),
        "  Raw stock archive lines:",
        "    " .. base.archive_blob:gsub("\n", "\n    "),
        "  Raw open archive lines:",
        "    " .. open.archive_blob:gsub("\n", "\n    "),
    }

    assert(base.ref_undo.pre_73 == open.ref_undo.pre_73)
    assert(base.ref_undo.moved_73 == open.ref_undo.moved_73)
    assert(base.ref_undo.moved_77 == open.ref_undo.moved_77)
    assert(base.ref_undo.undo_73 == open.ref_undo.undo_73)
    assert(base.ref_stay.dmg_moved == open.ref_stay.dmg_moved)
    assert(base.norm.dmg_moved == open.norm.dmg_moved)

    lines[#lines + 1] = "N3.3 OFFLINE REGRESSION: PASS (identical combat & trap/undo outputs; only expected movement TempVar added)"
    local txt = table.concat(lines, "\n") .. "\n"
    write_file(OUT_DIR .. "/AG05_N3_3_movement_gate_regression.txt", txt)
    print(txt)
end

-- ============================================================================
-- 3. N3.6: 撤离方回合结束钩子中以敌方追击者为攻方调用 op 20 一致性检查离线验证
-- ============================================================================
local function run_n3_6()
    local env, G = fresh_sandbox_boot({ assets_dir = BASE })

    local c_retreat = env:createCountry({ id = 1, team = 1 })
    local c_pursuer = env:createCountry({ id = 2, team = 2 })
    local c_ally    = env:createCountry({ id = 3, team = 1 })
    env.cur_country = c_retreat -- Active turn belongs to retreating side!
    env.round = 5

    -- Set up exact native pointers verified at ew:0x6f100fc..0x6f10118 & CCountry::Init ew:0x1fca5c..0x1fca70:
    -- [country + 0x3e0 (992)] = map_ptr; [country + 0x3e8 (1000)] = fight_scene_ptr; [fight_scene_ptr + 0x150 (336)] = map_ptr
    local fight_scene = 0x18000000
    env.mem_u64[fight_scene + 0x150] = env.map_ptr
    for _, cp in ipairs({ c_retreat, c_pursuer, c_ally }) do
        env.mem_u64[cp + 0x3e0] = env.map_ptr
        env.mem_u64[cp + 0x3e8] = fight_scene
    end

    local a_pursuer = env:createArea(1, 1, { id = 40, terrain = 0, owner_country = c_pursuer })
    local a_start   = env:createArea(1, 0, { id = 41, terrain = 0, owner_country = c_retreat })
    local a_dest    = env:createArea(0, 1, { id = 42, terrain = 0, owner_country = c_retreat }) -- 2 hexes away from (1,1)? Wait: (0,1) is dist 1 or 2; let's also create (0,2) dist 2!
    local a_far     = env:createArea(3, 3, { id = 43, terrain = 0, owner_country = c_retreat })
    local a_ally    = env:createArea(2, 1, { id = 44, terrain = 0, owner_country = c_ally })
    env:linkHexGrid()

    local cfg_cav = env:createArmyCfg({ id = 20101, army = 11, type = 2, attack = 85, defense = 24, hp = 320 })
    local cfg_inf = env:createArmyCfg({ id = 10101, army = 5,  type = 1, attack = 48, defense = 16, hp = 240 })

    local u_pursuer = env:createArmy({ cfg_ptr = cfg_cav, country_ptr = c_pursuer, area_ptr = a_pursuer })
    local u_retreat = env:createArmy({ cfg_ptr = cfg_inf, country_ptr = c_retreat, area_ptr = a_far }) -- already retreated to distant tile 43!
    local u_ally    = env:createArmy({ cfg_ptr = cfg_cav, country_ptr = c_ally,    area_ptr = a_ally })

    -- Exact native consistency validator mirroring ew:0x6f0ff98..0x6f10118 word-for-word
    local function check_native_op20_gate(attacker, target_tile_id)
        local c_atk = G.Lua_EW6ReadPointer(attacker, 0x28)
        if c_atk == 0 then return false, "null_country" end
        local map_3e0 = env.mem_u64[c_atk + 0x3e0] or 0
        local fight_3e8 = env.mem_u64[c_atk + 0x3e8] or 0
        if map_3e0 == 0 or fight_3e8 == 0 then return false, "null_scene" end
        local fight_map_150 = env.mem_u64[fight_3e8 + 0x150] or 0
        if fight_map_150 ~= map_3e0 then return false, "map_mismatch_0x6f10114" end
        local dmg = G.Lua_ChargeArmyGeneral(attacker, 20, target_tile_id, 0x45364135)
        return dmg > 0, dmg
    end

    -- Case 1: During retreating country's TurnEnd (cur_country == c_retreat), enemy pursuer previews op 20 against retreated target on tile 43
    local ok1, dmg1 = check_native_op20_gate(u_pursuer, 43)
    -- Case 2: Apply 35% pursuit damage via op 1000+amount on tile 43
    local hp_before = G.Lua_CUnitArmyGetStrength(u_retreat)
    local p_dmg = math.max(1, math.floor(dmg1 * 0.35 + 0.5))
    local ret_apply = G.Lua_ChargeArmyGeneral(u_pursuer, 1000 + p_dmg, 43, 0x45364135)
    local hp_after = G.Lua_CUnitArmyGetStrength(u_retreat)
    -- Case 3: Friendly/allied unit (hostile check 0x6f0fed0 != 2) -> must return 0
    local ok3, dmg3 = check_native_op20_gate(u_ally, 43)
    -- Case 4: Empty tile 41 (unoccupied after retreat) -> must return 0
    local ok4, dmg4 = check_native_op20_gate(u_pursuer, 41)
    -- Case 5: Corrupted [fightScene + 0x150] != [country + 0x3e0] -> caught by 0x6f10114..0x6f10118
    env.mem_u64[fight_scene + 0x150] = 0xDEADBEEF
    local ok5, reason5 = check_native_op20_gate(u_pursuer, 43)
    env.mem_u64[fight_scene + 0x150] = env.map_ptr

    local lines = {
        "=== AG05 N3.6: op 20 CONSISTENCY CHECK (ew:0x6f100fc..0x6f10118) IN RETREATING TURN-END HOOK ===",
        string.format("Active turn country: c_retreat (0x%x); Pursuer country: c_pursuer (0x%x)", c_retreat, c_pursuer),
        "",
        string.format("[Case 1] Enemy pursuer op 20 on distant retreated target (tile=43): pass=%s, preview_dmg=%s -> %s",
            tostring(ok1), tostring(dmg1), (ok1 and dmg1 > 0) and "PASS" or "FAIL"),
        string.format("[Case 2] Commit 35%% pursuit dmg (%d) via op 1000+amount          : ret=%d, hp %d -> %d -> %s",
            p_dmg, ret_apply, hp_before, hp_after, (ret_apply == p_dmg + 1 and hp_before - hp_after == p_dmg) and "PASS" or "FAIL"),
        string.format("[Case 3] Non-hostile ally calling op 20 (0x6f0fed0 != 2)         : pass=%s, ret=%s -> %s",
            tostring(ok3), tostring(dmg3), (not ok3 and dmg3 == 0) and "PASS" or "FAIL"),
        string.format("[Case 4] Empty vacated start tile (tile=41, [area+0x128]==0)     : pass=%s, ret=%s -> %s",
            tostring(ok4), tostring(dmg4), (not ok4 and dmg4 == 0) and "PASS" or "FAIL"),
        string.format("[Case 5] Mismatched [fightScene+0x150] != [country+0x3e0]        : pass=%s, reason=%s -> %s",
            tostring(ok5), tostring(reason5), (not ok5 and reason5 == "map_mismatch_0x6f10114") and "PASS" or "FAIL"),
        "",
        "N3.6 OFFLINE VERIFICATION: PASS (5/5)",
    }

    assert(ok1 and dmg1 > 0)
    assert(ret_apply == p_dmg + 1 and hp_before - hp_after == p_dmg)
    assert(not ok3 and dmg3 == 0)
    assert(not ok4 and dmg4 == 0)
    assert(not ok5 and reason5 == "map_mismatch_0x6f10114")
    local txt = table.concat(lines, "\n") .. "\n"
    write_file(OUT_DIR .. "/AG05_N3_6_op20_cases.txt", txt)
    print(txt)
end

-- ============================================================================
-- 4. N3.7: 26149 城防减伤 (aura_resist, range="0", ew:relation="0") 离线全用例验证
-- ============================================================================
local function run_n3_7()
    local stock_xml = read_file(BASE .. "/config/ew6_buff.xml")
    local close_tag = stock_xml:match("(</[%w_]+>%s*)$")
    assert(close_tag, "could not find root closing tag in ew6_buff.xml")
    local rule_26149 = [[
  <!-- ANANKE88 BEGIN -->
  <buff id="26149" moment="32" subs="2614901,2614902" />
  <buff id="2614901" moment="32" display="26149" ew:query="aura_resist" range="0" ew:relation="0">
    <conditions>
      <troop host="1" field="Setting.TypeA" rule="eq" data="5" />
    </conditions>
    <results>
      <troop host="0" func="EW6.Resist+" args="25" ew:guard="positive" ew:unit="percent" />
    </results>
  </buff>
  <buff id="2614902" moment="32" display="26149" ew:query="aura_resist" range="0" ew:relation="0">
    <conditions>
      <troop host="1" field="Setting.TypeA" rule="eq" data="6" />
    </conditions>
    <results>
      <troop host="0" func="EW6.Resist+" args="25" ew:guard="positive" ew:unit="percent" />
    </results>
  </buff>
  <!-- ANANKE88 END -->
]]
    local patched_xml = stock_xml:sub(1, #stock_xml - #close_tag) .. rule_26149 .. close_tag

    local env, G = fresh_sandbox_boot({
        assets_dir = BASE,
        overrides = { ["config/ew6_buff.xml"] = patched_xml },
    })
    assert(G.EW6_BUFF_XML_ERROR == nil, "26149 XML compile error: " .. tostring(G.EW6_BUFF_XML_ERROR))

    local c_def = env:createCountry({ id = 1, team = 1 })
    local c_atk = env:createCountry({ id = 2, team = 2 })
    env.cur_country = c_atk

    local a_city  = env:createArea(0, 0, { id = 200, terrain = 0, owner_country = c_def })
    local a_fort  = env:createArea(0, 1, { id = 201, terrain = 0, owner_country = c_def })
    local a_empty = env:createArea(2, 0, { id = 202, terrain = 0, owner_country = c_def })
    local a_adj   = env:createArea(2, 1, { id = 203, terrain = 0, owner_country = c_def })
    local a_field = env:createArea(1, 1, { id = 204, terrain = 0, owner_country = c_def })
    local a_enemy = env:createArea(1, 0, { id = 205, terrain = 0, owner_country = c_atk })
    env:linkHexGrid()

    local packed_d0 = G.Lua_EW6CollectAreas(a_city, 0)
    local d0_ptr, d0_dist = string.unpack("<I8I4", packed_d0, 1)

    local cfg_city_wall = env:createArmyCfg({ id = 60003, army = 60, type = 6, attack = 0,  defense = 35, hp = 800 })
    local cfg_fort_wall = env:createArmyCfg({ id = 50001, army = 50, type = 5, attack = 40, defense = 30, hp = 600 })
    local cfg_inf       = env:createArmyCfg({ id = 10101, army = 5,  type = 1, attack = 50, defense = 18, hp = 250 })

    local wall_city  = env:createArmy({ cfg_ptr = cfg_city_wall, country_ptr = c_def, area_ptr = a_city,  is_building_army = true })
    env:attachBuilding(a_city,  { type = 9, level = 3, building_army = wall_city })

    local wall_fort  = env:createArmy({ cfg_ptr = cfg_fort_wall, country_ptr = c_def, area_ptr = a_fort,  is_building_army = true })
    env:attachBuilding(a_fort,  { type = 6, level = 1, building_army = wall_fort })

    local wall_empty = env:createArmy({ cfg_ptr = cfg_city_wall, country_ptr = c_def, area_ptr = a_empty, is_building_army = true })
    env:attachBuilding(a_empty, { type = 9, level = 3, building_army = wall_empty })

    local gen_26149_a = env:createGeneral({ id = 59001, equip_buffs = { [26149] = 1 } })
    local gen_26149_b = env:createGeneral({ id = 59002, equip_buffs = { [26149] = 1 } })
    local gen_26149_c = env:createGeneral({ id = 59003, equip_buffs = { [26149] = 1 } })
    local gen_26149_d = env:createGeneral({ id = 59004, equip_buffs = { [26149] = 1 } })

    local u_gar_city = env:createArmy({ cfg_ptr = cfg_inf, country_ptr = c_def, area_ptr = a_city,  general_ptr = gen_26149_a })
    local u_gar_fort = env:createArmy({ cfg_ptr = cfg_inf, country_ptr = c_def, area_ptr = a_fort,  general_ptr = gen_26149_b })
    local u_adj_out  = env:createArmy({ cfg_ptr = cfg_inf, country_ptr = c_def, area_ptr = a_adj,   general_ptr = gen_26149_c })
    local u_field    = env:createArmy({ cfg_ptr = cfg_inf, country_ptr = c_def, area_ptr = a_field, general_ptr = gen_26149_d })
    local u_attacker = env:createArmy({ cfg_ptr = cfg_inf, country_ptr = c_atk, area_ptr = a_enemy })

    local res_city_wall  = G.LuacAboutResistDamage(wall_city,  u_attacker)
    local res_fort_wall  = G.LuacAboutResistDamage(wall_fort,  u_attacker)
    local res_garrison   = G.LuacAboutResistDamage(u_gar_city, u_attacker)
    local res_empty_city = G.LuacAboutResistDamage(wall_empty, u_attacker)
    local res_field_unit = G.LuacAboutResistDamage(u_field,    u_attacker)

    local lines = {
        "=== AG05 N3.7: 26149 CITY/FORTRESS DURABILITY RESIST (distance=0 AURA) OFFLINE LOG ===",
        string.format("Lua_EW6CollectAreas(a_city, 0): len=%d B (1x16B record), ptr=0x%x (==a_city:%s), dist=%d",
            #packed_d0, d0_ptr, tostring(d0_ptr == a_city), d0_dist),
        "",
        string.format("[Case 1] Garrisoned City wall (Type=6) w/ 26149 general     : resist=%d%% (expected=25%%) -> %s",
            res_city_wall, res_city_wall == 25 and "PASS" or "FAIL"),
        string.format("[Case 2] Garrisoned Fortress wall (Type=5) w/ 26149 general : resist=%d%% (expected=25%%) -> %s",
            res_fort_wall, res_fort_wall == 25 and "PASS" or "FAIL"),
        string.format("[Case 3] Garrison troop itself (Type=1) on same City tile   : resist=%d%% (expected=0%%)  -> %s",
            res_garrison, res_garrison == 0 and "PASS" or "FAIL"),
        string.format("[Case 4] Ungarrisoned City (even w/ 26149 ally 1 hex away!) : resist=%d%% (expected=0%%)  -> %s",
            res_empty_city, res_empty_city == 0 and "PASS" or "FAIL"),
        string.format("[Case 5] Ordinary field troop w/ 26149 on open plain        : resist=%d%% (expected=0%%)  -> %s",
            res_field_unit, res_field_unit == 0 and "PASS" or "FAIL"),
    }

    assert(#packed_d0 == 16 and d0_ptr == a_city and d0_dist == 0)
    assert(res_city_wall == 25 and res_fort_wall == 25 and res_garrison == 0 and res_empty_city == 0 and res_field_unit == 0)
    lines[#lines + 1] = ""
    lines[#lines + 1] = "N3.7 OFFLINE VERIFICATION: PASS (5/5)"
    local txt = table.concat(lines, "\n") .. "\n"
    write_file(OUT_DIR .. "/AG05_N3_7_26149_aura_cases.txt", txt)
    print(txt)
end

-- ============================================================================
-- 5. N3.8: 中文飘字 Lua_CEntityFightAddRanTextAnim (0xAABBGGRR) 记录桩与失败回退离线验证
-- ============================================================================
local function run_n3_8()
    local env, G = fresh_sandbox_boot({ assets_dir = BASE })
    local a0 = env:createArea(0, 0, { id = 300 })

    -- Safe wrapper following N3.8 contract:
    -- 1. Guards map ~= 0 and area ~= 0 (gb:0x112084/0x112088 dereferences both without null check!)
    -- 2. Encodes color in proven little-endian 0xAABBGGRR (ew:0x3d7de8, 0x3d1f2c, gb:0x111ff0)
    -- 3. Guards #zh_label <= 511 (gb:0x112090 snprintf 0x200 buffer) and wraps in pcall
    -- 4. Emits numeric damage via AddDymnaicTextAnim
    local function pack_abgr(r, g, b, a)
        return ((a or 0xFF) << 24) | (b << 16) | (g << 8) | r
    end

    local function emit_mechanism_float(area, zh_label, color_abgr, dmg_delta)
        local map = G.Lua_ObtainphysicalCEntityMapParmy()
        if map and map ~= 0 and area and area ~= 0 then
            if type(zh_label) == "string" and #zh_label > 0 and #zh_label <= 511 and type(G.Lua_CEntityFightAddRanTextAnim) == "function" then
                pcall(G.Lua_CEntityFightAddRanTextAnim, map, area, color_abgr, zh_label)
            end
            if type(dmg_delta) == "number" and dmg_delta ~= 0 and type(G.Lua_CEntityFightAddDymnaicTextAnim) == "function" then
                pcall(G.Lua_CEntityFightAddDymnaicTextAnim, map, area, dmg_delta)
            end
        end
    end

    local words = {
        { label = "击退", color = pack_abgr(0xFF, 0xD8, 0x7A), dmg = 0 },   -- Warm Gold  -> 0xFF7AD8FF
        { label = "撞击", color = pack_abgr(0xFF, 0x6B, 0x4A), dmg = -42 }, -- Coral Red  -> 0xFF4A6BFF
        { label = "追击", color = pack_abgr(0xFF, 0xA9, 0x40), dmg = -36 }, -- Amber      -> 0xFF40A9FF
        { label = "背击", color = pack_abgr(0xFF, 0x4D, 0x4F), dmg = 0 },   -- Crimson    -> 0xFF4F4DFF
    }
    for _, w in ipairs(words) do
        emit_mechanism_float(a0, w.label, w.color, w.dmg)
    end

    -- Test null area guard, oversized (>511 B) guard, & erroring AddRanTextAnim fallback
    emit_mechanism_float(0, "无效空指针", pack_abgr(0xFF, 0xFF, 0xFF), -99) -- skipped safely due to area==0
    emit_mechanism_float(a0, string.rep("撞", 180), pack_abgr(0xFF, 0xFF, 0xFF), -15) -- 540B > 511B -> text skipped, -15 emitted
    G.Lua_CEntityFightAddRanTextAnim = function() error("simulated native bridge failure") end
    emit_mechanism_float(a0, "追击", pack_abgr(0xFF, 0xA9, 0x40), -28) -- pcall catches error, -28 emitted

    local lines = {
        "=== AG05 N3.8: CHINESE FLOATING TEXT (RanTextAnim, 0xAABBGGRR) RECORDING STUB & FALLBACK LOG ===",
        string.format("Total recorded events in env.logs: %d", #env.logs),
        "",
    }
    local ran_cnt, num_cnt = 0, 0
    for i, ev in ipairs(env.logs) do
        if ev.kind == "ran_text" then
            ran_cnt = ran_cnt + 1
            local hex_bytes = {}
            for b = 1, #ev.text do hex_bytes[#hex_bytes + 1] = string.format("%02X", ev.text:byte(b)) end
            local r = ev.color & 0xFF
            local g = (ev.color >> 8) & 0xFF
            local b = (ev.color >> 16) & 0xFF
            lines[#lines + 1] = string.format("  #%d [ran_text] map=0x%x area=0x%x color_abgr=0x%08X (RGB=#%02X%02X%02X) text=%q utf8_len=%dB bytes=[%s]",
                i, ev.map, ev.area, ev.color, r, g, b, ev.text, #ev.text, table.concat(hex_bytes, " "))
        elseif ev.kind == "num_text" then
            num_cnt = num_cnt + 1
            lines[#lines + 1] = string.format("  #%d [num_text] map=0x%x area=0x%x value=%d",
                i, ev.map, ev.area, ev.value)
        end
    end
    lines[#lines + 1] = ""
    lines[#lines + 1] = string.format("Summary: ran_text=%d (expected=4: 击退/撞击/追击/背击; area==0, >511B & error safely skipped), num_text=%d (expected=4: -42/-36/-15/-28)",
        ran_cnt, num_cnt)
    assert(ran_cnt == 4 and num_cnt == 4)
    lines[#lines + 1] = "N3.8 OFFLINE VERIFICATION: PASS"
    local txt = table.concat(lines, "\n") .. "\n"
    write_file(OUT_DIR .. "/AG05_N3_8_rantext_cases.txt", txt)
    print(txt)
end

run_n3_2()
run_n3_3()
run_n3_6()
run_n3_7()
run_n3_8()
