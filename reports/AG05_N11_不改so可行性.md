# AG05 N11.2：主菜单循环视频「不修改 `libeuropean-war-6w.so`」8 步可行性逐项核查报告

## 1. 总结论与基线说明

- **总结论**：**不能**（在严格不修改 `libeuropean-war-6w.so` 的前提下，8 步中有 3 步——**第 1 步进出主菜单检测**、**第 4 步清屏 Alpha 污染与未分离 Alpha 混合公式**、**第 6 步未进战局时的最近剧本捕获**——无法仅靠 Java/DEX + XML + Lua 达成无穿帮闭环；按 N11.4 规定已停下不写 `.so` 钩子，并同步交付配套报告 `reports/AG05_N11_需要so钩子.md` 供 Lucian 拍板）。
- **核查基线**：`ttzl12.9_stock.apk`（SHA-256 `77310eaf1ad0aa94ada14bbf73760936c783b7577569b03ab73304e68b1dc7c6`）、`libeuropean-war-6w.so`（MD5 `4e44472909398fe43dc3e78858adcd5a`）。
- **包内证据文件**：
  - `reports/ag05_evidence/N11_2_menu_audio_gl_save_disasm.txt`（第 `1–629` 行）
  - `reports/ag05_evidence/129_classes_dex_easytech_dump.txt`（`EW6Activity`、`ecGLSurfaceView`、`ecNative`、`ecMusic` 反编译）
  - `reports/offline/AG05_N11_blend_mad_report.txt` 与 `reports/offline/AG05_N11_blend_compare.png`（第 4 步离线逐像素 MAD 模拟）
  - `reports/offline/AG05_N11_title_overlay_report.txt`、`reports/offline/AG05_N11_title_overlay_14sets_grid.png` 与 `AG05_N11_title_overlay_set01..14.png`（第 5 步 14 套标题占位离线合成）

---

## 2. 八步逐项证据与可行性结论

### 第 1 步：进出主菜单的判断（追踪 `begin.mp3` 链路与静音/界面切换边界）—— 结论：**不能**

1. **`begin.mp3` 完整原生→JNI→Java 调用链**（`reports/ag05_evidence/N11_2_menu_audio_gl_save_disasm.txt:4-265`）：
   - 主菜单初始化 `ew:0x00254308..0x00254320` 调用 `CApp::SetMusicFadeVolume(app, 100)` 与 `PlayMusicWrapper(app, "begin.mp3", 1)`（`ew:0x016e4000`，字符串 `"begin.mp3"` @ `0x006ebf68`）。
   - `0x016e4000..0x016e4168` 拼接 `"audio/begin.mp3"` 后调用 `CApp::PlayMusic`（`0x001df248`）→ `CSoundSystem::PlayMusic`（`ew:0x00242b68..0x00242d5c`）。
   - `CSoundSystem::PlayMusic` 先将请求曲目路径与当前正在播放路径 **`this->m_currentMusicPath`（`[x21 + 0x28]`）做字符串相等比较**（`ew:0x00242c0c..0x00242d30`）；**仅当曲目发生变化（`w24 == 0`）时**，才调用 `SimpleAudioEngine::preloadBackgroundMusic`（`0x003c56d8 -> 0x0030134c`）与 `playBackgroundMusic`（`0x003c56e4 -> 0x00301404`）进入 Java 层 `com.easytech.lib.ecNative` → `ecMusic`。
2. **玩家把音乐关掉（`MusicVol = 0`）时是否仍有 `begin.mp3` 事件？—— 实证：仍有！**
   - 反汇编 `0x016e4000`、`0x00242b68` 与音量设置 `ew:0x003c56f8..0x003c5718`（`N11_2_menu_audio_gl_save_disasm.txt:245-265`）证实：关闭音乐只是将 `MusicVol = 0`（原版 `global_data.xml` 第 45 行（包内摘录 `reports/ag09_evidence/N1_8_stock_lua_excerpts.txt:3-14`））除以 `100.0f` 后通过 JNI 调用 `ecNative.setBackgroundMusicVolume(0.0f)` 将 Java `MediaPlayer` 静音，**并不会拦截 `playBackgroundMusic("audio/begin.mp3", true)` 的 JNI 调用**。
