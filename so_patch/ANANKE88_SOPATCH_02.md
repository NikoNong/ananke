# ANANKE88_SOPATCH_02：村镇簇 `TownVisual` 扩容（512 条 / 2048×2048 贴图 / Style 17..24 → 6..13）

<!-- ANANKE88 SO-PATCH 02 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 02`（补丁②）
- **标题**：`TownVisual` 条数上限 `128→512`、图集坐标上限与 UV 常数 `1024→2048`、建筑风格 `Style 17..24 → TownVisual Style 6..13` 映射。

## 2. 地址范围与实际汇编字节数（对应 N0.12 第 1 条）
1. **单指令常数与范围放宽点**：`0x01e9d4ec`、`0x01e9dcfc`、`0x01e9de28`、`0x01e9de34`、`0x01e9e190`（各 `4` 字节）及 `0x081c47e0`..`0x081c47e4`（`8` 字节）。
2. **风格映射代码洞（实编 `60` 字节 / `15` 条指令）**：`0x01e9e4c4` 至 `0x01e9e4fc`（返回 `0x01e9e1a0`）。

## 3. 改动目的、4 位掩码依据与 APK 内实际文件配对硬门禁（对应工单 05 `N7`、补充工单 10 `N1.3`）
- **改动目的**：支持原版 `68` 条 + 新增 8 套古典文明村镇簇（`120` 条）合计 `188` 条 `TownVisualSettings.json`（MD5 `df06e74347d16f4f3096b2a61214c4db`）与 `2048×2048` `houses.png` 图集，并将国家建筑风格 `17..24` 映射为 `TownVisual` 内部风格 `6..13`，返回 `0x01e9e1a0` 时保持 `w9 = 4` 原版存活寄存器不变量。
- **4 位掩码不改依据与上下文四段式**：`0x01e9d6f4` 使用 `and w0, w8, #0xf` 提取低 4 位（`0..15`），最大风格号 `13 <= 15`：
  - `ew vaddr 0x01e9d4dc | file_off 0x0191d4dc | raw_le e8fffff0 | adrp x8, #0x1e9c000`
  - `ew vaddr 0x01e9d4ec | file_off 0x0191d4ec | raw_le 0850a752 | mov w8, #0x3a800000`
  - `ew vaddr 0x01e9d4f0 | file_off 0x0191d4f0 | raw_le 0d102c1e | fmov s13, #0.50000000`
  - `ew vaddr 0x01e9d6f4 | file_off 0x0191d6f4 | raw_le 000d0012 | and w0, w8, #0xf`
  - `ew vaddr 0x01e9dcf0 | file_off 0x0191dcf0 | raw_le e0030091 | mov x0, sp`
  - `ew vaddr 0x01e9dcfc | file_off 0x0191dcfc | raw_le 1ffd0171 | cmp w8, #0x7f`
  - `ew vaddr 0x01e9dd00 | file_off 0x0191dd00 | raw_le c80c0054 | b.hi #0x1e9de98`
  - `ew vaddr 0x01e9de28 | file_off 0x0191de28 | raw_le 3f011071 | cmp w9, #0x400`
  - `ew vaddr 0x01e9de2c | file_off 0x0191de2c | raw_le e8010054 | b.hi #0x1e9de68`
  - `ew vaddr 0x01e9de34 | file_off 0x0191de34 | raw_le 1f011071 | cmp w8, #0x400`
  - `ew vaddr 0x01e9de38 | file_off 0x0191de38 | raw_le 8c010054 | b.gt #0x1e9de68`
  - `ew vaddr 0x01e9e190 | file_off 0x0191e190 | raw_le 09190051 | sub w9, w8, #6`
  - `ew vaddr 0x01e9e194 | file_off 0x0191e194 | raw_le 3f150031 | cmn w9, #5`
  - `ew vaddr 0x01e9e1a0 | file_off 0x0191e1a0 | raw_le 48090051 | sub w8, w10, #2`
  - `ew vaddr 0x081c47e0 | file_off 0x020f07e0 | raw_le 29190051 | sub w9, w9, #6`
  - `ew vaddr 0x081c47e4 | file_off 0x020f07e4 | raw_le 3f150031 | cmn w9, #5`
  - `ew vaddr 0x081c47e8 | file_off 0x020f07e8 | raw_le c3feff54 | b.lo #0x81c47c0`
- **APK 成品内实际文件配对门禁（`N1.3.1`）**：`installer/src/cn/lucian/ananke/installer/AnankeGameAssembler.java:141-190` 与 `tests/offline_harness/pack_129_roundtrip_apk.py:199-235` 直接打开签名后的输出 APK 校验其中 `lib/arm64-v8a/libeuropean-war-6w.so` 的 UV 指令与 APK 内 `assets/ew7_visuals/towns/houses.png` 实际宽高（`0840a752` 强制 `2048×2048`，`0850a752` 强制 `1024×1024`），防止源目录与入包资产脱节。

