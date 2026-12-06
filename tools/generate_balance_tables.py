#!/usr/bin/env python3
"""Generate differentiated balance tables for ANANKE's 20 ancient units (400001-400020) and 97 generals (59001-59097)."""
from __future__ import annotations

import hashlib
import itertools
import json
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STOCK_JSON_DIR = ROOT / "baselines/purgatory-12.5/unsealed/assets/json"
GEN_DATA_DIR = ROOT / "build/generated/data"
OUT_UNITS = ROOT / "project/data/ananke_units_balance.json"
OUT_GENERALS = ROOT / "project/data/ananke_generals_balance.json"

# 20 ancient units (400001..400020) with grounded historical balance & verified stock ancient Models/ArmyPics
UNITS_SPEC = [
    {"unitId": 400001, "Type": 1, "Quality": 2, "Attack": 42, "Defense": 28, "HP": 230, "Mobility": 7,  "MinRange": 1, "MaxRange": 1, "Population": 7,  "StageCostMaterial": 110, "StageCostIndustry": 20,  "Model": 1016, "ArmyPic": 2,  "TemplateId": 80006,  "Era": "epic"},
    {"unitId": 400002, "Type": 2, "Quality": 3, "Attack": 64, "Defense": 26, "HP": 225, "Mobility": 11, "MinRange": 1, "MaxRange": 1, "Population": 9,  "StageCostMaterial": 190, "StageCostIndustry": 65,  "Model": 1030, "ArmyPic": 12, "TemplateId": 510002, "Era": "epic"},
    {"unitId": 400003, "Type": 4, "Quality": 2, "Attack": 48, "Defense": 22, "HP": 250, "Mobility": 9,  "MinRange": 1, "MaxRange": 2, "Population": 8,  "StageCostMaterial": 220, "StageCostIndustry": 110, "Model": 1116, "ArmyPic": 24, "TemplateId": 4010,   "Era": "epic"},
    {"unitId": 400004, "Type": 1, "Quality": 3, "Attack": 50, "Defense": 44, "HP": 260, "Mobility": 7,  "MinRange": 1, "MaxRange": 1, "Population": 8,  "StageCostMaterial": 140, "StageCostIndustry": 35,  "Model": 1013, "ArmyPic": 3,  "TemplateId": 80002,  "Era": "archaic"},
    {"unitId": 400005, "Type": 1, "Quality": 4, "Attack": 64, "Defense": 56, "HP": 295, "Mobility": 7,  "MinRange": 1, "MaxRange": 1, "Population": 10, "StageCostMaterial": 240, "StageCostIndustry": 80,  "Model": 1400, "ArmyPic": 7,  "TemplateId": 81113,  "Era": "classical"},
    {"unitId": 400006, "Type": 3, "Quality": 3, "Attack": 68, "Defense": 20, "HP": 190, "Mobility": 8,  "MinRange": 1, "MaxRange": 2, "Population": 6,  "StageCostMaterial": 180, "StageCostIndustry": 90,  "Model": 1003, "ArmyPic": 20, "TemplateId": 520003, "Era": "classical"},
    {"unitId": 400007, "Type": 1, "Quality": 4, "Attack": 58, "Defense": 46, "HP": 280, "Mobility": 8,  "MinRange": 1, "MaxRange": 2, "Population": 10, "StageCostMaterial": 230, "StageCostIndustry": 85,  "Model": 1060, "ArmyPic": 7,  "TemplateId": 80003,  "Era": "classical"},
    {"unitId": 400008, "Type": 4, "Quality": 3, "Attack": 64, "Defense": 34, "HP": 305, "Mobility": 10, "MinRange": 1, "MaxRange": 2, "Population": 10, "StageCostMaterial": 300, "StageCostIndustry": 165, "Model": 1085, "ArmyPic": 26, "TemplateId": 49201,  "Era": "classical"},
    {"unitId": 400009, "Type": 1, "Quality": 4, "Attack": 60, "Defense": 60, "HP": 285, "Mobility": 6,  "MinRange": 1, "MaxRange": 1, "Population": 9,  "StageCostMaterial": 200, "StageCostIndustry": 65,  "Model": 1020, "ArmyPic": 7,  "TemplateId": 88813,  "Era": "hellenistic"},
    {"unitId": 400010, "Type": 2, "Quality": 4, "Attack": 82, "Defense": 48, "HP": 265, "Mobility": 10, "MinRange": 1, "MaxRange": 1, "Population": 12, "StageCostMaterial": 280, "StageCostIndustry": 140, "Model": 1019, "ArmyPic": 13, "TemplateId": 510003, "Era": "hellenistic"},
    {"unitId": 400011, "Type": 1, "Quality": 5, "Attack": 74, "Defense": 62, "HP": 315, "Mobility": 7,  "MinRange": 1, "MaxRange": 1, "Population": 12, "StageCostMaterial": 310, "StageCostIndustry": 110, "Model": 1399, "ArmyPic": 10, "TemplateId": 500009, "Era": "hellenistic"},
    {"unitId": 400012, "Type": 2, "Quality": 4, "Attack": 92, "Defense": 78, "HP": 420, "Mobility": 7,  "MinRange": 1, "MaxRange": 1, "Population": 15, "StageCostMaterial": 340, "StageCostIndustry": 160, "Model": 1014, "ArmyPic": 14, "TemplateId": 85117,  "Era": "hellenistic"},
    {"unitId": 400013, "Type": 7, "Quality": 4, "Attack": 84, "Defense": 22, "HP": 215, "Mobility": 6,  "MinRange": 2, "MaxRange": 3, "Population": 11, "StageCostMaterial": 270, "StageCostIndustry": 175, "Model": 1132, "ArmyPic": 53, "TemplateId": 3014,   "Era": "hellenistic"},
    {"unitId": 400014, "Type": 1, "Quality": 3, "Attack": 54, "Defense": 44, "HP": 290, "Mobility": 8,  "MinRange": 1, "MaxRange": 1, "Population": 9,  "StageCostMaterial": 165, "StageCostIndustry": 45,  "Model": 1081, "ArmyPic": 3,  "TemplateId": 80007,  "Era": "republic"},
    {"unitId": 400015, "Type": 2, "Quality": 2, "Attack": 52, "Defense": 20, "HP": 185, "Mobility": 13, "MinRange": 1, "MaxRange": 2, "Population": 6,  "StageCostMaterial": 135, "StageCostIndustry": 40,  "Model": 1028, "ArmyPic": 11, "TemplateId": 510001, "Era": "republic"},
    {"unitId": 400016, "Type": 4, "Quality": 4, "Attack": 74, "Defense": 52, "HP": 365, "Mobility": 8,  "MinRange": 1, "MaxRange": 2, "Population": 13, "StageCostMaterial": 360, "StageCostIndustry": 205, "Model": 1430, "ArmyPic": 26, "TemplateId": 5602,   "Era": "republic"},
    {"unitId": 400017, "Type": 1, "Quality": 4, "Attack": 66, "Defense": 54, "HP": 300, "Mobility": 8,  "MinRange": 1, "MaxRange": 1, "Population": 10, "StageCostMaterial": 250, "StageCostIndustry": 85,  "Model": 1005, "ArmyPic": 7,  "TemplateId": 80008,  "Era": "empire"},
    {"unitId": 400018, "Type": 4, "Quality": 3, "Attack": 58, "Defense": 28, "HP": 275, "Mobility": 11, "MinRange": 1, "MaxRange": 2, "Population": 9,  "StageCostMaterial": 265, "StageCostIndustry": 140, "Model": 80,   "ArmyPic": 28, "TemplateId": 1066,   "Era": "empire"},
    {"unitId": 400019, "Type": 2, "Quality": 4, "Attack": 84, "Defense": 74, "HP": 280, "Mobility": 9,  "MinRange": 1, "MaxRange": 1, "Population": 14, "StageCostMaterial": 320, "StageCostIndustry": 175, "Model": 1062, "ArmyPic": 14, "TemplateId": 510005, "Era": "crisis"},
    {"unitId": 400020, "Type": 1, "Quality": 5, "Attack": 68, "Defense": 52, "HP": 290, "Mobility": 8,  "MinRange": 1, "MaxRange": 1, "Population": 11, "StageCostMaterial": 285, "StageCostIndustry": 90,  "Model": 1009, "ArmyPic": 10, "TemplateId": 80004,  "Era": "late_roman"},
]

