#!/usr/bin/env python3
"""ANANKE 前传 12 章 48 关、10 大王国会战、42 将领与 20 古代兵种史料导表与命名空间校验工具。"""
import argparse
import csv
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CSV_DIR = ROOT / 'project' / 'data' / 'gemini-history' / 'data'
OUT_DIR = ROOT / 'build' / 'generated' / 'data'
REPORT_PATH = ROOT / 'reports' / 'prequel_data_validation.json'

# 严格命名空间边界（specs_v1.2/稳定ID与跨角色命名空间规范_v1.2.md）
CHAPTER_ID_BASE = 201          # 201..212 (12章)
MISSION_ID_BASE = 28001        # 28001..28048 (48关)
CONQUEST_ID_BASE = 101         # 101..110 (10大前传王国会战)
GENERAL_ID_RANGE = (59001, 59999)
POLITY_ID_BASE = 2001          # 2001..2499
UNIT_ID_BASE = 400001          # 400001..400499
WEAPON_ID_BASE = 26101         # 26101..26499
SIG_SKILL_ID_BASE = 880001     # 880001..880999

FORBIDDEN_BRANDS = ('天命之轮', '天轮', 'TMZL', 'cn.lucian.ttzl')

CHAPTER_SLUGS = {
    1: 'ch_01_troy',
    2: 'ch_02_bronze_archaic',
    3: 'ch_03_persian_wars',
    4: 'ch_04_peloponnesian',
    5: 'ch_05_alexander',
    6: 'ch_06_hellenistic_diadochi',
    7: 'ch_07_roman_punic',
    8: 'ch_08_caesar_civil_war',
    9: 'ch_09_pax_romana',
    10: 'ch_10_third_century_crisis',
    11: 'ch_11_tetrarchy_constantine',
    12: 'ch_12_late_antiquity',
}

ERA_MENU_POOL = [
    {'poolIndex': 1, 'group': 'prequel', 'eraKey': 'epic', 'bgmKey': 'menu.epic', 'titleZh': '青铜晚期·特洛伊与归途', 'years': 'BC 1194–BC 1180'},
    {'poolIndex': 2, 'group': 'prequel', 'eraKey': 'archaic', 'bgmKey': 'menu.archaic', 'titleZh': '古风时代·亚述与波斯兴起', 'years': 'BC 750–BC 500'},
    {'poolIndex': 3, 'group': 'prequel', 'eraKey': 'classical', 'bgmKey': 'menu.classical', 'titleZh': '古典希腊·希波与伯罗奔尼撒', 'years': 'BC 499–BC 362'},
    {'poolIndex': 4, 'group': 'prequel', 'eraKey': 'hellenistic', 'bgmKey': 'menu.hellenistic', 'titleZh': '马其顿与希腊化列国', 'years': 'BC 336–BC 168'},
    {'poolIndex': 5, 'group': 'prequel', 'eraKey': 'republic', 'bgmKey': 'menu.republic', 'titleZh': '罗马共和国·布匿至内战', 'years': 'BC 264–BC 27'},
    {'poolIndex': 6, 'group': 'prequel', 'eraKey': 'empire', 'bgmKey': 'menu.empire', 'titleZh': '罗马帝国盛期', 'years': 'BC 27–AD 235'},
    {'poolIndex': 7, 'group': 'prequel', 'eraKey': 'crisis', 'bgmKey': 'menu.crisis', 'titleZh': '三世纪危机与帝国分裂', 'years': 'AD 235–AD 284'},
    {'poolIndex': 8, 'group': 'prequel', 'eraKey': 'late_roman', 'bgmKey': 'menu.late_roman', 'titleZh': '帝国晚期与分治转折', 'years': 'AD 284–AD 450'},
    {'poolIndex': 9, 'group': 'stock_merged', 'eraKey': 'migration_justinian', 'bgmKey': 'menu.migration_justinian', 'titleZh': '民族大迁徙与查士丁尼', 'years': 'AD 452–AD 630'},
    {'poolIndex': 10, 'group': 'stock_merged', 'eraKey': 'carolingian_viking', 'bgmKey': 'menu.carolingian_viking', 'titleZh': '加洛林与维京时代', 'years': 'AD 715–AD 1026'},
    {'poolIndex': 11, 'group': 'stock_merged', 'eraKey': 'norman_crusade', 'bgmKey': 'menu.norman_crusade', 'titleZh': '诺曼与十字军盛期', 'years': 'AD 1066–AD 1194'},
    {'poolIndex': 12, 'group': 'stock_merged', 'eraKey': 'mongol_13c', 'bgmKey': 'menu.mongol_13c', 'titleZh': '蒙古西征与十三世纪', 'years': 'AD 1204–AD 1312'},
    {'poolIndex': 13, 'group': 'stock_merged', 'eraKey': 'hundred_years', 'bgmKey': 'menu.hundred_years', 'titleZh': '百年战争与东欧兴起', 'years': 'AD 1326–AD 1425'},
    {'poolIndex': 14, 'group': 'stock_merged', 'eraKey': 'renaissance_1453', 'bgmKey': 'menu.renaissance_1453', 'titleZh': '1453金角湾与火药黎明', 'years': 'AD 1453–AD 1553'},
]

