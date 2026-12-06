# ANANKE — 供美术端（Grok）对齐的 12.5 字体加载与王国会战剧本核实简报

以下两项均直接从实测解封后的 `ttzl12.5_sign.apk.1` 原版资产与 `libeuropean-war-6w.so` 核实得出，非猜测结论。

---

## 一、引擎字体加载机制核实（`assets/font_resource.xml` + `libeuropean-war-6w.so`）

1. **支持在 `assets/font/` 下直接挂载外部 `.otf` / `.ttf` 矢量字体（FreeType 引擎驱动）**：
   - `libeuropean-war-6w.so` 内置 FreeType 矢量光栅化管线（含 `FT_Init_FreeType`、`FT_Done_FreeType`、`ecFontFreeType`），**并非仅限于系统字体或位图字库**。
   - 原版 `assets/font_resource.xml` 实测同时混用两种字体机制：
     - **矢量字体（`assets/font/*.otf` / `.ttf`）**：包内实际直接挂载 `assets/font/noto_cn.otf`、`noto_tw.otf`、`noto_en.otf`、`noto_en2.otf`、`noto_ja.otf`、`noto_ko.otf`、`noto_de.otf`、`noto_black_*.otf`、`font_currency.otf` 及 **`assets/font/noto_num.ttf`**（可见引擎原生兼容 `.otf` 与 `.ttf` 后缀，通过 XML 属性 `file="font/<name>" ext="ttf|otf" lang="true|false"` 拼接加载）。
     - **位图字体（`.fnt` + `.png`/`.ktx`）**：数字徽章、等级、战力等美术特效数字（如 `font_ascii`、`font_age`、`font_fight_num`、`font_lv`、`font_icon`）走位图图集。
   - **Android 平台 `<SysFont>` 兜底仅为 `"Arial"`**（`<def platform="android" font="Arial" file=""/>`），因此中/欧文显示样式和替换定制必须通过 `assets/font/` 挂载自定义 `.ttf`/`.otf` 并在 `assets/font_resource.xml` 中配置 `file` 与 `ext` 实现。
   - **给 Grok 的实操建议**：若替换古典衬线/体例字体，可将 `.ttf` 或 `.otf` 放入 `assets/font/`（按 `lang="true"` 的语言后缀规则如 `_cn.ttf`/`_en.ttf`，或设 `lang="false"` 统一文件）并更新 `font_resource.xml` 的 `ext="ttf"`；特殊金属/浮雕数字仍沿用 `.fnt + .png/.ktx` 位图图集。

---

## 二、12.5 `ConquerSettings.json` vs 12.4 槽位差异核对

- **12.4 原版**：共 `32` 条记录（常规 `Id 1–31` 即 `AD 452` 至 `AD 1553` / `AD 1500`，外加隐藏测试/彩蛋槽 `Id=1899`「吕宋 · 1899年2月」`Open=0`）。
- **12.5 原版**：共 `33` 条记录（在 12.4 全部 `32` 条基础上，**新增 1 条 `Id=970`「马其顿内战 · 刺杀未遂」**，`Time=970, Month=1, Open=0, Type=0, DiplomacyMode=0`，属于 `Open=0` 非常规时代入口的特殊事件剧本）。
- **结论对 ANANKE 的影响**：
  1. 原版常规时代战局仍然是 **`Id 1–31`（`AD 452`—`AD 1553`）**；
  2. 前传 10 大王国会战统一占用预留段 **`Id 101–110`**（`BC 1185`—`AD 395`），与原版 `1–31`、`970`、`1899` **全无任何 ID 冲突**；
  3. 时代动态主菜单池继续按归并后的 `14` 套（前传 8 套 + 原版归并 6 套）执行即可，无需为 `970`/`1899` 单独加菜单。
