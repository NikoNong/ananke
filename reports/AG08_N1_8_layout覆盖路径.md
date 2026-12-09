# AG08 N1.8：`layout.xml`、`data/ui/layout.xml` 与 `data/layout.xml` 引用地址及查找顺序核查

本报告按工单 08 N1.8 核查 `libeuropean-war-6w.so`（MD5 `4e44472909398fe43dc3e78858adcd5a`）与 `libgreenbox.so`（MD5 `a4d433f6c08235c8616e95a50129ce55`）中 `"layout.xml"`、`"data/ui/layout.xml"`、`"data/layout.xml"`（含同串尾部的 `"ui/layout.xml"`）的全部引用地址、APK 内对应文件状态及实际查找顺序。反汇编证据文件见 `reports/ag08_evidence/N1_8_layout_override_disasm.txt`。

---

## 一、字符串位置与 APK 条目核实

1. **字符串位置（`reports/ag08_evidence/N1_8_layout_override_disasm.txt:7-25`）**
   - `"layout.xml"`：`vaddr 0x006e9ef8`（`file_off 0x006e9ef8`，位于 `LOAD[vaddr 0x00000000..0x00897090, file_off 0x00000000..0x00897090, RX]`），以及下述两个带前缀字符串的尾子串 `0x06f1f960`、`0x06f1f970`；`libgreenbox.so` 中无匹配。
   - `"data/ui/layout.xml"`：`vaddr 0x06f1f958`（`file_off 0x01cf3958`，位于 `LOAD[vaddr 0x06f00000..0x06f46187, file_off 0x01cd4000..0x01d1a187, RX]`）；其 `+5` 偏移 `vaddr 0x06f1f95d`（`file_off 0x01cf395d`）同时作为 `"ui/layout.xml"` 被 `adr` 引用。
   - `"data/layout.xml"`：`vaddr 0x06f1f96b`（`file_off 0x01cf396b`，位于同一 `LOAD[vaddr 0x06f00000..0x06f46187, file_off 0x01cd4000..0x01d1a187, RX]`）；其 `+5` 偏移 `vaddr 0x06f1f970`（`file_off 0x01cf3970`）同时作为规范化目标 `"layout.xml"` 被引用。
2. **原版 `ttzl12.9_stock.apk` 中候选条目存在性（`reports/ag08_evidence/N1_8_layout_override_disasm.txt:27-34`）**
   - `assets/layout.xml`：**存在**（解封后 `6,006,798` B，SHA-256 `23aa97900a26d9371da9c2377d38ce4db0a68e7f6f377ab477c5abf9fc92e56b`）；
   - `assets/ui/layout.xml`：**存在**（解封后 `5,419,464` B，SHA-256 `4cc64a54a26d72361a3c4e2af22a0e1161ed6d5a21dc2b656287c5445fe7e97e`）；
   - `assets/data/layout.xml`：**不存在**；
   - `assets/data/ui/layout.xml`：**不存在**。

---

## 二、全部引用地址与反汇编证据（N0.2 四项格式）

### 1. 主界面加载器传入 `"layout.xml"`（`0x006e9ef8`）
`reports/ag08_evidence/N1_8_layout_override_disasm.txt:37-47`：
- `vaddr 0x001dcc48 | file_off 0x001dcc48 | raw_le 692800b0 | adrp x9, #0x6e9000`
- `vaddr 0x001dcc54 | file_off 0x001dcc54 | raw_le 29e13b91 | add x9, x9, #0xef8`
- `vaddr 0x001dcc64 | file_off 0x001dcc64 | raw_le e91300f9 | str x9, [sp, #0x20]`

UI 管理器初始化时固定请求相对路径 `"layout.xml"`。

### 2. 路径规范化函数 `0x06f0cb50` 对 `"data/layout.xml"` 与 `"data/ui/layout.xml"` 的第 1 处引用
该函数同时被文件读取入口 `vaddr 0x003665f0 | file_off 0x003665f0 | raw_le 9c9aae15 | b #0x6f0d060` → `vaddr 0x06f0d068 | file_off 0x01ce1068 | raw_le bafeff97 | bl #0x6f0cb50`（见 `reports/ag08_evidence/N1_8_layout_override_disasm.txt:316-332`）以及 `AAssetManager_open` 拦截包装器 `vaddr 0x06f0cc58 | file_off 0x01ce0c58 | raw_le beffff97 | bl #0x6f0cb50`（见 `reports/ag08_evidence/N1_8_layout_override_disasm.txt:112-113`）调用。