# Stock 12.5 Quality scale: 1=Gold (22), 2=Purple (30), 3=Blue (28), 4=Green (17) -> sum = 97
QUALITY_GOLD = {
    59001, 59002, 59003, 59006, 59008, 59009, 59015, 59016, 59017, 59023,
    59024, 59025, 59029, 59030, 59032, 59034, 59039, 59040, 59041, 59077,
    59094, 59095,
}
QUALITY_PURPLE = {
    59004, 59007, 59011, 59012, 59013, 59014, 59018, 59020, 59021, 59022,
    59026, 59027, 59028, 59031, 59033, 59035, 59036, 59038, 59042, 59054,
    59062, 59065, 59066, 59076, 59078, 59081, 59084, 59085, 59091, 59096,
}
QUALITY_BLUE = {
    59005, 59010, 59019, 59037, 59044, 59045, 59046, 59050, 59052, 59055,
    59056, 59057, 59058, 59061, 59063, 59064, 59067, 59068, 59069, 59070,
    59071, 59074, 59075, 59079, 59083, 59086, 59088, 59089,
}
QUALITY_GREEN = {
    59043, 59047, 59048, 59049, 59051, 59053, 59059, 59060, 59072, 59073,
    59080, 59082, 59087, 59090, 59092, 59093, 59097,
}

