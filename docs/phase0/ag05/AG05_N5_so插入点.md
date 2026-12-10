# AG05 N5.3 — 击退 `SwapArea` 模式 4/5 插入点、代码洞证明与结构体字段表（批 1）

- **工单依据**：`ANANKE_Antigravity_工单_05.md` `N4.1#6`、`N4.5`、`N5.1–N5.3`（第 224–282 行）
- **基线与红线遵守**：基于 12.9 原版 `libeuropean-war-6w.so`（`36,404,778` B，`md5 = 4e44472909398fe43dc3e78858adcd5a`）与 `libgreenbox.so`（`9,257,680` B，`md5 = a4d433f6c08235c8616e95a50129ce55`）只读反汇编；**批 1 未对任何 `.so` 修改哪怕 1 个字节**（待 Lucian 回复「补查通过」后方可在批 2 实施）。
- **包内证据文件**：
  - `SwapArea` 在 `libgreenbox.so` 与 `libeuropean-war-6w.so` 模式 0–3 完整反汇编：`reports/ag05_evidence/N2_2_3_core_stubs_and_hex_disasm.txt:186-671`
  - 地形/建筑/兵种移动力辅助函数与代码洞 `N4.1#6` 五项扫描证明：`reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:1740-1904`

---

## 1. 现有 `SwapArea` 模式分发表与 `libgreenbox.so` 参数门控关键发现

### 1.1 `libeuropean-war-6w.so` 内部模式 0–3 分发表位置

原版 `SwapArea(x0=arg0, x1=arg1, w2=mode)` 由 `ew:0x01ddf0dc`（文件偏移 `0x018830dc`）跳入 `ew:0x0817c000`（文件偏移 `0x021f4000`，位于 `vaddr 0x08168000..0x0817f6ac`、`file_off 0x021e0000..0x021f76ac` 的 `PF_R|PF_X` 段），现行分发结构如下（`N2_2_3_core_stubs_and_hex_disasm.txt:243-248, 445-452`）：

| 地址（文件偏移） | 原始机器码 | 指令 | 分发含义 |
|---|---|---|---|
| `ew:0x01ddf0dc` (`0x018830dc`) | `c9738e15` | `b #0x817c000` | `SwapArea` 主入口跳板 |
| `ew:0x0817c000` (`0x021f4000`) | `5f080071` | `cmp w2, #2` | 模式 `2`：2 格直线半回旋退避**仅检查** |
| `ew:0x0817c004` (`0x021f4004`) | `a0000054` | `b.eq #0x817c018` | 命中跳 `0x0817c018` |
| `ew:0x0817c008` (`0x021f4008`) | `5f0c0071` | `cmp w2, #3` | 模式 `3`：2 格直线半回旋退避**执行位移** |
| `ew:0x0817c00c` (`0x021f400c`) | `60000054` | `b.eq #0x817c018` | 命中跳 `0x0817c018` |
| `ew:0x0817c010` (`0x021f4010`) | `e80300aa` | `mov x8, x0` | 非 `2/3` 回落准备 |
| `ew:0x0817c014` (`0x021f4014`) | `338c7116` | `b #0x1ddf0e0` | 回落到 `0x01ddf0e0`：`cmp w2, #1; b.hi ret0`（处理模式 `0` 友军换位检查、模式 `1` 友军换位执行） |

### 1.2 【关键前置预警】`libgreenbox.so` `Lua_EW6SwapArea` 存在 `mode <= 3` 拦截门控

反汇编 `libgreenbox.so` 的 Lua C 桥接函数 `gb:0x00847000..0x008470c4`（见 `reports/ag05_evidence/N2_2_3_core_stubs_and_hex_disasm.txt:186-237`，重点第 **214–216 行**）发现：

```arm64
0x0084706c: mov  x22, x0        ; x0 = Lua 第 3 参数 mode (64-bit integer)
0x00847070: cmp  x0, #3         ; <--- 无符号 64 位比较 uint64(mode) <= 3 !
0x00847074: b.hi #0x8470a8      ; <--- 若 mode > 3（含 4、5 及所有负数），直接向 Lua 返回 0，根本不调 libeuropean-war-6w.so！
```

