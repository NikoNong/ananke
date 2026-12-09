# ANANKE Antigravity 工单 04 — N1 只读核查报告（Phase 0）

- **工单依据**：`ANANKE_Antigravity_工单_04.md`（美术接入单，Phase 0 只读核查，严格遵守「Lucian 回复『可以动手』前不修改任何工程文件」铁律）
- **核查基线**：
  - `vendor/engine_baseline_12.9/MD5SUMS.txt`：51/51 项全部 `OK`（`md5sum -c MD5SUMS.txt`，0 项不一致）
  - 原版 12.9 APK：`vendor/stock/ttzl12.9_stock.apk`（`2,662,805,461` 字节 = `2,539.45 MiB`，含 `21,820` 个 `assets/*` 文件、`runtime.gidx` 索引 `22,407` 条）
  - 核心二进制：`vendor/engine_baseline_12.9/so/libeuropean-war-6w.so`（`36,404,778` 字节，含 `308` 个 `PT_LOAD` 段）、`vendor/engine_baseline_12.9/so/libgreenbox.so`（`9,257,680` 字节）、`lib/arm64-v8a/libew6guard.so`（未 strip，含完整符号）、`classes.dex`、`classes4.dex`
  - 参照文档：`ANANKE_Gemini_美术工单_01.md`、`ANANKE_美术参考包_01.zip`（`lists/*.csv`、`towns/00_尺寸与锚点.txt`）
- **只读证据归档目录**：`reports/ag04_evidence/`（共 29 个反汇编、XML/DEX 导出与度量文件，文内逐项引用文件名与地址/行号）

---

## 一、主菜单循环视频（N1.1–N1.5）

### 1. 程序能不能让主菜单播放循环视频

#### (1) 原版 12.9 视频播放能力全量核查
1. **APK 资产扫描**：`vendor/stock/ttzl12.9_stock.apk` 全部 `21,820` 个 `assets/*` 中，`.mp4` / `.webm` / `.mov` / `.3gp` / `.mkv` 文件数为 **0**。
2. **原生层（`libeuropean-war-6w.so` / `libgreenbox.so`）**：全文件扫描字符串与动态符号表（`reports/ag04_evidence/129_ew_sections.txt`、`129_ew_allseg_xrefs.txt`），对 `MediaPlayer`、`AMediaCodec`、`VideoView`、`.mp4`、`.webm` 均为 **0 命中**。导出 JNI 符号中带 `Video` 字样的仅 `Java_com_easytech_android_ew6w_ecNativeLib_nativeRewardedVideo*`（`0x169d28`–`0x169d60`），均为第三方激励视频广告回调，与游戏画面渲染无关。
3. **Java 层（`classes.dex`–`classes4.dex`）**：
   - 游戏主类 `com.easytech.android.ew6w.EW6Activity`、`ecGLSurfaceView`、`ecRenderer`、`ecRender`（完整反编译见 `reports/ag04_evidence/129_classes_easytech_view.txt`）中 **无任何** `MediaPlayer`、`VideoView`、`TextureView`、`ExoPlayer` 调用。`ecGLSurfaceView.init`（`classes.dex` 字节码 `0x5f48f0`–`0x5f4956`）仅初始化 OpenGL ES 3/2 渲染器 `ecRenderer`；仅在模拟器分支（`isAndroidEmulator()`）调用 `setEGLConfigChooser(8,8,8,8,16,0)`，真机走默认不透明 RGB Surface，且未调用 `setZOrderOnTop(true)` 或 `getHolder().setFormat(PixelFormat.TRANSLUCENT)`。
   - `classes2.dex`、`classes3.dex` 内的 `MediaPlayer`/`VideoView` 全部归属第三方广告/社交 SDK（TradPlus、Facebook Audience Network、Google Ads、Twitter SDK），非游戏本体能力。
   - 12.9 新增的 **`com.ew6cg.CGOverlay`**（`classes4.dex`，完整反编译见 `reports/ag04_evidence/129_classes4_dexdump.txt`；原生调用点 `ew:0x17a1344` 引用 `com/ew6cg/CGOverlay` @ `0x17a1a7e`）是**全屏 HTML5 `WebView` 剧情 CG 播放器**（加载 `file:///android_asset/cg/runtime.html` 与 `cg/project.cgproj`），其媒体白名单硬编码在 `ProjectReader`（`classes4.dex` `0x00b39e` 与 `0x00b718`）：
     `"(?:media|inline)/[a-f0-9]{64}\\.(?:png|jpe?g|webp|gif|svg|mp3|ogg|wav|m4a)"` —— **明确不含 `.mp4`/`.webm` 视频格式**，且它是覆盖在游戏画面之上的全屏剧情遮罩，不是主菜单背景控件。
4. **`layout.xml` 控件**：全量检索 `reports/ag04_evidence/129_layout.xml`（6,006,798 B）与 `reports/ag04_evidence/129_form_main.xml`（632 行），引擎 UI 仅支持 `<Image>`、`<Animation>`（BILE 24fps 骨骼动画）、`<Button>`、`<Label>`、`<GroupBox>`、`<VGroup>`、`<HGroup>` 等控件，**没有任何视频控件**。

**原版能力结论**：**原版 12.9 游戏本体没有任何视频播放能力，原版从未播放过片头或剧情视频。**

#### (2) 三条可行接入路线对比

| 路线 | 技术方案 | 需改动文件 | 是否改 `.so` | 是否改 Java / Manifest | 不改 `.so` 能否做到 | 对 Gemini 视频规格（H.264 Main L3.1, 1280×720, 30fps, 无音轨, ≤4Mbps, ≤6MB）的适用性 |
|---|---|---|---|---|---|---|
| **路线 A（推荐）：Java 层底层视频层 + `GLSurfaceView` 透明穿透** | 在 `EW6Activity` 根布局 `res/layout/activity_ew6.xml`（`RelativeLayout`）中，于 `ecGLSurfaceView` **之下**放置一个 `TextureView`（或底层 `SurfaceView`）由原生 `MediaPlayer`（硬解 H.264）播放 `assets/ananke_menu/set<NN>_<era>_loop.mp4`；修改 `ecGLSurfaceView.init` 固定启用 `EGL(8,8,8,8,16,0)` + `setZOrderMediaOverlay(true)` + `PixelFormat.TRANSLUCENT`；进入 `form_main` 时通过 JNI 通知 Java 启动对应视频并令 `img_background`/`anim_mainui` 隐藏、首帧清屏 alpha=0；离开 `form_main` 时通知 Java 停止并释放 `MediaPlayer`（回到不透明渲染）。 | `classes.dex`（`EW6Activity`、`ecGLSurfaceView`、`ecRenderer`）+ 新增轻量 Java 播放类；`libeuropean-war-6w.so`（仅在 `form_main` 进/出与主菜单 `glClearColor(0,0,0,0)` 处加小型 JNI 钩子）；`layout.xml`（可选兜底图）；**无需改 `AndroidManifest.xml`**（硬件加速 `android:hardwareAccelerated="true"` 在 Manifest line 72 已开启） | **需要**（极小补丁：通知主菜单进出 + 主菜单清屏 alpha=0 + 隐藏 `img_background`） | **需要改 Java（DEX）**，不需改 Manifest | **不能**（不改 `.so` 时游戏每帧 `glClearColor` 与不透明 `img_background` 会完全遮死底层视频，且 Java 层无法得知当前是否停留在 `form_main`） | **100% 原样适用，无需调规格**。Android 5.0+（本包 `minSdk=21`）原生 `MediaPlayer` 硬解器对 H.264 Main L3.1 / `yuv420p` / `1280×720` / `30fps` / `+faststart` / 无音轨兼容性极佳。唯一注意：`assets/` 中 `.mp4` 打包进 APK 时必须采用 **ZIP `STORED`（不压缩）**，以便 `AssetFileDescriptor` 直接零拷贝供 `MediaPlayer.setDataSource(fd, offset, length)` 使用，且需写入 `runtime.gidx`（`flags=2` 未加密校验）。 |
| **路线 B：GL `SurfaceTexture` 外部纹理流直渲进 OpenGL** | 在 Java 创建 `SurfaceTexture` 绑定到 GL 线程创建的 `GL_TEXTURE_EXTERNAL_OES`（或 FBO 拷贝到普通 `GL_TEXTURE_2D`），由 `MediaPlayer` 解码输出到该 `Surface`，`libeuropean-war-6w.so` 在 `form_main` 渲染 `img_background` 时用 `samplerExternalOES` 着色器直接画出视频帧。 | `classes.dex`（Java `MediaPlayer` + `SurfaceTexture`）+ `libeuropean-war-6w.so`（EGL 线程同步、`updateTexImage()`、新增 OES 着色器或 FBO 拷贝、替换 `img_background` 纹理） | **需要（中等复杂度）** | **需要改 Java（DEX）**，不需改 Manifest | **不能** | **100% 适用，无需调规格**；优点是无需改 `GLSurfaceView` 透明通道、无双 Surface 合成黑边/Z 序抖动，且能精确复用 `form_main` 内部裁剪矩阵；缺点是改动 `.so` GL 状态机风险高于路线 A。 |
| **路线 C（无视频降级替代）：纯资产 BILE / WebP 序列帧动画** | 不播放 MP4，将视频抽帧为低帧率序列图集或 BILE 动画（类似原版 `anim_mainui.bin` + `anim_mainui.webp`），或把 14 套静图做轻度多层微动。 | 仅改 `assets/`（图集 + BILE `.bin`）+ 若要按时代切换 14 套仍需在 `.so` 增加主菜单切换钩子（原版 12.9 `form_main` 写死单一 `tex_mainbg` + `anim_mainui`） | **单套不改；14 套切换仍需改 `.so`** | **不需改 Java / Manifest** | **仅单套静态/简单序列帧可不改 `.so`；但 14 套×10 秒 30fps 全屏序列帧体积与显存爆炸（300 帧×1280×720×4B ≈ 1.05 GB/套未压缩显存），工程不可行** | **不适用 Gemini MP4 规格**：300 帧 720p 序列帧无法塞入纹理显存，只能降格为 ≤15 帧低分辨率局部动画或静图（与 A1 要求「整段 10 秒无缝循环视频」冲突，**禁止擅自降级**）。 |

**结论：不能（不改 so/Java 下不能；允许小幅修改 Java 与 `libeuropean-war-6w.so` 时，路线 A 或路线 B 均能完整播放 Gemini 的 H.264 循环视频）。**
理由：原版 12.9 的 `libeuropean-war-6w.so`、`classes.dex`、`classes4.dex`（`CGOverlay` 仅限静态图/音频的 WebView）与 `layout.xml` 均无视频播放功能，不改 `.so` 与 Java 无法解码或透出主菜单视频；若获批改 Java + 轻量 `.so` 钩子，路线 A/B 可 100% 兼容 Gemini 现行 MP4 规格。

---

### 2. 播放生命周期、回退机制与低端机性能估算（若采用路线 A / B）

1. **循环与静音**：
   - `MediaPlayer.setLooping(true)` + `setVolume(0f, 0f)`；鉴于部分 Android 厂商机型的 `MediaPlayer.setLooping(true)` 在片尾回绕首帧时可能出现 1–2 帧微顿，若真机实测发现回绕停顿，可在路线 A/B 中用双 `MediaPlayer`（`setNextMediaPlayer`）或 `MediaCodec` 零间隙循环优化。
2. **暂停与恢复（切后台、来电、锁屏）**：
   - 在 `EW6Activity.onPause()`（`classes.dex` `129_classes_easytech_view.txt`）记录播放位点并调用 `mediaPlayer.pause()`；在 `EW6Activity.onResume()` 若当前场景仍为 `form_main` 且 Surface 就绪则 `mediaPlayer.start()`；若 Surface 被销毁重建（`onSurfaceTextureAvailable` / `surfaceCreated`），重建播放器并恢复播放；来电音频焦点变化不影响无音轨静音视频（同时不请求音频焦点 `AUDIOFOCUS_NONE`，绝不打断游戏 BGM `begin.mp3`）。
3. **主菜单进出时的启动与释放**：
   - 进入 `form_main`（钩住 `0x254148` 附近 `form_main` 初始化与重入回调）→ 选定 `set<NN>_<era>_loop.mp4` → 先显示对应首帧静图 `set<NN>_<era>_still.webp` 兜底 → 异步 `prepareAsync()` 就绪且 `MEDIA_INFO_VIDEO_RENDERING_START` 首帧渲染完成回调触发后再隐藏 `img_background`（避免黑屏闪烁），并输出 `ANANKE04` 日志。
   - 离开 `form_main`（进入战役/王国会战/军团/读取等任意子场景）→ 立即 `stop()` + `reset()` + `release()` 释放硬解器实例与图形缓冲，避免占用游戏内显存与解码器通道；日志记录释放结果。
4. **播放失败回退到首帧静图**：
   - 任一环节触发失败（`MP4` 文件缺失、`AssetFileDescriptor` 不可读、`onError`、`prepare` 超时 >1500 ms、或用户/配置关闭动态菜单开关）→ 立刻释放播放器、保持 `img_background` 可见并绑定 `set<NN>_<era>_still.webp`，并写入统一前缀日志 `ANANKE04 menu_video fallback asset=... reason=...`。
5. **低端机内存与 CPU 影响估算**（离线工程估算，真机实测留待 Phase 1 手机验证）：
   - **硬件解码（1280×720 30fps H.264 Main L3.1）**：现代及中低端 ARM64 Android（含 Snapdragon 4xx/6xx、Helio G 序列、Kirin 710+）均具备独立硬件视频解码模块（VPU），CPU 占用通常仅 **2%–5%**；YUV/RGBA 双缓冲帧内存（1280×720×1.5B × 4–6 帧解码缓冲 + 1280×720×4B 合成缓冲）约 **10–18 MiB RAM**。
   - **退化风险**：仅当设备无可用硬解实例回落软解时 CPU 才会显著上升（约 25%–40%），且离开主菜单即彻底释放，不影响战斗帧率；通过配置文件开关（如 `ananke_menu_video=0/1`）提供一键回退首帧静图。

**结论：能（前提为第 1 条获批走路线 A/B，且离线无法替代真机评估低端机硬解功耗，须在 Phase 1 交 Lucian 手机实测验证）。**
理由：Android 原生 `MediaPlayer` 配合 `EW6Activity.onPause/onResume` 与 `MEDIA_INFO_VIDEO_RENDERING_START` 回调可完整闭环静音循环、前后台恢复、零黑屏首帧静图回退与离场彻底释放，硬件解码内存开销约 10–18 MiB。

---

### 3. 主菜单现状、逻辑画布、拉伸/裁切规则与 Gemini 安全区校准（关键校准发现）