# Verified stock passive skill pools (all confirmed IsActive=False, CD=0 in stock 12.5 SkillSettings.json)
# Organized into distinct tiers & slots so combinations remain historically appropriate AND unique (max <= 2 identical tuples across all 97)
INFANTRY_CORE = [66104, 66103, 16104, 16103, 11304, 11303, 286, 285, 16404, 16403, 11204, 11203, 14404, 14403]
INFANTRY_SEC  = [11804, 11803, 11504, 11503, 292, 291, 257, 256, 11703, 11702, 249, 248, 67204, 67203, 67845, 11604, 11103, 15503]

CAVALRY_CORE  = [232, 231, 12404, 12403, 12504, 12503, 16504, 16503, 14504, 14503, 12004, 12003]
CAVALRY_SEC   = [12304, 12303, 12302, 15604, 15603, 12104, 12103, 298, 297, 68007, 68006, 68001, 68000, 68013, 67864, 11904, 2833]

RANGED_CORE   = [67619, 67618, 67630, 67629, 2866, 2865, 183, 182, 604, 603, 904, 903]
RANGED_SEC    = [280, 279, 148, 147, 67858, 804, 803, 1103, 1102, 1004, 1003, 12803, 12603, 67637, 67635]

NAVY_CORE     = [13204, 13203, 13202, 220, 219, 218, 14703, 14702, 322, 321, 320, 15803]
NAVY_SEC      = [214, 213, 212, 226, 225, 224, 304, 303, 13303, 13302, 13403, 13503, 13502, 44, 43, 42]

LEADERSHIP_TRAITS = [40102, 40056, 40071, 17101, 19901, 40064, 40062, 40088, 17002, 17301, 16002, 10803, 262, 18202, 40005, 40072, 40128, 40108]
FLAW_OR_CHARACTER_TRAITS = [18801, 40127, 17501, 40058, 18101, 17401, 74, 18401, 40017]

