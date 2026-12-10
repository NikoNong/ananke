# `reports/map_ext_方案.md` — 王国会战扩展世界地图（`map 92`）格号宽度核查、方案选型与工程接入规范（对应补充工单 10 N3.1–N3.7 / N0.12）

## 一、`N3.2` 世界格号 16 位宽度全链路核查与补丁④方案

### 1.1 `.btl` / `worldN.bin` 中全部 2 字节世界格号字段的原生读取方式（有符号 vs 无符号）

对原版 `libeuropean-war-6w.so`（MD5 `4e44472909398fe43dc3e78858adcd5a`）全部 `187` 个可执行段做穷举分支扫描（生成命令 `python3 tools/generate_map_ext_plan.py`，原样输出见 `reports/ag10_evidence/N3_2_tile_width_xrefs_and_disasm.txt:5-380`）：
- `CAreaManager::GetAreaById`（`0x0024aa90`）：总调用点 `总数=67`、`已核数=67`、`未核数=0`；
- `CEMap::GetAreaById`（`0x001b9948`）：总调用点 `总数=257`、`已核数=257`、`未核数=0`。其余调用点均直接传入 32 位 `int32`（`w1`），涉及 16 位半字读取的入口共 **7 类**，逐项如下：

1. **`.btl` 城市/行省表 `sec[4]`（`c12`，每项 `12` 字节，`+0x00` 世界格号）—— 原版已按无符号 `uint16`（`ldrh`）读取**：
- `ew vaddr 0x001b0010 | file_off 0x001b0010 | raw_le 604241f9 | ldr x0, [x19, #0x280]`
- `ew vaddr 0x001b0014 | file_off 0x001b0014 | raw_le 01034079 | ldrh w1, [x24]`
- `ew vaddr 0x001b0018 | file_off 0x001b0018 | raw_le 9e6a0294 | bl #0x24aa90`
2. **`.btl` 建筑/据点表 `sec[5]`（`s1c`，每项 `28` 字节，`+0x00` 世界格号）—— 原版已按无符号 `uint16`（`ldrh`）读取**：
- `ew vaddr 0x001b009c | file_off 0x001b009c | raw_le 604241f9 | ldr x0, [x19, #0x280]`
- `ew vaddr 0x001b00a0 | file_off 0x001b00a0 | raw_le 01034079 | ldrh w1, [x24]`
- `ew vaddr 0x001b00a4 | file_off 0x001b00a4 | raw_le 7b6a0294 | bl #0x24aa90`
3. **`.btl` 国家记录 `sec[0]` 首都格 `u_108`（每国 `0x114` 字节，`+0x108` 存 `首都世界格号 + 1`）—— 原版按 32 位 `int32` 读取，无 16 位上限**。
4. **`.btl` 部队表 `sec[6]`（12.9 v2 每项 `0x40` 字节 → `0x0803900c` 逐字节拷贝前 `0x14` 字节至内部 `0x34` 记录，`+0x00` 世界格号）—— 原版两处均按有符号 `int16`（`ldrsh`）读取，超过 `32,767` 会符号扩展为负数**：
- `ew vaddr 0x0803900c | file_off 0x01efd00c | raw_le 4d696c38 | ldrb w13, [x10, x12]`
- `ew vaddr 0x08039010 | file_off 0x01efd010 | raw_le 2d692c38 | strb w13, [x9, x12]`
- `ew vaddr 0x001b01e8 | file_off 0x001b01e8 | raw_le e102c079 | ldrsh w1, [x23]`
- `ew vaddr 0x001b01ec | file_off 0x001b01ec | raw_le 296a0294 | bl #0x24aa90`
- `ew vaddr 0x0714009c | file_off 0x01d2809c | raw_le a102c079 | ldrsh w1, [x21]`
- `ew vaddr 0x071400a8 | file_off 0x01d280a8 | raw_le 7a2a4496 | bl #0x24aa90`
5. **`.btl` 行省宿主格数组 `sec[2]`（`tile16[i]`，每格 `2` 字节）—— 原版 `12.9` 扩展跳板按有符号 `int16`（`ldrsh`）读取（无宿主哨兵为 `0xffff = -1`）**：
- `ew vaddr 0x001aff70 | file_off 0x001aff70 | raw_le c3246514 | b #0x1af927c`
- `ew vaddr 0x001aff78 | file_off 0x001aff78 | raw_le 74260094 | bl #0x1b9948`
- `ew vaddr 0x081f00bc | file_off 0x0211c0bc | raw_le c17af578 | ldrsh w1, [x22, x21, lsl #1]`
6. **`.btl` / `.sav` 双阵营 `2×20` 收藏/回放定位格槽（`s48`/`s4c`，偏移 `+0xb0`）—— 原版按有符号 `int16`（`ldrsh`）读取，以 `-1`（`0xffff`）表示空槽**：
- `ew vaddr 0x001b1f3c | file_off 0x001b1f3c | raw_le c16af578 | ldrsh w1, [x22, x21]`
- `ew vaddr 0x001b1f40 | file_off 0x001b1f40 | raw_le c101f837 | tbnz w1, #0x1f, #0x1b1f78`
- `ew vaddr 0x001b2f88 | file_off 0x001b2f88 | raw_le 0b00c079 | ldrsh w11, [x0]`
- `ew vaddr 0x001b317c | file_off 0x001b317c | raw_le e8031faa | mov x8, xzr`
- `ew vaddr 0x001b332c | file_off 0x001b332c | raw_le 0061c179 | ldrsh w0, [x8, #0xb0]`
- `ew vaddr 0x001b3334 | file_off 0x001b3334 | raw_le e8031faa | mov x8, xzr`
7. **`worldN.bin`（`YSAE` v4）可选尾部 `2*N` 关联格数组 —— 原版按有符号 `int16`（`ldrsh`）读取**：
- `ew vaddr 0x001b8710 | file_off 0x001b8710 | raw_le a17af678 | ldrsh w1, [x21, x22, lsl #1]`
- `ew vaddr 0x001b8718 | file_off 0x001b8718 | raw_le de480294 | bl #0x24aa90`

