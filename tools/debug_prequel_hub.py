#!/usr/bin/env python3
"""ANANKE 前传 12 章 48 关、10 大王国会战、42 将与 14 套主菜单占位图调试入口工具。"""
import argparse
import html
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA_DIR = ROOT / 'build' / 'generated' / 'data'
PLACEHOLDER_ROOT = ROOT / 'build' / 'placeholders'
RETAINED_ROOT = ROOT / 'build' / 'assets_retained'
HUB_HTML_OUT = ROOT / 'reports' / 'prequel_debug_hub.html'


def load_bundle() -> dict:
    return {
        'chapters': json.loads((DATA_DIR / 'ananke_chapters.json').read_text(encoding='utf-8')),
        'missions': json.loads((DATA_DIR / 'ananke_missions.json').read_text(encoding='utf-8')),
        'scenarios': json.loads((DATA_DIR / 'ananke_conquest_scenarios.json').read_text(encoding='utf-8')),
        'polities': json.loads((DATA_DIR / 'ananke_polities.json').read_text(encoding='utf-8')),
        'generals': json.loads((DATA_DIR / 'ananke_generals.json').read_text(encoding='utf-8')),
        'units': json.loads((DATA_DIR / 'ananke_units.json').read_text(encoding='utf-8')),
        'menu_pool': json.loads((DATA_DIR / 'ananke_menu_era_pool.json').read_text(encoding='utf-8')),
    }


def verify_assets(bundle: dict) -> dict:
    missing = []
    checked = 0
    for ch in bundle['chapters']:
        checked += 1
        if not (PLACEHOLDER_ROOT / ch['coverAsset']).is_file():
            missing.append(ch['coverAsset'])
    for m in bundle['missions']:
        checked += 1
        if not (PLACEHOLDER_ROOT / m['backgroundAsset']).is_file():
            missing.append(m['backgroundAsset'])
    for g in bundle['generals']:
        checked += 1
        if not (PLACEHOLDER_ROOT / g['portraitAsset']).is_file():
            missing.append(g['portraitAsset'])
    for u in bundle['units']:
        checked += 1
        if not (PLACEHOLDER_ROOT / u['cardAsset']).is_file():
            missing.append(u['cardAsset'])
    for ep in bundle['menu_pool']:
        checked += 1
        p = f"assets/image/ananke/menu/menu_{ep['eraKey']}.webp"
        if not (PLACEHOLDER_ROOT / p).is_file():
            missing.append(p)
    return {'checked': checked, 'missingCount': len(missing), 'missing': missing, 'status': 'PASS' if not missing else 'FAIL'}


