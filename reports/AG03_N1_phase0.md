# ANANKE Antigravity 工单 03 — N1 只读核查报告（Phase 0）

- **阶段状态**：Phase 0（纯只读核查，未修改任何受跟踪工程文件，未写入任何补丁代码）
- **核查基线**：
  - 引擎基线包：`vendor/engine_baseline_12.9/`（来源 `ANANKE_引擎基线_12.9明文.zip`，SHA-256 `482c7fa41000f187b3c84998cd340688578d08282b8b3fef866aa4d9458ef2a2`，`md5sum -c MD5SUMS.txt` **51/51 OK**）
  - 12.9 原版包：`vendor/stock/ttzl12.9_stock.apk`（SHA-256 `77310eaf1ad0aa94ada14bbf73760936c783b7577569b03ab73304e68b1dc7c6`）
  - 反汇编对象：`so/libeuropean-war-6w.so`（下称 `ew`）、`so/libgreenbox.so`（下称 `gb`）
- **配套三份清单及 SHA-256**：
  - `lists/large_units.csv`：`b974706d07c3f10d1142ecaa9c8ec5db2ae4326a3343ac3e4f8d06ec8a7cf8fd`（175 行：12.9 战象 9 + 重骑 163 + ANANKE 已建表候选 3）
  - `lists/pursuit_units.csv`：`d1a4f8a22a84d5d9424b731b9aef8074ec8312cb0a580b1aa58386217c9c96f1`（1,605 行全量标注：带 542 / 不带 1,063）
  - `lists/knockback_units.csv`：`0943996371dde31d8098c72e3c94acc7fed09ddfa096c256143bf8fef858b3fe`（189 行：12.9 重骑 163 + ANANKE `U_ANC_01–20` 候选 8 + `U_ANC_21–38` 标注未接入 18）

---

## 0. 关键阻塞项与高优前置拍板清单（供 Lucian 审阅）

在进入编码前，本次只读核查发现 **1 处硬阻塞** 与 **4 处关键引擎约束**，请 Lucian 审阅拍板：

1. **【硬阻塞 — N1.2 / N4 击退】原版 `Lua_EW6SwapArea(army, dest, 2/3)` 仅接受「直线 2 格」且无条件拒绝海洋格**
   - 反汇编 `ew:0x817c16c..0x817c258` 实证：模式 2/3 是专为「半回旋」硬编码的 2 格直线移动——它枚举 `dir=0..5` 计算两步后的格子 `two_step = [mid+32+dir*8]`，**只要 `dest != two_step` 直接返回 0**；且 `ew:0x817c140..0x817c150` 无条件拒绝 `terrain == 1`（海洋）与 `11`（礁石）。
   - **直接后果**：在不改 `.so` 的前提下，调用 `Lua_EW6SwapArea(target, neighbor(tile, dir), 2/3)` 执行 **1 格击退** 必然永远返回 `0`（推不动陆军，也推不动舰船）。且 `libgreenbox.so` 中不存在其他单位位移 `Lua_*` 接口；若仅靠 Lua 写内存指针修改 `[area+296]`/`[army+208]`，无法调用原生的归属刷新 `ew:0x1f1bfc`、单位表现刷新 `ew:0x1959ec` 与地图刷新 `ew:0x1bc2a4`，极易引发模型悬空/领土错位或闪退。
   - **可选方案请拍板**：
     - **方案 A（推荐）**：允许对 `libeuropean-war-6w.so` 的 `ew:0x817c000` 做一个极小的、仅限 ANANKE 模式的扩展（例如新增 `mode=4/5` 支持 1 格击退并按海陆类型分别校验，完全不影响原版 `mode=0/1/2/3` 与半回旋）。
     - **方案 B（纯不改 `.so` 替代）**：若严格禁止改 `.so`，则无法使用原生 1 格位移动画——只能将击退改为「推进 2 格（仅限陆军）」或「仅保留原地撞击伤害+扣士气（不位移）」。
2. **【重要约束 — N1.1】`lua/ew6_ws_engine.lua` 存在 128 KiB（131,072 字节）硬上限**
   - 原版文件已占 `120,762` 字节，剩余仅 `10,310` 字节；上限同时在 `gb:0x368850` 与 `gs_greenbox.lua:1158` 双重强制。因此 `ew6_ws_engine.lua` 中只放紧凑的白名单登记项，所有 `ANANKE88` 机制逻辑与 `ANANKE88_config.lua` 参数表必须放在 `gs_greenbox.lua`（或 `ew6_queries.lua`）中。
3. **【重要约束 — N1.4 / N6 背击】`EW6_TrapAction`（op 79/74/78）受 `EW6_MovementTracked79` 门控，且 op 79 会跳过无将领单位**
   - 原版只对持有 `self_moved79` 类 buff 的单位触发 op 79/74/78；N6 必须链式包装 `EW6_MovementTracked79`（`gs_greenbox.lua:5036`）使其对所有存活单位返回 `1`。同时因 `ew:0x6400058` 在 op 79 处检查了 `[army+48] != 0`（无将领则跳过），而 op 74（`ew:0x6200408`）已 NOP 掉将领检查，**背击朝向更新必须以 op 74（每步进入新格，含无将领单位）为主钩点，op 78 负责撤销移动还原**。
4. **【重要约束 — N1.11 / N2】`legion|0|EW6.NormalAttack` 不排除反击；`building|1|EW6.Type` 在 `native_building_attack` 恒为 0**
   - `self_normal79`（`gs_greenbox.lua:2452`）仅表示 `not EW6_ACTIVE_DAMAGE_PREVIEW79`（普攻 vs 主动技能），反击时仍为 `true`；26179「先手」须配合 `counter_self`/`EW6.CommittedAttack` 或交战阶段标记排除反击。
   - 26195「对港口伤害」不能挂在 `native_building_attack`（`gs_greenbox.lua:6143` 传 `enemy=0`），须挂在传入真实 `enemy` 的 `native_damage` / `damage_percent` 阶段；且原版港口建筑（Id 13 海军、Id 39 二级船坞）的 `ArmyId=0`（无独立建筑耐久体，仅在攻击停泊/驻守在港口格上的敌军时 `enemy` 非空）。
5. **【重要确认 — N1.12 / N1.17 / N1.18】三份兵种名单请 Lucian 审阅确认**
   - `lists/large_units.csv`（26197 生效前保持参数留空）、`lists/pursuit_units.csv`、`lists/knockback_units.csv` 已按 12.9 字段生成；`U_ANC_21–38` 在当前工作区尚未接入，已在清单中如实标明。

---

## N1.1 运行时加载文件与加载顺序