3. **真正导致不改 `.so` 下 `begin.mp3` 判断失效的硬阻塞（无切歌的全屏子界面盲区）**：
   - 枚举 `0x016e4000` 在全 `.so` 的全部 13 处调用点发现：`"begin.mp3"` 仅 `form_main`（`0x00254320`）1 处；`"bgm.mp3"` 分布在 `form_battle`、`form_scenarioMap`（战役大地图）、`SceneConquest`（王国会战/酒馆/科技）、`form_multiplayer` 等 10 处。
   - 各路径下 Java 层能观察到的 `ecMusic` 事件序列：
     - **冷启动进入主菜单**：`preloadBackgroundMusic("audio/begin.mp3")` → `playBackgroundMusic("audio/begin.mp3", true)`（可观察）；
     - **进入战役/王国会战/战斗再返回主菜单**：离开时收到 `playBackgroundMusic("audio/bgm.mp3" | "battle*.mp3")`；返回主菜单时收到 `playBackgroundMusic("audio/begin.mp3")`（可观察）；
     - **切后台再恢复**：`EW6Activity.onPause` → `ecMusic.pauseBackgroundMusic()`；`onResume` → `ecMusic.resumeBackgroundMusic()`（可观察）；
     - **【致命盲区】从主菜单点击「元老院」（进入全屏 `Form:form_gallery`：含元老院、入侵、列传、挑战）、或打开全屏军团封面面板 `lg_panel` / `lc_cover_panel`、协议页 `form_agreement`、设置/存档弹窗 `form_option` 再返回主菜单**：**全程 `0` 次 `PlayMusic` / `StopMusic` 调用！** 离开 `form_main` 进入 `form_gallery` 时 Java 层收不到任何离开事件（若保持底层视频继续播放或透出将造成界面穿帮/功耗浪费），而从 `form_gallery` 返回 `form_main` 时，`CSoundSystem::PlayMusic` 在 `ew:0x00242d14..0x00242d30` 判定 `m_currentMusicPath == "audio/begin.mp3"` 直接早退，**Java 层同样收不到任何重入事件**。
   - 同时核查 `.so` 全部 JNI 类引用，引擎在 `CSceneManager` 切换 `Form` 时**不存在任何其他通知 Java 层的 JNI 回调**。因此不改 `.so` **不能**可靠判断进出主菜单。

---

### 第 2 步：半透明 GL 画面与底层视频层视图树（`ecGLSurfaceView`）—— 结论：**能（仅改 Java DEX）**

- **真机默认 `EGLConfig` 核查**（`reports/ag05_evidence/129_classes_dex_easytech_dump.txt:34155-34195`）：
  - 原版 `ecGLSurfaceView.init` 仅在 `if (isAndroidEmulator())` 分支调用 `setEGLConfigChooser(8, 8, 8, 8, 16, 0)`；**真机上未调用该方法**，Android `GLSurfaceView` 默认使用 `SimpleEGLConfigChooser(true)` = `RGB_888`（**`alphaSize = 0`，无 Alpha 通道**）且 `SurfaceHolder` 为 `PixelFormat.OPAQUE`。
- **不改 `.so` 的 Java 层改法**：
  - 在 `classes.dex` 的 `ecGLSurfaceView.init` 中去掉模拟器限制，统一调用 `setEGLConfigChooser(8, 8, 8, 8, 16, 0)` + `setZOrderMediaOverlay(true)` + `getHolder().setFormat(PixelFormat.TRANSLUCENT)`；
  - 在 `EW6Activity.Show_Game_View` 的根 `RelativeLayout` 最底层依次垫入：① 纯黑背景 `View`（`#FF000000`）；② 首帧静图 `ImageView`；③ 视频播放层（`SurfaceView` 默认 Z=-2 位于 MediaOverlay Z=-1 之下，或硬件加速 `TextureView`）；④ 最上层 `ecGLSurfaceView`。此步本身无需改 `.so`。

