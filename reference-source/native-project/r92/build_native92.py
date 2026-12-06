"""Build selected gameplay hooks against the pinned 2.9.3 executable only.

All patched instructions are checked. The new program-header table lives in
its own mapped segment, avoiding the old unbacked-PHDR launch failure.
"""
from pathlib import Path
import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
OUT = Path(__file__).resolve().parent
NATIVE = OUT / 'native'
sys.path[:0] = [str(ROOT / 'FW/deps'), str(NATIVE)]
from elftools.elf.elffile import ELFFile
from upstream111 import native_compatibility
from native_relocations66 import validate as validate_labels
from elf_loader76 import validate as validate_loader

SOURCE = ROOT / 'r92/source/lib/arm64-v8a/libeuropean-war-6w.so'
SOURCE_SHA = '2d4156d20195a04d35eddd0f9cd9cdc5669f8e50ab3b4698692c00de7c11f257'
CODE, STATE, SEARCH, UI, ROSTER, END = 0x65d0000, 0xb000000, 0xb010000, 0xb050000, 0xb070000, 0xbd00000
EXTRA147 = 0x6710000
EXTRA2913 = 0x6804000
COMBINED2930 = 0x67c4000
REPAIR2936 = 0x68c4000
SOURCES = '''native10.S native10.c search48.S search48.c skin48.c skills59.S skills59.c
ui59.c ui59.S ui50.S ui50.c ui52.c ui53.c ui54.c ui55.c ui58.S portraits52.c country52.c
roster61.c roster61.S campaign63.c campaign63.S battle72.c battle_storage72.c battle72.S
upgrade67.c upgrade67.S labels90.c labels90.S display92.c display92.S receipts92.c difficulty2917.c
progression92.c progression92.S turns92.c turns92.S identity92.c identity92.S entities92.c entities92.S actions92.c actions92.S active92.c active92.S morale92.c history92.c history92.S life92.S counter92.c recommend92.c recommend92.S
back95.S back95.c skills98.S skills98.c clamp101.c clamp101.S area104.S world105.c progression104.c menu104.c menu104.S raven105.S country_fit106.c country_scene106.c country_scene106.S equipment107.c equipment_backup107.c equipment_scene107.c raven_merge108.c raven_loader108.c raven_loader108.S raven_language109.c raven_atlas109.c nameplate110.c phone_book106.c phone_book106.S layout146.S layout146.c harbor_clock136.c harbor_clock136.S harbor_events136.c harbor_origin136.S harbor_diplomacy136.S raven_story137.c raven_story137.S raven_orders138.c raven_routes139.c raven_routes139.S raven_extract140.c raven_flow141.c raven_reward142.c raven_reward142.S raven_unlock143.c'''.split()
SOURCES.append('skill_value144.S')
SOURCES.extend(['campaign_view144.c','campaign_view144.S'])
SOURCES.extend(['atlas147.c','atlas147.S','portrait147.c'])
SOURCES.extend(['rewards148.c','rewards148.S'])
SOURCES.extend(['transitions149.c','transitions149.S','texture149.c'])
SOURCES.append('save150.S')
SOURCES.append('skill_lookup151.c')
SOURCES.append('upstream_conflicts2917.c')
SOURCES.extend(['difficulty2918.c','difficulty_config2918.c','difficulty_ui2918.c'])
SOURCES.append('enemy_strength2918.c')
SOURCES.extend(['ai2918.c','ai2918.S'])
SOURCES.extend(['vision2918.c','realism2918.c'])
SOURCES.extend(['realism_visibility_ui2918.c','realism_visibility_ui2918.S'])
SOURCES.append('realism_supply_ui2918.c')
SOURCES.extend(['realism_orders2918.c','realism_orders2918.S'])
SOURCES.extend(['national_rewards2918.c','national_rewards_ui2918.c'])
SOURCES.extend(['stage_thumbnail2918.c','stage_thumbnail2918.S'])
SOURCES.extend(['profile_config_retry2918.c','profile_config_retry2918.S'])
SOURCES.extend(['stage_reward2918.c','stage_reward2918.S','stage_reward_ui2918.c'])
SOURCES.extend(['army_identity2918.c','army_identity2918.S'])
SOURCES.extend(['starter2922.c','starter2922.S'])
SOURCES.append('upgrade_projection2922.S')
SOURCES.append('opponent2922.c')
SOURCES.append('ai_player2922.c')
SOURCES.append('ai_coalition2925.c')
SOURCES.append('diplomacy_facilities2925.c')
SOURCES.append('diplomacy_muster2925.c')
SOURCES.extend(['ai_technology2922.c','ai_technology2922.S'])
SOURCES.append('ai_policy2922.c')
SOURCES.append('ai_tactics2922.c')
SOURCES.append('ai_trade2922.c')
SOURCES.append('campaign_mission2922.c')
SOURCES.extend(['map_art2922.c','map_art2922.S'])
SOURCES.append('map_overview2936.c')
SOURCES.extend(['map_art_render2922.c','map_art_render2922.S'])
SOURCES.append('profile_ui2922.c')
SOURCES.append('daily_ui2922.c')
SOURCES.append('music_shuffle2922.c')
SOURCES.append('menu_theme2922.c')
SOURCES.extend(['music155.c','music155.S'])
SOURCES.append('headquarters157.c')
SOURCES.append('frontier_player2928.S')
SOURCES.append('frontier_load2928.c')
SOURCES.append('technology2928.c')
SOURCES.extend(['backpack2928.c','backpack2928.S'])
SOURCES.append('equipment_instances2937.c')
SOURCES.extend(['equipment_growth2937.c','equipment_growth2937.S'])
SOURCES.extend(['victories2928.c','victories2928.S','victory_panel2928.c'])
SOURCES.append('officer_context2927.c')
SOURCES.append('goldskin2928.c')
SOURCES.extend(['reward_slots157.c','reward_slots157.S'])
SOURCES.extend(['map_heads157.c','map_heads157.S'])
SOURCES.append('hq_schedule159.c')
SOURCES.extend(['engine161.c','engine161.S'])
SOURCES.append('dispatch162.c')
SOURCES.append('viewport165.c')
SOURCES.extend(['forms165.c','forms165.S'])
SOURCES.append('detail_ui166.c')
# J (claims, tech load/tree clamps): registered here, away from the claims176 line other patches extend.
SOURCES.extend(['claims176_load.c','claims176_tree976.c','claims176_tree976.S'])
SOURCES.append('ai_queue167.S')
SOURCES.extend(['layout171.c','layout171.S','abort171.c','abort171.S'])
SOURCES.append('tooltips176.c')
SOURCES.extend(['collection176.c','collection176.S'])
SOURCES.append('battle_hud176.c')
SOURCES.extend(['claims176.c','claims176.S'])
SOURCES.append('enterwar177.c')  # R177F
# 需求H 国策（独立一批）：纯逻辑 + 引擎绑定 + 晋升钩子。  # R195
SOURCES.extend(['policy_core195.c','policy195.c','policy195.S'])  # R195
SOURCES.extend(['kb2912.c','kb4_text.c'])  # 2.9.12 王国会战选国 + KB-4 文案钩
SOURCES.append('country_input2915.S')  # 2.9.15 independent country screen map-input guards
SOURCES.extend(['saveguard2915.c','saveguard2915.S'])  # preserve previous battle save if no complete world
SOURCES.extend(['faction_ops291305.c','faction_ops291305.S'])  # 2.9.13 Mod5 派系特性
SOURCES.extend(['faction_runtime2913.c','faction_data2913.c','faction_details2913.c',
                'faction_quote2913.c','faction_quote2913.S'])
SOURCES.extend(['undo178.c','undo178.S'])  # 2.9.13 cand6 撤回移动守卫（悔棋）


def prepare_generated_sources():
    """Generate deterministic headers before recording compilation inputs."""
    from ai_historical2925 import generate as generate_ai_roster2925
    generate_ai_roster2925()
    from diplomacy_relations2925 import generate as generate_relations2925
    generate_relations2925()
    from compile_music2922 import generate as generate_music2922
    generate_music2922()
    # Derive lifecycle sites from the audited generator on every build. Army
    # initialization must never reappear as a live ownership observation.
    from compile_life92 import compile_life
    compile_life()
    from campaign2922 import compile_native_header as compile_mission2922
    compile_mission2922()
    from campaign_covers2922 import compile_native_header as compile_covers2922
    compile_covers2922()
    # Rebuild the immutable era/country mechanism profiles from their portable
    # source configuration. No mutable pointers or external runtime file path.
    from faction_data2913 import generate as generate_faction_data2913
    generate_faction_data2913()
    # Rebuild display identities from the current reviewed naming policy.
    from nameplate_catalog110 import compile_header
    compile_header()
    from compile_display92 import compile_display
    compile_display()
    from r157.skill_art import compile_header as compile_skill_art157
    compile_skill_art157()
    from r157.rewards import compile_header as compile_reward_stars157
    compile_reward_stars157()
    from r157.balance import compile_native as compile_balance157
    compile_balance157()
    from r92.balance2918 import compile_native as compile_balance2918
    compile_balance2918()
    from takeover.difficulty2918.ui.prepare_layout2918 import write_header as difficulty_header2918
    difficulty_header2918(NATIVE / 'difficulty_ui2918_layout.h')


