# 补丁②（`TownVisual` 扩容）配套资源与校验值清单（补充工单 09 N1.4.1）

> **占位图声明（重要）**：
> `houses_2048_placeholder_calibration.png` 在 Gemini 正式 8 套古典时代村镇美术到位之前为**占位校准图集（Placeholder Calibration Atlas）**。
> 其中左上象限 `(0..1023, 0..1023)` 保留 Purgatory 12.9 原版 `houses.png` 的原有 `68` 格像素不变；新增 8 套 × 15 格 = `120` 格（对应 `TownVisual` 风格 `6..13` / 国家建筑风格 `17..24`）位于 `2048×2048` 范围内的占位校准槽位，待 Gemini 正式美术交付后按同槽位坐标替换。

| 文件路径（包内相对路径） | 用途与 APK 目标路径 | 尺寸 / 条数 | 字节数 | MD5 | SHA-256 |
|---|---|---|---:|---|---|
| `assets_patch02/houses_2048_placeholder_calibration.png` | 补丁②配套 `2048×2048` 村镇图集（占位校准图），对应 APK 内 `assets/ew7_visuals/towns/houses.png` | `2048×2048` RGBA PNG | `549844` | `1929d4ad25a2279c0896a6ddcb0a5519` | `69cb20f15c9093e1fbf0fc8e61901b0063c6da8e03af71041d73d61d069a4862` |
| `assets_patch02/TownVisualSettings_188.json` | 补丁②配套村镇簇配置表（原版 `68` 条 + 新增 `120` 条），经 `EW6GRD1` 封装后对应 APK 内 `assets/json/ew7_visuals/TownVisualSettings.json` | `188` 条 JSON | `76323` | `df06e74347d16f4f3096b2a61214c4db` | `e297285b7dfb4f377b825fc3110563d2a0516c3480422d44400bc88e1b8deeae` |