---

### 第 3 步：仅在主菜单隐藏 `img_background` / `tex_mainbg` —— 结论：**能（仅改 `layout.xml`）**

- 全量检索原版 `assets/layout.xml`（`reports/ag05_evidence/N15_1_layout_diff_report.txt:578-581`）证实：`texture="image/tex_mainbg.png"`（实载 `tex_mainbg.webp`）被 **`9` 个界面共 `44` 处 `<Image>` 共享引用**（含王国会战选国窗 `form_selectcountry` 9 处、军团 `form_dominationMap` 3 处、多人 29 处等）。
- **因此严禁把 `tex_mainbg.webp` 改成透明图**（否则选国窗等 8 个界面背景全黑）。
- **正确做法**：仅在 `assets/layout.xml` 的 `<Form id="form_main">` 内为 `<Image id="img_background" ...>` 增加属性 **`visible="false"`**（严禁删除该节点，因 `ew:0x00254178..0x0025420c` 未判空直接解引用 `img_background`），同时把 `<Animation id="anim_mainui" ...>` 设为 `visible="false" play="false"`。视频未就绪或失败时由 GL 下方的首帧静图 `ImageView` 兜底显示，全部不影响其他 8 个界面。

---

### 第 4 步：GL 清屏 Alpha 与混合公式逐像素差（MAD）离线验证 —— 结论：**不能**

1. **`glClearColor` 的 Alpha 地址证据与 `CGOverlay` 污染阻塞**：
   - 启动初始化 `CRenderSystem::Init`（`ew:0x0016d9bc..0x0016d9cc`，`reports/ag05_evidence/N11_2_menu_audio_gl_save_disasm.txt:271-278`）确实调用了一次 `glClearColor(0.0f, 0.0f, 0.0f, 0.0f)`（`fmov s0..s3, wzr; bl #0x160400`），而每帧开头 `CRenderSystem::BeginFrame`（`ew:0x0016e070`，`N11_2_menu_audio_gl_save_disasm.txt:289-295`）只调 `glClear(0x4000)` **不重设 `glClearColor`**。
   - **硬阻塞 4A**：12.9 新增的 `CGOverlay` 渲染钩子在 **`ew:0x017a0a54..0x017a0a64`** 与 **`ew:0x017a0b5c..0x017a0b6c`**（`N11_2_menu_audio_gl_save_disasm.txt:320-346`）显式执行 `fmov s3, #1.0; bl glClearColor` 将清屏色永久改写为 **`(0, 0, 0, 1.0f)` 不透明黑**，且全 `.so` 无任何位置将其恢复为 `alpha = 0.0f`！一旦触发过任何 CG 逻辑，此后每帧清屏都会把整个 GL 缓冲清成 `alpha = 1.0` 纯黑，全部遮死底层视频。
