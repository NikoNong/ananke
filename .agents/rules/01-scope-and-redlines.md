---
trigger: always_on
description: "ANANKE 核心范围红线、纯英文项目命名要求与可移植路径准则"
---
# ANANKE 范围与工程红线

1. 必须从精确原版 `Purgatory 12.5`（主基底，SHA256 `6332a3c5a1ace0f17f4db477297b54a5c6e9cc219264aaf3638d76b53fd91cb8`）构建基底，保留 `Purgatory 12.4`（SHA256 `67beb3fc0783d908da71051b16fa2df8821e60ba28c3e9079add8cd9f9e7c947`）作三方合并历史快照，严禁拿旧版 Crownless 生成包充当原版输入。
2. 项目名、应用显示名与音乐曲目名一律使用纯英文（`ANANKE` / `ANANKE Installer` / `ANANKE - <Track Title>`），游戏内历史正文与界面文案正常使用简体中文及对应多语言。
3. 严禁带回已否决功能（国策、`active92` 战法、战场快捷栏、手动界面缩放、旧扩图、私人整备预设），包括电脑 AI 回合逻辑。
4. 在 `handoff-state.json` 中如实区分 `planned`、`coded`、`host_executed` 与 `device_validated`。
