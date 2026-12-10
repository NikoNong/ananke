# N1.5 已出的全部 APK、测试存档与开关组合包清单说明

> 完整 MD5 / SHA-256 / 证书校验表见 `handover/N1_5_已出APK存档与开关包清单.csv`。

## 一、已实际产出的每一版 APK（共 5 个签名 APK + 1 个对齐中间包）

- **`build/dist/ANANKE-Game-1.0.0-alpha1.apk`**（`3,194,835,165` B）
  - **MD5**：`01d7115e9ebb7737f9f38505934d481f`
  - **SHA-256**：`e0b21be803905cbce619d7112e65ab7a538b9d7da7bffb9950b15d06ff7eeca1`
  - **签名证书**：`bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729 (v1=true, v2=true, v3=true)`
  - **对应工单**：AG01 第二阶段（v1.0.0-alpha1 占位图真机可运行闭环，含 97 将/12章48关/10王国会战首版数据与 12.5 45项解耦原生模块）
  - **Release 位置**：超过 GitHub 2GiB 单附件上限，按 1.9GB 分卷为 N1_5_ANANKE-Game-1.0.0-alpha1.apk.part00 / .part01 上传至 Release handover-20261210
- **`build/dist/ANANKE-Game-1.0.0-alpha2.apk`**（`3,202,075,875` B）
  - **MD5**：`8dcfcfcb46f03bbbee98309bbb3478b1`
  - **SHA-256**：`34f87c7ad1776e185772e5860d3f293511e4158832e1684ec818c09dd07e3aaf`
  - **签名证书**：`bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729 (v1=true, v2=true, v3=true)`
  - **对应工单**：AG01 第三阶段（v1.0.0-alpha2 合入 Grok v2 14套主菜单/切图/短文本并补齐 12.5 粗体字库 227 缺字；因共享 UI 图集 54 处覆写与征服相机越界在 alpha3 回滚修复）
  - **Release 位置**：超过 GitHub 2GiB 单附件上限，按 1.9GB 分卷为 N1_5_ANANKE-Game-1.0.0-alpha2.apk.part00 / .part01 上传至 Release handover-20261210
- **`build/dist/ANANKE-Game-1.0.0-alpha3.apk`**（`3,202,272,126` B）
  - **MD5**：`88391e7fe421e4daf78f2897e279bf06`
  - **SHA-256**：`8227fe49b92a6db3a423cca85b88482d7b8151d2ed1070a6bd7b1380e3533fe0`
  - **签名证书**：`bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729 (v1=true, v2=true, v3=true)`
  - **对应工单**：AG01 第四阶段（v1.0.0-alpha3 回滚 54 处共享 UI 图集恢复 12.5 清晰界面、修复原版九宫格本地存档弹窗、按方案 B 修复 0x2b3bf0/0x2bdba8 及重写 conquest101..110.btl 实装 10 个上古王国会战）
  - **Release 位置**：超过 GitHub 2GiB 单附件上限，按 1.9GB 分卷为 N1_5_ANANKE-Game-1.0.0-alpha3.apk.part00 / .part01 上传至 Release handover-20261210
- **`build/dist/ANANKE-Installer-1.0.0-alpha3.apk`**（`258,712,826` B）
  - **MD5**：`93c160147f30890a7bcfd15bdb5f3d1f`
  - **SHA-256**：`f3d5b80457354cde8085cab5a741cea06c85648217fc6cbc7b5a6674de6a33f5`
  - **签名证书**：`bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729 (v1=false, v2=true, v3=true)`
  - **对应工单**：AG01 第四阶段 + AG07 N0.1/N0.2 方案 A 重编干净版（versionName 1.0.0-alpha3, versionCode 10004，清除旧 .p12 固定迁移口令，证书 SHA-256 bf3ccdb5...；注：alpha1/alpha2 旧安装器已按工单 07 N0.2 撤除销毁）
  - **Release 位置**：单文件直传 Release handover-20261210（N1_5_ANANKE-Installer-1.0.0-alpha3.apk）
