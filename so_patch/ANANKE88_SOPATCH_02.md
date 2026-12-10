# ANANKE88_SOPATCH_02：村镇簇 `TownVisual` 扩容（512 条 / 2048×2048 贴图 / Style 17..24 → 6..13）

<!-- ANANKE88 SO-PATCH 02 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 02`（补丁②）
- **标题**：`TownVisual` 条数上限 `128→512`、图集坐标上限与 UV 常数 `1024→2048`、建筑风格 `Style 17..24 → TownVisual Style 6..13` 映射。

## 2. 地址范围（虚拟地址与文件偏移）
1. **主段 5 处单指令补丁 + 60 字节代码洞（所属可执行段 `LOAD[vaddr 0x01e90000..0x01ea0000, file_off 0x01910000..0x01920000, RX]`）**：
   - UV 常数 `1/1024 → 1/2048`：`vaddr 0x01e9d4ec..0x01e9d4f0`（`file_off 0x0191d4ec..0x0191d4f0`，4 字节）
   - 条数上限 `128 → 512`：`vaddr 0x01e9dcfc..0x01e9dd00`（`file_off 0x0191dcfc..0x0191dd00`，4 字节）
   - `X+W` 像素上限 `1024 → 2048`：`vaddr 0x01e9de28..0x01e9de2c`（`file_off 0x0191de28..0x0191de2c`，4 字节）
   - `Y+H` 像素上限 `1024 → 2048`：`vaddr 0x01e9de34..0x01e9de38`（`file_off 0x0191de34..0x0191de38`，4 字节）
   - `RebuildStyleGrid` 风格钳位跳板：`vaddr 0x01e9e190..0x01e9e194`（`file_off 0x0191e190..0x0191e194`，4 字节）
   - 风格映射代码洞：`vaddr 0x01e9e4c4..0x01e9e500`（`file_off 0x0191e4c4..0x0191e500`，60 字节 / 15 条指令）
2. **外圈邻格风格范围放宽（所属可执行段 `LOAD[vaddr 0x081c0000..0x081fd8b8, file_off 0x020ec000..0x021298b8, RX]`）**：
   - `vaddr 0x081c47e0..0x081c47e8`（`file_off 0x020f07e0..0x020f07e8`，8 字节 / 2 条指令）

## 3. 改动目的与 4 位掩码不改动依据（对应工单 05 `N7`、工单 08 `N0.A#1`）
- **改动目的**：支持原版 `68` 条 + 新增 8 套古典文明村镇簇（`8 × 15 = 120` 条）合计 `188` 条（上限 `512` 条）及 `2048×2048` `houses.png` 图集，并将 `buildings_hd` / 国家建筑风格 `17..24` 映射为 `TownVisual` 内部风格号 `6..13`，同时严格保持代码洞返回 `0x01e9e1a0` 时寄存器 `w9 = 4` 的原版存活不变量，使原版风格 `1..5` 及非法回退值与基线逐寄存器一致。
- **4 位 Style 掩码够用不改依据（`N7.3` & `N1.2.1`）**：`ew vaddr 0x01e9d6f4 | file_off 0x0191d6f4 | raw_le 000d0012 | and w0, w8, #0xf` 使用低 4 位（`0..15`）提取格子的 `TownVisual` 风格号，而原版 `1..5` 与新增 `6..13` 最大值为 `13 <= 15`，全部落在 4 位无符号区间内，无需扩宽位域。
- **配套资源与禁止混搭硬门禁（`N1.4.1` & `N1.4.2`）**：
  - **包内配套资源与占位声明**：`assets_patch02/houses_2048_placeholder_calibration.png`（`549844` B，MD5 `1929d4ad25a2279c0896a6ddcb0a5519`，SHA-256 `69cb20f15c9093e1fbf0fc8e61901b0063c6da8e03af71041d73d61d069a4862`；**在 Gemini 正式 8 套古典村镇美术到位前为占位校准图集**，左上 `1024×1024` 保留原版 `68` 格像素不变）与 `assets_patch02/TownVisualSettings_188.json`（`76323` B，MD5 `df06e74347d16f4f3096b2a61214c4db`，SHA-256 `e297285b7dfb4f377b825fc3110563d2a0516c3480422d44400bc88e1b8deeae`），校验清单见 `assets_patch02/CHECKSUMS.md:8-10`。
  - **禁止混搭约束与打包脚本自动拦截**：补丁②在 `vaddr 0x01e9d4ec`（`file_off 0x0191d4ec`）把全局共享 UV 比例常量从 `1/1024`（`0x3a800000`）改为 `1/2048`（`0x3a000000`），该常量作用于**全部**样式条目（含原版风格 `1..5`）。因此**含补丁②的 `libeuropean-war-6w.so` 绝不能与原版 `1024×1024` 的 `assets/ew7_visuals/towns/houses.png` 一起打包发布**（否则原版风格 UV 会缩小一半采样错误）。APK 打包脚本已在 `tests/offline_harness/pack_129_roundtrip_apk.py:199-227` 实现硬门禁函数 `enforce_patch02_houses_2048_pairing`（于 `tests/offline_harness/pack_129_roundtrip_apk.py:264-266` 强制调用）：直接读取待入包 `libeuropean-war-6w.so` 的 `file_off 0x0191d4ec` 4 字节与待入包 `houses.png` 的 PNG `IHDR` 宽高，一旦检测到 `0840a752`（`1/2048`）配非 `2048×2048` 图集（或 `0850a752` 配非 `1024×1024` 图集），立即抛出 `ValueError` 中止打包。

