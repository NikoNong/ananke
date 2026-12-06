# ANANKE — 工程端接手总入口（Codex ＆ Google Antigravity 双栖版）

本项目支持由 **Google Antigravity**（IDE / CLI / Remote Agent / `/swarm` 多代理编排）或 **OpenAI Codex** 独立承担，亦支持两者在中途按模块无缝交接。

## 一、快速挂载方式

1. **在 Google Antigravity 中打开**：
   - 将原 `Codex-Project-Handoff.zip` 解压作为工作区根目录，再将本修订包内文件合并覆盖至同级目录（确保 `GEMINI.md`、`AGENTS.md`、`.agents/rules/` 位于仓库根部）。
   - Antigravity 会自动加载 `GEMINI.md`、`AGENTS.md` 以及 `.agents/rules/` 下的 4 条强制工程护栏规则。
   - 若使用 Antigravity `/swarm` 并行编排，推荐按四个互不写冲突的子通道切分：
     - **Track 1（基底与数据适配）**：运行 `tools_v1.2/prepare_baseline_v2.py` 解封原版 `Purgatory 12.4`（及对比 `12.5`），确认 `CampaignSettings.json` 首关精确年份并建立三方合并读取器；
     - **Track 2（原生 C/ARM64 功能解耦移植）**：从 `reference-source/native-project/r92/` 剥离国策、旧战法（`active92`）与快捷栏，仅移植 `project.json` 批准的 45 项保留特性并补齐 `EW6_CrownlessRelation136`、`EW6_RealismSupplyMorale2922` 真实原版接口绑定；
     - **Track 3（全界面 AD 视觉与五比例渲染验证）**：对照视频 `HnVideoEditor_2026_11_25_191802698.mp4`，集成 Grok 交付的共享 UI、14 套时代动态主菜单与查将可见入口，输出 `16:9, 20:9, 4:3, 3:2, 16:10` 五比例并排 Walkthrough 预览图供验收；
     - **Track 4（前传12章48关、10大王国会战与音频集成）**：接入 `Gemini-ANANKE-History-Delivery-v1.0.zip` 史料表、Grok 美术与 Suno 成品音频，跑通安装工具 `cn.lucian.ananke.installer` 与游戏包 `cn.lucian.ananke.game` 构建。
2. **在 Codex 中打开**：
   - 直接读取根目录 `AGENTS.md`、`handoff-state.json` 与 `project/project.json`，所有构建与校验命令完全基于标准 Python 3 / Clang NDK / Headless CLI，零图形界面锁死。

## 二、跨平台路径与交接铁律

1. **严禁硬编码容器临时路径**：一律禁止在脚本中写 `/dev/shm/...` 或固定 `/workspace/...`；原版 APK、旧归档 `Crownless-2.9.37-Source.zip` 统一通过 `--stock` CLI 参数或环境变量 `ANANKE_STOCK_APK`、`ANANKE_LEGACY_SOURCE_ZIP` 传入。
2. **状态账本同步（`handoff-state.json`）**：每完成一个模块，必须如实将状态分别标记为 `planned`、`coded`、`host_executed` 或 `device_validated`（模拟器／离线光栅门禁只算 `host_executed`，只有真机实测反馈后才可升为 `device_validated`）。
3. **发布门禁**：执行 `python3 project/tools/check_scope.py project/migration/feature_manifest.json --require-complete` 通过前，拒绝打正式发布标签。