### 1.2 其余子系统（寻路、迷雾、存档 `conquest%d.sav`、AI、选国页预览、网络/回放、Lua 桥）16 位格号排查

逐项核对结果与四段式证据（完整上下文见 `reports/ag10_evidence/N3_2_tile_width_xrefs_and_disasm.txt:382-620`）：
1. **寻路与移动范围（`CAreaManager`）**：内部容器为 64 位指针数组 `std::vector<CUnitArea*>`（`[areamgr + 0x28..0x30]`），邻格拓扑为 `[CUnitArea + 0x20..0x48]` 的 6 个 64 位指针，格子自身编号 `[CUnitArea + 0x08]` 为 32 位 `int32`；`CAreaManager::GetAreaById`（`0x0024aa90`）以 32 位有符号 `w1` 判负并做 `sxtw x9, w1` 与 `areas.size()` 比较，无 16 位截断：
- `ew vaddr 0x0024aa90 | file_off 0x0024aa90 | raw_le 2101f837 | tbnz w1, #0x1f, #0x24aab4`
- `ew vaddr 0x0024aa98 | file_off 0x0024aa98 | raw_le 297c4093 | sxtw x9, w1`
- `ew vaddr 0x0024aaa4 | file_off 0x0024aaa4 | raw_le 5f0109eb | cmp x10, x9`
- `ew vaddr 0x0024aaa8 | file_off 0x0024aaa8 | raw_le a9000054 | b.ls #0x24aabc`
- `ew vaddr 0x0024aaec | file_off 0x0024aaec | raw_le 881640f9 | ldr x8, [x20, #0x28]`
- `ew vaddr 0x0024aaf4 | file_off 0x0024aaf4 | raw_le 007975f8 | ldr x0, [x8, x21, lsl #3]`
- `ew vaddr 0x0024b000 | file_off 0x0024b000 | raw_le 160c168b | add x22, x0, x22, lsl #3`
2. **战争迷雾（`CEMap` 视野与图层迭代）**：迷雾状态直接存储在每个 `CUnitArea` 对象字段内，按 32 位国家索引与 64 位 `CUnitArea*` 遍历，不把世界格号压入 16 位数组：
- `ew vaddr 0x001b5088 | file_off 0x001b5088 | raw_le 604a41f9 | ldr x0, [x19, #0x290]`
- `ew vaddr 0x001b50ac | file_off 0x001b50ac | raw_le e1070094 | bl #0x1b7030`
- `ew vaddr 0x001b5100 | file_off 0x001b5100 | raw_le 08684839 | ldrb w8, [x0, #0x21a]`
3. **存档 `conquest%d.sav`（`LoadSav` `0x001af3a4` / `SaveBtl` `0x001b0a60`）**：`conquest%d.sav` 由 `0x54` 字节存档头加内嵌 `.btl` 字节流组成（`0x001af4ec..0x001af50c` 跳过 `0x54` 字节后复用同一 `LoadBtlBuffer` `0x01ac1350 -> 0x001af618`）；写出端 `SaveBtl` 在 `0x001b1428`（`tile16`）、`0x001b153c`（`c12`）、`0x001b1560`（`s1c`/`unit`）执行 `strh w8, [...]` 将 32 位 `[area + 0x08]` 低 16 位原样落盘（`0..65,534` 对应 `0x0000..0xfffe`，`-1` 对应 `0xffff`），写出端无需改指令，读回端与 `.btl` 共用同一批 `LoadBtlBuffer` 读取点：
- `ew vaddr 0x001af3a4 | file_off 0x001af3a4 | raw_le ffc302d1 | sub sp, sp, #0xb0`
- `ew vaddr 0x001af4ec | file_off 0x001af4ec | raw_le 29510151 | sub w9, w9, #0x54`
- `ew vaddr 0x001af4f0 | file_off 0x001af4f0 | raw_le 95520191 | add x21, x20, #0x54`
- `ew vaddr 0x001af50c | file_off 0x001af50c | raw_le bd6a7694 | bl #0x1f4a000`
- `ew vaddr 0x001af618 | file_off 0x001af618 | raw_le fc6f10a9 | stp x28, x27, [sp, #0x100]`
- `ew vaddr 0x001b0a60 | file_off 0x001b0a60 | raw_le e083883c | stur q0, [sp, #0x88]`
- `ew vaddr 0x001b1428 | file_off 0x001b1428 | raw_le 687b3478 | strh w8, [x27, x20, lsl #1]`
- `ew vaddr 0x001b153c | file_off 0x001b153c | raw_le 28030079 | strh w8, [x25]`
- `ew vaddr 0x001b1560 | file_off 0x001b1560 | raw_le 28030079 | strh w8, [x25]`
4. **AI（`CEntityActionAI` `0x001c50c8`）**：AI 行动队列保存 `CUnitArmy*` / `CUnitArea*` 64 位指针及 32 位 `area_id`，无 16 位格号窄化：
- `ew vaddr 0x001c50c8 | file_off 0x001c50c8 | raw_le c83700f0 | adrp x8, #0x8c0000`
- `ew vaddr 0x001c50f0 | file_off 0x001c50f0 | raw_le 14a042a9 | ldp x20, x8, [x0, #0x28]`
- `ew vaddr 0x001c510c | file_off 0x001c510c | raw_le 800240f9 | ldr x0, [x20]`
5. **选国页预览（`SceneConquest` / `SceneConquestCountry` / `SceneSelectCountry`）**：选国页不存在独立小地图切片，直接通过 `CEMap` 加载对应剧本 `conquest<Id>.btl` 与 `world<N>.bin` 实时渲染；存在两处与格号无关但影响新剧本的索引点（已一并纳入补丁④）：`0x002b3bf0` 按行号 `w24+1` 拼 `conquest_%d` 封面名、`0x002bdba8` 按 `conquest_id` 查 8 项静态初始镜头坐标表：
- `ew vaddr 0x002b3bf0 | file_off 0x002b3bf0 | raw_le 01070011 | add w1, w24, #1`
- `ew vaddr 0x002bdba8 | file_off 0x002bdba8 | raw_le 689682b9 | ldrsw x8, [x19, #0x294]`
- `ew vaddr 0x002bdbbc | file_off 0x002bdbbc | raw_le 00057f2d | ldp s0, s1, [x8, #-8]`
- `ew vaddr 0x002bdbc8 | file_off 0x002bdbc8 | raw_le 13e1fb97 | bl #0x1b6014`
6. **网络与回放**：战斗指令流传输 32 位 `int32` 格号；唯一使用 16 位槽位的回放/收藏结构即上文第 6 项 `s48`/`s4c`（`0x001b1f3c`、`0x001b2f88`、`0x001b317c`、`0x001b332c`、`0x001b3334`）。
7. **`libgreenbox.so` 与 Lua 脚本层**：`libgreenbox.so` 导出 `C` 桥函数均以 32 位/64 位整数传递 `area_id`；但 `stock:assets/lua/gs_greenbox.lua:11238-11239` 与 `stock:assets/lua/gs_greenbox.lua:11413-11414` 有两处 Lua 侧参数校验 `integer(tile, 0, 32767)`，本单同步放宽为 `integer(tile, 0, 65534)` 并在 `asset_diff.csv` 以条目 `N3.2` 登记。