2. **`glBlendFunc` 参数地址证据与未分离 Alpha 导致的预乘合成偏亮误差**：
   - 全 `.so` 动态导入表**不含 `glBlendFuncSeparate`**。常规 UI 混合在 `ew:0x0016d9e0` 与 `CRenderSystem::SetBlendMode` `ew:0x0016e318`（`N11_2_menu_audio_gl_save_disasm.txt:280-283,297-318`）固定调用 **`glBlendFunc(0x0302, 0x0303)` = `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`**。
   - 在清屏 `(0,0,0,0)` 上绘制半透明 UI 像素 $(C_s, \alpha_s)$ 时，帧缓冲写入 $C_{fb} = \alpha_s C_s$、**$\alpha_{fb} = \alpha_s^2$**（而非 $\alpha_s$）；经 Android SurfaceFlinger 预乘公式 $C_{out} = C_{fb} + (1 - \alpha_{fb})C_{video}$ 叠到底层视频帧后，产生亮度泄漏误差 $\Delta C = \alpha_s(1 - \alpha_s)C_{video}$（在 $\alpha_s = 0.5$ 时背景视频多透出 $+25\%$，多层半透明叠加时误差达 $+38.4\%$）。
   - **离线渲染与逐像素平均绝对差（MAD）实测**（完整数据见 `reports/offline/AG05_N11_blend_mad_report.txt:3-32`，并排对比图见 `reports/offline/AG05_N11_blend_compare.png`）：
     - 对全部 14 套 `16:9`（`1332×750` 逻辑画布）主菜单首帧合成实测：**半透明 UI 区域 14 套平均 `MAD = 19.622 / 255`**，其中 `alpha = 0.50` 半透明暗底按钮区 **14 套平均 `MAD = 37.994 / 255`**（明亮背景如第 02 套 `archaic` 达 **`57.360 / 255`**、第 10 套 `early_medieval` 达 **`53.960 / 255`**，单像素最大偏差 **`94.33 / 255`**），暗金半透明按钮底板明显发白泛灰、Logo 边缘阴影消失并出现亮边。
   - **Java 侧能否缓解？—— 不能**：误差发生在 OpenGL 帧缓冲内部逐像素写入的 $\alpha_{fb} = \alpha_s^2$ 上，Java 层无论在 `GLSurfaceView` 下方叠加全局暗色遮罩（会连无 UI 的纯净视频画面一起压暗）还是调整 View `alpha`，都无法修正 GL 帧缓冲内局部半透明控件与抗锯齿文字边缘的 Alpha 平方衰减。必须通过 `.so`（或 native GL 拦截）将常规混合改为 `glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA)` 并恢复 `glClearColor(0,0,0,0)`，属于 **N11.4 须先报告的情形**。

---

### 第 5 步：标题 `img_title`（`763×351`，`scale=1.0`）在 14 套首帧上的占位与主体重叠核查 —— 结论：**已完成 14 套离线合成报告**

- 在 `16:9` 逻辑画布（`1332×750`）下，`img_title` 位于 `(40, 18)`，可见区 `(46,24)–(666,261)` 落在屏幕像素 **`(86, 42)–(706, 279)`**（占屏宽 `6.5%–53.0%`、屏高 `5.6%–37.2%`，较原 V4 `40%×33%` 向右多探出 `13.0%` 屏宽、向下多探出 `4.2%` 屏高）。
- **14 套首帧离线叠图逐套检查结果**（单图 `reports/offline/AG05_N11_title_overlay_set01..14.png`、总览图 `reports/offline/AG05_N11_title_overlay_14sets_grid.png`、边缘能量表 `reports/offline/AG05_N11_title_overlay_report.txt:3-20`）：
  - **14 套全部 0 人脸/前景主角躯干遮挡**（所有前景人物头顶均位于 `y >= 38%` 以下）；
  - **全部落在天空/烟云留白区（9 套无建筑主体重叠）**：`Set 01 (epic)`（仅底线轻触矛尖与远城左檐）、`Set 04 (hellenistic)`（仅轻触旗尖，灯塔无遮挡）、`Set 06 (empire)`、`Set 08 (late_roman)`（仅轻触旗顶徽记）、`Set 10 (early_medieval)`、`Set 11 (high_medieval)`、`Set 12 (late_medieval)`、`Set 13 (early_modern)`、`Set 14 (heroes)`（仅轻触两面高旗顶端）；
  - **在超出 V4 的右下角区域（`x: 40%–53%, y: 27%–37%`）擦到远景建筑屋顶/山脊线的有 5 套**：`Set 02 (archaic)`（压到远景卫城神庙屋顶）、`Set 03 (classical)`（右下角擦到帕特农神庙左上山花与猫头鹰旗顶）、`Set 05 (republic)`（右下角轻擦神庙左檐）、`Set 07 (crisis)`（底部分割线压在夜景要塞上城垛线）、`Set 09 (late_antiquity)`（压在远景山城宫殿天际线上）。按工单规定仅如实报告重叠情况，不自行改图或改 `scale`。

---

