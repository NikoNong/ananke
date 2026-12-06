#!/usr/bin/env python3
"""ANANKE 多基底校验、快照提取、指纹回填与差异预检工具 v2.1。"""
import argparse
import hashlib
import json
import os
import shutil
import tempfile
from pathlib import Path, PurePosixPath
from zipfile import ZipFile

CRITICAL = (
    'AndroidManifest.xml',
    'lib/arm64-v8a/libeuropean-war-6w.so',
    'assets/layout.xml',
    'assets/config/def_motion.xml',
    'assets/json/CampaignSettings.json',
    'assets/json/CampaignMajorChapters.json',
    'assets/json/CampaignChapterPresentation.json',
    'assets/json/ConquerSettings.json',
    'assets/json/GeneralSettings.json',
    'assets/json/ArmySettings.json',
    'assets/json/SkillSettings.json',
)


def digest(path: Path) -> str:
    with Path(path).open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def resolve_stock_path(stock_arg: Path | None) -> Path:
    if stock_arg is not None:
        return stock_arg
    env_stock = os.environ.get('ANANKE_STOCK_APK', '').strip()
    if env_stock:
        return Path(env_stock)
    raise ValueError('必须通过 --stock 参数或环境变量 ANANKE_STOCK_APK 提供原版 Purgatory APK 路径')


def update_registry(
    registry_path: Path,
    baseline_key: str,
    report: dict,
    promote_primary: bool,
    sync_paths: list[Path] | None = None,
) -> None:
    reg = json.loads(registry_path.read_text(encoding='utf-8'))
    entries = reg.setdefault('registeredBaselines', {})
    entry = entries.get(baseline_key, {})
    entry.update({
        'bytes': report['apkBytes'],
        'sha256': report['apkSHA256'],
        'archiveEntries': report['archiveEntries'],
        'audioEntries': report['audioEntries'],
        'criticalSnapshots': report['criticalSnapshots'],
    })
    if promote_primary:
        for k, v in entries.items():
            if k != baseline_key and v.get('role') == 'primary-build-target':
                v['role'] = 'verified-historical-snapshot-for-three-way-merge'
        entry['role'] = 'primary-build-target'
        reg['activeProductionBaseline'] = baseline_key
    entries[baseline_key] = entry
    text = json.dumps(reg, ensure_ascii=False, indent=2) + '\n'
    registry_path.write_text(text, encoding='utf-8')
    for extra in (sync_paths or []):
        if extra.resolve() != registry_path.resolve():
            extra.parent.mkdir(parents=True, exist_ok=True)
            extra.write_text(text, encoding='utf-8')


