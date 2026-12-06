# Suno 分享链接／歌单零额度提取与自动归档说明

针对 Suno 每月下载次数限制，工程采用 **“分享链接／公开歌单 → 提取底层播放流 CDN → 自动按英文标题归档命名”** 方案，**全程 0 次消耗每月下载配额**。

## 最省事操作流（无需一首首复制链接！）

1. 在 Suno 中生成完曲目后（或由浏览器代理自动填卡生成后），在 Suno 里新建一个播放列表（Playlist），例如 `ANANKE` 或 `BELLUM 1618`，把生成的两版（A/B）全部拉进这个歌单，将歌单权限设为 **Public（公开）**，只复制 **1 条歌单分享链接**（形如 `https://suno.com/playlist/<uuid>`）。
   - *注：如果只是零散几首单曲，也可以直接复制单曲分享链接 `https://suno.com/s/xxx` 或 `https://suno.com/song/<uuid>`，支持多条链接混输。*
2. 在 **Google Antigravity**（或有外网环境的 Codex／本地电脑终端）运行内置提取脚本：

```bash
# 提取为 320kbps MP3（需环境已装 ffmpeg）并自动按英文曲名映射为 menu_epic_A.mp3 / menu_epic_B.mp3：
python3 tools/extract_suno_share.py \
  "https://suno.com/playlist/你的歌单ID" \
  --cards 曲目参数.json \
  --out assets/audio_raw

# 或者保留 Suno 原生无二次有损转码的 Opus (.m4a) 母带流（无需转码损耗，Godot 4 与 ffmpeg 后期裁切直接可读）：
python3 tools/extract_suno_share.py \
  "https://suno.com/playlist/你的歌单ID" \
  --cards 曲目参数.json \
  --keep-m4a \
  --out assets/audio_raw
```

3. 脚本会自动翻页读取歌单全部曲目，从 `cdn1.suno.ai` 拉取播放流，识别英文歌曲标题（如 `ANANKE - Bay of Ilium`、`BELLUM 1618 - Fog at Lutzen`），按出现顺序自动重命名为 `menu_epic_A`、`menu_epic_B` 并生成 `suno_extraction_manifest.json` 校验清单，直接交后续响度统一与无缝循环裁切管线接入游戏。