#Archetypes for unique signature skill (880001..880097) -> stock passive archetype ID + Grok icon
SIG_ARCHETYPES = {
    "phalanx":     {"templateSkillId": 66104, "icon": "skill_shield_wall_256.png",    "label": "方阵壁垒"},
    "hero_inf":    {"templateSkillId": 286,   "icon": "equip_horned_sword_256.png",   "label": "破阵锐锋"},
    "royal_cmd":   {"templateSkillId": 40102, "icon": "skill_royal_cry_256.png",      "label": "统帅号令"},
    "chariot":     {"templateSkillId": 232,   "icon": "skill_chariot_charge_256.png", "label": "疾驱冲阵"},
    "heavy_cav":   {"templateSkillId": 12404, "icon": "skill_chariot_charge_256.png", "label": "铁骑踏破"},
    "ranged":      {"templateSkillId": 67630, "icon": "skill_spear_volley_256.png",   "label": "齐射遏敌"},
    "navy":        {"templateSkillId": 13204, "icon": "skill_ram_256.png",            "label": "撞角制海"},
    "siege":       {"templateSkillId": 904,   "icon": "skill_ram_256.png",            "label": "破城重械"},
    "defense":     {"templateSkillId": 16104, "icon": "equip_tusk_helmet_256.png",    "label": "坚壁固守"},
    "logistics":   {"templateSkillId": 40064, "icon": "skill_supply_256.png",         "label": "整军调度"},
}


def pick_army_type(spec: str) -> int:
    # Balanced mapping covering Infantry(1), Cavalry(2), Ranged(3), Navy(4)
    if any(k in spec for k in ("海军", "舰队", "战舰", "长船", "快船", "多桨")):
        return 4
    if any(k in spec for k in ("弓", "标枪", "投石", "远程", "弓骑")):
        if "弓骑" in spec and "步" not in spec and "防御" not in spec:
            return 2
        return 3
    if any(k in spec for k in ("骑", "战车", "战象")):
        if spec.startswith("步兵") or spec.startswith("重步兵") or spec.startswith("方阵步兵") or spec.startswith("老兵军团") or spec.startswith("军团重步兵") or spec.startswith("晚期"):
            return 1
        return 2
    return 1


def pick_fit_unit(gid: int, spec: str, army_type: int) -> int:
    if army_type == 4:
        if gid <= 59005 or gid in (59048, 59053):
            return 400003  # 五十桨长船
        if gid <= 59020 or gid in (59055, 59066):
            return 400008  # 雅典三列桨战舰
        if gid <= 59030 or gid in (59068, 59078):
            return 400016  # 乌鸦吊桥五列桨战舰
        return 400018      # 利布尔纳快船
    if army_type == 3:
        return 400006 if ("标枪" in spec or "弓" in spec or "轻" in spec) else 400013
    if army_type == 2:
        if "战象" in spec or gid == 59020:
            return 400012  # 希腊化战象
        if "战车" in spec or gid <= 59005 or gid == 59043 or gid == 59047 or gid == 59084:
            return 400002  # 青铜双轮战车
        if "具装" in spec or gid in (59036, 59037, 59038, 59039, 59088, 59089, 59092):
            return 400019  # 萨珊铁甲具装骑兵
        if "轻骑" in spec or gid in (59027, 59031, 59071):
            return 400015  # 努米底亚轻骑兵
        return 400010      # 马其顿伙伴骑兵
    # Infantry (army_type == 1)
    if "攻城" in spec:
        return 400013 if gid in (59028, 59066) else 400017
    if gid <= 59005 or (59043 <= gid <= 59053):
        return 400001      # 迈锡尼重装矛兵
    if gid in (59008, 59010, 59012, 59061):
        return 400005      # 斯巴达公民重步兵
    if gid in (59006, 59019, 59054, 59055, 59056):
        return 400007      # 波斯不朽者
    if gid in (59007, 59015, 59057, 59059, 59060, 59062):
        return 400004      # 古风城邦重装步兵
    if gid in (59016, 59018, 59021, 59023, 59063, 59064, 59067):
        return 400009      # 马其顿萨里莎长矛方阵
    if gid in (59022, 59065):
        return 400011      # 银盾军团
    if gid in (59025, 59026, 59069, 59072, 59073, 59074, 59097):
        return 400014      # 波利比乌斯三列中队军团
    if gid in (59041, 59042, 59086, 59087, 59090, 59091, 59093, 59094, 59096):
        return 400020      # 晚期罗马野战军团
    return 400017          # 罗马帝政大队军团


