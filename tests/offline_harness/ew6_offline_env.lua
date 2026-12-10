-- tests/offline_harness/ew6_offline_env.lua
-- 工单 02 N1 Step 3：Purgatory 12.9 Lua 5.3 离线测试框架（只读桩环境，不修改任何原版文件）。
-- 每个 Lua_* 桩函数均按 libeuropean-war-6w.so / libgreenbox.so 反汇编与 gs_greenbox.lua 实证契约实现。

local M = {}

local function read_file(path)
    local f, err = io.open(path, "rb")
    if not f then error("无法读取文件: " .. tostring(path) .. " (" .. tostring(err) .. ")") end
    local data = f:read("*a")
    f:close()
    return data
end

-- -- ANANKE88 BEGIN: N2.3 proven 12.9 native clockwise 6-neighbor table (ew:0x179c000 & ew:0x1baff8, axial q=col, r=row-(col>>1))
local HEX_DIRS = {
    [0] = { 0, -1}, -- N  (even:  0,-1 | odd:  0,-1)
    [1] = { 1, -1}, -- NE (even: +1,-1 | odd: +1, 0)
    [2] = { 1,  0}, -- SE (even: +1, 0 | odd: +1,+1)
    [3] = { 0,  1}, -- S  (even:  0,+1 | odd:  0,+1)
    [4] = {-1,  1}, -- SW (even: -1, 0 | odd: -1,+1)
    [5] = {-1,  0}, -- NW (even: -1,-1 | odd: -1, 0)
}
-- -- ANANKE88 END

