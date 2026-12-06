# ANANKE 原生模块（r92）49 项决定解耦审计矩阵

- 审计源目录：`reference-source/native-project/r92/native`（共 `467` 个文件）
- 洁净保留（`RETAIN_CLEAN`）：`389` 项
- 需解耦改造后迁入（`RETAIN_NEEDS_DECOUPLING`）：`44` 项
- 严格剔除禁止迁入（`EXCLUDE_REMOVED`）：`34` 项

## 一、严格剔除清单（EXCLUDE_REMOVED）

| 文件名 | 排除依据 | 在 build_native92.py 引用 |
|---|---|---|
| `active92.S` | `general_active_tactics_F008` | `True` |
| `active92.c` | `general_active_tactics_F008` | `True` |
| `active92.h` | `general_active_tactics_F008` | `False` |
| `ai_policy2922.c` | `national_policy` | `True` |
| `ai_policy2922.h` | `national_policy` | `False` |
| `ai_tactics2922.c` | `general_active_tactics_F008` | `True` |
| `ai_tactics2922.h` | `general_active_tactics_F008` | `False` |
| `drawer_actions2925.def` | `battle_shortcut_drawer_F007` | `False` |
| `harbor_events136.c` | `legacy_raven_campaign_content_F034` | `True` |
| `harbor_events136.h` | `legacy_raven_campaign_content_F034` | `False` |
| `harbor_origin136.S` | `legacy_raven_campaign_content_F034` | `True` |
| `policy195.S` | `national_policy` | `True` |
| `policy195.c` | `national_policy` | `True` |
| `policy195.h` | `national_policy` | `False` |
| `policy195.ld` | `national_policy` | `True` |
| `policy_core195.c` | `national_policy` | `True` |
| `policy_data195.h` | `national_policy` | `False` |
| `progression104.c` | `legacy_rank_title_progression_F018` | `True` |
| `progression104.h` | `legacy_rank_title_progression_F018` | `False` |
| `raven_orders138.c` | `legacy_raven_campaign_content_F034` | `True` |
| `raven_orders138.h` | `legacy_raven_campaign_content_F034` | `False` |
| `raven_reward142.S` | `legacy_raven_campaign_content_F034` | `True` |
| `raven_reward142.c` | `legacy_raven_campaign_content_F034` | `True` |
| `raven_routes139.S` | `legacy_raven_campaign_content_F034` | `True` |
| `raven_routes139.c` | `legacy_raven_campaign_content_F034` | `True` |
| `raven_routes139.h` | `legacy_raven_campaign_content_F034` | `False` |
| `raven_story137.S` | `legacy_raven_campaign_content_F034` | `True` |
| `raven_story137.c` | `legacy_raven_campaign_content_F034` | `True` |
| `raven_story137.h` | `legacy_raven_campaign_content_F034` | `False` |
| `raven_unlock143.c` | `legacy_raven_campaign_content_F034` | `True` |
| `skills98.S` | `legacy_passive_rework_F015` | `True` |
| `skills98.c` | `legacy_passive_rework_F015` | `True` |
| `skills98_tables.h` | `legacy_passive_rework_F015` | `True` |
| `ui_scale2930.inc` | `manual_ui_scaling_F001` | `False` |

## 二、必须解耦改造模块（RETAIN_NEEDS_DECOUPLING）

