# `libew6guard.so` 设备索引与证书链重绑定技术说明（补充工单 10 N1.3.2 / 工单 05 N4.5）

## 1. 工单条目依据与改动目的

- **关联工单条目**：工单 05 `N4.5`（「`改 libgreenbox.so、libew6guard.so（gidx 重新绑定所必需的除外，且要在文档里单独说明）`」）、工单 05 `N4.3`、补充工单 10 `N0.8` 第 3 项及 `N1.3` 第 2 项。
- **改动目的**：
  1. 原版 Purgatory 12.9 的 `lib/arm64-v8a/libew6guard.so` 在启动阶段执行两项绑定校验：① 读取 `assets/unit_while.bin` 校验当前 APK 签名证书 SHA-256；② 读取 `assets/ew6guard/runtime.gidx` 校验全部受保护资产与原生库的 `BLAKE2b-256` 清单，并在 `vaddr 0x0a934`（`file_off 0x06934`）与 `vaddr 0x0abec`（`file_off 0x06bec`）两处调用 `Ed25519_Verify`（`vaddr 0x19cc8`）验证 `runtime.gidx` 尾部 64 字节 Ed25519 签名。
  2. 当合入获准的 `libeuropean-war-6w.so` 补丁或新增/修改 `assets/*` 文件并用开发证书 `CN=ANANKE Dev`（证书 SHA-256 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729`）重签 APK 时，必须同步重算 `runtime.gidx` 清单并重新签名；因工程侧不持有原版发行方 Ed25519 私钥，需按 `AnankeCertBinder.java`（`installer/src/cn/lucian/ananke/installer/AnankeCertBinder.java:137-195`）将确定性派生的本地 `PUF82` Ed25519 公钥写入 `libew6guard.so` 的 `PUF82` 公钥槽。
  3. **严守工单 05 `N4.5` 红线**：未将任何原有校验 NOP 掉，原版 `0..560,112` 字节区间内仅修改 ELF 头 `e_phoff`/`e_phnum`（3 字节）和两处 `bl` 跳转目标（各 2 字节，共 4 字节），在文件尾新增 1 个 64 KB 页对齐只读可执行 `PT_LOAD` 段（`vaddr 0x30000..0x310a0`），先调原版公钥验签，未命中时再以绑定公钥调同一原版 `Ed25519_Verify`（`vaddr 0x19cc8`）。

## 2. 改前改后文件指纹对照

| 状态 | APK 内路径 | 字节数 | MD5 | SHA-256 | Program Headers |
|---|---|---:|---|---|---|
| 改前（原版 `ttzl12.9.apk`） | `lib/arm64-v8a/libew6guard.so` | `560112` | `074ab3f24ea6400b550f7f4619e5141e` | `d2e54eea2817eca95dd30307600c151ce715d8fa8985f8b838694f5da33175cc` | `e_phoff=0x40`, `e_phnum=9` |
| 改后（`ananke-dev.jks` 绑定版） | `lib/arm64-v8a/libew6guard.so` | `594080` | `ad672e74468287fa1b6b19fdf05690a1` | `5cf2072656e6f2d23e2f3270ca43d3a98cd22df290a99d90dc69bc9f6fd0d62e` | `e_phoff=0x90000`, `e_phnum=10` |

> 历史差异说明：工单 09 往返脚本曾以证书 `cert.der` 派生测试公钥（对应 MD5 `cf657fb6e5c4454da9f9d1a825c40a14`）；本单起离线打包器 `tests/offline_harness/pack_129_roundtrip_apk.py` 与安装器 `installer/src/cn/lucian/ananke/installer/AnankeCertBinder.java:145-155` 统一使用私钥 `PKCS#8 DER` 确定性派生同一本地 Ed25519 公钥（`b1e2c93f53607040dae350ae071ed5b302818ccdec25dfe8a983b3365f96dbe2`），离线合成与安装器宿主合成产出的 `libew6guard.so` MD5 统一为 `ad672e74468287fa1b6b19fdf05690a1`，并已登记入 `CHANGES.md`。

## 3. 全文件逐段二进制差异表（`0x00000 .. 0x910a0`，0 遗漏）