### 结论
1. **实际运行时加载的文件**（由 `ew:0x6f3a000..0x6f3b400` 路径重定向表统一规范化）：
   - `assets/lua/gs_greenbox.lua`（`data/gs_greenbox.lua` 与 `lua/ew6_greenbox.lua` 均重定向至此；且 `lua/gs_greenbox.lua` 与 `data/gs_greenbox.lua` 原版 MD5 相同：`aa390b0ec46daf68081a7da1acbebe23`）
   - `assets/lua/ew6_common_rules.lua`（`data/ew6_common_rules.lua` 重定向至此；两份 MD5 相同：`9d478d40f681eb55e7b374ac2bfb28da`）
   - `assets/lua/ew6_ws_engine.lua`（**`120,762` 字节，MD5 `9f0d17fd2ae3e0e9356cbf2bf7781e4f`**；`data/ew6_ws_engine.lua` 为旧版 `106,802` 字节 MD5 `2c10a64ee45c83c03fa6d0bccfac5794`，运行时被重定向至 `lua/ew6_ws_engine.lua`）
   - `assets/config/ew6_buff.xml`（`data/ew6_buff.xml` 与 `lua/ew6_buff.xml` 均重定向至此；两份 MD5 相同：`c8525ad0004c4ea0f1af025ab10ff14a`）
   - `assets/lua/ew6_state.lua`（MD5 `346e099ffe6f37916bc359dc5cb4ef1d`）
   - `assets/lua/ew6_queries.lua`（MD5 `ebb4cab62384b07bbaf3d2d15d7caec8`）
   - 顺带核实：`data/EquipmentSettings.json` 重定向至 `json/EquipmentSettings.json`（`ew:0x6f3952c`）。
2. **加载顺序**（均在 `gs_greenbox.lua` 顶层初始化期间按序执行）：
   1. 原生启动加载 `lua/gs_greenbox.lua`（`ew:0x1859030`，字符串 `ew:0x185ab5e`）
   2. `Lua_EW6ReadCommonRules()`（`gb:0x32c800`，上限 64 KiB `0x10000`）加载 `lua/ew6_common_rules.lua`（`gs_greenbox.lua:94–129`）
   3. `EW682LoadModule(1, 'ew6_state.lua')` 通过 `Lua_EW6ReadModule(1)`（`gb:0x839400 -> 0x83a000 -> 0x83f000 -> 0x857000`，上限 256 KiB）加载 `lua/ew6_state.lua`（`gs_greenbox.lua:82–91, 360`）
   4. `Lua_EW6ReadEngineRules()`（`gb:0x368800`，注册于 `gb:0x368628`，**硬上限 128 KiB = `0x20000` = `131,072` 字节**，见 `gb:0x368850` 与 `gs_greenbox.lua:1158`）加载并实例化 `lua/ew6_ws_engine.lua`（`gs_greenbox.lua:1157–1177`）
   5. `Lua_EW6ReadModule(0)`（上限 4 MiB）读取 `config/ew6_buff.xml`（`gs_greenbox.lua:1179`），由 `V6_COMPILER.compile` 编译（`gs_greenbox.lua:1205`）
   6. `EW682LoadModule(2, 'ew6_queries.lua')` 通过 `Lua_EW6ReadModule(2)`（上限 256 KiB）加载 `lua/ew6_queries.lua`（`gs_greenbox.lua:2229`）
3. **补丁同步要求**：后续交补丁时按工单 N0 第 7 条同步维护 `lua/`、`config/` 与 `data/` 两边路径，同时严格控制 `lua/ew6_ws_engine.lua` 总大小 `<= 131,072` 字节（当前余量 `10,310` 字节）。

---

## N1.2 `Lua_EW6SwapArea(army, x, mode)` 四种模式核查（含 N4 阻塞实证）

### 代码出处
- `libgreenbox.so`：`gb:0x847000`（Lua 注册桥接）→ 经主分发跳至 `ew:0x1ddf0dc`
- `libeuropean-war-6w.so`：
  - 模式 0 / 1 入口：`ew:0x1ddf0e0..0x1ddf2dc`，校验函数 `ew:0x1ddf2e0`
  - 模式 2 / 3 入口：`ew:0x817c000..0x817c384`（由 `ew:0x1ddf0dc` 路由，原版半回旋调用见 `gs_greenbox.lua:12645–12716` `canCaracole`）

### 四种模式精确语义与原生已检/未检项
| mode | 参数 `(army, x, mode)` | 含义 | 原生已检查项 | 原生未检查/硬编码限制 |
|---|---|---|---|---|
| `0` | `(armyA, armyB, 0)` | 互换合法性预检 | 对齐指针、`armyA != armyB`、双方存活（`[army+68]>=1`）、非建筑类（`cfg->Type` 不在 `{5,6,7,8}`，`ew:0x1ddf38c`）、两格均无建筑（`[area+232]==0`）、格子占用一致（`[area+296]==army && [area+304]==1`）、归属国一致且有效、士气非崩溃（`[army+100]!=-3`）、同地图（`[area+464]`）、海陆同性（`([areaA+108]==1)==([areaB+108]==1)`）。返回 `1`（友军）/ `2`（敌军）/ `0`（非法）。 | — |
| `1` | `(armyA, armyB, 1)` | 执行双单位互换 | 同 `mode=0`，通过后互换 `[area+296]`/`[army+208]`/坐标/归属并刷新表现。 | — |
| `2` | `(army, destArea, 2)` | 移入空格预检 | 指针合法、`dest != start`、归属国有效、`[start+296]==army`、存活（`[army+68]>=1`）、同地图、`[dest+20]!=0`、`[dest+108]!=8`、目标格为空（`[dest+296]==0 && [dest+304]<=0`）、调用 `GetTerrainType(dest)`（`ew:0x1f077c`）**拒绝 `1`(海洋) 与 `11`(礁石)**（`ew:0x817c140..0x817c150`）、调用 `GetBuildingType(dest)`（`ew:0x1f0974`）**仅拒绝 `9`(城市)**、调用通行耗费检查 `ew:0x1f2cd4(dest, cfg, opp_dir)` 拒绝 `<0`。 | **① 硬编码直线 2 格检查（`ew:0x817c16c..0x817c258`）**：枚举 `dir=0..5`，要求 `two_step = [[start+32+dir*8]+32+dir*8] == dest`，**传入 1 格邻格必返回 0**；<br>**② 无条件拒绝海洋(1)与礁石(11)**：舰船无法使用 mode 2/3；<br>**③ 仅拒绝建筑类型 `9`（城市）**：不拒绝要塞(6/7/8)与港口(3)，若允许进建筑格需 Lua 补检。 |
| `3` | `(army, destArea, 3)` | 执行移入空格 | 先走完整 `mode=2` 校验，再置空 `start`、写入 `dest`、复制浮点坐标 `[dest+12,+16] -> [army+248,+252]`，并调用 `ew:0x1f1bfc`（领土归属）、`ew:0x1959ec`（单位视觉）、`ew:0x1bc2a4`（地图格）刷新。 | 同 `mode=2`（直线 2 格硬限制 + 禁海洋）。 |

### 结论与对 N4 的影响
`Lua_EW6SwapArea` 模式 2/3 **无法用于 1 格击退**（永远返回 `0`），也无法击退海上的舰船；且 `libgreenbox.so` 中无其他位移 `Lua_*` 接口。详见第 0 节阻塞方案，待 Lucian 拍板。

---