def extract_snapshot(
    apk_path: Path,
    out_dir: Path,
    allow_candidate: bool,
    register_candidate: bool,
    baseline_key: str | None,
    promote_primary: bool,
    registry_path: Path,
    sync_registries: list[Path] | None = None,
    overwrite: bool = False,
) -> dict:
    if not apk_path.is_file():
        raise FileNotFoundError(f'原版 APK 文件不存在: {apk_path}')
    reg = json.loads(registry_path.read_text(encoding='utf-8'))
    size = apk_path.stat().st_size
    sha = digest(apk_path)

    matched_key = None
    for k, v in reg.get('registeredBaselines', {}).items():
        if v.get('sha256') == sha and v.get('bytes') == size:
            matched_key = k
            break

    candidate_key = baseline_key or matched_key
    if not matched_key:
        if not (allow_candidate or register_candidate):
            raise ValueError(
                f'未注册的原版 APK（{size} bytes, sha256={sha}）。'
                '请传入 --allow-candidate 或 --register-candidate 进行指纹采集。'
            )
        # 若注册表中已有该 key 且预先声明了 bytes，则校对大小是否一致
        if candidate_key and candidate_key in reg.get('registeredBaselines', {}):
            expected_bytes = reg['registeredBaselines'][candidate_key].get('bytes')
            if expected_bytes is not None and expected_bytes != size:
                raise ValueError(
                    f'候选基底 {candidate_key} 字节数不匹配：实际 {size} != 预期 {expected_bytes}'
                )

    if out_dir.exists():
        if overwrite:
            shutil.rmtree(out_dir)
        else:
            raise FileExistsError(f'输出快照目录已存在: {out_dir}（如需覆盖请加 --overwrite）')

    out_dir.parent.mkdir(parents=True, exist_ok=True)
    stage = Path(tempfile.mkdtemp(prefix='ananke-base-', dir=out_dir.parent))
    try:
        inventory, snapshots, audio = [], [], []
        with ZipFile(apk_path) as zf:
            names = {i.filename for i in zf.infolist()}
            for item in zf.infolist():
                p = PurePosixPath(item.filename)
                if p.is_absolute() or '..' in p.parts:
                    raise ValueError('非法压缩包路径: ' + item.filename)
                inventory.append({
                    'path': item.filename,
                    'bytes': item.file_size,
                    'crc32': f'{item.CRC:08x}',
                })
                if p.suffix.lower() in ('.ogg', '.mp3', '.wav', '.m4a'):
                    audio.append({
                        'path': item.filename,
                        'bytes': item.file_size,
                        'crc32': f'{item.CRC:08x}',
                    })
            for crit in CRITICAL:
                if crit not in names:
                    continue
                target = stage / 'original' / crit
                target.parent.mkdir(parents=True, exist_ok=True)
                with zf.open(crit) as src, target.open('xb') as dst:
                    shutil.copyfileobj(src, dst, 1024 * 1024)
                with target.open('rb') as f:
                    magic = f.read(8)
                snapshots.append({
                    'path': crit,
                    'bytes': target.stat().st_size,
                    'sha256': digest(target),
                    'sealedEW6GRD1': magic == b'EW6GRD1\0',
                })

        final_key = matched_key or candidate_key or 'unregistered-upstream-candidate'
        report = {
            'schema': 2,
            'baselineKey': final_key,
            'apkBytes': size,
            'apkSHA256': sha,
            'archiveEntries': len(inventory),
            'audioEntries': len(audio),
            'criticalSnapshots': snapshots,
        }
        (stage / 'stock-inventory.json').write_text(
            json.dumps(inventory, ensure_ascii=False, indent=2) + '\n', encoding='utf-8'
        )
        (stage / 'audio-inventory.json').write_text(
            json.dumps(audio, ensure_ascii=False, indent=2) + '\n', encoding='utf-8'
        )
        (stage / 'baseline.json').write_text(
            json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8'
        )
        os.replace(stage, out_dir)

        if register_candidate or promote_primary:
            if not candidate_key:
                raise ValueError('使用 --register-candidate 或 --promote-primary 时必须指定 --baseline-key')
            update_registry(registry_path, candidate_key, report, promote_primary, sync_registries)

        return report
    finally:
        if stage.exists():
            shutil.rmtree(stage)