- **影响说明**：若严格执行 `N4.5`「不改 `libgreenbox.so`」，而 Lua 直接传字面量 `Lua_EW6SwapArea(army, destArea, 4)` 或 `(..., 5)`，调用会在 `libgreenbox.so:0x00847070` 被提前拦下返回 `0`，永远到不了 `ew:0x0817c000`！
- **两种无损兼容传参写法（供 Lucian 审阅批 1 时确认，两套在 `ew` 代码洞中可同时并存支持）**：
  1. **写法 A（推荐，严格遵守 `N4.5` 零修改 `libgreenbox.so`）**：
     - `gb:0x00847034..0x0084704c` 对第 2 参数 `x21`（`destArea`）**无任何范围过滤**，且 Android ARM64 用户态堆指针仅占低 48 位，12.9 原生代码全篇统一用 `and x19, x1, #0xffffffffffffff` 剥离最高字节 `[63:56]`（AArch64 TBI）。
     - 在 `ew` 代码洞入口**同时识别两种入参**：
       - **原生直调 / Unicorn 模拟入参**：`w2 == 4`（1 格检查）与 `w2 == 5`（1 格执行）；
       - **Lua 零改 `libgreenbox.so` 穿透入参**：Lua 封装 `EW6_SwapArea1Hex(army, destArea, is_exec)` 内部调用 `Lua_EW6SwapArea(army, destArea | (1 << 56), is_exec and 3 or 2)`（`mode` 传 `2/3` 无损通过 `gb:0x00847070`，`ew:0x0817c000` 先检测 `tbnz x1, #56, #0x8195400` 识别为模式 `4/5` 并剥离 bit 56；原版任何真实 `mode 0..3` 调用的 `destArea` 指针 bit 56 恒为 `0`，**原版模式 `0–3` 行为与返回值一个比特都不变**！）。
  2. **写法 B（若 Lucian 明确特批 `libgreenbox.so` 单字节放行）**：仅将 `gb:0x00847070` 的 `cmp x0, #3` 改为 `cmp x0, #5`（同时重算 `runtime.gidx` 中 `libgreenbox.so` 哈希），Lua 字面直传 `mode = 4 / 5`。
  - **默认工程准备**：若无特别指示，批 2 默认按**写法 A（严格不碰 `libgreenbox.so`，且 `ew` 代码洞同时兼容 `w2 == 4/5` 与 `(destArea | 1<<56, 2/3)`）**落地，既严格遵守 `N4.5` 铁律，又让 Unicorn 对 `(army, destArea, 4/5)` 的指令级验证一致。

---

## 2. 可执行代码洞选址与 `N4.1` 第 6 项五重证明

对 `libeuropean-war-6w.so` 全部 `PT_LOAD` 段与 `SHDR` 节表执行自动化扫描（脚本 `tools/generate_ag05_n3_n5_evidence.py:165-235`，输出证据 `reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:1880-1904`）：

- **选定代码洞地址**：
  - **所属段**：可执行 LOAD 段（`p_vaddr = 0x08180000`，`p_memsz = 0x1ec4d`，`p_offset = 0x02284000`，`p_filesz = 0x1ec4d`，**`p_flags = 0x5` = `PF_R | PF_X` 可读可执行段**）。
  - **完整全零空洞范围**：`VA 0x08194814 .. 0x08196000`（文件偏移 `0x02298814 .. 0x0229a000`，共 `6,124` 字节）。
  - **本补丁① 选用子区间（1 KB 对齐）**：**`VA 0x08195400 .. 0x08195800`**（文件偏移 **`0x02299400 .. 0x02299800`**，预留 `1,024` 字节 = `256` 条指令，实际模式 4/5 仅需约 `75–90` 条指令 ≈ `360` 字节；余下 `0x08195800..0x08196000` 可留给补丁③ 地图覆层钩子独立分区使用，互不重叠）。
- **`N4.1` 第 6 项五重证据核对**：
  1. **文件内全零**：`VA 0x08194814..0x08196000` 共 `6,124` 字节实测非零字节数 **`nonzero_bytes = 0`**（`N3_N5_native_mechanics_disasm.txt:1883-1884`）。
  2. **全文件零引用**：扫描全部可执行段 `B`/`BL`、`B.cond`/`CBZ`/`CBNZ`、页基址 `ADRP #0x8195000` 以及全文件 8 字节对齐 64 位指针，命中数全部为 **`0`**（`branch_xrefs=[]`, `adrp_xrefs=[]`, `ptr64_xrefs=[]`，见 `N3_N5_native_mechanics_disasm.txt:1886-1888`）。
  3. **不在任何已有函数范围内**：前邻 `0x08194800..0x08194813` 为只读字符串常量池末尾 `"search35_caption\0\0\0"`，随后 `3,052` 字节全零填充缓冲，后邻 `0x08196000` 整页边界处才是下一模块的函数起点 `adr x0, #0x8196000; ...; ret`（`N3_N5_native_mechanics_disasm.txt:1885, 1893-1903`）。
  4. **无跨段/跨节重叠**：与其余全部 `PT_LOAD` 段及全部 25 个 ELF Section 重叠数为 **`0`**（`Overlapping PT_LOADs: []`, `Overlapping ELF Sections: []`，见 `N3_N5_native_mechanics_disasm.txt:1889-1890`）。
  5. **单条 `B` 直达**：距 `ew:0x0817c000` 仅 **`+0x19400`（`+101.0 KiB`）**，远小于 ARM64 无条件跳转 `±128 MiB` 上限。