### 第 6 步：「最近玩的剧本」能否不改 `.so` 在 Java 层拿到 —— 结论：**进入战局后能（靠 Lua `io.open` 写出）；仅在选关界面浏览未开战时不能**

1. **原版现成文件与 `SharedPreferences` 排查**：
   - `SharedPreferences`：仅存 `FormatFa/HasShow` 与广告 SDK 标记，**不存储剧本/章节 ID**；
   - `other.sav`（`global_data.xml`，见 `reports/ag05_evidence/N11_2_menu_audio_gl_save_disasm.txt:610-629`）：仅持久化 10 个带 `save="true"` 的设置项（`Language`、`MusicVol` 等）；**`BattleMode`、`BattleIdent`、`BattleAge` 均无 `save="true"`，不写入 `other.sav`**；
   - `conquest<ID>.sav` / `campaign.sav`（`ew:0x00196490`，`N11_2_menu_audio_gl_save_disasm.txt:348-440`）：王国会战存档可按 `conquest<ID>.sav` 修改时间识别，但**全部普通战役关卡共用单一文件名 `campaign.sav` 且通关/放弃即被 `DeleteBattleSave`（`0x001969bc`）删除**，原版磁盘文件无法区分刚通关的是哪一章。
2. **Lua 层写出能力实证（两套 Lua 5.3 VM 均已开启标准 `io` 库！）**：
   - 反汇编 `ew:0x0039e578` 与 `gb:0x000fa208`（`N11_2_menu_audio_gl_save_disasm.txt:442-534`）以及原版 原版 `ew6_state.lua` 第 43–69 行（包内摘录 `reports/ag09_evidence/N1_8_stock_lua_excerpts.txt:16-43`） 证实：**`libgreenbox.so` 的 Lua 环境原生已加载 `luaopen_io`（`io.open` 可直接读写 `/data/user/0/<pkg>/files/`）**，且可通过 `Lua_GetGameGlobalFlag("BattleMode")` 与 `Lua_GetGameGlobalFlag("BattleIdent")` 拿到当前进入战斗的剧本或关卡 ID！
   - **边界**：不改 `.so`、仅在 `gs_greenbox.lua`（`-- ANANKE88 BEGIN/END`）加 10 行代码，即可在**每次实际进入任何战役关卡或王国会战战局时**将对应 `era_key` / 剧本 ID 写入应用私有目录 `files/ananke_last_era.txt` 供 Java 读取；但若玩家只点进王国会战/战役列表浏览而未开局进入战场，则不触发战斗 Lua，无法更新记录。

---

### 第 7 步：视频打包方式、`runtime.gidx` 登记、4 GiB 上限与低端机内存/CPU 核算 —— 结论：**能（走工单 02 封装管线）**

1. **APK 打包与 `runtime.gidx` 校验规则**（`libew6guard.so:0x00009240..0x00009360`，`reports/ag05_evidence/N11_2_menu_audio_gl_save_disasm.txt:536-608`）：
   - 14 个 `.mp4` 放入 `assets/ananke_menu/set01..14_<era>_loop.mp4`，ZIP 压缩方式必须设为 **`STORED`（`compress_type = 0` 未压缩）**，以支持 `AssetManager.openFd()` 返回 `AssetFileDescriptor` 零拷贝硬解；
   - `EW6GuardLoadIndex` 会扫描 APK 中除 `META-INF/*` 与 `runtime.gidx` 以外的**每一个 ZIP 条目**：新增 `.mp4` 与兜底静图必须以 **`flag = 2`**（未加密 `assets/*` + `BLAKE2b-256`）写入 `runtime.gidx`；修改后的 `assets/layout.xml` 与 `gs_greenbox.lua` 以 **`flag = 3`**（`EW6GRD1` 加密）写入 `runtime.gidx`；修改后的 `classes.dex`（及新 `classesN.dex`）必须以 **`flag = 4`**（启动立即全量校验 `BLAKE2b-256`）写入并重签 `runtime.gidx`。