def _load_baseline_view(target: Path) -> dict:
    """兼容完整快照目录或历史证据 JSON（如 project/evidence/baseline.json）。"""
    if target.is_dir():
        base = json.loads((target / 'baseline.json').read_text(encoding='utf-8'))
        inv_path = target / 'stock-inventory.json'
        audio_path = target / 'audio-inventory.json'
        inventory = {r['path']: r for r in json.loads(inv_path.read_text(encoding='utf-8'))} if inv_path.exists() else None
        audio = {r['path']: r for r in json.loads(audio_path.read_text(encoding='utf-8'))} if audio_path.exists() else None
        crits = {r['path']: r for r in base.get('criticalSnapshots', [])}
        return {
            'sourceType': 'snapshot-directory',
            'baselineKey': base.get('baselineKey'),
            'apkBytes': base.get('apkBytes'),
            'apkSHA256': base.get('apkSHA256'),
            'archiveEntries': base.get('archiveEntries'),
            'audioEntries': base.get('audioEntries'),
            'inventory': inventory,
            'audio': audio,
            'critical': crits,
        }
    if target.is_file():
        data = json.loads(target.read_text(encoding='utf-8'))
        raw_snaps = data.get('criticalSnapshots') or data.get('snapshots') or []
        crits = {}
        for row in raw_snaps:
            crits[row['path']] = {
                'path': row['path'],
                'bytes': row.get('bytes'),
                'sha256': row.get('sha256'),
                'sealedEW6GRD1': row.get('sealedEW6GRD1', row.get('sealedResource')),
            }
        audio = None
        audio_candidate = target.with_name('audio-inventory.json')
        if audio_candidate.exists():
            raw_audio = json.loads(audio_candidate.read_text(encoding='utf-8'))
            if isinstance(raw_audio, dict):
                raw_audio = raw_audio.get('entries') or raw_audio.get('audio') or raw_audio.get('files') or []
            audio = {r['path']: r for r in raw_audio if isinstance(r, dict) and 'path' in r}
        return {
            'sourceType': 'evidence-json',
            'baselineKey': data.get('baselineKey') or 'historical-evidence',
            'apkBytes': data.get('apkBytes') or (Path(data['originalApk']).name if 'originalApk' in data else None),
            'apkSHA256': data.get('apkSHA256') or data.get('originalSHA256'),
            'archiveEntries': data.get('archiveEntries'),
            'audioEntries': data.get('audioEntries'),
            'inventory': None,
            'audio': audio,
            'critical': crits,
        }
    raise FileNotFoundError(f'无法读取基底对比目标: {target}')