## N1.3 `EW6_OnCommittedAttack` 与 `EW6_OnBattleStage` 调用时机

### 代码出处
- 原生战斗主流程：`ew:0x24e974..0x24f310`
- 战斗阶段钩子：`ew:0x17d0600 -> 0x17d8600`（stage 1）、`ew:0x17d9000`（stage 2）、`ew:0x17d878c..0x17d87a8`（stage 3）
- 攻击提交钩子：`ew:0x24f2a0 -> 0x17c0600 -> 0x17d0a00`（`phase=0`）、`ew:0x24f2d0 -> 0x17c0600 -> 0x17d0a00`（`phase=1`）
- Lua 端定义：`gs_greenbox.lua:3244–3262`（`EW6_OnBattleStage`）、`gs_greenbox.lua:4855–4890`（`EW6_OnCommittedAttack`）

### 实证调用顺序
1. **交战开始**：`ew:0x17d8624..0x17d8630` 调用 `EW6_OnBattleStage(1, fight, 0, 0)`，压入 `EW622Frames` 帧。
2. **主攻伤害结算**：`ew:0x24ec84..0x24edb0` 扣除守方兵力。
3. **反击前钩子与反击伤害结算**：若 `[fight+316] != 0`（存在反击），`ew:0x17d906c` 调用 `EW6_OnBattleStage(2, fight, counter, attacker)`（触发 `counter_before_commit`），随后 `ew:0x24eddc`（`bl 0x1f20b4`）执行反击扣血。
4. **主攻提交（`o.phase == 0`）**：`ew:0x24f2a0` 经 LR=`0x24f2a4` 在 `ew:0x17d0a7c..0x17d0ab8` 置 `o.phase = 0`，调用 `EW6_OnCommittedAttack(token, attacker, defender)`。
5. **反击提交（`o.phase == 1`）**：若存在反击，`ew:0x24f2d0` 经 LR=`0x24f2d4` 在 `ew:0x17d0a8c..0x17d0a9c` 置 `o.phase = 1`，调用 `EW6_OnCommittedAttack(token, defender, attacker)`。
6. **整场交战结束**：`ew:0x17d878c..0x17d87a8` 调用 `EW6_OnBattleStage(3, fight, 0, 0)`，排空 `frame.queue` 中的延迟伤害（`EW622ApplyDamage`）并弹出 `EW622Frames`。

### 结论
- **先后顺序**：主攻 `o.phase == 0` 严格先于反击 `o.phase == 1`。
- **主攻提交时反击状态**：此时反击的原生扣血已经执行，但反击的 Lua `phase == 1` 提交事件与 `stage == 3` 队列伤害尚未执行。
- **N4 击退最佳安全挂点**：在 `EW6_OnCommittedAttack` 的 `o.phase == 0` 登记待击退意图（附交战帧 `fight` 标识），在 **`EW6_OnBattleStage(stage == 3)` 原有逻辑执行完毕之后** 统一结算击退/撞击——此时主攻、反击及所有队列伤害均已彻底结束，且双方存活状态为最终真值。

---

## N1.4 `EW6_TrapAction` 操作码 79、74、78 核查

### 代码出处
- `op == 79`：`ew:0x1f13d0 -> ew:0x6400000` 及 `ew:0x6300090`
- `op == 74`：`ew:0x1f1958 -> ew:0x62003e8`（紧接 `op == 76` 陷阱触发 `ew:0x6200480`）
- `op == 78`：`ew:0x1bc80c -> ew:0x63000bc`
- 统一门控函数：`ew:0x6f17bc8(army)` → `TrapTracked(0x6200050)` 或 `EW6_NativeQuery(791, army, 0) > 0`
- Lua 端路由：`gs_greenbox.lua:8029`（`kind == 791` → `EW6_MovementTracked79`）、`gs_greenbox.lua:5036–5055`（`EW6_MovementTracked79`）、`gs_greenbox.lua:4268–4277`（`EW6_Refuge40.undo`）

### 核查结论
| 操作码 | 调用时机 | 参数 `(a, op, x, y)` | 频次与限制 |
|---|---|---|---|
| `79` | 移动指令开始时 | `(army, 79, origin_area_id, 0)` | 每次移动指令调一次；**注意 `ew:0x6400058` 检查了 `ldr x10, [army, #48]; cbz x10`，无将领单位会跳过 op 79**。 |
| `74` | **每走 1 格进入新格时**（不是整段只调一次） | `(army, 74, to_area_ptr, from_area_ptr)` | 每踏入 1 个新格调一次（`ew:0x1f1944` 单步移动流程）；`ew:0x6200408` 已 NOP 掉将领检查，**无将领单位同样触发**。 |
| `78` | **撤销移动（Undo Move）时** | `(army, 78, origin_area_id, 0)` | `ew:0x1bc7a0..0x1bc830` 将部队退回起点格并恢复行动力后触发，调用 `EW6_Refuge40.undo(a)`。 |

- **对 N6 背击的关键要求**：三个操作码全部受 `ew:0x6f17bc8` 门控，默认只对带 `self_moved79` 规则的单位开放；实现 N6 时必须包装 `EW6_MovementTracked79(a)` 对所有存活单位返回 `1`，并以 `op == 74` 的 `(from_area, to_area)` 计算最后一步朝向、`op == 78` 还原移动前朝向。

---

## N1.5 回合钩子与 `OFFSET_B1728_START_AREA`

### 代码出处
- 回合开始：`ew:0x1f4088 -> ew:0x271114 (x7=22) -> gb:0x112a08 -> gb:0x100828` → `LuacCUnitGetAreaTurnBegin(areaptr)`（`gs_greenbox.lua:1015, 8971, 9989`）
- 回合结束：`ew:0x1f40c4 -> ew:0x271128 (x7=23) -> gb:0x112904 -> gb:0x1007d0` → `LuacCUnitGetAreaTurnEnd(areaptr)`（`gs_greenbox.lua:1037, 7902`）
- 起点格记录：`gs_greenbox.lua:348`（`OFFSET_B1728_START_AREA = 0x70`）、`gs_greenbox.lua:1001`（`SetArmyExtState(army, OFFSET_B1728_START_AREA, areaptr)`）

### 核查结论
1. **调用粒度**：原生在回合开始/结束遍历当前阵营的地图格，对每个占格单位分别调用一次 `LuacCUnitGetAreaTurnBegin(areaptr)` 与 `LuacCUnitGetAreaTurnEnd(areaptr)`。
2. **`OFFSET_B1728_START_AREA`**：确为记录单位本回合开始时的 `areaptr`（同时于 `0x78` 记录 `OFFSET_B1728_START_ROUND`）。但需注意它保存在 `ExtState` 内存指针而非读档持久化临时变量中——按 N5 第 11 条要求，读档恢复时应把「起点格的稳定 ID（或格子坐标/偏移）」存入经 `EW6_RegisterTempVar` 登记的临时变量中。
3. **回合结束钩子内造成伤害与播动画的安全性**：**安全**。原版 `gs_greenbox.lua:7902–7929`（灼烧/持续扣血逻辑）已直接在 `LuacCUnitGetAreaTurnEnd` 内执行扣血与 `Lua_CEntityFightAddDymnaicTextAnim` 飘字；且原生调用点返回后 `ew:0x1f40c8` 会重新判空 `[x19+296]`（单位死亡后置空不会解引用悬空指针）。