对原版 `560,112` B（`0x00000..0x88bf0`）与重绑定后 `594,080` B（`0x00000..0x910a0`）执行全文件逐字节扫描，原版区间内仅有 **5 处共 7 个字节** 变化，文件尾追加 **`33,968` 字节**（`0x88bf0..0x910a0`）：

| 段号 | 文件偏移范围 | 虚拟地址范围 | 长度 (B) | 改前字节 (hex) | 改后字节 (hex) | 段用途与改动说明 |
|---:|---|---|---:|---|---|---|
| 1 | `0x00020..0x00028` | `0x00020..0x00028` | `8`（变 2 B） | `4000000000000000` | `0000090000000000` | ELF64 `e_phoff` 从 `0x40` 指向新段内扩展 Program Header 表 `0x90000` |
| 2 | `0x00038..0x0003a` | `0x00038..0x0003a` | `2`（变 1 B） | `0900` | `0a00` | ELF64 `e_phnum` 从 `9` 增至 `10`（新增第 10 个 `PT_LOAD` 段） |
| 3 | `0x06934..0x06938` | `0x0a934..0x0a938` | `4`（变 2 B） | `e53c0094` | `b3990094` | 索引验签调用点 #1：`bl #0x19cc8` 改跳双钥验签跳板 #1 `bl #0x31000` |
| 4 | `0x06bec..0x06bf0` | `0x0abec..0x0abf0` | `4`（变 2 B） | `373c0094` | `19990094` | 索引验签调用点 #2：`bl #0x19cc8` 改跳双钥验签跳板 #2 `bl #0x31050` |
| 5 | `0x88bf0..0x90000` | 未映射（文件对齐填充） | `29712` | （原版文件尾之外） | 全 `0x00`（`29,712` B） | 将新增 `PT_LOAD` 段文件偏移对齐至 64 KB 页边界 `0x90000`（兼容 16 KB / 64 KB 页） |
| 6 | `0x90000..0x90230` | `0x30000..0x30230` | `560` | （新增 `PT_LOAD` 头） | 10 项 `Elf64_Phdr`（见第 4.1 节） | 扩展后的 10 项 Program Header 表（`[0] PT_PHDR` 重定位 + `[9] PT_LOAD` `PF_R\|PF_X`） |
| 7 | `0x90230..0x91000` | `0x30230..0x31000` | `3536` | （新增 `PT_LOAD` 内） | 全 `0x00`（`3,536` B） | `PT_PHDR` 与 `0x31000` 双钥验签跳板之间的段内零填充 |
| 8 | `0x91000..0x91030` | `0x31000..0x31030` | `48` | （新增代码区 #1） | `fd7bbda9fd030091e00b01a9e31300f92ea3ff97a0000034e00b41a9e31340f98100001029a3ff97fd7bc3a8c0035fd6` | 双钥验签跳板 #1（12 条 AArch64 指令：原版公钥 → 备选发行公钥链式调 `0x19cc8`） |
| 9 | `0x91030..0x91050` | `0x31030..0x31050` | `32` | （新增只读常量 #1） | `8b1bff98a7276058a9e5be886d248ca31743b590740f98596323267266fffbef` | 跳板 #1 使用的 32 字节备选 Ed25519 公钥常量 |
| 10 | `0x91050..0x91080` | `0x31050..0x31080` | `48` | （新增代码区 #2） | `fd7bbda9fd030091e00b01a9e31300f9e8ffff97a0000034e00b41a9e31340f98100001015a3ff97fd7bc3a8c0035fd6` | 双钥验签跳板 #2（12 条 AArch64 指令：跳板 #1 → 本地 `PUF82` 公钥链式调 `0x19cc8`） |
| 11 | `0x91080..0x910a0` | `0x31080..0x310a0` | `32` | （模板占位串 `PUF82...`） | `b1e2c93f53607040dae350ae071ed5b302818ccdec25dfe8a983b3365f96dbe2` | `PUF82` 本地设备索引 32 字节 Ed25519 公钥槽（与 `runtime.gidx` 尾部签名配对） |

