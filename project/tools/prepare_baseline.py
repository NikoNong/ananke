#!/usr/bin/env python3
"""Create a verified stock-only base; never import the previous mod binary.

The snapshot retains original sealed resource bytes. It is a development input,
not a modified/signed APK or proof that the approved retained features are migrated.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
CRITICAL = (
    'AndroidManifest.xml',
    'lib/arm64-v8a/libeuropean-war-6w.so',
    'assets/layout.xml',
    'assets/config/def_motion.xml',
    'assets/json/CampaignSettings.json',
    'assets/json/CampaignMajorChapters.json',
    'assets/json/CampaignChapterPresentation.json',
)


def digest(path):
    with Path(path).open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def prepare(stock, output):
    config = json.loads((ROOT/'project.json').read_bytes())
    expected = config['base']
    if stock.stat().st_size != expected['bytes'] or digest(stock) != expected['sha256']:
        raise ValueError('Expected the exact original Purgatory 12.4 APK; mod APKs are not a base')
    if output.exists():
        raise FileExistsError('Use a new output directory; existing work is preserved')
    output.parent.mkdir(parents=True, exist_ok=True)
    stage = Path(tempfile.mkdtemp(prefix='stock-base-', dir=output.parent))
    try:
        inventory, snapshots, audio = [], [], []
        with ZipFile(stock) as archive:
            names = set()
            for item in archive.infolist():
                name = PurePosixPath(item.filename)
                if name.is_absolute() or '..' in name.parts or item.filename in names:
                    raise ValueError('Unsafe or duplicate archive member')
                names.add(item.filename)
                inventory.append({'path': item.filename, 'bytes': item.file_size,
                                  'compressedBytes': item.compress_size, 'crc32': item.CRC})
                if name.suffix.lower() in ('.ogg', '.mp3', '.wav', '.m4a'):
                    audio.append({'path': item.filename, 'bytes': item.file_size})
            for name in CRITICAL:
                target = stage/'original'/name
                target.parent.mkdir(parents=True, exist_ok=True)
                with archive.open(name) as source, target.open('xb') as destination:
                    shutil.copyfileobj(source, destination, 1024*1024)
                with target.open('rb') as stream:
                    sealed = stream.read(8) == b'EW6GRD1\0'
                snapshots.append({'path': name, 'bytes': target.stat().st_size,
                                  'sha256': digest(target), 'sealedResource': sealed})
        (stage/'stock-inventory.json').write_text(json.dumps(inventory, ensure_ascii=False, indent=2)+'\n')
        (stage/'audio-inventory.json').write_text(json.dumps(audio, ensure_ascii=False, indent=2)+'\n')
        report = {'schema': 1, 'originalApk': str(stock.resolve()), 'originalSHA256': expected['sha256'],
                  'source': 'original-stock-only', 'previousModImported': False, 'snapshots': snapshots,
                  'archiveEntries': len(inventory), 'audioEntries': len(audio),
                  'retainedFeaturesApplied': [], 'modifiedApkBuilt': False}
        (stage/'baseline.json').write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n')
        os.replace(stage, output)
        return report
    finally:
        if stage.exists():
            shutil.rmtree(stage)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stock', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    result = prepare(args.stock, args.out)
    print(json.dumps({'stockVerified': True, 'archiveEntries': result['archiveEntries'],
                      'snapshots': len(result['snapshots']), 'audioEntries': result['audioEntries'],
                      'featuresApplied': [], 'output': str(args.out)}, ensure_ascii=False))
