-- tools/run_ag09_n1_3_lua_worker.lua
-- 补充工单 09 N1.3.1 & 工单 05 N5.4 / N5.5#4：
-- 由真实 /usr/bin/lua5.3 进程执行 src/lua/ananke88_knockback.lua，
-- 通过标准输入/输出管道 RPC 直接调用父进程 Unicorn 中的原版 libgreenbox.so (0x00348800 / 0x00847000)
-- 与补丁① libeuropean-war-6w.so (0x01ddf0dc -> 0x0817c000 -> 0x08195400 -> 0x0817c2d8)，
-- 同时与 tests/offline_harness/ew6_offline_env.lua 做同批用例逐例一致性比对。

package.path = table.concat({
    "src/lua/?.lua",
    "tests/offline_harness/?.lua",
    package.path,
}, ";")

local CFG_BASE = require("ANANKE88_config")
local KB_MOD   = require("ananke88_knockback")
local OFFLINE  = require("ew6_offline_env")

local function deep_copy(t)
    if type(t) ~= "table" then return t end
    local r = {}
    for k, v in pairs(t) do r[k] = deep_copy(v) end
    return r
end

local function rpc(cmd)
    io.stdout:write(cmd .. "\n")
    io.stdout:flush()
    local line = io.stdin:read("*l")
    if not line then
        error("Unicorn RPC pipe closed unexpectedly on: " .. tostring(cmd))
    end
    return line
end

local function parse_u64(s)
    if not s then return 0 end
    if s:sub(1, 2) == "0x" or s:sub(1, 2) == "0X" then
        return tonumber(s) or math.tointeger(s) or 0
    end
    return math.tointeger(s) or tonumber(s) or 0
end