---

## N1.6 伤害预览与提交接口（`Lua_ChargeArmyGeneral` op 20 与 `1000+amount`）

### 代码出处
- `ew:0x1f61b4 -> ew:0x81bc008 / ew:0x6f072a8`（魔数 `0x45364135` = `"E6A5"`）→ `ew:0x6f02b7c -> ew:0x6f0ff98`
  - `op == 20`：`ew:0x6f100ec..0x6f10178`
  - `op == 1000 + amount`（`1001..1001000`）：`ew:0x6f10184..0x6f101f4`

### 核查结论
1. **非交战时机调用**：**可以**。`op == 20` 仅校验攻守单位与格子指针有效、且外交为敌对（`ew:0x6f0fed0 == 2`），随后直接调用战斗场景伤害估算 `ew:0x1c2b000(battle_scene, atk_area_id, tgt_area_id, &dmg, &aux)` 并钳位返回 `[0, 1000000]`，不依赖任何活跃战斗帧。
2. **提交伤害的副作用**：`op == 1000 + amount` 内部先经 `ew:0x6f02458(target, amount)`（注意：此函数会对传入 `amount` 应用目标原生减伤/护盾折算，设计数值与单元测试需知悉），再直接调用 `ew:0x1f20b4(target_area, dmg, attacker_country)`（`CUnitArea::ArmySubStrength`，经 `0x2075410` 保留致命复活判定），返回 `(hp_before - hp_after) + 1`（致死返回 `hp_before + 1`）。**不会触发反击、暴击或连击**，且可以致死。

---

## N1.7 连击结算（`native_combo` 45/46/47 与 `native_reactivation` 28/29）

### 代码出处
- `ew6_queries.lua:213–217`：
  - `{'native_reactivation', 28, 29}`
  - `{'native_combo_stop', 40, 41}`
  - `{'native_combo', 45, 46, 47}`
- `ew6_queries.lua:261–276`：`EW658.probabilityQuery(kind, army, enemy, resolve)`
- 原生调用点：`ew:0x24d644 -> ew:0x1ae5800..0x1ae5874`

### 核查结论
1. **守方标记读取路径**：原生 `ew:0x1ae5800..0x1ae5874` 在查询 `kind` 为 `45/46/47`（含带模式编码 `kind >= 256` 的 `id = kind % 256`）时，**同时传入 `x1 = attacker (x20)` 与 `x2 = defender (x21)`**；`gs_greenbox.lua:6105` 将 `(army, enemy or 0)` 完整送入 `EW658.probabilityQuery`。因此只需在 `EW658.probabilityQuery`（针对 `query == 'native_combo'`）及 `EW6_NativeQuery`（针对 `kind == 45/46/47`）返回前，评估守方 `enemy` 是否拥有 `combo_immune88` 标记，有则直接返回 `0`，即可在不改任何原版连击 buff 的前提下彻底阻止敌军连击。
2. **`native_reactivation`（28、29）性质确认**：确认为**再动**（如 buff `8211–8216`、`20014`、`26614`，`moment="64"`，结果 `EW6.ReactivationEnabled+`），**不是连击**；`native_combo_stop`（40、41，buff `14201–14209`）确认为「报复：被攻击时反击两次」，同样不可挪用。

---

## N1.8 暴击率结算（`native_critical` 与守方抗暴击/光环插点）

### 代码出处
- 原生暴击率主入口：`ew:0x24b640..0x24b690` → `ew:0x1962dc (x7=17)` → `gb:0x110414 -> gb:0x10c9f0(attacker, defender)`
- 内部完整执行链（`gb:0x10c9f0..0x10cb68`）：
  1. `gb:0x10ca0c`：`bl 0x100e04(attacker, defender)` → 调 Lua **`LuacCUnitArmyHitDamageRate(attacker, defender)`**（`gs_Luafuntion.json` #23，包装见 `gs_greenbox.lua:6280` `V5Wrap('LuacCUnitArmyHitDamageRate','crit_rate')`，同时累加 `EW630Aura(army,182,0)`、`country_aura_critical`、`EW6EquipmentV2.CritRate` `gs_greenbox.lua:8195`）→ 存入 `w19`。
  2. `gb:0x10ca14..0x10cad0`：累加兵种基础暴击率（`gb:0xf7f40`）、将领暴击率（`gb:0x10c8fc`）与旧版 buff `#141`。
  3. `gb:0x10cad4 -> gb:0x3a4d00`：**同时将 `x1 = x21 (attacker)` 与 `x2 = x20 (defender)` 传入 `EW6_NativeQuery(3, attacker, defender)`**（`kind=3` 即 `native_critical`，见 `gs_greenbox.lua:1372, 2957`），并执行有符号加法 `add w19, w19, w0`（`gb:0x3a4d14`）。
  4. `gb:0x10cad8..0x10cb54` 与 `gb:0x3f5200`：检查旧版保底 buff `204`、`EW6_NativeQuery(21, attacker, defender)`（`native_critical_floor`，`gb:0x3f5214..0x3f5218` 有符号取大 `cmp w0, w19; csel w19, w0, w19, gt`）、旧版保底 buff `31`。
  5. `ew:0x24b660`：`rand(1..100) <= w0`（有符号比较）则触发暴击。

### 结论与守方插点
- **攻守双方均可同时拿到**：`LuacCUnitArmyHitDamageRate(attacker, defender)` 与 `EW6_NativeQuery(3, attacker, defender)` **均同时接收 `(attacker, defender)`**。
- **推荐插点**：在 `EW6_NativeQuery` 处理 `kind == 3`（`native_critical`）时（因 `EW658.chanceKinds` 在 `gs_greenbox.lua:6101` 不含 `3`，可合法返回负数以抵消将领/基础/V2 暴击率），汇总守方 `enemy` 的 `received_crit_rate88`（26193）与邻格友军光环 `native_aura_crit_guard88`（26144）并从结果中扣除；同时为防止极端情况下 `w19` 跌成负数触发 `gb:0x10cb3c`（旧版 buff 204/31 的无符号 `hi` 比较），**建议同步确认总扣减后最终暴击率钳位至 `>= 0`**（在 `EW6_NativeQuery(3)` 若只扣到攻方 `native_critical` 会漏扣将领基础暴击，因此最好通过 `gb:0x3f5200` 的天然 0 保底并在 Lua 层结合已知攻方暴击率做好边界保护；离线测试框架按 `gb:0x10c9f0` 真实顺序模拟全部 5 步）。

---

## N1.9 陆军登船（海上作战）原生惩罚核查