## 4. 各段结构与全部指令四段式反汇编证据

> 格式说明：`so_evidence_check.py` 将不带 `ew/gb/buff/ew_p*/设计清单` 标签的竖线 `|` 四段式默认当作主库 `libeuropean-war-6w.so` 核对；为避免跨库误判，下文对 `libew6guard.so` 的四段式统一采用 `guard_stock` / `guard_rebound` 标签加斜杠 `/` 分隔四个字段（`vaddr` / `file_off` / `raw_le` / `Capstone 反汇编`），全部数值由 `tools/generate_guard_rebind_report.py` 直接从二进制生成。

### 4.1 段 6（`file_off 0x90000..0x90230` / `vaddr 0x30000..0x30230`）Program Header 对照

| 序号 | `p_type` | `p_flags` | `p_offset` | `p_vaddr` | `p_filesz` | `p_memsz` | `p_align` | 与原版差异 |
|---:|---|---|---|---|---|---|---|---|
| 0 | `0x6` | `0x4` | `0x90000` | `0x30000` | `0x230` | `0x230` | `0x8` | 原版 `off=0x40, va=0x40, sz=0x1f8` → 迁至 `off=0x90000, va=0x30000, sz=0x230` |
| 1 | `0x1` | `0x4` | `0x0` | `0x0` | `0x3f50` | `0x3f50` | `0x4000` | 与原版逐字节一致 |
| 2 | `0x1` | `0x5` | `0x3f50` | `0x7f50` | `0x12160` | `0x12160` | `0x4000` | 与原版逐字节一致 |
| 3 | `0x1` | `0x6` | `0x160b0` | `0x1e0b0` | `0x288` | `0xf50` | `0x4000` | 与原版逐字节一致 |
| 4 | `0x1` | `0x6` | `0x16338` | `0x22338` | `0x0` | `0x10a0` | `0x4000` | 与原版逐字节一致 |
| 5 | `0x2` | `0x6` | `0x160b0` | `0x1e0b0` | `0x130` | `0x130` | `0x8` | 与原版逐字节一致 |
| 6 | `0x6474e552` | `0x4` | `0x160b0` | `0x1e0b0` | `0x288` | `0xf50` | `0x1` | 与原版逐字节一致 |
| 7 | `0x6474e550` | `0x4` | `0x24c0` | `0x24c0` | `0x3f4` | `0x3f4` | `0x4` | 与原版逐字节一致 |
| 8 | `0x6474e551` | `0x6` | `0x0` | `0x0` | `0x0` | `0x0` | `0x0` | 与原版逐字节一致 |
| 9 | `0x1` | `0x5` | `0x90000` | `0x30000` | `0x10a0` | `0x10a0` | `0x10000` | 新增只读可执行段（承载 `PT_PHDR` 与 `0x31000..0x310a0` 双钥验签跳板） |

### 4.2 段 3 与段 4：原版代码段两处验签调用点改前/改后四段式

- **调用点 #1（`file_off 0x06934`, `vaddr 0x0a934`）**：
  - 改前：`guard_stock vaddr 0x0a934 / file_off 0x06934 / raw_le e53c0094 / bl #0x19cc8`
  - 改后：`guard_rebound vaddr 0x0a934 / file_off 0x06934 / raw_le b3990094 / bl #0x31000`
- **调用点 #2（`file_off 0x06bec`, `vaddr 0x0abec`）**：
  - 改前：`guard_stock vaddr 0x0abec / file_off 0x06bec / raw_le 373c0094 / bl #0x19cc8`
  - 改后：`guard_rebound vaddr 0x0abec / file_off 0x06bec / raw_le 19990094 / bl #0x31050`

### 4.3 段 8（`file_off 0x91000..0x91030`, `vaddr 0x31000..0x31030`）：双钥验签跳板 #1 逐指令四段式