def pick_archetype(gid: int, spec: str, army_type: int) -> str:
    if army_type == 4:
        return "navy"
    if "攻城" in spec:
        return "siege"
    if army_type == 3:
        return "ranged"
    if "战车" in spec or "战象" in spec:
        return "chariot"
    if army_type == 2:
        return "heavy_cav"
    if any(k in spec for k in ("方阵", "圣队", "不死军")):
        return "phalanx"
    if any(k in spec for k in ("防", "筑垒", "守", "城垣", "盾")):
        return "defense"
    if any(k in spec for k in ("调度", "后勤", "总览", "财政")):
        return "logistics"
    if gid in QUALITY_GOLD:
        return "royal_cmd"
    return "hero_inf"


def deterministic_offset(gid: int, salt: str, span: int) -> int:
    digest = hashlib.sha256(f"{gid}:{salt}".encode()).digest()
    return int.from_bytes(digest[:4], "little") % span


def clean_unit_name_zh(name: str) -> str:
    return re.sub(r"（[A-Za-z0-9 /\-·]+）", "", name).strip()


def clean_unit_desc_zh(uid: int, desc: str) -> str:
    if uid == 400020:
        return "晚期帝国野战主力，衔接公元452年东西罗马军制"
    cleaned = desc.replace("（严禁画成波斯卷镰战车）", "").replace("（Diekplous / Periplous）", "")
    cleaned = re.sub(r"（[A-Za-z0-9 /\-·]+）", "", cleaned)
    return cleaned.strip(" ；，")


def build_units(stock_armies: list[dict], gen_units: list[dict]) -> list[dict]:
    stock_by_id = {int(a["Id"]): a for a in stock_armies}
    name_by_id = {int(u["unitId"]): clean_unit_name_zh(u["nameZh"]) for u in gen_units}
    role_by_id = {int(u["unitId"]): clean_unit_desc_zh(int(u["unitId"]), u["battlefieldRoleZh"]) for u in gen_units}

    out = []
    for sp in UNITS_SPEC:
        uid = sp["unitId"]
        tmpl = stock_by_id[sp["TemplateId"]]
        assert tmpl["Model"] == sp["Model"], (uid, tmpl["Model"], sp["Model"])
        assert tmpl["ArmyPic"] == sp["ArmyPic"], (uid, tmpl["ArmyPic"], sp["ArmyPic"])
        assert "Purgatory" not in name_by_id[uid] and "Purgatory" not in role_by_id[uid], (uid, name_by_id[uid], role_by_id[uid])
        out.append({
            "unitId": uid,
            "nameZh": name_by_id[uid],
            "Type": sp["Type"],
            "Quality": sp["Quality"],
            "Attack": sp["Attack"],
            "DamageInterval": tmpl["DamageInterval"],
            "Defense": sp["Defense"],
            "HP": sp["HP"],
            "Mobility": sp["Mobility"],
            "MinRange": sp["MinRange"],
            "MaxRange": sp["MaxRange"],
            "Population": sp["Population"],
            "StageCostMaterial": sp["StageCostMaterial"],
            "StageCostIndustry": sp["StageCostIndustry"],
            "ConquerCostMaterial": int(sp["StageCostMaterial"] * 1.15),
            "ConquerCostIndustry": int(sp["StageCostIndustry"] * 1.15),
            "Model": sp["Model"],
            "ArmyPic": sp["ArmyPic"],
            "AttackMode": tmpl["AttackMode"],
            "DefenseMode": tmpl["DefenseMode"],
            "Feature": tmpl["Feature"],
            "Time": 1,
            "CanReplaceArmy": 0,
            "descZh": role_by_id[uid],
        })

    # Verify anti-template uniqueness
    stat_tuples = {(u["Attack"], u["Defense"], u["HP"], u["Mobility"], u["MinRange"], u["MaxRange"]) for u in out}
    models = {u["Model"] for u in out}
    assert len(stat_tuples) >= 18, f"Expected >= 18 distinct unit stat profiles, got {len(stat_tuples)}"
    assert len(models) >= 12, f"Expected >= 12 distinct stock Models, got {len(models)}"
    return out