#### (1) `form_main` 现有资源与控件（`reports/ag04_evidence/129_form_main.xml` L1–L60）
- **背景图**：`<Image id="img_background" margin="0" halign="center" drawmode="stretch" texture="image/tex_mainbg.png">`（APK 实存 `assets/image/tex_mainbg.webp`，`2048×2048` RGBA，未加密）。
- **叠加动画**：`<Animation id="anim_mainui" margin="0" halign="center" valign="center" res="anim_mainui" animvec="anim_mainui" play="true" loop="true" />`（APK 实存 `assets/anim_mainui.bin` 258,491 B + `assets/anim_mainui.webp` `1400×800` RGBA + `assets/anim_mainui.xml` 1,995 B 加密）。
- **右侧按钮列**：`<VGroup id="gbox_modes" width="370" height="470" halign="right" valign="bottom" gap="10" margin="0,0,0,34" unsafemargin="0,0,0,1">`，包含 6 个 `370×70` 按钮（战役 `btn_campaign`、王国会战 `btn_conquest`、多人 `btn_multiplayer`、编年史/历史 `btn_history`、军团 `btn_domination`、元老院 `btn_gallery`）。
- **左上主标志**：`<Image unsafemargin="1,0,0,0" id="img_title" margin="40,18" />`（无 `@2x` 文件，经 `0x176d20`–`0x176da0` 与 `0x171490` 核实以 **`scale = 1.0`** 按原像素 **`763×351` 逻辑像素** 绘制；在 `4:3` PAD 设备上 `0x25439c`–`0x2543c0` 将位置改为 `(60, 48)`，`d0` 常量见 `ew:0x6ebe58`）。
- **左下功能区**：`<HGroup id="bottom_box" margin="34,0,0,34" unsafemargin="1,0,0,1" halign="left" valign="bottom" height="74" gap="30">` + `<Button id="btn_save_local" width="190" height="62" margin="34,0,0,118" halign="left" valign="bottom">`（左下宽约 190–400 逻辑像素、高 180 逻辑像素）。
- **12.9 `seg303` 补丁核查**：`ew:0x7f70000`–`0x7f7206c`（`reports/ag04_evidence/129_main_menu_disasm.txt`）仅实现「军团立绘纯享预览（`LegionCoverSettings.json`）」，在预览时批量隐藏 `img_background`/`gbox_modes`/`img_title`/`bottom_box`/`btn_save_local`，**并非主菜单多套背景切换器**。

#### (2) 逻辑画布尺寸公式（`ew:0x16a52c`–`0x16a608` & `0x1dcb8c`–`0x1dcce4`，`reports/ag04_evidence/129_screen_init_disasm.txt`）
引擎根据物理分辨率 `(physW, physH)` 与挖孔屏标记 `hasCutout` 选择设备档位：
- `DEVICE_PHONE`（无挖孔且 `physW/physH >= 1.5`）：`baseH = 375`（`ew:0x6e9e0c`），`s0 = 0.5` → **`logicalH = 750`**，`logicalW = int((375 * physW / physH) / 0.5)`。
- `DEVICE_PHONE_X`（有挖孔）：`baseH = 390`（`ew:0x6e9e14`），`s0 = 0.5` → **`logicalH = 780`**，`logicalW = int((390 * physW / physH) / 0.5)`。
- `DEVICE_PAD`（无挖孔且 `physW/physH < 1.5`，如 `4:3`）：`baseH = 900`（`ew:0x6e9e1c`），`s0 = 1.0` → **`logicalH = 900`**，`logicalW = int(900 * physW / physH)`。

#### (3) 原版 `form_main` 背景拉伸/裁切公式（`ew:0x2541a4`–`0x2542a0`，`reports/ag04_evidence/129_main_menu_disasm.txt`）
- 原版硬编码基准画幅比为 **`1477 : 1000 = 1.477`**（`s10 = 1477.0` @ `0x6ebe48`，`s1 = 1000.0` @ `0x6e6b60`，**并非 16:9**！）：
  - 当屏幕比例 `>= 1.477`（包括 **16:9 与 20:9**）：`bgW = logicalW`，`bgH = logicalW * 1000 / 1477`（高度超出屏幕）；纵向上移偏移量为 **`y_off = -(bgH - logicalH) * 0.30 * (1 + 0.125) = -(bgH - logicalH) * 0.3375`**（`0.30` @ `0x6ea53c`，`0.125` @ `0x254248`）——**即非对称裁切：顶部裁掉溢出量的 33.75%，底部裁掉 66.25%，不是居中裁切！**
  - 当屏幕比例 `< 1.477`（即 **4:3**）：`bgH = logicalH`，`bgW = logicalH * 1.477`；水平偏移 `x_off = -(bgW - logicalW) * 0.5`（水平居中裁左右）。
- **重要区分**：若走路线 A/B 播放 Gemini 的 `16:9`（`1280×720`）视频，我们可在视频层直接采用**标准 16:9 居中铺满裁切（`center-crop / cover`）**，从而避免 1477:1000 导致的 16:9 屏幕被白白裁掉上下 16.9% 以及 20:9 的非对称上下裁切。

#### (4) 三种屏幕实测几何表与 Gemini 安全区（V4 / V5 / V6）精确校准

| 屏幕类型（逻辑画布） | 走原版 `1477:1000` 裁切时底图可见窗口 | 走新视频层 `16:9` 居中铺满时视频可见窗口 | 右侧按钮列 `gbox_modes` 实占屏宽/屏高 | 左上 `img_title` 可见区 `(46,24)–(666,261)` 实占屏幕范围（`scale=1.0`） | 折算回 16:9 原视频坐标系的实际遮挡区 |
|---|---|---|---|---|---|
| **4:3 PAD** (`1200×900`, `s0=1.0`) | `x:[4.9%, 95.1%]`, `y:[0%, 100%]` | **`x:[12.5%, 87.5%]`, `y:[0%, 100%]`**（正合中央 75% 宽） | 宽 **30.8%**（`x:69.2%..100%`），`y:44.0%..96.2%` | 位于 `(60,48)`：**`x:8.8%..60.5%`, `y:8.0%..34.3%`** | Logo 占原视频 `x:19.1%..57.9%`, `y:8.0%..34.3%`；按钮列占原视频 **`x:64.4%..87.5%`**（距右缘 35.6%），`y:44.0%..96.2%` |
| **16:9 PHONE** (`1332×750`, 无挖孔) | `x:[0%, 100%]`, **`y:[5.7%, 88.8%]`**（非对称） | **`x:[0%, 100%]`, `y:[0%, 100%]`**（全画幅） | 宽 **27.8%**（`x:72.2%..100%`），`y:32.8%..95.5%` | 位于 `(40,18)`：**`x:6.5%..53.0%`, `y:5.6%..37.2%`** | Logo 占原视频 **`x:6.5%..53.0%`, `y:5.6%..37.2%`**；按钮列占 `x:72.2%..100%`, `y:32.8%..95.5%` |
| **16:9 PHONE_X** (`1386×780`, 挖孔) | `x:[0%, 100%]`, `y:[5.7%, 88.8%]` | `x:[0%, 100%]`, `y:[0%, 100%]` | 宽 **26.7%**（`x:73.3%..100%`），`y:35.4%..95.6%` | 位于 `(40,18)`：`x:6.2%..50.9%`, `y:5.4%..35.8%` | Logo 占原视频 `x:6.2%..50.9%`, `y:5.4%..35.8%` |
| **20:9 PHONE** (`1666×750`, 无挖孔) | `x:[0%, 100%]`, **`y:[11.3%, 77.8%]`**（仅剩 66.5% 高） | **`x:[0%, 100%]`, `y:[10.0%, 90.0%]`**（正合中央 80% 高） | 宽 **22.2%**（`x:77.8%..100%`），`y:32.8%..95.5%` | 位于 `(40,18)`：`x:5.2%..42.4%`, `y:5.6%..37.2%` | Logo 占原视频 `x:5.2%..42.4%`, **`y:14.5%..39.8%`**；按钮列占 `x:77.8%..100%`, `y:36.2%..86.4%` |
| **20:9 PHONE_X** (`1732×780`, 挖孔) | `x:[0%, 100%]`, `y:[11.3%, 77.8%]` | `x:[0%, 100%]`, `y:[10.0%, 90.0%]` | 宽 **21.4%**（`x:78.6%..100%`），`y:35.4%..95.6%` | 位于 `(40,18)`：`x:5.0%..40.8%`, `y:5.4%..35.8%` | Logo 占原视频 `x:5.0%..40.8%`, `y:14.3%..38.6%` |

#### (5) 给 Gemini 安全区（V4 / V5 / V6）的明确校准建议
1. **V4（Logo 安全区）必须扩大**：Gemini 现写「左上 **40% 宽 × 33% 高**」，实测在 16:9 手机上 `img_title` 可见区达到 **`x: 6.5%–53.0%`、`y: 5.6%–37.2%`**（20:9 上纵向下延至原视频 `39.8%`；4:3 上横向右延至原视频 `57.9%`）。**建议将 V4 校准为：左上 `53% 宽 × 40% 高`（严格兼顾 4:3 时宽至 `58%`）**；若不想让 Logo 吃掉过多主构图，可在 Phase 1 中由 Lucian 决定是否将 `img_title` 缩放到 `scale="0.75"`（缩放后 16:9 仅占 `40.5% × 29.3%`，恰好严丝合缝落在 Gemini 现行 40%×33% 内！）。
2. **V5（按钮安全区）基本准确但 4:3 下偏窄**：16:9（27.8%）与 20:9（22.2%）均满足 Gemini 的「右 29%」，但 4:3 PAD 下按钮列折算回 16:9 视频会延伸到 **`x: 64.4%..87.5%`（距右缘 35.6%）**，不过它只占下方 `y: 44%..96%`，右上角 `y: 0%..33%` 并不被按钮遮挡。建议保持 16:9 右 29% 规则，补充注明「4:3 屏右下 `x: 64%..88%, y: 44%..96%` 会被按钮列覆盖，切勿放关键人脸/地标」。
3. **V6（中央 75%×80% 主体区）精确吻合「16:9 居中铺满」**：只要视频层采用标准 `16:9` `center-crop`（**而非**原版 `1477:1000` 偏顶 33.75% 裁切），4:3 恰好保留中央 `75.0%` 宽、20:9 恰好保留中央 `80.0%` 高，**V6 无需改动**！同时提醒：左下 `bottom_box` + `btn_save_local` 在 16:9 下占据 `x: 2.5%..30%, y: 76%..96%`，左下角也不宜放重要主体。

**结论：能（已完全查明逻辑画布、原版非对称裁切与控件实占坐标，可精确校准 Gemini 安全区）。**
理由：通过反汇编 `0x16a52c`、`0x1dcb8c`、`0x2541a4`–`0x2543c0` 与 `129_form_main.xml`，精确推导出 4:3/16:9/20:9 的逻辑画布、1477:1000 非对称裁切及 `img_title`/`gbox_modes` 实占百分比，定位出 V4 实占达 53%×38%（或缩放 `img_title` 至 0.75 倍以匹配现行 40%×33%）。

---

### 4. 14 套主菜单按时代随机或按剧本选用，以及 31+2 原版槽位与 10 前传剧本对应表

1. **原版 12.9 的主菜单选取逻辑**：
   - 核查 `ew:0x254148`–`0x2543e0`（`reports/ag04_evidence/129_main_menu_disasm.txt`）与 `reports/ag04_evidence/129_form_main.xml`：原版 12.9 **没有任何时代切换/随机主菜单逻辑**，进入主菜单始终加载单一静态 `image/tex_mainbg.webp` + `anim_mainui`（旧工程的 `reference-source/native-project/r92/native/menu104.c` / `menu_theme2922.c` 属于早期 12.4/12.5 外挂模组代码，并未存在于 12.9 原版 `libeuropean-war-6w.so` 中）。
   - 因此，**实现「14 套主菜单按时代随机或按最后游玩剧本选用」必须通过 Phase 1 的主菜单选套钩子（配合路线 A/B）实现**：启动或返回主菜单时，可按规则（模式 1：默认在 14 套间无连续重复随机抽取，并与 `.agents/rules/03-assets-bile-and-spine.md` 第 4 条一致按同一 `era_key` 配对 BGM；模式 2：读取最近一次游玩/选中的剧本或章节时代槽位映射对应 `set<NN>`）。
2. **12.9 实际 `ConquerSettings.json` 盘点**：解封 12.9 `assets/json/ConquerSettings.json` 共有 **33 条**（原版 31 个正统历史槽位 `Id=1..31` + 2 个 12.9 新增特别剧本：`Id=970`「马其顿内战 · 刺杀未遂」、`Id=1899`「吕宋 · 1899年2月」）。
3. **43 个槽位（10 前传 + 31 原版 + 2 特别剧本）→ 14 套主菜单完整映射表**（严格对齐 `ANANKE_Gemini_美术工单_01.md` A1 表）：

| 套号 | `era_key` | 视频文件 | 对应前传剧本（101–110） | 对应 12.9 原版 `ConquerSettings` 槽位（`Id` / `Name`） | 就近对应说明 |
|---|---|---|---|---|---|
| 01 | `epic` | `set01_epic_loop.mp4` | 剧本 101（BC 1185） | — | 前传青铜特洛伊专属 |
| 02 | `archaic` | `set02_archaic_loop.mp4` | 剧本 102（BC 550） | — | 前传古风希腊专属 |
| 03 | `classical` | `set03_classical_loop.mp4` | 剧本 103（BC 480） | — | 前传古典希波专属 |
| 04 | `hellenistic` | `set04_hellenistic_loop.mp4` | 剧本 104（BC 334）、105（BC 301） | — | 亚历山大与继业者 |
| 05 | `republic` | `set05_republic_loop.mp4` | 剧本 106（BC 218）、107（BC 49） | — | 罗马共和国布匿至内战 |
| 06 | `empire` | `set06_empire_loop.mp4` | 剧本 108（AD 117） | — | 罗马帝国盛期 |
| 07 | `crisis` | `set07_crisis_loop.mp4` | 剧本 109（AD 270） | — | 三世纪帝国危机 |
| 08 | `late_roman` | `set08_late_roman_loop.mp4` | 剧本 110（AD 395） | — | 东西罗马分治 |
| 09 | `late_antiquity` | `set09_late_antiquity_loop.mp4` | — | `Id=1` (AD 452), `Id=2` (AD 541) | 拉文纳古典晚期 |
| 10 | `early_medieval` | `set10_early_medieval_loop.mp4` | — | `Id=3`–`11` (AD 630, 715, 771, 865, 899, 955, 986, 1000, 1026) + **`Id=970`（马其顿内战 · 刺杀未遂）** | `Id=970` 发生在 970 年前后（拜占庭马其顿王朝，属中世纪早期），就近归入 10 号套 |
| 11 | `high_medieval` | `set11_high_medieval_loop.mp4` | — | `Id=12`–`21` (AD 1066, 1096, 1144, 1187, 1194, 1204, 1214, 1227, 1242, 1282) | 盛中世纪 10 槽位 |
| 12 | `late_medieval` | `set12_late_medieval_loop.mp4` | — | `Id=22`–`28` (AD 1312, 1326, 1337, 1376, 1398, 1425, 1453) | 晚中世纪 7 槽位 |
| 13 | `early_modern` | `set13_early_modern_loop.mp4` | — | `Id=29` (AD 1492), `Id=30` (AD 1553) + **`Id=1899`（吕宋 · 1899年2月）** | `Id=1899` 为近现代海外殖民战局，按年代最晚且涉航海火器就近归入 13 号套（`early_modern`） |
| 14 | `heroes` | `set14_heroes_loop.mp4` | — | `Id=31` (AD 1500「英雄集结」) | 英雄集结专属 |

