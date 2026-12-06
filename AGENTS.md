# AGENTS.md — ANANKE 工程端通用说明（Codex ＆ Google Antigravity）

本工程同时适配 **Google Antigravity** 与 **OpenAI Codex**：

1. 开工前先读 `先读_工程端接手说明_Codex与Antigravity通用.md`、`project/project.json`、`handoff-state.json` 与 `specs_v1.2/`。
2. 严禁硬编码 `/dev/shm/...` 或 `/workspace/...` 等容器临时路径；原版 APK 与历史大归档统一通过命令行参数或环境变量传入。
3. 游戏与安装工具统一使用纯英文名称 `ANANKE` 与 `ANANKE Installer`；Suno 曲目统一使用纯英文标题（见 `Suno-ANANKE-Music-Prompts-v1.3.zip`）。
4. 从 `reference-source/native-project/r92/` 拆分共享原生模块时，确保已否决的国策、快捷栏与 `active92` 战法在玩家端和 AI 端均彻底剥离。
5. 按 `specs_v1.2/稳定ID与跨角色命名空间规范_v1.2.md` 预留段接入 `Gemini-ANANKE-History-Delivery-v1.1.zip` 的 12 章 48 关与 10 个前传王国会战数据。
