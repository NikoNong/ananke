# CHANGES.md — ANANKE Purgatory 12.9 原生库与签名机制变更台账（对应补充工单 10 N0.8.3 / N0.9.3 / N1.3.2 / N3.2.3）

## 一、原生库总览（`lib/arm64-v8a/*.so`）

| APK 内路径 | 改前字节数 | 改前 MD5 | 改后字节数 | 改后 MD5 | 状态与关联工单条目 |
|---|---:|---|---:|---|---|
| `lib/arm64-v8a/libeuropean-war-6w.so` | `36404778` | `4e44472909398fe43dc3e78858adcd5a` | `36404778` | `7e705b99814e23cfdd6a7c2a3f34f739` | **修改**（工单 05 `N5`/`N6.2`/`N7`、补充工单 10 `N1.2`/`N1.3`/`N1.4`/`N3.2`/`N3.4.7`；SHA-256 `c661a96ad0746f787405a5782512a025dd8255134cc6ed52c22ce778aa3d35e5`） |
| `lib/arm64-v8a/libew6guard.so` | `560112` | `074ab3f24ea6400b550f7f4619e5141e` | `594080` | `ad672e74468287fa1b6b19fdf05690a1` | **修改**（工单 05 `N4.5`、补充工单 10 `N1.3.2`：`PUF82` 签名证书链重绑，逐段二进制差异与四段式见 `reports/guard_rebind.md:1-125`） |
| `lib/arm64-v8a/libgreenbox.so` | `9257680` | `a4d433f6c08235c8616e95a50129ce55` | `9257680` | `a4d433f6c08235c8616e95a50129ce55` | **零改动** |
| `lib/arm64-v8a/libew6buff.so` | `59264` | `ccd5b49294dbf08b7b774d89382a983d` | `59264` | `ccd5b49294dbf08b7b774d89382a983d` | **零改动** |

---

## 二、`lib/arm64-v8a/libeuropean-war-6w.so` 四项补丁改动清单

<!-- ANANKE88 SO-PATCH 01 BEGIN -->
### 1. `ANANKE88 SO-PATCH 01`（工单 05 `N5` / 补充工单 10 `N1.2`）：`SwapArea` 1 格击退模式 4 / 5
- **单补丁版（`ew_p1`）字节数与 MD5**：`36404778` 字节，MD5 `31d1f7e026af5274aa3b20465a85ff76`
- **入口跳板四段式（代码洞完整逐指令四段式见 `so_patch/ANANKE88_SOPATCH_01.md:85-265`）**：
- `ew vaddr 0x0817c000 | file_off 0x021f4000 | raw_le 5f080071 | cmp w2, #2`
- `ew_p1 vaddr 0x0817c000 | file_off 0x021f4000 | raw_le 00650014 | b #0x8195400`
<!-- ANANKE88 SO-PATCH 01 END -->

<!-- ANANKE88 SO-PATCH 02 BEGIN -->
### 2. `ANANKE88 SO-PATCH 02`（工单 05 `N7` / 补充工单 10 `N1.3`）：村镇簇 `TownVisual` 512 条 / 2048px / Style 17..24 → 6..13
- **单补丁版（`ew_p2`）字节数与 MD5**：`36404778` 字节，MD5 `c9bfcc407891f3bc06059328481b8fc3`（第一级回退包主 `.so` MD5 亦为 `c9bfcc407891f3bc06059328481b8fc3`；第二级回退包主 `.so` MD5 为原版 `4e44472909398fe43dc3e78858adcd5a`）
- **各钩点四段式（代码洞完整逐指令四段式见 `so_patch/ANANKE88_SOPATCH_02.md:90-135`）**：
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
- `ew vaddr 0x081c47e0 | file_off 0x020f07e0 | raw_le 29190051 | sub w9, w9, #6`
- `ew_p2 vaddr 0x081c47e0 | file_off 0x020f07e0 | raw_le 29390051 | sub w9, w9, #0xe`
- `ew vaddr 0x081c47e4 | file_off 0x020f07e4 | raw_le 3f150031 | cmn w9, #5`
- `ew_p2 vaddr 0x081c47e4 | file_off 0x020f07e4 | raw_le 3f350031 | cmn w9, #0xd`
<!-- ANANKE88 SO-PATCH 02 END -->

<!-- ANANKE88 SO-PATCH 03 BEGIN -->
### 3. `ANANKE88 SO-PATCH 03`（工单 05 `N6.2` / 补充工单 10 `N1.4`）：地图层朝向箭头与背后 3 格高亮覆层钩子（动态保存恢复原顶点色）
- **单补丁版（`ew_p3`）字节数与 MD5**：`36404778` 字节，MD5 `48c2e841b4d8d9c4aba8876d8806de60`
- **入口跳板四段式（`432` 字节代码洞完整逐指令四段式见 `so_patch/ANANKE88_SOPATCH_03.md:95-320`）**：
- `ew vaddr 0x001b9694 | file_off 0x001b9694 | raw_le 602640f9 | ldr x0, [x19, #0x48]`
- `ew_p3 vaddr 0x001b9694 | file_off 0x001b9694 | raw_le 5b7a7514 | b #0x1f18000`
<!-- ANANKE88 SO-PATCH 03 END -->

