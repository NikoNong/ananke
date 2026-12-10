-- src/lua/ANANKE88_config.lua
-- 工单 03 N0#10 / 工单 05 N5-N8 / 补充工单 09 N1.3 & N1.7：ANANKE 机制统一参数配置表
-- 所有 Lua 机制模块与效果规则统一读取本表，不在业务代码里硬编码数值或颜色常量。
-- ANANKE88 BEGIN

local ANANKE88_CONFIG = {
    -- 全局调试开关（正式包默认 false；置为 "force_100" 或 "force_0" 时可强制概率检定为 100% 或 0%）
    debug = {
        enabled = false,
        force_prob = nil, -- nil | 0 | 100
        trace_prefix = "ANANKE88",
    },

    -- 战场中文飘字颜色与文本配置（Lua_CEntityFightAddRanTextAnim 第 3 参数为小端 uint32 0xAABBGGRR）
    -- 换算关系：0xAABBGGRR 中低字节 [7:0]=R, [15:8]=G, [23:16]=B, [31:24]=A；对应视觉十六进制 #RRGGBB
    floating_text = {
        knockback = { text = "击退", color_abgr = 0xFF7AD8FF, rgb_hex = "#FFD87A", color_name_zh = "暖琥珀金" },
        slam      = { text = "撞击", color_abgr = 0xFF4A6BFF, rgb_hex = "#FF6B4A", color_name_zh = "珊瑚橙红" },
        pursuit   = { text = "追击", color_abgr = 0xFF40A9FF, rgb_hex = "#FFA940", color_name_zh = "明橘黄" },
        backstab  = { text = "背击", color_abgr = 0xFF4F4DFF, rgb_hex = "#FF4D4F", color_name_zh = "鲜朱红" },
    },

    -- N5 击退与被挡撞击机制配置（对应 so 补丁① SwapArea 模式 4/5）
    knockback = {
        enabled = true,                 -- 总开关：false 时既不推开也不触发撞击（N5.5#5）
        slam_damage_ratio = 0.25,       -- 被挡撞击伤害比例：攻击方普通攻击预览伤害 × 0.25（无小数四舍五入，N5.4）
        slam_morale_drop = 1,           -- 被挡撞击士气档位扣减量（点，范围 0..3，N5.4）
        effect_anim_push = 11,          -- 推开时现成特效动画 ID（def_effectsanim.xml）
        effect_anim_slam = 12,          -- 撞击时现成特效动画 ID（def_effectsanim.xml）
        -- 目标自身站在以下建筑类型上时：不推，也不撞（N5.1：3=港口, 6/7/8=要塞族, 9=城市）
        standing_no_push_no_slam_buildings = {
            [3] = true, -- 港口
            [6] = true, -- 要塞
            [7] = true, -- 大型要塞
            [8] = true, -- 海岸炮台/防线要塞
            [9] = true, -- 城市
        },
        -- 具备击退能力的兵种规则与显式兵种 ID 名单（工单 05 N0.C#3 / N5.1 / lists/knockback_units.csv）
        auto_heavy_cavalry = true,      -- 原版重骑兵（Type=2 且 DefenseMode 为 4 或 504，加特例 8451）
        unit_ids = {
            -- 原版特例重装骑士 + 原版 8 种战象 + 原版 5 种方阵
            [8451]   = true, -- 英格兰皇家骑士（特例 DefenseMode=1）
            [858]    = true, -- 印度战象
            [1455]   = true, -- 伽色尼战象
            [3458]   = true, -- 东南亚战象
            [8514]   = true, -- 波斯战象
            [8545]   = true, -- 迦太基战象
            [8572]   = true, -- 北非战象
            [200060] = true, -- 莫卧儿战象
            [510012] = true, -- 王室战象
            [812]    = true, -- 瑞士长枪方阵
            [828]    = true, -- 苏格兰长矛方阵
            [6401]   = true, -- 佛兰德斯长矛方阵
            [8412]   = true, -- 雇佣长枪方阵
            [200018] = true, -- 西班牙大方阵
            -- ANANKE 古典时代战象、方阵、重骑冲锋与战车（U_ANC_02..U_ANC_19）
            [400002] = true, -- U_ANC_02 青铜双轮战车贵族
            [400004] = true, -- U_ANC_04 古风城邦重装步兵
            [400005] = true, -- U_ANC_05 斯巴达公民重步兵
            [400009] = true, -- U_ANC_09 马其顿萨里莎长矛方阵
            [400010] = true, -- U_ANC_10 马其顿伙伴骑兵
            [400011] = true, -- U_ANC_11 银盾军团
            [400012] = true, -- U_ANC_12 希腊化战象（附象塔）
            [400019] = true, -- U_ANC_19 萨珊萨瓦兰／帕尔米拉铁甲具装骑兵
        },
        immune_equip_id = 26108,        -- 专属装备 26108：无法被击退（连撞击也不吃）
    },

    -- N6 朝向、背击与地图层覆层配置（对应 so 补丁③ 0x01f32000 'FACE' 共享缓冲区）
    facing = {
        enabled = true,                 -- 朝向与背击机制开关
        arrow = true,                   -- 地图层常显朝向箭头开关（对应缓冲区 flags bit 0）
        rear_highlight = true,          -- 选中己方单位时敌军背后 3 格高亮开关（对应缓冲区 flags bit 1）
        backstab_infantry_bonus_pct = 25, -- 装备 26170 背击步兵伤害加成（%）
        overlay_buffer_rva = 0x01F32000,  -- libeuropean-war-6w.so .bss 覆层共享区虚拟地址偏移
        overlay_magic_u32  = 0x46414345,  -- 小端 uint32 'FACE'（字节序列 45 43 41 46）
        overlay_max_items  = 2046,        -- 单帧最大覆层项数（16384 B 缓冲区上限）
    },

    -- N8 撤退追击配置（按工单 08 N0.A 与补充工单 09 N0.1：追击暂未放行，保持禁用）
    pursuit = {
        enabled = false,                -- 未放行，严禁启用
        damage_ratio = 0,               -- 待追击放行与 Gemini 设计说明确认后启用
        morale_drop = 0,
        immune_sea_equip_id = 26111,
    },
}

return ANANKE88_CONFIG
-- ANANKE88 END