2. **体积与 ZIP32 `4 GiB` 上限关系**：
   - 原版 12.9 APK 为 `2,662,805,461` B（`2,539.45 MiB`），距 ZIP32 硬上限 `4,294,967,295` B（`4,096.00 MiB`）余量 **`1,556.55 MiB`**；14 个 `1280×720` 视频（`<= 70 MiB`）仅占剩余空间的 **`4.5%`**。
3. **低端机解码内存定量核算（有明确计算依据）**：
   - `1280 × 720` 8-bit `YUV420`（`NV12`/`YV12`，每像素 `1.5` 字节）单帧未对齐大小 = `1280 × 720 × 1.5 = 1,382,400` 字节（`1.318 MiB`）；按硬件 `gralloc` 64 字节步长 / 736 行宏块对齐后单帧 = `1280 × 736 × 1.5 = 1,413,120` 字节（`1.348 MiB`）。
   - 单路活跃 H.264 Main L3.1 硬解器占用 `3` 个 `BufferQueue` 显示缓冲 + `3..5` 个参考帧/输出缓冲 = **`6..8` 帧 × `1.348 MiB` = `8.09..10.78 MiB` 图形缓冲**，外加码流输入环与编解码器状态约 `4..6 MiB`，单路播放期合计约 **`12..17 MiB` RAM**（离开主菜单立即 `release()` 归零）。至于低端机真机硬解/软解实际 CPU 占用率与发热功耗，离线无法模拟，按 N0.B 标记为 **`待手机测`**。

---

### 第 8 步：涉及的 Java 类与配置文件改动点清单

| 文件 / 类 | 角色与改动点 | 不改 `.so` 是否可行 |
|---|---|---|
| `classes.dex` → `com.easytech.android.ew6w.EW6Activity` | `Show_Game_View` 在根 `RelativeLayout` 底层插入黑底 `View` + 首帧静图 `ImageView` + 视频控制器，挂载 `onPause` / `onResume` / `onDestroy` 生命周期 | 可行 |
| `classes.dex` → `com.easytech.android.ew6w.ecGLSurfaceView` | `init` 无条件开启 `setEGLConfigChooser(8,8,8,8,16,0)`、`PixelFormat.TRANSLUCENT`、`setZOrderMediaOverlay(true)` | 可行 |
| `AndroidManifest.xml` | 原版第 72 行已开启 `android:hardwareAccelerated="true"`，**无需改动 Manifest** | 无需改动 |
| `assets/layout.xml`（`Form:form_main`） | `img_background` 设 `visible="false"`（保留节点防空指针崩溃），`anim_mainui` 设 `visible="false" play="false"` | 可行 |
| `assets/lua/gs_greenbox.lua` | 进战局时用 `io.open` 将当前 `BattleMode`/`BattleIdent` 写入 `files/ananke_last_era.txt` | 仅覆盖进战局；未进战局浏览不覆盖 |
| **`libeuropean-war-6w.so`（阻塞项）** | ① `form_main` 进出通知（解决 `form_gallery` 等不切歌界面盲区）；② `BeginFrame` 恢复 `glClearColor(0,0,0,0)` + 主菜单 UI 分离 Alpha 混合 `glBlendFuncSeparate`（消除 MAD `38/255` 泛白泄漏） | **不改 `.so` 做不到 → 已按 N11.4 产出 `reports/AG05_N11_需要so钩子.md` 等候审批** |

---

## 3. 补充工单 10 `N0.5` 全量 Xref 原样输出、覆盖计数与 3 条不改 `.so` 替代路径失败四段式证据

