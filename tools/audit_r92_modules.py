#!/usr/bin/env python3
"""ANANKE r92 原生源码 49 项决定自动化审计与解耦清单生成工具。"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
R92_DIR = ROOT / 'reference-source' / 'native-project' / 'r92'
NATIVE_DIR = R92_DIR / 'native'
BUILD_PY = R92_DIR / 'build_native92.py'
DECISIONS_PATH = ROOT / 'project' / 'migration' / 'retention_decisions.json'
AUDIT_OUT_MD = ROOT / 'docs' / 'native_49_decoupling_matrix.md'
MANIFEST_OUT_JSON = ROOT / 'src' / 'native' / 'ananke_module_manifest.json'

# 严格排除的模块前缀/文件名（对应 F001/F007/F008/F015/F018/F025/F030/F034/F049）
EXCLUDED_PATTERNS = {
    'national_policy': [r'^policy', r'^ai_policy'],
    'general_active_tactics_F008': [r'^active92', r'^ai_tactics'],
    'battle_shortcut_drawer_F007': [r'^drawer'],
    'manual_ui_scaling_F001': [r'^ui_scale'],
    'legacy_passive_rework_F015': [r'^skills98', r'^passive_rework'],
    'legacy_rank_title_progression_F018': [r'^progression104', r'^rank_title'],
    'stage_council_bonuses_F025': [r'^council', r'^harbor_orders'],
    'legacy_medieval_map_expansion_F030': [r'^map_expansion', r'^world_expand'],
    'legacy_raven_campaign_content_F034': [r'^raven_story', r'^raven_orders', r'^raven_routes', r'^raven_reward', r'^raven_unlock', r'^harbor_events', r'^harbor_origin'],
    'private_save_refit_presets_F049': [r'^private_refit', r'^preset_roster'],
}

# 核心混杂模块：同时含保留项和排除项，必须按规则做源码级解耦拆分
DECOUPLE_TARGETS = {
    'turns92.c': '剥离 active_turn92 / policy_turn195 调用，保留回合事务、补给/迷雾/外交、F035/F036 优化与诊断',
    'turns92.S': '去除战法与国策回合钩子跳板，仅保留净化的回合派发桩',
    'ai_player2922.c': '剥离 ai_tactics2922 / ai_policy2922 电脑主动战法与国策施放链，保留拟人 AI 核心决策',
    'realism2918.c': '补齐 EW6_CrownlessRelation136 与 EW6_RealismSupplyMorale2922 真实原版接口绑定（禁止空实现）',
    'campaign_view144.c': '仅保留 52 章(0-51)与前传 12 章(201-212)封面焦点绑定，排除 chapter_52..58（F034）',
    'chapter_cover_data2925.h': '裁剪掉 chapter_52..58 封面，保留 0..51 原版保留封面',
    'stage_thumbnail2918.c': '仅保留 437 个原版保留关 + 48 个前传关(28001-28048)，彻底移除 27401-27964',
    'stage_cover_data2922.h': '裁剪掉 27401-27964 旧薪火史关卡条目，保留 437 个保留关卡映射',
    'ui50.c': '保留军情、撤回与查将入口绑定；剥离 manual_ui_scaling 与旧快捷抽屉绑定',
    'ui50.S': '同步裁剪旧快捷抽屉和 UI 缩放钩子',
    'battle_hud176.c': '分离独立军情(military_intelligence)与移动撤回(F003)入口，剥离快捷栏与战法按钮',
    'harbor_diplomacy136.c': '仅保留外交协议/信誉事务接口，隔离旧薪火史剧情事件(F034)',
    'saveguard2915.c': '适配 ANANKE 双轨读档（conquest1..31/101..110 + mcs1..6）与防覆盖守卫',
    'equipment_growth2937.c': '改为仅校验前传新增专武(26101+)与原版12.4/12.5成长契约，不整表导入旧29项',
    'enemy_strength2918.c': '保留难度梯度(difficulty_levels)，剥离旧国策/主动战法修正',
    'faction_runtime2913.c': '保留国家军制差异(F020)，解耦悬空的 EW6_CrownlessRelation136 依赖',
    'ui52.c': '保留设置页常规开关与自动五比例，彻底剥离 ui_scale_value2930/store/show 手动缩放(F001)',
    'recommend92.S': '保留配将推荐跳板，移除 drawer_stock_click2925 / drawer_close_controls2925(F007)',
    'raven105.ld': '剔除 raven_story 链接段保留（F034）',
}

FORBIDDEN_SYMBOLS = [
    'policy195', 'policy_core195', 'ai_policy2922',
    'active92', 'active_bind92', 'active_status92', 'active_commit92', 'ai_tactics2922',
    'drawer2925', 'drawer_actions2925', 'drawer_stock_click2925', 'btn_intrinsic_open92',
    'ui_scale2930', 'ui_scale_value2930', 'ui_scale_store2930', 'ui_scale_show2930',
    'raven_story', 'private_refit', '27401', '27964',
]


def classify_file(filename: str, content: str) -> dict:
    if filename in DECOUPLE_TARGETS:
        hits = [sym for sym in FORBIDDEN_SYMBOLS if sym in content]
        return {
            'file': filename,
            'classification': 'RETAIN_NEEDS_DECOUPLING',
            'reason': DECOUPLE_TARGETS[filename],
            'forbiddenSymbolHits': hits,
        }
    for reason_key, pats in EXCLUDED_PATTERNS.items():
        for pat in pats:
            if re.search(pat, filename):
                return {
                    'file': filename,
                    'classification': 'EXCLUDE_REMOVED',
                    'reason': reason_key,
                    'forbiddenSymbolHits': [],
                }
    hits = [sym for sym in FORBIDDEN_SYMBOLS if sym in content]
    if hits:
        return {
            'file': filename,
            'classification': 'RETAIN_NEEDS_DECOUPLING',
            'reason': f'扫描到跨模块引用违禁符号: {", ".join(hits)}',
            'forbiddenSymbolHits': hits,
        }
    return {
        'file': filename,
        'classification': 'RETAIN_CLEAN',
        'reason': '不涉及 10 项已移除功能且无违禁符号引用',
        'forbiddenSymbolHits': [],
    }


def run_audit() -> dict:
    all_files = sorted(p for p in NATIVE_DIR.iterdir() if p.is_file())
    build_txt = BUILD_PY.read_text(encoding='utf-8', errors='ignore')
    records = []
    counts = {'RETAIN_CLEAN': 0, 'RETAIN_NEEDS_DECOUPLING': 0, 'EXCLUDE_REMOVED': 0}

    for p in all_files:
        txt = p.read_text(encoding='utf-8', errors='ignore')
        row = classify_file(p.name, txt)
        row['bytes'] = p.stat().st_size
        row['referencedInBuildPy'] = p.name in build_txt
        records.append(row)
        counts[row['classification']] += 1

    manifest = {
        'schema': 1,
        'sourceDir': 'reference-source/native-project/r92/native',
        'totalFilesAudited': len(records),
        'counts': counts,
        'files': records,
    }
    MANIFEST_OUT_JSON.parent.mkdir(parents=True, exist_ok=True)
    MANIFEST_OUT_JSON.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')

    md = [
        '# ANANKE 原生模块（r92）49 项决定解耦审计矩阵',
        '',
        f'- 审计源目录：`reference-source/native-project/r92/native`（共 `{len(records)}` 个文件）',
        f'- 洁净保留（`RETAIN_CLEAN`）：`{counts["RETAIN_CLEAN"]}` 项',
        f'- 需解耦改造后迁入（`RETAIN_NEEDS_DECOUPLING`）：`{counts["RETAIN_NEEDS_DECOUPLING"]}` 项',
        f'- 严格剔除禁止迁入（`EXCLUDE_REMOVED`）：`{counts["EXCLUDE_REMOVED"]}` 项',
        '',
        '## 一、严格剔除清单（EXCLUDE_REMOVED）',
        '',
        '| 文件名 | 排除依据 | 在 build_native92.py 引用 |',
        '|---|---|---|',
    ]
    for r in records:
        if r['classification'] == 'EXCLUDE_REMOVED':
            md.append(f"| `{r['file']}` | `{r['reason']}` | `{r['referencedInBuildPy']}` |")

    md.extend([
        '',
        '## 二、必须解耦改造模块（RETAIN_NEEDS_DECOUPLING）',
        '',
        '| 文件名 | 解耦要求 | 命中违禁符号 |',
        '|---|---|---|',
    ])
    for r in records:
        if r['classification'] == 'RETAIN_NEEDS_DECOUPLING':
            hits = ', '.join(f'`{h}`' for h in r['forbiddenSymbolHits']) or '无'
            md.append(f"| `{r['file']}` | {r['reason']} | {hits} |")

    AUDIT_OUT_MD.parent.mkdir(parents=True, exist_ok=True)
    AUDIT_OUT_MD.write_text('\n'.join(md) + '\n', encoding='utf-8')
    return manifest


if __name__ == '__main__':
    res = run_audit()
    print(json.dumps({'totalFilesAudited': res['totalFilesAudited'], 'counts': res['counts']}, ensure_ascii=False, indent=2))