# 中文势力短名 -> 稳定英文 slug 映射，避免导出带乱码或仅数字 ID
POLITY_SLUG_MAP = {
    '迈锡尼联军': 'mycenaean_league',
    '弗提亚弥尔米冬': 'phthia_myrmidons',
    '伊萨卡': 'ithaca',
    '特洛伊／维卢萨': 'troy_wilusa',
    '吕基亚': 'lycia',
    '赫梯帝国晚期': 'late_hittite_empire',
    '亚述中王国': 'middle_assyria',
    '新巴比伦帝国': 'neo_babylonian_empire',
    '吕底亚王国': 'lydia',
    '米底王国': 'media',
    '阿契美尼德波斯': 'achaemenid_persia',
    '埃及第二十六王朝': 'egypt_26th_dynasty',
    '斯巴达／伯罗奔尼撒同盟': 'sparta_peloponnesian',
    '雅典城邦': 'athens_archaic',
    '伊奥尼亚城邦': 'ionian_cities',
    '西徐亚草原游牧部族': 'scythian_steppe',
    '雅典与提洛同盟': 'athens_delian_league',
    '阿契美尼德波斯帝国': 'achaemenid_empire',
    '斯巴达联邦': 'spartan_league',
    '叙拉古': 'syracuse',
    '迦太基商业共和国': 'carthage_archaic',
    '马其顿王国': 'macedon',
    '科林斯同盟城邦': 'corinthian_league',
    '波斯帝国': 'persian_empire_darius',
    '斯巴达': 'sparta',
    '埃及总督区': 'satrapy_egypt',
    '巴克特里亚—粟特总督': 'bactria_sogdiana',
    '难陀／孔雀兴起边缘': 'nanda_maurya_frontier',
    '安提柯亚洲王国': 'antigonid_asia',
    '托勒密埃及': 'ptolemaic_egypt',
    '塞琉古帝国': 'seleucid_empire',
    '利西马科斯色雷斯王国': 'lysimachus_thrace',
    '卡山德马其顿': 'cassander_macedon',
    '伊庇鲁斯': 'epirus',
    '罗马共和国早期': 'roman_republic_early',
    '迦太基共和国': 'carthage_republic',
    '罗马共和国': 'roman_republic',
    '汉尼拔巴卡军团': 'barcid_carthage',
    '马其顿安提柯王朝': 'antigonid_macedon',
    '埃及托勒密王朝': 'ptolemaic_kingdom',
    '叙拉古（阿基米德守城）': 'syracuse_archimedes',
    '凯撒高卢军团': 'caesar_gaul_legions',
    '庞培元老院派': 'pompey_senate',
    '埃及托勒密晚期': 'ptolemaic_late',
    '帕提亚（安息）帝国': 'parthian_empire',
    '日耳曼苏维汇诸部': 'germanic_suebi',
    '亚美尼亚': 'armenia',
    '努米底亚': 'numidia',
    '罗马帝国（图拉真亲征军团）': 'roman_empire_trajan',
    '帕提亚阿萨息王朝': 'parthia_arsacid',
    '达契亚残部／萨尔马提亚罗克索兰尼部': 'sarmatian_roxolani',
    '日耳曼莱茵—多瑙诸部': 'germanic_limes_tribes',
    '库施／阿克苏姆商路政权': 'kush_axum',
    '罗马本土': 'roman_central_aurelian',
    '高卢帝国': 'gallic_empire',
    '帕尔米拉帝国': 'palmyrene_empire',
    '萨珊波斯帝国': 'sassanid_empire',
    '哥特人': 'goths_black_sea',
    '阿勒曼尼人／汪达尔人': 'alamanni_vandals',
    '西罗马帝国': 'western_roman_empire',
    '东罗马帝国': 'eastern_roman_empire',
    '西哥特盟邦军团': 'visigoth_foederati',
    '莱茵法兰克诸部': 'rhine_franks',
    '阿勒曼尼人': 'alamanni',
    '汪达尔与阿兰迁徙前夜部族': 'vandals_alans',
    '盎格鲁—撒克逊北海沿岸部族': 'anglo_saxons',
    '皮克特人': 'picts',
    '北非毛里叛军': 'mauri_gildo',
    '匈人草原前锋': 'hun_vanguard',
}


