#!/usr/bin/env python3
"""ANANKE 游戏内容载荷与身份打包流水线（对接 Purgatory 12.5 原版基底，生成可校验内容覆盖包与构建清单）。"""
import argparse
import hashlib
import json
import os
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[1]
REGISTRY_PATH = ROOT / 'tools_v1.2' / 'baselines.json'
DATA_DIR = ROOT / 'build' / 'generated' / 'data'
RETAINED_ASSETS_DIR = ROOT / 'build' / 'assets_retained'
PLACEHOLDER_ASSETS_DIR = ROOT / 'build' / 'placeholders'
DIST_DIR = ROOT / 'build' / 'dist'


def resolve_stock(stock_arg: Path | None) -> Path:
    if stock_arg is not None:
        return stock_arg
    env_stock = os.environ.get('ANANKE_STOCK_APK', '').strip()
    if env_stock:
        return Path(env_stock)
    return ROOT / 'vendor' / 'stock' / 'ttzl12.5_sign.apk.1'


def sha256_file(p: Path) -> str:
    with p.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def build_package(stock_apk: Path, dry_run: bool = False) -> dict:
    if not stock_apk.is_file():
        raise FileNotFoundError(f'原版基底 APK 不存在: {stock_apk}')
    reg = json.loads(REGISTRY_PATH.read_text(encoding='utf-8'))
    active_key = reg['activeProductionBaseline']
    spec = reg['registeredBaselines'][active_key]

    actual_bytes = stock_apk.stat().st_size
    actual_sha = sha256_file(stock_apk)
    if actual_bytes != spec['bytes'] or actual_sha != spec['sha256']:
        raise ValueError(f'原版基底指纹不匹配 {active_key}: got ({actual_bytes}, {actual_sha})')

    identity = {
        'applicationId': 'cn.lucian.ananke.game',
        'displayName': 'ANANKE',
        'versionName': '1.0.0',
        'versionCode': 10000,
        'baselineKey': active_key,
        'baselineSHA256': actual_sha,
        'importPreviousModBinary': False,
    }

    staged_files: list[tuple[Path, str]] = []
    # 1. 导出的前传数据表与 Raven 本地化词典
    for p in sorted(DATA_DIR.glob('*')):
        if p.is_file():
            staged_files.append((p, f'assets/ananke/data/{p.name}'))

    # 2. 原版 52 章 437 关保留覆盖美术（严格排除 52-58 / 27401-27964）
    for p in sorted(RETAINED_ASSETS_DIR.rglob('*')):
        if p.is_file():
            rel = str(p.relative_to(RETAINED_ASSETS_DIR)).replace('\\', '/')
            if any(str(s) in rel for s in range(27401, 27965)):
                raise ValueError(f'违禁薪火史文件不得打包: {rel}')
            staged_files.append((p, rel))

    # 3. 178 张规范占位图（待 Grok 终版替换）
    for p in sorted(PLACEHOLDER_ASSETS_DIR.rglob('*')):
        if p.is_file():
            rel = str(p.relative_to(PLACEHOLDER_ASSETS_DIR)).replace('\\', '/')
            staged_files.append((p, rel))

    overlay_zip = DIST_DIR / 'ananke-content-overlay-1.0.0.zip'
    manifest_out = DIST_DIR / 'ananke-game-build-manifest.json'

    if not dry_run:
        DIST_DIR.mkdir(parents=True, exist_ok=True)
        with ZipFile(overlay_zip, 'w', compression=ZIP_DEFLATED) as zf:
            zf.writestr('assets/ananke/identity.json', json.dumps(identity, ensure_ascii=False, indent=2) + '\n')
            for src, arcname in staged_files:
                zf.write(src, arcname)

    report = {
        'schema': 1,
        'status': 'PASS',
        'dryRun': dry_run,
        'identity': identity,
        'stagedCounts': {
            'dataTables': sum(1 for _, a in staged_files if a.startswith('assets/ananke/data/')),
            'retainedCampaignArt': sum(1 for _, a in staged_files if 'campaign292' in a),
            'placeholders': len(staged_files) - sum(1 for _, a in staged_files if a.startswith('assets/ananke/data/') or 'campaign292' in a),
            'totalOverlayEntries': len(staged_files) + 1,
        },
        'overlayZipPath': str(overlay_zip.relative_to(ROOT)),
        'overlayZipBytes': overlay_zip.stat().st_size if (not dry_run and overlay_zip.exists()) else None,
        'overlayZipSHA256': sha256_file(overlay_zip) if (not dry_run and overlay_zip.exists()) else None,
        'remainingForFinalGameApk': [
            '合入 Grok 终版剧情、AD 全界面切图与 14 套动态主菜单资源',
            '合入 Suno 成品 BGM',
            '完成 12.5 libeuropean-war-6w.so 原生解耦代码重链与真机验收后签署最终 cn.lucian.ananke.game APK',
        ],
    }
    if not dry_run:
        manifest_out.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return report


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--stock', type=Path, default=None)
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()
    res = build_package(resolve_stock(args.stock), dry_run=args.dry_run)
    print(json.dumps(res, ensure_ascii=False, indent=2))
