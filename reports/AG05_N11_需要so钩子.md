# AG05 N11.4：主菜单循环视频所需最小 `.so` 钩子上报方案（只读设计，未修改 `.so`）

> **合规声明（严格执行 N4 与 N11.4）**：因 `reports/AG05_N11_不改so可行性.md` 查实第 1 步（主菜单进出判定）与第 4 步（`glClearColor` Alpha 污染及未分离 `glBlendFunc` 预乘合成泛白）在不改 `.so` 下结论为 **「不能」**，现按 N11.4 立即停止主菜单视频编码、**绝不触碰 `libeuropean-war-6w.so`**，在此提交精确阻塞证据与最小 `.so` 钩子设计（含备选路线 B），静候 Lucian 审阅回复。

---

## 1. 哪几步不改 `.so` 做不到及硬证据摘要

1. **第 1 步（进出主菜单通知）：`begin.mp3` 在无切歌子界面完全失灵**
   - **证据**：`reports/ag05_evidence/N11_2_menu_audio_gl_save_disasm.txt:118-243`（`CSoundSystem::PlayMusic` `ew:0x00242b68..0x00242d5c`）。
   - 从 `form_main` 进入全屏 **`form_gallery`（元老院/入侵/列传/挑战）**、`lg_panel` / `lc_cover_panel`、`form_agreement` 等不切歌界面时，原生层 **0 次调用 `PlayMusic`/`StopMusic`**（Java 不知道已离开主菜单）；返回 `form_main` 时，`0x00242d14..0x00242d30` 因 `m_currentMusicPath == "audio/begin.mp3"` 直接早退（Java 也收不到重入事件）。且 `.so` 无其他 UI 切换 JNI 回调。
2. **第 4 步（透明清屏与混合公式）：`CGOverlay` 永久把清屏 Alpha 置 `1.0` + `glBlendFunc` 无 Alpha 分离导致 UI 严重泛白**
   - **证据 A（清屏污染）**：`reports/ag05_evidence/N11_2_menu_audio_gl_save_disasm.txt:289-295,320-346`。`CRenderSystem::BeginFrame`（`ew:0x0016e070`）每帧只调 `glClear(0x4000)` 不重设 `glClearColor`，而 `CGOverlay`（`ew:0x017a0a60`、`0x017a0b68`）调用 `glClearColor(0, 0, 0, 1.0f)` 后从不还原为 `0.0f`，一旦触发即将整个 GL 层永久清成不透明黑底。
   - **证据 B（混合泛白）**：`reports/ag05_evidence/N11_2_menu_audio_gl_save_disasm.txt:280-283,297-318` 与 `reports/offline/AG05_N11_blend_mad_report.txt:1-38`、`reports/offline/AG05_N11_blend_compare.png`。引擎未导入 `glBlendFuncSeparate`，固定使用 `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`，写入 $\alpha_{fb} = \alpha_s^2$，经 Android SurfaceFlinger 预乘合成后在 14 套首帧上造成半透明按钮区平均 **`MAD = 37.994 / 255`**（最高 `57.360 / 255`，单像素偏差 `+94.33 / 255`）的明显发白透底，Java 侧无法按像素修正。

---

## 2. 推荐方案（路线 A 最小 `.so` 钩子设计：不碰游戏逻辑，仅 3 处单指令跳板）

若获批在路线 A（Java 层 `SurfaceView`/`TextureView` + `MediaPlayer` 硬解）上打最小 `.so` 钩子，仅需 **3 处 4 字节分支跳板（共改原始代码区 12 字节）** + 跳入已核验全零的可执行段代码洞（例如 `PT_LOAD[92]` `VA 0x01e5e2bc..0x01e6c000`，`56,644` B 全零，与 N5/N6/N7 洞完全隔离）：