**结论：能（原版 12.9 无主菜单切换逻辑，需在 `.so`/Java 接入层实现 14 套映射与随机/按剧本选套，43 个槽位可实现 100% 无遗漏对应）。**
理由：`ew:0x254148` 证实原版写死单背景，无内置选取文件；通过新增配置映射表与进场钩子即可覆盖全部 10 前传剧本 + 31 正统原版槽位 + 2 个 12.9 新增特别剧本（`970`、`1899`）。

---

### 5. 主菜单循环视频总结论、最小替代方案与待 Lucian 决定项

1. **总结论**：原版 12.9 不含任何视频播放机制，**零 `.so`/Java 改动前提下做不到播放 MP4 循环视频**。但只要获批「轻量改 Java（`EW6Activity`/`ecGLSurfaceView`）+ 极小 `.so` 钩子（主菜单进出通知 + 清屏 alpha=0）」，**路线 A（底层 `TextureView` + `MediaPlayer` 硬解，失败回退 `still.webp`）可完全按 Gemini 现行规格落地 14 套 10 秒循环视频**。
2. **最小替代方案（仅当 Lucian 明确禁止修改 Java/DEX 与 `.so` 渲染透明层时）**：
   - 若**只允许改 `.so` 不改 Java**：仍无法调用 Android 硬解器（除非 NDK `AMediaCodec` 走 `libmediandk.so`，复杂度远超路线 A，不建议）。
   - 若**严禁改 Java 也严禁改 `.so`**：只能退回单一静图 `tex_mainbg.webp`（连 14 套轮换都做不到），这会违背 A1 目标——按工单 N2 第 3 条，**绝不自行降级交差，在此明确上报等待 Lucian 拍板**。
3. **需 Lucian 拍板的 3 个问题**：
   - **决定 1A**：是否批准采用 **路线 A（Java 底层 `TextureView`/`MediaPlayer` + `.so` 极小透明穿透钩子）** 还是 **路线 B（`SurfaceTexture` + GL OES 纹理流）**？（推荐 **路线 A**，侵入性最小、稳定性最高、与 12.9 原生 UI 渲染管线解耦）。
   - **决定 1B**：`img_title` 左上角占宽在 16:9 实测达 53%×37.2%——是否 **(i) 发补充单将 Gemini V4 扩至 53%×40%**，还是 **(ii) 在 `layout.xml` 中为 `form_main` 的 `img_title` 设置 `scale="0.75"`** 让其严丝合缝落入 Gemini 现行 40%×33% 安全区（同时保持 763×351 贴图不变）？
   - **决定 1C**：14 套主菜单默认切换策略选「每次回主菜单按时代随机（优先前传/全 14 套）」还是「跟随最后游玩的王国会战/战役剧本时代，首次启动随机」？

**结论：不能（零代码改动下不能；获批路线 A 改动 Java + 极小 `.so` 钩子后能完整实现，待 Lucian 在 1A/1B/1C 三项上拍板）。**
理由：如 N1.1–N1.4 查证所示，12.9 原生无视频解码与多背景逻辑，但路线 A 所需改动极小、零风险且完全兼容 Gemini 规格。

---

## 二、标志与副标题（N1.6–N1.7）

### 6. `img_title` 加载文件、语言选择规则与简体中文实载贴图

1. **`layout.xml` 中两处差异核查**（`reports/ag04_evidence/129_layout.xml` 与 `129_form_main.xml`）：
   - `<Form id="form_android_login">`（登录旧页）写死了 `<Image texture="image/tex_title_hd_cn.png" margin="40,18"/>`；**但 12.9 APK 内根本不存在 `tex_title_hd_cn.png`**。
   - 实际主菜单 `<Form id="form_main">` 是 `<Image unsafemargin="1,0,0,0" id="img_title" margin="40,18"/>`（未在 XML 写 `texture`）；加载页 `<Form id="form_loading">` 是 `<Image id="img_title" margin="0,30" halign="center" scale="0.5"/>`。
2. **原生代码语言选择规则**（`ew:0x254324`–`0x254394` 主菜单，与 `ew:0x278dec`–`0x278e6c` 加载页，`reports/ag04_evidence/129_main_menu_disasm.txt`）：
   - 两处逻辑完全一致：
     1. 调用 `0x1ddf98(app, "Language")`（`0x369a64` 读取 `Language` 配置串）。
     2. 调用 `strcmp(lang, "tr")`（`0x773c1b` = `"tr"`）；**若为 `"tr"`（土耳其语），则强行替换为 `"en"`（`0x6f5ae2`）**。
     3. 按格式串 **`"image/tex_title_hd_%s.png"`**（`0x6ebf7c`）拼接路径，交给 `SetTexture`（`0x2ea57c` → `0x1739f4`）。
     4. 底层资源打开（`0x1772cc`）支持 `.png` → `.webp` 自动回退解析，因此请求 `image/tex_title_hd_en.png` 时会自动命中 APK 内的 `assets/image/tex_title_hd_en.webp`。
3. **简体中文环境下实际加载哪一张**：
   - 核查 APK 全部词典：`assets/stringtable_tw.ini`、`stringtable_en.ini`、`stringtable_ja.ini`、`stringtable_ko.ini`、`stringtable_tr.ini` —— **全包无 `stringtable_cn.ini`，中文环境（含简体中文）在 Purgatory 12.9 中统一使用语言码 `"tw"`**（`stringtable_tw.ini` 内文本本身即为简体中文）。
   - 核查 APK 全部标题贴图：`assets/image/tex_title_hd_tw.png`（`763×351` RGBA，153,111 B）、`tex_title_hd_en.webp`（`763×351`）、`tex_title_hd_ja.webp`（`763×351`）、`tex_title_hd_ko.webp`（`763×351`）。
   - **因此，简体中文环境下主菜单与加载页实际加载的都是 `assets/image/tex_title_hd_tw.png`**。

**结论：能（已 100% 查实加载路径与语言选择分支，简体中文实载 `assets/image/tex_title_hd_tw.png`）。**
理由：`ew:0x254324`–`0x254394` 与 `0x278dec`–`0x278e6c` 证实仅做 `tr -> en` 映射后按 `image/tex_title_hd_%s.png` 加载，而 12.9 中文语言码为 `tw`（无 `cn` 词典与 `cn` 贴图）。

---

### 7. 替换为 `763×351` 的 `ananke_title_lockup_763x351.png` 需改几处及影响评估

1. **需改几处（0 处 `.so` 改动，仅替换资产文件 + 更新索引）**：
   - 按 N3「各语言环境都显示 ANANKE 版本，不改版式」要求，只需将 `ananke_title_lockup_763x351.png`（可无损/高质量转 WebP 或保留 PNG）分别覆盖替换 APK 内 **4 个语言贴图**（若登录旧页也会偶发触达，可顺手补充第 5 个 `tex_title_hd_cn.png`）：
     1. `assets/image/tex_title_hd_tw.png`（简体/繁体中文实载）
     2. `assets/image/tex_title_hd_en.webp`（英语及土耳其语 `tr -> en` 实载）
     3. `assets/image/tex_title_hd_ja.webp`（日语实载）
     4. `assets/image/tex_title_hd_ko.webp`（韩语实载）
     5. （可选保险）新增 `assets/image/tex_title_hd_cn.png` 消除 `form_android_login` 死引用
   - **完全不需要修改 `layout.xml` 与 `libeuropean-war-6w.so`**，因为尺寸 `763×351`、可见区 `(46,24)–(666,261)` 与原版逐像素对齐。
2. **对版本、热更新与校验的影响**：
   - **版本与热更新**：12.9 为单机离线包，无运行时在线热更覆盖本地 `assets/image/tex_title_hd_*.png`；唯一注意是**重新打包后必须更新 `assets/ew6guard/runtime.gidx` 中这 4 个文件的长度与 BLAKE2b-256 哈希并重新 Ed25519 签名 `runtime.gidx`**（见 N1.8），否则 `libew6guard.so` 会因哈希不匹配返回 `-106`（`EW6GuardOpen` `0x8328`–`0x8334`）导致标题空白。
   - **APK 签名**：与整包重签（v2/v3）同步完成，无额外冲突。

**结论：能（零 `.so` 改动、零版式改动，替换 4 个语言标题图并重签 `runtime.gidx` 即可全语言生效）。**
理由：`ananke_title_lockup_763x351.png` 与原版 `763×351` 贴图同尺寸同可见区，覆盖 `tw/en/ja/ko` 4 份贴图并同步更新 `runtime.gidx` 哈希即通过 `libew6guard.so` 全部校验。

---

## 三、资源封装与加载（N1.8–N1.9）

### 8. `EW6GRD1` 封装、签名校验、`image_resource.xml` 与目录/包体上限

#### (1) `libew6guard.so` 精确运行策略（反汇编证据：`reports/ag04_evidence/129_libew6guard_core_disasm.txt`、`129_libew6guard_jni_disasm.txt`、`129_libew6guard_syms.txt`）
1. **全局强校验（`strict_mode` + `runtime.gidx`）**：
   - `EW6Activity.onCreate` 入口即调用 `com.ew6guard.ResourceGuard.start` → `nativeInstall`（`0x9fb4`）加载 `assets/ew6guard/runtime.gidx`（格式 `EW6GIDX1` + `EW6RTB1` 表，共 22,407 条，尾部含 Ed25519 签名，由 `EW6GuardLoadIndex` `0x8c20` 调用 `EW6GuardVerifyManifest` 验签）并挂钩 `AAssetManager_open` / `AAsset_read` 等 NDK 资产函数（`EW6GuardInstallHooks` `0x96e8`）。
   - 在 `EW6GuardOpen`（`0x8050`–`0x8360`）中，**任何经由 `AAssetManager` 或 `AssetStreams` 打开的 `assets/*` 文件**：
     1. 必须存在于 `runtime.gidx` 二分查找表中（`0x80a0`–`0x80ec`）；**未登记进 `runtime.gidx` 的新增文件会直接跳至 `0x81f0` 返回 `NULL`（完全读不到！）**。
     2. 文件长度必须严格等于 `runtime.gidx` 记录的长度（`0x8144`–`0x814c`，否则错码 `-105`）。
     3. 首次读取时必做整文件 **BLAKE2b-256 哈希校验**（`0x8238`–`0x8328`，不匹配则错码 `-106`）。
     4. 随后读取文件前 8 字节比对 `EW6GRD1\0`（`0x81b0`–`0x81cc`），并与 `runtime.gidx` 条目 `flags` 的 bit 0（`[x26, #48] & 1`）做一致性核对（`0x8394`–`0x83a0`，不匹配则错码 `-109`）：
        - **`flags & 1 == 1`（原版 `flags=3`，加密封包）**：必须带合法 `EW6GRD1` 密文头与 Ed25519 签名，由 `EW6GuardDecode` 解密为内存明文流。
        - **`flags & 1 == 0`（原版 `flags=2`，明文校验）**：**不加密也能直接读取**！只要文件实际不带 `EW6GRD1` 头、在 `runtime.gidx` 中登记 `flags=2` 且 BLAKE2b-256 哈希吻合，即在 `0x83a4` 直接返回原始 `AAsset*`（含 `AAsset_openFileDescriptor`，这对 MP4 零拷贝播放至关重要！）。
2. **原版 12.9 各类扩展名的封装归属（全包 21,820 个资产实测）**：
   - **必须 `EW6GRD1` 加密+签名（`flags=3`）**：`.json`（218）、`.xml`（625）、`.lua`（14）、`.ini`（13）、`.btl`（889）、`.cgproj`（1）—— 与工单 02 已验证的 `verify_129_roundtrip.py` + `pack_129_roundtrip_apk.py` 完全一致。
   - **明文不加密、但必须登记 `runtime.gidx`（`flags=2`）并重签 `runtime.gidx`**：`.png`（8,996）、`.webp`（3,120）、`.pkm`（6,702）、`.bin`（610）、`.mesh`（44）、`.atlas`（20）、`.mp3`（25）、`.wav`（124），以及新增的 **`.mp4`**（须以 ZIP `STORED` 存放并登记 `flags=2`）。
   - **注意**：重签 `EW6GRD1` 与 `runtime.gidx` 需按工单 02 离线闭环工具链使用签发私钥（或替换 `libew6guard.so` 内嵌公钥对应的 ANANKE 自有签发密钥），不可裸放未入 `runtime.gidx` 的新资产。

#### (2) `image_resource.xml`、图集登记格式与目录规范
- **UI 图集总登记表**：`assets/image_resource.xml`（完整内容见 `reports/ag04_evidence/129_image_resource.xml`，44 行）：
  - 在 `<HD>` 节点下添加 `<file name="image_ananke_xxx.xml"/>`（PNG 图集）或 `<file name="image_ananke_xxx.xml" ext="webp"/>`（WebP 图集）；对应 `.xml` 与 `.png/.webp` 统一放于 **`assets/image/`** 目录下。
  - 图集 `.xml` 格式：
    ```xml
    <Texture name="image_ananke_xxx.webp" />
    <Images>
      <Image name="EW6Bag2_26101.png" x="0" y="0" w="200" h="200" refx="0" refy="0" />
    </Images>
    ```
- **地图/战斗专用图集（不走 `image_resource.xml`）**：
  - `assets/buildings_hd.xml`（`ew:0x244634`）、`assets/terrain_hd.xml`（`0x24461c`）、`assets/battleres_hd.xml`（`0x244648`）、`assets/tacticalmap.xml`（`0x24465c`）直接放于 `assets/` 根目录，由地图初始化代码直接调用 `0x3d9c80` 加载（其中 `buildings_hd` 后面通过 `0x610019c` → `0x6f037e8` → `0x6f45c00` 还链式加载了 `engine_bridge24.xml`、`ui/images/ui50_workshop.xml` 等多张附加图集）。