- **结论位置**：`reports/AG05_N11_不改so可行性.md:5-11` 及 `reports/AG05_N11_需要so钩子.md:3-15`（按补充工单 10 `N1.7`，本单仅交重做后的审批单，不向 `.so` 写入该钩子）。
- **覆盖计数（`N0.5.2`）**：`libeuropean-war-6w.so` 可执行 `PT_LOAD` 段总数 `187`、已核 `187`、未核 `0`；时代主菜单首帧标题叠图套数总数 `14`、已核 `14`、未核 `0`；`PlayMusicWrapper`（`0x016e4000`）代码调用点总数 `13`、已核 `13`、未核 `0`；`glClearColor@PLT`（`0x00160400`）调用点总数 `3`、已核 `3`、未核 `0`；`glBlendFunc@PLT`（`0x0015ae20`）调用点总数 `9`、已核 `9`、未核 `0`。
- **相关函数全部 Xref 工具原样输出**：`python3 tools/generate_ag10_n05_xrefs.py` → `reports/ag10_evidence/N0_5_xrefs_and_alt_paths.txt:44-260`（完整列出 `0x016e4000` 的 `13` 处代码调用 + `177` 处指针表槽位、`0x00242b68` 的 `1` 处调用、`0x00160400` 的 `3` 处调用、`0x0015ae20` 的 `9` 处调用及 `CSceneMain::OnEnter` `0x00254104` 的 `2` 处虚表槽位）。
- **3 条不改 `.so` 替代路径各自失败的四段式证据**（完整片段见 `reports/ag10_evidence/N0_5_xrefs_and_alt_paths.txt:506-545`）：
  1. **替代路径 1：在 Java 层挂钩 `ecMusic.playBackgroundMusic("audio/begin.mp3")` 推断主菜单进出**
     - 失败原因：从主菜单进入全屏 `form_gallery`（元老院/入侵/列传/挑战）时 `0x016e4000` 全部 `13` 处调用点均不执行；从 `form_gallery` 返回 `form_main` 时，`CSoundSystem::PlayMusic` 在 `0x00242d14..0x00242d30` 因 `m_currentMusicPath` 已等于 `"audio/begin.mp3"`（`w24 == 1`）直接早退，Java 层收不到任何进入或离开回调：
     - `ew vaddr 0x00242d14 | file_off 0x00242d14 | raw_le f8030032 | mov w24, #1`
     - `ew vaddr 0x00242d30 | file_off 0x00242d30 | raw_le f8f80736 | tbz w24, #0, #0x242c4c`
  2. **替代路径 2：依赖启动时 `CRenderSystem::Init` 调过一次 `glClearColor(0,0,0,0)` 让 GL 帧缓冲维持透明底**
     - 失败原因：`CGOverlay` 在 `0x017a0a60..0x017a0a64`（及 `0x017a0b68..0x017a0b6c`）调用 `glClearColor(0, 0, 0, 1.0f)` 把全局清屏 Alpha 改写为不透明 `1.0f`，而每帧 `CRenderSystem::BeginFrame`（`0x0016e070..0x0016e084`）只调 `glClear(0x4000)` 不重置 `glClearColor`，触发后永久遮死底层视频：
     - `ew vaddr 0x017a0a60 | file_off 0x016c0a60 | raw_le 03102e1e | fmov s3, #1.00000000`
     - `ew vaddr 0x017a0a64 | file_off 0x016c0a64 | raw_le 67fea697 | bl #0x160400`
     - `ew vaddr 0x0016e07c | file_off 0x0016e07c | raw_le e0031232 | mov w0, #0x4000`
  3. **替代路径 3：在 Java 视图层叠加全局遮罩或改 `GLSurfaceView` 透明度补偿半透明 UI 泛白**
     - 失败原因：`CRenderSystem::SetBlendMode` 在 `0x0016e314..0x0016e31c` 调用未分离 Alpha 的 `glBlendFunc(0x302, 0x303)`，导致 GL 帧缓冲内半透明控件像素 Alpha 按 $\alpha_s^2$ 非线性衰减（14 套按钮区实测平均 `MAD = 37.994 / 255`），Java 整层线性系数无法局部消除：
     - `ew vaddr 0x0016e314 | file_off 0x0016e314 | raw_le 40608052 | mov w0, #0x302`
     - `ew vaddr 0x0016e318 | file_off 0x0016e318 | raw_le 61608052 | mov w1, #0x303`
     - `ew vaddr 0x0016e31c | file_off 0x0016e31c | raw_le c1b2ff17 | b #0x15ae20`