## 4. 改前字节和改后字节（十六进制）
- `0x01e9d4ec`（`file_off 0x0191d4ec`）：`0850a752` → `0840a752`
- `0x01e9dcfc`（`file_off 0x0191dcfc`）：`1ffd0171` → `1ffd0771`
- `0x01e9de28`（`file_off 0x0191de28`）：`3f011071` → `3f012071`
- `0x01e9de34`（`file_off 0x0191de34`）：`1f011071` → `1f012071`
- `0x01e9e190`（`file_off 0x0191e190`）：`09190051` → `cd000014`
- `0x01e9e4c4..0x01e9e500`（`file_off 0x0191e4c4..0x0191e500`，60 字节代码洞）：`000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000` → `090500513f110071e9000054094500513f1d0071e80000541b2d0051890080522fffff17fb03082a890080522cffff173b0080528900805229ffff17`
- `0x081c47e0..0x081c47e8`（`file_off 0x020f07e0..0x020f07e8`，8 字节）：`291900513f150031` → `293900513f350031`

## 5. 改前和改后的反汇编对比（Capstone 逐条指令）

| vaddr | file_off | 改前原始 4 字节 (小端) | 改前反汇编 (Capstone) | 改后 4 字节 (小端) | 改后反汇编 (Capstone) | 补丁 |
|---|---|---|---|---|---|---|
| `0x01e9d4ec` | `0x0191d4ec` | `0850a752` | `mov w8, #0x3a800000` | `0840a752` | `mov w8, #0x3a000000` | ② |
| `0x01e9dcfc` | `0x0191dcfc` | `1ffd0171` | `cmp w8, #0x7f` | `1ffd0771` | `cmp w8, #0x1ff` | ② |
| `0x01e9de28` | `0x0191de28` | `3f011071` | `cmp w9, #0x400` | `3f012071` | `cmp w9, #0x800` | ② |
| `0x01e9de34` | `0x0191de34` | `1f011071` | `cmp w8, #0x400` | `1f012071` | `cmp w8, #0x800` | ② |
| `0x01e9e190` | `0x0191e190` | `09190051` | `sub w9, w8, #6` | `cd000014` | `b #0x1e9e4c4` | ② |
| `0x01e9e4c4` | `0x0191e4c4` | `00000000` | `udf #0` | `09050051` | `sub w9, w8, #1` | ② |
| `0x01e9e4c8` | `0x0191e4c8` | `00000000` | `udf #0` | `3f110071` | `cmp w9, #4` | ② |
| `0x01e9e4cc` | `0x0191e4cc` | `00000000` | `udf #0` | `e9000054` | `b.ls #0x1e9e4e8` | ② |
| `0x01e9e4d0` | `0x0191e4d0` | `00000000` | `udf #0` | `09450051` | `sub w9, w8, #0x11` | ② |
| `0x01e9e4d4` | `0x0191e4d4` | `00000000` | `udf #0` | `3f1d0071` | `cmp w9, #7` | ② |
| `0x01e9e4d8` | `0x0191e4d8` | `00000000` | `udf #0` | `e8000054` | `b.hi #0x1e9e4f4` | ② |
| `0x01e9e4dc` | `0x0191e4dc` | `00000000` | `udf #0` | `1b2d0051` | `sub w27, w8, #0xb` | ② |
| `0x01e9e4e0` | `0x0191e4e0` | `00000000` | `udf #0` | `89008052` | `mov w9, #4` | ② |
| `0x01e9e4e4` | `0x0191e4e4` | `00000000` | `udf #0` | `2fffff17` | `b #0x1e9e1a0` | ② |
| `0x01e9e4e8` | `0x0191e4e8` | `00000000` | `udf #0` | `fb03082a` | `mov w27, w8` | ② |
| `0x01e9e4ec` | `0x0191e4ec` | `00000000` | `udf #0` | `89008052` | `mov w9, #4` | ② |
| `0x01e9e4f0` | `0x0191e4f0` | `00000000` | `udf #0` | `2cffff17` | `b #0x1e9e1a0` | ② |
| `0x01e9e4f4` | `0x0191e4f4` | `00000000` | `udf #0` | `3b008052` | `mov w27, #1` | ② |
| `0x01e9e4f8` | `0x0191e4f8` | `00000000` | `udf #0` | `89008052` | `mov w9, #4` | ② |
| `0x01e9e4fc` | `0x0191e4fc` | `00000000` | `udf #0` | `29ffff17` | `b #0x1e9e1a0` | ② |
| `0x081c47e0` | `0x020f07e0` | `29190051` | `sub w9, w9, #6` | `29390051` | `sub w9, w9, #0xe` | ② |
| `0x081c47e4` | `0x020f07e4` | `3f150031` | `cmn w9, #5` | `3f350031` | `cmn w9, #0xd` | ② |