def compare_baselines(old_base: Path, new_base: Path, report_out: Path) -> dict:
    old_v = _load_baseline_view(old_base)
    new_v = _load_baseline_view(new_base)

    crit_changes = []
    for k in sorted(set(old_v['critical']) | set(new_v['critical'])):
        o = old_v['critical'].get(k, {})
        n = new_v['critical'].get(k, {})
        o_sha, n_sha = o.get('sha256'), n.get('sha256')
        o_bytes, n_bytes = o.get('bytes'), n.get('bytes')
        status = (
            'added_in_new' if k not in old_v['critical']
            else 'removed_in_new' if k not in new_v['critical']
            else 'unchanged' if o_sha == n_sha
            else 'modified'
        )
        crit_changes.append({
            'path': k,
            'status': status,
            'changed': o_sha != n_sha,
            'oldBytes': o_bytes,
            'newBytes': n_bytes,
            'deltaBytes': (n_bytes - o_bytes) if (o_bytes is not None and n_bytes is not None) else None,
            'oldSHA256': o_sha,
            'newSHA256': n_sha,
            'sealedEW6GRD1': n.get('sealedEW6GRD1'),
        })

    diff = {
        'schema': 2,
        'oldBaseline': {
            'sourceType': old_v['sourceType'],
            'key': old_v['baselineKey'],
            'apkSHA256': old_v['apkSHA256'],
            'archiveEntries': old_v['archiveEntries'],
            'audioEntries': old_v['audioEntries'],
        },
        'newBaseline': {
            'sourceType': new_v['sourceType'],
            'key': new_v['baselineKey'],
            'apkSHA256': new_v['apkSHA256'],
            'archiveEntries': new_v['archiveEntries'],
            'audioEntries': new_v['audioEntries'],
        },
        'archiveEntriesDelta': (
            new_v['archiveEntries'] - old_v['archiveEntries']
            if (old_v['archiveEntries'] is not None and new_v['archiveEntries'] is not None)
            else None
        ),
        'audioEntriesDelta': (
            new_v['audioEntries'] - old_v['audioEntries']
            if (old_v['audioEntries'] is not None and new_v['audioEntries'] is not None)
            else None
        ),
        'criticalComponentChanges': crit_changes,
    }

    if old_v['inventory'] is not None and new_v['inventory'] is not None:
        old_inv, new_inv = old_v['inventory'], new_v['inventory']
        diff['addedFiles'] = sorted(set(new_inv) - set(old_inv))
        diff['removedFiles'] = sorted(set(old_inv) - set(new_inv))
        diff['changedFilesCount'] = sum(
            1 for k in (set(old_inv) & set(new_inv))
            if old_inv[k]['crc32'] != new_inv[k]['crc32'] or old_inv[k]['bytes'] != new_inv[k]['bytes']
        )
    else:
        diff['addedFilesNote'] = '旧基底仅为关键文件证据快照，未含全量 stock-inventory；仅能对核心组件与音频列表做精确差异对比。'

    if old_v['audio'] is not None and new_v['audio'] is not None:
        old_aud, new_aud = old_v['audio'], new_v['audio']
        diff['audioDiff'] = {
            'addedAudio': sorted(set(new_aud) - set(old_aud)),
            'removedAudio': sorted(set(old_aud) - set(new_aud)),
            'modifiedAudioCount': sum(
                1 for k in (set(old_aud) & set(new_aud))
                if old_aud[k].get('bytes') != new_aud[k].get('bytes')
            ),
        }

    report_out.parent.mkdir(parents=True, exist_ok=True)
    report_out.write_text(json.dumps(diff, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return diff


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--stock', type=Path, help='原版 Purgatory APK 路径（或设置 ANANKE_STOCK_APK）')
    ap.add_argument('--out', type=Path, help='快照输出目录')
    ap.add_argument('--registry', type=Path, default=Path(__file__).with_name('baselines.json'))
    ap.add_argument('--sync-registry', type=Path, action='append', default=[], help='同步更新的镜像 baselines.json 路径')
    ap.add_argument('--baseline-key', type=str, help='要注册或激活的基底键名（如 purgatory-12.5）')
    ap.add_argument('--allow-candidate', action='store_true', help='允许对未注册原版进行只读指纹采集')
    ap.add_argument('--register-candidate', action='store_true', help='将采集指纹回写至 baselines.json')
    ap.add_argument('--promote-primary', action='store_true', help='将该基底提升为 activeProductionBaseline 主基底')
    ap.add_argument('--overwrite', action='store_true', help='若输出快照目录已存在则先覆盖重建')
    ap.add_argument('--diff-old', type=Path, help='旧基底目录或历史 evidence JSON 路径')
    ap.add_argument('--diff-new', type=Path, help='新基底快照目录')
    ap.add_argument('--diff-out', type=Path, help='差异预检 JSON 输出路径')
    args = ap.parse_args()

    if args.diff_old and args.diff_new and args.diff_out:
        res = compare_baselines(args.diff_old, args.diff_new, args.diff_out)
        print(json.dumps({
            'oldKey': res['oldBaseline']['key'],
            'newKey': res['newBaseline']['key'],
            'archiveEntriesDelta': res['archiveEntriesDelta'],
            'audioEntriesDelta': res['audioEntriesDelta'],
            'changedCritical': [c['path'] for c in res['criticalComponentChanges'] if c['changed']],
        }, ensure_ascii=False))
    else:
        stock_path = resolve_stock_path(args.stock)
        if not args.out:
            raise ValueError('提取快照时必须指定 --out 输出目录')
        res = extract_snapshot(
            stock_path,
            args.out,
            args.allow_candidate,
            args.register_candidate,
            args.baseline_key,
            args.promote_primary,
            args.registry,
            args.sync_registry,
            args.overwrite,
        )
        print(json.dumps({
            'baselineKey': res['baselineKey'],
            'apkBytes': res['apkBytes'],
            'apkSHA256': res['apkSHA256'],
            'entries': res['archiveEntries'],
            'audioEntries': res['audioEntries'],
            'snapshots': len(res['criticalSnapshots']),
        }, ensure_ascii=False))