`0x06f0cb50` 内部依次调用 `strcmp`（PLT `0x0015eb60`）比对输入路径 `x19`（`reports/ag08_evidence/N1_8_layout_override_disasm.txt:68-90`）：
- 比对 `"ui/layout.xml"`（`0x06f1f95d`）：
  - `vaddr 0x06f0cb60 | file_off 0x01ce0b60 | raw_le e16f0930 | adr x1, #0x6f1f95d`
  - `vaddr 0x06f0cb68 | file_off 0x01ce0b68 | raw_le fe474996 | bl #0x15eb60`
  - `vaddr 0x06f0cb6c | file_off 0x01ce0b6c | raw_le c0030034 | cbz w0, #0x6f0cbe4`
- 比对 `"data/layout.xml"`（`0x06f1f96b`）：
  - `vaddr 0x06f0cb70 | file_off 0x01ce0b70 | raw_le 810000f0 | adrp x1, #0x6f1f000`
  - `vaddr 0x06f0cb74 | file_off 0x01ce0b74 | raw_le 21ac2591 | add x1, x1, #0x96b`
  - `vaddr 0x06f0cb7c | file_off 0x01ce0b7c | raw_le f9474996 | bl #0x15eb60`
  - `vaddr 0x06f0cb80 | file_off 0x01ce0b80 | raw_le 20030034 | cbz w0, #0x6f0cbe4`
- 比对 `"data/ui/layout.xml"`（`0x06f1f958`）：
  - `vaddr 0x06f0cb84 | file_off 0x01ce0b84 | raw_le 810000f0 | adrp x1, #0x6f1f000`
  - `vaddr 0x06f0cb88 | file_off 0x01ce0b88 | raw_le 21602591 | add x1, x1, #0x958`
  - `vaddr 0x06f0cb90 | file_off 0x01ce0b90 | raw_le f4474996 | bl #0x15eb60`
  - `vaddr 0x06f0cb94 | file_off 0x01ce0b94 | raw_le 80020034 | cbz w0, #0x6f0cbe4`
- 上述任一命中时均跳至 `0x06f0cbe4`，把路径统一改写为 `"layout.xml"`（`0x06f1f970`）返回：
  - `vaddr 0x06f0cbe4 | file_off 0x01ce0be4 | raw_le 940000f0 | adrp x20, #0x6f1f000`
  - `vaddr 0x06f0cbe8 | file_off 0x01ce0be8 | raw_le 94c22591 | add x20, x20, #0x970`

### 3. `AAssetManager_open` 拦截器 `0x06f0cc10` 对 `"data/layout.xml"` 与 `"data/ui/layout.xml"` 的第 2 处引用及查找顺序
`AAssetManager_open` 的 PLT 入口在 `vaddr 0x0015b2a0 | file_off 0x0015b2a0 | raw_le 5cc6b615 | b #0x6f0cc10` 被重定向到 `0x06f0cc10`（其中 `x25` 从 GOT `0x008eddb8` 读取真实 NDK `AAssetManager_open` 函数指针，`reports/ag08_evidence/N1_8_layout_override_disasm.txt:57-61,103-107`）。

当请求 `"layout.xml"`（或经 `0x06f0cb50` 规范化为 `x23 = "layout.xml"`）时：
1. **第 1 顺位（最高优先级）：直接打开 `"layout.xml"`（即 APK 内 `assets/layout.xml`）**（`reports/ag08_evidence/N1_8_layout_override_disasm.txt:118-124`）：
   - `vaddr 0x06f0cc74 | file_off 0x01ce0c74 | raw_le e10317aa | mov x1, x23`（`x23 = "layout.xml"`）
   - `vaddr 0x06f0cc7c | file_off 0x01ce0c7c | raw_le 20033fd6 | blr x25`（调用真实 `AAssetManager_open(mgr, "layout.xml", mode)`）
   - `vaddr 0x06f0cc84 | file_off 0x01ce0c84 | raw_le 200100b5 | cbnz x0, #0x6f0cca8`（**非空则立即跳转函数尾声 `0x06f0cca8` 返回该 `AAsset*`，后续回退分支全部跳过**）
