#!/usr/bin/env python3
"""从 Crownless-2.9.37-Source.zip 嵌套载荷提取并校验 52 章 437 关原版保留封面与背景（严禁混入 F034 薪火史 27401-27964）。"""
import argparse
import csv
import io
import json
import os
import struct
import zlib
from pathlib import Path
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
CSV_PATH = ROOT / 'project' / 'evidence' / 'legacy-campaign-art' / '旧工程战役章节封面与关卡背景导出总表.csv'
JSON_PATH = ROOT / 'project' / 'evidence' / 'legacy-campaign-art' / 'legacy_campaign_artwork_bindings.json'
OUT_DIR = ROOT / 'build' / 'assets_retained'
REPORT_PATH = ROOT / 'reports' / 'legacy_campaign_art_verification.json'


class SliceFile(io.RawIOBase):
    def __init__(self, f, base: int, size: int):
        self.f, self.base, self.size, self.pos = f, base, size, 0

    def readable(self): return True
    def seekable(self): return True

    def seek(self, offset, whence=0):
        if whence == 0:
            self.pos = offset
        elif whence == 1:
            self.pos += offset
        elif whence == 2:
            self.pos = self.size + offset
        return self.pos

    def tell(self): return self.pos

    def read(self, n=-1):
        if n is None or n < 0:
            n = self.size - self.pos
        n = min(n, max(0, self.size - self.pos))
        self.f.seek(self.base + self.pos)
        data = self.f.read(n)
        self.pos += len(data)
        return data


def child_zip_slice(outer_raw, zf: ZipFile, base_off: int, member_name: str) -> tuple[int, int]:
    zi = zf.getinfo(member_name)
    if zi.compress_type != 0:
        raise ValueError(f'需要无压缩存储条目以便零拷贝切片读取: {member_name} (type={zi.compress_type})')
    outer_raw.seek(base_off + zi.header_offset)
    lh = outer_raw.read(30)
    sig, _, _, _, _, _, _, _, _, fn_len, ex_len = struct.unpack('<IHHHHHIIIHH', lh)
    if sig != 0x04034B50:
        raise ValueError(f'非法 ZIP 本地头魔数: {member_name}')
    return base_off + zi.header_offset + 30 + fn_len + ex_len, zi.file_size