- **独立单图与专项资源目录**：
  - 主菜单视频/兜底静图：建议放 `assets/ananke_menu/`（新增专用目录，与原版零冲突）
  - 主菜单标志：`assets/image/tex_title_hd_{tw,en,ja,ko}.png|.webp`
  - 将领静图/说话人头像：`assets/image/generalphoto/`
  - 动态头像网格与贴图：**必须**满足硬编码前缀（见 N1.10）：`.mesh` 放 `assets/data/ew7_visuals/mesh/ananke/`，贴图放 `assets/ew7_visuals/source/spine/`
  - 战役横幅：`assets/image/bgs/`（`campaign_begin_<id>.webp` / `campaign_<id>.webp`）
  - 章节与剧本封面：`assets/image/campaign_chapters/`（`chapter_<id>.png`）与征服封面目录
  - 兵种横卡：`assets/image/units/`（`unit_<Model>.webp`）
  - BILE 兵模/特效：根目录 `assets/<res>.bin` + `assets/<res>.xml` + `assets/<res>.png|.webp`

#### (3) APK 包体上限
- Android 安装器（`PackageInstaller` / `apksigner` / `zipflinger`）要求标准 **ZIP32** 格式，**硬上限为 `4 GiB`（`4,294,967,295` 字节 = `4,096.00 MiB`）**（且 Android 11+ `targetSdk>=30` 要求 APK 内 `resources.arsc`、`lib/*.so` 等页对齐，单文件及总包不得触发 ZIP64 偏移溢出）。
- 原版 12.9 APK 当前体积为 **`2,662,805,461` 字节（`2,539.45 MiB`）**，距 4 GiB 上限尚余 **`1,556.55 MiB`** 净空间。

**结论：能（已完全查清 `EW6GRD1` 封装策略、`runtime.gidx` 强校验、所有图集/目录规范与 4 GiB 包体余量）。**
理由：反汇编 `libew6guard.so`（`0x8050`–`0x84b0`）证实 `.json/.xml/.lua` 走 `EW6GRD1`（`flags=3`），`.png/.webp/.mp4/.mesh/.bin` 可明文（`flags=2`）但全量必须写入并重签 `runtime.gidx`；包体距 4 GiB 上限余量 1.52 GiB，完全充裕。

---

### 9. APK 体积增量估算表（数据来源：`reports/ag04_evidence/129_ag04_metrics_dump.json`，以 12.9 实测均值为标尺）

| 素材类别 | 数量 | 典型优化后增量 (MiB) | 保守上限增量 (MiB) | 估算依据（对照 12.9 原版实测均值） |
|---|---:|---:|---:|---|
| 主菜单循环视频（14×MP4） | 14 | 56.00 | 70.00 | V1 硬限单文件 ≤6 MB、14 个合计 ≤70 MB；ZIP `STORED` 零压缩 |
| 主菜单首帧静图（14×1920×1080） | 14 | 4.90 | 35.00 | 转 WebP q85 约 0.35 MiB/张；不转原 PNG 约 2.5 MiB/张 |
| 副标题与标志替换图（763×351） | 1（覆盖 4 语言） | 0.08 | 0.25 | 覆盖原版 `tex_title_hd_*`，净增量近 0（另两档源图不入包） |
| 将领静图头像 + 说话人头像（560×560 RGBA） | 57+21=78 | 6.40 | 14.04 | 12.9 `generalphoto` 实测均值：WebP 82 KB / PNG 117 KB |
| 动态头像（40 人：`.mesh` + 部件图集 + 560 静图 + 1120 `@2x`） | 40 | 69.60 | 267.20 | 12.9 原版 44 个 `.mesh` 均值 5.15 MiB（普通 64–100 三角仅 0.37–1.2 MiB，极高模 `63001` 占 13.8 MiB 拉高均值）；Gemini 6–14 件部件 30fps 生成 `.mesh` 典型仅 0.8 MiB + 贴图 0.6 MiB + 静图 0.34 MiB |
| 战役横幅（654×190 RGB） | 24 | 1.66 | 6.00 | 12.9 `bgs/campaign*.webp` 实测均值 69 KB |
| 城镇外观（8 套×23 张 = 184 张） | 184 | 3.00 | 12.00 | 拼入图集（64 建筑入 `buildings_hd` 或扩展图集 + 120 村镇簇入扩展 `houses`） |
| 装备图标（97×200px + 97×90px 缩略） | 194 | 2.50 | 7.50 | 拼入 1 张 2048×2048 WebP 图集（对标 `image_item_new_06..10.webp`） |
| 技能图标（97×120px） | 97 | 1.00 | 3.50 | 拼入 1 张 WebP/PNG 技能图集 |
| 兵种横卡（38×458×150 RGB） | 38 | 1.22 | 5.40 | 12.9 `units/*.webp` 实测均值 31.8 KB / PNG 141.6 KB |
| 国家徽章（约 70 枚 46×46 + 必要 256×256） | 70 | 0.50 | 2.00 | 46×46 拼入 `image_flags_hd` 与 `tacticalmap` 增量极小 |
| 章节封面（12×700×478）+ 剧本封面（10×774×801） | 22 | 3.96 | 15.62 | 12.9 `chapter_*.png` 均值 706 KB；转 WebP 约 180 KB |
| 兵种模型试点（3 套，N8 仅离线评估不入包） | 0（远期 38 套） | 0.00 | 0.00 | 本单不入包；远期若全 38 套 BILE 入包按单套 3–4 MiB 另计约 114–152 MiB |
| 新机制界面（飘字 4 + 特效 3 组 + 朝向 2 + 状态图标 4） | 13 | 0.50 | 2.50 | 1 张轻量图集 + 1 个轻量 BILE `.bin` |
| 配置 JSON/XML + `runtime.gidx` 增量 | ~20 | 0.50 | 1.50 | 约新增 300–400 条资产索引（~32 KB）及 JSON 扩充 |
| **本单合计新增增量** | — | **151.82 MiB** | **442.51 MiB** | — |
| **叠加 12.9 原版（`2,539.45 MiB`）后总 APK 体积** | — | **`2,691.27 MiB` (2.63 GiB)** | **`2,981.96 MiB` (2.91 GiB)** | **距 4.00 GiB ZIP32 上限仍留余量 `1,114–1,405 MiB`，完全安全** |

**结论：能（所有美术接入完成后 APK 总体积预计 2.63–2.91 GiB，远低于 4 GiB 上限）。**
理由：基于 12.9 原版各类资产真实均值核算，即便按最保守无 WebP 上限，仍保留超 1.1 GiB 包体余量（后续入包时推荐将静图/横幅/横卡/封面统一转 WebP 控制在 ~2.63 GiB）。

---

## 四、动态头像（N1.10–N1.11）

### 10. 原版动态头像实现机制逐条核查

反汇编证据：`reports/ag04_evidence/129_seg92_dyn_portraits_disasm.txt`、`129_seg92_mesh_and_animals_disasm.txt`、`129_ew7mesh1_parser_disasm.txt`、`129_dyn_portrait_complete_disasm.txt`。

#### (1) 引擎在哪里读这些文件、什么界面和什么条件下显示动态头像
- **唯一活跃的动态头像渲染器在 `seg92`（`ew:0x1e9a20c`–`0x1e9a5e0`）**，通过钩住精灵/图像绘制入口（`seg0:0x3cff2c`/`0x3cffb4`/`0x3d002c` → `0x1e9c550` 等）全局生效——**只要任何 UI 界面（将领图鉴、酒馆招募、将领详情、编队、皮肤切换、对白等）绘制一张纹理路径满足以下条件的精灵，引擎就会自动拦截并用动态网格替代静态图绘制**：
  1. 纹理路径严格以 **26 字节前缀 `"image/generalphoto/ew7dyn_"`** 开头（`ew:0x1e9a304`–`0x1e9a324`，`cmp x8, #0x1a`）！**（关键发现：若将领 `Photo` 命名为 `"ananke_59017"` 而不带 `"ew7dyn_"` 前缀，引擎永远不会触发动态渲染！）**
  2. 跳过 `"image/generalphoto/"`（19 字节）后，剥离 `.png` 或 `@2x.png` 后缀，得到 `Photo` 键名（如 `ew7dyn_58001`）。
  3. 在已加载的 `PortraitVisualSettings.json` 表中**按 `Photo` 字符串精确匹配**（`ew:0x1e9a368`–`0x1e9a404`），且该条目 `Enabled == true` 且加载失败标记 `[x21, #428] == 0`。
  4. 通过 `seg187` 开关/白名单门禁（`0x1e9a264` → `0x6f14b18` → `0x690062c`）且缓存成功加载 `.mesh` 与贴图（`0x1e9ba20`）。
- **配置加载器（`ew:0x1e9bfb4`–`0x1e9c318`）的 4 条硬性校验规则**：
  1. 总条目数必须在 **`[1, 128]`** 之间（`ew:0x1e9c034`–`0x1e9c03c`：`sub w8, w0, #1; cmp w8, #0x7f; b.hi`）！当前 12.9 原版已有 **44 条**，**恰好还剩 84 个空位**，足以容纳 ANANKE 全部 **40 名动态将领**（`44 + 40 = 84 ≤ 128`，**无需改 `.so`**！）。
  2. `Mesh` 字段**必须**以 22 字节前缀 **`"data/ew7_visuals/mesh/"`** 开头（`ew:0x1e9c258`–`0x1e9c27c`）。
  3. `Texture` 字段**必须**以 25 字节前缀 **`"ew7_visuals/source/spine/"`** 开头（`ew:0x1e9c280`–`0x1e9c2a4`）。
  4. `TextureW`、`TextureH` 必须均在 **`[1, 4096]`** 之内（`ew:0x1e9c2a8`–`0x1e9c2c4`），且加载后实测纹理宽高必须与 JSON 中的 `TextureW`/`TextureH` **逐像素相等**（`ew:0x1e9bc54`–`0x1e9bc74`，不相等会立刻卸载并永久置该条为失败 `[x19, #428]=1`！）。
  5. 另 `seg143`（`ew:0x55c072c`–`0x55c0d3c`）也读取 `PortraitVisualSettings.json`（同样上限 128 条，`0x55c07d8`），用于可选的 `ManualExpression` / `ExpressionTransitionMs` 表情切换按钮（`btn_expression_full` / `btn_expression_detail`）。

#### (2) `.mesh`（`EW7MESH1`）与 Spine `.bin`/`.atlas` 的关系及完整二进制格式解析
- **关系**：原版 APK 里的 `ew7_visuals/source/spine/*.bin`（Spine 3.8.99 骨骼）和 `.atlas` **在运行时完全不被 `libeuropean-war-6w.so` 读取**（全 `.so` 中 0 处引用 `.atlas` 或 Spine 运行时符号）！它们是作者打包时遗留的源文件；引擎运行时**只读预先烘焙好的 `.mesh`（`EW7MESH1`）和对应的部件贴图 `ew7_visuals/source/spine/*.png`**。工程中也没有现成的 Spine → `.mesh` 转换脚本，但我们已从二进制样本（`Arthur2.mesh`、`Saladin2.mesh`、`haiou.mesh`、`haitun.mesh`）与引擎渲染循环（`ew:0x1e9bd00`–`0x1e9bf84`）**100% 完整破译 `EW7MESH1` 格式**：
  - **文件头（64 字节）**：
    - `+0x00 (8B)`：魔数 `b"EW7MESH1"`
    - `+0x08 (u32)`：`file_size`（总文件字节数）
    - `+0x0C (u32)`：`frame_count`（总帧数，如 `Arthur2` / `Saladin2` 为 `100` 帧）
    - `+0x10 (u32)`：`duration_ms`（总循环时长 ms，如 `3333` ms ≈ 30 fps；若做 4.5–5 秒 30 fps 则为 `135–150` 帧 / `4500–5000` ms）
    - `+0x14 (u32)`：`version = 1`
    - `+0x18 (u32)`：`max_triangles`（单帧最大三角形数）
    - `+0x1C (u32)`：`reserved = 0`
    - `+0x20 (4×f32)`：`full_bbox`（`minX, minY, w, h` 或 `minX, minY, maxX, maxY`，用于整体包围盒）
    - `+0x30 (4×f32)`：`view_rect`（`x, y, w, h`，如 `Saladin2` 为 `[-300.0, -8.06, 600.0, 607.05]`，`0x1e9a49c` 读取 `+40` / `+44` 处宽高用于 `fit` 缩放对齐静态画框！）
  - **帧偏移表（`(frame_count + 1) × u32`）**：位于 `+0x40`，每项为对应帧数据的文件字节偏移，末项等于 `file_size`。
  - **单帧负载（位于 `offs[f]..offs[f+1]`）**：
    - `+0x00 (u32)`：`tri_count`（本帧三角形数）
    - 紧跟 `tri_count` 条 **68 字节（`0x44`，`ew:0x1e9be40`）三角形记录**：
      - `+0x00 (u32)`：`blend_mode`（`0` = 常规 Alpha 混合，`1` = 加法发光混合，供 `shine`/`glow` 扫光；引擎在 `0x1e9be70` 传入 `0x173448(blend_mode + 5)`）
      - `+0x04 (u32)`：`flags = 0`
      - `+0x08..+0x43 (3 × 20B)`：3 个顶点 `V0, V1, V2`，每个顶点 20 字节（`0x14`，`ew:0x1e9be4c`）= `(f32 x, f32 y, f32 u, f32 v, u32 abgr_color)`（顶点索引查表 `ew:0x1e9c7a0`）。
- **结论：完全读懂且完全能用 Python 直接生成合法的 `EW7MESH1` `.mesh` 文件，甚至无需人工操作 Spine 编辑器！**

#### (3) `ew7_visuals/portraits/ew7dyn_<Id>.png`（27 帧序列图）是不是引擎用来播放的？
- **查实结论：不是！它在 12.9 中已是死代码遗留物，引擎运行时根本不用它播放！**
- **硬证据**：
  - `seg92` 的 `0x1e97680`–`0x1e97f60` 确实曾有一段解析 `Columns`/`Frames`/`Atlas`/`DurationMs`/`CellW`/`CellH`/`ew7_visuals/portraits/` 的旧序列图加载代码，但全 `.so` 308 个 `PT_LOAD` 段扫描结果证实：**`0x1e97000`–`0x1e97f60` 的外部调用者数量为 `0`**（`External callers into 0x1e97000..0x1e97f60: []`）！
  - 原版 44 条中仅早期 19 人留有 `assets/ew7_visuals/portraits/ew7dyn_*.png`（规格如 `1704×1520` / `1704×1824` RGBA，9 列×3 行=27 帧，单格约 `189×506` 或 `189×608`），后期新增的 `60001`–`63003` 共 21 人全部只有 `.mesh` + `source/spine/*.png` 而没有任何 `portraits/` 序列图；唯一还在引用 `ew7_visuals/portraits/` 字符串的 `seg187`（`0x6900430`）只是贴图路径通用拦截器的旧目录白名单。
  - **因此，不能企图靠「塞一张 27 帧序列图到 `ew7_visuals/portraits/`」让 12.9 播放动态头像——12.9 只播 `EW7MESH1` `.mesh`！**