| 文件名 | 解耦要求 | 命中违禁符号 |
|---|---|---|
| `actions92.S` | 扫描到跨模块引用违禁符号: active92 | `active92` |
| `actions92.c` | 扫描到跨模块引用违禁符号: active92 | `active92` |
| `ai2918.c` | 扫描到跨模块引用违禁符号: ai_tactics2922 | `ai_tactics2922` |
| `ai_player2922.c` | 剥离 ai_tactics2922 / ai_policy2922 电脑主动战法与国策施放链，保留拟人 AI 核心决策 | `ai_policy2922`, `ai_tactics2922` |
| `battle72.c` | 扫描到跨模块引用违禁符号: active92 | `active92` |
| `battle_drawer2925.inc` | 扫描到跨模块引用违禁符号: drawer2925, drawer_actions2925, btn_intrinsic_open92 | `drawer2925`, `drawer_actions2925`, `btn_intrinsic_open92` |
| `battle_hud176.c` | 分离独立军情(military_intelligence)与移动撤回(F003)入口，剥离快捷栏与战法按钮 | `active_bind92`, `drawer2925`, `btn_intrinsic_open92` |
| `campaign63.c` | 扫描到跨模块引用违禁符号: policy195, active92 | `policy195`, `active92` |
| `campaign_mission2922.c` | 扫描到跨模块引用违禁符号: raven_story, 27401 | `raven_story`, `27401` |
| `campaign_mission_data2922.h` | 扫描到跨模块引用违禁符号: 27401, 27964 | `27401`, `27964` |
| `campaign_view144.c` | 仅保留 52 章(0-51)与前传 12 章(201-212)封面焦点绑定，排除 chapter_52..58（F034） | `27401`, `27964` |
| `chapter_cover_data2925.h` | 裁剪掉 chapter_52..58 封面，保留 0..51 原版保留封面 | `27401`, `27964` |
| `city_recruit_map2930.h` | 扫描到跨模块引用违禁符号: ai_policy2922 | `ai_policy2922` |
| `city_recruitment_ui2930.inc` | 扫描到跨模块引用违禁符号: drawer2925 | `drawer2925` |
| `counter92.c` | 扫描到跨模块引用违禁符号: active92 | `active92` |
| `ember_reward.inc` | 扫描到跨模块引用违禁符号: 27401 | `27401` |
| `enemy_strength2918.c` | 保留难度梯度(difficulty_levels)，剥离旧国策/主动战法修正 | 无 |
| `entities92.c` | 扫描到跨模块引用违禁符号: active92 | `active92` |
| `equipment_growth2937.c` | 改为仅校验前传新增专武(26101+)与原版12.4/12.5成长契约，不整表导入旧29项 | 无 |
| `faction_details2913_ui.inc` | 扫描到跨模块引用违禁符号: drawer2925 | `drawer2925` |
| `faction_runtime2913.c` | 保留国家军制差异(F020)，解耦悬空的 EW6_CrownlessRelation136 依赖 | `active92` |
| `faction_runtime2913.h` | 扫描到跨模块引用违禁符号: active92 | `active92` |
| `forms165.c` | 扫描到跨模块引用违禁符号: ui_scale2930 | `ui_scale2930` |
| `history92.c` | 扫描到跨模块引用违禁符号: active92, raven_story | `active92`, `raven_story` |
| `nameplate_data110.h` | 扫描到跨模块引用违禁符号: 27401 | `27401` |
| `native10.ld` | 扫描到跨模块引用违禁符号: active92 | `active92` |
| `raven105.ld` | 剔除 raven_story 链接段保留（F034） | `raven_story` |
| `raven_flow141.c` | 扫描到跨模块引用违禁符号: 27401 | `27401` |
| `realism2918.c` | 补齐 EW6_CrownlessRelation136 与 EW6_RealismSupplyMorale2922 真实原版接口绑定（禁止空实现） | 无 |
| `recommend92.S` | 保留配将推荐跳板，移除 drawer_stock_click2925 / drawer_close_controls2925(F007) | `drawer_stock_click2925` |
| `rewards148.S` | 扫描到跨模块引用违禁符号: 27401 | `27401` |
| `rewards148.c` | 扫描到跨模块引用违禁符号: 27401, 27964 | `27401`, `27964` |
| `saveguard2915.c` | 适配 ANANKE 双轨读档（conquest1..31/101..110 + mcs1..6）与防覆盖守卫 | 无 |
| `stage_cover_data2922.h` | 裁剪掉 27401-27964 旧薪火史关卡条目，保留 437 个保留关卡映射 | `27401`, `27964` |
| `stage_preview148.h` | 扫描到跨模块引用违禁符号: 27401, 27964 | `27401`, `27964` |
| `stage_reward2918.S` | 扫描到跨模块引用违禁符号: 27401 | `27401` |
| `stage_reward2918.c` | 扫描到跨模块引用违禁符号: 27401 | `27401` |
| `stage_thumbnail2918.c` | 仅保留 437 个原版保留关 + 48 个前传关(28001-28048)，彻底移除 27401-27964 | 无 |
| `turns92.S` | 去除战法与国策回合钩子跳板，仅保留净化的回合派发桩 | 无 |
| `turns92.c` | 剥离 active_turn92 / policy_turn195 调用，保留回合事务、补给/迷雾/外交、F035/F036 优化与诊断 | `policy195`, `ai_policy2922`, `active92` |
| `ui50.S` | 同步裁剪旧快捷抽屉和 UI 缩放钩子 | 无 |
| `ui50.c` | 保留军情、撤回与查将入口绑定；剥离 manual_ui_scaling 与旧快捷抽屉绑定 | 无 |
| `ui52.c` | 保留设置页常规开关与自动五比例，彻底剥离 ui_scale_value2930/store/show 手动缩放(F001) | `ui_scale_value2930`, `ui_scale_store2930`, `ui_scale_show2930` |
| `world105.c` | 扫描到跨模块引用违禁符号: active92 | `active92` |
