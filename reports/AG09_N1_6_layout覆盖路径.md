# AG09 N1.6（工单 08 N1.8 补全）：`layout.xml`、`assets/assets/layout.xml` 及各候选路径查找顺序核查报告

- **结论**：**通过**（原版 `ttzl12.9_stock.apk` 内的 `assets/assets/layout.xml` 解封后 `5,802,482` B、SHA-256 `7ee9ac3bf2c9bf73669d28a844796d05f77eb52077410fd913f950ecb50bc8e9` **不会被加载，也不会覆盖 `assets/layout.xml`**；APK 内**不存在** `assets/data/layout.xml` 与 `assets/data/ui/layout.xml`；实际运行时固定命中第 1 顺位 `assets/layout.xml`，SHA-256 `23aa97900a26d9371da9c2377d38ce4db0a68e7f6f377ab477c5abf9fc92e56b`）。
- **配套反汇编证据**：`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:2-152` 及 `reports/ag08_evidence/N1_8_layout_override_disasm.txt:7-288`。

---

## 一、原版 `ttzl12.9_stock.apk` 内全部 `layout.xml` 相关条目实盘清单

经解封 `vendor/stock/ttzl12.9_stock.apk` 核实（`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:8-15`）：

| APK 内完整条目路径 | 传给 `AAssetManager_open` 所需的相对路径 | APK 内是否存在 | 原始字节数 | `EW6GRD1` 解封后字节数 | 解封后 SHA-256 |
|---|---|---|---:|---:|---|
| `assets/layout.xml` | `"layout.xml"` | **存在** | `6006990` | `6006798` | `23aa97900a26d9371da9c2377d38ce4db0a68e7f6f377ab477c5abf9fc92e56b` |
| `assets/ui/layout.xml` | `"ui/layout.xml"` | **存在** | `5419656` | `5419464` | `4cc64a54a26d72361a3c4e2af22a0e1161ed6d5a21dc2b656287c5445fe7e97e` |
| `assets/assets/layout.xml` | `"assets/layout.xml"` | **存在** | `5802674` | `5802482` | `7ee9ac3bf2c9bf73669d28a844796d05f77eb52077410fd913f950ecb50bc8e9` |
| `assets/data/layout.xml` | `"data/layout.xml"` | **不存在** | `0` | `0` | —（此前自检表误把 `7ee9ac3b…` 标为 `data/layout.xml`，已在 `AG09_自检表.csv` 订正） |
| `assets/data/ui/layout.xml` | `"data/ui/layout.xml"` | **不存在** | `0` | `0` | — |
| `assets/cg/layout.xml` | `"cg/layout.xml"` | **存在**（CG 子模块配置，独立由 `classes4.dex` 使用，与主 UI `layout.xml` 无关） | `840` | `648` | `8e8963c093059490d43efb0a1882f1d1acd7c68098b6e8d089705d9ae2544e0d` |

---

## 二、`assets/assets/layout.xml` 不会被加载的四段式反汇编证明

Android NDK `AAssetManager_open(AAssetManager* mgr, const char* filename, int mode)` 的 `filename` 参数以 APK 根目录下的 `assets/` 为基准根。因此，要打开 APK 内的 `assets/assets/layout.xml`，调用方传入的 `filename` 字符串必须带有一层 `"assets/"` 前缀，即 **`"assets/layout.xml"`**。

1. **全库字符串与 `classes*.dex` 扫描（`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:4-5`）**：
   - 在 `libeuropean-war-6w.so`（`36,404,778` B）与 `libgreenbox.so`（`9,257,680` B）全文件字节中检索 `"assets/layout.xml"`，命中数均为 **`0`**（`find == -1`）；`classes.dex`..`classes6.dex` 中检索 `"assets/assets"` 或 `"assets/layout.xml"` 命中数亦为 **`0`**。
2. **主 UI 加载器固定传入相对路径 `"layout.xml"`（`0x006e9ef8`，不带 `"assets/"` 前缀）**（`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:18-26`）：
   - `ew vaddr 0x001dcc48 | file_off 0x001dcc48 | raw_le 692800b0 | adrp x9, #0x6e9000`
   - `ew vaddr 0x001dcc54 | file_off 0x001dcc54 | raw_le 29e13b91 | add x9, x9, #0xef8`
   - `ew vaddr 0x001dcc64 | file_off 0x001dcc64 | raw_le e91300f9 | str x9, [sp, #0x20]`
3. **底层资产流打开函数原样将相对路径传给 `AAssetManager_open` PLT `0x0015b2a0`（不拼接 `"assets/"`）**（`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:29-48`）：
   - 资产存在性探测 `0x0016d690..0x0016d69c` 与资产流打开 `0x00170ed0..0x00170edc` 均直接把相对路径指针 `x8` / `x20` 放入 `x1` 调 `0x0015b2a0`，随后 PLT 首条指令跳入拦截器 `0x06f0cc10`：
     - `ew vaddr 0x0016d690 | file_off 0x0016d690 | raw_le e10308aa | mov x1, x8`
     - `ew vaddr 0x0016d69c | file_off 0x0016d69c | raw_le 01b7ff97 | bl #0x15b2a0`
     - `ew vaddr 0x00170ed0 | file_off 0x00170ed0 | raw_le e10314aa | mov x1, x20`
     - `ew vaddr 0x00170edc | file_off 0x00170edc | raw_le f1a8ff97 | bl #0x15b2a0`
     - `ew vaddr 0x0015b2a0 | file_off 0x0015b2a0 | raw_le 5cc6b615 | b #0x6f0cc10`