### 代码出处
- `ew:0x1f6018..0x1f6044`（`GetAttackMode`）、`ew:0x1f71d8..0x1f7204`（`GetDefenseMode`）、`ew:0x1f7888..0x1f7978`（`GetDefense` 战斗防御）、`ew:0x1f74dc..0x1f7534`（`GetAttack` 战斗攻击）
- `ew:0x24bc34..0x24bc58 -> ew:0x19bc48`（攻防克制表查表：`assets/json/DamagePercentSettings.json`）
- `ew:0x1b05434..0x1b05470`（`native_transport_damage` `kind=81` 钩子：仅对 `IsInSea(attacker) && !IsNavy(attacker)` 乘 `(100 + value)/100`）
- `assets/json/ArmySettings.json`：`Id = 40401`（运输船旧）与 `Id = 40402`（运输船）：`Type=4, Army=43, Attack=0, Defense=5, AttackMode=92, DefenseMode=5, DamageInterval=85`

### 实证结论（无单一固定常量，为「运输船配置替换机制」）
当陆军单位（`Type != 4`）位于海格（`[area+108] == 1`）且 `[army+32]`（运输船 `ArmySetting*`）非空时，原生引擎**并非乘以单一固定常数**，而是执行以下 4 项替换：
1. **攻击类型替换（`ew:0x1f6018`）**：`AttackMode` 由陆军原值切换为运输船 **`AttackMode = 92`**。经解封 `DamagePercentSettings.json` 实测，`AttackMode = 92` 的克制倍率为：
   - 对常规陆军/建筑防御类型（`DefenseMode = 1–4, 6–22, 502–507`）：**统一降至 `75%`**（相比常规步兵 `AttackMode=10` 对 `DefMode=1/2/3` 的 `115%/110%/100%`、骑兵 `AttackMode=2` 的 `125%/110%/150%`，输出约下降 `25%–50%`）；
   - 对 `DefenseMode = 500/501`：**`70%`**；
   - 对舰船/运输船（`DefenseMode = 5, 505`）：**`135%`**。
2. **防御类型替换（`ew:0x1f71d8`）**：`DefenseMode` 切换为运输船 **`DefenseMode = 5`**（导致敌方战舰 `AttackMode=50` 系数为 `115%`、火炮/重舰可达 `120%–300%`，而普通陆军打运输船为 `75%`）。
3. **基础防御替换（`ew:0x1f7894..0x1f78bc`）**：基础防御力直接从 `[army+32]+144` 读取运输船 **`Defense = 5`**（完全抛弃陆军自身防御，且科技防御按 `Type = 4` 查找，`ew:0x1f795c..0x1f7974`）。
4. **基础攻击保留（`ew:0x1f74dc`）**：基础攻击力仍读 `[army+8]+136`（陆军自身 `Attack`），不受运输船 `Attack=0` 影响。

- **Lua 能否读到？**：**能**。Lua 可通过 `Lua_EW6ReadPointer(army, 8)`（陆军原配置）、`Lua_EW6ReadPointer(army, 32)`（运输船配置）与 `Lua_ReadPointerOperation_uint32t` 读取两者的 `AttackMode(+0x64)`、`DefenseMode(+0x68)`、`Defense(+0x90)`。
- **对 26155（渡海作战不受减益）的影响**：因 `Defense = 5` 与 `AttackMode=92 / DefenseMode=5` 随不同兵种与不同对手动态变化，仅靠固定静态 XML 数值无法对任意兵种与任意对手做到 100% 数值完全一致；纯 XML 可配置近似抵消（如 `native_transport_damage` + `SeaFlag=1` 时 `EW6.Resist+`），或由 Lua 动态读取陆军原防御与克制表折算补差。具体配置方式待 Gemini 数值与 Lucian 确认。

---

## N1.10 城市与要塞受击守方减伤通道核查（26149）

### 代码出处
- 目标格双体获取：`ew:0x24b314..0x24b340` — `0x1f0774(area)` 取驻军 `x21 = [area+296]`，`0x1f106c(area)` 取城防/要塞建筑本体 `x24 = [[area+232]+216]`（`Type` 为 `5` 或 `6`，无将领 `[x24+48] == 0`）。
- 城防伤害计算：`ew:0x24b7fc..0x24b8b4`
  - `ew:0x24b834`：调用 `0x24bbdc(attacker=x20, defender=x24)`（经 `ew:0x24be5c..0x24be90 -> 0x27115c -> 0x1961f0 (x7=8)` 调 `LuacNewGetDamagePresent(x20, x24)`，其尾部 `gs_greenbox.lua:6265` 调 `V5Evaluate('damage_target', x24, x20)`）。
  - `ew:0x24b84c`：调用 `0x24c148(attacker=x20, defender=x24)` → **`ew:0x1deed8 -> ew:0x271018 (x7=1) -> gb:0x1102ac -> gb:0x111b54 -> gb:0x111bbc -> gb:0x100560` 调用 `LuacAboutResistDamage(x24, x20)`**，直接对城防伤害乘 `(100 - resist) / 100`（`ew:0x1deee8..0x1deefc`）！
  - `ew:0x24b888..0x24b8a8`：若城内有驻军（`x21 != 0`），原生再将城防受损乘 `70/100`。
- `LuacAboutResistDamage` 内的光环结算：`gs_greenbox.lua:6263`（`total = math.min(100, total + EW622Aura(receiver))`）→ `gs_greenbox.lua:3193–3241`（`EW622Aura`）→ `gs_greenbox.lua:387–408`（`EW6_CollectNearbyLegions`）。

### 结论（**存在真正的守方直接减伤通道！**）
- 城防/要塞本体 `x24` 受击时，原生**确实会调用 `LuacAboutResistDamage(x24, attacker)`** 并直接按 `(100 - resist)/100` 减少城防耐久损耗！
- 由于 `x24` 本身不挂载将领（将领在同格驻军 `x21 = [area+296]` 上），`x24` 自己的 `resist_percent` 拿不到装备；**但 `EW622Aura(x24)` 会以 `x24` 所在格 `center` 为中心搜索半径内的友军（含距离 `0` 的同格驻军 `x21`，`Lua_CUnitAreaGetArmyptr(center) == x21`）**！
- **因此 26149 可以用纯 XML `ew:query="aura_resist"`（`ew:range="0"`、`ew:relation="0"`，条件限定 `receiver` 为城市/要塞 `troop|1|Setting.TypeA` 为 `5` 或 `6`，结果 `EW6.Resist+`）真正实现「驻守的城市或要塞受击时耐久损耗减少 N%，不驻守时不生效」**，无需退而求其次用 `native_country_fort_capacity` 改耐久上限（`native_country_fort_capacity` 是全领地生效，反而无法做到「仅驻守城生效」）。（注：实现时将在离线框架与真机测试中复核 `Lua_EW6CollectAreas(center, 0)` 对 `distance == 0` 的返回行为。）

---

## N1.11 `building|1|EW6.Type` 与 `legion|0|EW6.NormalAttack` 阶段可用性核查