function M.new(opts)
    opts = opts or {}
    local base_dir = opts.assets_dir or "vendor/engine_baseline_12.9/assets"

    local env = {
        assets_dir = base_dir,
        round = 1,
        cur_country = 0,
        map_ptr = 0x10000000,
        elf_bases = {
            ["libeuropean-war-6w.so"] = 0x20000000,
            ["libgreenbox.so"] = 0x30000000,
        },
        next_ptr = 0x10010000,
        mem_u8 = {},
        mem_u16 = {},
        mem_u32 = {},
        mem_u64 = {},
        objects = {},     -- ptr -> table
        areas = {},       -- ptr -> area
        areas_by_qr = {}, -- "q,r" -> area
        -- ANANKE88 BEGIN
        areas_by_id = {}, -- area_id ([area+8]) -> area (ew:0x6f10050..0x6f10078)
        -- ANANKE88 END
        armies = {},      -- ptr -> army
        countries = {},   -- ptr -> country
        generals = {},    -- ptr -> general
        buildings = {},   -- ptr -> building
        cfgs = {},        -- ptr -> cfg
        buff_records = {},-- ptr -> record
        ext_state = {},   -- army_ptr -> { [offset] = val }
        logs = {},        -- event records (anim, text, trace, etc.)
        rng_queue = {},   -- deterministic RNG queue (optional)
        rng_state = 123456789,
        global_flags = {},
        luaglobal_u32 = {},
        commit_ctx = { token = 0, army = 0, enemy = 0, phase = 0 },
        archive_blob = nil,
        custom_files = opts.overrides or {},
        swap_allow_1hex = opts.swap_allow_1hex or false, -- 默认严格模拟原版 12.9 mode 2/3 的 2 格限制
    }

    local function alloc_ptr(kind, obj)
        local p = env.next_ptr
        env.next_ptr = env.next_ptr + 0x1000
        obj.ptr = p
        obj.kind = kind
        env.objects[p] = obj
        return p
    end

    local function write_u8(p, off, v)  env.mem_u8[p + off]  = v & 0xFF end
    local function write_u16(p, off, v) env.mem_u16[p + off] = v & 0xFFFF end
    local function write_u32(p, off, v) env.mem_u32[p + off] = v & 0xFFFFFFFF end
    local function write_u64(p, off, v) env.mem_u64[p + off] = v end

    local function read_u8(p, off)  return env.mem_u8[p + off] or 0 end
    local function read_u16(p, off) return env.mem_u16[p + off] or 0 end
    local function read_u32(p, off) return env.mem_u32[p + off] or 0 end
    local function read_u64(p, off) return env.mem_u64[p + off] or 0 end

    local function log_event(kind, payload)
        payload = payload or {}
        payload.kind = kind
        env.logs[#env.logs + 1] = payload
    end

    -- 构造虚拟国家（依据：country+0x20=Team，country+0x50/0x58=army 链表，gs_greenbox.lua:3198-3200, 6037）
    function env:createCountry(spec)
        spec = spec or {}
        local c = {
            id = spec.id or 1,
            team = spec.team or 1,
            is_ai = spec.is_ai or false,
            active = spec.active ~= false,
            material = spec.material or 500,
            industry = spec.industry or 500,
            knowledge = spec.knowledge or 500,
            tech_buffs = spec.tech_buffs or {},
            relations = spec.relations or {}, -- [other_country_ptr] = 0/1/2
            armies = {},
        }
        local p = alloc_ptr("country", c)
        env.countries[p] = c
        write_u32(p, 0x00, c.id)
        write_u32(p, 0x20, c.team)
        write_u32(p, 0x24, c.active and 1 or 0)
        return p
    end

    -- 构造虚拟兵种配置（依据：cfg+0=Id, +0x58=Army, +0x60=Type, +0x64=AttackMode, +0x68=DefenseMode, +0x88=Attack, +0x90=Defense）
    function env:createArmyCfg(spec)
        spec = spec or {}
        local cfg = {
            id = spec.id or 10101,
            army = spec.army or 5,
            type = spec.type or 1,
            attack_mode = spec.attack_mode or 10,
            defense_mode = spec.defense_mode or 2,
            attack = spec.attack or 50,
            defense = spec.defense or 15,
            hp = spec.hp or 200,
            mobility = spec.mobility or 8,
            min_range = spec.min_range or 1,
            max_range = spec.max_range or 1,
            features = spec.features or {},
        }
        local p = alloc_ptr("cfg", cfg)
        env.cfgs[p] = cfg
        write_u32(p, 0x00, cfg.id)
        write_u32(p, 0x58, cfg.army)
        write_u32(p, 0x60, cfg.type)
        write_u32(p, 0x64, cfg.attack_mode)
        write_u32(p, 0x68, cfg.defense_mode)
        write_u32(p, 0x88, cfg.attack)
        write_u32(p, 0x90, cfg.defense)
        write_u32(p, 0x98, cfg.mobility)
        return p
    end

    -- 构造虚拟将领（依据：Lua_CUnitArmyGetGeneral / Lua_CUnitArmyGetGeneralID / Lua_CUnitGeneralFindEquipmentBuff）
    function env:createGeneral(spec)
        spec = spec or {}
        local g = {
            id = spec.id or 1001,
            buffs = spec.buffs or {},      -- { [buff_id] = value }
            equip_buffs = spec.equip_buffs or {}, -- { [buff_id] = value }
            v2_bonuses = spec.v2_bonuses or {},   -- [field_idx] = val (for ChargeArmyGeneral op=193)
            v2_skill_steps = spec.v2_skill_steps or {}, -- [skill_type] = levels (op=200)
            equip_ids = spec.equip_ids or {0, 0, 0, 0},
        }
        local p = alloc_ptr("general", g)
        env.generals[p] = g
        write_u32(p, 0x00, g.id)
        return p
    end

    -- 构造六边形地图格（依据：area+20=valid, +32+dir*8=6邻格, +108=seaflag, +232=building, +288=owner, +296=army, +304=occupied, +464=map）
    function env:createArea(q, r, spec)
        spec = spec or {}
        local a = {
            q = q, r = r,
            id = spec.id or ((r + 100) * 1000 + (q + 100)),
            terrain = spec.terrain or 0, -- 0=平原, 1=海洋, 9=河流, 11=礁石 (def_terraintype.xml)
            upper_terrain = spec.upper_terrain or 0,
            sea_flag = spec.sea_flag or ((spec.terrain == 1 or spec.terrain == 11) and 1 or 0),
            valid = (spec.valid ~= nil) and spec.valid or 1,
            move_cost = (spec.move_cost ~= nil) and spec.move_cost or 12,
            building_type = spec.building_type or 0, -- 3=港口, 6/7/8=要塞, 9=城市
            building_level = spec.building_level or 0,
            building_ptr = 0,
            owner_country = spec.owner_country or 0,
            army_ptr = 0,
            map_id = spec.map_id or 1,
            neighbors = {},
        }
        local p = alloc_ptr("area", a)
        env.areas[p] = a
        env.areas_by_qr[q .. "," .. r] = a
        -- ANANKE88 BEGIN
        env.areas_by_id[a.id] = a
        write_u32(p, 0x08, a.id) -- ew:0x6f1006c & gs_greenbox.lua:7815 ([area+8] == area_id)
        -- ANANKE88 END
        write_u32(p, 0x00, a.id)
        write_u32(p, 20, a.valid)
        write_u8(p, 108, a.sea_flag)
        write_u64(p, 232, 0)
        write_u64(p, 288, a.owner_country)
        write_u64(p, 296, 0)
        write_u32(p, 304, 0)
        write_u64(p, 464, a.map_id)
        return p
    end

    -- 链接所有已建六边形格子的 6 邻接指针（area+32+dir*8，依据 ew:0x817c170 & gs_greenbox.lua:EW6_Skills58）
    function env:linkHexGrid()
        for _, a in pairs(env.areas) do
            for d = 0, 5 do
                local dq, dr = HEX_DIRS[d][1], HEX_DIRS[d][2]
                local nb = env.areas_by_qr[(a.q + dq) .. "," .. (a.r + dr)]
                a.neighbors[d] = nb and nb.ptr or 0
                write_u64(a.ptr, 32 + d * 8, a.neighbors[d])
            end
        end
    end

    -- 在格子上附加建筑（依据：area+232=building，building+216=building_army，ew:0x1f106c）
    function env:attachBuilding(area_ptr, spec)
        spec = spec or {}
        local a = assert(env.areas[area_ptr], "invalid area_ptr")
        local b = {
            type = spec.type or 9, -- 3=港口, 6=要塞, 9=城市
            level = spec.level or 1,
            building_army = spec.building_army or 0,
        }
        local bp = alloc_ptr("building", b)
        env.buildings[bp] = b
        a.building_type = b.type
        a.building_level = b.level
        a.building_ptr = bp
        write_u64(area_ptr, 232, bp)
        write_u64(bp, 216, b.building_army)
        return bp
    end

    -- 构造虚拟部队并放置于格子（依据：army+8=cfg, +32=transport_cfg, +40=country, +48=general, +68=hp, +72=max_hp, +100=morale, +208=area, +240=active）
    function env:createArmy(spec)
        spec = spec or {}
        local cfg_ptr = spec.cfg_ptr or env:createArmyCfg(spec.cfg)
        local c_ptr = assert(spec.country_ptr, "country_ptr required")
        local area_ptr = assert(spec.area_ptr, "area_ptr required")
        local a_obj = assert(env.areas[area_ptr], "invalid area_ptr")
        local cfg = env.cfgs[cfg_ptr]
        local u = {
            cfg_ptr = cfg_ptr,
            transport_cfg_ptr = spec.transport_cfg_ptr or 0,
            country_ptr = c_ptr,
            general_ptr = spec.general_ptr or 0,
            hp = spec.hp or cfg.hp,
            max_hp = spec.max_hp or cfg.hp,
            level = spec.level or 1,
            morale = spec.morale or 0, -- -3=崩溃, -2/-1=低落, 0=正常, 1=高昂
            morale_val = spec.morale_val or 50,
            morale_max = spec.morale_max or 100,
            area_ptr = area_ptr,
            active = spec.active ~= false and 1 or 0,
            movement = spec.movement or cfg.mobility,
            buffs = spec.buffs or {},      -- { [buff_id] = value }
            wonder_buffs = spec.wonder_buffs or {},
            is_building_army = spec.is_building_army or false,
        }
        local p = alloc_ptr("army", u)
        env.armies[p] = u
        env.ext_state[p] = {}
        write_u64(p, 8, u.cfg_ptr)
        write_u64(p, 32, u.transport_cfg_ptr)
        write_u64(p, 40, u.country_ptr)
        write_u64(p, 48, u.general_ptr)
        write_u32(p, 68, u.hp)
        write_u32(p, 72, u.max_hp)
        write_u32(p, 100, u.morale & 0xFFFFFFFF)
        write_u64(p, 208, u.area_ptr)
        write_u8(p, 240, u.active)
        if not u.is_building_army then
            a_obj.army_ptr = p
            a_obj.owner_country = c_ptr
            write_u64(area_ptr, 296, p)
            write_u64(area_ptr, 288, c_ptr)
            write_u32(area_ptr, 304, 1)
            local country = env.countries[c_ptr]
            country.armies[#country.armies + 1] = p
        end
        if u.general_ptr ~= 0 then
            write_u64(u.general_ptr, 0xd0, p)
        end
        return p
    end

    local function hex_dist(a1, a2)
        if not a1 or not a2 then return 999 end
        local dq = a1.q - a2.q
        local dr = a1.r - a2.r
        return (math.abs(dq) + math.abs(dq + dr) + math.abs(dr)) // 2
    end

    local function alloc_buff_record(id, val)
        local rec = { id = id, val = val or 1 }
        local p = alloc_ptr("buff_rec", rec)
        env.buff_records[p] = rec
        write_u32(p, 0, id)
        write_u32(p, 28, (val or 1) & 0xFFFFFFFF)
        return p
    end

    local function army_has_buff(u, id)
        if not u then return 0 end
        if u.buffs[id] then return alloc_buff_record(id, u.buffs[id]) end
        if u.general_ptr ~= 0 then
            local g = env.generals[u.general_ptr]
            if g then
                if g.buffs[id] then return alloc_buff_record(id, g.buffs[id]) end
                if g.equip_buffs[id] then return alloc_buff_record(id, g.equip_buffs[id]) end
            end
        end
        return 0
    end

    local function next_rand(max_val)
        if #env.rng_queue > 0 then
            return table.remove(env.rng_queue, 1)
        end
        env.rng_state = (env.rng_state * 1103515245 + 12345) & 0x7FFFFFFF
        if not max_val or max_val <= 1 then return 0 end
        return env.rng_state % max_val
    end

    -- 安装 103 个 Lua_* 引擎接口桩到指定全局表 G
    function env:installGlobals(G)
        -- === 1. 资源与规则加载（依据：gb:0x32c800 / 0x368800 / 0x839400） ===
        local function load_asset(rel)
            if env.custom_files[rel] ~= nil then return env.custom_files[rel] end
            return read_file(env.assets_dir .. "/" .. rel)
        end
        G.Lua_EW6ReadCommonRules = function() return load_asset("lua/ew6_common_rules.lua") end
        G.Lua_EW6DefaultCommonRules = function() return load_asset("lua/ew6_common_rules.lua") end
        G.Lua_EW6ReadEngineRules = function() return load_asset("lua/ew6_ws_engine.lua") end
        G.Lua_EW6DefaultEngineRules = function() return load_asset("lua/ew6_ws_engine.lua") end
        G.Lua_EW6ReadModule = function(id)
            if id == 0 then return load_asset("config/ew6_buff.xml")
            elseif id == 1 then return load_asset("lua/ew6_state.lua")
            elseif id == 2 then return load_asset("lua/ew6_queries.lua")
            end
            return nil
        end

        -- === 2. 版本与基础指针读写（依据：gb:0x33dec0, gs_greenbox.lua:244, 3135） ===
        G.Lua_EW6ArchiveVersion = function() return 615 end
        G.Lua_EW6NativeAdapterVersion = function() return 682 end
        G.Lua_LoadELFMemoryBase = function(name) return env.elf_bases[name] or 0 end
        G.Lua_EW6ReadPointer = function(p, off) return read_u64(p or 0, off or 0) end
        G.Lua_ReadPointerOperation_uint8t  = function(p, off) return read_u8(p or 0, off or 0) end
        G.Lua_ReadPointerOperation_uint16t = function(p, off) return read_u16(p or 0, off or 0) end
        G.Lua_ReadPointerOperation_uint32t = function(p, off) return read_u32(p or 0, off or 0) end
        G.Lua_ReadPointerOperation_uint64t = function(p, off) return read_u64(p or 0, off or 0) end
        G.Lua_WritePointerOperation_uint8t  = function(p, off, v) write_u8(p or 0, off or 0, v or 0) end
        G.Lua_WritePointerOperation_uint16t = function(p, off, v) write_u16(p or 0, off or 0, v or 0) end
        G.Lua_WritePointerOperation_uint32t = function(p, off, v) write_u32(p or 0, off or 0, v or 0) end
        G.Lua_EW6BufferBytes = function(_, n) return string.rep("\0", n or 0) end
        G.Lua_EW6Trace = function(a, b, c, d) log_event("trace", { a = a, b = b, c = c, d = d }) end

        -- === 3. 战场全局、地图与回合 ===
        G.Lua_ObtainphysicalCEntityMapParmy = function() return env.map_ptr end
        G.Lua_ObtainphysicalCurCountryParmy = function() return env.cur_country end
        G.Lua_GetCurrentBattleGameRound = function() return env.round end
        G.Lua_GetGameGlobalFlag = function(k) return env.global_flags[k] or 0 end
        G.Lua_GetValueui32Luaglobal = function(k) return env.luaglobal_u32[k] or 0 end
        G.Lua_SetValueui32Luaglobal = function(k, v) env.luaglobal_u32[k] = v end
        G.Lua_SetValueInstancePtr = function() end
        G.Lua_SetValueSecurelink = function() end
        G.Lua_LoadJsonFileInit = function() end
        G.Lua_SetLuaFCheckSum = function() end
        G.Lua_EnableSaveGame = function() end
        G.Lua_SetCloudSGame = function() end
        G.Lua_SetWatermark = function() end
        G.Lua_RandomNum = function(n) return next_rand(n) end
        G.Lua_EW6BattleFile = function() return 0 end

        -- === 4. 国家资源与将领统计 ===
        G.Lua_GetCurCountryMaterial = function()
            local c = env.countries[env.cur_country]; return c and c.material or 0
        end
        G.Lua_GetCurCountryIndustry = function()
            local c = env.countries[env.cur_country]; return c and c.industry or 0
        end
        G.Lua_GetCurCountryKnowledge = function()
            local c = env.countries[env.cur_country]; return c and c.knowledge or 0
        end
        G.Lua_SetCurCountryMaterial = function(v)
            local c = env.countries[env.cur_country]; if c then c.material = v end
        end
        G.Lua_SetCurCountryIndustry = function(v)
            local c = env.countries[env.cur_country]; if c then c.industry = v end
        end
        G.Lua_SetCurCountryKnowledge = function(v)
            local c = env.countries[env.cur_country]; if c then c.knowledge = v end
        end
        G.Lua_CEntityCountryGetAllArmyHGeneral = function() return 0 end
        G.Lua_CEntityCountryGetArmyAllGeneralNum = function(c_ptr)
            local c = env.countries[c_ptr]; if not c then return 0 end
            local n = 0
            for _, ap in ipairs(c.armies) do
                local u = env.armies[ap]
                if u and u.hp > 0 and u.general_ptr ~= 0 then n = n + 1 end
            end
            return n
        end

        -- === 5. 地图格（Area）查询与遍历（依据：ew:0x1f0774/0x1f077c/0x1f0974/0x1f106c，gs_greenbox.lua:392） ===
        G.Lua_CUnitAreaGetArmyptr = function(area_ptr)
            local a = env.areas[area_ptr]; return a and a.army_ptr or 0
        end
        G.Lua_GetAreaptrbyArmyptr = function(army_ptr)
            local u = env.armies[army_ptr]; return u and u.area_ptr or 0
        end
        G.Lua_CUintAreaGetTerrainType = function(area_ptr)
            local a = env.areas[area_ptr]; return a and a.terrain or 0
        end
        G.Lua_CUintAreaGetUpperTerrainType = function(area_ptr)
            local a = env.areas[area_ptr]; return a and a.upper_terrain or 0
        end
        G.Lua_CUnitAreaGetBuildingType = function(area_ptr)
            local a = env.areas[area_ptr]; return a and a.building_type or 0
        end
        G.Lua_CUnitAreaGetBuildingLevel = function(area_ptr)
            local a = env.areas[area_ptr]; return a and a.building_level or 0
        end
        G.Lua_CUnitAreaGetBuildingptr = function(area_ptr)
            local a = env.areas[area_ptr]; return a and a.building_ptr or 0
        end
        G.Lua_CheckMyArmyByMyArea = function(area_ptr, army_ptr)
            local a = env.areas[area_ptr]; return (a and a.army_ptr == army_ptr) and 1 or 0
        end
        G.Lua_CUnitGetDoubleArmyDistance = function(a1, a2)
            local u1, u2 = env.armies[a1], env.armies[a2]
            if not u1 or not u2 then return 999 end
            return hex_dist(env.areas[u1.area_ptr], env.areas[u2.area_ptr])
        end
        G.Lua_EW6CollectAreas = function(center_ptr, range)
            local center = env.areas[center_ptr]
            if not center then return "" end
            local chunks = {}
            for ptr, a in pairs(env.areas) do
                local d = hex_dist(center, a)
                if d <= (range or 0) then
                    chunks[#chunks + 1] = string.pack("<I8I4I4", ptr, d, 0)
                end
            end
            return table.concat(chunks)
        end
        G.Lua_GetFriendCountWithinRange = function(army_ptr, range)
            local u = env.armies[army_ptr]; if not u then return 0 end
            local c = env.countries[u.country_ptr]; local a0 = env.areas[u.area_ptr]
            local n = 0
            for op, ou in pairs(env.armies) do
                if op ~= army_ptr and ou.hp > 0 and not ou.is_building_army then
                    local oc = env.countries[ou.country_ptr]
                    if oc and c and oc.team == c.team and hex_dist(a0, env.areas[ou.area_ptr]) <= (range or 1) then
                        n = n + 1
                    end
                end
            end
            return n
        end
        G.Lua_GetEnemyCountWithinRange = function(army_ptr, range)
            local u = env.armies[army_ptr]; if not u then return 0 end
            local c = env.countries[u.country_ptr]; local a0 = env.areas[u.area_ptr]
            local n = 0
            for op, ou in pairs(env.armies) do
                if op ~= army_ptr and ou.hp > 0 and not ou.is_building_army then
                    local oc = env.countries[ou.country_ptr]
                    if oc and c and oc.team ~= c.team and hex_dist(a0, env.areas[ou.area_ptr]) <= (range or 1) then
                        n = n + 1
                    end
                end
            end
            return n
        end
        G.Lua_wai_CUnitAreaCheckPincer = function() return 0 end
        G.Lua_wai_CUnitAreaCheckEncirclement = function() return 0 end

        -- === 6. 部队（Army）属性读写 ===
        G.Lua_CUnitArmyGetArmyType = function(army_ptr)
            local u = env.armies[army_ptr]; if not u then return 0 end
            local cfg = env.cfgs[u.cfg_ptr]; return cfg and cfg.type or 0
        end
        G.Lua_CUnitArmyGetArmyArmy = function(army_ptr)
            local u = env.armies[army_ptr]; if not u then return 0 end
            local cfg = env.cfgs[u.cfg_ptr]; return cfg and cfg.army or 0
        end
        G.Lua_CUnitArmyGetArmyLevel = function(army_ptr)
            local u = env.armies[army_ptr]; return u and u.level or 1
        end
        G.Lua_CUnitArmyGetAttack = function(army_ptr)
            local u = env.armies[army_ptr]; if not u then return 0 end
            local cfg = env.cfgs[u.cfg_ptr]; return cfg and cfg.attack or 0
        end
        G.Lua_CUnitArmyGetDefense = function(army_ptr)
            local u = env.armies[army_ptr]; if not u then return 0 end
            local a = env.areas[u.area_ptr]
            if a and a.sea_flag == 1 and u.transport_cfg_ptr ~= 0 then
                local tcfg = env.cfgs[u.transport_cfg_ptr]
                if tcfg then return tcfg.defense end
            end
            local cfg = env.cfgs[u.cfg_ptr]; return cfg and cfg.defense or 0
        end
        G.Lua_CUnitArmyGetGeneral = function(army_ptr)
            local u = env.armies[army_ptr]; return u and u.general_ptr or 0
        end
        G.Lua_CUnitArmyGetGeneralID = function(army_ptr)
            local u = env.armies[army_ptr]; if not u or u.general_ptr == 0 then return 0 end
            local g = env.generals[u.general_ptr]; return g and g.id or 0
        end
        G.Lua_CUnitArmyGetMaxAttackRange = function(army_ptr)
            local u = env.armies[army_ptr]; if not u then return 1 end
            local cfg = env.cfgs[u.cfg_ptr]; return cfg and cfg.max_range or 1
        end
        G.Lua_CUnitArmyGetMovement = function(army_ptr)
            local u = env.armies[army_ptr]; return u and u.movement or 0
        end
        G.Lua_CUnitArmyGetStrength = function(army_ptr)
            local u = env.armies[army_ptr]; return u and u.hp or 0
        end
        G.Lua_CUnitArmyGetStrengthMax = function(army_ptr)
            local u = env.armies[army_ptr]; return u and u.max_hp or 0
        end
        G.Lua_GetStrengthCurrentPercent = function(army_ptr)
            local u = env.armies[army_ptr]; if not u or u.max_hp <= 0 then return 0 end
            return math.floor(u.hp * 100 / u.max_hp)
        end
        G.Lua_CurrentLossStrength = function(army_ptr)
            local u = env.armies[army_ptr]; if not u then return 0 end
            return math.max(0, u.max_hp - u.hp)
        end
        G.Lua_CUnitArmyRecStrengthNum = function(army_ptr, amount)
            local u = env.armies[army_ptr]; if not u then return end
            u.hp = math.max(0, math.min(u.max_hp, u.hp + (amount or 0)))
            write_u32(army_ptr, 68, u.hp)
        end
        G.Lua_CUnitArmyRecStrengthPresent = function(army_ptr, pct)
            local u = env.armies[army_ptr]; if not u then return end
            local delta = math.floor(u.max_hp * (pct or 0) / 100)
            u.hp = math.max(0, math.min(u.max_hp, u.hp + delta))
            write_u32(army_ptr, 68, u.hp)
        end
        G.Lua_CUnitArmyGetMoralePn = function(army_ptr)
            local u = env.armies[army_ptr]; return u and u.morale or 0
        end
        G.Lua_CUnitArmyArmySetMorale = function(army_ptr, stage)
            local u = env.armies[army_ptr]; if not u then return end
            u.morale = stage; write_u32(army_ptr, 100, stage & 0xFFFFFFFF)
        end
        G.Lua_CUnitArmyGetArmyAddMorale = function(army_ptr, delta)
            local u = env.armies[army_ptr]; if not u then return end
            u.morale_val = math.max(0, math.min(u.morale_max, u.morale_val + (delta or 0)))
        end
        G.Lua_CUnitArmySetArmyActive = function(army_ptr, v)
            local u = env.armies[army_ptr]; if not u then return end
            u.active = v and (v ~= 0 and 1 or 0) or 0
            write_u8(army_ptr, 240, u.active)
        end
        G.Lua_CUnitArmySetAttackEffect = function() end
        G.Lua_CUnitArmySetDefenseEffect = function() end
        G.Lua_CUnitArmySetDecStrengthRound = function() end
        G.Lua_CUnitArmySetMovementEffect = function(army_ptr, v)
            local u = env.armies[army_ptr]; if u then u.movement = u.movement + (v or 0) end
        end
        G.Lua_CUnitArmy_IsInSea = function(army_ptr)
            local u = env.armies[army_ptr]; if not u then return 0 end
            local a = env.areas[u.area_ptr]; return (a and a.sea_flag == 1) and 1 or 0
        end
        G.Lua_CUnitBuildingAddCityStrengthfactor = function() end
        G.Lua_CausedFire = function() end
        G.Lua_IgnoreTerrainMovement = function() return 0 end

        -- === 7. Buff / 装备 / 科技 / 奇观源查找（依据：gs_greenbox.lua:208-264, 3790） ===
        G.Lua_waiGetGeneralFindBuff = function(gen_ptr, encoded)
            local g = env.generals[gen_ptr]; if not g then return 0 end
            local id = (encoded or 0) >= 0x40000000 and (encoded - 0x40000000) or encoded
            return g.buffs[id] and alloc_buff_record(id, g.buffs[id]) or 0
        end
        G.Lua_CUnitArmyoGenFindBuff = function(army_ptr, encoded, _)
            if encoded == 0x40000000 then return 604 end -- capability handshake (gs_greenbox.lua:244)
            local id = (encoded or 0) >= 0x40000000 and (encoded - 0x40000000) or encoded
            return army_has_buff(env.armies[army_ptr], id)
        end
        G.Lua_CUnitGeneralFindEquipmentBuff = function(gen_ptr, encoded)
            local g = env.generals[gen_ptr]; if not g then return 0 end
            local id = (encoded or 0) >= 0x40000000 and (encoded - 0x40000000) or encoded
            return g.equip_buffs[id] and alloc_buff_record(id, g.equip_buffs[id]) or 0
        end
        G.Lua_CUnitCountryFindTechBuffByArmy = function(army_ptr, encoded)
            local u = env.armies[army_ptr]; if not u then return 0 end
            local c = env.countries[u.country_ptr]; if not c then return 0 end
            local id = (encoded or 0) >= 0x40000000 and (encoded - 0x40000000) or encoded
            return c.tech_buffs[id] and alloc_buff_record(id, c.tech_buffs[id]) or 0
        end
        G.Lua_CUnitArmyFindWonderBuffByArmy = function(army_ptr, encoded)
            local u = env.armies[army_ptr]; if not u then return 0 end
            local id = (encoded or 0) >= 0x40000000 and (encoded - 0x40000000) or encoded
            return u.wonder_buffs[id] and alloc_buff_record(id, u.wonder_buffs[id]) or 0
        end
        G.Lua_EW6ExtraSources = function(_) return "E6S1\0\0\0\0" end
        G.Lua_EW6CollectEffectIds = function(army_ptr)
            local u = env.armies[army_ptr]; if not u then return "E6I1" end
            local seen, chunks = {}, { "E6I1" }
            local function add(tbl)
                if not tbl then return end
                for id in pairs(tbl) do
                    if type(id) == "number" and id >= 1 and not seen[id] then
                        seen[id] = true
                        chunks[#chunks + 1] = string.pack("<I4", id)
                    end
                end
            end
            add(u.buffs); add(u.wonder_buffs)
            if u.general_ptr ~= 0 and env.generals[u.general_ptr] then
                add(env.generals[u.general_ptr].buffs)
                add(env.generals[u.general_ptr].equip_buffs)
            end
            local c = env.countries[u.country_ptr]
            if c then add(c.tech_buffs) end
            return table.concat(chunks)
        end
        G.Lua_EW6CooperationIds = function() return "" end
        G.Lua_EW6ActiveCatalog = function(mode)
            if mode == 1 then return 0 end
            return ""
        end
        G.Lua_EW6JsonGetJsonValueById = function() return 0 end

        -- === 8. 战斗上下文、移动交换、伤害预览/提交、外交与 V2 装备（依据：ew:0x817c000 / 0x6f0ff98 / gs_greenbox.lua:8094） ===
        G.Lua_EW6CommitContext = function()
            return env.commit_ctx.token, env.commit_ctx.army, env.commit_ctx.enemy, 621
        end
        G.Lua_EW6CommitOutcome = function() return 0 end
        G.Lua_EW6NormalDamage = function(a, b)
            local ua, ub = env.armies[a], env.armies[b]
            if not ua or not ub then return 0 end
            local atk = G.Lua_CUnitArmyGetAttack(a)
            local def = G.Lua_CUnitArmyGetDefense(b)
            return math.max(1, math.floor(atk * 100 / (100 + def)))
        end
        G.Lua_EW6AreaDamage = function() return 0 end

        -- Lua_EW6SwapArea(army, x, mode)：忠实还原 ew:0x1ddf0dc (mode 0/1)、ew:0x817c000 (mode 2/3) 及补丁① (mode 4/5 + bit56 通道)
        G.Lua_EW6SwapArea = function(army_ptr, x_ptr, mode)
            if type(army_ptr) ~= "number" or type(x_ptr) ~= "number" then return 0 end
            local clean_army = army_ptr & 0x00FFFFFFFFFFFFFF
            local u = env.armies[clean_army]
            if not u or u.hp < 1 then return 0 end
            local start = env.areas[u.area_ptr]
            if not start or start.army_ptr ~= clean_army then return 0 end

            -- ANANKE88 BEGIN: 补丁① 入口分发 (ew:0x08195400..0x0819544c)
            local eff_mode = mode
            if mode ~= 4 and mode ~= 5 then
                if ((x_ptr >> 56) & 0xFF) == 0x01 then
                    if mode == 2 then eff_mode = 4
                    elseif mode == 3 then eff_mode = 5 end
                end
            end
            if eff_mode == 4 or eff_mode == 5 then
                local clean_x = x_ptr & 0x00FFFFFFFFFFFFFF
                if clean_x < 0x10000 or (clean_x & 7) ~= 0 or clean_x == start.ptr then return 0 end
                local matched_dest = nil
                for d = 0, 5 do
                    local nb_ptr = start.neighbors[d]
                    if nb_ptr and nb_ptr ~= 0 and (nb_ptr & 0x00FFFFFFFFFFFFFF) == clean_x then
                        matched_dest = env.areas[nb_ptr & 0x00FFFFFFFFFFFFFF]
                        break
                    end
                end
                if not matched_dest then return 0 end
                if matched_dest.map_id == 0 or matched_dest.map_id ~= start.map_id then return 0 end
                if matched_dest.valid == 0 or matched_dest.sea_flag == 8 then return 0 end
                if matched_dest.army_ptr ~= 0 then return 0 end
                if matched_dest.building_ptr ~= 0 or (matched_dest.building_type and matched_dest.building_type ~= 0) then return 0 end
                if matched_dest.terrain == 11 then return 0 end
                local cfg = env.cfgs[u.cfg_ptr]
                local unit_type = cfg and cfg.type or 1
                if unit_type == 4 or start.sea_flag == 1 then
                    if matched_dest.terrain ~= 1 or matched_dest.sea_flag ~= 1 then return 0 end
                else
                    if matched_dest.terrain == 1 or matched_dest.sea_flag == 1 then return 0 end
                end
                if (matched_dest.move_cost or 12) < 0 then return 0 end
                if eff_mode == 4 then return 1 end
                -- 模式 5 复用原版模式 3 提交块 (ew:0x0817c2d8..0x0817c384)
                start.army_ptr = 0; write_u64(start.ptr, 296, 0); write_u32(start.ptr, 304, 0)
                if start.building_ptr == 0 then
                    start.owner_country = 0; write_u64(start.ptr, 288, 0)
                end
                matched_dest.army_ptr = clean_army; matched_dest.owner_country = u.country_ptr
                write_u64(matched_dest.ptr, 296, clean_army); write_u32(matched_dest.ptr, 304, 1); write_u64(matched_dest.ptr, 288, u.country_ptr)
                u.area_ptr = matched_dest.ptr; write_u64(clean_army, 208, matched_dest.ptr)
                return 1
            end
            -- ANANKE88 END

            if mode == 0 or mode == 1 then
                local u2 = env.armies[x_ptr]
                if not u2 or u2.hp < 1 or clean_army == x_ptr then return 0 end
                local a2 = env.areas[u2.area_ptr]
                if not a2 or a2.army_ptr ~= x_ptr then return 0 end
                if start.building_ptr ~= 0 or a2.building_ptr ~= 0 then return 0 end
                if start.sea_flag ~= a2.sea_flag then return 0 end
                if mode == 0 then
                    local c1, c2 = env.countries[u.country_ptr], env.countries[u2.country_ptr]
                    return (c1 and c2 and c1.team == c2.team) and 1 or 2
                end
                start.army_ptr, a2.army_ptr = x_ptr, clean_army
                u.area_ptr, u2.area_ptr = a2.ptr, start.ptr
                write_u64(start.ptr, 296, x_ptr); write_u64(a2.ptr, 296, clean_army)
                write_u64(clean_army, 208, a2.ptr); write_u64(x_ptr, 208, start.ptr)
                return 1
            elseif mode == 2 or mode == 3 then
                local dest = env.areas[x_ptr]
                if not dest or dest == start or dest.army_ptr ~= 0 then return 0 end
                if dest.terrain == 1 or dest.terrain == 11 then return 0 end -- ew:0x817c140 拒绝海洋(1)/礁石(11)
                if dest.building_type == 9 then return 0 end -- ew:0x817c15c 拒绝城市(9)
                -- ew:0x817c16c 硬编码直线 2 格校验（除非显式开启 swap_allow_1hex）
                local matched = false
                for d = 0, 5 do
                    local mid_ptr = start.neighbors[d]
                    if mid_ptr and mid_ptr ~= 0 then
                        if env.swap_allow_1hex and mid_ptr == dest.ptr then matched = true; break end
                        local mid = env.areas[mid_ptr]
                        if mid and mid.neighbors[d] == dest.ptr then matched = true; break end
                    end
                end
                if not matched then return 0 end
                if mode == 2 then return 1 end
                start.army_ptr = 0; write_u64(start.ptr, 296, 0); write_u32(start.ptr, 304, 0)
                if start.building_ptr == 0 then
                    start.owner_country = 0; write_u64(start.ptr, 288, 0)
                end
                dest.army_ptr = clean_army; dest.owner_country = u.country_ptr
                write_u64(dest.ptr, 296, clean_army); write_u32(dest.ptr, 304, 1); write_u64(dest.ptr, 288, u.country_ptr)
                u.area_ptr = dest.ptr; write_u64(clean_army, 208, dest.ptr)
                return 1
            end
            return 0
        end

        -- Lua_ChargeArmyGeneral(a, op, arg, magic)：覆盖 E6A5 (0x45364135) 与 V2装备 (0x8000699f)
        G.Lua_ChargeArmyGeneral = function(a, op, arg, magic)
            if magic == 0x45364135 then -- ew:0x6f0ff98 & 0x6f02b7c
                if op == 12 then -- EW6_ConfigArmyType50 (gs_greenbox.lua:134)
                    local cfg = env.cfgs[a]; return cfg and cfg.type or 0
                -- ANANKE88 BEGIN
                elseif op == 20 or op == 21 then -- 非交战普通攻击伤害预览 (ew:0x6f100ec..0x6f10178)
                    local u_atk = env.armies[a]
                    if not u_atk or u_atk.hp <= 0 then return 0 end
                    local target_area = env.areas[arg] or env.areas_by_id[arg]
                    local target_army = target_area and target_area.army_ptr or 0
                    if target_army == 0 or target_army == a then return 0 end
                    local u_tgt = env.armies[target_army]
                    if not u_tgt or u_tgt.hp <= 0 then return 0 end
                    local c_atk = env.countries[u_atk.country_ptr]
                    local c_tgt = env.countries[u_tgt.country_ptr]
                    if not c_atk or not c_tgt or u_atk.country_ptr == u_tgt.country_ptr or c_atk.team == c_tgt.team then
                        return 0 -- ew:0x6f100e0 bl #0x6f0fed0; cmp w0, #2
                    end
                    return G.Lua_EW6NormalDamage(a, target_army)
                elseif op and op >= 1001 and op <= 1001000 then -- 伤害提交 (ew:0x6f10184..0x6f101f0)
                    local u_atk = env.armies[a]
                    if not u_atk or u_atk.hp <= 0 then return 0 end
                    local amount = op - 1000
                    local target_area = env.areas[arg] or env.areas_by_id[arg]
                    local target_army = target_area and target_area.army_ptr or 0
                    local u = env.armies[target_army]
                    if not u or u.hp <= 0 or target_army == a then return 0 end
                    local c_atk = env.countries[u_atk.country_ptr]
                    local c_tgt = env.countries[u.country_ptr]
                    if not c_atk or not c_tgt or u_atk.country_ptr == u.country_ptr or c_atk.team == c_tgt.team then
                        return 0
                    end
                    local before = u.hp
                    u.hp = math.max(0, u.hp - amount)
                    write_u16(target_army, 68, u.hp)
                    write_u32(target_army, 68, u.hp)
                    if u.hp == 0 then
                        target_area.army_ptr = 0
                        write_u64(target_area.ptr, 296, 0)
                        write_u32(target_area.ptr, 304, 0)
                    end
                    return (before - u.hp) + 1
                -- ANANKE88 END
                end
                return 0
            elseif magic == 0x8000699f then -- EW6EquipmentV2 (gs_greenbox.lua:8094)
                local u = env.armies[a]
                if not u or u.general_ptr == 0 then return 0 end
                local g = env.generals[u.general_ptr]
                if not g then return 0 end
                if op == 193 then return g.v2_bonuses[arg] or 0
                elseif op == 200 then return g.v2_skill_steps[arg] or 0
                elseif op == 201 then return 0
                end
                return 0
            end
            return 0
        end

        -- === 9. 动画、飘字与音效（依据：gb:0x105130 / 0x105424 -> ew:0x1dfa04） ===
        G.Lua_CEntityFightAddBuffEffectAnim = function(map, area, name)
            log_event("effect_anim", { map = map, area = area, name = name })
        end
        G.Lua_CEntityFightAddBuffAnim = function(map, area, val)
            log_event("buff_anim", { map = map, area = area, value = val })
        end
        G.Lua_CEntityFightAddDymnaicTextAnim = function(map, area, num)
            log_event("num_text", { map = map, area = area, value = num })
        end
        G.Lua_CEntityFightAddRanTextAnim = function(map, area, color_argb, text)
            log_event("ran_text", { map = map, area = area, color = color_argb, text = text })
        end
        G.Lua_CSoundRaiseSoundWav = function(name)
            log_event("sound", { name = name })
        end
    end

    -- 加载完整原版 Lua 规则栈（严格按 N1.1 实证顺序通过 gs_greenbox.lua 启动）
    function env:bootRuntime(G)
        G = G or _G
        env:installGlobals(G)
        local src = env.custom_files["lua/gs_greenbox.lua"]
            or read_file(env.assets_dir .. "/lua/gs_greenbox.lua")
        local chunk, err = load(src, "@assets/lua/gs_greenbox.lua", "t", G)
        assert(chunk, err)
        chunk()
        return G
    end

    return env
end

return M
