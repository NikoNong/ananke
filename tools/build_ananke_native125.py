#!/usr/bin/env python3
"""Compile & relink ANANKE's approved decoupled native modules into Purgatory 12.5 libeuropean-war-6w.so."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / "build/native_ananke_125"
NATIVE = WORK / "native"
ZIG = ROOT / "build/toolchain/ziglang/zig"
DEFAULT_ENGINE = ROOT / "baselines/purgatory-12.5/original/lib/arm64-v8a/libeuropean-war-6w.so"
BASELINES_JSON = ROOT / "tools_v1.2/baselines.json"
DEFAULT_REPORT = ROOT / "reports/ananke_native_125_report.json"

CODE, STATE, SEARCH, UI, ROSTER, END = 0x65d0000, 0xb000000, 0xb010000, 0xb050000, 0xb070000, 0xbd00000
EXTRA147 = 0x6710000
EXTRA2913 = 0x6804000
COMBINED2930 = 0x67c4000
REPAIR2936 = 0x68c4000

EXCLUDED_SOURCES = {
    "active92.c", "active92.S",
    "skills98.c", "skills98.S",
    "progression104.c",
    "raven105.S",
    "harbor_events136.c", "harbor_origin136.S",
    "raven_story137.c", "raven_story137.S",
    "raven_orders138.c",
    "raven_routes139.c", "raven_routes139.S",
    "raven_extract140.c",
    "raven_flow141.c",
    "raven_reward142.c", "raven_reward142.S",
    "raven_unlock143.c",
    "starter2922.c", "starter2922.S",
    "ai_policy2922.c",
    "ai_tactics2922.c",
    "policy_core195.c", "policy195.c", "policy195.S",
}

SOURCES = [
    s for s in (
        "native10.S native10.c search48.S search48.c skin48.c skills59.S skills59.c "
        "ui59.c ui59.S ui50.S ui50.c ui52.c ui53.c ui54.c ui55.c ui58.S portraits52.c country52.c "
        "roster61.c roster61.S campaign63.c campaign63.S battle72.c battle_storage72.c battle72.S "
        "upgrade67.c upgrade67.S labels90.c labels90.S display92.c display92.S receipts92.c difficulty2917.c "
        "progression92.c progression92.S turns92.c turns92.S identity92.c identity92.S entities92.c entities92.S "
        "actions92.c actions92.S morale92.c history92.c history92.S life92.S counter92.c recommend92.c recommend92.S "
        "back95.S back95.c clamp101.c clamp101.S area104.S world105.c menu104.c menu104.S "
        "country_fit106.c country_scene106.c country_scene106.S equipment107.c equipment_backup107.c equipment_scene107.c "
        "raven_merge108.c raven_loader108.c raven_loader108.S raven_language109.c raven_atlas109.c "
        "nameplate110.c phone_book106.c phone_book106.S layout146.S layout146.c "
        "harbor_clock136.c harbor_clock136.S harbor_diplomacy136.S "
        "skill_value144.S campaign_view144.c campaign_view144.S atlas147.c atlas147.S portrait147.c "
        "rewards148.c rewards148.S transitions149.c transitions149.S texture149.c save150.S skill_lookup151.c "
        "upstream_conflicts2917.c difficulty2918.c difficulty_config2918.c difficulty_ui2918.c "
        "enemy_strength2918.c ai2918.c ai2918.S vision2918.c realism2918.c "
        "realism_visibility_ui2918.c realism_visibility_ui2918.S realism_supply_ui2918.c "
        "realism_orders2918.c realism_orders2918.S national_rewards2918.c national_rewards_ui2918.c "
        "stage_thumbnail2918.c stage_thumbnail2918.S profile_config_retry2918.c profile_config_retry2918.S "
        "stage_reward2918.c stage_reward2918.S stage_reward_ui2918.c army_identity2918.c army_identity2918.S "
        "upgrade_projection2922.S opponent2922.c ai_player2922.c ai_coalition2925.c "
        "diplomacy_facilities2925.c diplomacy_muster2925.c ai_technology2922.c ai_technology2922.S ai_trade2922.c "
        "campaign_mission2922.c map_art2922.c map_art2922.S map_overview2936.c map_art_render2922.c map_art_render2922.S "
        "profile_ui2922.c daily_ui2922.c music_shuffle2922.c menu_theme2922.c music155.c music155.S "
        "headquarters157.c frontier_player2928.S frontier_load2928.c technology2928.c "
        "backpack2928.c backpack2928.S equipment_instances2937.c equipment_growth2937.c equipment_growth2937.S "
        "victories2928.c victories2928.S victory_panel2928.c officer_context2927.c goldskin2928.c "
        "reward_slots157.c reward_slots157.S map_heads157.c map_heads157.S hq_schedule159.c "
        "engine161.c engine161.S dispatch162.c viewport165.c forms165.c forms165.S detail_ui166.c "
        "claims176_load.c claims176_tree976.c claims176_tree976.S ai_queue167.S "
        "layout171.c layout171.S abort171.c abort171.S tooltips176.c collection176.c collection176.S "
        "battle_hud176.c claims176.c claims176.S enterwar177.c "
        "kb2912.c kb4_text.c country_input2915.S saveguard2915.c saveguard2915.S "
        "faction_ops291305.c faction_ops291305.S faction_runtime2913.c faction_data2913.c "
        "faction_details2913.c faction_quote2913.c faction_quote2913.S undo178.c undo178.S"
    ).split()
    if s not in EXCLUDED_SOURCES
] + [
    "ananke_upstream_native125.c",
    "ananke_active_compat.c",
    "ananke_officer_colours2927.c",
    "ananke_tbi_iterators2936.c",
    "ananke_tbi_iterators2936.S",
    "ananke_save_ui.c",
    "ananke_conquest_fix.S",
]

FORBIDDEN_SYMBOL_PREFIXES = (
    "policy195", "policy_core195", "policy_begin195", "policy_entry_promotion195",
    "ai_policy2922", "ai_tactics2922",
    "active_scene_entry92", "active_cast", "active_begin92", "active_end92", "active_next_begin92",
    "active_bind92", "active_freeze_origin92",
    "drawer_close_controls2925", "drawer_stock_click2925",
    "enter_ui_canvas2930", "leave_ui_canvas2930",
    "raven_story_", "raven_orders_", "raven_routes_", "raven_extract_", "raven_flow_",
    "raven_reward_", "raven_unlock_", "raven_first_chapter105", "raven_chapter_prerequisites143",
    "nc_new_click102", "nc_classic_entry102", "nc_loader_entry102", "nc_lookup_entry102",
    "starter_items2922", "starter_items_entry2922",
    "progression_read104", "progression_write104", "progression_bank104", "progression_limit104",
    "skills98", "skills_recruit_entry98", "skills_icon98", "skills_filter98", "skills_load98",
    "skills_pos_save98", "skills_present144", "skills_icon_list98", "skills_icon_detail98",
    "stage_first_gear148", "ember_reward", "unique_gear_",
    "EW6_AIThreatEnabled2918", "EW6_CrownlessOpeningEnemies105",
    "EW6_CrownlessRelation136", "EW6_GoldCast2928", "EW6_JLMorale92", "EW6_RealismSupplyMorale2922",
)


def expected_125_engine_sha() -> str:
    b = json.loads(BASELINES_JSON.read_text(encoding="utf-8"))
    snaps = b["registeredBaselines"]["purgatory-12.5"]["criticalSnapshots"]
    for s in snaps:
        if s["path"] == "lib/arm64-v8a/libeuropean-war-6w.so":
            return s["sha256"]
    raise RuntimeError("Missing 12.5 libeuropean-war-6w.so snapshot in baselines.json")


def build(source: Path, destination_dir: Path, linked_path: Path | None, report_path: Path) -> None:
    sys.path[:0] = [str(WORK), str(NATIVE)]
    from elftools.elf.elffile import ELFFile
    from native_relocations66 import validate as validate_labels
    from elf_loader76 import validate as validate_loader
    import static_reloc_gate211 as reloc_gate
    from growth_patch2937 import apply_growth2937

    for sname in SOURCES:
        if not (NATIVE / sname).exists():
            raise FileNotFoundError(f"Missing native source file: {NATIVE / sname}")
    for ename in EXCLUDED_SOURCES:
        if (NATIVE / ename).exists():
            raise RuntimeError(f"Excluded file still exists in build tree: {NATIVE / ename}")

    raw = source.read_bytes()
    source_hash = hashlib.sha256(raw).hexdigest()
    expected_sha = expected_125_engine_sha()
    if source_hash != expected_sha:
        raise ValueError(f"Engine SHA256 mismatch: got {source_hash}, expected {expected_sha}")

    with source.open("rb") as stream:
        original = ELFFile(stream)
        header_count = original.num_segments()
        segments = [dict(s.header) for s in original.iter_segments()]
        loads = [s for s in segments if s["p_type"] == "PT_LOAD"]

    reserved: list[tuple[int, int]] = []

    def reserve(start: int, end: int) -> None:
        a, b = start & ~0x3fff, (end + 0x3fff) & ~0x3fff
        for s in loads:
            x = s["p_vaddr"] & ~0x3fff
            y = (s["p_vaddr"] + s["p_memsz"] + 0x3fff) & ~0x3fff
            if a < y and x < b:
                raise ValueError(("Upstream allocation collision", hex(start), hex(end), hex(x), hex(y)))
        for x, y in reserved:
            if a < y and x < b:
                raise ValueError(("Injected allocation collision", hex(start), hex(end), hex(x), hex(y)))
        reserved.append((a, b))

    layout_end = re.search(r"^#define JL_END72 (0x[0-9a-fA-F]+)ul", (NATIVE / "native_layout72.h").read_text(), re.M)
    assert layout_end and int(layout_end.group(1), 16) == END, "Native state end/header mismatch"
    reserve(STATE, END)
    PHDR_VA = 0xbd00000
    reserve(PHDR_VA, PHDR_VA + 0x8000)

    destination_dir.mkdir(parents=True, exist_ok=True)
    environment = dict(os.environ)
    environment["ZIG_GLOBAL_CACHE_DIR"] = str(WORK / ".cache/zig-global")
    environment["ZIG_LOCAL_CACHE_DIR"] = str(WORK / ".cache/zig-local")

    elfpath = linked_path or (WORK / "ananke_native125.elf")
    linkscript = WORK / ".cache/ananke125.ld"
    linkscript.parent.mkdir(parents=True, exist_ok=True)
    linkscript.write_text(
        (NATIVE / "native10.ld").read_text() + "\n"
        + (NATIVE / "life92.ld").read_text() + "\n"
        + (NATIVE / "area104.ld").read_text() + "\n"
        + (NATIVE / "raven105.ld").read_text() + "\n"
        + (NATIVE / "ai2918.ld").read_text() + "\n"
        + (NATIVE / "realism_visibility_ui2918.ld").read_text() + "\n"
        + (NATIVE / "realism_orders2918.ld").read_text()
    )

    headers = hashlib.sha256()
    for path in sorted([*NATIVE.glob("*.h"), *NATIVE.glob("*.inc")]):
        headers.update(path.name.encode() + b"\0" + path.read_bytes() + b"\0")

    compiler = [
        str(ZIG), "cc", "-DTTZL_PUBLIC55=1",
        "-DCROWNLESS_HEADER_SET=0x" + headers.hexdigest()[:16] + "ULL",
        "-DJL_CODE_HIGH72=" + hex(CODE >> 16),
        "-target", "aarch64-linux-gnu", "-O2", "-ffreestanding", "-fPIC",
        "-fno-stack-protector", "-fno-unwind-tables", "-fno-asynchronous-unwind-tables",
        "-fno-builtin", "-mcpu=generic+reserve_x18", "-nostdlib",
    ]

    forms_object = destination_dir / "forms165-frame-pointer.o"
    subprocess.run(
        [*compiler, "-fno-omit-frame-pointer", "-c", str(NATIVE / "forms165.c"), "-o", str(forms_object)],
        env=environment, check=True,
    )

    placed_objects = {}
    for name, object_name in (
        ("victories2928.c", "victory2936-placed.o"),
        ("map_overview2936.c", "overview2936-placed.o"),
        ("equipment_instances2937.c", "equipment-instances2937-placed.o"),
        ("equipment_growth2937.c", "equipment-growth2937-placed.o"),
        ("equipment_growth2937.S", "equipment-growth2937-assembly.o"),
        ("ai_coalition2925.c", "diplomacy124-placed.o"),
    ):
        obj = destination_dir / object_name
        subprocess.run(
            [*compiler, "-fno-lto", "-c", str(NATIVE / name), "-o", str(obj)],
            env=environment, check=True,
        )
        placed_objects[name] = str(obj)

    inputs = [
        str(forms_object) if name == "forms165.c" else placed_objects.get(name, str(NATIVE / name))
        for name in SOURCES
    ]

    link_env = dict(environment, ZIG_VERBOSE_LINK="1")
    linked = subprocess.run(
        [
            *compiler, "-Wl,--no-gc-sections",
            "-Wl,-e,recruit_entry10", "-Wl,--build-id=none", "-Wl,-T," + str(linkscript),
            *inputs, "-o", str(elfpath),
        ],
        env=link_env, capture_output=True, text=True,
    )
    if linked.returncode:
        sys.stderr.write(linked.stdout or "")
        sys.stderr.write(linked.stderr or "")
        raise SystemExit(f"native link failed: {linked.returncode}")

    relocation_gate_a = reloc_gate.gate_a(
        ZIG, linked.stdout + "\n" + linked.stderr, elfpath, environment
    )

    with elfpath.open("rb") as stream:
        elf = ELFFile(stream)
        sections = [s for s in elf.iter_sections() if s["sh_flags"] & 2 and s["sh_size"]]
        if any(s["sh_type"] == "SHT_NOBITS" for s in sections):
            raise ValueError("Unexpected mutable compiler storage")
        if any(s["sh_type"].startswith("SHT_REL") for s in elf.iter_sections()):
            raise ValueError("Runtime relocation would be required")
        labels = validate_labels(elf)
        symbols = {s.name: s["st_value"] for s in elf.get_section_by_name(".symtab").iter_symbols() if s.name}

        forbidden_syms = sorted(
            name for name in symbols
            if any(name == p or name.startswith(p) for p in FORBIDDEN_SYMBOL_PREFIXES)
        )
        if forbidden_syms:
            raise ValueError(f"Forbidden excluded symbols found in linked ELF symtab: {forbidden_syms}")

        extra = next(s for s in sections if s.name == ".extra147")
        if extra["sh_addr"] != EXTRA147:
            raise ValueError("R147 extra segment relocated unexpectedly")
        original_extra147 = extra.data()

        catalogue = [s for s in sections if s.name in (".catalogue_text2928", ".catalogue_read2928")]
        extra_start = 0x6704000 if catalogue else EXTRA147
        bounds = [(s["sh_addr"], s["sh_addr"] + s["sh_size"]) for s in catalogue]
        if not all(extra_start <= lo < hi <= EXTRA147 for lo, hi in bounds):
            raise ValueError("Encyclopedia code and constants exceed their three-page allocation")
        catalogue_bytes2928 = sum(hi - lo for lo, hi in bounds)
        extra_blob = bytearray(EXTRA147 - extra_start) + original_extra147
        for s in catalogue:
            at = s["sh_addr"] - extra_start
            extra_blob[at:at + s["sh_size"]] = s.data()

        faction = next(s for s in sections if s.name == ".extra2913")
        if faction["sh_addr"] != EXTRA2913:
            raise ValueError("Era/country mechanism segment relocated unexpectedly")
        faction_blob = faction.data()

        presentation = [s for s in sections if s.name in (".presentation_text2928", ".presentation_read2928")]
        if not presentation:
            raise ValueError("Missing presentation code")
        primary_start = 0x65c4000
        presentation_blob = bytearray(CODE - primary_start)
        presentation_bytes = 0
        for s in presentation:
            at = s["sh_addr"] - primary_start
            size = s["sh_size"]
            if at < 0 or at + size > len(presentation_blob):
                raise ValueError("Presentation overlaps the stock page or PHDR table")
            presentation_blob[at:at + size] = s.data()
            presentation_bytes += size

        combined_sections = [s for s in sections if s.name in (".combined_text2930", ".combined_read2930")]
        if (
            len(combined_sections) != 2
            or combined_sections[0]["sh_addr"] != COMBINED2930
            or any(s["sh_flags"] & 1 or not s["sh_size"] for s in combined_sections)
            or not combined_sections[0]["sh_flags"] & 4
            or combined_sections[1]["sh_flags"] & 4
        ):
            raise ValueError("Invalid combined text/read-only sections")
        end = max(s["sh_addr"] + s["sh_size"] for s in combined_sections)
        if end > 0x6800000:
            raise ValueError("Combined region overlaps upstream")
        combined_blob = bytearray(end - COMBINED2930)
        for s in combined_sections:
            start = s["sh_addr"] - COMBINED2930
            combined_blob[start:start + s["sh_size"]] = s.data()

        repair_sections = [s for s in sections if s.name in (".repair_text2936", ".repair_read2936")]
        if (
            len(repair_sections) != 2
            or repair_sections[0]["sh_addr"] != REPAIR2936
            or any(s["sh_flags"] & 1 or not s["sh_size"] for s in repair_sections)
            or not repair_sections[0]["sh_flags"] & 4
            or repair_sections[1]["sh_flags"] & 4
        ):
            raise ValueError("Invalid separate repair code/read-only sections")
        repair_end = max(s["sh_addr"] + s["sh_size"] for s in repair_sections)
        if repair_end > 0x68f0000:
            raise ValueError("Separate repair code reaches upstream 0x68f0000 page")
        repair_blob = bytearray(repair_end - REPAIR2936)
        for s in repair_sections:
            start = s["sh_addr"] - REPAIR2936
            repair_blob[start:start + s["sh_size"]] = s.data()

        primary = [
            s for s in sections
            if s.name not in (
                ".repair_text2936", ".repair_read2936",
                ".combined_text2930", ".combined_read2930",
                ".presentation_text2928", ".presentation_read2928",
                ".extra147", ".extra2913",
                ".catalogue_text2928", ".catalogue_read2928",
            )
        ]
        blob = bytearray(max(s["sh_addr"] + s["sh_size"] for s in primary) - CODE)
        for s in primary:
            blob[s["sh_addr"] - CODE:s["sh_addr"] - CODE + s["sh_size"]] = s.data()

    if symbols["recruit_entry10"] != CODE + 0x4000 or len(blob) >= STATE - CODE:
        raise ValueError("Embedded code layout changed")

    reserve(primary_start, CODE + len(blob))
    reserve(extra_start, extra_start + len(extra_blob))
    reserve(EXTRA2913, EXTRA2913 + len(faction_blob))
    reserve(COMBINED2930, COMBINED2930 + len(combined_blob))
    reserve(REPAIR2936, REPAIR2936 + len(repair_blob))

    relocation_gate_b = reloc_gate.gate_b(
        elfpath,
        [
            (primary_start, CODE + len(blob)),
            (extra_start, extra_start + len(extra_blob)),
            (EXTRA2913, EXTRA2913 + len(faction_blob)),
            (COMBINED2930, COMBINED2930 + len(combined_blob)),
            (REPAIR2936, REPAIR2936 + len(repair_blob)),
            (STATE, END),
        ],
    )

    phoff = struct.unpack_from("<Q", raw, 32)[0]
    phsize, phnum = struct.unpack_from("<HH", raw, 54)
    if (phsize, phnum) != (56, header_count) or (phnum + 7) * 56 > 0x8000:
        raise ValueError("Program-header layout changed")

    veneer_cursor = 0
    veneers: dict[int, int] = {}
    data, patches = bytearray(raw), []

    def offset(va: int) -> int:
        s = next(s for s in loads if s["p_vaddr"] <= va < s["p_vaddr"] + s["p_filesz"])
        return s["p_offset"] + va - s["p_vaddr"]

    def patch(va: int, after: int, before: str, purpose: str) -> None:
        at = offset(va)
        if data[at:at + 4] != bytes.fromhex(before):
            raise ValueError(("Instruction mismatch in 12.5", hex(va), before, data[at:at + 4].hex(), purpose))
        struct.pack_into("<I", data, at, after)
        patches.append({"va": hex(va), "before": before, "after": data[at:at + 4].hex(), "purpose": purpose})

    def branch(va: int, target, before: str, link: bool = False) -> None:
        nonlocal veneer_cursor
        dest = symbols[target] if isinstance(target, str) else target
        delta = dest - va
        if delta % 4:
            raise ValueError(("Unaligned ARM64 branch", hex(va), target))
        if not -(1 << 27) <= delta < (1 << 27):
            if dest not in veneers:
                stub = CODE + veneer_cursor
                relay = dest - stub
                if veneer_cursor + 4 > 0x4000 or not -(1 << 27) <= relay < (1 << 27):
                    raise ValueError(("No reachable branch relay", hex(va), target))
                struct.pack_into("<I", blob, veneer_cursor, 0x14000000 | ((relay // 4) & 0x3ffffff))
                veneers[dest] = stub
                veneer_cursor += 4
            delta = veneers[dest] - va
            if not -(1 << 27) <= delta < (1 << 27):
                raise ValueError(("Branch relay out of reach", hex(va), target))
        patch(va, (0x94000000 if link else 0x14000000) | ((delta // 4) & 0x3ffffff), before, str(target))
        if dest in veneers:
            patches[-1]["relayVA"] = hex(veneers[dest])

    # === Approved Hooks (F001/F007/F008/F015/F018/F025/F030/F034/F049 strictly stripped) ===
    branch(0x1b5480, "victory_score2936", "18250194", True)
    branch(0x1b54b8, "victory_settlement2936", "2f070294", True)

    # Android tagged heap pointers (TBI/MTE) iterator safety (extracted cleanly into ananke_tbi_iterators2936.S)
    branch(0x16e9394, "achievement_next2936", "1f0001eb")
    branch(0x16e9410, "achievement_cmp_refresh2936", "bf0214eb", True)
    branch(0x16e894c, "achievement_cmp_update2936", "1f0017eb", True)
    branch(0x17a20e0, "achievement_cmp_chapter2936", "1f0319eb", True)
    branch(0x22f814, "achievement_cmp_storage2936", "df0217eb", True)
    branch(0x22f8e0, "achievement_step_x23_2936", "e80640f9", True)
    patch(0x22f8e4, 0x14000010, "a80000b4", "achievement_save_successor_resume2936")
    branch(0x22fda0, "achievement_cmp_storage2936", "df0217eb", True)
    branch(0x22fde0, "achievement_step_x23_2936", "e80640f9", True)
    patch(0x22fde4, 0x14000018, "e80000b5", "achievement_list_fast_successor_resume2936")
    branch(0x22fdf8, "achievement_step_x23_2936", "e80640f9", True)
    patch(0x22fdfc, 0x14000012, "a80000b4", "achievement_list_grow_successor_resume2936")
    branch(0x22fe98, "achievement_visible2936", "091c40f9")
    branch(0x22ff1c, "achievement_ready2936", "091c40f9")

    branch(0x234c74, "stage_cmp_x24_x23_2936", "1f0317eb", True)
    branch(0x234d14, "stage_step_x24_x23_2936", "080740f9", True)
    patch(0x234d18, 0x14000012, "a80000b4", "stage_save_progress_next2936")
    branch(0x234d70, "stage_cmp_x22_x24_2936", "df0218eb", True)
    branch(0x234de8, "stage_step_x24_x22_2936", "080740f9", True)
    patch(0x234dec, 0x14000012, "a80000b4", "stage_save_unlock_next2936")
    branch(0x234e44, "stage_cmp_x22_x24_2936", "df0218eb", True)
    branch(0x234ebc, "stage_step_x24_x22_2936", "080740f9", True)
    patch(0x234ec0, 0x14000012, "a80000b4", "stage_save_history_next2936")
    branch(0x234f18, "stage_cmp_x23_x24_2936", "ff0218eb", True)
    branch(0x234f34, "stage_cmp_x25_x26_2936", "3f031aeb", True)
    branch(0x234fcc, "stage_step_x26_x25_2936", "480740f9", True)
    patch(0x234fd0, 0x17ffffd9, "a80000b4", "stage_save_country_next2936")
    branch(0x235014, "stage_step_x24_x23_2936", "080740f9", True)
    patch(0x235018, 0x14000012, "a80000b4", "stage_save_era_next2936")
    branch(0x235094, "achievement_cmp_storage2936", "df0217eb", True)
    branch(0x235130, "achievement_step_x23_2936", "e80640f9", True)
    patch(0x235134, 0x14000010, "a80000b4", "stage_save_route_next2936")

    branch(0x2341d0, "stage_cmp_x21_x22_2936", "bf0216eb", True)
    branch(0x2341e8, "stage_step_x22_x21_2936", "c80640f9", True)
    patch(0x2341ec, 0x17fffff9, "a80000b4", "stage_clear_progress_next2936")
    branch(0x234284, "achievement_cmp_storage2936", "df0217eb", True)
    branch(0x2342b0, "achievement_step_x23_2936", "e80640f9", True)
    patch(0x2342b4, 0x14000012, "a80000b4", "stage_clear_era_next2936")

    branch(0x236da0, "stage_cmp_x23_x24_2936", "ff0218eb", True)
    branch(0x236e04, "stage_step_x24_x23_2936", "080740f9", True)
    patch(0x236e08, 0x14000010, "a80000b4", "stage_progress_totals_next2936")
    branch(0x236e6c, "stage_cmp_x8_x23_2936", "1f0117eb", True)
    branch(0x236eb0, "achievement_cmp_storage2936", "df0217eb", True)
    branch(0x236ef4, "achievement_step_x23_2936", "e80640f9", True)
    patch(0x236ef8, 0x14000012, "a80000b4", "stage_grade_query_next2936")
    branch(0x236f94, "stage_cmp_x23_x25_2936", "ff0219eb", True)
    branch(0x237084, "stage_step_x25_x23_2936", "280740f9", True)
    patch(0x237088, 0x1400002d, "480400b4", "stage_grouped_stars_existing_next2936")
    branch(0x237108, "stage_step_x25_x23_2936", "280740f9", True)
    patch(0x23710c, 0x1400000c, "08fcffb5", "stage_grouped_stars_added_next2936")
    branch(0x237f94, "stage_cmp_x21_x22_2936", "bf0216eb", True)
    branch(0x237fcc, "stage_step_x22_x21_2936", "c80640f9", True)
    patch(0x237fd0, 0x14000012, "a80000b4", "stage_summary_campaign_next2936")
    branch(0x238030, "stage_cmp_x21_x23_2936", "bf0217eb", True)
    branch(0x23806c, "stage_step_x23_x21_2936", "e80640f9", True)
    patch(0x238070, 0x14000010, "a80000b4", "stage_summary_conquest_next2936")

    branch(0x1de71c, "frontier_get_string2926", "1ce5b415")
    branch(0x203cb44, "kb2917_diplomacy_new_world", "4e030094", True)
    branch(0x1afecc, "frontier_player_camp_entry2928", "0800261e", True)
    branch(0x1afb9c, "frontier_player_restore_entry2928", "de360194", True)
    # OMIT 0x241138 frontier_build_place_area95 (F030 old map 95 excluded)

    branch(0x2392b4, "ai2918_plan_entry", "27080094", True)
    branch(0x240294, "ai2918_plan_entry", "2fecff97", True)
    branch(0x2403ec, "ai2918_plan_entry", "d9ebff97", True)
    branch(0x240fb8, "ai2918_plan_entry", "e6e8ff97", True)
    branch(0x23e580, "ai2918_attack_entry", "ff0302d1")
    branch(0x23c838, "ai2918_move_entry", "9f03086b")
    branch(0x1f0774, "ai2918_army_entry", "009440f9")
    branch(0x1f106c, "ai2918_garrison_entry", "087440f9")
    branch(0x7b80008, "ai2918_targets_entry", "fe67bca9")
    branch(0x1f516c, "rv_ui_draw_entry2918", "ff8301d1")
    branch(0x1f55e8, "rv_ui_effect_entry2918", "008c40f9")
    branch(0x1f5458, "rv_ui_garrison_entry2918", "007840f9")
    branch(0x1fc2c8, "rv_ui_city_entry2918", "ff4302d1")
    branch(0x1d04ac, "rv_ui_getarmy_entry2918", "b2800094", True)
    branch(0x1d05e8, "rv_ui_moving_entry2918", "95a240f9")
    branch(0x1ce7a8, "rv_ui_panel_entry2918", "e80f19fc")
    branch(0x1ea148, "rv_ui_click_entry2918", "8698e915")
    branch(0x26fa1c, "rv_ui_getarmy_entry2918", "5603fe97", True)
    branch(0x5801f4c, "realism_visibility_map2922", "95f9ff97", True)
    for va, before in (
        (0x1e8964, "60000094"), (0x1e9b8c, "d6fbff97"),
        (0x1e9c68, "9ffbff97"), (0x1e9d78, "5bfbff97"),
        (0x1ea0a4, "90faff97"),
    ):
        branch(va, "faction_battle_ready2922", before, True)

    branch(0x2ad938, "stage_thumbnail_entry2918", "11f30094", True)
    branch(0x19762c, "army_identity_lookup_entry2918", "08f84ef9")
    branch(0x7c46870, "army_identity_available_entry2918", "f70f1cf8")
    branch(0x184791c, "profile_config_load_entry2918", "d8310094", True)
    branch(0x1847934, "profile_config_load_entry2918", "d2310094", True)
    branch(0x204b4c, "realism_orders_entry2918", "a576e915")
    branch(0x23570c, "stage_reward_entry2918", "a0aaf515")
    branch(0x1770700, "stage_reward_gate_entry2918", "fd7bbaa9")
    branch(0x17642a0, "result_sync_retry_entry", "480a80d2")
    branch(0x17707e8, "result_sync_retry_entry", "010000d4", True)
    branch(0x2076344, "diplomacy_grade_entry", "1f832439")
    # OMIT unique_gear_* (F034 27401..27411) and starter_items_entry2922 (F049)

    for va, symbol, linked_call in [
        (0x16e4000, "music_play155", False),
        (0x16e4be0, "music_init155", True),
        (0x16e45dc, "music_original155", True),
        (0x16e60e0, "music_player155", True),
        (0x174a00c, "music_gallery_path155", True),
    ]:
        branch(va, symbol, raw[offset(va):offset(va) + 4].hex(), linked_call)
    branch(0x2c8d70, "history_open_entry155", "f50f1df8")
    branch(0x2c8734, "history_close_entry155", "f30f1ef8")
    branch(0x254108, "main_open_entry155", "ebab006d")
    for va, symbol in [
        (0x16e4bf0, "music_refresh165"), (0x16e573c, "music_pick165"),
        (0x16e454c, "music_original_pick165"), (0x17c64c, "music_tick165"),
    ]:
        branch(va, symbol, raw[offset(va):offset(va) + 4].hex())
    branch(0x1e8ca8, "music_battle156", struct.pack("<I", 0x94000000 | (((0x16e4000 - 0x1e8ca8) // 4) & 0x3ffffff)).hex(), True)

    branch(0x77405c8, "hq_range157", "200600b4")
    for va, symbol in [(0x774047c, "hq_bind159"), (0x7740788, "hq_tick159")]:
        branch(va, symbol, raw[offset(va):offset(va) + 4].hex())
    for va in (0x189e344, 0x189c988):
        branch(va, "map_texture_guard161", "e00200f9")
    branch(0x1f4a3d4, "world_load161", "f79e8997", True)
    branch(0x1af4a0, "load_open177", "6b06ff97", True)
    branch(0x1b0c34, "save_open_entry2915", "8600ff97", True)

    branch(0x16d4f8, "manual_slot_resolve_entry2925", "f70f1cf8")
    branch(0xdb15d8, "manual_slot_open2925", "f353bca9")
    branch(0xdb1ea8, "manual_slot_write_entry2925", "9efacf97")
    branch(0xdb16e0, "manual_slot_restore2925", "f353bca9")
    branch(0xdb17c8, "manual_slot_probe2925", "f353bea9")
    branch(0xdb1878, "manual_slot_meta2925", "f353bca9")
    branch(0x1f4a53c, "load_header177", "00ffff97", True)
    branch(0x1af50c, "load_world177", "bd6a7694", True)
    branch(0x1f4a5a0, "failed_scene161", raw[offset(0x1f4a5a0):offset(0x1f4a5a0) + 4].hex(), True)
    branch(0x1eaf6c, "manager_tick161", "e80f1bfc")

    branch(0x2404d4, "ai_build_queue167", "162c40f9")
    branch(0x200718, "conquest_population_entry2925", "f90f1bf8")
    branch(0x28e5bc, "tech_reset_click_entry2925", "ff4301d1")
    branch(0x28eba0, "tech_detail_reset2925", "79010014")
    branch(0x2000ee8, "overview_frame_entry2925", "08050090")

    branch(0x179d8ec, "portrait_detail_image2925", "fd7b41a9")
    branch(0x5440674, "detail_layout_entry146", "403700b4")
    branch(0x5424348, "detail_badge_size_entry146", "6806bb96", True)
    branch(0x16ec844, "card_fit_entry146", "fd7bbda9")

    # Note: omit 0x2b3c0c atlas_texture_entry147 and atlas149 omit-world-map patches
    # (0x2b2ddc, 0x2b2ea4, 0x2b413c) so stock 12.5 conquest map renders cleanly.
    for va, symbol in [
        (0x2b2be0, "atlas_open_entry147"), (0x2b3a70, "atlas_resume_entry147"),
        (0x2b2cb4, "atlas_restore_entry147"), (0x2b275c, "atlas_enter_entry147"),
        (0x2b3c10, "atlas_card_entry147"), (0x2b3e04, "atlas_select_entry147"),
        (0x2bda18, "country_open_entry147"), (0x2bd63c, "country_tick_entry147"),
        (0x2bdcb4, "country_layout_entry147"), (0x1eff050, "portrait_small_entry147"),
    ]:
        branch(va, symbol, raw[offset(va):offset(va) + 4].hex())

    patch(0x2b3bf0, 0xb9400261, "01070011", "conquest poster load by def->Id instead of card index+1")
    branch(0x19eb24, "ananke_get_conquer_by_idx_fix", "4101f837")
    branch(0x2b2d54, "ananke_conquest_init_load_fix", "21050051")
    branch(0x2b2c88, "ananke_conquest_return_fix", "688642b9")
    branch(0x2b2738, "ananke_conquest_click_slot_fix", "01050051")
    branch(0x2b4120, "ananke_conquest_clamp_fix", "2800086b")
    branch(0x2bdba8, "ananke_conquest_cam_fix", "689682b9")

    branch(0x2be820, "kb2913_country_map_dispatch", "8d83fc97", True)
    for va, symbol, before in (
        (0x2be304, "kb2915_country_down", "e923bc6d"),
        (0x2be3f8, "kb2915_country_move", "ff8301d1"),
        (0x2be6ac, "kb2915_country_up", "ff4306d1"),
        (0x2be1d4, "kb2915_country_wheel", "ff0301d1"),
        (0x2be26c, "kb2915_country_wheel_secondary", "ff0301d1"),
    ):
        branch(va, symbol, before)

    for va, symbol in [(0x278da8, "loading_open_entry149"), (0x278cbc, "loading_tick_entry149")]:
        branch(va, symbol, raw[offset(va):offset(va) + 4].hex())
    for va, symbol in [(0x1739f4, "texture_entry149"), (0x1732e4, "texture_shutdown149"), (0x1730ec, "texture_destruct149")]:
        branch(va, symbol, raw[offset(va):offset(va) + 4].hex())

    for va, before in ((0x2b3864, "c4abfe97"), (0x2b38a8, "b3abfe97"), (0x2b390c, "9aabfe97")):
        patch(va, 0xf9403000, before, "kingdom2914: find stock notification widgets in live Form")

    branch(0x209aa8, "skill_initial_value144", "6c2140b9")
    branch(0x19bf6c, "skill_type_level151", "e8071d32")
    branch(0x1d4ef0, "crownless_skill_render_entry90", "f657bda9")
    branch(0x1d5000, "skill_arrow_entry29", "20008052")
    branch(0x26e5a8, "turn_timing_register2930", "7eddfd97", True)
    branch(0x26e8ac, "turn_timing_local2930", "07effd97", True)
    branch(0x26e90c, "turn_timing_world2930", "0beffd97", True)
    branch(0x26ec20, "turn_timing_local2930", "2aeefd97", True)
    branch(0x26ec2c, "turn_timing_world2930", "43eefd97", True)
    branch(0x2620b0, "skill_detail_entry29", "6bd0fc17")
    branch(0x1d4f5c, "skill_level_text_entry29", "94570694", True)
    branch(0x262784, "skill_level_text_entry29", "8a210494", True)
    branch(0x2c6228, "skill_tip_entry52", "f50f1df8")
    branch(0x2c6338, "equip_tip_entry2930", "f657bda9")
    branch(0x2c6250, 0x2c6278, "483400b0")
    branch(0x2c6284, "skill_click_entry35", "5104fd97", True)
    for va, symbol in [(0x261f04, "upgrade_count59"), (0x29e32c, "reset_count59"), (0x2c5434, "detail_count59")]:
        if raw[offset(va) + 4:offset(va) + 8] != bytes.fromhex("09a148a9"):
            raise ValueError("Skill-vector ABI changed")
        branch(va, symbol, "083d40f9")

    branch(0x26b95c, "ui_option_init50", "f44fbea9")
    branch(0x26c5d0, "option_open_entry52", "ffc301d1")
    for va, link in [
        (0x16e44b4, True), (0x16e4508, False),
        (0x16e4544, False), (0x16e4610, False),
        (0x16e4970, True), (0x16e4998, False), (0x16e656c, False),
    ]:
        before = struct.pack("<I", (0x94000000 if link else 0x14000000) | (((0x2e5740 - va) // 4) & 0x3ffffff)).hex()
        branch(va, "settings_music_visible_entry155", before, link)

    branch(0x16a7b0, "speed_tick_entry", "a0ca0194", True)
    branch(0x16a788, "real_frame_seconds", "2008201e", True)
    branch(0x1e9ad68, "animation_clock_entry", "0008211e", True)
    for va in (0x1b83c8, 0x1b89ac, 0x1e8914):
        before = struct.pack("<I", 0x94000000 | (((0x1ddc9c - va) // 4) & 0x3ffffff)).hex()
        patch(va, 0x52800060, before, "single_speed_multiplier")

    for va in (0x1b23e0, 0x1b240c):
        before = struct.pack("<I", 0x94000000 | (((0x1b2918 - va) // 4) & 0x3ffffff)).hex()
        branch(va, "roster_quota_entry61", before, True)
    for va, symbol in [
        (0x204f08, "roster_append_entry61"), (0x205b7c, "roster_get_entry61"),
        (0x205b88, "roster_contains_entry61"), (0x205c18, "roster_index_entry61"),
        (0x205cac, "roster_full_entry61"), (0x205d3c, "roster_rebuild_entry61"),
        (0x1b2b50, "campaign_clear_entry63"), (0x1fc76c, "roster_ctor_entry61"),
        (0x1fd72c, "roster_load_entry61"), (0x1fea54, "roster_income_entry61"),
        (0x1b0cf4, "campaign_save_entry63"), (0x1af614, "campaign_load_entry63"),
    ]:
        branch(va, symbol, raw[offset(va):offset(va) + 4].hex())
    branch(0x184be80, "roster_modern_entry61", "09d30c91")
    branch(0x18452c8, "kb4_text_entry", "59fbff97", True)
    branch(0x18452e8, "kb4_text_entry", "51fbff97", True)

    branch(0x24e974, "battle_begin_entry72", "23075614")
    branch(0x24eb34, "battle_primary_entry72", "e103142a")
    branch(0x24edd4, "battle_counter_entry72", "e103142a")
    branch(0x1e72400, "campaign_dispatch63", "d1370614")

    # OMIT 0x26e51c active_scene_entry92 (F008 excluded)
    branch(0x259324, "recommend_scene_entry92", "f44fbea9")
    branch(0x2c00fc, "enterwar_bind177", "a996fc97", True)
    branch(0x2beb4c, "country_scene_entry106", "603240f9")
    branch(0x2c5404, "book_edges_entry106", "612100f0")
    branch(0x254104, "menu_scene_entry104", "ec0f1afc")
    branch(0x252f54, "menu_entrance_entry145", "603240f9")
    branch(0x17586b8, "luck_render_entry59", "c39e6815")
    branch(0x2e6478, "menu_layout_entry135", "080040f9")
    branch(0x169ccc, "viewport_resize165", "c0035fd6")
    branch(0x2e7e00, "form_layout165", "ff0301d1")
    branch(0x27899c, "gui_layout165", "ff0301d1")
    branch(0x2e629c, "widget_arrange_call171", "00013fd6", True)
    branch(0x2e62ec, "widget_arrange_hidden171", "00013fd6", True)
    branch(0x2e6380, "widget_arrange_done171", "a81640f9")
    branch(0x155a60, "abort_entry171", "b03c00d0")
    branch(0x161ef0, "abort_message_entry171", "903c0090")
    branch(0x15bdd0, "stack_fail_entry171", "903c00f0")
    branch(0x2e58cc, "form_input_entry165", "08504539")
    branch(0x2e5990, "form_draw_entry165", raw[offset(0x2e5990):offset(0x2e5990) + 4].hex())
    branch(0x16ed038, "menu_constructor104", "fd7b41a9")

    # OMIT F034 nc_classic/loader/lookup_entry102, raven_first_chapter105, raven_story*, raven_routes*, raven_reward*
    branch(0x1768c1c, "campaign_reward_difficulty144", "680640b9")
    branch(0x176b028, "campaign_view_entry144", "5d556815")
    branch(0x2ad580, "stage_catalog_entry173", "ff4303d1")

    branch(0x293f84, "backpack_bank_end2928", "fd7b49a9")
    branch(0x294694, "backpack_bank_selected2928", "fd7b49a9")
    branch(0x1dc968c, "backpack_bank_empty2928", "604641f9")
    branch(0x294df4, "backpack_mount_before2928", "684a41f9")
    branch(0x295014, "backpack_mount_end2928", "fd7b48a9")
    branch(0x295270, "backpack_mount_selected2928", "fd7b45a9")
    branch(0x2949b0, "backpack_mount_click2928", "418042b9")
    branch(0x2935cc, "backpack_sale_open2928", "684641f9")
    branch(0x293924, "backpack_sale_confirm2928", "604641f9")
    branch(0x2043514, "victory_diplomacy_entry2928", "dac20094", True)
    branch(0x1ea960, "victory_stock_result2928", "002aff97", True)
    branch(0x2043660, "victory_diplomatic_score2928", "b2feff97", True)

    branch(0x16f4b40, "claims_fill176", "ff4302d1")
    branch(0x16f52c0, "claims_detail176", "ff0303d1")
    branch(0x16f46d0, "claims_open176", "fd7bbea9")
    branch(0x16f4988, "claims_apply176", "ff4302d1")
    patch(0x170f014, 0xf940754b, "4a7540f9", "claims_city_area: load building into x11")
    patch(0x170f018, 0xb400008b, "8a0000b4", "claims_city_area: skip empty plot")
    for va in (0x1fb868, 0x1fb9cc, 0x2b78a4):
        before = struct.pack("<I", 0x94000000 | (((0x21ac74 - va) // 4) & 0x3ffffff)).hex()
        branch(va, "recruit_tech_has_J", before, True)
    branch(0x2b7d3c, "lock_text_entry_J", struct.pack("<I", 0x94000000 | (((0x2eb5b4 - 0x2b7d3c) // 4) & 0x3ffffff)).hex(), True)
    for site, linked_call in ((0x7c7c218, True), (0x7c7c238, True), (0x7c7c24c, False)):
        before = struct.pack("<I", (0x94000000 if linked_call else 0x14000000) | (((0x21a5f4 - site) // 4) & 0x3ffffff)).hex()
        branch(site, "tech_load_J", before, linked_call)

    def bl_word(va: int, dest: int) -> str:
        return struct.pack("<I", 0x94000000 | (((dest - va) // 4) & 0x3ffffff)).hex()

    branch(0x21ada0, "ai_technology_entry2922", bl_word(0x21ada0, 0x21ab44), True)
    branch(0x23918c, "ai_player_card_plan2922", bl_word(0x23918c, 0x2425f0), True)
    branch(0x203be0, "ai_player_card_dispatch2922", bl_word(0x203be0, 0x225d54), True)
    branch(0x204ae4, "ai_player_card_dispatch2922", struct.pack("<I", 0x14000000 | (((0x225d54 - 0x204ae4) // 4) & 0x3ffffff)).hex())
    branch(0x225d2c, "ai_player_card_consume2922", bl_word(0x225d2c, 0x203d78), True)

    branch(0x1d02b4, "map_art_labels_entry2922", "ff4301d1")
    branch(0xa08400, "map_overview_draw2936", "45642415")
    branch(0x2be76c, "map_overview_pick2936", "faecfb97", True)
    branch(0x1ea108, "map_overview_pick2936", "933eff97", True)
    branch(0x1742bc, "map_art_shader_bind_entry2922", "08822915")
    branch(0x17438c, "map_art_shader_index_entry2922", "ee812915")
    branch(0x4bd4b78, "map_art_layer_entry2922", "e60313aa")
    branch(0x1e9c6a8, "map_art_surface_draw2922", "3fe1b494", True)
    branch(0x1e182c, "sea_atlas_entry2926", "e8630191", True)
    branch(0x1e9ac24, "sea_wave_entry2926", "2161082a", True)
    branch(0x5800754, "map_art_fx_zoom_entry2923", "a81640f9")

    for va, dest, symbol in [
        (0x1fd094, 0x21a43c, "tech_save_J"),
        (0x28e7a8, 0x21a7bc, "tech_status_J"), (0x28ebf8, 0x21a7bc, "tech_status_J"),
        (0x28ec14, 0x21a7bc, "tech_status_J"), (0x28ec2c, 0x21a7bc, "tech_status_J"),
        (0x28ec48, 0x21a7bc, "tech_status_J"),
        (0x203818, 0x21aa04, "tech_can_J"), (0x204a50, 0x21aa04, "tech_can_J"),
        (0x21ab5c, 0x21aa04, "tech_can_J"), (0x28e604, 0x21aa04, "tech_can_J"),
        (0x28f3cc, 0x21aa04, "tech_can_J"),
        (0x28ed90, 0x28eef4, "tech_cell_render_J"), (0x28edc0, 0x28eef4, "tech_cell_render_J"),
    ]:
        branch(va, symbol, bl_word(va, dest), True)
    for va, before, symbol in [
        (0x28e834, "297975f8", "tree_s4_J"), (0x28ec78, "08d969f8", "tree_s5_J"),
        (0x28ed8c, "02697af8", "tree_s6a_J"), (0x28edbc, "02697af8", "tree_s6b_J"),
        (0x2ba084, "287968f8", "tree_s7_J"),
    ]:
        branch(va, symbol, before, True)
    for va, before in [
        (0x28e830, "290140f9"), (0x28ec74, "080140f9"), (0x28ed88, "080140f9"),
        (0x28edb8, "080d40f9"), (0x2ba080, "290140f9"),
    ]:
        patch(va, 0xd503201f, before, "J5: column base is loaded by clamped cell stub")

    branch(0xa02400, "collection_status176", "fd7bb2a9")
    branch(0x9f43d4, "collection_progress_format176", "fddae597", True)
    branch(0xa00038, "collection_close_bind176", "da96df97", True)
    branch(0x2ac22c, "reward_tooltip176", "ff8301d1")
    branch(0x2ab890, "reward_open157", "ffc302d1")
    branch(0x6300930, "map_head_entry157", "ff0303d1")
    branch(0x2ae114, "stage_preview_entry148", raw[offset(0x2ae114):offset(0x2ae114) + 4].hex(), True)
    branch(0x1dee20, "crownless_back_entry95", "880240f9")

    for va, original_dest, symbol in [
        (0x1b4150, 0x81311dc, "turns_begin_entry92"),
        (0x1a0988, 0x204714, "turns_end_entry92"),
        (0x1b3fec, 0x204714, "turns_end_entry92"),
    ]:
        branch(va, symbol, bl_word(va, original_dest), True)

    for va in (0x177480c, 0x177490c):
        branch(va, "harbor_skipped_entry136", bl_word(va, 0x1774000), True)

    branch(0x200cdcc, "harbor_diplomacy_publish136", bl_word(0x200cdcc, 0x200e85c), True)
    branch(0x2031470, "harbor_diplomacy_turn136", "012000b9")
    branch(0x205b634, "ai_treaty_inbox2925", "92effe97", True)
    branch(0x203a7cc, "harbor_diplomacy_apply136", "e80300aa")
    branch(0x20243d0, "rep_confirm_invitation", "e1060094", True)
    branch(0x20262d0, "rep_record_invitation", "85170094", True)
    branch(0x203c924, "rep_update_ai_relations", "eb630094", True)
    branch(0x20567f0, "rep_record_ai_relation", "8356ff97", True)
    branch(0x203b950, "rep_world_selection", "dfc1ad14")
    branch(0x203bf88, "rep_reload_legacy_entry", "d6fcff97", True)
    branch(0x203a108, "rep_quote2934", "08008012")
    branch(0x20311d4, "rep_advance2934", "800100b4")
    branch(0x2054584, "rep_country_diplomacy2934", "3eeeff97", True)
    branch(0x2020874, "rep_metrics_advance2934", "58420094", True)
    branch(0x240f34, "ai_development_candidate2934_entry", "f200ff97", True)
    patch(0x2020860, 0xd503201f, "62010034", "rep_run_round_with_unknown_metrics2934")
    patch(0x2020870, 0xd503201f, "22008052", "rep_preserve_actual_metrics_flag2934")
    branch(0x203bfc4, "harbor_diplomacy_rebuild136", "ffc305d1")
    branch(0x20148f8, "harbor_diplomacy_sync136", "fd7bbaa9")
    branch(0x203d87c, "harbor_diplomacy_extend136", "e80f19fc")
    branch(0x26d280, "diplomacy_muster_offer2925", "f629fd97", True)
    branch(0x2c05dc, "diplomacy_muster_press2925", "b71a7614")
    branch(0x28e318, "diplomacy_muster_accept2925", "882240b9")
    branch(0x1f2d74, "diplomacy_facility_move2925", "21030054")
    branch(0x1cea10, "diplomacy_facility_button2925", "889240f9")
    branch(0x26e8c8, "diplomacy_facility_apply2925", "400200b4")
    branch(0x201b64, "diplomacy_facility_order_gate2925", "089040f9")
    branch(0x26f344, "diplomacy_facility_confirm2925", "600100b4")
    branch(0x203d970, "diplomacy_roster_duplicate2925", "c0030054")
    patch(0x203c100, 0xd503201f, "c9040035", "diplomacy: evaluate every corps of an existing polity")
    branch(0x203c134, "diplomacy_combine_liveness2925", "086b3b38")
    branch(0x200765c, "diplomacy_recipient2925", "cdffff17")
    branch(0x203bf80, "harbor_diplomacy_restore136", bl_word(0x203bf80, 0x203c1b0), True)
    # OMIT 0x1dc6f28 harbor_army_init136 (F034)

    branch(0x19c81c, "rank_limit_entry59", "45270714")
    # OMIT progression_limit104 (F018)
    branch(0x208050, "rank_can_entry59", "086440f9")
    branch(0x2081dc, "rank_upgrade_entry59", "ff8301d1")
    branch(0x2ea954, "crownless_rank_image_entry92", "2b6f6b14")
    branch(0x260748, "upgrade_projection_entry2922", "bd40fc97", True)
    branch(0x25f454, "upgrade_projection_entry2922", "7a45fc97", True)
    branch(0x2615b0, "rank_carousel2925", "683700d0")
    branch(0x25fce0, "title_carousel2925", "08110036")
    branch(0x206b4c, "init_clamp_entry101", "ff4301d1")

    branch(0x2067ac, "identity_ctor_entry92", "f85fbca9")
    branch(0x206b08, "identity_dtor_entry92", "0cc7f815")
    branch(0x1c8a40, "identity_save_entry92", "e80740f9")
    branch(0x1c7f24, "identity_load_entry92", "fb1740f9")
    branch(0x1f4a48, "identity_army_ctor_entry92", "ee435714")
    branch(0x1f4a94, "identity_army_dtor_entry92", "5b445714")
    branch(0x2031d4, "entities_recruit_entry92", bl_word(0x2031d4, 0x1f1114), True)
    branch(0x56801c0, "entities_summon_entry92", bl_word(0x56801c0, 0x1f1114), True)
    branch(0x233310, "entities_script_birth_entry92", "206f40f9")
    # OMIT harbor_general_entry136 (F034)
    at = symbols["entities_script_birth_resume92"]
    word = struct.unpack_from("<I", blob, at - CODE)[0]
    displacement = (word & 0x3ffffff) * 4
    if displacement & 0x8000000:
        displacement -= 0x10000000
    assert word & 0xfc000000 == 0x14000000 and at + displacement == 0x233314

    for va, orig_dest, symbol in [
        (0x17f964, 0x17e998, "identity_hq_primary_entry92"),
        (0x17f990, 0x17e998, "identity_hq_backup_entry92"),
        (0x2076a4c, 0x207646c, "identity_hq_io_entry92"),
        (0x2076b74, 0x207646c, "identity_hq_io_entry92"),
        (0x2076c98, 0x207646c, "identity_hq_io_entry92"),
    ]:
        branch(va, symbol, bl_word(va, orig_dest), True)
    branch(0x17f9c4, "identity_hq_end_entry92", "881640f9")
    branch(0x17ed80, "save150_read_size", "4801c0d2")
    branch(0x17edd8, "save150_read_header", "880240b9")
    branch(0x17efc0, "save150_write_header", "000000fd")

    action_abi = json.loads((WORK / "abi_actions92.json").read_text())
    for row in action_abi["sites"]:
        va, resume = int(row["va"], 16), int(row["resume"], 16)
        branch(va, "actions_guard_" + row["name"], row["before"])
        at = symbols["actions_resume_" + row["name"]]
        word = struct.unpack_from("<I", blob, at - CODE)[0]
        displacement = (word & 0x3ffffff) * 4
        if displacement & 0x8000000:
            displacement -= 0x10000000
        assert word & 0xfc000000 == 0x14000000 and at + displacement == resume, row

    # OMIT policy_entry_promotion195 (0x225b24, F008/policy excluded)
    branch(0x1f17f4, "faction_ops_capture_entry291305", bl_word(0x1f17f4, 0x1c5a0c), True)
    branch(0x1f175c, "faction_natural_capture_entry2913", "73dee995", True)
    branch(0x1fc56c, "faction_quote_entry2913", "655b6814")
    branch(0x7c468b0, "faction_buy_entry2913", "f90f1bf8")
    branch(0x28ba2c, "faction_trade_init_entry2913", "08000094", True)
    branch(0x28c358, "faction_trade_add_entry2913", "ff0301d1")
    branch(0x28c534, "faction_trade_sub_entry2913", "ff0301d1")
    branch(0x28c748, "faction_trade_commit_entry2913", "f30f1ef8")

    branch(0x1bc5a8, "undo_begin_entry178", "f70f1cf8")
    branch(0x1bc758, "undo_dst_entry178", "013401b9")
    branch(0x1bc760, "undo_run_entry178", "f657bda9")
    branch(0x1e8bdc, "undo_select_entry178", "c04eff97", True)
    branch(0x1e9b38, "undo_select_entry178", "e94aff97", True)

    history_abi = json.loads((WORK / "abi_history92.json").read_text())
    for row in history_abi["sites"]:
        va, resume = int(row["va"], 16), int(row["resume"], 16)
        branch(va, "history_entry_" + row["name"], row["before"])
        at = symbols["history_resume_" + row["name"]]
        word = struct.unpack_from("<I", blob, at - CODE)[0]
        displacement = (word & 0x3ffffff) * 4
        if displacement & 0x8000000:
            displacement -= 0x10000000
        assert word & 0xfc000000 == 0x14000000 and at + displacement == resume, row

    area_abi = json.loads((WORK / "abi_area104.json").read_text())
    for row in area_abi["sites"]:
        va, resume = int(row["va"], 16), int(row["resume"], 16)
        branch(va, "area_entry_" + row["name"], row["before"])
        at = symbols["area_resume_" + row["name"]]
        word = struct.unpack_from("<I", blob, at - CODE)[0]
        displacement = (word & 0x3ffffff) * 4
        if displacement & 0x8000000:
            displacement -= 0x10000000
        assert word & 0xfc000000 == 0x14000000 and at + displacement == resume, row

    life_abi = json.loads((WORK / "abi_life92.json").read_text())
    for row in life_abi["sites"]:
        va, resume = int(row["va"], 16), int(row["resume"], 16)
        branch(va, "life_entry_" + row["name"], row["before"])
        at = symbols["life_resume_" + row["name"]]
        word = struct.unpack_from("<I", blob, at - CODE)[0]
        displacement = (word & 0x3ffffff) * 4
        if displacement & 0x8000000:
            displacement -= 0x10000000
        assert word & 0xfc000000 == 0x14000000 and at + displacement == resume, row

    branch(0x2eb5b4, "crownless_set_text92", "4b43f515")
    branch(0x2eb068, "officer_label_destroy2927", "f44fbea9")
    # OMIT drawer_stock_click2925 (F007) & all 18 skills98.S hooks (F015)

    patch(0x7220094, 0x7100211f, "1f150071", "hq2930: accept supported eight-skill HQ records")
    patch(0x1b41688, 0x71001c3f, "3f100071", "skills2917: permit all eight live slots")
    branch(0x22a8d4, "sengoku_shop_decode2926", "280040b9")
    branch(0x22a578, "sengoku_shop_buy2926", "28e28452")
    branch(0x206f0c, "sengoku_equip_owner2926", "23714815")
    branch(0xaeb100, "wardrobe_refresh_guard2926", "88f6fff0")
    branch(0xda1020, "gold_stock_offer2928", "5cfeff97", True)
    branch(0xad30c4, "wardrobe_open_entry2926", "672dda97", True)
    for va, symbol, before in [
        (0xaf509c, "crownless_bio_scene92", "cbd7e197"),
        (0x279028, "crownless_bio_config20_92", "e8c70394"),
        (0x657178, "crownless_bio_config21_92", "944ff497"),
        (0x2c681c, "crownless_bio_scene92", "eb910294"),
    ]:
        branch(va, symbol, before, True)

    # OMIT readers108 (raven_parse_*108), raven_load_language109, raven_begin_atlases109
    # so ANANKE's sealed 12.5 JSON/INI assets remain authoritative.

    apply_growth2937(patch, branch, symbols, 0xbce0000)

    for va, sym, before in (
        (0x1df654, "rep_scene_open124", "2486c215"),
        (0x203ddf0, "rep_owned_mode124", "3f0b7015"),
        (0x26edd4, "rep_map_entry124", "a0eb7714"),
        (0x1af4e4, "save_file_footer_entry124", "146c7614"),
    ):
        if any(int(item["va"], 16) == va for item in patches):
            raise ValueError(("Reviewed component overlaps already patched site", hex(va)))
        branch(va, sym, before, False)

    table = bytearray(raw[phoff:phoff + phsize * phnum])
    primary_file = ((len(data) + 0xffff) & ~0xffff) + (primary_start & 0xffff)
    file_at = primary_file + len(presentation_blob)

    state = bytearray(UI - STATE + 64)
    struct.pack_into("<64I", state, 0, 0x32534c4a, 5, 100, 0, 100, 0, *([0] * 58))
    struct.pack_into("<20I", state, SEARCH - STATE, 0x3834534a, 1, *([0] * 18))
    struct.pack_into("<16I", state, UI - STATE, 0x3035494a, 1, *([0] * 14))

    extra_at = ((file_at + len(blob) + 0xffff) & ~0xffff) + (extra_start & 0xffff)
    combined_at = (extra_at + len(extra_blob) + 0x3fff) & ~0x3fff
    faction_at = (combined_at + len(combined_blob) + 0x3fff) & ~0x3fff
    repair_at = (faction_at + len(faction_blob) + 0x3fff) & ~0x3fff
    rw_at = (repair_at + len(repair_blob) + 0xffff) & ~0xffff

    table += struct.pack("<IIQQQQQQ", 1, 5, primary_file, primary_start, primary_start, len(presentation_blob) + len(blob), len(presentation_blob) + len(blob), 0x10000)
    table += struct.pack("<IIQQQQQQ", 1, 5, extra_at, extra_start, extra_start, len(extra_blob), len(extra_blob), 0x10000)
    table += struct.pack("<IIQQQQQQ", 1, 5, combined_at, COMBINED2930, COMBINED2930, len(combined_blob), len(combined_blob), 0x4000)
    table += struct.pack("<IIQQQQQQ", 1, 5, faction_at, EXTRA2913, EXTRA2913, len(faction_blob), len(faction_blob), 0x4000)
    table += struct.pack("<IIQQQQQQ", 1, 5, repair_at, REPAIR2936, REPAIR2936, len(repair_blob), len(repair_blob), 0x4000)
    table += struct.pack("<IIQQQQQQ", 1, 6, rw_at, STATE, STATE, len(state), END - STATE, 0x10000)
    phdr_at = (rw_at + len(state) + 0x3fff) & ~0x3fff
    table_bytes = (phnum + 7) * 56
    table += struct.pack("<IIQQQQQQ", 1, 4, phdr_at, PHDR_VA, PHDR_VA, table_bytes, table_bytes, 0x4000)
    for i in range(phnum):
        if struct.unpack_from("<I", table, i * 56)[0] == 6:
            struct.pack_into("<QQQQQ", table, i * 56 + 8, phdr_at, PHDR_VA, PHDR_VA, table_bytes, table_bytes)
    assert len(table) == table_bytes

    data += bytes(primary_file - len(data)) + presentation_blob + blob
    data += bytes(extra_at - len(data)) + extra_blob
    data += bytes(combined_at - len(data)) + combined_blob
    data += bytes(faction_at - len(data)) + faction_blob
    data += bytes(repair_at - len(data)) + repair_blob
    data += bytes(rw_at - len(data)) + state
    data += bytes(phdr_at - len(data)) + table
    struct.pack_into("<Q", data, 32, phdr_at)
    struct.pack_into("<H", data, 56, phnum + 7)

    loader = validate_loader(data)

    for needle in ("王 国 会 战".encode() + b"\0", "多 人 对 战".encode() + b"\0"):
        if needle not in data:
            raise ValueError(f"Menu spacing string missing in .so: {needle!r}")
    if "多人对战".encode() + b"\0" in data:
        raise ValueError("Unspaced 多人对战 present in .so")
    for needle in ("Kingdoms at War".encode() + b"\0", "王国会战".encode() + b"\0", b"main_conquest\0"):
        if needle not in data:
            raise ValueError(f"Required Kingdom Wars string missing in .so: {needle!r}")

    # Check injected segments + full output for forbidden branding/features
    for needle in (
        b"\0Conquest\0",
        b"\0" + "征\u3000服".encode() + b"\0",
        "时代征服".encode() + b"\0",
        "国家宣称是在征服战局中".encode(),
        "在征服/自由模式中".encode(),
        "Ember Chronicle".encode(),
        "薪火史".encode(),
        "天命之轮".encode(),
        b"TMZL",
    ):
        if needle in data:
            raise ValueError(f"Forbidden string found in output .so: {needle!r}")

    destination = destination_dir / "libeuropean-war-6w.so"
    destination.write_bytes(data)

    report = {
        "brand": "ANANKE",
        "baseline": "purgatory-12.5",
        "sourceEngineSHA256": source_hash,
        "sourceProgramHeaders": header_count,
        "outputPath": str(destination.relative_to(ROOT)),
        "outputSHA256": hashlib.sha256(data).hexdigest(),
        "outputBytes": len(data),
        "compiledSources": len(SOURCES),
        "excludedSources": sorted(EXCLUDED_SOURCES),
        "forbiddenSymbolsChecked": 0,
        "patchesCount": len(patches),
        "patches": patches,
        "codeVA": hex(CODE),
        "stateVA": hex(STATE),
        "extraCodeVA147": hex(EXTRA147),
        "catalogueCodeBase2928": hex(extra_start),
        "presentationCodeBase2928": hex(primary_start),
        "extraCodeVA2913": hex(EXTRA2913),
        "combinedCodeBase2930": hex(COMBINED2930),
        "repairCodeVA2936": hex(REPAIR2936),
        "staticRelocationGateA": relocation_gate_a,
        "staticRelocationGateB": relocation_gate_b,
        "loaderChecks": loader,
        "inlineSpeedLabels": labels,
        "branchRelays": {hex(dest): hex(stub) for dest, stub in veneers.items()},
        "status": "host_executed",
    }
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"PASS: Built ANANKE 12.5 native engine -> {destination} ({len(data)} B, {len(patches)} hooks, Gate A & Gate B passed, 0 forbidden symbols)")


def main() -> None:
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--engine", type=Path, default=DEFAULT_ENGINE)
    cli.add_argument("--out-dir", type=Path, default=WORK)
    cli.add_argument("--linked-out", type=Path, default=None)
    cli.add_argument("--report", type=Path, default=DEFAULT_REPORT)
    args = cli.parse_args()
    build(args.engine, args.out_dir, args.linked_out, args.report)


if __name__ == "__main__":
    main()
