# GEMINI.md — ANANKE 工作区工程配置（Google Antigravity 专用）

## 项目身份与定位
- **正式名称**：`ANANKE`（全语言统一使用英文名 `ANANKE`，不设中文项目名或拼音缩写），初始版本 `1.0.0`。
- **应用包名与显示名**：安装工具 `cn.lucian.ananke.installer`（显示名 `ANANKE Installer`）；生成游戏 `cn.lucian.ananke.game`（显示名 `ANANKE`）。
- **底层基底**：主产线目标基底已升级对齐最新原版 **Purgatory 12.5**（云盘包 `ttzl12.5_sign.apk.1`，`2,994,926,102` 字节，链接 `https://drive.google.com/file/d/12GiwM75fXkYOetm_n8XlQflN0H6w8Y-j/view?usp=drivesdk`），同时在 `baselines.json` 中保留 **Purgatory 12.4**（`2,721,091,488` 字节）已核验快照作为三方合并与差异审计参照。
- **双端工程兼容**：支持 **Google Antigravity** 与 **Codex** 独立或接力开发。一律使用工作区相对路径，每完成一项验证同步更新 `handoff-state.json`。

## 核心工程铁律
1. **严格执行 49 项确认范围**：仅迁移 `project/project.json` 与 `project/migration/retention_decisions.json` 批准保留的功能；彻底排除国策、手动 UI 缩放、战场快捷栏、旧版主动战法（`active92`，含电脑自动施放）、旧被动重做、旧扩图与私人整备存档。
2. **全界面视觉与五比例门禁**：征服界面游戏内文本称“王国会战”，保留当前布局、选国交互及两类独立读档（`conquest<ID>.sav` 时代战局与 `mcs1–6.sav` 手动槽位）。所有界面视觉严格对齐指定参考视频 `HnVideoEditor_2026_11_25_191802698.mp4`，并自动适配 **`16:9`、`20:9`、`4:3`、`3:2`、`16:10`** 五种比例，交验前先输出真渲染并排对比图。
3. **原生控件非空保护**：凡 `libeuropean-war-6w.so` 原生函数未判空直接查找的 XML 节点（如设置页 `btn_showAd`、`img_ad_switch`），只能隐藏（`visible="false"`），严禁从 `layout.xml` 删除，防止 `SIGSEGV` 闪退。
4. **实事求是登记状态**：严格区分 `planned`（有方案）、`coded`（已写代码）、`host_executed`（构建机已跑通）与 `device_validated`（真机实测通过）。
