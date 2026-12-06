#!/usr/bin/env python3
"""
Suno Share-Link & Playlist Direct Audio Extractor (Zero Monthly Download Quota)
Supports:
  - Short share links:    https://suno.com/s/<short_id>
  - Direct song links:    https://suno.com/song/<uuid>
  - Public playlist URLs: https://suno.com/playlist/<uuid> (auto-paginates all pages)
  - Batch link text file: --links-file urls.txt
  - Pre-flight verify:    --verify-cards (校验 54 张卡与 14 套时代主菜单配对完整性)
"""
import argparse
import html
import json
import re
import shutil
import subprocess
import time
import urllib.error
import urllib.request
from collections import defaultdict
from pathlib import Path

UUID_RE = re.compile(r'[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}')
OG_AUDIO_RE = re.compile(r'<meta[^>]+property=["\']og:audio["\'][^>]+content=["\']([^"\']+)["\']', re.I)
OG_TITLE_RE = re.compile(r'<meta[^>]+property=["\']og:title["\'][^>]+content=["\']([^"\']+)["\']', re.I)
CDN_AUDIO_RE = re.compile(r'https?://cdn[12]\.suno\.ai/[0-9a-fA-F-]{36}\.(?:m4a|mp3)')

UA = 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36'
DEFAULT_API_BASE = 'https://studio-api.prod.suno.com'


def http_get(url: str, cookie: str = '', accept_json: bool = False) -> tuple[str, bytes]:
    headers = {
        'User-Agent': UA,
        'Accept': 'application/json' if accept_json else 'text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8',
        'Referer': 'https://suno.com/',
    }
    if cookie:
        headers['Cookie'] = cookie
    req = urllib.request.Request(url, headers=headers)
    with urllib.request.urlopen(req, timeout=30) as resp:
        return resp.geturl(), resp.read()


def verify_cards_catalog(cards_path: Path, menu_pool_path: Path | None = None) -> dict:
    cards = json.loads(cards_path.read_text(encoding='utf-8'))
    bad_titles = [c['title'] for c in cards if not c.get('title', '').startswith('ANANKE - ')]
    card_ids = {c['id']: c for c in cards}
    missing_menu_bgms = []
    if menu_pool_path and menu_pool_path.is_file():
        pool = json.loads(menu_pool_path.read_text(encoding='utf-8'))
        for ep in pool:
            if ep['bgmKey'] not in card_ids:
                missing_menu_bgms.append(ep['bgmKey'])
    return {
        'status': 'PASS' if (len(cards) == 54 and not bad_titles and not missing_menu_bgms) else 'FAIL',
        'totalCards': len(cards),
        'badTitles': bad_titles,
        'missingMenuBgms': missing_menu_bgms,
    }


def resolve_song_page(url: str, cookie: str = '', api_base: str = DEFAULT_API_BASE) -> dict:
    """Resolve /s/<short> or /song/<uuid> into {id, title, audio_url}."""
    final_url, body = http_get(url, cookie=cookie)
    text = body.decode('utf-8', errors='replace')

    m_uuid = UUID_RE.search(final_url) or UUID_RE.search(text)
    clip_id = m_uuid.group(0).lower() if m_uuid else None

    m_audio = OG_AUDIO_RE.search(text) or CDN_AUDIO_RE.search(text)
    audio_url = m_audio.group(1) if (m_audio and m_audio.re is OG_AUDIO_RE) else (m_audio.group(0) if m_audio else None)

    m_title = OG_TITLE_RE.search(text)
    raw_title = html.unescape(m_title.group(1)).strip() if m_title else ''
    clean_title = re.sub(r'\s+by\s+@[^|]+\|\s*Suno\s*$', '', raw_title, flags=re.I)
    clean_title = re.sub(r'\s*\|\s*Suno\s*$', '', clean_title, flags=re.I).strip()

    if clip_id and not audio_url:
        for api_url in (f'{api_base.rstrip("/")}/api/clip/{clip_id}',):
            try:
                _, jraw = http_get(api_url, cookie=cookie, accept_json=True)
                jdata = json.loads(jraw.decode('utf-8'))
                audio_url = jdata.get('audio_url') or audio_url
                clean_title = jdata.get('title') or clean_title
            except Exception:
                pass
        if not audio_url:
            audio_url = f'https://cdn1.suno.ai/{clip_id}.m4a'

    if not clip_id or not audio_url:
        raise RuntimeError(f'无法从链接解析出公开音频流（请确认曲目权限已设为 Public 而非 Private）: {url}')

    return {'id': clip_id, 'title': clean_title or clip_id, 'audio_url': audio_url, 'source_url': final_url}