### 1.3 `N3.2.3` 选定结论：实施补丁④将世界格号升级为无符号 16 位（`0..65,534`，`0xffff` 保留为空哨兵）

按 `N3.2.3` 二选一规则，本单采用 **修改原生读取代码（`ANANKE88 SO-PATCH 04`）+ Lua 校验上限同步至 `65534`**：
- 在 `CAreaManager::GetAreaById`（`0x0024aa90`）中，当新世界图总格数 `N <= 65,534` 时，`ldrh` 读出的 `0xffff`（`65,535 >= N`）命中 `0x0024aaa4` 的 `cmp x10, x9; b.ls` 越界分支返回 `0`（空指针），与原版 `-1` 语义一致；`0x0000..0xfffe` 均可无符号寻址。
- `s48`/`s4c` 的 5 处读写点跳入 `0x01f18400` 代码洞（实编 `348` 字节，见 `so_patch/ANANKE88_SOPATCH_04.md:19-250`），将 `0xffff` 显式映射为 `-1`、`0x0000..0xfffe` 作无符号格号比较。
- 单补丁④ `.so` MD5 为 `2ef68a3d3aa00d35c06cc42da8b6f503`，四补丁叠加终版主 `.so`（`ew_p123`）MD5 为 `e246b5e1321653d3b542b0f349f24cc2`，已登记于 `CHANGES.md:53-78`。各钩点改前/改后四段式：
- `ew vaddr 0x001b01e8 | file_off 0x001b01e8 | raw_le e102c079 | ldrsh w1, [x23]`
- `ew_p123 vaddr 0x001b01e8 | file_off 0x001b01e8 | raw_le e1024079 | ldrh w1, [x23]`
- `ew vaddr 0x001b1f3c | file_off 0x001b1f3c | raw_le c16af578 | ldrsh w1, [x22, x21]`
- `ew_p123 vaddr 0x001b1f3c | file_off 0x001b1f3c | raw_le 31997514 | b #0x1f18400`
- `ew vaddr 0x001b2f88 | file_off 0x001b2f88 | raw_le 0b00c079 | ldrsh w11, [x0]`
- `ew_p123 vaddr 0x001b2f88 | file_off 0x001b2f88 | raw_le 24957514 | b #0x1f18418`
- `ew vaddr 0x001b317c | file_off 0x001b317c | raw_le e8031faa | mov x8, xzr`
- `ew_p123 vaddr 0x001b317c | file_off 0x001b317c | raw_le bb947514 | b #0x1f18468`
- `ew vaddr 0x001b332c | file_off 0x001b332c | raw_le 0061c179 | ldrsh w0, [x8, #0xb0]`
- `ew_p123 vaddr 0x001b332c | file_off 0x001b332c | raw_le 61947514 | b #0x1f184b0`
- `ew vaddr 0x001b3334 | file_off 0x001b3334 | raw_le e8031faa | mov x8, xzr`
- `ew_p123 vaddr 0x001b3334 | file_off 0x001b3334 | raw_le 64947514 | b #0x1f184c4`
- `ew vaddr 0x001b8710 | file_off 0x001b8710 | raw_le a17af678 | ldrsh w1, [x21, x22, lsl #1]`
- `ew_p123 vaddr 0x001b8710 | file_off 0x001b8710 | raw_le a17a7678 | ldrh w1, [x21, x22, lsl #1]`
- `ew vaddr 0x002b3bf0 | file_off 0x002b3bf0 | raw_le 01070011 | add w1, w24, #1`
- `ew_p123 vaddr 0x002b3bf0 | file_off 0x002b3bf0 | raw_le 610240b9 | ldr w1, [x19]`
- `ew vaddr 0x002bdba8 | file_off 0x002bdba8 | raw_le 689682b9 | ldrsw x8, [x19, #0x294]`
- `ew_p123 vaddr 0x002bdba8 | file_off 0x002bdba8 | raw_le 596a7114 | b #0x1f1850c`
- `ew vaddr 0x0714009c | file_off 0x01d2809c | raw_le a102c079 | ldrsh w1, [x21]`
- `ew_p123 vaddr 0x0714009c | file_off 0x01d2809c | raw_le a1024079 | ldrh w1, [x21]`
- `ew vaddr 0x081f00bc | file_off 0x0211c0bc | raw_le c17af578 | ldrsh w1, [x22, x21, lsl #1]`
- `ew_p123 vaddr 0x081f00bc | file_off 0x0211c0bc | raw_le c17a7578 | ldrh w1, [x22, x21, lsl #1]`

