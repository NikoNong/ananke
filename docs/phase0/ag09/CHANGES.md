# CHANGES.md — ANANKE Purgatory 12.9 原生层获准补丁变更台账

基线 `so/libeuropean-war-6w.so` MD5：`4e44472909398fe43dc3e78858adcd5a`（`36,404,778` 字节）
三补丁叠加版 `combined_123/libeuropean-war-6w.so` MD5：`e4b1faa6f1215d165d278937d85bb929`（SHA-256：`2d3bfce0e586c569d26890d763a72bc7ffaa5d5eae7857e90067c48e00b04a08`）
`so/libgreenbox.so` MD5：`a4d433f6c08235c8616e95a50129ce55`（零改动）
`so/libew6buff.so` MD5：`ccd5b49294dbf08b7b774d89382a983d`（零改动）

---

<!-- ANANKE88 SO-PATCH 01 BEGIN -->
## ANANKE88 SO-PATCH 01：`SwapArea` 1 格击退模式 4 / 5 与方案 A `bit 56` 通道
- **修改地址**：
  - 入口跳板：`vaddr 0x0817c000..0x0817c004`（`file_off 0x021f4000..0x021f4004`，4 字节）
  - 代码洞：`vaddr 0x08195400..0x081956ac`（`file_off 0x02299400..0x022996ac`，684 字节）
- **单补丁版 MD5**：`31d1f7e026af5274aa3b20465a85ff76`
- **改动目的**：工单 05 `N5` 及工单 08 `N0.A#3` 放行的 1 格击退可推性检查（模式 4）与位移刷新（模式 5），落实先清 `bit 56`、目标格仅取自 `[startArea + 32 + dir*8]`、仅接受 `Lua_EW6ReadPointer` 顶字节 `0x01` 隧道指针及复用模式 3 `0x0817c2d8` 提交块四项约束。
- **回退方法**：`python3 so_patch/revert_01.py <patched.so> <reverted.so>`（还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`）。
- **验证日志**：`reports/offline/AG08_Patch01_unicorn_verify.log`、`reports/offline/AG09_N1_3_lua53_unicorn.log`、`reports/offline/N5_case01.txt`..`N5_case19.txt`、`reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt`。
<!-- ANANKE88 SO-PATCH 01 END -->

---

<!-- ANANKE88 SO-PATCH 02 BEGIN -->
## ANANKE88 SO-PATCH 02：村镇簇 `TownVisual` 512 条 / 2048px / Style 17..24 → 6..13
- **修改地址**：
  - 单指令常数放宽：`vaddr 0x01e9d4ec`、`0x01e9dcfc`、`0x01e9de28`、`0x01e9de34`（`file_off 0x0191d4ec`、`0x0191dcfc`、`0x0191de28`、`0x0191de34`，各 4 字节）
  - 风格映射跳板与代码洞：`vaddr 0x01e9e190`（`file_off 0x0191e190`，4 字节）→ 代码洞 `vaddr 0x01e9e4c4..0x01e9e500`（`file_off 0x0191e4c4..0x0191e500`，60 字节）
  - 外圈邻格风格上限：`vaddr 0x081c47e0..0x081c47e8`（`file_off 0x020f07e0..0x020f07e8`，8 字节）
- **单补丁版 MD5**：`c9bfcc407891f3bc06059328481b8fc3`
- **改动目的**：工单 05 `N7` 及工单 08 `N0.A#1` 放行的 8 套新村镇簇扩容（条数 `128→512`、贴图尺寸 `1024→2048`、`buildings_hd` 风格 `17..24` 映射至 `TownVisual` 风格 `6..13`）。
- **回退方法**：`python3 so_patch/revert_02.py <patched.so> <reverted.so>`（还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`）。
- **验证日志**：`reports/offline/AG08_Patch02_unicorn_verify.log`、`reports/offline/AG08_Patch02_120slots_uv_anchor.log`、`reports/offline/AG08_Patch02_style_collision_check.log`。
<!-- ANANKE88 SO-PATCH 02 END -->

---

<!-- ANANKE88 SO-PATCH 03 BEGIN -->
## ANANKE88 SO-PATCH 03：地图层朝向箭头与背后 3 格高亮轻量覆层钩子
- **修改地址**：
  - 入口跳板：`vaddr 0x001b9694..0x001b9698`（`file_off 0x001b9694..0x001b9698`，4 字节）
  - 代码洞：`vaddr 0x01f18000..0x01f181a4`（`file_off 0x01990000..0x019901a4`，420 字节；只读共享 `.bss` 缓冲区 `vaddr 0x01f32000..0x01f33000`）
- **单补丁版 MD5**：`f7c98fc1ba42b0b96949ad5ed74e70d2`
- **改动目的**：工单 05 `N6.2` 及工单 08 `N0.A#1` 放行的地图地面层朝向箭头与背后 3 格高亮渲染钩子。
- **回退方法**：`python3 so_patch/revert_03.py <patched.so> <reverted.so>`（还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`）。
- **验证日志**：`reports/offline/AG08_Patch03_unicorn_verify.log`、`reports/offline/AG09_N1_5_nonempty_1000_unicorn.log`。
<!-- ANANKE88 SO-PATCH 03 END -->