---

## 3. 新模式跳转写法与模式 4 / 模式 5 检查及提交流程设计

### 3.1 原函数插入点跳转写法（模式 `0–3` 路径零行为变化）

- **仅在 `ew:0x0817c000..0x0817c014` 入口分发头挂接**（**绝不触碰** `0x0817c018..0x0817c384` 的模式 2/3 主体与 `0x01ddf0e0..0x01ddf3f8` 的模式 0/1 主体）：
  - 若采用兼容写法 A：将 `0x0817c000`（1 条指令 4 字节：`cmp w2, #2`）替换为 `b #0x8195400`；在代码洞 `0x08195400` 首部：
    1. 若 `(w2 == 4 || w2 == 5)` → 进入模式 4/5 独立逻辑（`is_exec = (w2 == 5)`）；
    2. 若 `(x1 & (1ULL << 56)) != 0 && (w2 == 2 || w2 == 3)` → 清除 `x1` 的 bit 56，进入模式 4/5 独立逻辑（`is_exec = (w2 == 3)`）；
    3. **其余所有情况（即原版一切 `mode 0, 1, 2, 3` 调用）** → 原封不动执行被替换的那条 `cmp w2, #2`，若是 `2` 跳回 `0x0817c008`（或直接 `b.eq #0x817c018`），走回原版 `0x0817c004..0x0817c018` 指令流！
  - 为确保模式 `2/3` 不受任何寄存器副作用干扰，**模式 4 和模式 5 的检查与位移提交代码在 `0x08195400` 代码洞内独立闭合实现**，不改写 `0x0817c018..0x0817c384` 内任何一条原有指令。

### 3.2 模式 4（1 格推开检查）与模式 5（1 格推开执行）精确规则核对

1. **指针与存活基础校验**（对齐 `0x0817c020..0x0817c100`）：
   - `army` (`x0`)、`destArea` (`x1`)、`startArea = [army+0xd0]`、`country = [army+0x28]` 非空且 8 字节对齐；
   - `startArea != destArea`，`[startArea+0x128] == army`，`uint16/int32 [army+0x44] >= 1`（存活）；
   - **同图与有效格**：`map = [startArea+0x1d0] != 0` 且 `[destArea+0x1d0] == map`；`uint8 [destArea+0x14] != 0`（有效可玩格）；`uint8 [destArea+0x6c] != 8`（非地图外缘不可达哨兵，见 `0x0817c0dc..0x0817c0e4`）。
2. **目的格无单位**：
   - `[destArea+0x128] == 0` 且 `int32 [destArea+0x130] <= 0`（`0x0817c0e8..0x0817c0fc`）。
3. **1 格直接相邻检查（取代原模式 2/3 的 2 格直线检查）**：
   - 循环 `dir = 0 .. 5`，读取 `nb = [startArea + 0x20 + dir*8] & 0xffffffffffffff`；若存在某个 `dir` 使 `nb == destArea`，记下该方向 `dir` 与反向进入边 `oppDir = (dir + 3) % 6`；若 6 个方向均不等于 `destArea`，返回 `0`（被挡）。
4. **目的格无任何建筑（严格执行 `N5.2` `GetBuildingType != 0` 算被挡）**：
   - 同时检查 `[destArea + 0xe8] != 0` 或调用 `ew:0x001f0974(destArea)`（`GetBuildingType`）：**凡返回值 `!= 0`（含城市 `9`、要塞 `6/7/8`、港口 `3`、村庄 `31`、农田 `30`、野战工事 `17` 等一切建筑）一律返回 `0`（被挡）**。（注：与原模式 `2/3` 在 `0x0817c164` 只拒 `cmp w0, #9` 不同，此处按 `N5.2` 严格拒绝一切非零建筑；至于「目标自身当前站在城市/要塞/港口上不推也不撞」由 `N5.1/N5.4` Lua 层在调模式 4 前先判 `startArea` 建筑类型直接跳过。）