def extract_and_verify(archive_path: Path, out_dir: Path) -> dict:
    with CSV_PATH.open('r', encoding='utf-8-sig', newline='') as f:
        csv_rows = list(csv.DictReader(f))
    bindings = json.loads(JSON_PATH.read_text(encoding='utf-8'))

    retained_targets: dict[str, dict] = {}
    excluded_paths: set[str] = set()

    # 1. 收集 52 章保留封面 (0..51) 与排除封面 (52..58)
    for ch in bindings['chapters']:
        idx = ch['chapterIndex0Based']
        cover = ch['coverAsset']
        if idx <= 51:
            retained_targets[cover] = {
                'kind': 'chapter_cover',
                'chapterIndex': idx,
                'expectedBytes': ch['bytes'],
                'expectedCRC32': ch['crc32'].lower(),
            }
            hi = cover.replace('.webp', '@2x.webp')
            retained_targets[hi] = {'kind': 'chapter_cover_2x', 'chapterIndex': idx, 'optionalIfAbsentInPayload': True}
        else:
            excluded_paths.add(cover)
            excluded_paths.add(cover.replace('.webp', '@2x.webp'))
            excluded_paths.add(f'assets/image/campaign_chapters/chapter_{idx}.png')

    # 2. 从导出总表收集 437 关保留背景（含 11039）与 24 关排除背景
    for row in csv_rows:
        st = int(row['关卡ID(StageId)'])
        decision = row['迁移处置决定']
        std_path = row['关卡背景标准图路径']
        hi_path = row['关卡高清图(@2x)路径']
        if not decision.startswith('保留'):
            excluded_paths.add(std_path)
            if hi_path:
                excluded_paths.add(hi_path)
            continue
        retained_targets[std_path] = {
            'kind': 'stage_bg',
            'stageId': st,
            'expectedBytes': int(row['关卡图字节']) if row['关卡图字节'] else None,
            'expectedCRC32': row['关卡图CRC32'].lower() if row['关卡图CRC32'] else None,
        }
        if hi_path and row['@2x已核实'] == '是':
            retained_targets[hi_path] = {
                'kind': 'stage_bg_2x',
                'stageId': st,
                'expectedBytes': None,
                'expectedCRC32': None,
            }

    out_dir.mkdir(parents=True, exist_ok=True)
    verified = 0
    missing = []
    crc_mismatch = []
    extracted_paths = []

    with ZipFile(archive_path) as zf:
        proj = json.loads(zf.read('PROJECT.json').decode('utf-8'))
        by_path = {r['restorePath']: r['sha256'] for r in proj['files']}
        sha_parent = by_path['work/production-large/parentInstaller.apk']

        with archive_path.open('rb') as rawf:
            p_off, p_size = child_zip_slice(rawf, zf, 0, 'objects/' + sha_parent)
            with ZipFile(SliceFile(rawf, p_off, p_size)) as pzf:
                c_off, c_size = child_zip_slice(rawf, pzf, p_off, 'assets/content107/content.apk')
                with ZipFile(SliceFile(rawf, c_off, c_size)) as czf:
                    c_names = set(czf.namelist())
                    for rel_path, meta in sorted(retained_targets.items()):
                        if rel_path not in c_names:
                            if meta.get('optionalIfAbsentInPayload'):
                                continue
                            missing.append(rel_path)
                            continue
                        data = czf.read(rel_path)
                        actual_crc = f'{zlib.crc32(data) & 0xFFFFFFFF:08x}'
                        if meta.get('expectedBytes') is not None and len(data) != meta['expectedBytes']:
                            crc_mismatch.append({'path': rel_path, 'reason': 'bytes', 'expected': meta['expectedBytes'], 'actual': len(data)})
                            continue
                        if meta.get('expectedCRC32') and actual_crc != meta['expectedCRC32']:
                            crc_mismatch.append({'path': rel_path, 'reason': 'crc32', 'expected': meta['expectedCRC32'], 'actual': actual_crc})
                            continue
                        dest = out_dir / rel_path
                        dest.parent.mkdir(parents=True, exist_ok=True)
                        dest.write_bytes(data)
                        extracted_paths.append(rel_path)
                        verified += 1

    # 检查输出目录内 0 个薪火史文件混入
    leaked_excluded = []
    for p in out_dir.rglob('*'):
        if p.is_file():
            rel = str(p.relative_to(out_dir)).replace('\\', '/')
            if rel in excluded_paths or any(str(st) in rel for st in range(27401, 27965)) or any(f'chapter_{idx}' in rel for idx in range(52, 59)):
                leaked_excluded.append(rel)

    report = {
        'schema': 1,
        'status': 'PASS' if (not missing and not crc_mismatch and not leaked_excluded) else 'FAIL',
        'retainedChaptersCount': 52,
        'retainedStageCount': sum(1 for v in retained_targets.values() if v['kind'] == 'stage_bg'),
        'totalFilesVerified': verified,
        'missingCount': len(missing),
        'missing': missing,
        'crcMismatchCount': len(crc_mismatch),
        'crcMismatch': crc_mismatch,
        'leakedExcludedCount': len(leaked_excluded),
        'leakedExcluded': leaked_excluded,
        'outputDir': str(out_dir.relative_to(ROOT)),
    }
    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return report


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--archive', type=Path, default=Path(os.environ.get('ANANKE_LEGACY_SOURCE_ZIP', 'vendor/legacy/Crownless-2.9.37-Source.zip')))
    ap.add_argument('--out', type=Path, default=OUT_DIR)
    args = ap.parse_args()
    res = extract_and_verify(args.archive, args.out)
    print(json.dumps(res, ensure_ascii=False, indent=2))
    if res['status'] != 'PASS':
        raise SystemExit(1)