def build_generals(stock_skills: list[dict], gen_rows: list[dict]) -> list[dict]:
    skill_by_id = {int(s["Id"]): s for s in stock_skills}
    # Sanity check every skill in our pools exists and is passive
    for pool in (INFANTRY_CORE, INFANTRY_SEC, CAVALRY_CORE, CAVALRY_SEC, RANGED_CORE, RANGED_SEC, NAVY_CORE, NAVY_SEC, LEADERSHIP_TRAITS, FLAW_OR_CHARACTER_TRAITS):
        for sid in pool:
            sk = skill_by_id[sid]
            assert sk["IsActive"] is False and sk["CD"] == 0, f"Skill {sid} is not passive!"
    for arc in SIG_ARCHETYPES.values():
        sk = skill_by_id[arc["templateSkillId"]]
        assert sk["IsActive"] is False and sk["CD"] == 0

    all_ids = {int(g["generalId"]) for g in gen_rows}
    assigned = QUALITY_GOLD | QUALITY_PURPLE | QUALITY_BLUE | QUALITY_GREEN
    assert len(QUALITY_GOLD) == 22 and len(QUALITY_PURPLE) == 30 and len(QUALITY_BLUE) == 28 and len(QUALITY_GREEN) == 17
    assert assigned == all_ids, (assigned - all_ids, all_ids - assigned)

    # Pre-generate diverse unique non-signature skill combinations per ArmyType & skill count (2, 3, or 4 additional skills)
    used_combo_counts: Counter[tuple[int, ...]] = Counter()

    def build_candidate_pools(at: int, k_extra: int, q: int) -> list[tuple[int, ...]]:
        if at == 1:
            core, sec = INFANTRY_CORE, INFANTRY_SEC
        elif at == 2:
            core, sec = CAVALRY_CORE, CAVALRY_SEC
        elif at == 3:
            core, sec = RANGED_CORE, RANGED_SEC
        else:
            core, sec = NAVY_CORE, NAVY_SEC

        # Bias level by quality tier while maintaining wide variety
        c_slice = core[:8] if q in (1, 2) else core[2:]
        s_slice = sec[:10] if q in (1, 2) else sec[2:]
        t_slice = LEADERSHIP_TRAITS[:12] if q in (1, 2) else LEADERSHIP_TRAITS[4:]

        candidates = []
        if k_extra == 4:
            # 1 primary core + 1 secondary + 1 tactic/secondary + 1 leadership/trait
            for a in c_slice[:6]:
                for b in s_slice[:8]:
                    for c in t_slice[:8]:
                        for d in (t_slice[8:] if q == 1 else FLAW_OR_CHARACTER_TRAITS[:6]):
                            if len({a, b, c, d}) == 4 and (skill_by_id[a]["Type"] != skill_by_id[b]["Type"]):
                                candidates.append((a, b, c, d))
        elif k_extra == 3:
            for a in c_slice[:8]:
                for b in s_slice[:9]:
                    for c in (t_slice[:8] + FLAW_OR_CHARACTER_TRAITS[:5]):
                        if len({a, b, c}) == 3 and (skill_by_id[a]["Type"] != skill_by_id[b]["Type"]):
                            candidates.append((a, b, c))
        else:  # k_extra == 2
            for a in c_slice:
                for b in (s_slice + t_slice[:6]):
                    if a != b:
                        candidates.append((a, b))
        return candidates

    out = []
    for idx, g in enumerate(gen_rows):
        gid = int(g["generalId"])
        spec = g["troopSpecialtyZh"]
        title = g["titleZh"]
        if gid in QUALITY_GOLD:
            q = 1
        elif gid in QUALITY_PURPLE:
            q = 2
        elif gid in QUALITY_BLUE:
            q = 3
        else:
            q = 4

        army_type = pick_army_type(spec)
        fit_unit = pick_fit_unit(gid, spec, army_type)
        archetype = pick_archetype(gid, spec, army_type)
        arc_meta = SIG_ARCHETYPES[archetype]

        # Tier-aligned stats (wide variation inside stock 12.5 brackets)
        h1 = deterministic_offset(gid, "ba", 100)
        h2 = deterministic_offset(gid, "eba", 100)
        h3 = deterministic_offset(gid, "cost", 100)
        if q == 1:
            ba = 54 + (h1 % 28)          # 54..81
            eba = 48 + (h2 % 22)         # 48..69
            n_total_skills = 5
            init_title = 12 + (gid % 5)  # 12..16
            max_title = 26 + (gid % 4)   # 26..29
            init_mil = 5 + (gid % 3)     # 5..7
            base_m = 82 + (h1 % 11)      # 82..92
            medals = 620 + (h3 % 18) * 20
            gold = 68000 + (h2 % 16) * 2000
            honor = 145 + (h1 % 35)
            rogue = 4
        elif q == 2:
            ba = 35 + (h1 % 22)          # 35..56
            eba = 36 + (h2 % 20)         # 36..55
            n_total_skills = 5 if (gid % 3 != 0) else 4
            init_title = 9 + (gid % 4)   # 9..12
            max_title = 22 + (gid % 4)   # 22..25
            init_mil = 4 + (gid % 3)     # 4..6
            base_m = 72 + (h1 % 11)      # 72..82
            medals = 410 + (h3 % 17) * 10
            gold = 46000 + (h2 % 12) * 1800
            honor = 105 + (h1 % 30)
            rogue = 3
        elif q == 3:
            ba = 18 + (h1 % 22)          # 18..39
            eba = 26 + (h2 % 20)         # 26..45
            n_total_skills = 4 if (gid % 4 != 0) else 5
            init_title = 6 + (gid % 4)   # 6..9
            max_title = 18 + (gid % 4)   # 18..21
            init_mil = 3 + (gid % 3)     # 3..5
            base_m = 62 + (h1 % 11)      # 62..72
            medals = 230 + (h3 % 13) * 10
            gold = 29000 + (h2 % 10) * 1600
            honor = 65 + (h1 % 28)
            rogue = 2
        else:
            ba = 8 + (h1 % 16)           # 8..23
            eba = 18 + (h2 % 18)         # 18..35
            n_total_skills = 4 if (gid % 2 == 0) else 3
            init_title = 4 + (gid % 4)   # 4..7
            max_title = 14 + (gid % 4)   # 14..17
            init_mil = 2 + (gid % 3)     # 2..4
            base_m = 50 + (h1 % 12)      # 50..61
            medals = 130 + (h3 % 11) * 10
            gold = 18500 + (h2 % 8) * 1500
            honor = 35 + (h1 % 25)
            rogue = 1

        # Customize 5-dimension MuseumAbility [统率, 武力, 学识, 内政, 魅力]
        lead = max(35, min(99, base_m + deterministic_offset(gid, "m0", 13) - 5 + (5 if archetype == "royal_cmd" else 0)))
        mart = max(35, min(99, base_m + deterministic_offset(gid, "m1", 15) - 6 + (6 if archetype in ("hero_inf", "chariot") else 0)))
        scho = max(35, min(99, base_m + deterministic_offset(gid, "m2", 15) - 7 + (6 if archetype in ("ranged", "siege", "logistics", "navy") else 0)))
        poli = max(35, min(99, base_m + deterministic_offset(gid, "m3", 15) - 8 + (7 if archetype in ("logistics", "royal_cmd", "defense") else 0)))
        char = max(35, min(99, base_m + deterministic_offset(gid, "m4", 13) - 5 + (5 if q == 1 else 0)))

        # Pick unique or max-2-shared passive skill combination
        cands = build_candidate_pools(army_type, n_total_skills - 1, q)
        assert cands, f"No skill candidates for gid={gid} at={army_type} q={q}"
        start = deterministic_offset(gid, "sk_pick", len(cands))
        chosen_extra = None
        for step in range(len(cands)):
            cand = cands[(start + step) % len(cands)]
            key = tuple(sorted(cand))
            if used_combo_counts[key] == 0:
                chosen_extra = cand
                used_combo_counts[key] += 1
                break
        if chosen_extra is None:
            for step in range(len(cands)):
                cand = cands[(start + step) % len(cands)]
                key = tuple(sorted(cand))
                if used_combo_counts[key] < 2:
                    chosen_extra = cand
                    used_combo_counts[key] += 1
                    break
        assert chosen_extra is not None, f"Exhausted unique skill combos for {gid}"

        sig_skill_id = int(g["signatureSkillId"])
        short_role = spec.replace("／", "与")
        out.append({
            "generalId": gid,
            "nameZh": g["nameZh"],
            "titleZh": title,
            "Quality": q,
            "ArmyType": army_type,
            "FitArmyId": fit_unit,
            "BattleAbility": ba,
            "ExtendBattleAbility": eba,
            "MuseumAbility": [lead, mart, scho, poli, char],
            "InitTitleLv": init_title,
            "MaxTitleLv": max_title,
            "InitMilitary": init_mil,
            "CostMedals": medals,
            "CostGold": gold,
            "ArenaHonor": honor,
            "RogueRecruitCost": rogue,
            "SkillId": [sig_skill_id, *chosen_extra],
            "SignatureSkillMeta": {
                "skillId": sig_skill_id,
                "archetype": archetype,
                "templateSkillId": arc_meta["templateSkillId"],
                "iconSource": arc_meta["icon"],
                "nameZh": f"{g['nameZh']}·{arc_meta['label']}",
                "descZh": f"「{title}」专属被动特质：强化{short_role}作战效能与战场持久力（常驻被动，无主动冷却）。",
                "score": 45 if q == 1 else (38 if q == 2 else (32 if q == 3 else 26)),
            },
        })

    # Assert strict anti-template constraints
    q_counts = Counter(g["Quality"] for g in out)
    assert set(q_counts.keys()) == {1, 2, 3, 4}, q_counts
    max_shared_skills = max(Counter(tuple(sorted(g["SkillId"][1:])) for g in out).values())
    assert max_shared_skills <= 2, f"Too many generals share identical passive combo: {max_shared_skills}"
    ba_pairs = {(g["BattleAbility"], g["ExtendBattleAbility"]) for g in out}
    assert len(ba_pairs) >= 40, len(ba_pairs)
    return out


