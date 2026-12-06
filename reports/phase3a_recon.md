# ANANKE Phase 3A 预研与交付包核验报告

生成时间：2026-12-06  
依据交付包：`vendor/packages/ANANKE-Grok-Story-Art-UI-v2.zip`（`1,302,959,057` 字节，SHA-256 `26bf3d65ae1d62955c3f55a339b75a01cde8a766d99e154587af8fd8486cd330`，解压至 `vendor/grok_v2/`）

---

## 一、`00_先读_交付说明.md` 核心摘要与边界清单

- **基座与品牌**：锚定 `ttzl12.5_sign.apk`（炼狱 12.5）；品牌纯英文 `ANANKE` / `ANANKE Installer`；游戏内正文为简体中文；统一样例剧本 `C_ANC_01`「BC 1185 · 青铜落日」（迈锡尼联军 / 阿伽门农）。
- **已交付且可立即合入（v2 交付包共 28 个文本/数据文件、506 张图片、14 个循环预览 MP4、14 个 ORA 源）**：
  1. `D_逐章短文本/`：12 章 48 关（`201–212` / `28001–28048`）章名、简介、432 条逐关对白（`2800101–2804809`）、97 名将（`59001–59097`）称号与短传、`ANANKE_stringtable_zh_片段.ini`、`ANANKE_def_dialogues_片段.xml`（注意 CSV 含 21 个名录外说话人、`说话人=旁白` 行及 5 位原版同名将领需按说明对齐 ID）。
  2. `E_品牌/`：透明底纯英文 `logo.png`（627×190）与 `@2x`（1254×380），游戏图标与 `ANANKE Installer` 图标（1024×1024 满版 + 圆角透明版，含 `_preview_*` 无需接入）。
  3. `C2_主菜单精修/`：14 套全部完成（`01_epic` 至 `14_heroes`），含 2560×1440 无字主图、分层 PNG、序列帧（flag/smoke/ember）、五比例校验图与每套 `00_说明.md` 中的精确 `cw_crops` 五比例裁切数组。
  4. `A_UI视觉规范/`：以 `五比例预览_v2_无衬线字体与新标志/`（01–06）与 `五比例预览_v3_全界面补齐/`（07–23）为现行标准；统一采用 `font_resource.xml` 的 `noto`（正文）+ `noto_black`（标题/大号字）无衬线字体系，废除旧版 Noto Serif + Cinzel 方案。
  5. `F_UI切图/`（99 张 PNG + `slices.json`）：九宫格（羊皮纸面板、装备技能槽、立绘框）、三段条（标题条、名牌条）、红蓝四态按钮、HUD（结束回合、暂停、深色资源条、编制三段条、时代瓷砖）、6 枚圆形功能钮（`icon_gear_功能_140` / `icon_scroll_读档_140` 等含常态+按下态，无内置底部文字）、8 枚技能装备图标、8 枚前传首关国家徽记、6 名首章将领头像（阿伽门农另含 `1152×2304` 立绘）、3 枚迈锡尼兵种切图、6 枚建筑图标与进度条/开关控件。
- **Grok 明确声明“下一批补齐”的边界（本阶段保持占位或既有机制，待下一批补充）**：
  - 剩余章节其余将领头像/立绘与其余兵种切图（本批仅首章 6 将与迈锡尼 3 兵种）。
  - 独立切图尚未单独拆出的子页细节：模式入口、章节内关卡选择页细节、王国会战读档列表细化切图、装备升级、图鉴（将领/皮肤/时代）、战场补给/迷雾/难度、外交谈判/援助/宣战、建筑升级弹窗、帮助与 Toast 提示条。

---

## 二、Purgatory 12.5 字体与 0 缺字审计（`reports/phase3a_font_audit.json` & `reports/stock_125_font_resource.xml`）

