# KEYS.md — ANANKE 原生补丁模式号、覆层缓冲区与风格映射调用约定登记表

## 1. `SwapArea` 新模式号与方案 A Lua 调用约定（`ANANKE88 SO-PATCH 01`，工单 05 `N5` / 工单 08 `N0.A#3`）

### 1.1 原生 C/ARM64 直调约定（入口 `ew_base + 0x01ddf0dc` → `0x0817c000`）
- `int SwapArea(CUnitArmy* army /*x0*/, CUnitArea* destArea /*x1*/, int mode /*w2*/)`
  - `mode = 0`：原版相邻双单位换位可执行性检查（行为未改）
  - `mode = 1`：原版相邻双单位换位执行（行为未改）
  - `mode = 2`：原版 2 格直线冲锋/半回旋（`canCaracole`）目标格检查（当 `x1` 顶字节 `!= 0x01` 时行为未改）
  - `mode = 3`：原版 2 格直线冲锋/半回旋执行（当 `x1` 顶字节 `!= 0x01` 时行为未改）
  - `mode = 4`（新增）：1 格击退可推性检查（检查与起点格 1 格相邻、同图有效、空置、无任何建筑 `GetBuildingType == 0`、海陆/礁石/河流相符、`GetMoveCost >= 0`，不扣行动力；可推返回 `1`，被挡返回 `0`）
  - `mode = 5`（新增）：1 格击退执行（先执行 `mode = 4` 全部检查，通过后将邻接表原生带标签目标格指针 `x22` 移入 `[army + 0xd0]` 并刷新占格、归属 `0x001f1bfc`、单位视觉 `0x001959ec`、双格地图 `0x001bc2a4`，不扣行动力、不改已行动状态、不改朝向，返回 `1`）

### 1.2 Lua 侧方案 A 隧道约定（`libgreenbox.so` 零改动）
- `dest_clean = Lua_EW6ReadPointer(start_area_ptr, 32 + push_dir * 8)`（必须来自 `gb 0x00348800`，满足 `dest_clean >= 0x10000`、`(dest_clean & 7) == 0` 且 `(dest_clean >> 56) == 0`）
- `dest_tagged = dest_clean | (1 << 56)`（顶字节精确为 `0x01`）
- 检查调用：`Lua_EW6SwapArea(army_ptr, dest_tagged, 2)` → 代码洞路由至模式 4
- 执行调用：`Lua_EW6SwapArea(army_ptr, dest_tagged, 3)` → 代码洞路由至模式 5

---

## 2. 村镇簇 `TownVisual` 风格号与 `buildings_hd` 风格映射表（`ANANKE88 SO-PATCH 02`，工单 05 `N7.3`）

| 文明 / 建筑簇名称 | 国家 / `buildings_hd` Style 编号 | `TownVisualSettings.json` Style 编号 | 映射公式（代码洞 `ew 0x01e9e4c4`） |
|---|---|---|---|
| 原版西欧 / 东欧 / 中东 / 东亚 / 美洲（5 套） | `1 .. 5` | `1 .. 5` | `w27 = style`（原样保留） |
| 爱琴青铜（Aegean Bronze） | `17` | `6` | `w27 = style - 11` |
| 希腊城邦（Hellenic Polis） | `18` | `7` | `w27 = style - 11` |
| 罗马共和与帝国（Roman Classical） | `19` | `8` | `w27 = style - 11` |
| 两河与波斯近东（Near East） | `20` | `9` | `w27 = style - 11` |
| 埃及尼罗河（Nile Egypt） | `21` | `10` | `w27 = style - 11` |
| 迦太基布匿（Punic North Africa） | `22` | `11` | `w27 = style - 11` |
| 凯尔特与日耳曼部族（Celtic-Germanic Tribal） | `23` | `12` | `w27 = style - 11` |
| 晚期罗马与拜占庭前夜（Late Roman） | `24` | `13` | `w27 = style - 11` |
| 其余未定义风格号 | 任意非 `1..5, 17..24` 值 | `1` | 回退默认风格 `1`（与原版一致） |

---

## 3. 地图层朝向与背后 3 格覆层缓冲区 ABI（`ANANKE88 SO-PATCH 03`，工单 05 `N6.2`）

- **缓冲区虚拟地址**：`ew_base + 0x01f32000`（`4,096` 字节页对齐 R+W `.bss` 区，Lua 通过 `Lua_LoadELFMemoryBase` + 写内存接口填充，原生钩子 `ew 0x001b9694 → 0x01f18000` 只读消费）：
  - `+0x00`（`uint32`）：魔数 `0x46414345`（ASCII `'FACE'`，小端字节 `45 43 41 46`）；不等于该值时钩子直接跳过。
  - `+0x04`（`uint32`）：当前有效条目数 `count`（原生侧自动钳位 `<= 508`；`0` 时直接跳过）。
  - `+0x08`（`uint32`）：开关掩码 `flags`：
    - `bit 0`（`0x1`）：`facing.arrow`（`1` = 绘制朝向箭头，`0` = 关闭朝向箭头）
    - `bit 1`（`0x2`）：`facing.rear_highlight`（`1` = 绘制背后 3 格高亮，`0` = 关闭背后 3 格高亮）
  - `+0x0c`（`uint32`）：保留字段（填 `0`）。
  - `+0x10 + i * 8`（`0 <= i < count`，每项 `8` 字节）：
    - `+0x00`（`int32`）：地图格 `area_id`（传给 `CAreaManager::GetAreaById(mgr, area_id)`）
    - `+0x04`（`uint32`）：打包属性 `packed`：
      - `bits [7:0]`：`kind`（`1` = 朝向箭头，顶点色 `0xFFE4C78D`；`2` = 背后 3 格高亮，顶点色 `0xB0FF5040`）
      - `bits [15:8]`：`dir`（`0..5`，仅 `kind == 1` 使用，旋转角 `rot_rad = dir * 1.04719755f`）
      - `bits [31:16]`：保留（填 `0`）。
