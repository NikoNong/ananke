#!/usr/bin/env python3
"""AG05 N3.1–N3.9 & N5.3: 原生指令反汇编、命令总线枚举、7 位对白核查与可执行代码洞零占用证明生成脚本。

全部只读读取 12.9 原版基线：
- vendor/engine_baseline_12.9/so/libeuropean-war-6w.so (md5=4e44472909398fe43dc3e78858adcd5a)
- vendor/engine_baseline_12.9/so/libgreenbox.so        (md5=a4d433f6c08235c8616e95a50129ce55)
- vendor/stock/ttzl12.9_stock.apk                      (sha256=77310eaf1ad0aa94ada14bbf73760936c783b7577569b03ab73304e68b1dc7c6)
输出包内可引用证据文件：reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt
"""
from __future__ import annotations

import hashlib
import re
import struct
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from zipfile import ZipFile

from capstone import Cs, CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va


def load_elf(path: Path):
    data = path.read_bytes()
    with path.open("rb") as f:
        elf = ELFFile(f)
        segs = [
            (i, s["p_vaddr"], s["p_memsz"], s["p_offset"], s["p_filesz"], s["p_flags"])
            for i, s in enumerate(elf.iter_segments())
            if s["p_type"] == "PT_LOAD"
        ]
        secs = [
            (i, s.name, s["sh_addr"], s["sh_size"], s["sh_offset"])
            for i, s in enumerate(elf.iter_sections())
        ]
    return data, segs, secs


def va_to_foff(segs, va: int):
    for idx, vaddr, memsz, foff, filesz, flags in segs:
        if vaddr <= va < vaddr + filesz:
            return foff + (va - vaddr), idx, flags
    return None, None, None


