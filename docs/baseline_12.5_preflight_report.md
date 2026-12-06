# ANANKE — Purgatory 12.5 主基底采集、12.4 差异预检与首章衔接年份实证报告

## 一、主基底指纹与注册结果
- **目标文件**：`vendor/stock/ttzl12.5_sign.apk.1`
- **文件大小**：`2,994,926,102` 字节（精确吻合 `baselines.json` 预期）
- **SHA-256**：`6332a3c5a1ace0f17f4db477297b54a5c6e9cc219264aaf3638d76b53fd91cb8`
- **归档条目**：`25,217` 条（较 12.4 的 `19,876` 增加 `5,341` 条资源文件）；音频条目：`148` 条（与 12.4 完全一致，无增删改）。
- **注册状态**：已通过 `tools_v1.2/prepare_baseline_v2.py --register-candidate --promote-primary` 回填至 `tools_v1.2/baselines.json` 及 `project/tools/baselines.json`，提升 `purgatory-12.5` 为 `activeProductionBaseline`，同时完整保留 `purgatory-12.4` 作 `fallbackAuditBaseline` 三方合并参照。

## 二、12.4 → 12.5 核心组件与 `EW6GRD1` 实测解封对比
借助 `tools/unseal_ew6grd1.py`（从 `12.5` 包内 `lib/arm64-v8a/libew6guard.so` 提取公钥与对称密钥完成 Ed25519 验签及 ChaCha20-Poly1305 解封），得出关键结论：

1. **封装头（`EW6GRD1\0`）明文一致性**：
   - `assets/layout.xml`、`CampaignSettings.json`、`CampaignMajorChapters.json`、`CampaignChapterPresentation.json`、`def_motion.xml` 等文件在 `diff-12.4-to-12.5.json` 中看似密文 SHA-256 改变，但**字节长度差为 `0`**。
   - 经 `unseal_ew6grd1.py` 实测解封后：`12.5` `layout.xml` 明文 SHA-256 为 `3e39d3e1211f7768a4a9b9c9e468aa0c0d1ce869d27ef25b4a32518c1e7b40e8`，`CampaignSettings.json` 明文 SHA-256 为 `d85537cf6efafb49089bbd26636ef25994915319d790b9ad7219b628df8ec6a3`，**与 12.4 历史明文完全逐字节一致**！密文哈希差异仅由上游每次封包生成随机 `nonce` 引起，不构成结构破坏。
   - `12.5` `assets/layout.xml` 实测包含原版控件 `btn_showAd`、`img_ad_switch`、`btn_load`、`rpt_stages`、`gbox_stageInfo`，再次验证“严禁删节点，仅 `visible="false"` 隐藏”红线的必要性。
2. **`lib/arm64-v8a/libeuropean-war-6w.so` ELF 与 650 处钩点实测比对**：
   - `12.5` `.so` 大小为 `33,618,993` 字节（比 `12.4` 多 `+8,128` 字节，SHA-256 `6ca51cec0d6c15d48120d7edebe2f0e982e9975ad743c508d0d935454c4d4e02`）。
   - 使用 `pyelftools` 逐条校验 `reference-source/audit/native_build92.json` 记录的 **650 处原版 HOOK 偏移原始字节（`before`）**：**650 / 650 全部 100% 字节匹配（`mismatched=0, unmapped=0`）**。
   - 校验 ANANKE 预留扩展虚拟地址段（`CODE 0x65d0000`、`STATE 0xb000000`、`EXTRA147 0x6710000`、`COMBINED2930 0x67c4000`、`EXTRA2913 0x6804000`、`REPAIR2936 0x68c4000`）：**全部 0 段重叠（`overlap=[]`）**。
   - 结论：12.5 与 12.4 原生核心代码 ABI 兼容，仅在尾部存在上游增量段变化，现有解耦模块具备直接向 12.5 对接的坚实基础（但最终 `.so` 重链仍需在真机与安卓环境验证后升级状态）。

## 三、原版首章衔接年份（AD 451 / 452）一手实证
通过对 `ttzl12.5_sign.apk.1` 内 `EW6GRD1` 封装文件实测解封与交叉检验：
1. `assets/json/CampaignSettings.json`（52 章）：`Id=0` 为教学关 `10001–10004`；正式第 1 章 `Id=1` 起始关卡为 **`10101–10107`**。
2. `assets/json/ConquerSettings.json`（33 条记录）：首条时代剧本 **`Id=1` 为 `"AD 452"`（`Time=452, Month=4, Open=1`）**，配套 `assets/map/map5_451@2x.pkm`、`map5_452@2x.pkm` 等地图资源。
3. `assets/stringtable_tw.ini` 解封条目明确记载：
   - `year300101=451年`、`text300101=沙隆之战（卡塔隆平原之战）...大败阿提拉率领的匈人大军`；
   - `fitarmy_conquer_0=所有征服可用（最早：公元452年，ID 1）`；
   - 原版第 1 章起始于公元 **451 年（沙隆会战）— 452 年（阿提拉侵意）**。
4. **工程衔接结论**：Gemini 史料第 12 章末关 `CH12_M04`（`28048`）精确收束于 **公元 429–450 年高卢前夜**，通关后直接解锁原版首章 `10101`（公元 451 年），前传 10 大王国会战以 `AD 395`（`C_ANC_10`）收尾衔接原版 `AD 452`（`Id=1`），实现**零年份断层、零历史事件重叠**。