#### (4) 动态将领的数据登记方式（40 名 ANANKE 将领如何登记）
- 原版 12.9 同时存在两类条目：`GeneralSettings.json` 内直接含 `58001`–`58019`（`Id=58001, SkinId=1524, BaseId=1524, Photo="ew7dyn_58001"`），另在 `assets/json/ew7_visuals/DynamicGeneralSkins.json`（25 条）登记皮肤元数据。
- 但决定引擎是否播动态的**唯一触发条件**只有两项：`GeneralSettings.json` 中将领的 `Photo` 以 **`ew7dyn_`** 开头 + `PortraitVisualSettings.json` 中存在同名 `Photo` 记录。
- **ANANKE 40 名动态将领的两种登记方案（均无需改 `.so`）**：
  - **方案 A（推荐，直接动态将领）**：在 `GeneralSettings.json` 中直接将这 40 名 ANANKE 将领（`59001`–`59095` 中入选 A13 的 40 人）的 `Photo` 字段设为 **`ew7dyn_ananke_<ID>`**（例如亚历山大三世 `59017` → `ew7dyn_ananke_59017`），静态兜底图放 `assets/image/generalphoto/ew7dyn_ananke_<ID>.png` 与 `@2x.png`，在 `PortraitVisualSettings.json` 新增对应条目。优点：玩家招募原将领即直接呈现动态立绘，不污染将领池、不产生重复“动态·亚历山大”冗余皮肤将。
  - **方案 B（完全照抄原版皮肤将模式）**：保留 `59001`–`59097` 为静态将，另开 `Id=69001`–`69040`、`BaseId=59xxx`、`SkinId=59xxx`、`Photo="ew7dyn_69xxx"` 的皮肤将领写入 `GeneralSettings.json` 与 `DynamicGeneralSkins.json`。

#### (5) Id 撞号专项核查（`59001 haiou` / `59002 haitun`）
- **原版真相**：在 `PortraitVisualSettings.json` 中，`59001`（`Photo: "haiou"`）和 `59002`（`Photo: "haitun"`）是地图海面动态装饰生物（海鸥、海豚），由 `seg92` 在 `0x1e9b4bc`–`0x1e9b510` 与 `0x1e9b7c0`–`0x1e9b7dc` 通过**硬编码字符串 `"haiou"` / `"haitun"` 调用 `0x1e9c474(photo)`** 查找渲染。
- **是否同一 Id 空间 & 撞了会怎样**：
  - **运行时渲染器不查 `Id` 字段**：反汇编 `0x1e9c08c`–`0x1e9c250`（加载器）与 `0x1e9c474`–`0x1e9c50c`（查找器）与 `0x1e9a368`–`0x1e9a404`（将领渲染查找器）证实：**引擎加载和查找 `PortraitVisualSettings.json` 时根本不读取 JSON 里的 `Id` 字段，完全按 `Photo` 字符串匹配**！
  - 因此，将领 ID `59001`（阿喀琉斯）与 `59002`（赫克托尔）在 `GeneralSettings.json` 中与海鸥/海豚**不在同一表、不会撞号**；且只要他们的 `Photo` 用 `"ew7dyn_ananke_59001"` / `"ew7dyn_ananke_59002"`（绝不叫 `"haiou"`/`"haitun"`），并在 `PortraitVisualSettings.json` 里把 JSON 的 `Id` 字段分配到 **`69001`–`69040`**（避开 `58001–63003`），就能做到 **运行时零冲突 + JSON 表内 Id 零重复 + 原版海鸥海豚 100% 完好**！
  - 若错误地在 `PortraitVisualSettings.json` 中覆盖删除 `59001`/`59002` 条目，只会导致海面海鸥/海豚动画消失。

#### (6) 降级机制（低端机或关闭动态时）
- 引擎在 `ew:0x1e9ba20`–`0x1e9bc34`（配合 `0x6f0a4e8`–`0x6f0a50c`）内置了 **6 槽位 LRU 动态缓存与 112 MiB（`0x7000000` = `117,440,512` B）显存+内存总预算上限**（每条按 `MeshBytes + TextureW * TextureH * 4` 计入）。
- 当任一情况发生——(a) 超过 112 MiB 预算；(b) `.mesh` 或贴图缺失/校验失败；(c) `PortraitVisualSettings.json` 中该条 `Enabled: false`；(d) 开关关闭动态——`0x1e9a238` 返回 `0`，立即走到 `0x1e9a24c` → `0x1e9c594`，**无缝回退绘制同路径的静态头像 `image/generalphoto/<Photo>.png`（及其 `@2x.png` 高清图）**，不会白块也不会崩溃。

**结论：能（原版动态头像机制、触发前缀 `ew7dyn_`、`EW7MESH1` 完整二进制格式、128 条上限与 `59001/59002` 避撞方案已 100% 查实）。**
理由：12.9 运行时唯一使用 `EW7MESH1` `.mesh`（序列图已废止），按 `Photo` 匹配且支持 128 条（余 84 槽 > 40 人），`Photo="ew7dyn_ananke_<ID>"` + `PortraitVisualSettings.Id=69001..69040` 可零 `.so` 改动接入并 100% 避免撞号。

---

### 11. 从 Gemini 交付物到可用动态头像的路线评估与 3 人试点结论

Gemini 交付物：`ananke_<ID>.png`（560×560）、`ananke_<ID>@2x.png`（1120×1120）、6–14 件分层透明部件、`A13_dyn_parts.csv`（坐标、层序、父部件、转轴点）、`A13_dyn_motion.md`（呼吸/摆动/眨眼/扫光周期与幅度）。

| 路线 | 做法 | 需做什么 | 风险 | 是否改 `.so` |
|---|---|---|---|---|
| **路线 1（强烈推荐）：Python 网格动画编译器直接生成原生 `EW7MESH1` `.mesh` + 部件图集** | 编写离线 Python 工具：(1) 将单人 6–14 件部件自动打包为 1 张 ≤`2048×2048` 的 PNG 图集（放入 `ew7_visuals/source/spine/`）；(2) 按 `A13_dyn_parts.csv` 的父子层级与转轴点、结合 `A13_dyn_motion.md` 的周期参数（4.5–5s @ 30fps = 135–150 帧，严格令第 0 帧 = 原画，锁定脸/手/武器刚体，披风/发带用 2D 网格细分波浪形变，`head_blink` 做间隔帧切换，`shine`/`glow` 用 `blend_mode=1` 加法扫描），直接烘焙为每帧 68B 三角形流输出 `.mesh`；(3) 同步生成离线 24/30fps 预览序列帧、首末帧像素差与拼合 MAD 校验报告。 | 开发 1 套确定性 Python `build_ew7mesh1.py` 编译器 + 离线软光栅预览渲染器；配置 `PortraitVisualSettings.json` 与 `GeneralSettings.json` | 中低：部件若遮挡补绘不足可能在摆动边缘露缝（可在离线拼合与最大摆幅帧检查时立刻发现并退回 Gemini）；单个 `.mesh` 仅约 0.4–1.2 MiB（远低于原版 5.15 MiB 均值），40 人毫无压力 | **不改 `.so`** |
| **路线 2：先生成 Spine 3.8 JSON/骨架再转 `.mesh`** | 将部件导入 Spine 3.8 人工/脚本绑骨再导出三角顶点烘焙为 `.mesh`。 | 需额外维护 Spine 工程与命令行导出许可 | 成本高、无必要中间环节（因为引擎运行时根本不读 Spine `.bin`，只读 `.mesh`） | **不改 `.so`** |
| **路线 3：离线渲染 27 帧序列图走原版序列图方式** | 离线输出序列图集 `ew7_visuals/portraits/ew7dyn_*.png` | **12.9 已废弃序列图渲染器**（`0x1e97680` 外部调用为 0），必须修改 `.so` 重新激活并接线，且 27 帧画质远差于 30fps 矢量网格、显存更大 | **不推荐**：违背不改 `.so` 原则且画质倒退 | **必须改 `.so`** |

- **3 个试点可行性**：亚历山大三世（`59017`）、尤利乌斯·凯撒（`59029`）、汉尼拔·巴卡（`59024`）走 **路线 1** 完全可先跑通：试点阶段可实测 `EW7MESH1` 坐标原点/Y 轴方向/裁剪盒 `view_rect` 在 12.9 引擎内的精确对齐（可通过对照反编译 `0x1e9bd00`–`0x1e9bf84` 并在手机用测试存档实看 3 人立绘一步验证），通过后即可全自动批量编译其余 37 人。

**结论：能（推荐路线 1——Python 直接编译 `EW7MESH1` `.mesh`，零 `.so` 改动，3 个试点完全可先跑通）。**
理由：`EW7MESH1` 已 100% 破译为纯每帧 68 字节三角形流，直接从 Gemini 的分层部件+转轴表+动作参数编译 `.mesh` 无需 Spine 编辑器、无需改 `.so` 且天然兼容原版 12.9 缓存与静态回退。

---

## 五、战役横幅（N1.12）

### 12. `BeginningImageId` / `VictoryImageId` 登记、上限、缩放与界面叠字核查

反汇编与布局证据：`reports/ag04_evidence/129_campaign_banners_disasm.txt`、`129_seg4_campaign_banner_disasm.txt`、`129_layout.xml`。

1. **文件对应与查找路径**：
   - 原版 `CampaignSettings.json`（52 条）使用 `BeginningImageId` 与 `VictoryImageId`（原版取值 `0`–`10`），APK 内对应 `assets/image/bgs/campaign_begin_1..10.webp` 与 `assets/image/bgs/campaign_1..10.webp`（全部 20 张实测宽度 `652–654`，高度 `150–190`，RGB/RGBA 未加密）。
   - **12.9 两条渲染路径**：
     - **传统结算/开场弹窗**（`form_ConquestVictory`、`ew:0x28cbd4` & `0x28ce7c`）：拼装 `image/bgs/campaign_begin_%d.png` 与 `image/bgs/campaign_%d.png`（由 `0x1772cc` 自动匹配 `.webp`），经 `seg4` `0x176d424` → `0x176c6c0` 取得 `BeginningImageId`/`VictoryImageId` 整数直接 `%d` 格式化。
     - **12.9 新增编年史全屏剧情回顾页**（`campaign_story_screen`，`ew:0x176d1e4`–`0x176d2fc`）：按 7 个语言/目录顺序（`chs`、`cht`、`cn`、`tw`、`zh`、`en`、`eng`）探测 `image/%s/campaign_begin_%d.png` / `image/%s/campaign_%d.png`，若均无则回退 `image/campaign_chapters/chapter_%d.png`（`0x176dd0d`）→ `chapter_default.png`。**注意**：此全屏剧情回顾页优先探测 `image/chs/...` 等目录而非 `bgs`（传统弹窗走 `image/bgs/`；`0x28cbd4` 传入的 `%s` 为 `bgs`），因此为确保两处都能显示，前传 24 张横幅需放 `assets/image/bgs/campaign_begin_<201..212>.webp` 与 `campaign_<201..212>.webp`，并核对全屏剧情页是否需在 `image/chs/`（或 `image/tw/`）保留副本或统一路径！
2. **章节 201–212 的登记与上限**：
   - 核查 `0x28cbd4`、`0x28ce7c`、`0x176d1e4`–`0x176d298`：**代码对 `BeginningImageId` / `VictoryImageId` 无硬编码上限（无 `<= 10` 校验）**，直接作为 32 位整数传入 `%d`。
   - 登记方式：在 `CampaignSettings.json` 中将章节 `201..212` 的 `BeginningImageId` 与 `VictoryImageId` 直接设为 `201..212`，对应放入 `campaign_begin_201..212.webp` 与 `campaign_201..212.webp`（0 撞号，无需改 `.so`）。
3. **缩放规则与界面叠字/按钮核查（重要校准发现）**：
   - **传统弹窗 `form_ConquestVictory` 中的 `<Image id="bg_img_stage">`**（`129_layout.xml` byte 1,083,668）：
     - 属性为 `drawmode="stretch" width="636" height="174"`（比例 `3.655`），对 `654×190`（比例 `3.442`）采用**直接拉伸（`stretch`）填满 `636×174`**（横向缩 97.2%、纵向缩 91.6%，轻微压扁 5.8%，视觉极自然）；该框上方为标题线、下方为 `group_ConquestVictory` 文本框，**无文字或按钮压在横幅上**。
   - **12.9 编年史全屏剧情页 `campaign_story_screen` 中的 `<Image id="campaign_story_picture">`**（`129_layout.xml` byte 515,265）：
     - 属性为 **`drawmode="stretch" width="1090" height="430" halign="center" valign="top" margin="0,24"`**（比例 `2.535`）；若把 `654×190` 横幅拉进 `1090×430`，纵向会被拉高 `1.36×`！
     - **且顶部存在叠字与右上返回按钮**：`<Label id="campaign_story_title" margin="75,14,165" height="54"/>`（占 `y=14..68`，压在图片顶部约 10% 高度内）与 `<Button id="campaign_story_back" width="78" height="70" valign="top" halign="right" margin="0,19,35"/>`（位于右上角）。
     - **结论对照 Gemini B6**：Gemini B6 要求「主体放在中间 70% 宽、上下各留 10% 边距内」，**刚好完整避开 `campaign_story_title`（顶部 ~10%）与右上返回按钮！**（无需退回改 B6 规格）。

**结论：能（零 `.so` 改动即可登记 201–212 共 24 张横幅，无 ID 上限，且 Gemini B6 安全区恰可避开编年史剧情页顶部叠字）。**
理由：反汇编 `0x28cbd4`、`0x28ce7c` 与 `0x176d1e4` 证实横幅 ID 无上限、`drawmode="stretch"` 自动缩放适配；Phase 1 需同时保障 `image/bgs/` 与 `campaign_story_screen` 探测目录一致。

---

## 六、城镇外观（N1.13–N1.14）

### 13. 两套城镇外观机制、风格上限、图集空间与锚点语义核查（发现 4 处 `.so` 硬限！）

反汇编证据：`reports/ag04_evidence/129_buildings_disasm.txt`、`129_seg92_towns_disasm.txt`、`129_seg92_towns_render_disasm.txt`、`129_seg92_towns_uv_disasm.txt`、`129_buildings_hd.xml`。

#### (1) 两套资源分别在什么界面与模式使用
1. **`buildings_hd.png` / `buildings_hd.xml`**（`building_<BuildingId>_<Style>.png`，`19–24`=城市 L1–L6，`30`=农田，`31`=村庄）：
   - **使用场景**：所有战斗/征服大地图（**战役关卡地图、王国会战地图、军团地图**）的**正式功能建筑本体**（城市本体、村庄、农田、港口、要塞等），由地图建筑对象在 `ew:0x1fa89c`–`0x1fa94c` 按 `building_%d_%d.png` 查找渲染；另 `0x288cb0` 在建筑详情/建造小图标 UI 中使用。
