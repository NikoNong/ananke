#!/usr/bin/env python3
"""ANANKE 纯英文品牌红线校验门禁：确保工程源码、安装器、生成表与 Suno 卡零残留禁用中文项目名或旧包名。"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPORT_OUT = ROOT / 'reports' / 'branding_gate.json'

FORBIDDEN = ('天命之轮', '天轮', 'TMZL', 'cn.lucian.ttzl')
SCAN_TARGETS = [
    ROOT / 'installer',
    ROOT / 'src' / 'native' / 'decoupled',
    ROOT / 'src' / 'native' / 'generated',
    ROOT / 'src' / 'java',
    ROOT / 'build' / 'generated' / 'data',
    ROOT / 'project' / 'music' / 'suno_cards.json',
    ROOT / 'tools_v1.2' / 'baselines.json',
    ROOT / 'GEMINI.md',
    ROOT / 'AGENTS.md',
]


def run_check() -> dict:
    violations = []
    scanned = 0
    for target in SCAN_TARGETS:
        if not target.exists():
            continue
        files = [target] if target.is_file() else [p for p in target.rglob('*') if p.is_file()]
        for p in files:
            # 文档类规范允许写“禁止残留天命之轮”说明句，跳过纯粹禁令规则条文；源码/JSON/XML/TXT/Java 严格零容忍
            if p.name in ('GEMINI.md', 'AGENTS.md'):
                continue
            scanned += 1
            txt = p.read_text(encoding='utf-8', errors='ignore')
            for bad in FORBIDDEN:
                if bad in txt:
                    violations.append({'file': str(p.relative_to(ROOT)), 'token': bad})

    cards = json.loads((ROOT / 'project' / 'music' / 'suno_cards.json').read_text(encoding='utf-8'))
    bad_titles = [c['title'] for c in cards if not c['title'].startswith('ANANKE - ')]

    report = {
        'schema': 1,
        'status': 'PASS' if (not violations and not bad_titles) else 'FAIL',
        'scannedFiles': scanned,
        'violations': violations,
        'nonEnglishSunoTitles': bad_titles,
    }
    REPORT_OUT.parent.mkdir(parents=True, exist_ok=True)
    REPORT_OUT.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return report


if __name__ == '__main__':
    res = run_check()
    print(json.dumps(res, ensure_ascii=False, indent=2))
    if res['status'] != 'PASS':
        raise SystemExit(1)