## 4. 改前（`ew`）与改后（`ew_p2`）逐指令四段式证据
- `ew vaddr 0x01e9d4ec | file_off 0x0191d4ec | raw_le 0850a752 | mov w8, #0x3a800000`
- `ew_p2 vaddr 0x01e9d4ec | file_off 0x0191d4ec | raw_le 0840a752 | mov w8, #0x3a000000`
- `ew vaddr 0x01e9dcfc | file_off 0x0191dcfc | raw_le 1ffd0171 | cmp w8, #0x7f`
- `ew_p2 vaddr 0x01e9dcfc | file_off 0x0191dcfc | raw_le 1ffd0771 | cmp w8, #0x1ff`
- `ew vaddr 0x01e9de28 | file_off 0x0191de28 | raw_le 3f011071 | cmp w9, #0x400`
- `ew_p2 vaddr 0x01e9de28 | file_off 0x0191de28 | raw_le 3f012071 | cmp w9, #0x800`
- `ew vaddr 0x01e9de34 | file_off 0x0191de34 | raw_le 1f011071 | cmp w8, #0x400`
- `ew_p2 vaddr 0x01e9de34 | file_off 0x0191de34 | raw_le 1f012071 | cmp w8, #0x800`
- `ew vaddr 0x01e9e190 | file_off 0x0191e190 | raw_le 09190051 | sub w9, w8, #6`
- `ew_p2 vaddr 0x01e9e190 | file_off 0x0191e190 | raw_le cd000014 | b #0x1e9e4c4`
- `ew vaddr 0x01e9e4c4 | file_off 0x0191e4c4 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4c4 | file_off 0x0191e4c4 | raw_le 09050051 | sub w9, w8, #1`
- `ew vaddr 0x01e9e4c8 | file_off 0x0191e4c8 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4c8 | file_off 0x0191e4c8 | raw_le 3f110071 | cmp w9, #4`
- `ew vaddr 0x01e9e4cc | file_off 0x0191e4cc | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4cc | file_off 0x0191e4cc | raw_le e9000054 | b.ls #0x1e9e4e8`
- `ew vaddr 0x01e9e4d0 | file_off 0x0191e4d0 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4d0 | file_off 0x0191e4d0 | raw_le 09450051 | sub w9, w8, #0x11`
- `ew vaddr 0x01e9e4d4 | file_off 0x0191e4d4 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4d4 | file_off 0x0191e4d4 | raw_le 3f1d0071 | cmp w9, #7`
- `ew vaddr 0x01e9e4d8 | file_off 0x0191e4d8 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4d8 | file_off 0x0191e4d8 | raw_le e8000054 | b.hi #0x1e9e4f4`
- `ew vaddr 0x01e9e4dc | file_off 0x0191e4dc | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4dc | file_off 0x0191e4dc | raw_le 1b2d0051 | sub w27, w8, #0xb`
- `ew vaddr 0x01e9e4e0 | file_off 0x0191e4e0 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4e0 | file_off 0x0191e4e0 | raw_le 89008052 | mov w9, #4`
- `ew vaddr 0x01e9e4e4 | file_off 0x0191e4e4 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4e4 | file_off 0x0191e4e4 | raw_le 2fffff17 | b #0x1e9e1a0`
- `ew vaddr 0x01e9e4e8 | file_off 0x0191e4e8 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4e8 | file_off 0x0191e4e8 | raw_le fb03082a | mov w27, w8`
- `ew vaddr 0x01e9e4ec | file_off 0x0191e4ec | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4ec | file_off 0x0191e4ec | raw_le 89008052 | mov w9, #4`
- `ew vaddr 0x01e9e4f0 | file_off 0x0191e4f0 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4f0 | file_off 0x0191e4f0 | raw_le 2cffff17 | b #0x1e9e1a0`
- `ew vaddr 0x01e9e4f4 | file_off 0x0191e4f4 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4f4 | file_off 0x0191e4f4 | raw_le 3b008052 | mov w27, #1`
- `ew vaddr 0x01e9e4f8 | file_off 0x0191e4f8 | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4f8 | file_off 0x0191e4f8 | raw_le 89008052 | mov w9, #4`
- `ew vaddr 0x01e9e4fc | file_off 0x0191e4fc | raw_le 00000000 | udf #0`
- `ew_p2 vaddr 0x01e9e4fc | file_off 0x0191e4fc | raw_le 29ffff17 | b #0x1e9e1a0`
- `ew vaddr 0x081c47e0 | file_off 0x020f07e0 | raw_le 29190051 | sub w9, w9, #6`
- `ew_p2 vaddr 0x081c47e0 | file_off 0x020f07e0 | raw_le 29390051 | sub w9, w9, #0xe`
- `ew vaddr 0x081c47e4 | file_off 0x020f07e4 | raw_le 3f150031 | cmn w9, #5`
- `ew_p2 vaddr 0x081c47e4 | file_off 0x020f07e4 | raw_le 3f350031 | cmn w9, #0xd`

## 5. 代码洞未占用证明、回退校验与两个回退包（`N1.3.3`）
1. 基线 `libeuropean-war-6w.so` 在代码洞 `60/60` 字节全为 `0x00`，无重定位、无跨指令引用、无 FDE 重叠，位于 `PT_LOAD[RX]` 段内。
2. 单补丁② `.so`（`ew_p2`）MD5：`c9bfcc407891f3bc06059328481b8fc3`；`python3 so_patch/revert_02.py build/ag10_so/single_02/libeuropean-war-6w.so /tmp/rev2.so` 还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`。
3. 两个 `N7.6` / `N1.3.3` 回退游戏 APK 均独立通过 `release_check.py`（见 `reports/acceptance/release_check_fallback_l1.txt:1-10` 与 `reports/acceptance/release_check_fallback_l2.txt:1-10`）；Unicorn 真执行模拟日志见 `reports/offline/AG08_Patch02_unicorn_verify.log:1-60`。

<!-- ANANKE88 SO-PATCH 02 END -->