def resolve_playlist(url: str, cookie: str = '', api_base: str = DEFAULT_API_BASE, page_delay: float = 0.8) -> list[dict]:
    """Fetch all tracks in a public Suno playlist across all pages."""
    m = UUID_RE.search(url)
    if not m:
        final_url, _ = http_get(url, cookie=cookie)
        m = UUID_RE.search(final_url)
    if not m:
        raise ValueError(f'未识别出歌单 UUID: {url}')
    pid = m.group(0).lower()

    tracks = []
    seen = set()
    page = 1
    while page <= 50:
        api_url = f'{api_base.rstrip("/")}/api/playlist/{pid}/?page={page}'
        try:
            _, raw = http_get(api_url, cookie=cookie, accept_json=True)
            data = json.loads(raw.decode('utf-8'))
        except urllib.error.HTTPError as e:
            if page == 1:
                raise RuntimeError(f'读取歌单接口失败 HTTP {e.code}（请确认歌单已开启 Public 公开分享）: {url}') from e
            break

        clips = data.get('playlist_clips') or data.get('clips') or []
        if not clips:
            break
        added_this_page = 0
        for entry in clips:
            clip = entry.get('clip', entry) if isinstance(entry, dict) else {}
            cid = (clip.get('id') or '').lower()
            if not cid or cid in seen:
                continue
            seen.add(cid)
            added_this_page += 1
            audio_url = clip.get('audio_url') or f'https://cdn1.suno.ai/{cid}.m4a'
            title = (clip.get('title') or cid).strip()
            tracks.append({
                'id': cid,
                'title': title,
                'audio_url': audio_url,
                'created_at': clip.get('created_at', ''),
                'source_url': f'https://suno.com/song/{cid}',
            })
        if added_this_page == 0:
            break
        page += 1
        if page_delay > 0:
            time.sleep(page_delay)
    return tracks


def normalize_title(s: str) -> str:
    return re.sub(r'[^a-z0-9]+', '', s.lower())


def map_tracks_to_cards(tracks: list[dict], cards_path: Path | None) -> list[dict]:
    """Match extracted Suno tracks to canonical downloadName_A / _B / _C using English title."""
    title_map = {}
    id_map = {}
    if cards_path and cards_path.is_file():
        cards = json.loads(cards_path.read_text(encoding='utf-8'))
        for c in cards:
            title_map[normalize_title(c['title'])] = c['downloadName']
            id_map[normalize_title(c['title'])] = c['id']
            if ' - ' in c['title']:
                short = normalize_title(c['title'].split(' - ', 1)[1])
                title_map[short] = c['downloadName']
                id_map[short] = c['id']

    counts = defaultdict(int)
    for t in tracks:
        norm = normalize_title(t['title'])
        base = title_map.get(norm)
        if not base:
            safe = re.sub(r'[^A-Za-z0-9._-]+', '_', t['title']).strip('_') or t['id'][:8]
            base = f'unmapped_{safe}'
        idx = counts[base]
        counts[base] += 1
        suffix = chr(ord('A') + idx) if idx < 26 else f'v{idx + 1}'
        t['canonical_stem'] = f'{base}_{suffix}'
        t['matched_card'] = not base.startswith('unmapped_')
        t['card_id'] = id_map.get(norm)
    return tracks