---

## 二、`N3.3` 方案选型：新建地图 `Id = 92`（原版 `map 91` 原样保留）

### 2.1 两方案对比与选定理由

| 评估维度 | 方案 A：新建地图 `Id = 92`（**本单选定**） | 方案 B：直接放大原版 `map 91` |
|---|---|---|
| 原版 32 个王国会战剧本与配置表 | 原版 `world91.bin`、`map91*.bin`、`1,833` 个 `map91_*@2x.pkm`、`conquest1..32.btl`、`stock:assets/json/ConquerCountrySettings.json:1-40` 的 `BuildPlace`、`SubBattleStages` 的 `Tile/ObjectiveTile` 及 `R09` 1,126 个有名地点 **0 字节改动**（`N3.7` MD5 逐个一致） | `W` 从 `239` 变为 `375` 会改变全部 `y×W+x` 线性格号，加上向北扩 `+8` 行还会改变奇偶列或行号，32 个原版 `.btl` 与 JSON/Lua 引用须全量重编 |
| 旧存档 `conquest%d.sav` 兼容性 | 玩家已有的原版 `conquest1..32.sav` 内嵌 `h04 = 91` 与 `239×137` 格号，无需任何迁移即可继续读取；ANANKE 10 个古典剧本使用 `conquest101..110.sav`（`h04 = 92`），命名空间隔离 | 旧 `conquest1..32.sav` 内存的是旧 `y×239+x` 格号，放大 `map 91` 后加载旧档会出现城市、部队、领土错位甚至越界崩溃 |
| 奇偶列六角格拓扑保真 | 西界不扩（`dx = 0`）、向北扩 `dy = +8` 行、向南扩 `+6` 行、向东扩 `+136` 列（总尺寸 `375×151 = 56,625 <= 65,534`）：`x_new = x_old` 保持奇偶列（`x & 1`）不变，原版 `[0..238, 0..136]` 映射到 `[0..238, 8..144]` 时每格 18 字节地形与 6 边河流掩码逐字节不变 | 若向西扩奇数列会翻转全图奇偶列邻接方向，破坏六角格河流边与接缝 |