| 子钩点 | 挂载位置（VA / 文件偏移） | 原指令（4 字节） | 改动字节与最小职责 | 不影响 `.so` 其他部分的论证 |
|---|---|---|---|---|
| **H1：当前顶层 Form 与最近剧本通知** | `CSceneManager` 顶层场景切换完成处 / `CSceneMain::OnEnter`（`ew:0x00254320` `bl #0x16e4000`）与 `CSceneMain` 离开/覆盖回调（或 `CApp::Render` `ew:0x001dd3ec` 每帧首读取当前活跃顶层 `Form` 指针并与上一帧比对变化） | 在 `ew:0x001dd3ec`（文件偏移 `0x001dd3ec`）：`97fb4321`（`bl #0x16e070` `BeginFrame`） | 改为 `bl <cave_menu_sync>`：检查当前活跃主场景是否为 `form_main`（且 `lg_panel` / `lc_cover_panel` 未全屏打开），仅在**状态布尔值发生 `0↔1` 翻转或 `BattleMode/BattleIdent` 变化时**向全局/JNI 发出 1 次通知，随后照常调用 `0x0016e070`（`BeginFrame`） | 与 **H2 合并共享同一个 `bl` 跳板**（实际只占 `0x001dd3ec` **1 处 4 字节**！），常态每帧仅 3 条寄存器读取比较，不改任何 UI/战斗状态 |
| **H2：主菜单期清屏 Alpha=0 保护** | 与 H1 共用 `ew:0x001dd3ec`（无需第 2 个钩点！） | 同上 `97fb4321` | 在 `<cave_menu_sync>` 调用 `0x0016e070` **之前**：若当前处于 `form_main` 视频激活态，调用 `glClearColor(0.0f, 0.0f, 0.0f, 0.0f)`（`ew:0x00160400`）；若离开 `form_main`，调用 `glClearColor(0.0f, 0.0f, 0.0f, 1.0f)` 保证非主菜单界面 100% 不透明 | 非主菜单场景显式锁死 `alpha = 1.0f`，彻底杜绝战斗/选国/剧情页出现任何半透明穿透隐患 |
| **H3：主菜单期分离 Alpha 混合** | `CRenderSystem::SetBlendMode` 常规混合分支 `ew:0x0016e318`（文件偏移 `0x0016e318`） | `97ffb2c2`（`bl #0x15ae20` `glBlendFunc(0x302, 0x303)`） | 改为 `bl <cave_blend_sep>`：首次通过 `eglGetProcAddress` / `dlsym(RTLD_DEFAULT, "glBlendFuncSeparate")` 解析 GLES2 标准函数指针；当处于 `form_main` 时调用 `glBlendFuncSeparate(0x0302, 0x0303, 0x0001, 0x0303)`（使 $\alpha_{fb} = \alpha_s$，MAD 降为 **`0.000`**！）；非 `form_main` 时原封不动调用 `glBlendFunc(0x0302, 0x0303)` | 非主菜单界面 100% 走原版 `glBlendFunc(0x0302, 0x0303)`，连 1 个混合参数都不变；回退时只需还原 `0x001dd3ec` 与 `0x0016e318` 共 **8 字节**即可回到基线 MD5 |

> **极简替代实现（连 `dlsym("glBlendFuncSeparate")` 也可放在 Java/EGL 或 C 代码洞）**：合并 H1+H2 后，整个 `.so` 实际仅需在 `0x001dd3ec`（4B）和 `0x0016e318`（4B）改 **合计 8 字节**，代码洞总量 `< 160` 字节，完全满足 N4 的单补丁独立回退与 `unicorn` 1000+ 例回归验证要求。

---

## 3. 备选方案：路线 B（GL `SurfaceTexture` 外部 OES 纹理直接画进 `img_background`）

按 N11.4 要求将路线 B 列为备选对照：
- **原理**：不把 `ecGLSurfaceView` 改成 `TRANSLUCENT`（保持原版不透明 RGB Surface，彻底绕开 SurfaceFlinger 预乘合成与 `CGOverlay` Z 序/`glClearColor` 问题），而是在 GL 线程创建 `GL_TEXTURE_EXTERNAL_OES` 纹理与 Java `SurfaceTexture` 交给 `MediaPlayer` 解码；`.so` 在渲染 `form_main` 的 `img_background` 时执行 `updateTexImage()` 并用 `#extension GL_OES_EGL_image_external : require` 着色器直接把视频帧当背景贴图画出来。
- **对比路线 A + 8 字节最小钩子**：
  - 路线 B 优点：单 Surface 渲染，无双层 Surface Z 序问题，且无需关心 `glClearColor` 或 SurfaceFlinger 预乘 Alpha；
  - 路线 B 缺点：需在 `.so` 内编译/挂载自定义 OES Fragment Shader、维护 EGL Context 重建时的纹理 ID 重新绑定，并拦截 `ecSprite::Render` 对 `img_background` 的着色器切换，`.so` 代码洞体积（~600–900 字节）与 GL 状态机耦合度高于路线 A 的 8 字节跳板。

---

## 4. 待 Lucian 回复确认事项

请在审阅本报告与 `reports/AG05_N11_不改so可行性.md` 后指示：
1. 是否批准为 N11 主菜单循环视频启用第 2 节的 **路线 A 最小 `.so` 钩子（`0x001dd3ec` + `0x0016e318` 共 8 字节跳板，纳入 N4 统一流水线与回退校验）**？
2. 或改选 **路线 B（GL `SurfaceTexture` OES 纹理）** / 暂不启用视频仅用 14 套静图？

在收到明确回复前，工程侧保持 `libeuropean-war-6w.so` 零主菜单改动。