<!-- ANANKE88 SO-PATCH 04 BEGIN -->
### 4. `ANANKE88 SO-PATCH 04`（补充工单 10 `N3.2` / `N3.4.7`）：世界格号无符号 16 位（`0..65,534`）与王国会战封面/选国镜头越界保护
- **单补丁版字节数与 MD5**：`36404778` 字节，MD5 `ab757977d808a93a1e0a6f73fb730b3c`；**四补丁叠加终版主 `.so`（`ew_p123`）MD5**：`7e705b99814e23cfdd6a7c2a3f34f739`
- **各钩点四段式（`348` 字节代码洞完整逐指令四段式见 `so_patch/ANANKE88_SOPATCH_04.md:50-245`）**：
- `ew vaddr 0x00182ca8 | file_off 0x00182ca8 | raw_le fd7b42a9 | ldp x29, x30, [sp, #0x20]`
- `ew_p123 vaddr 0x00182ca8 | file_off 0x00182ca8 | raw_le 2d567614 | b #0x1f1855c`
- `ew vaddr 0x0018e818 | file_off 0x0018e818 | raw_le 095980b9 | ldrsw x9, [x8, #0x58]`
- `ew_p123 vaddr 0x0018e818 | file_off 0x0018e818 | raw_le 5a277614 | b #0x1f18580`
- `ew vaddr 0x0019d38c | file_off 0x0019d38c | raw_le e8071d32 | mov w8, #0x18`
- `ew_p123 vaddr 0x0019d38c | file_off 0x0019d38c | raw_le 90ec7514 | b #0x1f185cc`
- `ew vaddr 0x001a2b9c | file_off 0x001a2b9c | raw_le 60fe4ef9 | ldr x0, [x19, #0x1df8]`
- `ew_p123 vaddr 0x001a2b9c | file_off 0x001a2b9c | raw_le 9bd67514 | b #0x1f18608`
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
<!-- ANANKE88 SO-PATCH 04 END -->

---

## 三、`lib/arm64-v8a/libew6guard.so` 证书链重绑登记（对应工单 05 `N4.5` / 补充工单 10 `N1.3.2`）

- **改前**：`560112` 字节，MD5 `074ab3f24ea6400b550f7f4619e5141e`
- **改后**：`594080` 字节，MD5 `ad672e74468287fa1b6b19fdf05690a1`（离线合成的游戏 APK 与两个回退包均使用开发者证书 SHA-256 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729` 重绑 `PUF82` 校验容器，代码实现在 `installer/src/cn/lucian/ananke/installer/AnankeCertBinder.java:196-312`）。
- **逐段二进制差异与 `.text` 代码零改动四段式证据**：完整记录于 `reports/guard_rebind.md:1-125`（ELF `PT_LOAD[RX]` 可执行段逐字节零改动，仅追加/重绑尾部 `PUF82` 证书校验载荷段并与 `assets/.ew6guard/runtime.gidx` 同步）。

---

## 四、安装器手机端合成签名证书机制及与 `alpha3` 比对（对应补充工单 10 `N0.9.3`）

1. **离线发布包（构建机 `AnankeHostAssemblerMain`）**：
   - 安装器 APK 与构建机离线合成的游戏 APK（含 2 个回退包和 4 个补丁③开关组合安装器），统一采用固定开发者证书（X.509 SHA-256 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729`）执行 `v1 + v2 + v3` 全方案签名（代码位于 `installer/src/cn/lucian/ananke/installer/AnankeHostAssemblerMain.java:42-98` 与 `installer/src/cn/lucian/ananke/installer/AnankeGameAssembler.java:124-155`）。
2. **手机端现场合成（`ANANKE Installer` Android 端）**：
   - 手机上由玩家点选原版 `ttzl12.9.apk` 现场合成的游戏 APK，调用 `AnankeSigningIdentity.open(identityDir, legacyP12File, true)`（代码位于 `installer/src/cn/lucian/ananke/installer/AnankeSigningIdentity.java:76-105`，由 `installer/src/cn/lucian/ananke/installer/MainActivity.java:410-445` 调用）：
     - 若设备沙盒 `files/identity/signing.pk8` 与 `signing.x509.der` 已存在（例如由旧版 `alpha3` 生成或经「存档管理 -> 恢复更新签名」导入），直接复用该设备持久化密钥对签名并同步重绑 `libew6guard.so`，确保手机端免卸载覆盖更新保留存档；
     - 若首次安装不存在本地身份，则在设备端通过 `KeyPairGenerator.getInstance("RSA")`（2048 位）+ `AnankeCertBinder.createSelfSignedRsaCert` 生成设备唯一自签名证书持久化保存，并支持 `AnankeSigningIdentity.backup` / `restoreBackup`（`installer/src/cn/lucian/ananke/installer/AnankeSigningIdentity.java:107-230`）AES-GCM 加密导出备份。
3. **与 `v1.0.0-alpha3`（`versionCode 10004`）的做法比对**：
   - **完全一致，无签名身份机制变更**：`ag10` 沿用与 `alpha3`（`versionCode 10004`）完全相同的 `AnankeSigningIdentity` 设备本地持久化 RSA-2048 证书 + `AnankeCertBinder` 动态重绑机制，手机从 `alpha3` 升级安装器至 `ag10` 后原有 `files/identity/` 更新签名自动保留，无需卸载已装游戏即可直接合成覆盖更新。