local function make_unicorn_env_table(cfg_override)
    local cfg = deep_copy(CFG_BASE)
    if cfg_override then
        for k, v in pairs(cfg_override) do
            if type(v) == "table" and type(cfg[k]) == "table" then
                for kk, vv in pairs(v) do cfg[k][kk] = vv end
            else
                cfg[k] = v
            end
        end
    end

    local refuge_steps = {}
    local ran_texts = {}
    local dyn_nums = {}
    local morale_adds = {}

    local G = {}

    -- 真实桥接 1：Unicorn 执行 libgreenbox.so 0x00348800 (Lua_EW6ReadPointer)
    G.Lua_EW6ReadPointer = function(base_ptr, offset)
        local resp = rpc(string.format("READ_PTR 0x%x %d", base_ptr, offset))
        return parse_u64(resp)
    end

    -- 对照用非 ReadPointer 接口：模拟 Lua_ReadPointerOperation_uint64t (gb 0x00101b68，不走 0x00348800)
    G.Lua_ReadPointerOperation_uint64t = function(base_ptr, offset)
        local resp = rpc(string.format("READ_U64_DIRECT 0x%x %d", base_ptr, offset))
        return parse_u64(resp)
    end

    -- 真实桥接 2：Unicorn 执行 libgreenbox.so 0x00847000 -> 补丁① libeuropean-war-6w.so SwapArea
    G.Lua_EW6SwapArea = function(army_ptr, dest_ptr, mode)
        local resp = rpc(string.format("SWAP_AREA 0x%x 0x%x %d", army_ptr, dest_ptr, mode))
        return tonumber(resp) or 0
    end

    -- 真实桥接 3：Unicorn 读取 uint32 / 血量 / 调用 ew 0x001f0974 GetBuildingType
    G.Lua_ReadPointerOperation_uint32t = function(base_ptr, offset)
        local resp = rpc(string.format("READ_U32 0x%x %d", base_ptr, offset))
        return tonumber(resp) or 0
    end

    G.Lua_CUnitArmyGetStrength = function(army_ptr)
        local resp = rpc(string.format("GET_HP 0x%x", army_ptr))
        return tonumber(resp) or 0
    end

    G.Lua_CUnitAreaGetBuildingType = function(area_ptr)
        local resp = rpc(string.format("GET_BLDG_TYPE 0x%x", area_ptr))
        return tonumber(resp) or 0
    end

    G.Lua_ChargeArmyGeneral = function(a, op, area_id, magic)
        local resp = rpc(string.format("CHARGE_GEN 0x%x %d %d 0x%x", a, op, area_id, magic))
        return tonumber(resp) or 0
    end

    G.Lua_CUnitArmyAddMorale = function(army_ptr, delta)
        morale_adds[#morale_adds + 1] = { army = army_ptr, delta = delta }
        rpc(string.format("ADD_MORALE 0x%x %d", army_ptr, delta))
        return 1
    end

    G.Lua_ObtainphysicalCEntityMapParmy = function(army_ptr)
        local resp = rpc(string.format("GET_CEMAP 0x%x", army_ptr))
        return parse_u64(resp)
    end

    G.Lua_CEntityFightAddRanTextAnim = function(cemap, area_ptr, color_abgr, text)
        ran_texts[#ran_texts + 1] = { cemap = cemap, area = area_ptr, color = color_abgr, text = text }
        return 1
    end

    G.Lua_CEntityFightAddDymnaicTextAnim = function(cemap, area_ptr, val)
        dyn_nums[#dyn_nums + 1] = { cemap = cemap, area = area_ptr, val = val }
        return 1
    end

    G.EW6_Refuge40 = {
        step = function(army_ptr, from_area, to_area)
            refuge_steps[#refuge_steps + 1] = { army = army_ptr, from = from_area, to = to_area }
        end,
    }

    local inst = KB_MOD.create_instance(G, cfg)
    return inst, G, {
        refuge_steps = refuge_steps,
        ran_texts = ran_texts,
        dyn_nums = dyn_nums,
        morale_adds = morale_adds,
    }
end

-- 同时在 ew6_offline_env.lua 离线桩框架中运行同一场景，核验离线桩与 Unicorn 补丁后 .so 逐例一致（N5.5#4）
local function run_offline_mirror_case(spec)
    local env = OFFLINE.new()
    local c1 = env:createCountry({ id = 1, team = 1 })
    local c2 = env:createCountry({ id = 2, team = 2 })

    local HEX_DIRS = {
        [0] = { 0, -1},
        [1] = { 1, -1},
        [2] = { 1,  0},
        [3] = { 0,  1},
        [4] = {-1,  1},
        [5] = {-1,  0},
    }
    local dir = spec.dir or 1
    local dq, dr = HEX_DIRS[dir][1], HEX_DIRS[dir][2]

    local a_att = env:createArea(0, 0, { id = 1, terrain = 0, sea_flag = 0, owner_country = c1 })
    local a_def = env:createArea(dq, dr, {
        id = 2,
        terrain = 0,
        sea_flag = 0,
        owner_country = c2,
        building_type = spec.target_bldg or 0,
    })
    if (spec.target_bldg or 0) ~= 0 then
        env:attachBuilding(a_def, { type = spec.target_bldg })
    end

    local a_dst = 0
    if not spec.map_edge then
        a_dst = env:createArea(dq * 2, dr * 2, {
            id = 3,
            terrain = spec.dest_terrain or 0,
            sea_flag = spec.dest_sea or 0,
            move_cost = spec.dest_movecost or 12,
            building_type = spec.dest_bldg or 0,
        })
        if (spec.dest_bldg or 0) ~= 0 then
            env:attachBuilding(a_dst, { type = spec.dest_bldg })
        end
    end
    env:linkHexGrid()

    local att_cfg = env:createArmyCfg({
        id = spec.att_setting_id or 845,
        type = 2,
        defense_mode = 4,
        attack = 92,
        defense = 15,
    })
    local def_cfg = env:createArmyCfg({
        id = 801,
        type = 1,
        defense_mode = 2,
        attack = 40,
        defense = 15,
    })
    local att = env:createArmy({ country_ptr = c1, area_ptr = a_att, cfg_ptr = att_cfg, hp = 240 })
    local dfn = env:createArmy({
        country_ptr = c2,
        area_ptr = a_def,
        cfg_ptr = def_cfg,
        hp = (spec.def_hp ~= nil) and spec.def_hp or 200,
    })
    if spec.dest_occupied and a_dst ~= 0 then
        env:createArmy({ country_ptr = c2, area_ptr = a_dst, cfg_ptr = def_cfg, hp = 180 })
    end

    local G_off = {}
    env:installGlobals(G_off)
    -- 对齐预览伤害为 80（与 Unicorn 侧基准一致，便于逐项核对 slam_dmg = 20）
    G_off.Lua_EW6NormalDamage = function() return spec.preview_dmg or 80 end
    G_off.EW6_Refuge40 = { step = function() end }

    local cfg = deep_copy(CFG_BASE)
    if spec.enabled == false then
        cfg.knockback.enabled = false
    end
    local inst = KB_MOD.create_instance(G_off, cfg)
    inst.set_unit_facing(dfn, spec.init_facing or 4)
    local res = inst.resolve_after_battle({
        attacker = att,
        target = dfn,
        is_active_attack = (spec.is_active_attack ~= false),
        is_counter = (spec.is_counter == true),
        target_has_immune88 = (spec.target_immune == true),
        target_facing = spec.init_facing or 4,
    })
    local src_120_after = G_off.Lua_EW6ReadPointer(a_def, 288)
    local dst_120_after = (a_dst ~= 0) and G_off.Lua_EW6ReadPointer(a_dst, 288) or 0
    return res, (src_120_after ~= 0), (dst_120_after ~= 0)
end

local cases = {
    { id = "L1",  desc = "平原近战命中未受阻 -> 推开 1 格、同步 Refuge40、朝向不变、不触发追击", dir = 1, init_facing = 4 },
    { id = "L2",  desc = "背后礁石阻挡 -> 被挡改撞击（1000+20 提交伤害、扣士气 -1、朝向不变、不触发追击）", dir = 1, dest_terrain = 11, dest_sea = 1, init_facing = 4 },
    { id = "L3a", desc = "目标站在城市(9)上 -> 不推也不撞", dir = 1, target_bldg = 9, dest_terrain = 11, dest_sea = 1, init_facing = 2 },
    { id = "L3b", desc = "目标站在要塞(6)上 -> 不推也不撞", dir = 1, target_bldg = 6, init_facing = 2 },
    { id = "L3c", desc = "目标站在大型要塞(7)/海岸要塞(8)上 -> 不推也不撞", dir = 1, target_bldg = 7, init_facing = 2 },
    { id = "L3d", desc = "目标站在港口(3)上 -> 不推也不撞", dir = 1, target_bldg = 3, dest_terrain = 11, dest_sea = 1, init_facing = 2 },
    { id = "L4",  desc = "免疫目标（26108 knockback_immune88，即使背后被挡）-> 连撞击也不吃", dir = 1, dest_terrain = 11, dest_sea = 1, target_immune = true, init_facing = 3 },
    { id = "L5",  desc = "配置开关 knockback.enabled = false -> 既不推也不撞", dir = 1, enabled = false, init_facing = 5 },
    { id = "L6",  desc = "六向推开+朝向保持 dir=0 (N)，守方原朝向=5 推后仍为 5", dir = 0, init_facing = 5 },
    { id = "L7",  desc = "六向推开+朝向保持 dir=1 (NE)，守方原朝向=4 推后仍为 4", dir = 1, init_facing = 4 },
    { id = "L8",  desc = "六向推开+朝向保持 dir=2 (SE)，守方原朝向=3 推后仍为 3", dir = 2, init_facing = 3 },
    { id = "L9",  desc = "六向推开+朝向保持 dir=3 (S)，守方原朝向=2 推后仍为 2", dir = 3, init_facing = 2 },
    { id = "L10", desc = "六向推开+朝向保持 dir=4 (SW)，守方原朝向=1 推后仍为 1", dir = 4, init_facing = 1 },
    { id = "L11", desc = "六向推开+朝向保持 dir=5 (NW)，守方原朝向=0 推后仍为 0", dir = 5, init_facing = 0 },
    { id = "L12", desc = "地图边缘无邻格 ([def+32+dir*8]==0) -> 被挡改撞击", dir = 2, map_edge = true, init_facing = 3 },
    { id = "L13", desc = "目的格已有其他单位占格 -> mode4=0 被挡改撞击（挡路单位不受伤）", dir = 3, dest_occupied = true, init_facing = 1 },
    { id = "L14", desc = "陆军被推向海岸海格 (terrain=1, sea=1) -> mode4=0 被挡改撞击", dir = 4, dest_terrain = 1, dest_sea = 1, init_facing = 2 },
    { id = "L15", desc = "陆军被推向河流格 (terrain=9, sea=0) -> mode4=1, mode5=1 正常推入河流", dir = 5, dest_terrain = 9, dest_sea = 0, init_facing = 0 },
    { id = "L16", desc = "目的格有城市建筑 (dest_bldg=9) -> mode4=0 被挡改撞击", dir = 0, dest_bldg = 9, init_facing = 4 },
    { id = "L17", desc = "反击阶段 (is_counter=true) -> 不触发击退也不触发撞击", dir = 1, is_counter = true, init_facing = 4 },
}

for _, sc in ipairs(cases) do
    local setup_cmd = string.format(
        "SETUP %s dir=%d target_bldg=%d dest_terrain=%d dest_sea=%d dest_bldg=%d dest_occ=%d map_edge=%d def_hp=%d preview=%d",
        sc.id,
        sc.dir or 1,
        sc.target_bldg or 0,
        sc.dest_terrain or 0,
        sc.dest_sea or 0,
        sc.dest_bldg or 0,
        sc.dest_occupied and 1 or 0,
        sc.map_edge and 1 or 0,
        (sc.def_hp ~= nil) and sc.def_hp or 200,
        sc.preview_dmg or 80
    )
    local ptrs_line = rpc(setup_cmd)
    local att_hex, dfn_hex, def_area_hex, dst_area_hex = ptrs_line:match("^(%S+)%s+(%S+)%s+(%S+)%s+(%S+)$")
    local att_ptr = parse_u64(att_hex)
    local dfn_ptr = parse_u64(dfn_hex)
    local _def_area_raw = parse_u64(def_area_hex)
    local _dst_area_raw = parse_u64(dst_area_hex)

    local inst, _G_uc, side = make_unicorn_env_table(
        (sc.enabled == false) and { knockback = { enabled = false } } or nil
    )
    inst.set_unit_facing(dfn_ptr, sc.init_facing or 4)
    local res = inst.resolve_after_battle({
        attacker = att_ptr,
        target = dfn_ptr,
        is_active_attack = (sc.is_active_attack ~= false),
        is_counter = (sc.is_counter == true),
        target_has_immune88 = (sc.target_immune == true),
        target_facing = sc.init_facing or 4,
    })

    local off_res, off_src120_nz, off_dst120_nz = run_offline_mirror_case(sc)
    local parity_ok = (res.outcome == off_res.outcome)
        and (res.pushed == off_res.pushed)
        and (res.slammed == off_res.slammed)
        and (res.mode4_ret == off_res.mode4_ret)
        and (res.mode5_ret == off_res.mode5_ret)
        and (res.slam_dmg == off_res.slam_dmg)
        and (res.morale_delta == off_res.morale_delta)
        and (res.facing_after == off_res.facing_after)

    local ran_label = (#side.ran_texts > 0) and side.ran_texts[1].text or "none"
    local report_cmd = string.format(
        "CASE_DONE id=%s|outcome=%s|pushed=%s|slammed=%s|m4=%s|m5=%s|chg=%s|slam_dmg=%d|morale=%d|f_bef=%s|f_aft=%s|pursuit=%s|refuge=%s|ran=%s|parity=%s|off_src120=%s|off_dst120=%s|line=%s|desc=%s",
        sc.id,
        tostring(res.outcome),
        tostring(res.pushed),
        tostring(res.slammed),
        tostring(res.mode4_ret),
        tostring(res.mode5_ret),
        tostring(res.damage_commit_ret),
        res.slam_dmg or 0,
        res.morale_delta or 0,
        tostring(res.facing_before),
        tostring(res.facing_after),
        tostring(res.pursuit_triggered),
        tostring(res.refuge_synced),
        ran_label,
        tostring(parity_ok),
        tostring(off_src120_nz),
        tostring(off_dst120_nz),
        tostring(res.lua_line),
        sc.desc
    )
    rpc(report_cmd)
end

-- 专项反例测试（工单 08 N0.A#3 & 补充工单 09 N1.3.1 第 4 点）：
-- 验证 swap_area_1hex 严格只接受 Lua_EW6ReadPointer (gb 0x00348800) 返回的指针，拒绝一切非该接口返回的指针！
do
    local ptrs_line = rpc("SETUP L18_GATE dir=1 target_bldg=0 dest_terrain=0 dest_sea=0 dest_bldg=0 dest_occ=0 map_edge=0 def_hp=200 preview=80")
    local _att_hex, dfn_hex, def_area_hex, dst_area_hex = ptrs_line:match("^(%S+)%s+(%S+)%s+(%S+)%s+(%S+)$")
    local dfn_ptr = parse_u64(dfn_hex)
    local def_area_tagged = parse_u64(def_area_hex)
    local dst_area_tagged = parse_u64(dst_area_hex)
    local dst_area_untagged_forged = dst_area_tagged & 0x00FFFFFFFFFFFFFF

    local inst, G_uc = make_unicorn_env_table(nil)

    -- 反例 1：直接传入未经过 Lua_EW6ReadPointer 的 0xB4 带标签指针
    local r1, st1, ln1 = inst.swap_area_1hex(dfn_ptr, dst_area_tagged, false)
    -- 反例 2：传入自行去标签/伪造的 56 位裸地址（数值虽与合法格相同，但未由 Lua_EW6ReadPointer 产出）
    local r2, st2, ln2 = inst.swap_area_1hex(dfn_ptr, dst_area_untagged_forged, false)
    -- 反例 3：传入由 Lua_ReadPointerOperation_uint64t (gb 0x00101b68) 读出的指针（非 gb 0x00348800）
    local via_u64_op = G_uc.Lua_ReadPointerOperation_uint64t(def_area_tagged, 32 + 1 * 8)
    local r3, st3, ln3 = inst.swap_area_1hex(dfn_ptr, via_u64_op, false)
    -- 正例对照：经 Lua_EW6ReadPointer (gb 0x00348800) 读取同一偏移后传入 -> 放行并调用 Unicorn .so 返回 1
    local via_read_ptr = G_uc.Lua_EW6ReadPointer(def_area_tagged, 32 + 1 * 8)
    local r4, st4, ln4 = inst.swap_area_1hex(dfn_ptr, via_read_ptr, false)

    rpc(string.format(
        "GATE_DONE r1=%d:%s@%s|r2=%d:%s@%s|r3=%d:%s@%s|r4=%d:%s@%s",
        r1, st1, ln1,
        r2, st2, ln2,
        r3, st3, ln3,
        r4, st4, ln4
    ))
end

rpc("ALL_DONE")