2. **`TownVisualSettings.json` + `ew7_visuals/towns/houses.png`**（68 条，5 种风格，99×109 村镇簇）：
   - **使用场景**：由 12.9 `seg92` 的 `ew7_visuals` 地图美化层（`ew:0x1e9df58`–`0x1e9e458` 扫描放置、`0x1e9d650`–`0x1e9d7f0` 渲染）在**所有大地图（战役与王国会战地图）中，扫描城市建筑（`building_type == 9`，`0x1e9e168`）周围六边形距离 `≤ 2` 格的空闲陆地格**（`0x1e9e220`: `cmp w8, #5`），按确定性哈希随机散布村镇簇贴图作为**城郊装饰屋群**（非可交互建筑）。

#### (2) 风格号决定机制、城市等级与村镇簇选取规则
- **建筑风格号来源**：取自建筑/所属国家 `CountrySettings.json` 的 **`Style`** 字段（及地图 `.btl` 建筑节点的风格号，存放在建筑对象 `[x19, #16]`，`ew:0x1fa8a0` 与 `0x1e9e18c`）。原版 `CountrySettings.json`（988 国）中 `Style` 分布为 `{1: 681, 2: 288, 3: 3, 7: 15, 12: 1}`，而 `buildings_hd.xml` 已内置风格号 **`1`–`14` 与 `16`**（风格 `15` 空缺）。
- **城市 L1–L6 映射**：建筑表 `BuildingId` `19, 20, 21, 22, 23, 24` 直接对应 1–6 级城市，`30` 为农田，`31` 为村庄。
- **村镇簇选取规则**（`ew:0x1e9dee4`–`0x1e9df54`）：按 `Style` 筛选 `TownVisualSettings.json` 中全部匹配该 `Style` 的条目，再用格子哈希种子 `seed % count` 取模（`udiv`/`msub`）选出 1 条渲染（每条最多带 `X0/Y0/W0/H0` 与 `X1/Y1/W1/H1` 两块子片，缩放 `Scale` 钳位在 `100..1000`，默认 `600` = `0.6×`）。**不按城市等级挑选，纯按风格内哈希均匀随机抽取**。

#### (3) 新增 8 套风格的上限、撞号与 4 处 `.so` 硬限（重大发现！）
- **第一套：`buildings_hd`（城市 L1–L6、村庄、农田，共 8×8 = 64 张）—— 无需改 `.so`！**
  - 反汇编 `ew:0x1fa8a0`–`0x1fa94c` 证实：**12.9 已在 `0x1fa8ac` 用 `b 0x1fa8d0` 彻底绕过了原版风格号钳位**，直接将任意整数 `Style` 格式化为 `building_%d_%d.png` 查找图集；**若某风格缺图（例如无农田/港口图），自动依次回退 `building_%d_1.png`（`0x6ea87f`）与 `building_%d.png`（`0x6ea88f`）**！
  - 因此新增 8 套风格编号定为 **`Style = 17..24`**（避开原版已有 `1..14, 16`）**0 撞号、0 `.so` 改动、天然支持缺图回退到风格 1**！
- **第二套：`TownVisualSettings.json` + `houses.png`（城郊装饰村镇簇，共 8×15 = 120 张）—— 存在 4 处 `.so` 硬编码封死！**
  1. **硬限 1（风格号钳位 1–5）**：`ew:0x1e9e18c`–`0x1e9e19c` 读取城市 `[building+16]` 后执行 `sub w9, w8, #6; cmn w9, #5; csinc w27, w8, wzr, cs` —— **凡 `Style` 不在 `[1..5]`（包括 `17..24`！）一律强行重置为 `Style = 1`**！
  2. **硬限 2（总条目上限 128）**：`ew:0x1e9dcf8`–`0x1e9dd00` 执行 `sub w8, w0, #1; cmp w8, #0x7f; b.hi` —— 超过 **128 条**直接拒绝加载整个 `TownVisualSettings.json`！（原版已有 68 条，加 120 条 = 188 > 128）。
  3. **硬限 3（图集像素坐标上限 1024）**：`ew:0x1e9de24`–`0x1e9de38` 执行 `cmp (x+w), #0x400; cmp (y+h), #0x400` —— 强制 `houses.png` 宽高 `≤ 1024`！`1024×1024` 最多塞 `10×9 = 90` 格 `99×109`，原版已用 68 格，**仅剩 22 格空位**，放不下 120 格！
  4. **硬限 4（UV 除数写死 1024.0）**：`ew:0x1e9d4ec` 写死 `mov w8, #0x3a800000`（`1.0 / 1024.0`）；且每格字节低 4 位存 `Style`（`ew:0x1e9d6f4: and w0, w8, #0xf`），**4 bit 最大只存到 `Style = 15`**（`Style = 17..24` 会低 4 位溢出撞到 `1..8`！若改 `.so` 则只需把 8 套村镇簇在 `TownVisualSettings` 映射到 `6..13` 或扩宽存储字段，同时把 128→512、1024→2048、`1/1024.0`→`1/2048.0` 即可，改动仅 ~10 条指令！）。

#### (4) 图集尺寸上限与剩余空间实测
- **`buildings_hd.png`**：实测 `4619 × 2364` RGBA（8.88 MB），已登记 199 张图，像素占用 `45.5%`（16px 网格空闲率 `52.3%`，含右上 `x=[3392..4624], y=[0..400]` 等大块连续空区）。新增 64 张建筑（8×205k px ≈ 1.64M px，按 75% 排布率需 ~2.2M px）既可优先紧凑拼入现有空区，也可将画布纵向扩至 `4619 × 3072`（现代 ARM64 GPU `GL_MAX_TEXTURE_SIZE ≥ 8192`，原版宽度 4619 本身已大于 4096）；此外 `ew:0x610019c` → `0x6f037e8` → `0x6f45c00` 证实地图 `x20` 管理器原生支持 `0x3d9c80` 链式加载多张 XML 图集（如需拆分独立 `buildings_ananke_hd.xml` + `2048×2048` 贴图，仅需在 `0x6f45c00` 加 1 条 `0x3d9c80` 调用，比把 `buildings_hd.png` 撑大更省显存！）。
- **`houses.png`**：实测 `1024 × 1024` RGBA，90 格已用 68 格，**仅剩 22 格**；容纳 8×15 = 120 新村镇簇（总 188 格）必须扩为 `2048 × 2048`（最多可放 360 格）并同步放开上述 4 处 `.so` 硬限。

#### (5) 锚点 `refx` / `refy` 语义（`ew:0x3d9e60`–`0x3d9f00` + `towns/00_尺寸与锚点.txt`）
- XML 解析器 `0x3d9e80`–`0x3d9e84` 读取 `refx`/`refy`（以像素为单位、原点为子图**左上角**，向右为 +X、向下为 +Y），绘制时将子图内部的 `(refx, refy)` 像素点对准地图六边形格子的几何中心（例如 `building_24_6.png` `270×172` 锚点 `refx="135" refy="109"` 即水平居中、底部偏上 63px 地面底座中心）。
- Gemini 交付的 `A12_anchors.csv` 与 `towns/00_尺寸与锚点.txt` 同坐标系，Phase 1 直接按 `refx="<x>" refy="<y>"` 写入 `buildings_hd.xml`（并做 `0 <= refx <= w`、`0 <= refy <= h` 离线门禁校验）。

**结论：不能（在「完全不改 `.so`」的前提下，城市/村庄/农田 64 张可通过 `buildings_hd` 零 `.so` 改动接入，但城郊村镇簇 `houses.png` 120 张被 `seg92` 的 4 处硬编码封死，必须做约 10 条指令的小型 `.so` 补丁才能完整接入 8 套村镇簇）。**
理由：`0x1fa8ac` 证实 `buildings_hd` 已取消风格上限且支持 `Style=17..24` 自动回退，而 `0x1e9e190`（`Style 1..5`）、`0x1e9dcf8`（128 条）、`0x1e9de28`（1024px）与 `0x1e9d4ec`（`1/1024.0`）四处硬限封死了 `TownVisualSettings` 扩展。

---

### 14. 8 套古代城镇风格编号分配与政权挂接方案（对照 `lists/A12_城镇风格清单.csv`）

| 风格键 | 中文名 | 建议 `CountrySettings.Style`（`buildings_hd` 风格号） | `TownVisualSettings` 内部风格号（改 `.so` 扩至 4-bit `6..13` 时映射） | 覆盖政权（按 `A12_城镇风格清单.csv`） | 服务剧本与章节 |
|---|---|---:|---:|---|---|
| `aegean` | 爱琴青铜时代 | **17** | 6 | 迈锡尼联军、弗提亚、伊萨卡、特洛伊／维卢萨、吕基亚、赫梯 | 剧本 101；章节 201–202 |
| `polis` | 希腊城邦与希腊化 | **18** | 7 | 雅典、斯巴达、科林斯、底比斯、马其顿、伊庇鲁斯、安提柯、色雷斯 | 剧本 102–105；章节 203–207 |
| `rome` | 罗马（共和至帝国盛期） | **19** | 8 | 罗马共和国早期与共和国、罗马帝国诸军区、伊特鲁里亚十二城邦 | 剧本 102、104–108；章节 207–210 |
| `neareast` | 近东 | **20** | 9 | 亚述中王国、新巴比伦、阿契美尼德波斯、塞琉古、帕提亚、萨珊、巴克特里亚／粟特、孔雀王朝西境 | 剧本 101–105、107–109；章节 204、206 |
| `egypt` | 埃及 | **21** | 10 | 新王国埃及第二十王朝、塞易斯埃及第二十六王朝、托勒密埃及 | 剧本 101、102、105–107；章节 206、209 |
| `punic` | 迦太基与北非 | **22** | 11 | 迦太基、巴卡家族军区、努米底亚、马西利、阿非利加军区 | 剧本 102、103、105–107、110；章节 208 |
| `tribal` | 凯尔特、日耳曼、达契亚等部落 | **23** | 12 | 山南高卢部落、达契亚、喀里多尼亚、日耳曼自由部落、萨尔马提亚、哥特诸部、法兰克与阿勒曼尼、汪达尔与阿兰、皮克特、盎格鲁—撒克逊 | 剧本 106–110；章节 209–212 |
| `lateroman` | 晚期罗马 | **24** | 13 | 罗马正统朝廷、高卢帝国、帕尔米拉帝国、西罗马、东罗马、西哥特盟邦 | 剧本 109–110；章节 211–212 |

- **接入路径**：
  1. 在 `CountrySettings.json` 中为所有 ANANKE 新增政权行写入对应 `Style`（`17..24`），不改原版 988 国任何一行。
  2. 城市 L1–L6、村庄、农田（64 张）按 `building_{19..24,30,31}_{17..24}.png` 写入 `buildings_hd.xml`（或待批准链式挂接 `buildings_ananke_hd.xml`）。
  3. 城郊村镇簇（120 张）：**待 Lucian 决定**——(a) 批准在 `seg92` 打 ~10 条指令的极小补丁（将 `TownVisualSettings` 上限 128→512、`houses.png` 1024→2048、新增 `Style 17..24 -> 6..13` 映射），即可 100% 实装全部 8 套 120 格村镇簇；或 (b) 不改 `.so` 则村镇簇仅能回退原版 5 套风格（且 `17..24` 会被强行回落到风格 1 欧洲村镇，观感穿帮，不推荐）。

**结论：能（城市/村/田零 `.so` 改动即可按 `Style=17..24` 挂接全部古代政权；城郊村镇簇需获批 10 指令级 `.so` 补丁解锁 `seg92` 四处硬限）。**
理由：`buildings_hd` 与 `CountrySettings.Style` 通道完全畅通且与原版零冲突，仅 `TownVisualSettings` 需同步解除 128 条/1024px/1–5 钳位。

---

## 七、其它登记（N1.15–N1.16）

### 15. 装备图标、技能图标、国旗、兵种卡、将领头像登记规范全表

| 素材类别 | 命名格式（`.so` 实测调用点） | 登记位置 | 图集 / 单图 | 现行尺寸与格式 | 压缩与 `@2x` 规则 | ANANKE 新增建议 |
|---|---|---|---|---|---|---|
| **装备图标（新大背包 `EW6BagNew_`）** | `EW6BagNew_%d.png` / `EW6BagNew_%u.png`（`ew:0x17924ec`, `0x179e7b4`, `0x8179258`, `0x81891dc`） | `assets/image/image_item_new.xml`..`_05.xml`（均注册在 `image_resource.xml`） | 图集（2048×2048） | `200×200` RGBA PNG（`image_item_new_05` 已用 84/100） | 无 `@2x` | **优先走 `EW6Bag2_`（通过 `EquipmentSettings.IconName`）**，或新建 `image_ananke_equip.xml`（`ext="webp"`）注册进 `image_resource.xml` |
| **装备图标（`IconName` → `EW6Bag2_`）** | `EW6Bag2_%d.png` / `EW6Bag2_%u.png`（`ew:0x1792424`, `0x179ebac`） | `assets/image/image_item_new_06.xml`..`_10.xml`（注册在 `image_resource.xml`，`ext="webp"`） | 图集（2048×2048 WebP） | `200×200` RGBA WebP（`_10.xml` 仅用 5/100，余 95 格） | **原生支持 WebP**（`ext="webp"`），无 `@2x` | **最洁净路径**：新建 `image_ananke_equip.xml` + `image_ananke_equip.webp`（1 张 2048×2048 放全 97 件 `EW6Bag2_26101..26197.png`），登记进 `image_resource.xml`（`ext="webp"`），同时把 `EW6BagNew_<Id>.png` 别名或 `IconName` 指向一致 |
| **装备小图标（`Equipment_`）** | `Equipment_%d.png`（`ew:0x1d3238` 等 29+ 处） | `assets/image/image_item_hd.xml`（`3166×1601` PNG，515 格） | 图集 | `90×90` RGBA | 原版 `ext="xxx"` 实读 PNG；无 `@2x` | 由 AG 用脚本将 97 张 200×200 高质量 Lanczos 缩为 `90×90`，打入 `image_ananke_equip_90.xml`（`ext="webp"`）并登记进 `image_resource.xml`（同属 UI 图集全局命名空间，**零改动原版 `image_item_hd.xml`**！） |
| **装备详情图（`EW6Gear_`）** | `EW6Gear_%u.png`（`ew:0x179eba0`） | `assets/image/image_ew6_gear_01.xml`（81 格）、`_02.xml`（36 格） | 图集（PNG） | `200×200` RGBA | 无 `@2x` | 同理可将 `EW6Gear_<26101..26197>.png` 映射到 `image_ananke_equip.xml`（复用同一张 200×200 图集坐标，0 重复像素占用！） |
| **技能图标（`Skill_`）** | `Skill_%d.png`（`ew:0x1d4f2c`, `0x2b6b58`, `0x2d4ac4`, `0x7236e8`） | `assets/image/image_skill_hd.xml`（`4092×3692` 863 格）、`image_skills49.xml`、`image_ew6_skills42.xml` 等（均在 `image_resource.xml`） | 图集 | `120×120` RGBA PNG/WebP | 无 `@2x` | 新建独立 `assets/image/image_ananke_skills.xml` + `.webp`（`120×120` × 97 枚仅需 `1024×1536` 或 `2048×1024`），在 `image_resource.xml` 增加 `<file name="image_ananke_skills.xml" ext="webp"/>`，**0 修改原版 22 MB `image_skill_hd.png`**！ |
| **国家徽章（`flag_`）** | `flag_%d.png`（`ew:0x17c9f4` 等 20+ 处） | **两处都必须登记！**(1) UI 层：`assets/image/image_flags_hd.xml`（`2930×630` PNG，973 格，由 `image_resource.xml` 加载）；(2) 战斗/战术地图层：**`assets/tacticalmap.xml`**（`5415×2836` PNG，976 格，由 `ew:0x24465c` 直接加载！） | 双图集 | `46×46` RGBA | 无 `@2x`（Gemini 另交 `256×256` 仅作高清留档或外围 UI 使用，游戏内旗帜实为 `46×46`） | UI 层可新建 `image_ananke_flags.xml` 注册进 `image_resource.xml`；**地图层必须同步写入 `tacticalmap.xml` + `tacticalmap.png`**（或用 `0x6f45c00` 同款链式追加 `tacticalmap_ananke.xml`），否则进战场/世界地图国家旗帜缺失！ |
| **兵种横卡（`unit_`）** | `image/units/unit_%d.png`（`ew:0x26df4c`, `0x2b7a60`, `0xdca3bc`, `0x7c5146c`） | 无需 XML 登记，按 `ArmySettings.json` 的 `Model` ID 直接按路径读取 | **独立单图** | `458×150` RGB（12.9 共 1,125 张：734 `.webp` + 391 `.png`） | 引擎 `0x1772cc` 自动把 `.png` 解析为 `.webp`；**无 `@2x`** | 放 `assets/image/units/unit_<400001..400038>.webp`（WebP q90 RGB，约 32 KB/张），写入 `runtime.gidx` (`flags=2`) |
| **将领静图头像（`generalphoto/`）** | `image/generalphoto/%s.png`（`ew:0x1d40e4` 等 20+ 处；`0x1dc9516` 支持 `.png`/`.webp`/`@2x.png`） | 无需 XML 登记，按 `GeneralSettings.json` 的 `Photo` 字段直接按路径读取 | **独立单图** | `560×560` RGBA（12.9 共 4,662 张：2,699 `.png` + 1,948 `.webp` + 15 `.pkm`） | 静态将领可转 `.webp`（均 82 KB）；动态将领必须保留 `.png` + **`@2x.png`**（`1120×1120`，12.9 现有 70 份 `@2x.png` 且 `0x1e9a354` 专门识别 `.png` 与 `@2x.png`） | 57 名纯静态将放 `assets/image/generalphoto/ananke_<ID>.webp`（或 `.png`）；40 名动态将按 N1.10 放 `ew7dyn_ananke_<ID>.png` + `@2x.png` |

