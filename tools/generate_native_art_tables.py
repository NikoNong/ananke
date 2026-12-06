#!/usr/bin/env python3
"""生成 ANANKE 纯净战役封面与关卡背景绑定 C 头文件（仅保留原版 52 章 437 关 + 前传 12 章 48 关，彻底剔除 52-58 / 27401-27964）。"""
import csv
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LEGACY_JSON = ROOT / 'project' / 'evidence' / 'legacy-campaign-art' / 'legacy_campaign_artwork_bindings.json'
LEGACY_CSV = ROOT / 'project' / 'evidence' / 'legacy-campaign-art' / '旧工程战役章节封面与关卡背景导出总表.csv'
PREQUEL_CHAPTERS = ROOT / 'build' / 'generated' / 'data' / 'ananke_chapters.json'
PREQUEL_MISSIONS = ROOT / 'build' / 'generated' / 'data' / 'ananke_missions.json'
OUT_HEADER = ROOT / 'src' / 'native' / 'generated' / 'ananke_campaign_art_tables.h'


def generate_header() -> dict:
    legacy = json.loads(LEGACY_JSON.read_text(encoding='utf-8'))
    chapters_pre = json.loads(PREQUEL_CHAPTERS.read_text(encoding='utf-8'))
    missions_pre = json.loads(PREQUEL_MISSIONS.read_text(encoding='utf-8'))

    retained_chapters = [c for c in legacy['chapters'] if c['chapterIndex0Based'] <= 51]
    assert len(retained_chapters) == 52

    stage_to_chapter: list[tuple[int, int]] = []
    chapter_focus: list[tuple[int, int, int]] = []
    stage_paths: dict[int, str] = {}

    for ch in retained_chapters:
        idx = ch['chapterIndex0Based']
        fx = int(round(ch['focusXY'][0] * 10000))
        fy = int(round(ch['focusXY'][1] * 10000))
        chapter_focus.append((idx, fx, fy))
        for st in ch['stages']:
            assert not (27401 <= st <= 27964), f'违禁薪火史关卡漏网: {st}'
            stage_to_chapter.append((st, idx))

    # 从 CSV 补全全部 437 个保留关卡背景路径（包含章节索引为 -1 的独立原版保留关 11039）
    with LEGACY_CSV.open('r', encoding='utf-8-sig', newline='') as f:
        for row in csv.DictReader(f):
            st = int(row['关卡ID(StageId)'])
            decision = row['迁移处置决定']
            if not decision.startswith('保留'):
                assert 27401 <= st <= 27964 or int(row['章节索引(0起)']) >= 52
                continue
            assert not (27401 <= st <= 27964), f'违禁薪火史关卡漏网: {st}'
            rel = row['关卡背景标准图路径']
            if rel.startswith('assets/'):
                rel = rel[len('assets/'):]
            stage_paths[st] = rel

    assert len(stage_paths) == 437, f'预期 437 个原版保留关，实际 {len(stage_paths)}'

    # 追加前传 12 章 (201..212) 与 48 关 (28001..28048)
    for ch in chapters_pre:
        chapter_focus.append((ch['chapterId'], 5000, 5000))
    for m in missions_pre:
        mid = m['missionId']
        cid = m['chapterId']
        stage_to_chapter.append((mid, cid))
        stage_paths[mid] = f'image/ananke/stages/stage_{mid}.webp'

    stage_to_chapter.sort(key=lambda x: x[0])
    stage_paths_sorted = sorted(stage_paths.items(), key=lambda x: x[0])
    chapter_focus.sort(key=lambda x: x[0])

    lines = [
        '/* 自动生成文件：ANANKE 战役封面与关卡背景纯净绑定表（已彻底剥离 F034 旧薪火史 52-58 / 27401-27964）。 */',
        '#ifndef ANANKE_CAMPAIGN_ART_TABLES_H',
        '#define ANANKE_CAMPAIGN_ART_TABLES_H',
        '',
        '#define ANANKE_STOCK_RETAINED_CHAPTERS 52u',
        '#define ANANKE_STOCK_RETAINED_STAGES 437u',
        '#define ANANKE_PREQUEL_CHAPTERS 12u',
        '#define ANANKE_PREQUEL_STAGES 48u',
        '#define ANANKE_TOTAL_CHAPTERS 64u',
        '#define ANANKE_TOTAL_STAGES 485u',
        '',
        'typedef struct {',
        '    unsigned int stage_id;',
        '    unsigned int chapter_id;',
        '} AnankeStageChapterRow;',
        '',
        'typedef struct {',
        '    unsigned int chapter_id;',
        '    unsigned short focus_x_bp;',
        '    unsigned short focus_y_bp;',
        '} AnankeChapterFocusRow;',
        '',
        'typedef struct {',
        '    unsigned int stage_id;',
        '    const char *asset_path;',
        '} AnankeStageAssetRow;',
        '',
        'static const AnankeStageChapterRow ananke_stage_chapter_rows[] = {',
    ]
    for st, cid in stage_to_chapter:
        lines.append(f'    {{{st}u, {cid}u}},')
    lines.extend([
        '};',
        '',
        'static const AnankeChapterFocusRow ananke_chapter_focus_rows[] = {',
    ])
    for cid, fx, fy in chapter_focus:
        lines.append(f'    {{{cid}u, {fx}u, {fy}u}},')
    lines.extend([
        '};',
        '',
        'static const AnankeStageAssetRow ananke_stage_asset_rows[] = {',
    ])
    for st, path in stage_paths_sorted:
        lines.append(f'    {{{st}u, "{path}"}},')
    lines.extend([
        '};',
        '',
        '#endif /* ANANKE_CAMPAIGN_ART_TABLES_H */',
        '',
    ])

    OUT_HEADER.parent.mkdir(parents=True, exist_ok=True)
    OUT_HEADER.write_text('\n'.join(lines), encoding='utf-8')
    return {
        'retainedChapters': len(retained_chapters),
        'retainedStageChapterPairs': len(stage_to_chapter) - len(missions_pre),
        'retainedStageBackgrounds': 437,
        'prequelChapters': len(chapters_pre),
        'prequelStages': len(missions_pre),
        'totalStageBackgrounds': len(stage_paths_sorted),
        'headerPath': str(OUT_HEADER.relative_to(ROOT)),
    }


if __name__ == '__main__':
    print(json.dumps(generate_header(), ensure_ascii=False, indent=2))