1. **`assets/font_resource.xml` 实测结构**：
   - `PAD/HD`、`PAD/SD`、`PHONE/HD` 中全部正文/标题槽位均映射 `file="font/noto"`（`ext="otf"`, `lang="true"` -> 运行时加载 `assets/font/noto_cn.otf` / `noto_tw.otf` 等），而 `12.5` 包内额外随附 `assets/font/noto_black_cn.otf` 与 `noto_black_tw.otf` 作为粗体字库（含 2,256 / 2,356 个字形）。
2. **12.5 原包字库与 ANANKE 字符集对照**：
   - 字符集规模：`build/generated/data` 非 ASCII 共 `1,698` 字；Grok `D_逐章短文本` 共 `1,649` 字；合集 `union_game`（含代码/UI 中文）`2,104` 字；含说明文档 `union_all` `2,262` 字。
   - 原版 `assets/font/noto_cn.otf` / `noto_tw.otf`（各 `11,772,444` B，30,847 映射字形）：对 `generated_data` **0 缺字**、对 `grok_D_data` **0 缺字**、`union_game` 仅差 `country_dossiers2925.h` 英文国情串里的拉丁扩展字符 `'Š'`（实由 `noto_en.otf` / `noto_black_en.otf` 渲染，两份英文字库均含 `Š`）。
   - **原版 `assets/font/noto_black_cn.otf`（`765,116` B，2,256 映射字形）实测缺字**：对 `grok_D_data` 精确缺 **227** 字（与 Grok 交付说明一字不差），对 `generated_data` 缺 **253** 字，对 `union_game` 缺 **401** 字；`noto_black_tw.otf` 缺 `687` / `724` / `965` 字。
3. **本机可用完整开源 CJK 粗体母库**：
   - 系统已预装 `/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc`（`20,050,760` B，CFF OpenType `OTTO`，与原版 `noto_black_*.otf` 结构同源）：
     - Index `[2]`: `NotoSansCJKsc-Bold`（65,535 字形，44,810 编码点）-> 对 `generated_data` **0 缺字**、对 `grok_D_data` **0 缺字**、对所有中文/全角标点 **0 缺字**（仅不含英文拉丁字符 `Š` 与文档符号 `☧`）。
     - Index `[3]`: `NotoSansCJKtc-Bold`（65,535 字形，44,810 编码点）-> 同样 **0 缺字**。
   - **Phase 3B 处理方案**：从 `NotoSansCJKsc-Bold` / `NotoSansCJKtc-Bold` 提取完整粗体 `.otf`（保留原版 `noto_black_cn.otf` 全部既有字形 + 全部 ANANKE 中文字符 + 常用简繁字集或直接全量提取单 `.otf`），同步核查所有 `font_resource.xml` 引用确保双体（常规/粗体）全量通过自动化字形覆盖脚本。

---

## 三、本地存档按钮与 SAF 桥梁摸底

1. **`layout.xml` 与 `menu104.c` 当前状态**：
   - 原版 `assets/layout.xml` 中 `btn_save_local`（位于 `form_main`）为宽条按钮（`190x62` 图标+`ui80_layout_001` 文字）。
   - `build/native_ananke_125/native/menu104.c` 的 `fit_footer121()` 已将 `btn_option` 与 `btn_save_local` 重挂到右下角 `gbox_menu_controls104`（紧挨设置齿轮右侧），统一设为 `96*ui × 97*ui` 同直径纯圆形无文字按钮（`icon=1` 隐藏子节点文字），现可无缝替换为 Grok `F_UI切图/图标/圆形功能钮/icon_gear_功能_140*.png` 与 `icon_scroll_读档_140*.png`。
2. **12.5 原包存档入口现状**：
   - 12.5 原包 `classes.dex..classes6.dex` 已占满到 **`classes6.dex`**（`com.easytech.ew6.diagnostics.ExitReport`），`classes5.dex` 为 `com.easytech.ew6.compat.SaveImport127`（仅用 `ACTION_OPEN_DOCUMENT` 调起选择器导入，触发 `EW6Activity` 上挂载的 headless `Fragment`）。
   - 原版 `libeuropean-war-6w.so` 中 `0x2542c8` 查找 `btn_save_local` 并跳转到 `0x16edae8` 扩展钩子；`saveguard2915.c` + `save150.S` 管理 `headquarter.sav` 与 `mcs1–6.sav` / `conquest<ID>.sav` 写入安全。
   - 旧工程参考 `SaveZip96.java` / `SaveBridge94.java` / `SaveTransfer119.java` 提供了完整的 ZIP 存档包结构、HQ 魔数校验（`0x45415359` `"YSAE"` / `0x31535743` `"CWS1"`）+ 版本 + MD5 校验、防回滚原子写入协议（`SaveTransfer119` prepare/apply/recover）。