### 代码出处
- `ew6_ws_engine.lua:176`：`['building|1|EW6.Type'] = 'enemy_building_type'`
- `ew6_ws_engine.lua:206`：`conditions['legion|0|EW6.NormalAttack'] = 'self_normal79'`
- `gs_greenbox.lua:2452`：`elseif k=='self_normal79' then v = not EW6_ACTIVE_DAMAGE_PREVIEW79`
- `gs_greenbox.lua:2531–2533`：`enemy_building_type` 先取 `enemy_area`，再调用 `Lua_CUnitAreaGetBuildingType(a)`
- `gs_greenbox.lua:6143`：`kind == 6`（`native_building_attack`）调用 `V5Evaluate('native_building_attack', army, 0, nil)`（**`enemy` 硬编码为 `0`**）
- `gs_greenbox.lua:6259`：`LuacNewGetDamagePresent(army, enemy)` 内调用 `V5Evaluate('native_damage', army, enemy, ...)` 与 `V5Evaluate('damage_percent', army, enemy, ...)`（**传入真实 `enemy`**）
- `assets/json/BuildingSettings.json`：`Id=13`（海军，`Type=3, ArmyId=0, CityOnly=1`）、`Id=39`（二级船坞，`Type=3, ArmyId=0, CityOnly=1`）

### 核查结论
1. **`legion|0|EW6.NormalAttack`（26179 先手）**：
   - 在 `native_damage` 阶段**可以取到值**，但该字段语义仅为「非主动技能伤害预览」（`not EW6_ACTIVE_DAMAGE_PREVIEW79`），**反击时它依然为 `true (1)`，不能单独区分主动攻击与反击**！
   - 原版规避方式：配合 `counter_self` 负向抵消（如 `751131–751136`），或用 `EW6_OnBattleStage` / `counter_prepare` 状态（及 `Bases.TempVar` 记本回合首次主动攻击）排除反击。
2. **`building|1|EW6.Type`（26195 对港口伤害）**：
   - 在 `native_building_attack`（`kind == 6`）阶段 **`enemy == 0`，恒返回 `0`，不可用**；
   - 在 `damage_percent` / `native_damage` / `army_damage` 阶段（`LuacNewGetDamagePresent(army, enemy)`）**可以取到值**（从 `enemy` 所在格读 `Lua_CUnitAreaGetBuildingType`，港口格返回 `3`）；
   - **重要边界**：原版 `BuildingSettings.json` 中 Id `13`（海军）与 Id `39`（二级船坞）的 `ArmyId` 均为 **`0`**（不同于城市 `60001–60006` 和要塞 `50001/74001/50201`），即港口本身没有独立的建筑耐久 `CUnitArmy`，游戏里“打港口”是攻击停泊/驻守在该港口格上的敌方部队（此时 `enemy` 为该部队，`enemy_area` 为港口格，`Lua_CUnitAreaGetBuildingType(enemy_area) == 3`）。

---

## N1.12 大型单位候选名单（`lists/large_units.csv`）

- **生成路径**：`lists/large_units.csv`（SHA-256：`b974706d07c3f10d1142ecaa9c8ec5db2ae4326a3343ac3e4f8d06ec8a7cf8fd`）
- **统计**：共 **175 条**，其中：
  - **原版 12.9 战象（9 条）**：`430` 超日战象、`8490` 具装战象、`8517` 希腊火战象、`85017` 战象、`85117` 战象、`85217` 战象亚洲（以上 `Type=2, Feature含39`），以及远程战象 `8321` 战象射手（`ArmySettings.json` 中重复登记了 `Army=32` 与 `Army=33` 两条）、`83210` 战象火枪手（`Type=3`）。
  - **原版 12.9 重骑兵（163 条）**：`Type=2, Mobility>0` 且排除静态建筑占位体（`6511–6561`）与野兽/彩蛋/战车（如 `8518` 比蒙、`11458` 传奇的熊猫、`88812` 黑龙、`8252` 胡斯车堡等）后的重甲骑兵（`DefenseMode == 4`，155 条）+ 特殊超重甲骑士（`DefenseMode ∈ {223, 224, 504, 507}`：`6500`/`854` 勃艮第超重装骑兵、`8541` 铁浮屠、`8618` 花剌子模铁甲骑兵、`87821` 条顿骑士、`87822` 拉希亚骑兵、`85146` 诺曼骑士，7 条）+ 重骑士特例 `8451` 英格兰皇家骑士（1 条）。
  - **ANANKE 候选（3 条，标注尚未接入 12.9）**：`400012`（`U_ANC_12` 希腊化战象）、`400010`（`U_ANC_10` 马其顿伙伴骑兵）、`400019`（`U_ANC_19` 萨珊萨瓦兰／帕尔米拉铁甲具装骑兵）。
  - **边界特例说明（供 Lucian 审定）**：`8518` 比蒙、`11458` 传奇的熊猫、`49307` 龟船在 12.9 中也带有 `Feature=39`，暂未划入战象；确认前 26197 名单参数保持留空不生效。

---

## N1.13 现成动画与回合结束飘字/动画可用性

### 代码出处
- 动画表：`assets/config/def_effectsanim.xml`（共 1,370 行）
- 动画与飘字桥接：`gb:0x105130 -> gb:0x111fa4 -> gb:0x10fb98 -> ew:0x1dfa04`（`Lua_CEntityFightAddDymnaicTextAnim` / `Lua_CEntityFightAddBuffAnim`）、`gb:0x105424 -> gb:0x112054 -> gb:0x10fb98 -> ew:0x1dfa04`（`Lua_CEntityFightAddRanTextAnim`），渲染实现 `ew:0x1f42700`（守卫 `ew:0x1f42800`）
- 原版在回合结束内调用的实证：`gs_greenbox.lua:7902–7929`

### 核查结论
1. **`config/def_effectsanim.xml` 可直接复用的现成动画**（无需新美术）：
   - **击退**：`Caracole46_Cast`（L4，位移/脱离表现）、`Merv Event Move`（L29，位移提示）
   - **撞击**：`Active07_thrust`（L12，冲击命中）、`Explode`（L184，重撞击）、`Merv Event Down`（L24，受创/降士气）
   - **追击**：`Pigs49_Charge`（L3，冲锋追击）、`cavalry strike`（L819，骑兵打击）、`Active07_sweep`（L11，横扫）
   - **背击**：`阿喀琉斯受击特效1`（L460）、`Active07_thrust`（L12）、`Merv Event Morale`（L34）
2. **飘字接口重大发现**：
   - `Lua_CEntityFightAddDymnaicTextAnim(map, area, int_num)`（`gb:0x105130`）**仅接受整数参数**（正数绿字 `"+%d"`、负数红字 `"%d"`），**不能显示「击退」「撞击」「追击」「背击」中文文字**；
   - **`Lua_CEntityFightAddRanTextAnim(map, area, color_argb, text_str)`（`gb:0x105424`）接受任意 UTF-8 字符串（最长 511 字节）并走完全相同的原生飘字渲染管线 `ew:0x1dfa04 -> ew:0x1f42700`**！因此中文词条飘字应调用 `Lua_CEntityFightAddRanTextAnim`，伤害数字调用 `Lua_CEntityFightAddDymnaicTextAnim`。
