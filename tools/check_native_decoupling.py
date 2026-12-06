#!/usr/bin/env python3
"""ANANKE 原生解耦与 49 项范围红线静态校验门禁（零违禁模块与零违禁符号）。"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = ROOT / 'src' / 'native' / 'ananke_module_manifest.json'
CORE_DIR = ROOT / 'src' / 'native' / 'core'
DECOUPLED_DIR = ROOT / 'src' / 'native' / 'decoupled'
GENERATED_DIR = ROOT / 'src' / 'native' / 'generated'
JAVA_DIR = ROOT / 'src' / 'java'
REPORT_OUT = ROOT / 'reports' / 'native_decoupling_gate.json'

# 违禁标识符（注意：匹配单词边界或函数调用，允许在"已剥离/排除"注释说明外零代码引用）
FORBIDDEN_CODE_PATTERNS = [
    r'\bpolicy_begin195\b',
    r'\bpolicy_core195\b',
    r'\bai_policy2922',
    r'\bactive_begin92\b',
    r'\bactive_end92\b',
    r'\bactive_next_begin92\b',
    r'\bactive_status92\b',
    r'\bactive_commit92\b',
    r'\bactive_commit_target92\b',
    r'\bactive_ai_view2922\b',
    r'\bai_tactics2922',
    r'\bdrawer_fit2925\b',
    r'\bdrawer_stock_click2925\b',
    r'\bbtn_intrinsic_open92\b',
    r'\bui_scale_value2930\b',
    r'\bui_scale_store2930\b',
    r'\bui_scale_show2930\b',
    r'\braven_story',
    r'\braven_orders_begin138\b',
    r'cn\.lucian\.ttzl',
]

FORBIDDEN_STAGE_RANGE = range(27401, 27965)


def strip_c_comments(text: str) -> str:
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
    text = re.sub(r'//.*', ' ', text)
    return text


def run_check() -> dict:
    manifest = json.loads(MANIFEST_PATH.read_text(encoding='utf-8'))
    excluded_files = {r['file'] for r in manifest['files'] if r['classification'] == 'EXCLUDE_REMOVED'}

    present_excluded = []
    symbol_violations = []
    stage_violations = []
    checked_files = 0

    for scan_dir in (CORE_DIR, DECOUPLED_DIR, GENERATED_DIR, JAVA_DIR):
        if not scan_dir.exists():
            continue
        for p in sorted(scan_dir.rglob('*')):
            if not p.is_file():
                continue
            checked_files += 1
            rel = str(p.relative_to(ROOT))
            if p.name in excluded_files:
                present_excluded.append(rel)
            raw = p.read_text(encoding='utf-8', errors='ignore')
            code_only = strip_c_comments(raw) if p.suffix in ('.c', '.h', '.inc', '.java', '.S') else raw
            for pat in FORBIDDEN_CODE_PATTERNS:
                if re.search(pat, code_only):
                    symbol_violations.append({'file': rel, 'pattern': pat})
            if p.name == 'ananke_campaign_art_tables.h':
                for num_m in re.finditer(r'\{(\d+)u,', code_only):
                    val = int(num_m.group(1))
                    if val in FORBIDDEN_STAGE_RANGE:
                        stage_violations.append({'file': rel, 'stageId': val})

    status = 'PASS' if (not present_excluded and not symbol_violations and not stage_violations and checked_files > 0) else 'FAIL'
    report = {
        'schema': 1,
        'status': status,
        'checkedFiles': checked_files,
        'excludedFilesPresent': present_excluded,
        'symbolViolations': symbol_violations,
        'forbiddenStageViolations': stage_violations,
    }
    REPORT_OUT.parent.mkdir(parents=True, exist_ok=True)
    REPORT_OUT.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return report


if __name__ == '__main__':
    res = run_check()
    print(json.dumps(res, ensure_ascii=False, indent=2))
    if res['status'] != 'PASS':
        raise SystemExit(1)