**结论：能（所有 8 类素材的登记表、命名、双图集注意点与 `.webp`/`@2x` 规则已 100% 查实，均可在不改 `.so` 前提下接入）。**
理由：除 `flag_` 须同时写入 UI 图集与 `tacticalmap.xml`、以及动态将领静图须保留 `.png`/`@2x.png` 外，其余全部遵循 `image_resource.xml` 新增独立子图集或单图目录规则，零改动原版配置行。

---

### 16. 说话人头像（21 个）：对白引用机制与新头像 Id 分配

1. **对白引用头像的底层机制**（`assets/config/def_dialogues.xml` + `ew:0x185ebc`–`0x185fac` + `0x29d234`–`0x29d280`）：
   - `def_dialogues.xml` 每条对白格式为：
     ```xml
     <dialogue id="34000" commander="1225" textid="34000" left="1"/>
     ```
   - `0x185fa8` 读取 `commander` 属性作为整数 ID 存入对白结构体 `[x25]`。
   - 渲染对白界面时，引擎调用 `0x19c590(GeneralManager, commander_id)` 在 **`GeneralSettings.json`** 中按 `Id` 查找对应将领，取出其 `Photo` 字段拼接 `image/generalphoto/%s.png` 显示头像，同时取出 `Name` 显示发言人姓名（注：`def_dialogues.xml` 共有 3,038 个独立 `commander` ID，其中 1,877 个存在于 `GeneralSettings.json`，另 1,161 个为历史废弃/未启用关卡残留对白 ID；APK 内 `GeneralAvatarSettings.json` 仅为玩家个人资料可解锁头像列表，不用于战斗对白）。
2. **21 个新说话人（`lists/A3b_剧情说话人头像清单.csv`）的 Id 分配与接入做法**：
   - 核查 `GeneralSettings.json` 现有最大 `Id` 为 `58027`，ANANKE 正式将领占用 `59001`–`59097`（共 97 人）。
   - 为 21 名剧情说话人（欧律洛科斯、欧律玛科斯、卡尔基斯将领、…、巴利斯塔）在 `GeneralSettings.json` 中新增 **纯剧情 NPC 将领条目**：
     - **建议分配 Id 段：`59201`–`59221`**（紧邻 ANANKE 将领段，彻底避开原版 `103..58027`、海鸥/海豚及 97 正式将领 `59001..59097`）。
     - 设置 **`InShop: 0`、`InMuseum: 0`、`CanDismiss: 0`**（确保不会在酒馆刷出或污染将领图鉴）。
     - `Photo` 字段填对应短名 `ananke_spk_<短名>`，头像放 `assets/image/generalphoto/ananke_spk_<短名>.webp`（`560×560` RGBA）；对白表 `def_dialogues.xml` 中 `commander` 属性填 `59201`–`59221`。

**结论：能（通过 `GeneralSettings.json` 分配 `59201`–`59221` 非商店/非图鉴 NPC 条目即可零 `.so` 改动接入全部 21 个说话人头像）。**
理由：`ew:0x185fa8` 与 `0x29d240` 证实对白 `commander` 严格按整数 ID 查 `GeneralSettings.json` 取 `Photo` 加载 `image/generalphoto/%s.png`。

---

## 八、兵种模型（N1.17）

### 17. BILE 24fps 骨骼动画 `.bin` 可行性、原版套图集、`def_motion.xml` 与临时回退评估

反汇编与二进制实测证据：`ew:0x3c9330`–`0x3c9480`（BILE 解析器）、`ew:0x3c96e0`–`0x3c9840`（引擎内置 BILE 序列化器！）、`assets/soldier_407.bin`（`3,928,705` B）、`assets/anim_morale.bin`（`222,169` B）、`assets/config/def_motion.xml`（`850,571` B）。

#### (1) 骨骼动画 `.bin`（BILE，24fps）能不能自己生成？
- **能！** 引擎自身在 `ew:0x3c96e0`–`0x3c9840` 竟然保留了完整的 `BILE` v4 二进制写出代码，我们已将 `BILE` v4 格式**逐字节破译**并通过 `soldier_407.bin` 与 `anim_morale.bin` 双向验算到文件尾字节（`3928705/3928705`、`222169/222169` 零误差）：
  - **文件头（20 字节）**：`magic="BILE"` (4B) + `version=4` (u32) + `body_size` (u32) + `hdr_size=20` (u16) + `chunk_count=6` (u16) + `fps=24.0` (f32)。
  - **6 个平铺子块**：
    1. `BELE`：16B 头 + `N_elem × 44B`（每帧每个图元的 2D 仿射矩阵/平移/缩放/旋转/颜色 Alpha 状态）
    2. `BXDI`：16B 头 + `N_idx × 8B`（图元索引到 `BRTS` 部件名/贴图索引映射）
    3. `BMRF`：16B 头 + `N_frame × 8B`（帧表：每帧引用的 `BXDI` 起始与数量）
    4. `BYAL`：16B 头 + `N_layer × 8B`（图层表）
    5. `BMTI`：16B 头 + `N_motion × 56B`（时间轴/动作表：动作名在 `BRTS` 的偏移、起止帧与图层范围）
    6. `BRTS`：12B 头 + UTF-8 以 `\0` 结尾的字符串池（**同时保存动作名与全部部件去扩展名的精灵名**，如 `soldier_407.bin` 内含 `Attack@soldier_410` 与 `头盔_410`、`盾牌带阴影_410`、`马鞍带阴影_410` 等 222 个字符串，与 `soldier_407.xml` `<Image name="<stem>.png">` 逐名绑定！）。
- **结论**：技术上完全可以用 Python 编写 BILE v4 编译器，将 Gemini 的 2D 骨骼部件 + 关键帧（待机/移动/攻击/受击/死亡）插值编译为合法的 `.bin` + `.xml` + `.webp`，**零 `.so` 改动**。但工作量主要在**动画动作设计与调优**（每个兵种最多 11 类动作，手写通用步/骑/船程序化骨骼动画模板需仔细调校，38 个兵种按原型归类为步兵/长矛方阵/重骑/弓骑/战车/战象/战船约 6–8 套骨骼模板可大幅降本）。

#### (2) 能不能把原版 `.bin` 动画直接套上新图集？部件名与部件数怎样匹配？
- **能（受约束的套壳路线，工作量最低但有尺寸锚点硬约束）**：
  - 因为 `BRTS` 按**部件名（去 `.png`）**绑定 `<res>.xml` 中的 `<Image name="<stem>.png">`，且 `BELE` 里的 44B 变换矩阵已经按原部件的尺寸 `(w, h)` 与锚点 `(refx, refy)` 烘焙好（正如 `.agents/rules/03-assets-bile-and-spine.md` 第 1 条所强调：改动原部件矩形 `w/h` 会破坏骨骼锚点对齐）：
  - **两种套图集方式**：
    - **方式 2a（严格等寸替换图集）**：复制最接近原版兵种的 `.bin` 与 `.xml` 重命名为 `ananke_soldier_<N>.bin/.xml`，新图集按原 `.xml` 每个部件的同名、同宽高矩形（透明留白对齐原锚点）逐件重绘换皮。零动作编写成本，但要求 Gemini 部件拆分严格对照参考原版兵种的部件表（100–230 件含光效帧，对美术拆件约束极重）。
    - **方式 2b（程序化新建简化骨骼 `.bin`）**：按 Gemini 实际交付的 15–30 件干净部件（头、躯干、四肢、盾、矛、披风、马段、船体/桨/帆），用 Python 按 24fps 骨骼 FK 曲线直接生成全新 BILE v4 `.bin`（例如步兵模板 1 套可批量套用到所有重步/轻步，只需换部件图集与转轴表）。**综合美术与工程性价比远高于强行凑 200 件原版拆件！**

#### (3) `def_motion.xml` 的 11 类动作登记与 `ArmySettings.Model` 临时指向做法
- **`def_motion.xml` 登记**：12.9 共含 `assets/config/def_motion.xml`（主表，850 KB）、`def_motion54.xml`、`def_motion76.xml`（均由 `ew:0x184790` 加载）。每个兵种新增一条 `<Unit name="..." res="ananke_soldier_<N>" strike="矛受击" dir="1" x="0" y="0" scale="0.06">`（`scale` 依图集分辨率调整），内部登记 11 类动作 `<Motion name="<BMTI名>" type="standby|ready|random|move|attack|hurt|die" [at="..."] [effect="..."]/>`（12.9 原版实测共 16 种 `type`，常规兵种 11 项为 `standby`×1、`ready`×2、`random`×2、`move`×1、`attack`×2、`hurt`×1、`die`×2；若试点阶段仅做待机/移动/攻击 3 动作，其余 `ready`/`random`/`hurt` 可复用 `standby`，`die` 用淡出/倒地关键帧过渡）。
- **`ArmySettings.json` `Model` 临时回退**：在自制模型尚未铺开前，`ArmySettings.json` 的 `Model`（及对应兵种动作映射）直接指向外形最接近的 12.9 原版古代/中世纪早期 `soldier_<N>`（如长矛方阵暂借原版长枪步兵、古战船暂借原版桨帆战船），同时兵种横卡仍使用独立 `assets/image/units/unit_<400001..400038>.webp`，**零 `.so` 改动、完全稳定可玩**。

**结论：能（BILE v4 6 块二进制格式已 100% 破译，既能用 Python 生成全新 24fps `.bin`、也能套用原版 `.bin`，且支持 `ArmySettings.Model` 临时指向原版兵模无缝过渡）。**
理由：从引擎 `ew:0x3c9330`（读）与 `0x3c96e0`（写）完整恢复 BILE v4 全部 6 个数据块，试点（N8）拿到 Gemini 3 套部件后，可直接验证「自建简化骨骼 BILE 模板（方式 2b）」vs「套原版 `.bin`（方式 2a）」的离线渲染效果再交 Lucian 定路线。

---

## 九、新机制界面（N1.18）

### 18. 飘字、命中特效、状态图标，以及「朝向指示」与「背后 3 格」高亮战场层绘制可行性

反汇编与脚本证据：`assets/anim_morale.xml`、`assets/anim_morale.bin`、`assets/anim_strike.xml`、`assets/config/def_effectsanim.xml`、`assets/json/BuffDisplaySettings.json`、`assets/json/ew7_visuals/BuffVisualSettings.json`、`assets/battleres_hd.xml`、`vendor/engine_baseline_12.9/assets/lua/gs_greenbox.lua`、`vendor/engine_baseline_12.9/ANANKE_新效果类型引擎核查.md`、`ew:0x1e25c0`–`0x1e26c8`、`ew:0x1e95068`–`0x1e95b68`。

#### (1) 飘字、命中特效、状态图标（全部 0 `.so` 改动即可接入！）
1. **飘字（击退、撞击、背击、追击，4 组）**：
   - 原版 `Miss` 机制实证：`assets/config/def_effectsanim.xml` 定义 `<EffectsAnimation name="Miss"><List type="animation"><animation res="anim_morale" name="miss动画" at="0.0" x="0" y="0" hscale="1.0" vscale="1.0" sound="sfx_miss.wav"/></List></EffectsAnimation>`，驱动 BILE 动画 `anim_morale.bin` + `anim_morale.xml`（含 `miss元件1.png`、`miss元件2.png`）。
   - **ANANKE 接入法（不污染原版 `anim_morale`）**：将 Gemini 的 4 组飘字（各 6–8 帧弹出序列）打包为独立 BILE 资源 **`assets/ananke_fx_float.bin` + `.xml` + `.webp`**（用 N1.17 同套 BILE v4 生成器按 24fps 编出 4 条时间轴 `Ananke_Knockback` / `Ananke_Impact` / `Ananke_Backstab` / `Ananke_Pursuit`），在 `assets/config/def_effectsanim.xml` 追加 4 条 `<EffectsAnimation>`，由工单 03 的 Lua 规则在触发点直接调用原版内置桥接函数 **`Lua_CEntityFightAddBuffEffectAnim(map, area, "Ananke_Knockback")`**（已在 `gs_greenbox.lua` 中多处实战调用，如 `'Caracole46_Cast'`）。
