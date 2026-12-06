#!/usr/bin/env python3
"""Reject accidental inheritance of the old mod during the new build."""
import argparse
import json
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
PROJECT = json.loads((ROOT/'project.json').read_bytes())
KEEP = set(PROJECT['retainedFeatures'])
REMOVED = set(PROJECT['explicitlyRemovedFeatures'])


def validate(manifest, require_complete=False):
    if KEEP & REMOVED:
        raise ValueError('Approved and removed feature lists conflict')
    if set(manifest.get('explicitlyRemovedFeatures', [])) != REMOVED:
        raise ValueError('Removed feature decisions must match the project')
    if manifest.get('base') != 'original-stock-only' or manifest.get('importPreviousModBinary') is not False:
        raise ValueError('Build from the original game, not the previous Crownless binary')
    features = manifest.get('features', {})
    if set(features) != KEEP:
        raise ValueError('Exactly the user-approved retained features are required')
    used = set()
    for name, row in features.items():
        if row.get('status') not in ('pending', 'ready'):
            raise ValueError('Unknown migration status: '+name)
        if require_complete and row['status'] != 'ready':
            raise ValueError('Feature not migrated and validated: '+name)
        if row['status'] == 'ready' and not row.get('review'):
            raise ValueError('Ready feature needs source and actual behavior evidence: '+name)
        for target in row.get('resourceTargets', []):
            path = PurePosixPath(target)
            if not target.startswith('assets/') or '..' in path.parts or target in used:
                raise ValueError('Invalid or conflicting resource target: '+target)
            used.add(target)
    return {'scopeValid': True, 'migrationComplete': all(x['status'] == 'ready' for x in features.values())}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('manifest', type=Path)
    parser.add_argument('--require-complete', action='store_true')
    args = parser.parse_args()
    print(json.dumps(validate(json.loads(args.manifest.read_bytes()), args.require_complete)))