2. **仅当 `assets/layout.xml` 打开失败返回 `NULL`（`x0 == 0`）时**，才进入 `0x06f0ce14..0x06f0cf04`（当 `strcmp(x21, "layout.xml") == 0` 时跳 `0x06f0cecc`，见 `reports/ag08_evidence/N1_8_layout_override_disasm.txt:224-228,269-284`）按以下顺序逐个尝试回退：
   - **第 2 顺位回退 `"ui/layout.xml"`（`assets/ui/layout.xml`）**：
     - `vaddr 0x06f0ced0 | file_off 0x01ce0ed0 | raw_le 61540930 | adr x1, #0x6f1f95d`
     - `vaddr 0x06f0cedc | file_off 0x01ce0edc | raw_le 20033fd6 | blr x25`
     - `vaddr 0x06f0cee0 | file_off 0x01ce0ee0 | raw_le 40eeffb5 | cbnz x0, #0x6f0cca8`
   - **第 3 顺位回退 `"data/layout.xml"`（`assets/data/layout.xml`）**：
     - `vaddr 0x06f0cee4 | file_off 0x01ce0ee4 | raw_le 810000f0 | adrp x1, #0x6f1f000`
     - `vaddr 0x06f0cee8 | file_off 0x01ce0ee8 | raw_le 21ac2591 | add x1, x1, #0x96b`
     - `vaddr 0x06f0cef4 | file_off 0x01ce0ef4 | raw_le 20033fd6 | blr x25`
     - `vaddr 0x06f0cef8 | file_off 0x01ce0ef8 | raw_le 80edffb5 | cbnz x0, #0x6f0cca8`
   - **第 4 顺位回退 `"data/ui/layout.xml"`（`assets/data/ui/layout.xml`）**：
     - `vaddr 0x06f0cefc | file_off 0x01ce0efc | raw_le 950000f0 | adrp x21, #0x6f1f000`
     - `vaddr 0x06f0cf00 | file_off 0x01ce0f00 | raw_le b5622591 | add x21, x21, #0x958`
     - `vaddr 0x06f0cf04 | file_off 0x01ce0f04 | raw_le 65ffff17 | b #0x6f0cc98`（在 `0x06f0cca4` 执行 `blr x25` 后返回）

---

## 三、逐路径结论汇总

- **实际查找顺序**：
  `1. assets/layout.xml` →（仅当前者不存在时）`2. assets/ui/layout.xml` → `3. assets/data/layout.xml` → `4. assets/data/ui/layout.xml`。
- **各候选路径是否会覆盖 `assets/layout.xml`（SHA-256 `23aa9790...`）**：

| 路径字符串 | 字符串地址（文件偏移） | 引用代码地址 | APK 内是否存在 | 结论 |
|---|---|---|---|---|
| `layout.xml`（对应 `assets/layout.xml`） | `vaddr 0x006e9ef8` (`0x006e9ef8`) / `0x06f1f970` (`0x01cf3970`) | `0x001dcc54`、`0x06f0cbe8`、`0x06f0ce18` | 存在（`23aa9790...`） | **第 1 顺位命中加载**（`0x06f0cc7c` 打开非空后在 `0x06f0cc84` 直接返回） |
| `ui/layout.xml`（对应 `assets/ui/layout.xml`） | `vaddr 0x06f1f95d` (`0x01cf395d`) | `0x06f0cb60`、`0x06f0ced0` | 存在（`4cc64a54...`） | **不会覆盖** `assets/layout.xml`（排第 2 顺位，且主动请求 `"ui/layout.xml"` 也会先被 `0x06f0cb50` 改写去读 `assets/layout.xml`） |
| `data/layout.xml`（对应 `assets/data/layout.xml`） | `vaddr 0x06f1f96b` (`0x01cf396b`) | `0x06f0cb70`、`0x06f0cee4` | 不存在 | **不会覆盖** `assets/layout.xml`（排第 3 顺位缺省回退，且即使放入 APK 也会被第 1 顺位 `assets/layout.xml` 短路截断） |
| `data/ui/layout.xml`（对应 `assets/data/ui/layout.xml`） | `vaddr 0x06f1f958` (`0x01cf3958`) | `0x06f0cb84`、`0x06f0cefc` | 不存在 | **不会覆盖** `assets/layout.xml`（排第 4 顺位缺省回退，且即使放入 APK 也会被第 1 顺位 `assets/layout.xml` 短路截断） |