2. **命中特效（击退尘迹、撞击冲击波、追击刀光，3 组 8–12 帧 24fps）**：
   - 同理打包为独立 BILE 资源 **`assets/ananke_fx_hit.bin` + `.xml` + `.webp`**（不改动原版 80 KB `anim_strike.xml`），在 `def_effectsanim.xml` 追加 3 条 `<EffectsAnimation>`，由 Lua 在击退/撞击/追击命中瞬间调用 `Lua_CEntityFightAddBuffEffectAnim(map, targetArea, animName)` 播放。
3. **状态图标（4 枚 `46×46` RGBA：「无法被击退」「海域撤退不受追击」「背击加成」「追击」）**：
   - 打包为新 UI 图集 **`assets/image/image_ananke_state.xml` + `.webp`**（46×46 对标 `image_ew6_state07.xml` 的 `E6S07_*.png` 与 `image_ew6_active06_state.xml` 的 `E6E7State_*.png`），登记入 `assets/image_resource.xml`。
   - 在 `assets/json/BuffDisplaySettings.json` 中为 4 个新 Buff ID 配置 `Icon` 与 `UnitIcon` 指向对应精灵名（`UnitShow: true` 即可自动在部队头顶状态栏与详情面板显示，零 `.so` 改动）。

#### (2) 「朝向指示」与「背后 3 格」高亮 —— 战场层绘制查证与实测单格尺寸
1. **实测战场单格尺寸（答复 Gemini X3）**：
   - 核查 `assets/battleres_hd.xml`（全部 101 项精灵）：单格高亮框 **`boundary_inner.png` 实测为 `122 × 126` 像素（`refx="61" refy="63"`）**，外圈框 `boundary_outer.png` 为 `218 × 222`（`refx="109" refy="111"`）；攻击指示箭头 `target_arrow.png` 为 `72 × 133`（`refx="38" refy="146"`）。
   - Gemini X3 暂按 `128 × 128` 透明底出「背后 3 格高亮格」，与实测单格 `122 × 126` 仅差 2–6 px（~3%），**直接可用或按 122×126 精确裁切对齐，无须返工重画**！
2. **能不能在战场层绘制「朝向指示」与「背后 3 格」高亮？**
   - **纯资产 + Lua（不改 `.so`）**：**不能完整做到**。
     - 查证 `vendor/engine_baseline_12.9/assets/lua/gs_Luafuntion.json` 与 `gs_greenbox.lua` 全部注册 API：Lua 层**没有任何**绘制自定义旋转纹理、自定义六边形高亮集合或悬停/选中格子覆层的渲染接口；原版引擎本身也没有单位朝向概念（`ANANKE_新效果类型引擎核查.md` L77 亦已明示）。
     - 唯一勉强不改 `.so` 的曲线思路是把 6 个方向静态箭头做成 6 条不同 ID 的 `BuffVisualSettings.json` 脚底特效并给每个存活单位挂对应朝向 Buff——但这只能画单位脚底方向，会污染所有单位的 Buff 列表，且**绝对画不出选中/攻击预览时的「背后 3 格」动态高亮**。
   - **允许在 `libeuropean-war-6w.so` 加一个轻量地图覆层渲染钩子（与 12.9 原版 `seg92` `ew7_visuals` 及 `seg171` `0x61001bc` 浮桥渲染钩子完全同架构）**：**完全能做到！**
     - 查证 `ew:0x1e25c0`–`0x1e26c8`（战场边界/格子高亮渲染器）与 `ew:0x61001bc`–`0x6100288`（在 `0x1f3984` 地图建筑/单位层插入绘制自定义方向精灵 `ew6_bridge_0..3.png`，调用 `0x3cfe68` 设置旋转/颜色 + `0x3cff2c` 在格子坐标 `(s8, s9)` 绘制）：
     - 只需挂接 1 处地图格子渲染回调 + 1 处单位覆层渲染回调，读取工单 03 维护的「单位朝向 `dir ∈ [0..5]`」表：
       1. 在每个存活单位脚底用 `0x3cfe68`（旋转角 `dir * 60°`）+ `0x3cff2c` 绘制半透明 `ananke_facing_arrow.png`（`128×128`）；
       2. 当玩家选中我方部队或点选/查看目标部队时，取目标单位背后 3 个相邻六边形格 `(dir+2)%6`、`(dir+3)%6`、`(dir+4)%6` 的坐标，绘制半透明 `ananke_rear_hex.png`（匹配 `122×126` 格中心）。

**结论：不能（飘字/命中特效/状态图标可零 `.so` 改动全部接入；但「朝向指示」与「背后 3 格」高亮在不改 `.so` 下不能做到，获批轻量 `.so` 地图覆层钩子后完全能做到）。**
理由：Lua 侧仅暴露 `Lua_CEntityFightAddBuffEffectAnim`（足够驱动飘字与命中特效）而无自定义格子高亮/旋转精灵渲染 API；但 `ew:0x1e25c0` 与 `0x61001bc` 证实引擎地图层可直接用 `0x3cfe68`/`0x3cff2c` 绘制旋转箭头与 `122×126` 六边形高亮贴图。

---

## 十、待 Lucian 拍板的 5 项决策汇总（等回复「可以动手」后执行 Phase 1）

按工单 N0 通用规则第 2 条（「不改 so，除非 N1 的报告写明不改 so 做不到，并且 Lucian 同意」）与 N13 第 5 条，以下 5 项需要 Lucian 拍板定夺：

| 决策号 | 对应条目 | 现状瓶颈（已由代码证伪/证实） | 推荐方案（需批准的改动范围） | 备选方案 |
|---|---|---|---|---|
| **D1** | N1.1–N1.5 主菜单循环视频 | 原版 12.9 **无任何视频播放能力**且写死单背景，不改 Java/`.so` 无法播放 14 套 MP4 | **推荐路线 A**：Java 层在 `ecGLSurfaceView` 下置 `TextureView`+`MediaPlayer` 硬解，`.so` 加极小钩子通知主菜单进出/清屏 alpha=0，全兼容 Gemini 规格并留首帧静图回退 | 路线 B（GL `SurfaceTexture` OES 流，改 `.so` 略重）；或退回单静图（违背 A1，不建议） |
| **D2** | N1.3 主菜单 Logo 安全区校准 | `img_title` 在 16:9 实占 `53%×37.2%`（4:3 下折算占原视频 `58%` 宽），超出 Gemini V4「40%×33%」 | **二选一**：**(a)** 在 `layout.xml` 将 `form_main` 的 `img_title` 设为 `scale="0.75"`（不改贴图，立刻严丝合缝落进 40%×33%）；或 **(b)** 保持 1:1 大小，给 Gemini 发补充单将 V4 扩至 `53%×40%` | — |
| **D3** | N1.10–N1.11 动态头像方案 | 12.9 **已废止序列图播放**（`0x1e97680` 0 调用），唯一运行 `EW7MESH1` `.mesh` 且须以 `ew7dyn_` 开头；剩余 84 槽够放 40 人 | **推荐路线 1 + 方案 A（0 `.so` 改动）**：Python 直接把 Gemini 分层部件+动作表编译为原生 `EW7MESH1` `.mesh`，40 人 `Photo="ew7dyn_ananke_<ID>"`、`PortraitVisualSettings.Id=69001..69040`（零撞海鸥/海豚），先跑通 3 人试点 | 方案 B（照原版另开 40 个独立「动态·X」皮肤将领）；均无需改 `.so` |
| **D4** | N1.13–N1.14 城镇外观村镇簇 | `buildings_hd`（城市 L1–L6/村/田 64 张）**0 `.so` 改动即可用 `Style=17..24`**；但城郊村镇簇 `houses.png`（120 张）被 `seg92` **四处硬限封死**（`Style 1..5`、128 条、1024px、`1/1024`） | **推荐**：批准对 `seg92` 打约 10 条指令的极小 `.so` 补丁（解锁 512 条 + `2048×2048` + `Style 17..24 → 6..13`），8 套城镇与村镇簇 100% 原汁原味实装 | 不改 `.so`：只接入 64 张城市/村/田，城郊村镇簇全退回原版风格 1（欧洲屋群，会穿帮） |
| **D5** | N1.18 朝向指示与背后 3 格高亮 | 飘字/特效/状态图标 **0 `.so` 改动全可接入**；但 Lua 无战场层旋转贴图与自定义格高亮 API | **推荐**：批准与工单 03 朝向模块联动，在 `libeuropean-war-6w.so` 地图层加 1 个轻量渲染覆层钩子（复用 `0x3cfe68`/`0x3cff2c` 绘制旋转朝向箭头 + `122×126` 背后 3 格高亮） | 不改 `.so`：仅接入飘字/命中特效/状态图标，放弃战场朝向箭头与背后 3 格高亮 |

*(附记：D1 若通过，请顺便确认主菜单 14 套切换策略倾向「每次回主菜单按时代随机」还是「跟随最近游玩剧本时代，首次启动随机」；D4 城市图集是否倾向「扩充现有 `buildings_hd.png`」或「链式挂接独立 `buildings_ananke_hd.xml`」)*

---

## 十一、N12.4 Phase 0 逐项自检表

| 项目 | 对应本单条目 | 证据文件和行号 / 地址 | 结论 |
|---|---|---|---|
| 主菜单视频播放能力与三条路线评估 | N1.1 | `reports/ag04_evidence/129_classes_easytech_view.txt` (`0x5f48f0`), `129_classes4_dexdump.txt` (`0x00b39e`, `0x00b718`), `129_ew_allseg_xrefs.txt` | 通过 |
| 视频生命周期、静音回退与内存/CPU 估算 | N1.2 | `reports/ag04_evidence/129_classes_easytech_view.txt` (`EW6Activity`), `129_main_menu_disasm.txt` (`0x254148`); 低端机真机功耗待 Phase 1 实测 | 通过 |
| `form_main` 画布、1477:1000 裁切与 V4/V5/V6 安全区校准 | N1.3 | `reports/ag04_evidence/129_form_main.xml` (L1–L60), `129_screen_init_disasm.txt` (`0x1dcb8c`–`0x1dcce4`), `129_main_menu_disasm.txt` (`0x2541a4`–`0x2543c0`) | 通过 |
| 14 套主菜单与 31+2 原版槽位 + 10 前传剧本对应 | N1.4 | `reports/ag04_evidence/129_main_menu_disasm.txt` (`0x254148`), `vendor/stock/ttzl12.9_stock.apk` (`ConquerSettings.json` 33 条) | 通过 |
| 主菜单视频总结论、替代方案与待决清单 | N1.5 | 本报告第 5 节与第 10 节（D1–D2） | 通过 |
| `img_title` 加载文件、语言分支与简中实载核查 | N1.6 | `reports/ag04_evidence/129_main_menu_disasm.txt` (`0x254324`–`0x254394`, `0x278dec`–`0x278e6c`), `129_layout.xml` (`form_android_login`/`form_main`/`form_loading`) | 通过 |
| `ananke_title_lockup_763x351.png` 替换改动面与校验影响 | N1.7 | `reports/ag04_evidence/129_libew6guard_core_disasm.txt` (`0x8238`–`0x8334`), `129_main_menu_disasm.txt` (`0x254360`) | 通过 |
| `EW6GRD1` / `runtime.gidx` 策略、图集格式与 4 GiB 上限 | N1.8 | `reports/ag04_evidence/129_libew6guard_core_disasm.txt` (`0x8050`–`0x84b0`, `0x8c20`), `129_image_resource.xml` (L1–L44) | 通过 |
| APK 增量分项定量估算表 | N1.9 | `reports/ag04_evidence/129_ag04_metrics_dump.json` (L1–L110) | 通过 |
| 原版动态头像实现、`EW7MESH1`、序列图现状与 `59001/59002` 撞号核查 | N1.10 | `reports/ag04_evidence/129_seg92_dyn_portraits_disasm.txt`, `129_seg92_mesh_and_animals_disasm.txt`, `129_ew7mesh1_parser_disasm.txt`, `129_dyn_portrait_complete_disasm.txt` | 通过 |
| 动态头像编译路线评估与 3 人试点可行性 | N1.11 | `reports/ag04_evidence/129_dyn_portrait_complete_disasm.txt` (`0x1e9a264`–`0x1e9bf84`), `vendor/ag04_refs/ref_pack/.../lists/A13_动态头像清单.csv` | 通过 |
| 战役横幅 `BeginningImageId`/`VictoryImageId` 登记、缩放与叠字 | N1.12 | `reports/ag04_evidence/129_campaign_banners_disasm.txt` (`0x28cbd4`, `0x28ce7c`), `129_seg4_campaign_banner_disasm.txt` (`0x176d1e4`–`0x176d2fc`), `129_layout.xml` (`campaign_story_screen`, `bg_img_stage`) | 通过 |
| 城镇外观两套机制、4 处 `.so` 硬限、图集空间与锚点语义 | N1.13 | `reports/ag04_evidence/129_buildings_disasm.txt` (`0x1fa8a0`–`0x1fa94c`), `129_buildings_hd.xml`, `129_seg92_towns_disasm.txt` (`0x1e9dc78`–`0x1e9de38`), `129_seg92_towns_uv_disasm.txt` (`0x1e9d4ec`, `0x1e9d6f4`) | 通过 |
| 8 套城镇风格编号与古代政权挂接方案 | N1.14 | `vendor/ag04_refs/ref_pack/.../lists/A12_城镇风格清单.csv` (L1–L10), `129_buildings_disasm.txt` | 通过 |
| 装备/技能/国旗/兵种卡/将领头像登记规范 | N1.15 | `reports/ag04_evidence/129_image_resource.xml` (L1–L44), `129_ew_allseg_xrefs.txt` | 通过 |
| 21 个说话人头像引用机制与 ID 分配（`59201`–`59221`） | N1.16 | `ew:0x185ebc`–`0x185fac` (`def_dialogues.xml`), `ew:0x29d234`–`0x29d280`, `lists/A3b_剧情说话人头像清单.csv` | 通过 |
| BILE 24fps `.bin` 6 块格式、套图集、`def_motion.xml` 与临时回退 | N1.17 | `ew:0x3c9330`–`0x3c9480` & `0x3c96e0`–`0x3c9840`, `assets/soldier_407.bin` (6 块全验), `assets/config/def_motion.xml` | 通过 |
| 飘字/特效/状态图标与朝向/背后 3 格战场层绘制评估 | N1.18 | `assets/anim_morale.xml`, `assets/config/def_effectsanim.xml`, `assets/battleres_hd.xml` (`boundary_inner.png` 122×126), `gs_greenbox.lua`, `ew:0x1e25c0`, `0x61001bc` | 通过 |