3. **回合结束钩子内显示安全性**：`Lua_CEntityFightAddBuffEffectAnim`、`Lua_CEntityFightAddDymnaicTextAnim` 与 `Lua_CEntityFightAddRanTextAnim` 在 `LuacCUnitGetAreaTurnEnd` 内均可正常显示（仅在非玩家无头回放时由 `ew:0x1f42800` 静默跳过，不会崩溃）。

---

## N1.14 存档持久化（`EW6_RegisterTempVar`）

### 代码出处
- `assets/lua/ew6_state.lua:244`（`EW6_RegisterTempVar`）、`ew6_state.lua:304–305`（`Lua_EW6ArchiveVersion()==615`）、`ew6_state.lua:332–442`（`EW6_WSArchiveEvent`，序列化协议 `EW6WSSTATE15`，单条 `U|<off>|<hash>|<key>|<val>`）
- `libgreenbox.so`：`gb:0x33c638` 注册 `Lua_EW6ArchiveVersion`（字符串 `gb:0x33e2c0`），函数体 `gb:0x33dec4` 返回 `0x267`（**`615`**）；`gb:0x33d000` 调度 `EW6_WSArchiveEvent`
- `libeuropean-war-6w.so`：`ew:0x1f7c7c -> 0x17c5600`（`op=2` 读档）、`ew:0x1f4a48 -> 0x17c5a00`（`op=7` 重置）、`ew:0x1f4a94 -> 0x17c5c00`（`op=8` 存档）→ `x7=1557`

### 结论
**在**。12.9 原生存档链完整接通了 `EW6WSSTATE15`（`Lua_EW6ArchiveVersion() == 615`）。凡通过 `EW6_RegisterTempVar(key, false)` 登记的单位临时变量，会在原生战斗存档时随 `.sav` 一并序列化，读档时自动按单位稳定标识恢复。朝向、回合起点格 ID、本回合已追击标记、26184 脱离接触豁免标记均可安全持久化（注意：只存纯整数 ID/方向枚举，绝不存运行时内存指针）。

---

## N1.15 关卡 `28001–28048` 连号冲突核查（只报告）

### 代码与数据出处
- `assets/json/CampaignSettings.json`（52 章）：原版自身已存在跨十位连号，例如 Camp `1` 为 `[10101..10107]`、Camp `2` 紧接 `[10108..10115]`；Camp `4` 为 `[10206..10208]`、Camp `5` 为 `[10209..10211]`。
- `assets/json/StageSettings.json`：章节归属由 `ParentId` 显式声明，前后置解锁由 `FollowId` / `UnlockCampaign` 显式声明，无 `id % 10` 或 `id // 10` 隐式推算。
- `libeuropean-war-6w.so` 格式化字符串：`stage%d.btl`（`ew:0x6e70bd`）、`stage_name_%d`（`ew:0x6eaecd`）、`stage_intro_%d`（`ew:0x6f3278`）、`dialogue_%d`（`ew:0x6ef149`）。
- `assets/language/stringtable_tw.ini`（79,000+ 行）：对 `28001..28048` 及 `2800101..2804809` 全文检索。

### 结论
1. **无连号算术冲突**：程序按 `CampaignSettings.StageId` 数组与 `StageSettings.ParentId` / `FollowId` 显式驱动，**不按 `stage_id % 10` 推算章节或解锁**；`28001–28048` 连续编号完全兼容引擎，且 `StageSettings.json` 中 `28000–28099` 当前占用数为 `0`。
2. **文本键命名空间无冲突（附已存在的 `battle_cityname_` 提醒）**：`stage_name_28001..28048`、`stage_intro_28001..28048`、`dialogue_2800101..2804809` 在 12.9 `stringtable_tw.ini` 中 **0 冲突**。仅发现原版 `stringtable_tw.ini:L67434–67461` 存在 `battle_cityname_28000..28027`（28 条地图城市名，与关卡键前缀不同，不会冲突，但不要复用 `battle_cityname_280xx`）。

---

## N1.16 `EquipmentSettings` 描述 `{0}`–`{3}` 占位符机制与三件原版实证

### 代码出处
- 旧版描述填值函数：`ew:0x1d3dc8` 无条件跳转至 **`ew:0x6f0fbe0`**（参数取数辅助函数 `ew:0x6f0f93c`，查表 `0x70c3480`，偏移表 `ew:0x6f20938 = [48, 52, 56, 60, 68, 96]`）。
- JSON 解析钩子：`ew:0x6f0f690`（截获 `AddBattleAbility` / `AddExtendBattleAbility`，将 `AddAttackPercent * 1000` 与 `AddTypeAttackPercent * 1000` 写入 `0x70c3480` 哈希表；注意路径重定向 `ew:0x6f3952c` 使解析读取 `assets/json/EquipmentSettings.json` 而非 `assets/data/EquipmentSettings.json`）。
- V2 装备详情面板渲染：`ew:0x803b938 -> ew:0x8036910`（先查 `equip_desc_%d_lv%d`，无则回退 `equip_desc_%d`，并在面板中另行动态拼接 `Bonuses` 与 `UpgradeLevels` 当前等级加成）。

### 字段映射与升级刷新结论
1. **占位符对应字段（`ew:0x6f0fbe0`）**：
   - `{0}`：`round(ew:0x6f0f93c(equip, 0) / 1000)` → `AddAttackPercent`（缺省回退 `round(AddBattleAbility * 200 / 1000)`）
   - `{1}`：`round(ew:0x6f0f93c(equip, 1) / 1000)` → `AddTypeAttackPercent`（缺省回退 `round(AddExtendBattleAbility * 200 / 1000)`）
   - `{2}`：`AddDefense`（偏移 `+48`）
   - `{3}`：`AddHp`（偏移 `+52`）
   - （附 `{4}`=`ExtrasChance(+56)`、`{5}`=`Recover(+60)`、`{6}`=`ExpAdd(+68)`、`{7}`=`Extras(+96)`）
2. **升级后会不会刷新？**：**`ew:0x6f0fbe0` 不会刷新**——它仅读取启动时加载的静态 `EquipmentSetting` 顶层定义字段，不读装备强化等级。升级后数值变化由 V2 详情面板 `ew:0x8036910` 通过 `UpgradeLevels[lv].Bonuses` 独立渲染。
3. **12.9 重要实证差异**：经全量扫描 `assets/json/EquipmentSettings.json` 全部 842 件装备，**顶层旧字段 `AddAttackPercent`、`AddTypeAttackPercent`、`AddDefense`、`AddHp` 全部已清零为 `0`**（原版旧数值仅残留在未被运行时读取的 `assets/data/EquipmentSettings.json` 中！）。

