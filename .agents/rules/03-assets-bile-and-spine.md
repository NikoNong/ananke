---
trigger: model_decision
description: "接入 BILE 24fps 骨骼兵模、Spine 动态立绘、章节封面或 Suno 配乐时适用"
---
# 素材、BILE 兵模、动态立绘与配乐接入规则

1. **BILE 24fps 骨骼兵模**：由 `assets/` 下的 `<res>.png|webp` + `<res>.xml` + `<res>.bin` 构成；同名时引擎优先读取 `.webp`；严禁改动原部件矩形 `x/y/w/h` 破坏矩阵锚点。
2. **动态立绘**：采用 `ew7_visuals` 分层骨骼网格（4.5–5 秒循环，30 fps，第 0 帧严格等于原画，锁定五官／手／武器刚体），并生成 `l1–l6` 降采样纹理按 `GL_MAX_TEXTURE_SIZE` 自动匹配。
3. **Raven 词典**：保持严格 UTF-8 键序，严禁覆盖原版非空文本键。
4. **主菜单与配乐配对**：按同一 `era_key` 成对随机抽取时代动态主菜单与 BGM，原版章节继续保留原版配乐。