def main() -> int:
    ew_path = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
    gb_path = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"
    apk_path = ROOT / "vendor/stock/ttzl12.9_stock.apk"
    lua_path = ROOT / "vendor/engine_baseline_12.9/assets/lua/gs_greenbox.lua"

    ew_data, ew_segs, ew_secs = load_elf(ew_path)
    gb_data, gb_segs, _ = load_elf(gb_path)
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

    out: list[str] = [
        "=== AG05 N3.1-N3.9 & N5.3: NATIVE ARM64 DISASSEMBLY, COMMAND BUS & CODE CAVE PROOF ===",
        f"libeuropean-war-6w.so: size={len(ew_data)} B, md5={hashlib.md5(ew_data).hexdigest()}, sha256={hashlib.sha256(ew_data).hexdigest()}",
        f"libgreenbox.so       : size={len(gb_data)} B, md5={hashlib.md5(gb_data).hexdigest()}, sha256={hashlib.sha256(gb_data).hexdigest()}",
        f"ttzl12.9_stock.apk   : size={apk_path.stat().st_size} B, sha256={hashlib.sha256(apk_path.read_bytes()).hexdigest()}",
        "",
    ]

    def dump_block(tag: str, data: bytes, segs, start_va: int, end_va: int):
        foff, idx, flags = va_to_foff(segs, start_va)
        assert foff is not None, f"Unmapped VA 0x{start_va:x}"
        out.append(f"=== {tag} [PT_LOAD#{idx} flags=0x{flags:x}, VA 0x{start_va:08x}..0x{end_va:08x}, file_off=0x{foff:08x}] ===")
        for ins in md.disasm(data[foff : foff + (end_va - start_va)], start_va):
            ioff = foff + (ins.address - start_va)
            out.append(f"  0x{ins.address:08x} (foff 0x{ioff:08x}): {ins.bytes.hex():8s}  {ins.mnemonic:7s}  {ins.op_str}")
        out.append("")

    # --- SECTION 1: N3.1 Lua_ChargeArmyGeneral 8-Magic Chain & Dispatchers ---
    lua_text = lua_path.read_text(encoding="utf-8", errors="replace")
    magics_in_lua = sorted(set(re.findall(r"0x[0-9a-fA-F]{8}", lua_text)))
    neg_magic_hits = len(re.findall(r"-2147456705", lua_text))
    out.append("=== [N3.1-A] Script-Scanned 8-Bit/32-Bit Hex Magics in stock gs_greenbox.lua ===")
    out.append(f"  8-hex-digit literals in gs_greenbox.lua: {magics_in_lua}")
    out.append(f"  Signed decimal -2147456705 (== 0x8000699f) occurrences in gs_greenbox.lua: {neg_magic_hits}")
    out.append("")

    dump_block("[N3.1-B] gb Lua_ChargeArmyGeneral Wrapper (0x1048d4..0x1049c0)", gb_data, gb_segs, 0x1048D4, 0x1049C0)
    dump_block("[N3.1-C] ew Entry 0x1f61b4 & Magic#1 0x57454114 Check (0x81bc008..0x81bc01c & 0x81bc2f4..0x81bc370)", ew_data, ew_segs, 0x81BC008, 0x81BC01C)
    dump_block("[N3.1-C2] ew Magic#1 0x57454114 Weather/Lighting Handler (0x81bc2f4..0x81bc380)", ew_data, ew_segs, 0x81BC2F4, 0x81BC380)
    dump_block("[N3.1-D] ew Magic#2 0x45364135 Check (0x6f072a8..0x6f07300) & Op Table 0..22 (0x6f02b7c..0x6f02e30)", ew_data, ew_segs, 0x6F072A8, 0x6F07300)
    dump_block("[N3.1-D2] ew Magic#2 0x45364135 Switch 0..22 (0x6f02b7c..0x6f02e30)", ew_data, ew_segs, 0x6F02B7C, 0x6F02E30)
    dump_block("[N3.1-E] ew Magic#3 0x44525031 Diplomacy Check & Handler (0x2000000..0x2000080 & 0x200033c..0x2000368)", ew_data, ew_segs, 0x2000000, 0x2000080)
    dump_block("[N3.1-E2] ew Magic#3 0x44525031 Entry Check (0x200033c..0x2000368)", ew_data, ew_segs, 0x200033C, 0x2000368)
    dump_block("[N3.1-F] ew Magic#4 0x454e4731 Check (0x5a00480..0x5a00530) & Chain (0x5e00440..0x5e00478, 0x6100330..0x6100350, 0x6200140..0x62001e0, 0x650007c..0x65000b8, 0x68001e4..0x6800238)", ew_data, ew_segs, 0x5A00480, 0x5A00530)
    dump_block("[N3.1-F2] ew Magic#4 0x454e4731 Sub-dispatchers 64..74 (0x68001e4..0x6800238)", ew_data, ew_segs, 0x68001E4, 0x6800238)
    dump_block("[N3.1-F3] ew Magic#4 0x454e4731 Sub-dispatchers 68..71 (0x650007c..0x65000c0)", ew_data, ew_segs, 0x650007C, 0x65000C0)
    dump_block("[N3.1-F4] ew Magic#4 0x454e4731 Sub-dispatchers 65..66 & 1024+ (0x6200140..0x62001d8)", ew_data, ew_segs, 0x6200140, 0x62001D8)
    dump_block("[N3.1-G] ew Magic#5 0x45574658 Check (0x5705c80..0x5705ca8) & Handler (0x5800034..0x58001d0)", ew_data, ew_segs, 0x5705C80, 0x5705CA8)
    dump_block("[N3.1-G2] ew Magic#5 0x45574658 Op Handler (0x5800034..0x58001c0)", ew_data, ew_segs, 0x5800034, 0x58001C0)
    dump_block("[N3.1-H] ew Magic#6 0x57553231 Check & Reinforcement Spawn Handler (0x5680000..0x56800b0 & 0x56802d4..0x5680308)", ew_data, ew_segs, 0x56802D4, 0x5680308)
    dump_block("[N3.1-H2] ew Magic#6 0x57553231 Handler (0x5680000..0x56800b0)", ew_data, ew_segs, 0x5680000, 0x56800B0)
    dump_block("[N3.1-I] ew Magic#7 0x8000699f Chain (0x1e72400..0x1e72428, 0x1e921b0..0x1e92288, 0x7fe70c0..0x7fe70f0, 0x803c0d0..0x803c120, 0x7fdb000..0x7fdb028)", ew_data, ew_segs, 0x1E921B0, 0x1E92288)
    dump_block("[N3.1-I2] ew Magic#7 0x8000699f Equipment V2 Ops 186..206 (0x803c0d0..0x803c120)", ew_data, ew_segs, 0x803C0D0, 0x803C120)
    dump_block("[N3.1-J] ew Magic#8 0x8000693f Legacy v693 Skill Bridge (0x1e32568..0x1e32588 & 0x1e32000..0x1e32080)", ew_data, ew_segs, 0x1E32568, 0x1E32588)
    dump_block("[N3.1-J2] ew Magic#8 0x8000693f Handler (0x1e32000..0x1e32080)", ew_data, ew_segs, 0x1E32000, 0x1E32080)

    # --- SECTION 2: N3.2 TurnBegin / TurnEnd Replacement & Ownership Rules ---
    dump_block("[N3.2-A] ew CCountry::TurnBegin Replacement Jump (0x204370..0x204404)", ew_data, ew_segs, 0x204370, 0x204404)
    dump_block("[N3.2-B] ew CCountry::TurnEnd Replacement Jump (0x204790..0x2047c8)", ew_data, ew_segs, 0x204790, 0x2047C8)
    dump_block("[N3.2-C] ew ArriveArmy Sea Tile Ownership & Conquest Allied Zone Check (0x1f1700..0x1f1750 & 0x2047c88..0x2047cc0)", ew_data, ew_segs, 0x1F1700, 0x1F1750)
    dump_block("[N3.2-C2] ew Conquest Allied Building-Zone Ownership Preserve Check (0x2047c88..0x2047cc0)", ew_data, ew_segs, 0x2047C88, 0x2047CC0)

    # --- SECTION 3: N3.3 EW6_MovementTracked79 (0x6f17bc8) & All 4 Callers ---
    dump_block("[N3.3-A] ew EW6_MovementTracked79 Native Gate (0x6f17bc8..0x6f17c04)", ew_data, ew_segs, 0x6F17BC8, 0x6F17C04)
    dump_block("[N3.3-B1] ew Caller #1 per-step op 74 (0x62003f8..0x6200438)", ew_data, ew_segs, 0x62003F8, 0x6200438)
    dump_block("[N3.3-B2] ew Caller #2/#3 1-step op 79 & UndoMove op 78 (0x6300088..0x63000e8)", ew_data, ew_segs, 0x6300088, 0x63000E8)
    dump_block("[N3.3-B3] ew Caller #4 multi-step MoveArmy op 79 w/ [army+0x30] check (0x6400048..0x6400088)", ew_data, ew_segs, 0x6400048, 0x6400088)
    dump_block("[N3.3-C] ew TrapTracked 0x6200050 Gating op 73 / op 77 Callers (0x620021c..0x6200248 & 0x6200500..0x6200528)", ew_data, ew_segs, 0x620021C, 0x6200248)

    # --- SECTION 4: N3.4 & N3.9 Native Script Size Caps & Lua_EW6ReadModule Table ---
    dump_block("[N3.4-A] ew gs_greenbox.lua Preprocessor 4 MiB Cap (0x79c07d8..0x79c0810 & 0x79c0260..0x79c02fc)", ew_data, ew_segs, 0x79C07D8, 0x79C0810)
    dump_block("[N3.4-A2] ew gs_greenbox.lua Secondary Check & Bytecode Reject (0x79c0260..0x79c02fc)", ew_data, ew_segs, 0x79C0260, 0x79C02FC)
    dump_block("[N3.4-B] gb gs_greenbox.lua 16 MiB strnlen Cap (0xfe9dc..0xfea10)", gb_data, gb_segs, 0xFE9DC, 0xFEA10)
    dump_block("[N3.4-C] gb Lua_EW6ReadEngineRules 131,072B (0x20000) Stack Cap (0x368810..0x368868)", gb_data, gb_segs, 0x368810, 0x368868)
    dump_block("[N3.4-D] gb Lua_EW6ReadCommonRules 65,536B (0x10000) Stack Cap (0x32c810..0x32c868)", gb_data, gb_segs, 0x32C810, 0x32C868)
    dump_block("[N3.4-E] gb Lua_EW6ReadModule IDs 0..2 (0x857028..0x857098) & ew:0xaf9500 Reader (0xaf9530..0xaf9578)", gb_data, gb_segs, 0x857028, 0x857098)
    dump_block("[N3.4-E2] ew Asset Buffer Size Check b.hs (0xaf9530..0xaf9578)", ew_data, ew_segs, 0xAF9530, 0xAF9578)
    dump_block("[N3.9-A] gb Lua_EW6ReadModule IDs 3, 21..24, 31..32 (0x858000..0x858054, 0x858100..0x85811c, 0x858200..0x85822c)", gb_data, gb_segs, 0x858000, 0x858054)
    dump_block("[N3.9-A2] gb Lua_EW6ReadModule ID 24 & IDs 31..32 (0x858100..0x85811c)", gb_data, gb_segs, 0x858100, 0x85811C)
    dump_block("[N3.9-A3] gb Lua_EW6ReadModule IDs 31..32 (0x858200..0x85822c)", gb_data, gb_segs, 0x858200, 0x85822C)

    # --- SECTION 5: N3.5 7-Digit Dialogue ID Proof ---
    with ZipFile(apk_path, "r") as zf:
        guard = zf.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        stock_pub = Ed25519PublicKey.from_public_bytes(elf_va(guard, 0x13B0, 32))
        dlg_xml = decrypt_ew6grd1(zf.read("assets/config/def_dialogues.xml"), "config/def_dialogues.xml", chacha_key, stock_pub).decode("utf-8")
        st_ini = decrypt_ew6grd1(zf.read("assets/stringtable_tw.ini"), "stringtable_tw.ini", chacha_key, stock_pub).decode("utf-8", errors="replace")
    dlg_root = ET.fromstring(dlg_xml)
    dlg_ids = [int(el.attrib["id"]) for el in dlg_root.iter("dialogue") if "id" in el.attrib]
    ini_ids = [int(m.group(1)) for m in re.finditer(r"^dialogue_(\d+)=", st_ini, re.M)]
    out.append("=== [N3.5-A] Stock 12.9 def_dialogues.xml & stringtable_tw.ini Dialogue ID Range Audit ===")
    out.append(f"  def_dialogues.xml entries: {len(dlg_ids)}, min_id={min(dlg_ids)}, max_id={max(dlg_ids)} (>65535 count={sum(1 for x in dlg_ids if x > 65535)})")
    out.append(f"  stringtable_tw.ini dialogue_<id> keys: {len(ini_ids)}, min_id={min(ini_ids)}, max_id={max(ini_ids)}")
    out.append(f"  Target ANANKE 7-digit range: 2800101..2804809 (max key 'dialogue_2804809' = 16 chars + NUL = 17 B <= 32 B buffer)")
    out.append("")
    dump_block("[N3.5-B] ew def_dialogues.xml int32 Loader (0x185f50..0x1860e0)", ew_data, ew_segs, 0x185F50, 0x1860E0)
    dump_block("[N3.5-C] ew .btl 44-Byte Event Record Loader & int32 Dialogue Trigger (0x1b03a0..0x1b03d4 & 0x1c56b8..0x1c5744)", ew_data, ew_segs, 0x1B03A0, 0x1B03D4)
    dump_block("[N3.5-C2] ew Event Dialogue Trigger ldr w1, [x20, #0x24] (0x1c56b8..0x1c5744)", ew_data, ew_segs, 0x1C56B8, 0x1C5744)
    dump_block("[N3.5-D] ew 'dialogue_%d' 32-Byte Formatter Call & vsnprintf Helper (0x269be0..0x269c10 & 0x36bcd0..0x36bd84)", ew_data, ew_segs, 0x269BE0, 0x269C10)
    dump_block("[N3.5-D2] ew 0x36bcd0 Formatter (0x36bcd0..0x36bd84)", ew_data, ew_segs, 0x36BCD0, 0x36BD84)

    # --- SECTION 6: N3.6 op 20 / op 21 & CCountry::Init (+0x3e0/+0x3e8) ---
    dump_block("[N3.6-A] ew CCountry::Init Setting [country+0x3e0]=map & [country+0x3e8]=fightScene (0x1fca50..0x1fca80)", ew_data, ew_segs, 0x1FCA50, 0x1FCA80)
    dump_block("[N3.9-B] ew op 21 General-Only Skill Entitlement Reader Checking [0x709d1f0] (0x6f02854..0x6f02890)", ew_data, ew_segs, 0x6F02854, 0x6F02890)

    # --- SECTION 7: N3.8 RanTextAnim UTF-8 & 0xAABBGGRR Color Proof ---
    dump_block("[N3.8-A] gb Lua_CEntityFightAddRanTextAnim Arg Parser (0x105424..0x1055ac)", gb_data, gb_segs, 0x105424, 0x1055AC)
    dump_block("[N3.8-B] gb AddDymnaicTextAnim vs AddRanTextAnim Formatters (0x111fa4..0x1120c0)", gb_data, gb_segs, 0x111FA4, 0x1120C0)
    dump_block("[N3.8-C] ew CRanTextAnimMgr::Update / Draw / AddText (0x24fdcc..0x250020)", ew_data, ew_segs, 0x24FDCC, 0x250020)
    dump_block("[N3.8-D] ew Label Color SetColor (0x3d7de8) & SetAlpha Overwriting Byte3 (0x3d7e20..0x3d7e40)", ew_data, ew_segs, 0x3D7DE8, 0x3D7E40)

    # --- SECTION 8: N5.3 SwapArea Helpers & Executable Code Cave Proof ---
    dump_block("[N5.3-A] ew GetTerrainType (0x1f077c..0x1f07b8) & GetBuildingType (0x1f0974..0x1f09a8)", ew_data, ew_segs, 0x1F077C, 0x1F07B8)
    dump_block("[N5.3-A2] ew GetBuildingType (0x1f0974..0x1f09a8)", ew_data, ew_segs, 0x1F0974, 0x1F09A8)
    dump_block("[N5.3-B] ew GetArmyType (0x1f544c..0x1f5460) & GetMoveCost Navy/River Check (0x1f2cd4..0x1f2e60)", ew_data, ew_segs, 0x1F544C, 0x1F5460)
    dump_block("[N5.3-B2] ew GetMoveCost (0x1f2cd4..0x1f2e60)", ew_data, ew_segs, 0x1F2CD4, 0x1F2E60)

    # Code cave forensic verification per N4.1#6: VA 0x8195400..0x8196000 in PT_LOAD#309
    cave_start_va = 0x08195400
    cave_end_va = 0x08196000
    cave_full_zero_start_va = 0x08194814
    c_foff, c_seg_idx, c_flags = va_to_foff(ew_segs, cave_start_va)
    full_foff, _, _ = va_to_foff(ew_segs, cave_full_zero_start_va)
    assert c_foff is not None and full_foff is not None

    cave_slice = ew_data[c_foff : c_foff + (cave_end_va - cave_start_va)]
    full_zero_slice = ew_data[full_foff : full_foff + (cave_end_va - cave_full_zero_start_va)]
    nonzero_in_cave = sum(1 for b in cave_slice if b != 0)
    nonzero_in_full = sum(1 for b in full_zero_slice if b != 0)

    # Scan all PT_LOAD segments for any branch, ADRP, ADR, or 64-bit pointer into 0x8194814..0x8196000
    branch_xrefs = []
    adrp_xrefs = []
    ptr64_xrefs = []
    for idx, vaddr, memsz, foff, filesz, flags in ew_segs:
        # 64-bit aligned pointer scan
        for off in range(0, filesz - 7, 8):
            val = struct.unpack_from("<Q", ew_data, foff + off)[0]
            if cave_full_zero_start_va <= val < cave_end_va:
                ptr64_xrefs.append((vaddr + off, val))
        if not (flags & 1):
            continue
        for off in range(0, filesz - 3, 4):
            w = struct.unpack_from("<I", ew_data, foff + off)[0]
            pc = vaddr + off
            # Unconditional B / BL
            if (w & 0x7C000000) == 0x14000000:
                imm = w & 0x03FFFFFF
                if imm & 0x02000000:
                    imm -= 0x04000000
                tgt = pc + imm * 4
                if cave_full_zero_start_va <= tgt < cave_end_va:
                    branch_xrefs.append((pc, tgt))
            # B.cond / CBZ / CBNZ
            elif (w & 0xFF000010) == 0x54000000 or (w & 0x7E000000) == 0x34000000:
                imm = (w >> 5) & 0x7FFFF
                if imm & 0x40000:
                    imm -= 0x80000
                tgt = pc + imm * 4
                if cave_full_zero_start_va <= tgt < cave_end_va:
                    branch_xrefs.append((pc, tgt))
            # ADRP targeting page 0x8195000
            elif (w & 0x9F000000) == 0x90000000:
                immlo = (w >> 29) & 3
                immhi = (w >> 5) & 0x7FFFF
                imm = (immhi << 2) | immlo
                if imm & (1 << 20):
                    imm -= (1 << 21)
                page = (pc & ~0xFFF) + (imm << 12)
                if page == 0x08195000:
                    adrp_xrefs.append((pc, page))

    overlapping_segs = [
        idx for idx, vaddr, memsz, foff, filesz, flags in ew_segs
        if idx != c_seg_idx and not (vaddr + memsz <= cave_full_zero_start_va or vaddr >= cave_end_va)
    ]
    overlapping_secs = [
        (i, name) for i, name, sh_addr, sh_size, sh_off in ew_secs
        if sh_size > 0 and not (sh_addr + sh_size <= cave_full_zero_start_va or sh_addr >= cave_end_va)
    ]

    seg_tuple = [t for t in ew_segs if t[0] == c_seg_idx][0]
    out.append("=== [N5.3-C] Executable Code Cave N4.1#6 Five-Point Forensic Proof ===")
    out.append(f"  Host PT_LOAD index      : PT_LOAD#{c_seg_idx}")
    out.append(f"  Host PT_LOAD attributes : vaddr=0x{seg_tuple[1]:08x}, memsz=0x{seg_tuple[2]:x}, file_off=0x{seg_tuple[3]:08x}, filesz=0x{seg_tuple[4]:x}, flags=0x{seg_tuple[5]:x} (PF_R|PF_X={bool((seg_tuple[5]&5)==5)})")
    out.append(f"  Full zero-byte gap      : VA 0x{cave_full_zero_start_va:08x}..0x{cave_end_va:08x} (file_off 0x{full_foff:08x}..0x{full_foff+(cave_end_va-cave_full_zero_start_va):08x}, len={cave_end_va-cave_full_zero_start_va} B), nonzero_bytes={nonzero_in_full}")
    out.append(f"  Selected 1KB-aligned cave: VA 0x{cave_start_va:08x}..0x{cave_end_va:08x} (file_off 0x{c_foff:08x}..0x{c_foff+(cave_end_va-cave_start_va):08x}, len={cave_end_va-cave_start_va} B = {(cave_end_va-cave_start_va)//4} insns), nonzero_bytes={nonzero_in_cave}")
    out.append(f"  Preceding bytes (0x8194800..0x8194814): {ew_data[full_foff-0x14:full_foff]!r}")
    out.append(f"  Branch xrefs into cave  : {branch_xrefs} (count={len(branch_xrefs)})")
    out.append(f"  ADRP xrefs to 0x8195000 : {adrp_xrefs} (count={len(adrp_xrefs)})")
    out.append(f"  64-bit ptrs into cave   : {ptr64_xrefs} (count={len(ptr64_xrefs)})")
    out.append(f"  Overlapping PT_LOADs    : {overlapping_segs}")
    out.append(f"  Overlapping ELF Sections: {overlapping_secs}")
    out.append(f"  Branch distance from 0x817c010: +0x{cave_start_va - 0x0817C010:x} (+{(cave_start_va - 0x0817C010)/1024:.2f} KiB, within +-128 MiB ARM64 B range)")
    out.append("")
    dump_block("[N5.3-D] Next Function Boundary Immediately After Cave (0x8196000..0x8196028)", ew_data, ew_segs, 0x08196000, 0x08196028)

    out_path = ROOT / "reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt"
    out_path.write_text("\n".join(out) + "\n", encoding="utf-8")

    for i, ln in enumerate(out, 1):
        if ln.startswith("==="):
            print(f"L{i}: {ln}")
    print(f"Total lines written to {out_path.relative_to(ROOT)}: {len(out)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