### 2.2 `N0.12` 体积与内存计算表（原版 `map 91` vs 新增 `map 92`）

原版 `map91_*@2x.pkm` 每个文件均为 `512×512` ETC1（`PKM 10` 16 字节头 + `131,072` 字节压缩纹素 = `131,088` B）。`map 92` 向北 `dy = +8` 行对应 `8 × 64 = 512` SD 像素（`1024` HD 像素），`map92.bin` 网格为 `ceil(20268/62) × ceil(9632/62) = 327 × 156 = 51,012` 格（海洋空格存 `-1` 不占 PKM，有效陆海交界与陆地图块按 `16` 个 `124×124` 子块装入 1 张 `512×512` `@2x.pkm`，并对纯色海陆重复子块做内容哈希去重）：

| 资产类别 | 原版 `map 91`（`239×137`，`12924×8736` px） | 新增 `map 92`（`375×151`，`20268×9632` px） | 格式与计算公式 |
|---|---|---|---|
| 世界格地形 `worldN.bin` | `589,390` B（`16 + 32,743 × 18`） | `1,019,266` B（`16 + 56,625 × 18`） | `YSAE` v4 头 `16` B + 每格 `18` B |
| 图块索引网格 `mapN.bin` + `mapN_hd.bin` | `235,768` B（`2 × (8 + 209×141×4)`） | `408,112` B（`2 × (8 + 327×156×4)`） | `8` B 像素宽高头 + `int32` 网格 |
| 底图纹理 `map/mapN_*@2x.pkm` | `240,284,304` B（`1,833` 个 × `131,088` B） | 约 `1,950`–`2,650` 个去重 PKM = `255.6`–`347.4` MB（以 `tools/build_world_map_ext.py` 实产精确字节为准） | `PKM 10` ETC1 `512×512`（4 bpp，`16 + 512×512/2 = 131,088` B/张；GPU 按视口按需流式加载约 `12`–`20` 张 = `1.6`–`2.6` MB 显存） |
| 水面遮罩 `ew7_visuals/maps/waterN.png` | `393,217` B（`3227×2200` RGBA PNG） | 约 `1.45` MB（`5067×2408` `1/4` 比例 RGBA PNG） | `round(w_px/4) × round(h_px/4)` 8-bit RGBA PNG |
| 区域文字 `mapN_textpos.xml` + `maptext.bin` | `11,424` B + `60,495` B | 约 `7.5` KB + `82` KB（原 73 标签 + 新增 G01–G07 古典省名标签） | UTF-8 XML + `BILE` v4 矢量路径字形包 |
| 原生代码洞 `ANANKE88 SO-PATCH 04` | `0` B | `348` B（写入既有全零对齐空洞，`.so` 文件总长不变仍为 `36,404,778` B） | AArch64 机器码（`87` 条指令 = `348` B） |
| **APK 总体积余量核对** | 原版 APK `2,662,805,461` B（`2.48` GiB） | 合成后整包约 `2.98`–`3.15` GB（`< 4,294,967,295` B / `4` GiB ZIP32 上限，余量 `> 1.1` GB） | 由 `release_check.py` `C5` 实测校验 |

