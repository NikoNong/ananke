-- src/lua/ananke88_knockback.lua
-- 工单 03 N4 / 工单 05 N5.1 & N5.4 / 工单 08 N0.A#3 / 补充工单 09 N1.3.1：
-- ANANKE 近战 1 格击退与被挡撞击 Lua 5.3 模块（对接 libeuropean-war-6w.so 补丁① SwapArea 模式 4/5）
-- ANANKE88 BEGIN

local DEFAULT_CFG = require("ANANKE88_config")

local M = {}

local SOURCE_REL_PATH = "src/lua/ananke88_knockback.lua"

local function here_line(level, fb)
    local info = (type(debug) == "table" and debug.getinfo) and debug.getinfo((level or 0) + 2, "l")
    local ln = (info and info.currentline) or fb or 0
    return string.format("%s:%d", SOURCE_REL_PATH, ln)
end

-- 创建绑定到指定全局环境 G 与配置表 cfg 的击退实例
-- 关键安全约束（工单 08 N0.A#3 & 补充工单 09 N1.3.1）：
--   私有闭包表 minted_read_pointers 仅记录经 Lua_EW6ReadPointer（gb 0x00348800）脱去高 8 位标签后返回的合法指针；
--   swap_area_1hex 只接受 minted_read_pointers[dest_ptr] == true 的指针，任何非 Lua_EW6ReadPointer 返回的指针一律拒绝！
function M.create_instance(G, cfg)
    G = G or _G
    cfg = cfg or DEFAULT_CFG

    local raw_read_pointer = assert(
        type(G.Lua_EW6ReadPointer) == "function" and G.Lua_EW6ReadPointer,
        "Lua_EW6ReadPointer (gb 0x00348800) 必须存在"
    )

    -- 私有不可伪造来源登记表：外部代码无法直接拿到或篡改该局部变量
    local minted_read_pointers = {}

    local function gated_read_pointer(base_ptr, offset)
        local p = raw_read_pointer(base_ptr, offset)
        if type(p) == "number" and p > 0 and (p >> 56) == 0 then
            minted_read_pointers[p] = true
        end
        return p
    end

    -- 将环境中的 Lua_EW6ReadPointer 包装为带来源登记的同签名函数
    G.Lua_EW6ReadPointer = gated_read_pointer

    local inst = {
        cfg = cfg,
        G = G,
        facing_state = {},          -- [canonical_army_ptr] = dir (0..5)
        forced_displaced_round = {},-- [canonical_army_ptr] = round（供撤退追击排除被击退单位，N5.4）
        pending_battle = nil,       -- 暂存整场交战待结算的主攻近战上下文（EW6_OnBattleStage(3) 消费）
        trace_logs = {},
    }

    local function emit_trace(msg)
        local prefix = (cfg.debug and cfg.debug.trace_prefix) or "ANANKE88"
        local full = prefix .. " " .. msg
        inst.trace_logs[#inst.trace_logs + 1] = full
        if type(G.EW6_TraceLog) == "function" then
            pcall(G.EW6_TraceLog, full)
        end
    end

    -- 安全发送战场中文飘字（遵循 AG05 N3.8：判空 map/area、校验 <=511 字节、0xAABBGGRR 颜色、pcall 保护）
    local function safe_ran_text(army_ptr, area_ptr, ft_entry)
        if not ft_entry or type(G.Lua_CEntityFightAddRanTextAnim) ~= "function" then
            return false
        end
        local text = ft_entry.text
        if type(text) ~= "string" or #text < 1 or #text > 511 then
            return false
        end
        if type(area_ptr) ~= "number" or area_ptr == 0 then
            return false
        end
        local cemap = 0
        if type(G.Lua_ObtainphysicalCEntityMapParmy) == "function" then
            local ok_m, v = pcall(G.Lua_ObtainphysicalCEntityMapParmy, army_ptr)
            if ok_m and type(v) == "number" then cemap = v end
        end
        if cemap == 0 then
            return false
        end
        local ok = pcall(G.Lua_CEntityFightAddRanTextAnim, cemap, area_ptr, ft_entry.color_abgr, text)
        return ok
    end

    local function safe_dynamic_num(army_ptr, area_ptr, signed_val)
        if type(G.Lua_CEntityFightAddDymnaicTextAnim) ~= "function" then
            return false
        end
        if type(area_ptr) ~= "number" or area_ptr == 0 then
            return false
        end
        local cemap = 0
        if type(G.Lua_ObtainphysicalCEntityMapParmy) == "function" then
            local ok_m, v = pcall(G.Lua_ObtainphysicalCEntityMapParmy, army_ptr)
            if ok_m and type(v) == "number" then cemap = v end
        end
        if cemap == 0 then
            return false
        end
        return (pcall(G.Lua_CEntityFightAddDymnaicTextAnim, cemap, area_ptr, signed_val))
    end

    -- 查询某指针是否确由 Lua_EW6ReadPointer（gb 0x00348800）产出
    function inst.is_from_read_pointer(ptr)
        return type(ptr) == "number" and ptr > 0 and (ptr >> 56) == 0 and minted_read_pointers[ptr] == true
    end

    -- 方案 A 唯一合法的 1 格 SwapArea 包装入口（工单 08 N0.A#3 & 补充工单 09 N1.3.1）：
    --   is_exec == false -> 走 mode=2 + bit56=1 触发补丁① 模式 4（只读检查，返回 1=可推 / 0=被挡）
    --   is_exec == true  -> 走 mode=3 + bit56=1 触发补丁① 模式 5（检查并执行 1 格位移与刷新）
    function inst.swap_area_1hex(army_ptr, dest_area_ptr, is_exec)
        if type(army_ptr) ~= "number" or army_ptr == 0 then
            return 0, "REJECTED_NULL_ARMY", here_line(0, 115)
        end
        if type(dest_area_ptr) ~= "number" or dest_area_ptr == 0 then
            return 0, "REJECTED_NULL_DEST", here_line(0, 118)
        end
        if not minted_read_pointers[dest_area_ptr] then
            return 0, "REJECTED_NOT_FROM_READ_POINTER", here_line(0, 121)
        end
        if (dest_area_ptr >> 56) ~= 0 then
            return 0, "REJECTED_NONZERO_TOP_BYTE", here_line(0, 124)
        end
        if type(G.Lua_EW6SwapArea) ~= "function" then
            return 0, "MISSING_LUA_EW6SWAPAREA", here_line(0, 127)
        end
        local tagged_dest = dest_area_ptr | (1 << 56)
        local mode = is_exec and 3 or 2
        local call_line = here_line(0, 131)
        local ret = G.Lua_EW6SwapArea(army_ptr, tagged_dest, mode)
        return ret, "OK", call_line
    end

    -- 读取部队当前所在格（经 Lua_EW6ReadPointer 读取 [army + 0xd0]，自动完成去标记与来源登记）
    function inst.get_army_area(army_ptr)
        if type(army_ptr) ~= "number" or army_ptr == 0 then return 0 end
        return gated_read_pointer(army_ptr, 0xD0)
    end

    -- 判定两格是否相邻并返回攻击方向 dir (0..5)：遍历 [att_area + 32 + dir*8]
    function inst.get_adjacent_dir(att_area_ptr, def_area_ptr)
        if att_area_ptr == 0 or def_area_ptr == 0 or att_area_ptr == def_area_ptr then
            return nil
        end
        for dir = 0, 5 do
            local nb = gated_read_pointer(att_area_ptr, 32 + dir * 8)
            if nb ~= 0 and nb == def_area_ptr then
                return dir
            end
        end
        return nil
    end

    -- 判定攻击方是否具备击退资格（兵种名单 / 原版重骑兵规则 / knockback88 动作标记）
    function inst.can_attacker_knockback(attacker_ptr, has_knockback88_buff)
        if has_knockback88_buff then
            return true
        end
        local kb_cfg = cfg.knockback
        if not kb_cfg then return false end
        local cfg_ptr = gated_read_pointer(attacker_ptr, 0x08)
        if cfg_ptr == 0 then return false end
        local read_u32 = G.Lua_ReadPointerOperation_uint32t
        if type(read_u32) ~= "function" then
            return true
        end
        local setting_id = read_u32(cfg_ptr, 0x00)
        if kb_cfg.unit_ids and kb_cfg.unit_ids[setting_id] then
            return true
        end
        if kb_cfg.auto_heavy_cavalry then
            local unit_type = read_u32(cfg_ptr, 0x60)
            local def_mode  = read_u32(cfg_ptr, 0x68)
            if unit_type == 2 and (def_mode == 4 or def_mode == 504) then
                return true
            end
        end
        return false
    end

    -- 判定防守方是否拥有无法被击退豁免（专属装备 26108 / knockback_immune88）
    function inst.is_target_knockback_immune(target_ptr, has_immune_flag)
        if has_immune_flag then
            return true
        end
        if type(G.ANANKE88_HasKnockbackImmune) == "function" then
            return G.ANANKE88_HasKnockbackImmune(target_ptr) == true
        end
        return false
    end

    -- 读取或初始化单位朝向（0..5），用于核验击退与撞击均不改变被推单位原有朝向（N5.2 & N5.4）
    function inst.get_unit_facing(army_ptr, default_dir)
        if inst.facing_state[army_ptr] == nil and default_dir ~= nil then
            inst.facing_state[army_ptr] = default_dir
        end
        return inst.facing_state[army_ptr]
    end

    function inst.set_unit_facing(army_ptr, dir)
        inst.facing_state[army_ptr] = dir
    end

    -- 整场交战（含反击）结算完成后的击退 / 撞击主函数（工单 05 N5.1 & N5.4）
    function inst.resolve_after_battle(ctx)
        local kb_cfg = cfg.knockback
        local attacker = ctx.attacker or 0
        local target   = ctx.target or 0
        local f_before = inst.get_unit_facing(target, ctx.target_facing)

        local res = {
            outcome = "none",
            pushed = false,
            slammed = false,
            push_dir = nil,
            src_area = 0,
            dest_area = 0,
            mode4_ret = nil,
            mode5_ret = nil,
            preview_ret = nil,
            damage_commit_ret = nil,
            preview_dmg = 0,
            slam_dmg = 0,
            morale_delta = 0,
            facing_before = f_before,
            facing_after = f_before,
            pursuit_triggered = false,
            refuge_synced = false,
            lua_line = here_line(0, 231),
        }

        -- 1. 总开关检查（N5.5#5：knockback.enabled = false 时既不推也不撞）
        if not kb_cfg or not kb_cfg.enabled then
            res.outcome = "disabled"
            res.lua_line = here_line(0, 237)
            return res
        end

        -- 2. 仅限主动近战攻击（不含反击 phase==1、不含远程或溅射，工单 03 N4.2）
        if ctx.is_active_attack == false or ctx.is_counter == true or ctx.is_splash == true then
            res.outcome = "not_active_melee"
            res.lua_line = here_line(0, 244)
            return res
        end

        if attacker == 0 or target == 0 or attacker == target then
            res.outcome = "invalid_unit"
            res.lua_line = here_line(0, 250)
            return res
        end

        -- 3. 目标在整场交战后必须仍然存活（N5.1）
        local get_hp = G.Lua_CUnitArmyGetStrength
        if type(get_hp) == "function" and get_hp(target) <= 0 then
            res.outcome = "target_dead"
            res.lua_line = here_line(0, 258)
            return res
        end

        -- 4. 攻击方须具备击退能力
        if not inst.can_attacker_knockback(attacker, ctx.attacker_has_knockback88) then
            res.outcome = "attacker_no_knockback"
            res.lua_line = here_line(0, 265)
            return res
        end

        -- 5. 攻击方与防守方必须相邻（1 格近战，求推开方向 dir 0..5）
        local att_area = inst.get_army_area(attacker)
        local def_area = inst.get_army_area(target)
        res.src_area = def_area
        local dir = inst.get_adjacent_dir(att_area, def_area)
        if dir == nil then
            res.outcome = "not_adjacent"
            res.lua_line = here_line(0, 276)
            return res
        end
        res.push_dir = dir

        -- 6. 目标自身站在城市(9)、要塞(6/7/8)、港口(3)上：不推，也不撞（N5.1）
        local bldg_type = 0
        if type(G.Lua_CUnitAreaGetBuildingType) == "function" then
            bldg_type = G.Lua_CUnitAreaGetBuildingType(def_area) or 0
        end
        if kb_cfg.standing_no_push_no_slam_buildings and kb_cfg.standing_no_push_no_slam_buildings[bldg_type] then
            res.outcome = "standing_building_skip"
            res.lua_line = here_line(0, 288)
            emit_trace(string.format("knockback skip_standing_building target=0x%x bldg=%d", target, bldg_type))
            return res
        end

        -- 7. 免疫击退的目标（26108 / knockback_immune88）：连撞击也不吃（N5.1）
        if inst.is_target_knockback_immune(target, ctx.target_has_immune88) then
            res.outcome = "immune_skip"
            res.lua_line = here_line(0, 296)
            emit_trace(string.format("knockback skip_immune target=0x%x", target))
            return res
        end

        -- 8. 经 Lua_EW6ReadPointer（gb 0x00348800）读取目标格沿攻击方向的下一格 [def_area + 32 + dir*8]
        local dest_area = gated_read_pointer(def_area, 32 + dir * 8)
        res.dest_area = dest_area

        local can_push = false
        if dest_area ~= 0 then
            local m4_ret, _status4, line4 = inst.swap_area_1hex(target, dest_area, false)
            res.mode4_ret = m4_ret
            res.lua_line = line4
            can_push = (m4_ret == 1)
        else
            -- 地图外边缘（邻接指针为 0）：属于被挡（N5.1）
            res.mode4_ret = 0
            res.lua_line = here_line(0, 314)
        end

        -- 9A. 可推开：调用模式 5 执行 1 格推开，同步 EW6_Refuge40.step，朝向不变，不触发追击
        if can_push then
            local m5_ret, _status5, line5 = inst.swap_area_1hex(target, dest_area, true)
            res.mode5_ret = m5_ret
            res.lua_line = line5
            if m5_ret == 1 then
                res.outcome = "pushed"
                res.pushed = true
                if type(G.EW6_Refuge40) == "table" and type(G.EW6_Refuge40.step) == "function" then
                    G.EW6_Refuge40.step(target, def_area, dest_area)
                    res.refuge_synced = true
                end
                inst.forced_displaced_round[target] = ctx.round or 1
                res.facing_after = inst.get_unit_facing(target, f_before)
                safe_ran_text(target, dest_area, cfg.floating_text and cfg.floating_text.knockback)
                emit_trace(string.format(
                    "knockback push attacker=0x%x target=0x%x from=0x%x to=0x%x dir=%d",
                    attacker, target, def_area, dest_area, dir
                ))
                return res
            end
        end

        -- 9B. 被挡（地图边缘 / 有单位 / 地形不可通行 / 海陆不符 / 目的格有建筑）：改为撞击（N5.1 & N5.4）
        res.outcome = "slammed"
        res.slammed = true
        local area_id = 0
        if type(G.Lua_ReadPointerOperation_uint32t) == "function" then
            area_id = G.Lua_ReadPointerOperation_uint32t(def_area, 0x08) or 0
        end
        local preview_dmg = 0
        if type(G.Lua_ChargeArmyGeneral) == "function" then
            preview_dmg = G.Lua_ChargeArmyGeneral(attacker, 20, area_id, 0x45364135) or 0
        end
        res.preview_ret = preview_dmg
        res.preview_dmg = preview_dmg

        local ratio = kb_cfg.slam_damage_ratio or 0
        local slam_dmg = 0
        if preview_dmg > 0 and ratio > 0 then
            slam_dmg = math.max(1, math.floor(preview_dmg * ratio + 0.5))
        end
        res.slam_dmg = slam_dmg

        if slam_dmg > 0 and type(G.Lua_ChargeArmyGeneral) == "function" then
            res.lua_line = here_line(0, 362)
            res.damage_commit_ret = G.Lua_ChargeArmyGeneral(
                attacker,
                1000 + math.min(1000000, slam_dmg),
                area_id,
                0x45364135
            )
        else
            res.lua_line = here_line(0, 370)
            res.damage_commit_ret = 0
        end

        local morale_drop = kb_cfg.slam_morale_drop or 0
        if morale_drop > 0 then
            res.morale_delta = -morale_drop
            if type(G.EW6_NativeQuery) == "function" then
                G.EW6_NativeQuery(69901, target, -morale_drop)
            elseif type(G.Lua_CUnitArmyGetArmyAddMorale) == "function" then
                G.Lua_CUnitArmyGetArmyAddMorale(target, -morale_drop)
            elseif type(G.Lua_CUnitArmyAddMorale) == "function" then
                G.Lua_CUnitArmyAddMorale(target, -morale_drop)
            end
        end

        res.facing_after = inst.get_unit_facing(target, f_before)
        safe_ran_text(target, def_area, cfg.floating_text and cfg.floating_text.slam)
        if slam_dmg > 0 then
            safe_dynamic_num(target, def_area, -slam_dmg)
        end
        emit_trace(string.format(
            "knockback slam attacker=0x%x target=0x%x area=0x%x preview=%d slam_dmg=%d morale=%d",
            attacker, target, def_area, preview_dmg, slam_dmg, res.morale_delta
        ))
        return res
    end

    -- 链式挂载到原版 EW6_OnCommittedAttack 与 EW6_OnBattleStage(3)（工单 03 N0.2 & 工单 05 N5.1）
    function inst.install_battle_hooks()
        local prev_committed = G.EW6_OnCommittedAttack
        G.EW6_OnCommittedAttack = function(token, army, enemy)
            local r = prev_committed and prev_committed(token, army, enemy) or 1
            if type(G.EW6_WSNativeOutcome) == "function" then
                local ok_o, o = pcall(G.EW6_WSNativeOutcome, token, army, enemy)
                if ok_o and o and o.phase == 0 then
                    inst.pending_battle = {
                        attacker = army,
                        target = enemy,
                        is_active_attack = true,
                    }
                end
            end
            return r
        end

        local prev_stage = G.EW6_OnBattleStage
        G.EW6_OnBattleStage = function(stage, fight, counter, attacker)
            local r = prev_stage and prev_stage(stage, fight, counter, attacker) or 0
            if stage == 3 and inst.pending_battle then
                local pb = inst.pending_battle
                inst.pending_battle = nil
                pcall(inst.resolve_after_battle, pb)
            end
            return r
        end
    end
    if type(G.ANANKE88_HasKnockbackImmune) ~= "function" then
        G.ANANKE88_HasKnockbackImmune = function(target_ptr)
            local immune_id = (cfg.knockback and cfg.knockback.immune_equip_id) or 26108
            if type(target_ptr) ~= "number" or target_ptr == 0 then return false end
            if type(G.EW6_FindEffectById) == "function" then
                local ok_e, eff = pcall(G.EW6_FindEffectById, target_ptr, immune_id)
                if ok_e and type(eff) == "number" and eff ~= 0 then return true end
            end
            if type(G.Lua_CUnitArmyGetGeneral) == "function" and type(G.Lua_ReadPointerOperation_uint32t) == "function" then
                local g = G.Lua_CUnitArmyGetGeneral(target_ptr) or 0
                if g ~= 0 then
                    for slot = 1, 3 do
                        local eq_p = gated_read_pointer(g, 0x90 + 8 * slot)
                        if eq_p ~= 0 and G.Lua_ReadPointerOperation_uint32t(eq_p, 0) == immune_id then
                            return true
                        end
                    end
                end
            end
            if type(G.Lua_ChargeArmyGeneral) == "function" then
                local s4 = G.Lua_ChargeArmyGeneral(target_ptr, 191, 0, 0x8000699f) or 0
                if s4 == immune_id then return true end
            end
            return false
        end
    end

    return inst
end

return M
-- ANANKE88 END