def render_html(bundle: dict, asset_check: dict) -> str:
    ch_rows = '\n'.join(
        f"<tr><td>{c['chapterId']}</td><td>{html.escape(c['chapterSlug'])}</td><td>{html.escape(c['eraKey'])}</td>"
        f"<td>{html.escape(c['nameZh'])}</td><td>{c['missionIds'][0]}–{c['missionIds'][-1]}</td>"
        f"<td><code>{html.escape(c['coverAsset'])}</code></td></tr>"
        for c in bundle['chapters']
    )
    sc_rows = '\n'.join(
        f"<tr><td>{s['scenarioId']}</td><td>{html.escape(s['scenarioSlug'])}</td><td>{html.escape(s['baseYear'])}</td>"
        f"<td>{html.escape(s['nameZh'])}</td><td><code>{html.escape(s['eraSaveFile'])}</code> / <code>mcs1–6.sav</code></td>"
        f"<td>{len(s['polityIds'])} 政权</td></tr>"
        for s in bundle['scenarios']
    )
    gen_rows = '\n'.join(
        f"<tr><td>{g['generalId']}</td><td>{html.escape(g['nameZh'])}</td><td>{html.escape(g['titleZh'])}</td>"
        f"<td>{html.escape(g['factionZh'])}</td><td>{g['signatureWeaponId']} ({html.escape(g['signatureWeaponNameZh'])})</td>"
        f"<td>{g['signatureSkillId']}</td></tr>"
        for g in bundle['generals']
    )
    menu_rows = '\n'.join(
        f"<tr><td>{ep['poolIndex']}</td><td><code>{html.escape(ep['eraKey'])}</code></td><td><code>{html.escape(ep['bgmKey'])}</code></td>"
        f"<td>{html.escape(ep['titleZh'])}</td><td>{html.escape(ep['years'])}</td></tr>"
        for ep in bundle['menu_pool']
    )

    return f"""<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8"/>
<title>ANANKE 前传数据与占位调试中心</title>
<style>
  body {{ font-family: system-ui, sans-serif; margin: 24px; background: #141210; color: #ece4d4; }}
  h1, h2 {{ color: #e2b866; }}
  table {{ border-collapse: collapse; width: 100%; margin: 12px 0 28px; font-size: 13px; }}
  th, td {{ border: 1px solid #3c342b; padding: 6px 10px; text-align: left; }}
  th {{ background: #26201a; color: #e2b866; }}
  code {{ background: #221d18; padding: 2px 5px; border-radius: 3px; color: #9ad1b4; }}
  .badge {{ display: inline-block; padding: 4px 10px; border-radius: 4px; background: #1f4d36; color: #9be7bd; font-weight: bold; }}
</style>
</head>
<body>
<h1>ANANKE — 前传 12 章 48 关、10 大王国会战与 14 套主菜单调试入口</h1>
<p><span class="badge">占位图核验: {asset_check['status']} ({asset_check['checked']} 项，缺失 {asset_check['missingCount']})</span>
 · 原版衔接：<code>CH12_M04 (28048)</code> → 原版首章 <code>10101 (AD 451 沙隆之战)</code>；王国会战 <code>110 (AD 395)</code> → 原版 <code>Id=1 (AD 452)</code></p>

<h2>一、前传战役 12 章（ID 201–212，共 48 关 28001–28048）</h2>
<table><thead><tr><th>章ID</th><th>Slug</th><th>时代键</th><th>章节名</th><th>关卡ID段</th><th>占位封面路径</th></tr></thead><tbody>{ch_rows}</tbody></table>

<h2>二、前传王国会战 10 大剧本（ID 101–110）与双轨独立读档槽</h2>
<table><thead><tr><th>剧本ID</th><th>Slug</th><th>基准年</th><th>剧本名称</th><th>双轨独立读档文件</th><th>参战势力数</th></tr></thead><tbody>{sc_rows}</tbody></table>

<h2>三、14 套时代动态主菜单与 BGM 绑定池（无未完成时代入池）</h2>
<table><thead><tr><th>池索引</th><th>时代键</th><th>配对BGM键</th><th>时代标题</th><th>年份跨度</th></tr></thead><tbody>{menu_rows}</tbody></table>

<h2>四、前传古代将领、专武与专属技能（59001–59042）</h2>
<table><thead><tr><th>将领ID</th><th>姓名</th><th>称号</th><th>势力</th><th>专武ID (26101+)</th><th>专属技能ID (880001+)</th></tr></thead><tbody>{gen_rows}</tbody></table>
</body>
</html>
"""


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--chapter', type=int, help='查询指定前传章节 ID (201-212)')
    ap.add_argument('--mission', type=int, help='查询指定前传关卡 ID (28001-28048)')
    ap.add_argument('--conquest', type=int, help='查询指定王国会战剧本 ID (101-110)')
    ap.add_argument('--general', type=int, help='查询指定将领 ID (59001-59042)')
    ap.add_argument('--verify-assets', action='store_true', help='仅输出占位资源核验结果')
    args = ap.parse_args()

    bundle = load_bundle()
    check = verify_assets(bundle)
    HUB_HTML_OUT.parent.mkdir(parents=True, exist_ok=True)
    HUB_HTML_OUT.write_text(render_html(bundle, check), encoding='utf-8')

    if args.chapter:
        print(json.dumps([c for c in bundle['chapters'] if c['chapterId'] == args.chapter], ensure_ascii=False, indent=2))
    elif args.mission:
        print(json.dumps([m for m in bundle['missions'] if m['missionId'] == args.mission], ensure_ascii=False, indent=2))
    elif args.conquest:
        print(json.dumps([s for s in bundle['scenarios'] if s['scenarioId'] == args.conquest], ensure_ascii=False, indent=2))
    elif args.general:
        print(json.dumps([g for g in bundle['generals'] if g['generalId'] == args.general], ensure_ascii=False, indent=2))
    else:
        print(json.dumps({
            'hubHtml': str(HUB_HTML_OUT.relative_to(ROOT)),
            'assetVerification': check,
            'counts': {k: len(v) for k, v in bundle.items()},
        }, ensure_ascii=False, indent=2))
    if check['status'] != 'PASS':
        raise SystemExit(1)


if __name__ == '__main__':
    main()