5. **海陆相符与河流/礁石规则（附反汇编依据）**：
   - 调用 `GetTerrainType(destArea)`（`ew:0x001f077c`）取得 `destTerrain`，调用 `GetArmyType(army)`（`ew:0x001f544c` → `[[army+8]+0x60]`）取得 `armyType`，并读取 `startSea = uint8 [startArea+0x6c]`、`destSea = uint8 [destArea+0x6c]`：
     - **礁石（`destTerrain == 11` / `0xb`）**：无论陆军或舰船一律返回 `0`（被挡，`0x0817c14c`）；
     - **舰船（`armyType == 4`）或当前处于海面上的单位（`startSea == 1`）**：只能推入纯海格（要求 `destTerrain == 1 && destSea == 1`），否则返回 `0`（防止舰船上岸或海上运输船在未走卸载状态机时被直接推上陆地）；
     - **陆军（`armyType != 4 && startSea != 1`）**：严禁进入海洋（若 `destTerrain == 1 || destSea == 1` 则返回 `0`）；**河流按陆地可通行处理**——依据：`def_terraintype.xml` 中河流 `type = 9` 的 `movementcost = 20 >= 0` 且 `[area+0x6c] != 1`，同时六边形河岸边掩码 `uint8 [area+0x7a]` 在 `GetMoveCost`（`ew:0x001f2e14..0x001f2e44`，见 `N3_N5_native_mechanics_disasm.txt:1835-1865`）中仅增加机动消耗 `[mobDef+0x28]` 而不返回负数，陆军正常可踏入。
6. **地形可通行检查（不扣行动力）**：
   - 同 `0x0817c25c..0x0817c2c8`，调用 `GetMobilityDef(gameData, [[army+8]+0x58])`（`ew:0x0019bb28`）与 `GetMoveCost(destArea, mobDef, oppDir, armyType, 1, 0, 0, 0)`（`ew:0x001f2cd4`）：若返回值 `< 0`（如高山、悬崖边 `[area+0x7b]`、不可通行装饰地形），返回 `0`（被挡）；**全程不修改 `[army+0x48/+0x4c]` 行动力字段**。
7. **模式 4 返回与模式 5 提交刷新**：
   - 若为**模式 4（检查）**：上述 6 项全部通过后立即返回 `w0 = 1`。
   - 若为**模式 5（执行）**：执行与 `0x0817c2d8..0x0817c380` 同构的原子搬迁与刷新序列：
     1. 清空旧格占格：`[startArea+0x128] = 0`，`[startArea+0x130] = 0`；
     2. 写入新格占格与部队格指针：`[destArea+0x128] = raw_army`，`[destArea+0x130] = 1`，`[army+0xd0] = raw_destArea`；
     3. 更新部队世界浮点像素坐标：`[army+0xf8] = float(int32 [destArea+0x0c])`，`[army+0xfc] = float(int32 [destArea+0x10])`；
     4. 若 `startArea` 无建筑（`[startArea+0xe8] == 0`）且为海格（或按 `0x0817c300..0x0817c338` 原逻辑），同步清理/更新归属并调用 `ew:0x001f1bfc(destArea, army->country)` 更新目的格归属；
     5. 调用 `ew:0x001959ec(army)` 刷新单位视觉位置，并对 `startArea->id` 与 `destArea->id` 各调用一次 `ew:0x001bc2a4(map, area_id)` 刷新地图边界；
     6. **不扣行动力、不改已行动状态、不改 Lua 朝向表**，返回 `w0 = 1`。

---

## 4. 结构体字段偏移核实总表（全部带包内反汇编行号）