## 6. 代码洞未占用五项证明（`N4.1` 第 6 项）
1. **文件内全零**：基线 `libeuropean-war-6w.so` 在 `file_off 0x0191e4c4..0x0191e500` 共 `60/60` 字节均为 `0x00`；
2. **无重定位引用**：`.rela.dyn` / `.rela.plt` 命中数 = `0`；
3. **无跨指令分支/ADR 引用**：全库 `5322534` 条 RX 指令扫描命中数 = `0`；
4. **不在已有函数范围内**：`.dynsym`/`.symtab` 函数重叠数 = `0`，`.eh_frame` `21709` 个 FDE 重叠数 = `0`（前序最近 FDE 为 `0x006e5c64..0x006e5cc4`）；
5. **位于可执行 `LOAD` 段范围内**：属于 `LOAD[vaddr 0x01e90000..0x01ea0000, file_off 0x01910000..0x01920000, RX]`（权限 `RX`）。

## 7. 回退方法与单补丁还原校验
- 回退脚本：`so_patch/revert_02.py`
- 执行命令：`python3 so_patch/revert_02.py build/ag08_so/single_02/libeuropean-war-6w.so /tmp/reverted_02.so`
- 校验结果：单补丁② `.so` MD5 = `c9bfcc407891f3bc06059328481b8fc3`；执行 `revert_02.py` 还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`，与基线 `4e44472909398fe43dc3e78858adcd5a` 一致（见 `reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt:4`）。资源级第一级回退可去掉 `TownVisualSettings.json` 新增 `120` 行保留 `68` 行；全回退恢复原 `1024×1024` `houses.png`、`68` 行 `TownVisualSettings.json` 与原版 `.so`。

## 8. 离线验证日志与真机边界说明
- **Unicorn 验证脚本**：`tools/unicorn_ag08_patch02_townvisual.py`
- **验证日志与离线合成图**：
  - `reports/offline/AG08_Patch02_unicorn_verify.log`：原版 `68` 条表补丁前后顶点与纹素坐标逐字节一致、`188` 条无越界加载、`513` 条与 `X+W=2059 > 2048` 超限拒绝、未改路径 `1,200` 例（`700 + 500`）逐返回值与内存写入零差异；
  - `reports/offline/AG08_Patch02_120slots_uv_anchor.log`：8 套 × 15 格 = `120` 槽位 UV 与中心锚点逐格核验通过；
  - `reports/offline/AG08_Patch02_style_collision_check.log`：国家风格、`buildings_hd` 风格、村镇簇 `TownVisual` 风格三套编号无撞号；
  - `reports/offline/AG08_N7_5_town_style_06_aegean.png` .. `AG08_N7_5_town_style_13_lateroman.png`（8 张并排离线合成图，非游戏截图）。
- **离线模拟边界**：真机 GPU `2048×2048` 纹理采样与战役大地图实景叠放效果在 Unicorn 中**不能**模拟，已写入 `reports/AG09_N1_7_全解锁测试存档说明.md:89-106` 第 4 项由 Lucian 在手机上实测。

## 9. 与其他补丁的相互影响
- 补丁②的 7 处区间与补丁①、补丁③在虚拟地址和文件偏移上互不重叠，无共用代码洞，无共用被钩函数。

<!-- ANANKE88 SO-PATCH 02 END -->