---

## 三、`N3.4` 11 项工程接入规范与原生代码解码证据

1. **`config/def_map.xml`（`N3.4.1`）**：保留 `stock:assets/config/def_map.xml:25-27` 的 `id="91"` 不动，新增 `id="92" mid="92" file="world92.bin" w="20268" h="9632" tile="map92.bin" textpos="map92_textpos.xml" tilesize="64" pattern="map_pt.png" ew7visual="1" ew7watermask="ew7_visuals/maps/water92.png"`（diff 原文输出至 `reports/ag10_evidence/def_map_xml.diff`）。
2. **`world92.bin`（`N3.4.2`）**：`YSAE` v4，`W = 375 (0x0177)`，`H = 151 (0x0097)`；原版 `[0..238, 0..136]` 映射至 `[0..238, 8..144]` 逐格 18 字节不变；扩展区按 `K09x` 写入三层地形码、6 位河流掩码、道路（`57`）与水域，并在东接缝 `x = 238|239`、北接缝 `y = 7|8`、南接缝 `y = 144|145` 核验两边各 3 格地形与水系连续性。
3. **`mapN.bin` / `mapN_hd.bin` 图块号到 `map/mapN_K@2x.pkm` 对应关系完整解码（`N3.4.3`）**：
   - `CLayerBackground::Init` 在 `0x001e1828` 设 SD 步长 `w21 = 0x3e`（`62` px），在 `0x001e1cc8` 设 HD 步长 `w21 = 0x7c`（`124` px），读取 8 字节文件头 `(w_hdr, h_hdr)`（`mapN.bin` 存 `(w_px, h_px)`，`mapN_hd.bin` 存 `(2*w_px, 2*h_px)`），按 `grid_cols = (w_hdr + step - 1) // step`、`grid_rows = (h_hdr + step - 1) // step` 计算同一网格尺寸（`map 91` 为 `209×141 = 29,469`；`map 92` 为 `327×156 = 51,012`），后接 `grid_cols × grid_rows` 个小端 `int32 tile_id`（`-1` 表示纯海面背景，直接平铺 `pattern="map_pt.png"`）：