| 结构体 | 偏移 | 类型 | 字段语义 | 验证指令地址 | 包内证据文件:行号 |
|---|---|---|---|---|---|
| `CUnitArea` | `+0x08` | `int32_t` | `area_id`（地图格全局索引） | `ew:0x0817c364`, `0x06f1006c` | `N2_2_3_core_stubs_and_hex_disasm.txt:83,663` |
| `CUnitArea` | `+0x0c`, `+0x10` | `int32_t × 2` | `pixel_x`, `pixel_y`（格中心整数像素坐标） | `ew:0x0817c2fc`, `0x0817c314` | `N2_2_3_core_stubs_and_hex_disasm.txt:637,643` |
| `CUnitArea` | `+0x14` | `uint8_t` | `is_valid`（`!= 0` 为棋盘内有效格） | `ew:0x0817c0d4` | `N2_2_3_core_stubs_and_hex_disasm.txt:499-500` |
| `CUnitArea` | `+0x20..+0x48` | `CUnitArea*[6]` | 6 方向相邻格指针（顺时针 `0=N..5=NW`） | `ew:0x0817c16c..0x0817c230` | `N2_2_3_core_stubs_and_hex_disasm.txt:537-593` |
| `CUnitArea` | `+0x6c` | `uint8_t` | 底层地形槽（`1` = 海格，`8` = 边界无效哨兵） | `ew:0x0817c0dc`, `0x01ddf1b8`, `0x001f077c` | `N2_2_3_core_stubs_and_hex_disasm.txt:299-306,501-503`; `N3_N5_native_mechanics_disasm.txt:1740-1756` |
| `CUnitArea` | `+0x7a` / `+0x7b` | `uint8_t` | 六边河流边掩码（`+0x7a`）/ 悬崖海岸掩码（`+0x7b`） | `ew:0x001f2db0`, `0x001f2e14` | `N3_N5_native_mechanics_disasm.txt:1810-1855` |
| `CUnitArea` | `+0xe8` | `CBuilding*` | 建筑对象指针（`GetBuildingType` 读 `[[+0xe8]+8]+4`） | `ew:0x001f0974`, `0x0817c300` | `N3_N5_native_mechanics_disasm.txt:1757-1771`; `N2_2_3_core_stubs_and_hex_disasm.txt:638` |
| `CUnitArea` | `+0x10c` | `uint32_t` | 工兵浮桥已架设方向位掩码 | `ew:0x001f2e28` | `N3_N5_native_mechanics_disasm.txt:1840-1850` |
| `CUnitArea` | `+0x120` | `CCountry*` | 格子当前归属国家指针 | `ew:0x0817c324`, `0x01e9d19c` | `N2_2_3_core_stubs_and_hex_disasm.txt:647,931` |
| `CUnitArea` | `+0x128` | `CUnitArmy*` | 占格部队指针（空为 `0`） | `ew:0x0817c09c`, `0x0817c0e8` | `N2_2_3_core_stubs_and_hex_disasm.txt:485,504` |
| `CUnitArea` | `+0x130` | `int32_t` | 占格部队计数（空为 `0`，占格为 `1`） | `ew:0x0817c0f4`, `0x0817c304` | `N2_2_3_core_stubs_and_hex_disasm.txt:507,639` |
| `CUnitArea` | `+0x1d0` | `CEntityMap*` | 所属地图实例指针 | `ew:0x0817c0b8`, `0x0817c0c4` | `N2_2_3_core_stubs_and_hex_disasm.txt:492-498` |
| `CUnitArmy` | `+0x08` | `ArmySetting*` | 兵种配置表指针 | `ew:0x0817c268` | `N2_2_3_core_stubs_and_hex_disasm.txt:600` |
| `CUnitArmy` | `+0x28` | `CCountry*` | 部队所属国家指针 | `ew:0x0817c088`, `0x0817c2e4` | `N2_2_3_core_stubs_and_hex_disasm.txt:480,631` |
| `CUnitArmy` | `+0x30` | `CGeneral*` | 挂载将领指针（无将领为 `0`） | `ew:0x001f61c8`, `0x06400058` | `N2_2_3_core_stubs_and_hex_disasm.txt:26`; `N3_N5_native_mechanics_disasm.txt:899` |
| `CUnitArmy` | `+0x44` | `uint16_t` / `int32_t` | 当前生命值 HP（`>= 1` 为存活） | `ew:0x0817c0ac`, `0x06f0ffb8` | `N2_2_3_core_stubs_and_hex_disasm.txt:38,489` |
| `CUnitArmy` | `+0xd0` | `CUnitArea*` | 部队当前所在格指针 | `ew:0x0817c060`, `0x0817c2f8` | `N2_2_3_core_stubs_and_hex_disasm.txt:470,636` |
| `CUnitArmy` | `+0xf8`, `+0xfc` | `float × 2` | 部队渲染世界坐标 `pos_x`, `pos_y` | `ew:0x0817c310`, `0x0817c31c` | `N2_2_3_core_stubs_and_hex_disasm.txt:642,645` |
| `ArmySetting` | `+0x58` | `int32_t` | `MobilityType`（机动类型索引） | `ew:0x0817c27c` | `N2_2_3_core_stubs_and_hex_disasm.txt:605` |
| `ArmySetting` | `+0x60` | `int32_t` | `ArmyType`（`4` = 海军战舰） | `ew:0x001f544c`, `0x001f2e0c` | `N3_N5_native_mechanics_disasm.txt:1772-1778,1830` |