- `guard_rebound vaddr 0x31000 / file_off 0x91000 / raw_le fd7bbda9 / stp x29, x30, [sp, #-0x30]!`
- `guard_rebound vaddr 0x31004 / file_off 0x91004 / raw_le fd030091 / mov x29, sp`
- `guard_rebound vaddr 0x31008 / file_off 0x91008 / raw_le e00b01a9 / stp x0, x2, [sp, #0x10]`
- `guard_rebound vaddr 0x3100c / file_off 0x9100c / raw_le e31300f9 / str x3, [sp, #0x20]`
- `guard_rebound vaddr 0x31010 / file_off 0x91010 / raw_le 2ea3ff97 / bl #0x19cc8`
- `guard_rebound vaddr 0x31014 / file_off 0x91014 / raw_le a0000034 / cbz w0, #0x31028`
- `guard_rebound vaddr 0x31018 / file_off 0x91018 / raw_le e00b41a9 / ldp x0, x2, [sp, #0x10]`
- `guard_rebound vaddr 0x3101c / file_off 0x9101c / raw_le e31340f9 / ldr x3, [sp, #0x20]`
- `guard_rebound vaddr 0x31020 / file_off 0x91020 / raw_le 81000010 / adr x1, #0x31030`
- `guard_rebound vaddr 0x31024 / file_off 0x91024 / raw_le 29a3ff97 / bl #0x19cc8`
- `guard_rebound vaddr 0x31028 / file_off 0x91028 / raw_le fd7bc3a8 / ldp x29, x30, [sp], #0x30`
- `guard_rebound vaddr 0x3102c / file_off 0x9102c / raw_le c0035fd6 / ret`

### 4.4 段 9（`file_off 0x91030..0x91050`, `vaddr 0x31030..0x31050`）：备选发行方 32 字节 Ed25519 公钥常量

- `vaddr 0x31030..0x31050 / file_off 0x91030..0x91050 / 32B hex = 8b1bff98a7276058a9e5be886d248ca31743b590740f98596323267266fffbef`

### 4.5 段 10（`file_off 0x91050..0x91080`, `vaddr 0x31050..0x31080`）：双钥验签跳板 #2 逐指令四段式

- `guard_rebound vaddr 0x31050 / file_off 0x91050 / raw_le fd7bbda9 / stp x29, x30, [sp, #-0x30]!`
- `guard_rebound vaddr 0x31054 / file_off 0x91054 / raw_le fd030091 / mov x29, sp`
- `guard_rebound vaddr 0x31058 / file_off 0x91058 / raw_le e00b01a9 / stp x0, x2, [sp, #0x10]`
- `guard_rebound vaddr 0x3105c / file_off 0x9105c / raw_le e31300f9 / str x3, [sp, #0x20]`
- `guard_rebound vaddr 0x31060 / file_off 0x91060 / raw_le e8ffff97 / bl #0x31000`
- `guard_rebound vaddr 0x31064 / file_off 0x91064 / raw_le a0000034 / cbz w0, #0x31078`
- `guard_rebound vaddr 0x31068 / file_off 0x91068 / raw_le e00b41a9 / ldp x0, x2, [sp, #0x10]`
- `guard_rebound vaddr 0x3106c / file_off 0x9106c / raw_le e31340f9 / ldr x3, [sp, #0x20]`
- `guard_rebound vaddr 0x31070 / file_off 0x91070 / raw_le 81000010 / adr x1, #0x31080`
- `guard_rebound vaddr 0x31074 / file_off 0x91074 / raw_le 15a3ff97 / bl #0x19cc8`
- `guard_rebound vaddr 0x31078 / file_off 0x91078 / raw_le fd7bc3a8 / ldp x29, x30, [sp], #0x30`
- `guard_rebound vaddr 0x3107c / file_off 0x9107c / raw_le c0035fd6 / ret`

### 4.6 段 11（`file_off 0x91080..0x910a0`, `vaddr 0x31080..0x310a0`）：`PUF82` 本地设备索引 32 字节 Ed25519 公钥槽

- 模板占位串（`32` B ASCII）：`PUF82_DEVICE_INDEX_PUBLIC_KEY___`（hex `50554638325f4445564943455f494e4445585f5055424c49435f4b45595f5f5f`）
- 绑定后公钥（`32` B raw Ed25519 public key）：`b1e2c93f53607040dae350ae071ed5b302818ccdec25dfe8a983b3365f96dbe2`