3. **Phase 3C 最终规格落地架构（待规划确认）**：
   - 在 **不修改既有 `classes6.dex`** 的前提下新增 **`classes7.dex`** 承载 `AnankeSaveSafBridge`（供 JNI 调用 `ACTION_CREATE_DOCUMENT` / `ACTION_OPEN_DOCUMENT`，读写任意用户选定路径 `.zip`/`.json`）。
   - 游戏主菜单点击 `btn_save_local` 由 `menu104` / `saveguard2915` 拦截打开游戏内自绘 `panel_羊皮纸面板` 居中模态窗“本地存档”（零黑色系统 `AlertDialog`）：顶部读入摘要（时间戳、战役进度、资源、已拥有将领），底部「提取存档」「导入存档」双主按钮；导入前先弹游戏内「导入将覆盖当前存档，请先选择路径备份当前存档」（「选择路径备份并继续」走 SAF Backup -> SAF Import，「跳过备份直接导入」直接走 SAF Import），写入前完整校验格式与版本并支持失败自动回滚与刷新提示。
   - 同时增强 `ANANKE Installer` 以支持一键向已安装/未安装环境或 SAF 路径导出/导入独立全解锁测试档。

---

## 四、GitHub Releases 2 GiB 单文件上限与产物体积核查

| 产物 | 当前 / 预估体积 | GitHub Releases 单文件 2 GiB (`2,147,483,648` B) 上限 |
|---|---:|---|
| `vendor/stock/ttzl12.5_sign.apk.1` | `2,994,926,102` B (`2.789 GiB`) | 仅输入参照，不上传 |
| `ANANKE-1.0.0-alpha1-placeholder.apk` | `3,098,128,211` B (`2.885 GiB`) | **超出 2 GiB 上限（无法作为单个未分卷资产直传 GitHub Releases）** |
| `ANANKE-Installer-1.0.0-alpha1.apk`（当前 / 合入 Grok 资源后） | `148.3 MiB` -> 加入新 UI/主菜单图后约 `220–450 MiB`（视保留分辨率与压缩格式而定） | 可作为单包直传 GitHub Releases |
| `ANANKE-Full-Unlock-Test-Save-<ver>.zip` | `< 1 MiB` | 可作为单包直传 GitHub Releases |
| `ANANKE-Complete-Project-With-Keystore-<ver>.zip`（不含 `vendor/`/`build/` 缓存，含工程与密钥，`***REMOVED***` 加密） | 原始约 `35.4 MiB`（含精简工程资料约 `< 100 MiB`） | 可作为单包直传 GitHub Releases |
| `vendor/grok_v2/` 原始目录分项 | `C2_主菜单精修` `867 MiB`（含 ORA 与 MP4），`A_UI视觉规范` `331 MiB`，`F_UI切图` `21.3 MiB`，`E_品牌` `8.3 MiB` | 合入构建包仅取运行时所需 PNG/文本/数据（不把 `.ora` 与预览图打包进 APK） |

> **需规划决策**：因 GitHub Releases API 强制单文件 `< 2.00 GiB`，`ANANKE-Game-<ver>.apk`（~3.0 GB）与 `.apk.zip` 在物理上无法作为单个未分卷文件托管至 `github.com/NikoNong/ananke/releases`；需在进入构建发布前与用户明确确认托管策略（例如：直传 Installer + TestSave + Project 到 GitHub Releases，同时决定 `ANANKE-Game` 整包走外链/网盘镜像还是拆分/分卷托管）。