4. **路径规范化函数 `0x06f0cb50` 与拦截器 `0x06f0cc10` 的完整 4 步查找链均不含 `"assets/layout.xml"`**（`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:55-145`）：
   - **入口规范化（`0x06f0cb50..0x06f0cbe8`）**：仅匹配 `"ui/layout.xml"`（`0x06f1f95d`）、`"data/layout.xml"`（`0x06f1f96b`）、`"data/ui/layout.xml"`（`0x06f1f958`），命中任一均统一改写为 `x20 = "layout.xml"`（`0x06f1f970`）：
     - `ew vaddr 0x06f0cb60 | file_off 0x01ce0b60 | raw_le e16f0930 | adr x1, #0x6f1f95d`
     - `ew vaddr 0x06f0cb70 | file_off 0x01ce0b70 | raw_le 810000f0 | adrp x1, #0x6f1f000`
     - `ew vaddr 0x06f0cb74 | file_off 0x01ce0b74 | raw_le 21ac2591 | add x1, x1, #0x96b`
     - `ew vaddr 0x06f0cb84 | file_off 0x01ce0b84 | raw_le 810000f0 | adrp x1, #0x6f1f000`
     - `ew vaddr 0x06f0cb88 | file_off 0x01ce0b88 | raw_le 21602591 | add x1, x1, #0x958`
     - `ew vaddr 0x06f0cbe4 | file_off 0x01ce0be4 | raw_le 940000f0 | adrp x20, #0x6f1f000`
     - `ew vaddr 0x06f0cbe8 | file_off 0x01ce0be8 | raw_le 94c22591 | add x20, x20, #0x970`
   - **第 1 顺位尝试 `"layout.xml"`（即 APK 内 `assets/layout.xml`）**：
     - `ew vaddr 0x06f0cc74 | file_off 0x01ce0c74 | raw_le e10317aa | mov x1, x23`
     - `ew vaddr 0x06f0cc7c | file_off 0x01ce0c7c | raw_le 20033fd6 | blr x25`
     - `ew vaddr 0x06f0cc84 | file_off 0x01ce0c84 | raw_le 200100b5 | cbnz x0, #0x6f0cca8`
     由于 APK 内 `assets/layout.xml` 存在，`blr x25` 返回非空 `AAsset*`，`0x06f0cc84` 的 `cbnz x0, #0x6f0cca8` 立即短路返回。
   - **第 2、3、4 顺位缺省回退（仅当 `assets/layout.xml` 打开返回 `0` 时才会进入 `0x06f0ce14..0x06f0ce24` → `0x06f0cecc..0x06f0cf04`）**：
     - 第 2 顺位 `"ui/layout.xml"`（`assets/ui/layout.xml`）：`ew vaddr 0x06f0ced0 | file_off 0x01ce0ed0 | raw_le 61540930 | adr x1, #0x6f1f95d` → `ew vaddr 0x06f0cedc | file_off 0x01ce0edc | raw_le 20033fd6 | blr x25` → `ew vaddr 0x06f0cee0 | file_off 0x01ce0ee0 | raw_le 40eeffb5 | cbnz x0, #0x6f0cca8`
     - 第 3 顺位 `"data/layout.xml"`（`assets/data/layout.xml`，APK 内不存在）：`ew vaddr 0x06f0cee4 | file_off 0x01ce0ee4 | raw_le 810000f0 | adrp x1, #0x6f1f000` → `ew vaddr 0x06f0cee8 | file_off 0x01ce0ee8 | raw_le 21ac2591 | add x1, x1, #0x96b` → `ew vaddr 0x06f0cef4 | file_off 0x01ce0ef4 | raw_le 20033fd6 | blr x25` → `ew vaddr 0x06f0cef8 | file_off 0x01ce0ef8 | raw_le 80edffb5 | cbnz x0, #0x6f0cca8`
     - 第 4 顺位 `"data/ui/layout.xml"`（`assets/data/ui/layout.xml`，APK 内不存在）：`ew vaddr 0x06f0cefc | file_off 0x01ce0efc | raw_le 950000f0 | adrp x21, #0x6f1f000` → `ew vaddr 0x06f0cf00 | file_off 0x01ce0f00 | raw_le b5622591 | add x21, x21, #0x958` → `ew vaddr 0x06f0cf04 | file_off 0x01ce0f04 | raw_le 65ffff17 | b #0x6f0cc98`
     - 第 4 顺位失败后直接从 `0x06f0cca4` 返回 `NULL`，**全程没有任何分支构造或尝试 `"assets/layout.xml"`**。

---

## 三、全部路径查找顺序与覆盖结论汇总

1. **主 UI `layout.xml` 的唯一真实查找顺序**：
   `1. assets/layout.xml`（存在，`6,006,798` B，`23aa9790…`，**第 1 顺位命中并短路返回**） → `2. assets/ui/layout.xml`（存在，`5,419,464` B，`4cc64a54…`，**不会覆盖**） → `3. assets/data/layout.xml`（APK 内不存在，**不会覆盖**） → `4. assets/data/ui/layout.xml`（APK 内不存在，**不会覆盖**）。
2. **`assets/assets/layout.xml`（解封后 `5,802,482` B，SHA-256 `7ee9ac3b…`）的结论**：
   属于原版 `12.9` 打包遗留的多套一层 `assets/` 目录的死文件，不在上述 4 步查找链中，全库无 `"assets/layout.xml"` 调用路径，**不会被加载，更不会覆盖 `assets/layout.xml`**。
