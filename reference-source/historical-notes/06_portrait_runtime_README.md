# Crownless 2.9.30 动态立绘交接

本次使用交接目录定稿的 65001 至 65025，共 25 套。65001 至 65024 走原有将领和皮肤商店规则。65025 隶属 10446，保留纪念收藏身份，在皮肤图鉴可选择其动态大图。小卡缩略图仍使用已提供的普通与高清静态图。25 套的动作、正式画布和高清图集均保留交接素材原件。

引擎的将领详情使用 `img_general` 的 `ew6_portrait_fit` 容器，皮肤商店使用 `img_skin_00`，图鉴使用 `wardrobe_preview`。注册表在 `assets/data/ew7_visuals`、`assets/json/ew7_visuals` 和 `assets/crownless/raven` 各有一处。构建用的 `integration/media.py` 负责三处注册及 100 个原件。后续修改人物时须同时核对皮肤所属将领、既有存档中的使用状态及图鉴获取方式。

## 小屏与不同硬件

此批高清纹理宽 2048 像素，高 2304 至 3776 像素。每份纹理有六个等比降采样文件，位于 `assets/ew7_visuals/source/spine/l1` 至 `l6`。游戏加载这 25 个特定图集时查询 `GL_MAX_TEXTURE_SIZE`，选择能容纳的最清晰版本。GPU 使用所选 PNG 的实际纹理尺寸，人物动作继续使用原画布和归一化贴图坐标。正式原图仍用于能完整装入的设备。小图分别使用各自资源路径，交给引擎管理缓存及销毁。

鲍德温四世 65002 的新画布为 560×600。旧图鉴仍记录为 560×560，须保留本次尺寸修正。图鉴屏幕从双列变单列或恢复双列时，按当前将领重新算页码。若当前将领已被筛选掉，沿用游戏原有的回退。正式旧档和玩家诊断样本的皮肤保存格式仍为 SKN2 第 4 版。

## 开发复验

以下命令在工程根目录运行。`PROJECT` 指同一正式工程 ZIP，`CAND` 指开发候选根目录，`GAME` 指合编的 `libeuropean-war-6w.so`，`OLD_SAVE` 和 `DIAGNOSTIC` 分别指正式旧存档 ZIP 和玩家运行诊断 ZIP。先将命令中的变量指向实际文件。原生回归直接从正式工程中读取既有 QA 脚本。

```sh
python -B integration/portrait_runtime/native_draw.py "$PROJECT" "$GAME" "$CAND" "$CAND/qa/portrait-cmp-draw.json"
python -B integration/portrait_runtime/hardware_test.py "$PROJECT" "$GAME" "$CAND" "$CAND/add/assets" "$CAND/qa/portrait-texture-hardware.json"
python -B integration/portrait_runtime/cache_test.py "$PROJECT" "$GAME" "$CAND" "$CAND/qa/portrait-texture-cache.json"
python -B integration/portrait_runtime/gallery_test.py "$PROJECT" "$GAME" "$CAND" "$CAND/qa/portrait-gallery-routes.json" "$OLD_SAVE" "$DIAGNOSTIC"
python -B integration/portrait_runtime/gallery_entries.py "$PROJECT" "$GAME" "$CAND" "$DIAGNOSTIC" "$CAND/qa/portrait-gallery-form-entries.json"
python -B integration/portrait_runtime/package_paths.py "$CAND" "$CAND/qa/portrait-distribution-paths.json"
python -B integration/portrait_runtime/visible_motion.py "$PROJECT" "$GAME" "$CAND" "$CAND/qa/portrait-visible-motion.json"
```

`texture_variants.py source` 把现有的 `texture149.c` 和 25 张图集尺寸绑定到正常纹理入口，`texture_variants.py assets` 从原图生成各档小图。`gallery_ratio.py` 只改旧目录中有差异的画布尺寸，`gallery_resize.py` 将翻页修复增量应用到当前 `skin_catalog2926.inc`。写回源文件前使用各脚本的 `--help` 查看输入与输出位置。

绘制与图鉴回归在项目的 ARM64 游戏代码上执行。纹理上限测试以设备能力夹具覆盖各档限制。像素可见性使用原工程的参考光栅器读取真实绘制提交。Android 实体设备上的帧率、耗电和驱动兼容性需实际设备运行记录。