def download_and_convert(
    track: dict,
    out_dir: Path,
    to_mp3: bool,
    cookie: str = '',
    overwrite: bool = False,
    normalize_lufs: float | None = None,
) -> Path:
    stem = track['canonical_stem']
    final_ext = '.mp3' if to_mp3 else ('.mp3' if track['audio_url'].endswith('.mp3') else '.m4a')
    final_path = out_dir / f'{stem}{final_ext}'
    if final_path.exists() and final_path.stat().st_size > 4096 and not overwrite:
        return final_path

    urls_to_try = [track['audio_url']]
    cid = track['id']
    for cand in (f'https://cdn1.suno.ai/{cid}.m4a', f'https://cdn1.suno.ai/{cid}.mp3', f'https://cdn2.suno.ai/{cid}.mp3'):
        if cand not in urls_to_try:
            urls_to_try.append(cand)

    raw_bytes = None
    used_url = None
    for u in urls_to_try:
        try:
            _, data = http_get(u, cookie=cookie)
            if len(data) > 4096:
                raw_bytes = data
                used_url = u
                break
        except Exception:
            continue

    if not raw_bytes:
        raise RuntimeError(f'音频流拉取失败: {track["title"]} ({track["id"]})')

    src_ext = '.mp3' if (used_url and used_url.endswith('.mp3')) else '.m4a'
    tmp_raw = out_dir / f'.tmp_{stem}{src_ext}'
    tmp_raw.write_bytes(raw_bytes)

    if to_mp3 and (src_ext != '.mp3' or normalize_lufs is not None):
        ffmpeg = shutil.which('ffmpeg')
        if not ffmpeg:
            raise RuntimeError('系统未安装 ffmpeg，请加 --keep-m4a 保留原始无二次有损编码的 .m4a 文件，或安装 ffmpeg')
        cmd = [ffmpeg, '-y', '-loglevel', 'error', '-i', str(tmp_raw)]
        if normalize_lufs is not None:
            cmd.extend(['-af', f'loudnorm=I={normalize_lufs}:TP=-1.5:LRA=11'])
        cmd.extend(['-codec:a', 'libmp3lame', '-b:a', '320k', str(final_path)])
        subprocess.run(cmd, check=True, timeout=120)
        tmp_raw.unlink(missing_ok=True)
    else:
        final_path = out_dir / f'{stem}{src_ext}'
        tmp_raw.replace(final_path)

    return final_path


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('urls', nargs='*', help='Suno 歌单分享链接 (suno.com/playlist/...) 或单曲分享链接 (suno.com/s/... 或 suno.com/song/...)')
    ap.add_argument('--links-file', type=Path, help='每行一个分享链接的文本文件')
    ap.add_argument('--cards', type=Path, help='曲目参数.json 路径（自动按英文标题匹配重命名为 menu_epic_A.mp3 等标准名）')
    ap.add_argument('--menu-pool', type=Path, default=Path('build/generated/data/ananke_menu_era_pool.json'), help='14 套时代主菜单配对池 JSON')
    ap.add_argument('--verify-cards', action='store_true', help='仅校验 54 张卡片标题规范与 14 套主菜单 BGM 映射完整性')
    ap.add_argument('--out', type=Path, default=Path('assets/audio_raw'), help='输出音频目录')
    ap.add_argument('--keep-m4a', action='store_true', help='保留 Suno 原始高音质 Opus (.m4a) 流，不转码 320k MP3')
    ap.add_argument('--normalize-lufs', type=float, default=None, help='可选：转码 MP3 时使用 ffmpeg loudnorm 统一响度（例如 -16）')
    ap.add_argument('--api-base', default=DEFAULT_API_BASE, help='Suno API 基地址（支持测试桩覆盖）')
    ap.add_argument('--cookie', default='', help='可选：浏览器 Cookie（仅当曲目设为非公开时使用；Public 歌单无需登录 Cookie）')
    ap.add_argument('--delay', type=float, default=1.5, help='每首拉取间隔秒数（默认 1.5s，温和防限流）')
    ap.add_argument('--overwrite', action='store_true', help='覆盖已下载的同名文件')
    args = ap.parse_args()

    if args.verify_cards:
        cards_p = args.cards or Path('project/music/suno_cards.json')
        res = verify_cards_catalog(cards_p, args.menu_pool)
        print(json.dumps(res, ensure_ascii=False, indent=2))
        if res['status'] != 'PASS':
            raise SystemExit(1)
        return

    urls = list(args.urls)
    if args.links_file and args.links_file.is_file():
        for line in args.links_file.read_text(encoding='utf-8').splitlines():
            line = line.strip()
            if line and not line.startswith('#'):
                urls.append(line)
    if not urls:
        ap.error('请提供至少一个 Suno 歌单或单曲分享链接（或传入 --verify-cards）')

    all_tracks = []
    seen_ids = set()
    page_delay = min(0.8, args.delay)
    for u in urls:
        if '/playlist/' in u:
            items = resolve_playlist(u, cookie=args.cookie, api_base=args.api_base, page_delay=page_delay)
        else:
            items = [resolve_song_page(u, cookie=args.cookie, api_base=args.api_base)]
        for it in items:
            if it['id'] not in seen_ids:
                seen_ids.add(it['id'])
                all_tracks.append(it)

    all_tracks = map_tracks_to_cards(all_tracks, args.cards)
    args.out.mkdir(parents=True, exist_ok=True)

    manifest = []
    for i, tr in enumerate(all_tracks, 1):
        saved = download_and_convert(
            tr,
            args.out,
            to_mp3=not args.keep_m4a,
            cookie=args.cookie,
            overwrite=args.overwrite,
            normalize_lufs=args.normalize_lufs,
        )
        manifest.append({
            'index': i,
            'clipId': tr['id'],
            'title': tr['title'],
            'matchedCard': tr['matched_card'],
            'cardId': tr.get('card_id'),
            'savedFile': saved.name,
            'bytes': saved.stat().st_size,
            'sourceUrl': tr['source_url'],
        })
        print(f'[{i}/{len(all_tracks)}] OK: {tr["title"]} -> {saved.name} ({saved.stat().st_size} B)')
        if i < len(all_tracks) and args.delay > 0:
            time.sleep(args.delay)

    report_path = args.out / 'suno_extraction_manifest.json'
    report_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(f'完成：共提取 {len(manifest)} 首音频，清单已写入 {report_path}')


if __name__ == '__main__':
    main()