- **`build/n1_roundtrip_129/ttzl12.9_roundtrip_signed.apk`**（`2,662,251,294` B）
  - **MD5**：`595e97cdd7d4a252b2c2c7977c994c41`
  - **SHA-256**：`a83870de8018f593aa3d09c0c10fc45f42490b2833592df2cc8431ed07aaa008`
  - **签名证书**：`bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729 (v1=true, v2=true, v3=true)`
  - **对应工单**：AG02 N1.2 / AG05 N1.5 / AG08 N1.10 / AG09 N1.4（Purgatory 12.9 原版主库 4e444729... EW6GRD1 往返重封 + runtime.gidx 重生 + CN=ANANKE Dev 证书 bf3ccdb5... 签名验证包；注：包内 houses.png 仍为原版 1024 图集 dfa564a6...，libew6guard.so 为测试派生公钥版 cf657fb6...）
  - **Release 位置**：超过 GitHub 2GiB 单附件上限，按 1.9GB 分卷为 N1_5_ttzl12.9_roundtrip_signed.apk.part00 / .part01 上传至 Release handover-20261210

> **历史撤包说明**：`v1.0.0-alpha1` 与 `v1.0.0-alpha2` 的早期 `ANANKE-Installer-*.apk` 因包含旧 `.p12` 固定迁移口令分支，已严格按**工单 07 `N0.2`** 从线上 Release 与本机彻底撤除销毁，仅保留按工单 07 方案 A 重编的干净版 `ANANKE-Installer-1.0.0-alpha3.apk`（`versionCode 10004`）。

## 二、已实际产出的全部全解锁测试存档（共 4 版）

- **`build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha1.zip`**（`1,823` B | MD5 `25a88e680d8003bd141ca40510cc1f9e` | SHA-256 `45545d339869e3bd1a585d6a63c4d287e06830e0e1e116cef3f7b8c0dd87a41e`）— AG01 第二阶段（配套 v1.0.0-alpha1 独立全解锁测试存档）
- **`build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha2.zip`**（`1,822` B | MD5 `1897750833b159ed59463e27202687b9` | SHA-256 `177d351ec78b78a16582c84556df8744e56432de2bdf19a4f86d8efd4b9f9d9b`）— AG01 第三阶段（配套 v1.0.0-alpha2 独立全解锁测试存档）
- **`build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha3.zip`**（`1,944` B | MD5 `ee4a5025d215dea9346d36b9973cf2c8` | SHA-256 `3c0524491d1646ac13aaf80277ad99b1992bb6f43da53b24fc2229f3210b4002`）— AG01 第四阶段（配套 v1.0.0-alpha3 独立全解锁测试存档，支持安装器与游戏内 SAF 导入）
- **`build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip`**（`12,351` B | MD5 `b83004fb144bf77078ce54a0623f6159` | SHA-256 `bb844a2151afe52c8541a349876d7872ef50156c2ad93ffcb321b49ba88e0a54`）— AG10 N5.1（由 tools/build_ag10_save_and_checklist.py 生成的 12.9 全解锁测试存档，配套 save/save_manifest.csv 与 save/手机测试清单.md；因 AG10 游戏包未最终合包发布，尚未真机实测）

## 三、4 个开关组合包与 AG10 12.9 终版/回退包现状（如实标注：未出包）

- **4 个补丁③朝向覆层开关组合包**（`ANANKE-Installer-1.0.0-ag10-facing-arrow{1,0}-rear{1,0}.apk`）以及 **AG10 12.9 游戏整包与 2 个补丁②回退包**：
  - 自动化构建脚本 `tools/build_ag10_apks_and_installers.py`、四补丁叠加主库 `build/ag10_so/combined_123/libeuropean-war-6w.so`（MD5 `7e705b99814e23cfdd6a7c2a3f34f739`）与暂存资产 `build/ag10_new_assets/` 已在冻结前生成；
  - 在收到补充工单 11（N0 门禁不通过停止接入）与交接单 01（`N0.2` / `N3.2` 严禁临时补做）前，**尚未执行 `tools/build_ag10_apks_and_installers.py` 产出这 4 个开关组合 APK 与 2 个回退 APK**，故磁盘与 Release 中没有这 4 个开关组合包二进制，已在 `N1_6_进度表.csv` 如实标为 `做了一半`。