def read_csv(name: str) -> list[dict]:
    path = CSV_DIR / name
    with path.open('r', encoding='utf-8-sig', newline='') as f:
        return list(csv.DictReader(f))


def slugify_fallback(raw: str, prefix: str, idx: int) -> str:
    ascii_part = re.sub(r'[^a-z0-9]+', '_', raw.lower()).strip('_')
    return f'{prefix}_{ascii_part}' if ascii_part else f'{prefix}_{idx:03d}'


def parse_polities_field(text: str) -> list[dict]:
    parts = [p.strip() for p in text.split('、') if p.strip()]
    parsed = []
    for item in parts:
        m = re.match(r'^(.+?)（([^）]+)）$', item)
        if m:
            parsed.append({'nameZh': m.group(1).strip(), 'rulerOrNoteZh': m.group(2).strip()})
        else:
            parsed.append({'nameZh': item, 'rulerOrNoteZh': ''})
    return parsed


def build_all(check_only: bool = False) -> dict:
    missions_csv = read_csv('chapters_48_missions.csv')
    conquests_csv = read_csv('ancient_conquest_scenarios_and_polities.csv')
    generals_csv = read_csv('ancient_generals_roster.csv')
    units_csv = read_csv('ancient_units_and_ships.csv')

    # 1. 构建 12 章 + 48 关
    chapters_map: dict[int, dict] = {}
    missions_out: list[dict] = []
    for idx, row in enumerate(missions_csv):
        ch_num = int(row['章节号'])
        ch_id = CHAPTER_ID_BASE + ch_num - 1
        mission_id = MISSION_ID_BASE + idx
        slug = row['关卡键(mission_slug)'].strip()
        era_key = row['时代键(era_key)'].strip()

        if ch_id not in chapters_map:
            chapters_map[ch_id] = {
                'chapterId': ch_id,
                'chapterNo': ch_num,
                'chapterSlug': CHAPTER_SLUGS[ch_num],
                'eraKey': era_key,
                'bgmMenuKey': f'menu.{era_key}',
                'nameZh': row['章节名'].strip(),
                'coverAsset': f'assets/image/ananke/chapters/ch_{ch_id}.webp',
                'missionIds': [],
                'joinOriginalAfterCompletion': ch_num == 12,
            }
        chapters_map[ch_id]['missionIds'].append(mission_id)

        next_mission = (mission_id + 1) if idx < len(missions_csv) - 1 else 10101
        missions_out.append({
            'missionId': mission_id,
            'missionSlug': slug,
            'chapterId': ch_id,
            'chapterNo': ch_num,
            'eraKey': era_key,
            'chapterNameZh': row['章节名'].strip(),
            'missionNameZh': row['关卡名'].strip(),
            'yearAnchor': row['年代锚点'].strip(),
            'historicalNature': row['史料性质'].strip(),
            'playerFactionZh': row['我方／主视角阵营'].strip(),
            'enemyFactionZh': row['敌方阵营'].strip(),
            'locationZh': row['地理位置'].strip(),
            'sourcesZh': row['核心文献与考古出处'].strip(),
            'mechanicsZh': row['核心战术与关卡机制'].strip(),
            'designBoundaryZh': row['内部改编与设计边界说明'].strip(),
            'backgroundAsset': f'assets/image/ananke/stages/stage_{mission_id}.webp',
            'unlockPrevMissionId': (mission_id - 1) if idx > 0 else None,
            'unlockNextMissionId': next_mission,
            'joinsOriginalFirstChapter': (slug == 'CH12_M04'),
        })

    chapters_out = [chapters_map[k] for k in sorted(chapters_map)]

    # 2. 构建 10 大前传王国会战剧本 + 独立国家/城邦映射表 (2001..2499)
    polities_registry: dict[tuple[str, str], dict] = {}
    polities_out: list[dict] = []
    scenarios_out: list[dict] = []
    next_polity_id = POLITY_ID_BASE

    for idx, row in enumerate(conquests_csv):
        cid = CONQUEST_ID_BASE + idx
        era_key = row['对应时代键'].strip()
        scenario_slug = row['剧本键(scenario_slug)'].strip()
        raw_polities = parse_polities_field(row['主要参战国家／城邦／部族与统治者'])
        scenario_polity_ids = []

        for pinfo in raw_polities:
            pname = pinfo['nameZh']
            pkey = (era_key, pname)
            if pkey not in polities_registry:
                base_slug = POLITY_SLUG_MAP.get(pname) or slugify_fallback(pname, 'polity', next_polity_id)
                pol_slug = f'pol_{era_key}_{base_slug}'
                entry = {
                    'polityId': next_polity_id,
                    'politySlug': pol_slug,
                    'eraKey': era_key,
                    'nameZh': pname,
                    'rulerOrNoteZh': pinfo['rulerOrNoteZh'],
                    'scenarioIds': [cid],
                    'conquestPopBonusFormula': 'min(ceil(baseCapacity/6),32)',
                }
                polities_registry[pkey] = entry
                polities_out.append(entry)
                next_polity_id += 1
            else:
                if cid not in polities_registry[pkey]['scenarioIds']:
                    polities_registry[pkey]['scenarioIds'].append(cid)
            scenario_polity_ids.append(polities_registry[pkey]['polityId'])

        scenarios_out.append({
            'scenarioId': cid,
            'scenarioSlug': scenario_slug,
            'baseYear': row['基准年份'].strip(),
            'eraKey': era_key,
            'bgmMenuKey': f'menu.{era_key}',
            'nameZh': row['剧本名称'].strip(),
            'mapScopeZh': row['地图覆盖范围'].strip(),
            'eraConstraintsZh': row['剧本核心机制与时代约束'].strip(),
            'eraSaveFile': f'conquest{cid}.sav',
            'manualSlotsSupported': [f'mcs{i}.sav' for i in range(1, 7)],
            'polityIds': scenario_polity_ids,
            'politiesRawZh': row['主要参战国家／城邦／部族与统治者'].strip(),
        })

    # 3. 构建 97 位古代将领 (59001–59097) + 专武(26101–26197) + 专属技能(880001–880097)
    generals_out: list[dict] = []
    weapons_out: list[dict] = []
    sig_skills_out: list[dict] = []

    generals_sorted = sorted(generals_csv, key=lambda r: int(r['建议预留ID']))
    for row in generals_sorted:
        gid = int(row['建议预留ID'])
        offset = gid - GENERAL_ID_RANGE[0]
        gslug = row['人物键(general_slug)'].strip()
        short_slug = re.sub(r'^gen_', '', gslug)
        wid = WEAPON_ID_BASE + offset
        sid = SIG_SKILL_ID_BASE + offset
        weapon_name = row['关联专武构想'].strip()

        generals_out.append({
            'generalId': gid,
            'generalSlug': gslug,
            'nameZh': row['中文姓名'].strip(),
            'foreignName': row['外文原名与常见异译'].strip(),
            'activeYears': row['生卒或活跃年代'].strip(),
            'categoryZh': row['史诗／史实分类'].strip(),
            'factionZh': row['所属势力'].strip(),
            'troopSpecialtyZh': row['主修兵种'].strip(),
            'titleZh': row['建议历史称号'].strip(),
            'sourceEvidenceZh': row['称号与事迹文献依据'].strip(),
            'signatureWeaponId': wid,
            'signatureWeaponNameZh': weapon_name,
            'signatureSkillId': sid,
            'portraitAsset': f'assets/image/generalphoto/ananke_{gid}.webp',
            'extraSkillSlotCapacity': 8,
            'bioZh': row['游戏内图鉴短传（无AI与制作注记）'].strip(),
            'ravenKeys': {
                'name': f'rg_general_name_{gid}',
                'title': f'rg_general_title_{gid}',
                'bio': f'rg_general_bio_{gid}',
            },
        })
        weapons_out.append({
            'equipmentId': wid,
            'equipmentSlug': f'eq_{short_slug}',
            'ownerGeneralId': gid,
            'nameZh': weapon_name,
            'synergySkillId': sid,
            'growthRule': 'stock-12.4-12.5-compatible',
        })
        sig_skills_out.append({
            'skillId': sid,
            'skillSlug': f'sk_sig_{short_slug}',
            'ownerGeneralId': gid,
            'weaponId': wid,
            'iconAsset': f'assets/image_ananke/signature_{sid}.png',
            'iconSpec': '120x120_RGBA_transparent',
        })

    # 4. 构建 20 种古代兵种与船只 (400001..400020)
    units_out: list[dict] = []
    for idx, row in enumerate(units_csv):
        uid = UNIT_ID_BASE + idx
        uslug = row['兵种键(unit_slug)'].strip()
        units_out.append({
            'unitId': uid,
            'unitSlug': uslug,
            'eraKey': row['适用时代键'].strip(),
            'nameZh': row['兵种／船只名称'].strip(),
            'categoryZh': row['兵种大类'].strip(),
            'armorWeaponResearchZh': row['历史甲胄武器与形制考据'].strip(),
            'battlefieldRoleZh': row['战场定位与地形补给特性'].strip(),
            'stockBalanceAnchorZh': row['原版平衡对标档位'].strip(),
            'cardAsset': f'assets/image/units/unit_{uid}.webp',
            'cardSpec': '458x150',
            'bileResourceKey': f'ananke_{uslug.lower()}',
        })

    # 5. 构建严格 UTF-8 键序的简体中文本地化 Raven 词典
    raven_dict: dict[str, str] = {
        'rg_app_display_name': 'ANANKE',
        'rg_conquest_mode_title': '王国会战',
        'rg_conquest_btn_era_load': '读档',
        'rg_conquest_btn_continue_current': '继续存档',
        'rg_conquest_btn_manual_slots': '手动存档槽',
        'rg_conquest_save_err_empty': '该手动槽位为空，无法读取。',
        'rg_conquest_save_err_corrupt': '存档校验失败或文件已损坏，已保留当前战局。',
        'rg_conquest_save_err_finished': '该战局已结算结束，无法继续读取。',
        'rg_conquest_save_err_era_mismatch': '存档与当前时代战局标识不一致，已取消加载。',
        'rg_conquest_save_delete_confirm': '确认仅删除所选中的存档槽位？其他槽位不受影响。',
        'rg_battle_btn_military_intel': '军情',
        'rg_battle_btn_movement_undo': '移动撤回',
        'rg_general_btn_search_filter': '查将与筛选',
    }
    for ch in chapters_out:
        cid = ch['chapterId']
        raven_dict[f'rg_chapter_name_{cid}'] = ch['nameZh']
    for m in missions_out:
        mid = m['missionId']
        raven_dict[f'rg_stage_name_{mid}'] = m['missionNameZh']
        raven_dict[f'rg_stage_desc_{mid}'] = f"{m['yearAnchor']}｜{m['locationZh']}｜{m['mechanicsZh']}"
    for sc in scenarios_out:
        sid = sc['scenarioId']
        raven_dict[f'rg_conquest_name_{sid}'] = f"{sc['baseYear']} {sc['nameZh']}"
    for pol in polities_out:
        pid = pol['polityId']
        raven_dict[f'rg_country_name_{pid}'] = pol['nameZh']
    for g in generals_out:
        gid = g['generalId']
        raven_dict[f'rg_general_name_{gid}'] = g['nameZh']
        raven_dict[f'rg_general_title_{gid}'] = g['titleZh']
        raven_dict[f'rg_general_bio_{gid}'] = g['bioZh']
    for w in weapons_out:
        wid = w['equipmentId']
        raven_dict[f'rg_equipment_name_{wid}'] = w['nameZh']
    for u in units_out:
        uid = u['unitId']
        raven_dict[f'rg_army_name_{uid}'] = u['nameZh']
    for ep in ERA_MENU_POOL:
        raven_dict[f"rg_menu_era_{ep['eraKey']}"] = f"{ep['titleZh']}（{ep['years']}）"

    # 按 UTF-8 字节序排序（Raven 词典铁律）
    sorted_raven = dict(sorted(raven_dict.items(), key=lambda kv: kv[0].encode('utf-8')))

    # 6. 命名空间、冲突、零韩文与红线自检
    checks = {
        'chaptersCount': len(chapters_out),
        'missionsCount': len(missions_out),
        'conquestScenariosCount': len(scenarios_out),
        'politiesCount': len(polities_out),
        'generalsCount': len(generals_out),
        'weaponsCount': len(weapons_out),
        'signatureSkillsCount': len(sig_skills_out),
        'unitsCount': len(units_out),
        'menuEraPoolCount': len(ERA_MENU_POOL),
        'ravenKeysCount': len(sorted_raven),
    }

    assert checks['chaptersCount'] == 12
    assert checks['missionsCount'] == 48
    assert checks['conquestScenariosCount'] == 10
    assert checks['generalsCount'] == 97
    assert checks['unitsCount'] == 20
    assert checks['menuEraPoolCount'] == 14

    chapter_ids = [c['chapterId'] for c in chapters_out]
    mission_ids = [m['missionId'] for m in missions_out]
    scenario_ids = [s['scenarioId'] for s in scenarios_out]
    general_ids = [g['generalId'] for g in generals_out]
    polity_ids = [p['polityId'] for p in polities_out]
    unit_ids = [u['unitId'] for u in units_out]
    weapon_ids = [w['equipmentId'] for w in weapons_out]
    skill_ids = [s['skillId'] for s in sig_skills_out]

    assert chapter_ids == list(range(201, 213))
    assert mission_ids == list(range(28001, 28049))
    assert scenario_ids == list(range(101, 111))
    assert general_ids == list(range(59001, 59098))
    assert all(2001 <= pid <= 2499 for pid in polity_ids)
    assert all(400001 <= uid <= 400499 for uid in unit_ids)
    assert weapon_ids == list(range(26101, 26198))
    assert skill_ids == list(range(880001, 880098))
    # 确认没有与旧薪火史 27401-27964 / 52-58 或旧将领 58001-58099 冲突
    assert not any(27401 <= mid <= 27964 for mid in mission_ids)
    assert not any(52 <= cid <= 58 for cid in chapter_ids)
    assert not any(58001 <= gid <= 58099 for gid in general_ids)
    assert missions_out[-1]['missionSlug'] == 'CH12_M04'
    assert missions_out[-1]['unlockNextMissionId'] == 10101

    # 检查无禁用品牌残留及 0 韩文字符残留
    serialized_all = json.dumps({
        'chapters': chapters_out,
        'missions': missions_out,
        'scenarios': scenarios_out,
        'polities': polities_out,
        'generals': generals_out,
        'units': units_out,
        'raven': sorted_raven,
    }, ensure_ascii=False)
    for bad in FORBIDDEN_BRANDS:
        if bad in serialized_all:
            raise AssertionError(f'检测到违禁品牌字样残留: {bad}')
    hangul_hits = re.findall(r'[\u1100-\u11FF\u3130-\u318F\uAC00-\uD7AF]', serialized_all)
    if hangul_hits:
        raise AssertionError(f'检测到韩文字符残留: {hangul_hits[:10]}')

    if not check_only:
        OUT_DIR.mkdir(parents=True, exist_ok=True)
        (OUT_DIR / 'ananke_chapters.json').write_text(json.dumps(chapters_out, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        (OUT_DIR / 'ananke_missions.json').write_text(json.dumps(missions_out, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        (OUT_DIR / 'ananke_conquest_scenarios.json').write_text(json.dumps(scenarios_out, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        (OUT_DIR / 'ananke_polities.json').write_text(json.dumps(polities_out, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        (OUT_DIR / 'ananke_generals.json').write_text(json.dumps(generals_out, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        (OUT_DIR / 'ananke_weapons.json').write_text(json.dumps(weapons_out, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        (OUT_DIR / 'ananke_signature_skills.json').write_text(json.dumps(sig_skills_out, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        (OUT_DIR / 'ananke_units.json').write_text(json.dumps(units_out, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        (OUT_DIR / 'ananke_menu_era_pool.json').write_text(json.dumps(ERA_MENU_POOL, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        (OUT_DIR / 'ananke_raven_zh_cn.json').write_text(json.dumps(sorted_raven, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        raven_lines = [f'{k}={v.replace(chr(10), " ")}' for k, v in sorted_raven.items()]
        (OUT_DIR / 'ananke_raven_zh_cn.txt').write_text('\n'.join(raven_lines) + '\n', encoding='utf-8')

    validation_report = {
        'schema': 1,
        'status': 'PASS',
        'counts': checks,
        'idRanges': {
            'chapters': [min(chapter_ids), max(chapter_ids)],
            'missions': [min(mission_ids), max(mission_ids)],
            'conquestScenarios': [min(scenario_ids), max(scenario_ids)],
            'polities': [min(polity_ids), max(polity_ids)],
            'generals': [min(general_ids), max(general_ids)],
            'weapons': [min(weapon_ids), max(weapon_ids)],
            'signatureSkills': [min(skill_ids), max(skill_ids)],
            'units': [min(unit_ids), max(unit_ids)],
        },
        'ch12JoinTargetMissionId': 10101,
        'ch12JoinTargetEra': 'AD 451/452',
        'ravenStrictUtf8Sorted': True,
        'forbiddenBrandingCount': 0,
        'hangulCharCount': 0,
    }
    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps(validation_report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return validation_report


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--check', action='store_true', help='仅校验不重写生成数据文件（若已生成）')
    args = ap.parse_args()
    res = build_all(check_only=args.check)
    print(json.dumps(res, ensure_ascii=False, indent=2))