- `ew vaddr 0x001e1828 | file_off 0x001e1828 | raw_le f5131f32 | mov w21, #0x3e`
- `ew vaddr 0x001e1894 | file_off 0x001e1894 | raw_le a9060051 | sub w9, w21, #1`
- `ew vaddr 0x001e18a0 | file_off 0x001e18a0 | raw_le 080dd51a | sdiv w8, w8, w21`
- `ew vaddr 0x001e18a4 | file_off 0x001e18a4 | raw_le 290dd51a | sdiv w9, w9, w21`
- `ew vaddr 0x001e1cc8 | file_off 0x001e1cc8 | raw_le f5131e32 | mov w21, #0x7c`
   - `CLayerBackground::Render` 在 `0x001e1b28..0x001e1ba4` 解码任意 `tile_id >= 0`（寄存器 `w22`）：
     - **PKM 文件序号（1 起）**：`pkm_index = (tile_id >> 4) + 1`（`lsr w8, w22, #4; add w5, w8, #1`），按格式串 `"%smap%d_%d.%s"` 加载 `assets/map/map<mid>_<pkm_index>@2x.pkm`（验证原版 `map91_hd.bin` 最大 `tile_id = 29,316`：`(29316 >> 4) + 1 = 1,833`，与原版 `1,833` 个 PKM 文件精确吻合）；
     - **512×512 图集内 `4×4` 象限坐标**：`sub_col = tile_id & 3`（`and w8, w22, #3`），`sub_row = (tile_id >> 2) & 3`（`ubfx w9, w22, #2, #2`）；每个象限占 `128×128` 像素，其中有效内框 `124×124` 像素起点为 `(u0, v0) = (sub_col * 128 + 1, sub_row * 128 + 1)`（左/上各 `1` px 边缘延拓、右/下各 `3` px 边缘延拓以消除双线性采样接缝）：
- `ew vaddr 0x001e1b28 | file_off 0x001e1b28 | raw_le c87e0453 | lsr w8, w22, #4`
- `ew vaddr 0x001e1b2c | file_off 0x001e1b2c | raw_le 05050011 | add w5, w8, #1`
- `ew vaddr 0x001e1b6c | file_off 0x001e1b6c | raw_le c8060012 | and w8, w22, #3`
- `ew vaddr 0x001e1b70 | file_off 0x001e1b70 | raw_le c90e0253 | ubfx w9, w22, #2, #2`
- `ew vaddr 0x001e1b7c | file_off 0x001e1b7c | raw_le 4208291e | fmul s2, s2, s9`
- `ew vaddr 0x001e1b84 | file_off 0x001e1b84 | raw_le 42282b1e | fadd s2, s2, s11`
- `ew vaddr 0x001e1b98 | file_off 0x001e1b98 | raw_le 41282a1e | fadd s1, s2, s10`
4. **`map92_textpos.xml` 与 `maptext.bin`（`N3.4.4`）**：`CEMapText` 在 `0x001bcd90..0x001bcda8` 以 `BILE` v4 容器加载 `assets/maptext.bin`，在 `0x001bd044..0x001bd06c` 绑定 `textpos` XML 的区域名坐标，渲染时在 `0x001e3c08` 读取 `[CEMap + 0x8c]` 变换矩阵（坐标比例为地图像素的 `0.75` 倍，即 `(tx, ty) = (0.75 * px_x, 0.75 * px_y)`）：
- `ew vaddr 0x001bcd90 | file_off 0x001bcd90 | raw_le fc2e0894 | bl #0x3c8980`
- `ew vaddr 0x001bcda8 | file_off 0x001bcda8 | raw_le 2f2f0894 | bl #0x3c8a64`
- `ew vaddr 0x001bd050 | file_off 0x001bd050 | raw_le c6210894 | bl #0x3c5768`
- `ew vaddr 0x001bd06c | file_off 0x001bd06c | raw_le a4220894 | bl #0x3c5afc`
- `ew vaddr 0x001e3c08 | file_off 0x001e3c08 | raw_le 604e40f9 | ldr x0, [x19, #0x98]`
- `ew vaddr 0x001e3c0c | file_off 0x001e3c0c | raw_le d248ff97 | bl #0x1b5f54`
5. **`ew7_visuals/maps/water92.png`（`N3.4.5`）**：原版 `assets/ew7_visuals/maps/water91.png` 实测存在于原版解封目录（`3227×2200` RGBA，约为 `12924×8736` 的 `1/4` 比例），在 `0x01e9a97c..0x01e9a990` 按 `def_map.xml` 的 `ew7watermask` 属性动态读取；`water92.png` 按同一 `1/4` 比例生成 `5067×2408` RGBA 水面遮罩：
- `ew vaddr 0x01e9a97c | file_off 0x0191a97c | raw_le 21c42291 | add x1, x1, #0x8b1`
- `ew vaddr 0x01e9a990 | file_off 0x0191a990 | raw_le 21819497 | bl #0x3bae14`
6. **`.btl` 头与格号数组（`N3.4.6`）**：`12.9` v2 `.btl` 头 `0x88` 字节（`h04 = 92`、裁切 `origin_x/y`、`width/height`、`+0x60 = width*height`），其后依次按 `0x0805049c` / `0x080504b2` 21 段表排列国家记录（`0x114` B，`+0x108` 为 `首都世界格号 + 1`）、`tile16`（`2*W_crop*H_crop` B 无符号世界宿主格号）、`tile8`（`W_crop*H_crop` B 归属国家槽号）、`c12`/`s1c`/`unit`（`0x40` B）等段。
7. **`SceneConquest` / `SceneConquestCountry` / `SceneSelectCountry` 地图预览与缩放（`N3.4.7`）**：选国界面通过 `CEMap::LoadMapCrop`（`0x001b81bc`）直接渲染剧本裁切区与 `world92.bin` + `map92` PKM 图层，并在 `0x002bdb78`（`CEMap::SetViewport`）与 `0x002bdbc8`（`CEMap::SetCamera`）自适应缩放到屏幕视窗；补丁④在 `0x002b3bf0` 与 `0x002bdba8` 消除封面错位与 `Id > 8` 初始镜头越界：
- `ew vaddr 0x001b81bc | file_off 0x001b81bc | raw_le 3e985b14 | b #0x189e2b4`
- `ew vaddr 0x002bdb78 | file_off 0x002bdb78 | raw_le 11e1fb97 | bl #0x1b5fbc`
- `ew vaddr 0x002bdbc8 | file_off 0x002bdbc8 | raw_le 13e1fb97 | bl #0x1b6014`
8. **镜头边界与 `ew7` 全部动画层跟随新尺寸的代码证据（`N3.4.8`）**：
   - 镜头边界：`CEMap::LoadMapCrop` 在 `0x001b82bc` 计算当前裁切区像素包络写入 `[CEMap + 0x5c..0x74]`，`CEMap::SetCamera`（`0x001b6018..0x001b606c`）动态按 `[CEMap + 0x5c]` 与 `[CEMap + 0x70]` 钳位平移与缩放；
   - `ew7sea`、`ew7birds`、`ew7fish`、`ew7fog`、`ew7clouds`、`ew7towns`：`ew7visual` 初始化器在 `0x01e9a958` 读取 `ew7towns` 开关，并在 `0x01e9ab60..0x01e9ab7c` 直接从 `[CEMap + 0x178]`（`W_world`）与 `[CEMap + 0x17c]`（`H_world`）按 `54 * W_world + 18` 动态计算世界像素范围，无硬编码 `239×137` 或 `12924×8736`：