def main() -> None:
    stock_armies = json.loads((STOCK_JSON_DIR / "ArmySettings.json").read_text(encoding="utf-8-sig"))
    stock_skills = json.loads((STOCK_JSON_DIR / "SkillSettings.json").read_text(encoding="utf-8-sig"))
    gen_units = json.loads((GEN_DATA_DIR / "ananke_units.json").read_text(encoding="utf-8"))
    gen_generals = json.loads((GEN_DATA_DIR / "ananke_generals.json").read_text(encoding="utf-8"))

    units_out = build_units(stock_armies, gen_units)
    generals_out = build_generals(stock_skills, gen_generals)

    OUT_UNITS.parent.mkdir(parents=True, exist_ok=True)
    OUT_UNITS.write_text(json.dumps(units_out, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    OUT_GENERALS.write_text(json.dumps(generals_out, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    q_counts = Counter(g["Quality"] for g in generals_out)
    max_sk = max(Counter(tuple(sorted(g["SkillId"][1:])) for g in generals_out).values())
    print(json.dumps({
        "status": "PASS",
        "unitsCount": len(units_out),
        "uniqueUnitModels": len({u["Model"] for u in units_out}),
        "generalsCount": len(generals_out),
        "qualityDistribution": {str(k): v for k, v in sorted(q_counts.items())},
        "maxSharedPassiveCombo": max_sk,
        "outUnits": str(OUT_UNITS.relative_to(ROOT)),
        "outGenerals": str(OUT_GENERALS.relative_to(ROOT)),
    }, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