def build(source=SOURCE, destination_dir=OUT, linked_path=None):
    prepare_generated_sources()
    source_hash, header_count, changed_instructions = native_compatibility(source,SOURCE)
    destination_dir.mkdir(parents=True,exist_ok=True)
    raw = source.read_bytes()
    with source.open('rb') as stream:
        original = ELFFile(stream)
        segments = [dict(s.header) for s in original.iter_segments()]
        loads = [s for s in segments if s['p_type'] == 'PT_LOAD']
    reserved = []
    def reserve(start, end):
        # Android may use 16 KiB pages. Non-overlapping logical ranges are
        # insufficient when two segments still share a mapped page.
        a, b = start & ~0x3fff, (end + 0x3fff) & ~0x3fff
        for s in loads:
            x = s['p_vaddr'] & ~0x3fff
            y = (s['p_vaddr'] + s['p_memsz'] + 0x3fff) & ~0x3fff
            if a < y and x < b:
                raise ValueError(('Upstream allocation collision', hex(start), hex(end), hex(x), hex(y)))
        for x, y in reserved:
            if a < y and x < b:
                raise ValueError(('Injected allocation collision', hex(start), hex(end), hex(x), hex(y)))
        reserved.append((a, b))
    # Keep the mapped transient domain and C bounds under the same check.
    import re
    layout_end = re.search(r'^#define JL_END72 (0x[0-9a-fA-F]+)ul', (NATIVE / 'native_layout72.h').read_text(), re.M)
    assert layout_end and int(layout_end.group(1),16) == END, 'Native state end/header mismatch'
    reserve(STATE, END)
    PHDR_VA=0xbd00000
    reserve(PHDR_VA,PHDR_VA+0x8000)
    environment = dict(os.environ)
    environment['ZIG_GLOBAL_CACHE_DIR'] = str(OUT / '.cache/zig-global')
    environment['ZIG_LOCAL_CACHE_DIR'] = str(OUT / '.cache/zig-local')
    elfpath = linked_path or NATIVE / 'crownless92.elf'
    # Zig's compiler driver forwards only its last -T argument. Keep the
    # audited static layout and generated resume symbols in one script.
    linkscript = OUT / '.cache/native92.ld'
    linkscript.parent.mkdir(parents=True, exist_ok=True)
    linkscript.write_text((NATIVE / 'native10.ld').read_text() + '\n' +
                          (NATIVE / 'life92.ld').read_text() + '\n' +
                          (NATIVE / 'area104.ld').read_text() + '\n' +
                          (NATIVE / 'raven105.ld').read_text() + '\n' +
                          (NATIVE / 'policy195.ld').read_text() + '\n' +
                          (NATIVE / 'ai2918.ld').read_text() + '\n' +
                          (NATIVE / 'realism_visibility_ui2918.ld').read_text() + '\n' +
                          (NATIVE / 'realism_orders2918.ld').read_text())
    # The Zig assembly cache can reuse .S objects after an included .h / .inc
    # changes. Include their content in the compiler command for every object.
    headers = hashlib.sha256()
    for path in sorted([*NATIVE.glob('*.h'), *NATIVE.glob('*.inc')]):
        headers.update(path.name.encode() + b'\0' + path.read_bytes() + b'\0')
    compiler = [str(ROOT / 'FW/toolchain/ziglang/zig'), 'cc', '-DTTZL_PUBLIC55=1',
        '-DCROWNLESS_HEADER_SET=0x'+headers.hexdigest()[:16]+'ULL',
        '-DJL_CODE_HIGH72='+hex(CODE >> 16),
        '-target', 'aarch64-linux-gnu', '-O2', '-ffreestanding', '-fPIC',
        '-fno-stack-protector', '-fno-unwind-tables', '-fno-asynchronous-unwind-tables',
        '-fno-builtin', '-mcpu=generic+reserve_x18', '-nostdlib']
    # Keep the real sheet layout callers in a simple ARM64 frame chain. Only
    # this C translation unit changes code generation; assembly and every
    # other injected source retain their existing compiler options.
    forms_object = destination_dir / 'forms165-frame-pointer.o'
    subprocess.run([*compiler, '-fno-omit-frame-pointer', '-c',
                    str(NATIVE / 'forms165.c'), '-o', str(forms_object)],
                   env=environment, check=True)
    # Keep the reviewed C sources unchanged. Separate objects let the linker
    # select only these modules for their own checked executable allocation.
    placed_objects = {}
    for name, object_name in (('victories2928.c', 'victory2936-placed.o'),
                              ('map_overview2936.c', 'overview2936-placed.o'),
                              ('equipment_instances2937.c', 'equipment-instances2937-placed.o'),
                              ('equipment_growth2937.c', 'equipment-growth2937-placed.o'),
                              ('equipment_growth2937.S', 'equipment-growth2937-assembly.o'),
                              ('ai_coalition2925.c', 'diplomacy124-placed.o')):
        obj = destination_dir / object_name
        subprocess.run([*compiler, '-fno-lto', '-c', str(NATIVE / name), '-o', str(obj)],
                       env=environment, check=True)
        placed_objects[name] = str(obj)
    inputs = [str(forms_object) if name == 'forms165.c' else
              placed_objects.get(name, str(NATIVE / name)) for name in SOURCES]
    # P0 2.9.11：取出最终 ld.lld 命令供 Gate A 重链审计（ZIG_VERBOSE_LINK 只打印命令，不改变链接结果）。
    link_env = dict(environment, ZIG_VERBOSE_LINK='1')
    linked = subprocess.run([*compiler, '-Wl,--no-gc-sections',
        '-Wl,-e,recruit_entry10', '-Wl,--build-id=none', '-Wl,-T,' + str(linkscript),
        *inputs, '-o', str(elfpath)],
        env=link_env, capture_output=True, text=True)
    if linked.returncode:
        sys.stderr.write(linked.stdout or '')
        sys.stderr.write(linked.stderr or '')
        raise SystemExit('native link failed: %s' % linked.returncode)
    sys.stdout.write(linked.stdout)
    sys.stderr.write(''.join(l + '\n' for l in linked.stderr.splitlines() if not l.startswith('ld.lld ')))
    import static_reloc_gate211 as reloc_gate
    relocation_gate_a = reloc_gate.gate_a(ROOT / 'FW/toolchain/ziglang/zig', linked.stdout + '\n' + linked.stderr,
                                          elfpath, environment)
    with elfpath.open('rb') as stream:
        elf = ELFFile(stream)
        sections = [s for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_size']]
        if any(s['sh_type'] == 'SHT_NOBITS' for s in sections):
            raise ValueError('Unexpected mutable compiler storage')
        # 注意：这里是 -static 非 PIE 链接，链接器会把绝对重定位就地填成链接期常量、不留重定位节，
        # 所以本检查对「未重定位绝对指针」无效（2.9.11 atlas_card147 闪退即漏于此）；真正的门禁是上面的 Gate A 和下面的 Gate B。
        if any(s['sh_type'].startswith('SHT_REL') for s in elf.iter_sections()):
            raise ValueError('Runtime relocation would be required')
        labels = validate_labels(elf)
        symbols = {s.name: s['st_value'] for s in elf.get_section_by_name('.symtab').iter_symbols() if s.name}
        extra = next(s for s in sections if s.name == '.extra147')
        if extra['sh_addr'] != EXTRA147:
            raise ValueError('R147 extra segment relocated unexpectedly')
        original_extra147 = extra.data()
        catalogue = [s for s in sections if s.name in ('.catalogue_text2928', '.catalogue_read2928')]
        extra_start = 0x6704000 if catalogue else EXTRA147
        bounds = [(s['sh_addr'], s['sh_addr'] + s['sh_size']) for s in catalogue]
        if not all(extra_start <= lo < hi <= EXTRA147 for lo, hi in bounds):
            raise ValueError('Encyclopedia code and constants exceed their three-page allocation')
        catalogue_bytes2928 = sum(hi - lo for lo, hi in bounds)
        extra_blob = bytearray(EXTRA147 - extra_start) + original_extra147
        for s in catalogue:
            at = s['sh_addr'] - extra_start
            extra_blob[at:at + s['sh_size']] = s.data()
        faction = next(s for s in sections if s.name == '.extra2913')
        if faction['sh_addr'] != EXTRA2913:
            raise ValueError('Era/country mechanism segment relocated unexpectedly')
        faction_blob = faction.data()
        presentation = [s for s in sections if s.name in ('.presentation_text2928', '.presentation_read2928')]
        if not presentation:
            raise ValueError('Missing legendary presentation code')
        primary_start = 0x65c4000
        presentation_blob = bytearray(CODE - primary_start)
        presentation_bytes = 0
        for s in presentation:
            at = s['sh_addr'] - primary_start
            size = s['sh_size']
            if at < 0 or at + size > len(presentation_blob):
                raise ValueError('Presentation overlaps the stock page or PHDR table')
            presentation_blob[at:at+size] = s.data()
            presentation_bytes += size
        combined_sections = [s for s in sections if s.name in ('.combined_text2930', '.combined_read2930')]
        if (len(combined_sections) != 2 or combined_sections[0]['sh_addr'] != COMBINED2930 or
            any(s['sh_flags'] & 1 or not s['sh_size'] for s in combined_sections) or
            not combined_sections[0]['sh_flags'] & 4 or combined_sections[1]['sh_flags'] & 4):
            raise ValueError('Invalid combined text/read-only sections')
        end = max(s['sh_addr']+s['sh_size'] for s in combined_sections)
        if end > 0x6800000:
            raise ValueError('Combined region overlaps upstream')
        combined_blob = bytearray(end - COMBINED2930)
        for s in combined_sections:
            start = s['sh_addr'] - COMBINED2930
            combined_blob[start:start+s['sh_size']] = s.data()
        repair_sections = [s for s in sections if s.name in ('.repair_text2936', '.repair_read2936')]
        if (len(repair_sections) != 2 or repair_sections[0]['sh_addr'] != REPAIR2936 or
            any(s['sh_flags'] & 1 or not s['sh_size'] for s in repair_sections) or
            not repair_sections[0]['sh_flags'] & 4 or repair_sections[1]['sh_flags'] & 4):
            raise ValueError('Invalid separate repair code/read-only sections')
        repair_end = max(s['sh_addr'] + s['sh_size'] for s in repair_sections)
        if repair_end > 0x68f0000:
            raise ValueError('Separate repair code reaches upstream 0x68f0000 page')
        repair_blob = bytearray(repair_end - REPAIR2936)
        for s in repair_sections:
            start = s['sh_addr'] - REPAIR2936
            repair_blob[start:start + s['sh_size']] = s.data()
        primary = [s for s in sections if s.name not in ('.repair_text2936', '.repair_read2936', '.combined_text2930', '.combined_read2930', '.presentation_text2928', '.presentation_read2928', '.extra147', '.extra2913', '.catalogue_text2928', '.catalogue_read2928')]
        blob = bytearray(max(s['sh_addr'] + s['sh_size'] for s in primary) - CODE)
        for s in primary:
            blob[s['sh_addr'] - CODE:s['sh_addr'] - CODE + s['sh_size']] = s.data()
    if symbols['recruit_entry10'] != CODE + 0x4000 or len(blob) >= STATE - CODE:
        raise ValueError('Embedded code layout changed')
    reserve(primary_start, CODE + len(blob))
    reserve(extra_start, extra_start + len(extra_blob))
    reserve(EXTRA2913, EXTRA2913 + len(faction_blob))
    reserve(COMBINED2930, COMBINED2930 + len(combined_blob))
    reserve(REPAIR2936, REPAIR2936 + len(repair_blob))
    # Gate B：注入只读数据 / 数据里不得出现指向注入代码 / 数据链接地址的 8 字节值。
    relocation_gate_b = reloc_gate.gate_b(elfpath, [(primary_start, CODE + len(blob)),
        (extra_start, extra_start + len(extra_blob)),
        (EXTRA2913, EXTRA2913 + len(faction_blob)), (COMBINED2930, COMBINED2930 + len(combined_blob)),
        (REPAIR2936, REPAIR2936 + len(repair_blob)), (STATE, END)])
    phoff = struct.unpack_from('<Q', raw, 32)[0]
    phsize, phnum = struct.unpack_from('<HH', raw, 54)
    if (phsize, phnum) != (56, header_count) or (phnum + 7) * 56 > 0x8000:
        raise ValueError('Program-header layout changed')
    veneer_cursor = 0  # PHDR now has its own read-only PT_LOAD
    veneers = {}
    data, patches = bytearray(raw), []

    def offset(va):
        s = next(s for s in loads if s['p_vaddr'] <= va < s['p_vaddr'] + s['p_filesz'])
        return s['p_offset'] + va - s['p_vaddr']

    def patch(va, after, before, purpose):
        at = offset(va)
        if at in changed_instructions:
            raise ValueError(('Upstream game instruction is in use',hex(va)))
        if data[at:at + 4] != bytes.fromhex(before):
            raise ValueError(('Instruction changed', hex(va), before, data[at:at+4].hex()))
        struct.pack_into('<I', data, at, after)
        patches.append({'va': hex(va), 'before': before, 'after': data[at:at+4].hex(), 'purpose': purpose})

    def branch(va, target, before, link=False):
        nonlocal veneer_cursor
        dest = symbols[target] if isinstance(target, str) else target
        delta = dest - va
        if delta % 4:
            raise ValueError(('Unaligned ARM64 branch', hex(va), target))
        if not -(1 << 27) <= delta < (1 << 27):
            # A single B relay preserves every register, NZCV and LR. BL at
            # the original call site still returns to that site's successor.
            if dest not in veneers:
                stub = CODE + veneer_cursor
                relay = dest - stub
                if veneer_cursor + 4 > 0x4000 or not -(1 << 27) <= relay < (1 << 27):
                    raise ValueError(('No reachable branch relay', hex(va), target))
                struct.pack_into('<I', blob, veneer_cursor, 0x14000000 | ((relay // 4) & 0x3ffffff))
                veneers[dest] = stub
                veneer_cursor += 4
            delta = veneers[dest] - va
            if not -(1 << 27) <= delta < (1 << 27):
                raise ValueError(('Branch relay out of reach', hex(va), target))
        patch(va, (0x94000000 if link else 0x14000000) | ((delta // 4) & 0x3ffffff), before, str(target))
        if dest in veneers:
            patches[-1]['relayVA'] = hex(veneers[dest])

    # Bind military score and formation settlement to the stock transaction.
    branch(0x1b5480, 'victory_score2936', '18250194', True)
    branch(0x1b54b8, 'victory_settlement2936', '2f070294', True)

    # Android tagged heap pointers must not change std::map end identity.
    # All three direct callers of the inherited iterator are covered, including
    # their empty-container comparisons before the first successor call.
    branch(0x16e9394, 'achievement_next2936', '1f0001eb')
    branch(0x16e9410, 'achievement_cmp_refresh2936', 'bf0214eb', True)
    branch(0x16e894c, 'achievement_cmp_update2936', '1f0017eb', True)
    branch(0x17a20e0, 'achievement_cmp_chapter2936', '1f0319eb', True)
    branch(0x22f814, 'achievement_cmp_storage2936', 'df0217eb', True)
    branch(0x22f8e0, 'achievement_step_x23_2936', 'e80640f9', True)
    patch(0x22f8e4, 0x14000010, 'a80000b4', 'achievement_save_successor_resume2936')
    branch(0x22fda0, 'achievement_cmp_storage2936', 'df0217eb', True)
    branch(0x22fde0, 'achievement_step_x23_2936', 'e80640f9', True)
    patch(0x22fde4, 0x14000018, 'e80000b5', 'achievement_list_fast_successor_resume2936')
    branch(0x22fdf8, 'achievement_step_x23_2936', 'e80640f9', True)
    patch(0x22fdfc, 0x14000012, 'a80000b4', 'achievement_list_grow_successor_resume2936')
    branch(0x22fe98, 'achievement_visible2936', '091c40f9')
    branch(0x22ff1c, 'achievement_ready2936', '091c40f9')

    # Stage::Save 0x234c4c: canonical node identity for every serialized tree.
    # The original protobuf fields, write order, and declared values are intact.
    branch(0x234c74,'stage_cmp_x24_x23_2936','1f0317eb',True)
    branch(0x234d14,'stage_step_x24_x23_2936','080740f9',True)
    patch(0x234d18,0x14000012,'a80000b4','stage_save_progress_next2936')
    branch(0x234d70,'stage_cmp_x22_x24_2936','df0218eb',True)
    branch(0x234de8,'stage_step_x24_x22_2936','080740f9',True)
    patch(0x234dec,0x14000012,'a80000b4','stage_save_unlock_next2936')
    branch(0x234e44,'stage_cmp_x22_x24_2936','df0218eb',True)
    branch(0x234ebc,'stage_step_x24_x22_2936','080740f9',True)
    patch(0x234ec0,0x14000012,'a80000b4','stage_save_history_next2936')
    branch(0x234f18,'stage_cmp_x23_x24_2936','ff0218eb',True)
    branch(0x234f34,'stage_cmp_x25_x26_2936','3f031aeb',True)
    branch(0x234fcc,'stage_step_x26_x25_2936','480740f9',True)
    patch(0x234fd0,0x17ffffd9,'a80000b4','stage_save_country_next2936')
    branch(0x235014,'stage_step_x24_x23_2936','080740f9',True)
    patch(0x235018,0x14000012,'a80000b4','stage_save_era_next2936')
    branch(0x235094,'achievement_cmp_storage2936','df0217eb',True)
    branch(0x235130,'achievement_step_x23_2936','e80640f9',True)
    patch(0x235134,0x14000010,'a80000b4','stage_save_route_next2936')

    # Stage::Clear is called by Stage::Load before rebuilding progress.
    branch(0x2341d0,'stage_cmp_x21_x22_2936','bf0216eb',True)
    branch(0x2341e8,'stage_step_x22_x21_2936','c80640f9',True)
    patch(0x2341ec,0x17fffff9,'a80000b4','stage_clear_progress_next2936')
    branch(0x234284,'achievement_cmp_storage2936','df0217eb',True)
    branch(0x2342b0,'achievement_step_x23_2936','e80640f9',True)
    patch(0x2342b4,0x14000012,'a80000b4','stage_clear_era_next2936')

    # Progress totals, grade lookup, grouped stars and summary queries.
    branch(0x236da0,'stage_cmp_x23_x24_2936','ff0218eb',True)
    branch(0x236e04,'stage_step_x24_x23_2936','080740f9',True)
    patch(0x236e08,0x14000010,'a80000b4','stage_progress_totals_next2936')
    branch(0x236e6c,'stage_cmp_x8_x23_2936','1f0117eb',True)
    branch(0x236eb0,'achievement_cmp_storage2936','df0217eb',True)
    branch(0x236ef4,'achievement_step_x23_2936','e80640f9',True)
    patch(0x236ef8,0x14000012,'a80000b4','stage_grade_query_next2936')
    branch(0x236f94,'stage_cmp_x23_x25_2936','ff0219eb',True)
    branch(0x237084,'stage_step_x25_x23_2936','280740f9',True)
    patch(0x237088,0x1400002d,'480400b4','stage_grouped_stars_existing_next2936')
    branch(0x237108,'stage_step_x25_x23_2936','280740f9',True)
    patch(0x23710c,0x1400000c,'08fcffb5','stage_grouped_stars_added_next2936')
    branch(0x237f94,'stage_cmp_x21_x22_2936','bf0216eb',True)
    branch(0x237fcc,'stage_step_x22_x21_2936','c80640f9',True)
    patch(0x237fd0,0x14000012,'a80000b4','stage_summary_campaign_next2936')
    branch(0x238030,'stage_cmp_x21_x23_2936','bf0217eb',True)
    branch(0x23806c,'stage_step_x23_x21_2936','e80640f9',True)
    patch(0x238070,0x14000010,'a80000b4','stage_summary_conquest_next2936')

    # Preserve stock CKernel::GetString outside a dated frontier polity.
    branch(0x1de71c,'frontier_get_string2926','1ce5b415')

    # Fresh conquest diplomacy initialization only; saves never take this edge.
    branch(0x203cb44, 'kb2917_diplomacy_new_world', '4e030094', True)
    # Only a selected new neutral player needs the author's normal third-side activation.
    branch(0x1afecc, 'frontier_player_camp_entry2928', '0800261e', True)
    # Restore only known unended human 0/5 legacy state before stock relation rebuilding.
    branch(0x1afb9c, 'frontier_player_restore_entry2928', 'de360194', True)
    # BuildPlace is an issued world-5 area ID. Map 95 uses a wider physical array.
    branch(0x241138, 'frontier_build_place_area95', '04e2fd97', True)

    # Difficulty-scoped tactical evaluation. The complete original planner,
    # including Purgatory's author wrapper, remains the action generator.
    branch(0x2392b4, 'ai2918_plan_entry', '27080094', True)
    branch(0x240294, 'ai2918_plan_entry', '2fecff97', True)
    branch(0x2403ec, 'ai2918_plan_entry', 'd9ebff97', True)
    branch(0x240fb8, 'ai2918_plan_entry', 'e6e8ff97', True)
    branch(0x23e580, 'ai2918_attack_entry', 'ff0302d1')
    branch(0x23c838, 'ai2918_move_entry', '9f03086b')
    branch(0x1f0774, 'ai2918_army_entry', '009440f9')
    branch(0x1f106c, 'ai2918_garrison_entry', '087440f9')
    branch(0x7b80008, 'ai2918_targets_entry', 'fe67bca9')
    branch(0x1f516c, 'rv_ui_draw_entry2918', 'ff8301d1')
    branch(0x1f55e8, 'rv_ui_effect_entry2918', '008c40f9')
    branch(0x1f5458, 'rv_ui_garrison_entry2918', '007840f9')
    branch(0x1fc2c8, 'rv_ui_city_entry2918', 'ff4302d1')
    branch(0x1d04ac, 'rv_ui_getarmy_entry2918', 'b2800094', True)
    branch(0x1d05e8, 'rv_ui_moving_entry2918', '95a240f9')
    branch(0x1ce7a8, 'rv_ui_panel_entry2918', 'e80f19fc')
    branch(0x1ea148, 'rv_ui_click_entry2918', '8698e915')
    branch(0x26fa1c, 'rv_ui_getarmy_entry2918', '5603fe97', True)
    # Keep the author's full terrain pass, then shade only the current
    # viewport according to the player's actual observations.
    branch(0x5801f4c, 'realism_visibility_map2922', '95f9ff97', True)
    # New upstream removed this duplicate visibility call; keep its NOP.
    # A full battle panel must also gate the native map's pointer, zoom and
    # inertia paths. Its own actions retain the original readiness check.
    for va, before in ((0x1e8964, '60000094'), (0x1e9b8c, 'd6fbff97'),
                       (0x1e9c68, '9ffbff97'), (0x1e9d78, '5bfbff97'),
                       (0x1ea0a4, '90faff97')):
        branch(va, 'faction_battle_ready2922', before, True)
    branch(0x2ad938, 'stage_thumbnail_entry2918', '11f30094', True)
    branch(0x19762c, 'army_identity_lookup_entry2918', '08f84ef9')
    branch(0x7c46870, 'army_identity_available_entry2918', 'f70f1cf8')
    branch(0x184791c, 'profile_config_load_entry2918', 'd8310094', True)
    branch(0x1847934, 'profile_config_load_entry2918', 'd2310094', True)
    branch(0x204b4c, 'realism_orders_entry2918', 'a576e915')
    branch(0x23570c, 'stage_reward_entry2918', 'a0aaf515')
    branch(0x1770700, 'stage_reward_gate_entry2918', 'fd7bbaa9')
    # The roguelike result writer and legacy claim ledger use independent raw fsync paths.
    branch(0x17642a0, 'result_sync_retry_entry', '480a80d2')
    branch(0x17707e8, 'result_sync_retry_entry', '010000d4', True)
    # The diplomacy score writer bypasses stock conquest achievement progress.
    branch(0x2076344, 'diplomacy_grade_entry', '1f832439')
    # Route authored ordinary-campaign unique equipment to the stock
    # per-item, three-star settlement; use its existing inventory/claim log.
    branch(0x1b42da4, 'unique_gear_outer_entry', '3f190071', True)
    branch(0x7fb00d8, 'unique_gear_inner_entry', '1f190071', True)
    branch(0x7fb019c, 'unique_gear_kind_entry', '3f050071', True)
    branch(0x7fb01b8, 'unique_gear_alt_entry', 'e8aa56a9', True)
    branch(0x7fb02c4, 'unique_gear_chance_entry', '0829099b', True)
    # ItemBag::Init's existing final grant. Existing-save Read resets this
    # seed before restoring its own inventory, including absent ticket rows.
    branch(0x22ac60, 'starter_items_entry2922', 'b1000014')

    for va, symbol, linked in [(0x16e4000,'music_play155',False), (0x16e4be0,'music_init155',True), (0x16e45dc,'music_original155',True), (0x16e60e0,'music_player155',True), (0x174a00c,'music_gallery_path155',True)]:
        branch(va,symbol,raw[offset(va):offset(va)+4].hex(),linked)
    # CSceneHistory Open / destructor: optional history.mp3 theme (no-op if absent).
    branch(0x2c8d70,'history_open_entry155','f50f1df8')
    branch(0x2c8734,'history_close_entry155','f30f1ef8')
    # CSceneMain Open: restore menu music on every path that re-opens the menu.
    branch(0x254108,'main_open_entry155','ebab006d')
    for va,symbol in [(0x16e4bf0,'music_refresh165'),(0x16e573c,'music_pick165'),
                      (0x16e454c,'music_original_pick165'),(0x17c64c,'music_tick165')]:
        branch(va,symbol,raw[offset(va):offset(va)+4].hex())
    # Actual shared battle Open. The old 1eac64 selector has no live caller.
    branch(0x1e8ca8,'music_battle156',struct.pack('<I',0x94000000|(((0x16e4000-0x1e8ca8)//4)&0x3ffffff)).hex(),True)
    # The actual HQ's lazy path is the upstream 0x810... extension. Older
    # portraits52 unit tests did not enter this shipped path.
    branch(0x77405c8,'hq_range157','200600b4')
    for va,symbol in [(0x774047c,'hq_bind159'),(0x7740788,'hq_tick159')]:
        branch(va,symbol,raw[offset(va):offset(va)+4].hex())
    # Ghidra notes use image base +0x100000; these are verified original ELF VAs.
    # Keep the author's alternate map texture load and actual world-load guard.
    for va in (0x189e344,0x189c988):
        branch(va,'map_texture_guard161','e00200f9')
    branch(0x1f4a3d4,'world_load161','f79e8997',True)
    # R177: read-only observation of the original LoadGame 0x1af3a4 stages
    # (file open, YSAE header, author/Crownless world reader). Each replaces
    # one original BL and returns the callee's result unchanged.
    branch(0x1af4a0,'load_open177','6b06ff97',True)
    branch(0x1b0c34,'save_open_entry2915','8600ff97',True)
    # Six shared pause-menu slots: require this operation's World commit. Dates
    # and availability can be read back from the committed World itself.
    branch(0x16d4f8,'manual_slot_resolve_entry2925','f70f1cf8')
    branch(0xdb15d8,'manual_slot_open2925','f353bca9')
    branch(0xdb1ea8,'manual_slot_write_entry2925','9efacf97')
    branch(0xdb16e0,'manual_slot_restore2925','f353bca9')
    branch(0xdb17c8,'manual_slot_probe2925','f353bea9')
    branch(0xdb1878,'manual_slot_meta2925','f353bca9')
    branch(0x1f4a53c,'load_header177','00ffff97',True)
    branch(0x1af50c,'load_world177','bd6a7694',True)
    branch(0x1f4a5a0,'failed_scene161',raw[offset(0x1f4a5a0):offset(0x1f4a5a0)+4].hex(),True)
    branch(0x1eaf6c,'manager_tick161','e80f1bfc')
    # Skip the temporary country-tile list only when the existing planner
    # already refuses this building action. Preserve the original false
    # return/empty-list cleanup and all normal planning/random gateways.
    branch(0x2404d4, 'ai_build_queue167', '162c40f9')
    branch(0x200718, 'conquest_population_entry2925', 'f90f1bf8')
    branch(0x28e5bc, 'tech_reset_click_entry2925', 'ff4301d1')
    branch(0x28eba0, 'tech_detail_reset2925', '79010014')
    branch(0x2000ee8, 'overview_frame_entry2925', '08050090')

    branch(0x179d8ec, 'portrait_detail_image2925', 'fd7b41a9')
    branch(0x5440674, 'detail_layout_entry146', '403700b4')
    # The live rank/title binder resizes its HD image after detail reflow.
    # Preserve its original setter except for the revised exterior badges.
    branch(0x5424348, 'detail_badge_size_entry146', '6806bb96', True)
    branch(0x16ec844, 'card_fit_entry146', 'fd7bbda9')
    branch(0x2b3c0c, 'atlas_texture_entry147', raw[offset(0x2b3c0c):offset(0x2b3c0c)+4].hex(), True)
    for va,symbol in [(0x2b2be0,'atlas_open_entry147'),(0x2b3a70,'atlas_resume_entry147'),
                      (0x2b2cb4,'atlas_restore_entry147'),
                      (0x2b275c,'atlas_enter_entry147'),(0x2b3c10,'atlas_card_entry147'),
                      (0x2b3e04,'atlas_select_entry147'),(0x2bda18,'country_open_entry147'),
                      (0x2bd63c,'country_tick_entry147'),(0x2bdcb4,'country_layout_entry147'),
                      (0x1eff050,'portrait_small_entry147')]:
        branch(va,symbol,raw[offset(va):offset(va)+4].hex())
    # Only the stock conquest-map selection dispatch. Its coordinate hit,
    # drag/zoom handling and native selectable-country checks stay intact.
    branch(0x2be820, 'kb2913_country_map_dispatch', '8d83fc97', True)
    # Block world-map gestures while the independent country page/modal owns
    # the scene; explicit map mode resumes the exact upstream implementations.
    for va,symbol,before in ((0x2be304,'kb2915_country_down','e923bc6d'),
                              (0x2be3f8,'kb2915_country_move','ff8301d1'),
                              (0x2be6ac,'kb2915_country_up','ff4306d1'),
                              (0x2be1d4,'kb2915_country_wheel','ff0301d1'),
                              (0x2be26c,'kb2915_country_wheel_secondary','ff0301d1')):
        branch(va,symbol,before)

    for va, symbol in [(0x278da8,'loading_open_entry149'),(0x278cbc,'loading_tick_entry149')]:
        branch(va,symbol,raw[offset(va):offset(va)+4].hex())
    for va, symbol in [(0x1739f4,'texture_entry149'),(0x1732e4,'texture_shutdown149'),(0x1730ec,'texture_destruct149')]:
        branch(va,symbol,raw[offset(va):offset(va)+4].hex())
    # The atlas is now opaque UI. Do not load its invisible old world map,
    # or rebuild that map and its scene animation on every selected folio.
    # Keep the empty map controller allocated for the original close path.
    branch(0x2b2ddc,0x2b2e74,raw[offset(0x2b2ddc):offset(0x2b2ddc)+4].hex())
    patch(0x2b2ea4,0xd503201f,raw[offset(0x2b2ea4):offset(0x2b2ea4)+4].hex(),'atlas149: omit covered world-map load')
    branch(0x2b413c,0x2b4390,raw[offset(0x2b413c):offset(0x2b413c)+4].hex())
    # SceneSelectConquest::Refresh still owns all three real notification
    # widgets. The redesigned function drawer lives beside tmp_body, so its
    # achievement/pass controls must be found from the complete live Form.
    # Replace only these three GetBody calls with `ldr x0,[x0,#0x60]`.
    # Keep native GetChild/SetVisible and the reward checks intact; do not
    # suppress null widgets globally or create duplicate hidden controls.
    for va, before in ((0x2b3864, 'c4abfe97'), (0x2b38a8, 'b3abfe97'),
                       (0x2b390c, '9aabfe97')):
        patch(va, 0xf9403000, before, 'kingdom2914: find stock notification widgets in the live Form')
    # Upgrades and skill details retain their original payment/ownership checks.
    branch(0x209aa8, 'skill_initial_value144', '6c2140b9')
    branch(0x19bf6c, 'skill_type_level151', 'e8071d32')
    branch(0x1d4ef0, 'crownless_skill_render_entry90', 'f657bda9')
    branch(0x1d5000, 'skill_arrow_entry29', '20008052')
    branch(0x26e5a8, 'turn_timing_register2930', '7eddfd97', True)
    branch(0x26e8ac, 'turn_timing_local2930', '07effd97', True)
    branch(0x26e90c, 'turn_timing_world2930', '0beffd97', True)
    branch(0x26ec20, 'turn_timing_local2930', '2aeefd97', True)
    branch(0x26ec2c, 'turn_timing_world2930', '43eefd97', True)
    branch(0x2620b0, 'skill_detail_entry29', '6bd0fc17')
    branch(0x1d4f5c, 'skill_level_text_entry29', '94570694', True)
    branch(0x262784, 'skill_level_text_entry29', '8a210494', True)
    branch(0x2c6228, 'skill_tip_entry52', 'f50f1df8')
    branch(0x2c6338, 'equip_tip_entry2930', 'f657bda9')
    branch(0x2c6250, 0x2c6278, '483400b0')
    branch(0x2c6284, 'skill_click_entry35', '5104fd97', True)
    for va, symbol in [(0x261f04, 'upgrade_count59'), (0x29e32c, 'reset_count59'), (0x2c5434, 'detail_count59')]:
        if data[offset(va) + 4:offset(va) + 8] != bytes.fromhex('09a148a9'):
            raise ValueError('Skill-vector ABI changed')
        branch(va, symbol, '083d40f9')

    # Settings submit directly to the frame clock; no external polling process.
    branch(0x26b95c, 'ui_option_init50', 'f44fbea9')
    branch(0x26c5d0, 'option_open_entry52', 'ffc301d1')
    # Music child windows own the settings input/draw scope until dismissed.
    # Keep the edition's callbacks, including chooser selection, intact.
    for va, link in [(0x16e44b4,True),(0x16e4508,False),
                     (0x16e4544,False),(0x16e4610,False),
                     (0x16e4970,True),(0x16e4998,False),(0x16e656c,False)]:
        before=struct.pack('<I',(0x94000000 if link else 0x14000000) |
                           (((0x2e5740-va)//4)&0x3ffffff)).hex()
        branch(va,'settings_music_visible_entry155',before,link)
    branch(0x16a7b0, 'speed_tick_entry', 'a0ca0194', True)
    branch(0x16a788, 'real_frame_seconds', '2008201e', True)
    branch(0x1e9ad68, 'animation_clock_entry', '0008211e', True)
    for va in (0x1b83c8, 0x1b89ac, 0x1e8914):
        before = struct.pack('<I', 0x94000000 | (((0x1ddc9c - va) // 4) & 0x3ffffff)).hex()
        patch(va, 0x52800060, before, 'single_speed_multiplier')

    # Real extra deployment slots, including round-trip storage and income.
    for va in (0x1b23e0, 0x1b240c):
        before = struct.pack('<I', 0x94000000 | (((0x1b2918 - va) // 4) & 0x3ffffff)).hex()
        branch(va, 'roster_quota_entry61', before, True)
    for va, symbol in [(0x204f08, 'roster_append_entry61'), (0x205b7c, 'roster_get_entry61'),
        (0x205b88, 'roster_contains_entry61'), (0x205c18, 'roster_index_entry61'),
        (0x205cac, 'roster_full_entry61'), (0x205d3c, 'roster_rebuild_entry61'),
        (0x1b2b50, 'campaign_clear_entry63'), (0x1fc76c, 'roster_ctor_entry61'),
        (0x1fd72c, 'roster_load_entry61'), (0x1fea54, 'roster_income_entry61'),
        (0x1b0cf4, 'campaign_save_entry63'), (0x1af614, 'campaign_load_entry63')]:
        # Exact upstream file is pinned above; the per-site receipt is persisted.
        branch(va, symbol, raw[offset(va):offset(va)+4].hex())
    branch(0x184be80, 'roster_modern_entry61', '09d30c91')
    # KB-4: ew6 hardcoded 0x184402c call sites → dictionary-first wrapper.
    branch(0x18452c8, 'kb4_text_entry', '59fbff97', True)
    branch(0x18452e8, 'kb4_text_entry', '51fbff97', True)

    # A separate primary-packet layer. No new effects run until Lua registers.
    branch(0x24e974, 'battle_begin_entry72', '23075614')
    branch(0x24eb34, 'battle_primary_entry72', 'e103142a')
    branch(0x24edd4, 'battle_counter_entry72', 'e103142a')
    branch(0x1e72400, 'campaign_dispatch63', 'd1370614')

    # Independent intrinsic panel: preserve the complete original scene initializer.
    branch(0x26e51c, 'active_scene_entry92', 'f30f1ef8')
    # Read-only current-unit advice, preserving every original appointment callback.
    branch(0x259324, 'recommend_scene_entry92', 'f44fbea9')
    branch(0x2c00fc, 'enterwar_bind177', 'a996fc97', True)  # R177F 参战弹窗一键关闭
    branch(0x2beb4c, 'country_scene_entry106', '603240f9')
    branch(0x2c5404, 'book_edges_entry106', '612100f0')
    branch(0x254104, 'menu_scene_entry104', 'ec0f1afc')
    branch(0x252f54, 'menu_entrance_entry145', '603240f9')
    branch(0x17586b8, 'luck_render_entry59', 'c39e6815')
    branch(0x2e6478, 'menu_layout_entry135', '080040f9')
    branch(0x169ccc, 'viewport_resize165', 'c0035fd6')
    branch(0x2e7e00, 'form_layout165', 'ff0301d1')
    branch(0x27899c, 'gui_layout165', 'ff0301d1')
    # Observe native Arrange virtual calls without leaving an extra stack
    # frame during them, retaining the engine's native unwind/call contract.
    branch(0x2e629c, 'widget_arrange_call171', '00013fd6', True)
    branch(0x2e62ec, 'widget_arrange_hidden171', '00013fd6', True)
    branch(0x2e6380, 'widget_arrange_done171', 'a81640f9')
    branch(0x155a60, 'abort_entry171', 'b03c00d0')
    branch(0x161ef0, 'abort_message_entry171', '903c0090')
    branch(0x15bdd0, 'stack_fail_entry171', '903c00f0')
    branch(0x2e58cc, 'form_input_entry165', '08504539')
    branch(0x2e5990, 'form_draw_entry165', raw[offset(0x2e5990):offset(0x2e5990)+4].hex())
    branch(0x16ed038, 'menu_constructor104', 'fd7b41a9')
    branch(0x2522a0, 'nc_classic_entry102', 'ffc305d1')
    branch(0x1767c78, 'nc_loader_entry102', 'ff8304d1')
    branch(0x1767fc8, 'nc_lookup_entry102', 'fe0f1cf8')
    branch(0x1768c1c, 'campaign_reward_difficulty144', '680640b9')
    branch(0x176b028, 'campaign_view_entry144', '5d556815')
    branch(0x2ad580, 'stage_catalog_entry173', 'ff4303d1')
    branch(0x1b3f98,'raven_story_outcome_entry137','9a480094',True)
    branch(0x293f84, 'backpack_bank_end2928', 'fd7b49a9')
    branch(0x294694, 'backpack_bank_selected2928', 'fd7b49a9')
    branch(0x1dc968c, 'backpack_bank_empty2928', '604641f9')
    branch(0x294df4, 'backpack_mount_before2928', '684a41f9')
    branch(0x295014, 'backpack_mount_end2928', 'fd7b48a9')
    branch(0x295270, 'backpack_mount_selected2928', 'fd7b45a9')
    branch(0x2949b0, 'backpack_mount_click2928', '418042b9')
    branch(0x2935cc, 'backpack_sale_open2928', '684641f9')
    branch(0x293924, 'backpack_sale_confirm2928', '604641f9')
    branch(0x2043514, 'victory_diplomacy_entry2928', 'dac20094', True)
    branch(0x1ea960, 'victory_stock_result2928', '002aff97', True)
    branch(0x2043660, 'victory_diplomatic_score2928', 'b2feff97', True)
    branch(0x1c5d5c,'raven_story_drain_entry137','f50f1df8')
    branch(0x8131310,'raven_story_turn_entry137','f70f1cf8')
    branch(0x1b4a90,'raven_routes_condition_entry139','ff0301d1')
    branch(0x2301d8,'raven_reward_entry142','abe55214')
    branch(0x16f4b40,'claims_fill176','ff4302d1')
    branch(0x16f52c0,'claims_detail176','ff0303d1')
    branch(0x16f46d0,'claims_open176','fd7bbea9')
    branch(0x16f4988,'claims_apply176','ff4302d1')
    # CArea::Load writes the city name at CArea+0x198. Keep the CArea pointer
    # in x10 across the building-presence check, shared by preview and debit.
    patch(0x170f014, 0xf940754b, '4a7540f9', 'claims_city_area: load building into x11')
    patch(0x170f018, 0xb400008b, '8a0000b4', 'claims_city_area: skip empty plot')
    # J: after a country claim, recruit tech gates whose tech is absent from the
    # player's own (start-country) tech tree fall back to the same tech level.
    for va in (0x1fb868, 0x1fb9cc, 0x2b78a4):
        before = struct.pack('<I', 0x94000000 | (((0x21ac74 - va) // 4) & 0x3ffffff)).hex()
        branch(va, 'recruit_tech_has_J', before, True)
    # J: the recruit lock label (lbl_lock) names the own tree's tech tier when the
    # same-tier fallback applies; otherwise the stock text is set unchanged.
    branch(0x2b7d3c, 'lock_text_entry_J', struct.pack('<I', 0x94000000 | (((0x2eb5b4 - 0x2b7d3c) // 4) & 0x3ffffff)).hex(), True)
    # J: CCountry load's only CCountryTech::Load call; keeps tree reads in range and
    # maps an in-progress start-country tech onto the current tree (format unchanged).
    for site,linked in ((0x7c7c218,True),(0x7c7c238,True),(0x7c7c24c,False)):
        before=struct.pack('<I',(0x94000000 if linked else 0x14000000)|(((0x21a5f4-site)//4)&0x3ffffff)).hex()
        branch(site,'tech_load_J',before,linked)
    # J5: tech-tree columns shorter than 5 cells (e.g. 976 in BattleAge 2). Every
    # stock read of a tree cell by tier index is clamped; full trees run stock code.
    def bl_word(va, dest):
        return struct.pack('<I', 0x94000000 | (((dest - va) // 4) & 0x3ffffff)).hex()
    # Optional conquest AI chooses a paid project at its normal turn boundary;
    # keep native completion, suppress only the old free scheduled AI start.
    branch(0x21ada0, 'ai_technology_entry2922', bl_word(0x21ada0, 0x21ab44), True)
    branch(0x23918c, 'ai_player_card_plan2922', bl_word(0x23918c, 0x2425f0), True)
    branch(0x203be0, 'ai_player_card_dispatch2922', bl_word(0x203be0, 0x225d54), True)
    branch(0x204ae4, 'ai_player_card_dispatch2922', struct.pack('<I', 0x14000000 | (((0x225d54-0x204ae4)//4)&0x3ffffff)).hex())
    branch(0x225d2c, 'ai_player_card_consume2922', bl_word(0x225d2c, 0x203d78), True)
    branch(0x1d02b4, 'map_art_labels_entry2922', 'ff4301d1')
    # One live-country overview badge with matching, gesture-gated hit lookup.
    branch(0xa08400, 'map_overview_draw2936', '45642415')
    branch(0x2be76c, 'map_overview_pick2936', 'faecfb97', True)
    branch(0x1ea108, 'map_overview_pick2936', '933eff97', True)
    branch(0x1742bc, 'map_art_shader_bind_entry2922', '08822915')
    branch(0x17438c, 'map_art_shader_index_entry2922', 'ee812915')
    branch(0x4bd4b78, 'map_art_layer_entry2922', 'e60313aa')
    branch(0x1e9c6a8, 'map_art_surface_draw2922', '3fe1b494', True)
    branch(0x1e182c, 'sea_atlas_entry2926', 'e8630191', True)
    branch(0x1e9ac24, 'sea_wave_entry2926', '2161082a', True)
    # 2.9.23 map LOD: preserve original queue pruning, cull far-zoom FX only.
    branch(0x5800754, 'map_art_fx_zoom_entry2923', 'a81640f9')
    for va, dest, symbol in [(0x1fd094, 0x21a43c, 'tech_save_J'),
                             (0x28e7a8, 0x21a7bc, 'tech_status_J'), (0x28ebf8, 0x21a7bc, 'tech_status_J'),
                             (0x28ec14, 0x21a7bc, 'tech_status_J'), (0x28ec2c, 0x21a7bc, 'tech_status_J'),
                             (0x28ec48, 0x21a7bc, 'tech_status_J'),
                             (0x203818, 0x21aa04, 'tech_can_J'), (0x204a50, 0x21aa04, 'tech_can_J'),
                             (0x21ab5c, 0x21aa04, 'tech_can_J'), (0x28e604, 0x21aa04, 'tech_can_J'),
                             (0x28f3cc, 0x21aa04, 'tech_can_J'),
                             (0x28ed90, 0x28eef4, 'tech_cell_render_J'), (0x28edc0, 0x28eef4, 'tech_cell_render_J')]:
        branch(va, symbol, bl_word(va, dest), True)
    for va, before, symbol in [(0x28e834, '297975f8', 'tree_s4_J'), (0x28ec78, '08d969f8', 'tree_s5_J'),
                               (0x28ed8c, '02697af8', 'tree_s6a_J'), (0x28edbc, '02697af8', 'tree_s6b_J'),
                               (0x2ba084, '287968f8', 'tree_s7_J')]:
        branch(va, symbol, before, True)
    for va, before in [(0x28e830, '290140f9'), (0x28ec74, '080140f9'), (0x28ed88, '080140f9'),
                       (0x28edb8, '080d40f9'), (0x2ba080, '290140f9')]:
        patch(va, 0xd503201f, before, 'J5: column base is loaded by the clamped cell stub')
    branch(0xa02400,'collection_status176','fd7bb2a9')
    branch(0x9f43d4,'collection_progress_format176','fddae597',True)
    branch(0xa00038,'collection_close_bind176','da96df97',True)
    branch(0x2ac22c,'reward_tooltip176','ff8301d1')
    branch(0x2ab890,'reward_open157','ffc302d1')
    branch(0x6300930,'map_head_entry157','ff0303d1')
    branch(0x2ae114,'stage_preview_entry148',raw[offset(0x2ae114):offset(0x2ae114)+4].hex(),True)
    branch(0x235a94,'stage_first_gear148',raw[offset(0x235a94):offset(0x235a94)+4].hex())
    branch(0x17a20b8, 'raven_first_chapter105', 'e00315aa')
    # r95: Android back closes an open Crownless overlay before the scene's OnBack.
    branch(0x1dee20, 'crownless_back_entry95', '880240f9')

    # Only normal world-scheduler calls advance per-country saved turns.
    for va, original, symbol in [(0x1b4150, 0x81311dc, 'turns_begin_entry92'),
        (0x1a0988, 0x204714, 'turns_end_entry92'),
        (0x1b3fec, 0x204714, 'turns_end_entry92')]:
        before = struct.pack('<I', 0x94000000 | (((original - va) // 4) & 0x3ffffff)).hex()
        branch(va, symbol, before, True)

    # Upstream normal-country iteration skips withdrawn / eliminated owners
    # through these two current-version cleanup calls. Bonus actions never
    # enter them. Observe after the original cleanup; preserve all registers.
    for va in (0x177480c,0x177490c):
        original=0x1774000
        before=struct.pack('<I',0x94000000|(((original-va)//4)&0x3ffffff)).hex()
        branch(va,'harbor_skipped_entry136',before,True)

    # Observe actual diplomatic publication and turn evolution, not preview
    # snapshots. The latter hook checks the state pointer against live data.
    va,original=0x200cdcc,0x200e85c
    before=struct.pack('<I',0x94000000|(((original-va)//4)&0x3ffffff)).hex()
    branch(va,'harbor_diplomacy_publish136',before,True)
    branch(0x2031470,'harbor_diplomacy_turn136','012000b9')
    # Preserve the stock urgent messages and add consenting ally letters at the real inbox opener.
    branch(0x205b634, "ai_treaty_inbox2925", "92effe97", True)
    branch(0x203a7cc,'harbor_diplomacy_apply136','e80300aa')
    branch(0x20243d0, 'rep_confirm_invitation', 'e1060094', True)
    branch(0x20262d0, 'rep_record_invitation', '85170094', True)
    branch(0x203c924, 'rep_update_ai_relations', 'eb630094', True)
    branch(0x20567f0, 'rep_record_ai_relation', '8356ff97', True)
    branch(0x203b950, 'rep_world_selection', 'dfc1ad14')
    branch(0x203bf88, 'rep_reload_legacy_entry', 'd6fcff97', True)
    branch(0x203a108, 'rep_quote2934', '08008012')
    branch(0x20311d4, 'rep_advance2934', '800100b4')
    branch(0x2054584, 'rep_country_diplomacy2934', '3eeeff97', True)
    branch(0x2020874, 'rep_metrics_advance2934', '58420094', True)
    branch(0x240f34, 'ai_development_candidate2934_entry', 'f200ff97', True)
    patch(0x2020860, 0xd503201f, '62010034', 'rep_run_round_with_unknown_metrics2934')
    patch(0x2020870, 0xd503201f, '22008052', 'rep_preserve_actual_metrics_flag2934')
    branch(0x203bfc4,'harbor_diplomacy_rebuild136','ffc305d1')
    branch(0x20148f8,'harbor_diplomacy_sync136','fd7bbaa9')
    branch(0x203d87c,'harbor_diplomacy_extend136','e80f19fc')
    # World country objects use instance IDs; diplomacy stores one record per
    # CountrySettings.Id. A scenario may deploy multiple corps of that country.
    branch(0x26d280, 'diplomacy_muster_offer2925', 'f629fd97', True)
    branch(0x2c05dc, 'diplomacy_muster_press2925', 'b71a7614')
    branch(0x28e318, 'diplomacy_muster_accept2925', '882240b9')
    branch(0x1f2d74, 'diplomacy_facility_move2925', '21030054')
    branch(0x1cea10, 'diplomacy_facility_button2925', '889240f9')
    branch(0x26e8c8, 'diplomacy_facility_apply2925', '400200b4')
    branch(0x201b64, 'diplomacy_facility_order_gate2925', '089040f9')
    branch(0x26f344, 'diplomacy_facility_confirm2925', '600100b4')
    branch(0x203d970, 'diplomacy_roster_duplicate2925', 'c0030054')
    patch(0x203c100, 0xd503201f, 'c9040035', 'diplomacy: evaluate every corps of an existing polity')
    branch(0x203c134, 'diplomacy_combine_liveness2925', '086b3b38')
    branch(0x200765c, 'diplomacy_recipient2925', 'cdffff17')
    va,original=0x203bf80,0x203c1b0
    before=struct.pack('<I',0x94000000|(((original-va)//4)&0x3ffffff)).hex()
    branch(va,'harbor_diplomacy_restore136',before,True)
    branch(0x1dc6f28,'harbor_army_init136','010400f9')

    # Existing paid progression and original inventory checks remain in charge.
    branch(0x19c81c, 'rank_limit_entry59', '45270714')
    if json.loads((OUT/'profile92.json').read_text()).get('progression104Enabled',False):
        before=struct.pack('<I',0x14000000|(((0x366564-0x19c9c0)//4)&0x3ffffff)).hex()
        branch(0x19c9c0,'progression_limit104',before)
    branch(0x208050, 'rank_can_entry59', '086440f9')
    branch(0x2081dc, 'rank_upgrade_entry59', 'ff8301d1')
    branch(0x2ea954, 'crownless_rank_image_entry92', '2b6f6b14')
    # Rank and title cards use a density-1 offscreen layout. Keep their
    # cameras in that same coordinate space at every screen density.
    branch(0x260748, 'upgrade_projection_entry2922', 'bd40fc97', True)
    branch(0x25f454, 'upgrade_projection_entry2922', '7a45fc97', True)
    # Rank and nobility use design-space cell/scroll distances. Refresh
    # the stock carousel's logical center and fitted sprite density each
    # frame instead of reusing the dimensions of its first viewport.
    branch(0x2615b0, 'rank_carousel2925', '683700d0')
    branch(0x25fce0, 'title_carousel2925', '08110036')
    # r101 F-05: clamp rank / nobility Lv at the single General initializer.
    branch(0x206b4c, 'init_clamp_entry101', 'ff4301d1')

    # Preserve an explicitly bound General identity through original protobuf
    # records. This does not allocate identities or enable further mechanics.
    branch(0x2067ac, 'identity_ctor_entry92', 'f85fbca9')
    branch(0x206b08, 'identity_dtor_entry92', '0cc7f815')
    branch(0x1c8a40, 'identity_save_entry92', 'e80740f9')
    branch(0x1c7f24, 'identity_load_entry92', 'fb1740f9')
    branch(0x1f4a48, 'identity_army_ctor_entry92', 'ee435714')
    branch(0x1f4a94, 'identity_army_dtor_entry92', '5b445714')
    before = struct.pack('<I', 0x94000000 | (((0x1f1114 - 0x2031d4) // 4) & 0x3ffffff)).hex()
    branch(0x2031d4, 'entities_recruit_entry92', before, True)
    before = struct.pack('<I', 0x94000000 | (((0x1f1114 - 0x56801c0) // 4) & 0x3ffffff)).hex()
    branch(0x56801c0, 'entities_summon_entry92', before, True)
    branch(0x233310, 'entities_script_birth_entry92', '206f40f9')
    for va in (0x20327c,0x2331c8,0x28b680):
        before=struct.pack('<I',0x94000000|(((0x1f61b4-va)//4)&0x3ffffff)).hex()
        branch(va,'harbor_general_entry136',before,True)
    at = symbols['entities_script_birth_resume92']
    word = struct.unpack_from('<I',blob,at-CODE)[0]
    displacement = (word & 0x3ffffff)*4
    if displacement & 0x8000000: displacement -= 0x10000000
    assert word & 0xfc000000 == 0x14000000 and at+displacement == 0x233314
    # References become durable only after both original HQ files finish
    # their original open/write/close paths. Preserve upstream I/O observers.
    for va, original, symbol in [
        (0x17f964, 0x17e998, 'identity_hq_primary_entry92'),
        (0x17f990, 0x17e998, 'identity_hq_backup_entry92'),
        (0x2076a4c, 0x207646c, 'identity_hq_io_entry92'),
        (0x2076b74, 0x207646c, 'identity_hq_io_entry92'),
        (0x2076c98, 0x207646c, 'identity_hq_io_entry92')]:
        before = struct.pack('<I', 0x94000000 | (((original - va) // 4) & 0x3ffffff)).hex()
        branch(va, symbol, before, True)
    branch(0x17f9c4, 'identity_hq_end_entry92', '881640f9')
    branch(0x17ed80, 'save150_read_size', '4801c0d2')
    branch(0x17edd8, 'save150_read_header', '880240b9')
    branch(0x17efc0, 'save150_write_header', '000000fd')

    # Original reset effects still execute. Current saved action costs are
    # reapplied before the next original instruction; no queue is rewritten.
    action_abi = json.loads((OUT/'abi_actions92.json').read_text())
    assert action_abi['sourceSHA256'] == SOURCE_SHA
    for row in action_abi['sites']:
        va, resume = int(row['va'],16), int(row['resume'],16)
        branch(va, 'actions_guard_'+row['name'], row['before'])
        at = symbols['actions_resume_'+row['name']]
        word = struct.unpack_from('<I',blob,at-CODE)[0]
        displacement = (word & 0x3ffffff)*4
        if displacement & 0x8000000: displacement -= 0x10000000
        assert word & 0xfc000000 == 0x14000000 and at+displacement == resume, row

    # 需求H 晋升方案 B：0x225b24 cbnz w24,0x225d18（原版晋升效果之后、动画之前）。  # R195
    branch(0x225b24, 'policy_entry_promotion195', 'b80f0035')  # R195
    # Mod5: chain in front of the occupation event trigger 0x1c5a0c.
    va, original = 0x1f17f4, 0x1c5a0c
    before = struct.pack('<I', 0x94000000 | (((original - va) // 4) & 0x3ffffff)).hex()
    branch(va, 'faction_ops_capture_entry291305', before, True)
    # Shared faction mechanisms: original pricing/creation/market paths remain
    # in the chain. Natural capture is distinct from the old event-only hook.
    branch(0x1f175c, 'faction_natural_capture_entry2913', '73dee995', True)
    branch(0x1fc56c, 'faction_quote_entry2913', '655b6814')
    branch(0x7c468b0, 'faction_buy_entry2913', 'f90f1bf8')
    branch(0x28ba2c, 'faction_trade_init_entry2913', '08000094', True)
    branch(0x28c358, 'faction_trade_add_entry2913', 'ff0301d1')
    branch(0x28c534, 'faction_trade_sub_entry2913', 'ff0301d1')
    branch(0x28c748, 'faction_trade_commit_entry2913', 'f30f1ef8')
    # 2.9.13 cand6 undo178：原版一步撤回（Map+0x118..+0x144）加 Crownless 快照守卫。
    branch(0x1bc5a8, 'undo_begin_entry178', 'f70f1cf8')        # Map::BeginUndo 首条
    branch(0x1bc758, 'undo_dst_entry178', '013401b9')          # Map::SetUndoDst 首条
    branch(0x1bc760, 'undo_run_entry178', 'f657bda9')          # Map::Undo 首条（守卫接管）
    branch(0x1e8bdc, 'undo_select_entry178', 'c04eff97', True) # 选中变化时清撤回
    branch(0x1e9b38, 'undo_select_entry178', 'e94aff97', True) # 取消选中时清撤回

    history_abi = json.loads((OUT/'abi_history92.json').read_text())
    assert history_abi['sourceSHA256'] == SOURCE_SHA
    for row in history_abi['sites']:
        va, resume = int(row['va'],16), int(row['resume'],16)
        branch(va, 'history_entry_'+row['name'], row['before'])
        at = symbols['history_resume_'+row['name']]
        word = struct.unpack_from('<I',blob,at-CODE)[0]
        displacement = (word & 0x3ffffff)*4
        if displacement & 0x8000000: displacement -= 0x10000000
        assert word & 0xfc000000 == 0x14000000 and at+displacement == resume, row

    area_abi = json.loads((OUT/'abi_area104.json').read_text())
    assert area_abi['sourceSHA256'] == SOURCE_SHA
    for row in area_abi['sites']:
        va, resume = int(row['va'],16), int(row['resume'],16)
        branch(va, 'area_entry_'+row['name'], row['before'])
        at = symbols['area_resume_'+row['name']]
        word = struct.unpack_from('<I',blob,at-CODE)[0]
        displacement = (word & 0x3ffffff)*4
        if displacement & 0x8000000: displacement -= 0x10000000
        assert word & 0xfc000000 == 0x14000000 and at+displacement == resume, row

    # Shared names are resolved by source row and configuration identity at
    life_abi = json.loads((OUT/'abi_life92.json').read_text())
    assert life_abi['sourceSHA256'] == SOURCE_SHA
    for row in life_abi['sites']:
        va, resume = int(row['va'],16), int(row['resume'],16)
        branch(va, 'life_entry_'+row['name'], row['before'])
        at = symbols['life_resume_'+row['name']]
        word = struct.unpack_from('<I',blob,at-CODE)[0]
        displacement = (word & 0x3ffffff)*4
        if displacement & 0x8000000: displacement -= 0x10000000
        assert word & 0xfc000000 == 0x14000000 and at+displacement == resume, row

    # Shared names are resolved by source row and configuration identity at
    # the UI boundary. No GeneralSettings field, ownership or save is changed.
    branch(0x2eb5b4, 'crownless_set_text92', '4b43f515')
    branch(0x2eb068, 'officer_label_destroy2927', 'f44fbea9')
    branch(0x2e21d4, 'drawer_stock_click2925', 'e1230091')
    # r98: exclusive skills (recruit grant, save filter/positions, signature
    # icons) and gold names. People tables: native/skills98_tables.h.
    branch(0x1c9394, 'skills_recruit_entry98', '600240f9')
    # Scenario generals resolve their five ordinary grades before mounting
    # current signatures. The compact save keeps those ordinary five slots,
    # even when the live ribbon puts signatures first. Preserve author wrappers.
    for site in (0x1f624c, 0x1f8284):
        before = struct.pack('<I', 0x94000000 | (((0x1959ec-site)//4)&0x3ffffff)).hex()
        branch(site, 'skills_army_refresh2923', before, True)
    for site in (0x1f7df4, 0x1f7e08, 0x1f7e1c, 0x1f7e30, 0x1f7e44):
        before = struct.pack('<I', 0x94000000 | (((0x2072d0-site)//4)&0x3ffffff)).hex()
        branch(site, 'skills_world_grade_entry2923', before, True)
    # HQ protobuf records must admit the same eight slots as the live
    # General vector. Retain capacity, pointer, equipment and ID checks.
    patch(0x7220094, 0x7100211f, '1f150071',
          'hq2930: accept supported eight-skill HQ records without changing saves')
    # Expanded live skill slots use the original reset transaction, including
    # its vector bounds, fixed-skill checks, material cost and reset limit.
    patch(0x1b41688, 0x71001c3f, '3f100071',
          'skills2917: permit all eight live slots; stock transaction retains bounds, CanReset and cost checks')
    branch(0xdc1c14, 'scenario_troop_button2925', '7f070071')
    branch(0xae8000, 'skin_wearable_entry2925', '00480014')
    branch(0x22a8d4, 'sengoku_shop_decode2926', '280040b9')
    branch(0x22a578, 'sengoku_shop_buy2926', '28e28452')
    branch(0x206f0c, 'sengoku_equip_owner2926', '23714815')
    branch(0xaeb100, 'wardrobe_refresh_guard2926', '88f6fff0')
    branch(0xda1020, 'gold_stock_offer2928', '5cfeff97', link=True)
    branch(0xad30c4, 'wardrobe_open_entry2926', '672dda97', link=True)
    branch(0x207d94, 'skill_reset_check2925', 'e00313aa')
    branch(0x207e08, 'skill_reset_store2925', '68264ba9')
    for va, name, before in (
        (0x1bd17b4,'skin_save_entry106','ffc301d1'),
        (0x1bd17dc,'skin_save_bounds106','682a4ba9'),
        (0x1bd19cc,'skin_save_begin106','685a40f9'),
        (0x1bd16c8,'skin_choices_entry106','f60313aa'),
        (0x1bd1654,'skin_empty_entry106','685a40f9'),
        (0x1bd172c,'skin_commit_entry106','7b3e00f9'),
    ):
        branch(va,name,before)
    branch(0x1d4f3c, 'skills_icon_list98', '82495494', True)
    branch(0x2b6b68, 'skills_icon_detail98', '7bcf0094', True)
    branch(0x2eb864, 'gold_set_text_entry98', '010300b4')
    branch(0x2eba34, 'gold_colour_entry98', '08e040f9')
    branch(0x2eba58, 'gold_colour_ptr_entry98', 'f44fbea9')
    for va, symbol, before in [
        (0xaf509c, 'crownless_bio_scene92', 'cbd7e197'),
        (0x279028, 'crownless_bio_config20_92', 'e8c70394'),
        (0x657178, 'crownless_bio_config21_92', '944ff497'),
        (0x2c681c, 'crownless_bio_scene92', 'eb910294'),
    ]:
        branch(va, symbol, before, True)

    # Gameplay JSON consumers retain their own choice of file and locale. The
    # two XML readers first invoke their original reader, then append new IDs.
    readers108 = {
        'raven_parse_buff108': [0x1879a0], 'raven_parse_equipment108': [0x189864],
        'raven_parse_skill108': [0x18cb44], 'raven_parse_general108': [0x18d224,0x1ef2294],
        'raven_parse_stage108': [0x18ef64], 'raven_parse_campaign108': [0x18fa98,0x1767d70],
        'raven_parse_achievement108': [0x194164,0x1768468], 'raven_parse_majors108': [0x17671e0],
        'raven_parse_named108': [0x6f00f38,0x18540ac], 'raven_parse_cover108': [0x176c9d8],
        'raven_maps108': [0x1839a4], 'raven_dialogues108': [0x185ec4],
        'raven_parse_portrait108': [0x1e9c024],
        'raven_parse_military114': [0x18b8d0], 'raven_parse_nobility114': [0x18c0a0],
    }
    for symbol, sites in readers108.items():
        original = 0x366618 if symbol in ('raven_maps108','raven_dialogues108') else 0x3c2680
        for site in sites:
            before = struct.pack('<I',0x94000000 | (((original-site)//4)&0x3ffffff)).hex()
            branch(site,symbol,before,True)

    # Language selection changes and game startup load the dictionary separately.
    for site in (0x1ec4d4,0x1ec7f4,0x1ec8c4):
        before=struct.pack('<I',0x94000000 | (((0x3d5374-site)//4)&0x3ffffff)).hex()
        branch(site,'raven_load_language109',before,True)
    site=0x3dc324
    original_manager=struct.pack('<I',0x94000000 | (((0x16d2bc-site)//4)&0x3ffffff)).hex()
    branch(site,'raven_begin_atlases109',original_manager,True)

    from growth_patch2937 import apply_growth2937
    apply_growth2937(patch,branch,symbols,0xbce0000)

    if any(int(item['va'],16)==0x1df654 for item in patches):
        raise ValueError(('Reviewed component overlaps an already patched site',0x1df654))
    branch(0x1df654, 'rep_scene_open124', '2486c215', False)
    if any(int(item['va'],16)==0x203ddf0 for item in patches):
        raise ValueError(('Reviewed component overlaps an already patched site',0x203ddf0))
    branch(0x203ddf0, 'rep_owned_mode124', '3f0b7015', False)
    if any(int(item['va'],16)==0x26edd4 for item in patches):
        raise ValueError(('Reviewed component overlaps an already patched site',0x26edd4))
    branch(0x26edd4, 'rep_map_entry124', 'a0eb7714', False)
    if any(int(item['va'],16)==0x1af4e4 for item in patches):
        raise ValueError(('Reviewed component overlaps an already patched site',0x1af4e4))
    branch(0x1af4e4, 'save_file_footer_entry124', '146c7614', False)

    table = bytearray(raw[phoff:phoff + phsize * phnum])
    primary_file = ((len(data) + 0xffff) & ~0xffff) + (primary_start & 0xffff)
    file_at = primary_file + len(presentation_blob)
    # PT_PHDR is rewritten after the independent table offset is known.
    state = bytearray(UI - STATE + 64)
    struct.pack_into('<64I', state, 0, 0x32534c4a, 5, 100, 0, 100, 0, *([0] * 58))
    struct.pack_into('<20I', state, SEARCH - STATE, 0x3834534a, 1, *([0] * 18))
    struct.pack_into('<16I', state, UI - STATE, 0x3035494a, 1, *([0] * 14))
    extra_at = ((file_at + len(blob) + 0xffff) & ~0xffff) + (extra_start & 0xffff)
    # The extended country segment begins after the upstream 0x6800000
    # segment's complete 16 KiB page. Its file offset obeys the same alignment.
    combined_at = (extra_at + len(extra_blob) + 0x3fff) & ~0x3fff
    faction_at = (combined_at + len(combined_blob) + 0x3fff) & ~0x3fff
    repair_at = (faction_at + len(faction_blob) + 0x3fff) & ~0x3fff
    rw_at = (repair_at + len(repair_blob) + 0xffff) & ~0xffff
    table += struct.pack('<IIQQQQQQ', 1, 5, primary_file, primary_start, primary_start, len(presentation_blob)+len(blob), len(presentation_blob)+len(blob), 0x10000)
    table += struct.pack('<IIQQQQQQ', 1, 5, extra_at, extra_start, extra_start, len(extra_blob), len(extra_blob), 0x10000)
    table += struct.pack('<IIQQQQQQ', 1, 5, combined_at, COMBINED2930, COMBINED2930, len(combined_blob), len(combined_blob), 0x4000)
    table += struct.pack('<IIQQQQQQ', 1, 5, faction_at, EXTRA2913, EXTRA2913, len(faction_blob), len(faction_blob), 0x4000)
    table += struct.pack('<IIQQQQQQ', 1, 5, repair_at, REPAIR2936, REPAIR2936, len(repair_blob), len(repair_blob), 0x4000)
    table += struct.pack('<IIQQQQQQ', 1, 6, rw_at, STATE, STATE, len(state), END - STATE, 0x10000)
    phdr_at=(rw_at+len(state)+0x3fff)&~0x3fff
    table_bytes=(phnum+7)*56
    table+=struct.pack('<IIQQQQQQ',1,4,phdr_at,PHDR_VA,PHDR_VA,table_bytes,table_bytes,0x4000)
    for i in range(phnum):
        if struct.unpack_from('<I',table,i*56)[0]==6:
            struct.pack_into('<QQQQQ',table,i*56+8,phdr_at,PHDR_VA,PHDR_VA,table_bytes,table_bytes)
    assert len(table)==table_bytes
    data += bytes(primary_file - len(data)) + presentation_blob + blob
    data += bytes(extra_at - len(data)) + extra_blob
    data += bytes(combined_at - len(data)) + combined_blob
    data += bytes(faction_at - len(data)) + faction_blob
    data += bytes(repair_at - len(data)) + repair_blob
    data += bytes(rw_at - len(data)) + state
    data+=bytes(phdr_at-len(data))+table
    struct.pack_into('<Q', data, 32, phdr_at)
    struct.pack_into('<H', data, 56, phnum + 7)
    loader = validate_loader(data)
    destination = destination_dir / 'libeuropean-war-6w.so'
    if b'crownless/overhaul/root/text-en.bin' not in data:
        raise ValueError('titles114 English overhaul catalog path missing from the native image')
    # KB 王国会战改名（KB-2）：写死模式名必须已经替换；旧字面量一个都不能留。
    # 热修（hotfix1，2.9.12 合入文案时必须保留）：主菜单右侧按钮「王 国 会 战」「多 人 对 战」半角空格字距，与「编　年　史」等协调。旧 CSV / 无空格写法不得覆盖 menu104.c 这两条。
    for needle in ('王 国 会 战'.encode()+b'\0', '多 人 对 战'.encode()+b'\0'):
        if needle not in data:
            raise ValueError('Menu spacing: expected native string missing: %r' % needle)
    if '多人对战'.encode()+b'\0' in data:
        raise ValueError('Menu spacing: unspaced 多人对战 still present')
    for needle in ('Kingdoms at War'.encode()+b'\0', '王国会战'.encode()+b'\0', b'main_conquest\0'):
        if needle not in data:
            raise ValueError('KB rename: expected native string missing: %r' % needle)
    for needle in (b'\0Conquest\0', b'\0'+'征\u3000服'.encode()+b'\0', '时代征服'.encode()+b'\0',
                   '国家宣称是在征服战局中'.encode(), '在征服/自由模式中'.encode()):
        if needle in data:
            raise ValueError('KB rename: old native string still present: %r' % needle)
    destination.write_bytes(data)
    report = {'brand': 'Crownless', 'sourceSHA256': source_hash, 'sourceProgramHeaders':header_count,
              'retainedUpstreamInstructionOffsets':list(map(hex,sorted(changed_instructions))),
              'sha256': hashlib.sha256(data).hexdigest(), 'bytes': len(data),
              'patches': patches, 'symbols': symbols, 'codeVA': CODE, 'stateVA': STATE,
              'extraCodeVA147': EXTRA147, 'extraCodeBytes147': len(original_extra147),
              'catalogueCodeBase2928': extra_start, 'catalogueCodeAndConstantsBytes2928': catalogue_bytes2928,
              'presentationCodeBase2928': primary_start, 'presentationBytes2928': presentation_bytes,
              'extraCodeVA2913': EXTRA2913, 'extraCodeBytes2913': len(faction_blob),
              'repairCodeVA2936': REPAIR2936, 'repairCodeBytes2936': len(repair_blob),
              'separatelyCompiledRepairModules2936': list(placed_objects),
              'combinedCodeBase2930': COMBINED2930, 'combinedCodeAndConstantsBytes2930': len(combined_blob),
              'staticRelocationGateA': relocation_gate_a, 'staticRelocationGateB': relocation_gate_b,
              'originalLoadSegmentsPreserved': True, 'relocatedPHDR': True,
              'loaderChecks': loader, 'inlineSpeedLabels': labels,
              'branchRelays': {hex(dest):hex(stub) for dest,stub in veneers.items()},
              'upstreamAllocationCollisionChecked': True,
              'legacyAutomaticRefit': False, 'nativeCrashHandlerAdded': False,
              'newRulesRegistered': False, 'androidGameRun': False}
    (destination_dir / 'native_build92.json').write_text(json.dumps(report, indent=2) + '\n')
    print('Built Crownless native module:', len(patches), 'checked sites; no Android execution claimed.')


if __name__ == '__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--engine',type=Path,default=SOURCE)
    cli.add_argument('--out-dir',type=Path,default=OUT)
    cli.add_argument('--linked-out',type=Path)
    options=cli.parse_args()
    build(options.engine,options.out_dir,options.linked_out)