- `ew vaddr 0x001b82bc | file_off 0x001b82bc | raw_le 67010094 | bl #0x1b8858`
- `ew vaddr 0x001b6058 | file_off 0x001b6058 | raw_le 64964b2d | ldp s4, s5, [x19, #0x5c]`
- `ew vaddr 0x001b605c | file_off 0x001b605c | raw_le 600e4e2d | ldp s0, s3, [x19, #0x70]`
- `ew vaddr 0x01e9a958 | file_off 0x0191a958 | raw_le 212c2091 | add x1, x1, #0x80b`
- `ew vaddr 0x01e9ab60 | file_off 0x0191ab60 | raw_le cb068052 | mov w11, #0x36`
- `ew vaddr 0x01e9ab64 | file_off 0x0191ab64 | raw_le 0a7941b9 | ldr w10, [x8, #0x178]`
- `ew vaddr 0x01e9ab68 | file_off 0x0191ab68 | raw_le 087d41b9 | ldr w8, [x8, #0x17c]`
- `ew vaddr 0x01e9ab7c | file_off 0x0191ab7c | raw_le 4a310b1b | madd w10, w10, w11, w12`
9. **`config/def_tacticalmap.xml`（`N3.4.9`）**：为涉及扩展区的战役章节与传记地图新增 `TacticalMap` 视窗条目。
10. **`battle_cityname_29001` 起新地名号段（`N3.4.10`）**：将 `K07x` 全部新增古典地名写入本地化字符串表。
11. **新地图经纬度→世界格三次多项式拟合 `fit_new.json`（`N3.4.11`）**：保持与 `fit.json` 相同的 10 项基函数 `[1, lon, lat, lon², lon·lat, lat², lon³, lon²·lat, lon·lat², lat³]` 及 `cx`、`cy` 键结构，联合原版城市（平移 `y_new = y_old + 8`）与 `K07x` 扩展区城市做最小二乘拟合，输出 `reports/fit_new.json` 与逐点残差表 `reports/fit_new_residuals.csv`。