### 三件原版专属装备实证对照（6001、8848、8863）
| Id | 名称 | `stringtable_tw.ini` 原始模板 | `json/` 顶层字段（运行时读取） | `data/` 顶层字段（旧残留） | `ew:0x6f0fbe0` 按 `json/` 填值结果 | `UpgradeLevels` (Lv1 → Lv10) |
|---|---|---|---|---|---|---|
| **6001** | 信仰之刃 | `激活萨拉丁的特殊技能，骑兵攻击力增加[#FFFF09#{1}%]，暴击伤害增加[#FFFF09#15%]。专属部队：指挥皇家马穆鲁克时，身边[#FFFF09#1]格没有友军，暴击率和暴击伤害增加[#FFFF09#15%]` | `{0}=0, {1}=0, {2}=0, {3}=0` | `{0}=0, {1}=2, {2}=0, {3}=0` | `...骑兵攻击力增加[#FFFF09#0%]...`（若读旧 `data/` 则为 `2%`） | Lv1: 统+1 武+1 士气+2 暴率+1 → Lv10: 统+10 武+10 士气+20 暴率+10 |
| **8848** | 扎维沙专属装备 | `全兵攻击力增加[#FFFF09#{0}%]，远程部队攻击力增加[#FFFF09#{1}%]，暴击伤害增加[#FFFF09#20%]，使扎维沙的技能适用于骑兵。专属部队：指挥拉希亚骑兵时，攻击士气低于自身的敌军时暴击率增加[#FFFF09#40%]` | `{0}=0, {1}=0, {2}=0, {3}=0` | `{0}=2, {1}=2, {2}=0, {3}=0` | `全兵攻击力增加[#FFFF09#0%]，远程部队攻击力增加[#FFFF09#0%]...`（旧 `data/` 为 `2% / 2%`） | Lv1: 武+1 暴率+1 骑攻+3 → Lv10: 武+10 暴率+1 骑攻+30 |
| **8863** | 维陶塔斯/约盖拉专属装备 | `激活维陶塔斯和约盖拉的特殊技能。全兵攻击力增加[#FFFF09#{0}%]，骑兵攻击力增加[#FFFF09#{1}%]。专属部队：指挥烈堤司队长/拉希亚骑兵时，周围[#FFFF09#1]格没有友军，暴击率和暴击伤害增加[#FFFF09#36%]` | `{0}=0, {1}=0, {2}=0, {3}=0` | `{0}=4, {1}=3, {2}=0, {3}=0` | `...全兵攻击力增加[#FFFF09#0%]，骑兵攻击力增加[#FFFF09#0%]...`（旧 `data/` 为 `4% / 3%`） | Lv1: 全攻+1% 兵力+1% 士气+3 → Lv10: 全攻+10% 兵力+10% 士气+30 |

> **工程提示**：若 ANANKE 新装备描述使用 `{0}`–`{3}`，须给顶层字段填非零值（仅旧路径生效且不随升级变）；更推荐直接在文本写静态基础值或使用 V2 `Bonuses` / `UpgradeLevels` 动态展示，避免出现 `0%`。

---

## N1.17 追击兵种清单（`lists/pursuit_units.csv`）与配置方案

- **生成路径**：`lists/pursuit_units.csv`（SHA-256：`d1a4f8a22a84d5d9424b731b9aef8074ec8312cb0a580b1aa58386217c9c96f1`）
- **12.9 全量 1,605 条统计**：**带追击 542 条 / 不带追击 1,063 条**
- **精确字段判定口径**：
  1. **骑兵大类**：`Type == 2` 且 `Mobility > 0`（排除 6 条 `Mobility=-99` 的城墙/集市静态占位体 `6511–6561`）→ **带**
  2. **远程骑兵（`Type == 3`）**：`Feature` 含 `{14, 45, 54, 108, 124, 125}`（32 条，覆盖全部弓骑兵、骑射手、马穆鲁克弓骑兵、弩骑兵、标枪骑兵、王公骑兵、贝都因/皇家骆驼射手、骆驼标枪/火枪手、赞布拉克）**或** 显式白名单 `Id == 85821`（萨法维火枪骑兵）→ **带**（共 33 条）
  3. **战舰与潜艇（`Type == 4`）**：`Type == 4` 且 `Army != 43` 且 `Mobility > 0`（含 `40004` 潜艇 `Army=36`；排除 `40401`/`40402` 运输船 `Army=43` 及 `4441/4992/4993/5834/50103/50104` 等 `Mobility <= 0` 水草/火山/山地静态体）→ **带**
  4. **步兵（`Type=1`）、普通步战远程/炮兵（`Type=3` 非远程骑兵）、运输船（`Army=43`）、要塞/城市/攻城器械/脚手架（`Type=5/6/7/8`）** → **不带**
- **推荐配置方式（写入 `ANANKE88_config.lua`）**：采用**「按兵种类型自动带 + 运输船/静态体排除 + 远程骑兵特征/白名单 + `pursuit88` buff 扩展」**混合规则：
  - 新增的 ANANKE 骑兵（`Type=2`）、战舰/潜艇（`Type=4, Army != 43`）自动获得追击；
  - 运输船（`Army = 43` / `Id ∈ {40401, 40402}`）与 `Mobility <= 0` 单位在配置表 `exclude_armies` / `exclude_ids` 中显式排除；
  - 远程骑兵按 `Feature ∈ {108, 45, 54, 124, 125}`（及 ANANKE 远程骑兵 ID 白名单）自动纳入。

---

## N1.18 击退兵种清单（`lists/knockback_units.csv`）

- **生成路径**：`lists/knockback_units.csv`（SHA-256：`0943996371dde31d8098c72e3c94acc7fed09ddfa096c256143bf8fef858b3fe`）
- **统计与判定依据**：共 **189 行**：
  1. **原版 12.9 重骑兵（163 条）**：按 `Type == 2`、`Mobility > 0`、`DefenseMode == 4`（常规重甲骑兵，155 条）∪ `DefenseMode ∈ {223, 224, 504, 507}`（超重甲骑士，7 条）∪ `{8451}`（英格兰皇家骑士，1 条），剔除战象、野兽彩蛋与车堡。
  2. **ANANKE 现有表（`project/data/ananke_units_balance.json` 中的 `U_ANC_01–20`，尚未写入 12.9 `ArmySettings.json`，8 条候选）**：
     - 战象：`400012`（`U_ANC_12` 希腊化战象）
     - 方阵：`400004`（`U_ANC_04` 古风城邦重装步兵）、`400005`（`U_ANC_05` 斯巴达公民重步兵）、`400009`（`U_ANC_09` 马其顿萨里莎长矛方阵）、`400011`（`U_ANC_11` 银盾军团）
     - 重骑冲锋：`400010`（`U_ANC_10` 马其顿伙伴骑兵）、`400019`（`U_ANC_19` 萨珊萨瓦兰／帕尔米拉铁甲具装骑兵）
     - 待确认冲击单位：`400002`（`U_ANC_02` 青铜双轮战车贵族）
  3. **ANANKE 扩充键 `U_ANC_21–38`（18 行）**：当前工作区所有数据表与史料 CSV 中仅存在 `U_ANC_01–U_ANC_20`，未查到 `U_ANC_21–U_ANC_38` 定义，按工单要求全部如实标为 **`ANANKE 兵种表未接入`**，待后续新兵种表接入后只需向 `ANANKE88_config.lua` 追加 ID 即可生效。
