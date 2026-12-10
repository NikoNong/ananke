#!/usr/bin/env python3
"""AG10 N0.5.1: Fast vectorized ARM64 xref enumeration (verbatim tool output) and 4-tuple
disassembly proofs for alternative-path failures across N3.1, N3.2, and N11.2.
Output: `reports/ag10_evidence/N0_5_xrefs_and_alt_paths.txt`
"""
from __future__ import annotations

import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from unicorn_ew6_helper import ElfImage, format_n02_line, parse_elf_image

EW_PATH = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
GB_PATH = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"


def scan_all_xrefs(img: ElfImage, label: str, target_vas: list[int]) -> tuple[dict[int, list[str]], dict[int, list[str]]]:
    """Single-pass NumPy vectorized scan over all PT_LOAD segments for:
      - Unconditional B / BL
      - Conditional B.cond / CBZ / CBNZ
      - ADR
      - ADRP + ADD immediate pair
      - 8-byte aligned 64-bit pointer/vtable slots
    """
    code_hits: dict[int, list[str]] = {t: [] for t in target_vas}
    ptr_hits: dict[int, list[str]] = {t: [] for t in target_vas}
    tset = set(target_vas)
    tarr_u64 = np.array(sorted(target_vas), dtype=np.uint64)
    tarr_i64 = np.array(sorted(target_vas), dtype=np.int64)
    blob = img.raw

    for p_vaddr, _p_memsz, p_offset, p_filesz, p_flags in img.loads:
        n4 = min(len(blob) - p_offset, p_filesz) // 4
        if n4 <= 0:
            continue

        if p_flags & 1:
            ins = np.frombuffer(blob, dtype="<u4", count=n4, offset=p_offset).astype(np.int64)
            vas = p_vaddr + np.arange(n4, dtype=np.int64) * 4

            # 1) B / BL: top6 in (0x05, 0x25)
            top6 = (ins >> 26) & 0x3F
            m_b = (top6 == 0x05) | (top6 == 0x25)
            if np.any(m_b):
                idx = np.nonzero(m_b)[0]
                imm26 = ins[idx] & 0x03FFFFFF
                imm26 = np.where(imm26 & (1 << 25), imm26 - (1 << 26), imm26)
                dest = vas[idx] + (imm26 << 2)
                hit_mask = np.isin(dest, tarr_i64)
                for k in np.nonzero(hit_mask)[0]:
                    va = int(vas[idx[k]])
                    d = int(dest[k])
                    code_hits[d].append(f"{label} {format_n02_line(img, va)}")

            # 2) B.cond / CBZ / CBNZ
            b8 = (ins >> 24) & 0xFF
            b7 = (ins >> 24) & 0x7F
            m_c = ((b8 == 0x54) & (((ins >> 4) & 1) == 0)) | (b7 == 0x34) | (b7 == 0x35)
            if np.any(m_c):
                idx = np.nonzero(m_c)[0]
                imm19 = (ins[idx] >> 5) & 0x7FFFF
                imm19 = np.where(imm19 & (1 << 18), imm19 - (1 << 19), imm19)
                dest = vas[idx] + (imm19 << 2)
                hit_mask = np.isin(dest, tarr_i64)
                for k in np.nonzero(hit_mask)[0]:
                    va = int(vas[idx[k]])
                    d = int(dest[k])
                    code_hits[d].append(f"{label} {format_n02_line(img, va)}")

            # 3) ADR: bit31==0 and [28:24]==0x10
            m_adr = (((ins >> 31) & 1) == 0) & (((ins >> 24) & 0x1F) == 0x10)
            if np.any(m_adr):
                idx = np.nonzero(m_adr)[0]
                imm21 = (((ins[idx] >> 5) & 0x7FFFF) << 2) | ((ins[idx] >> 29) & 0x3)
                imm21 = np.where(imm21 & (1 << 20), imm21 - (1 << 21), imm21)
                dest = vas[idx] + imm21
                hit_mask = np.isin(dest, tarr_i64)
                for k in np.nonzero(hit_mask)[0]:
                    va = int(vas[idx[k]])
                    d = int(dest[k])
                    code_hits[d].append(f"{label} {format_n02_line(img, va)}")

            # 4) ADRP + ADD immediate (next insn)
            if n4 >= 2:
                m_adrp = (((ins[:-1] >> 31) & 1) == 1) & (((ins[:-1] >> 24) & 0x1F) == 0x10)
                m_add = ((ins[1:] >> 22) & 0x3FF) == 0x244
                rd_adrp = ins[:-1] & 0x1F
                rn_add = (ins[1:] >> 5) & 0x1F
                m_pair = m_adrp & m_add & (rd_adrp == rn_add)
                if np.any(m_pair):
                    idx = np.nonzero(m_pair)[0]
                    imm21 = (((ins[idx] >> 5) & 0x7FFFF) << 2) | ((ins[idx] >> 29) & 0x3)
                    imm21 = np.where(imm21 & (1 << 20), imm21 - (1 << 21), imm21)
                    page = (vas[idx] & ~0xFFF) + (imm21 << 12)
                    imm12 = (ins[idx + 1] >> 10) & 0xFFF
                    dest = page + imm12
                    hit_mask = np.isin(dest, tarr_i64)
                    for k in np.nonzero(hit_mask)[0]:
                        va = int(vas[idx[k] + 1])
                        d = int(dest[k])
                        if d in tset:
                            code_hits[d].append(f"{label} {format_n02_line(img, va)}")

        # 5) 8-byte aligned pointer / vtable slots across all PT_LOAD segments
        aligned_start = (p_offset + 7) & ~7
        avail = min(len(blob), p_offset + p_filesz) - aligned_start
        n8 = avail // 8
        if n8 > 0:
            qwords = np.frombuffer(blob, dtype="<u8", count=n8, offset=aligned_start)
            hit_idx = np.nonzero(np.isin(qwords, tarr_u64))[0]
            for i8 in hit_idx:
                foff = aligned_start + int(i8) * 8
                d = int(qwords[i8])
                va = p_vaddr + (foff - p_offset)
                ptr_hits[d].append(
                    f"[{label} ptr_slot] data_vaddr=0x{va:08x} file_off=0x{foff:08x} u64_le={blob[foff:foff+8].hex()} -> 0x{d:08x}"
                )

    for t in target_vas:
        code_hits[t].sort()
    return code_hits, ptr_hits


def dump_range(img: ElfImage, label: str, start_va: int, end_va: int) -> list[str]:
    return [f"{label} {format_n02_line(img, va)}" for va in range(start_va, end_va, 4)]


def main() -> int:
    ew = parse_elf_image("ew", EW_PATH.read_bytes(), 0)
    gb = parse_elf_image("gb", GB_PATH.read_bytes(), 0)

    ew_targets = [
        0x001F61B4, 0x081BC008, 0x01DDF0DC, 0x0817C000,
        0x00204714, 0x01E9D100, 0x01E9D108, 0x01E9D25C, 0x001F40B8,
        0x016E4000, 0x00242B68, 0x00160400, 0x0015AE20, 0x00254104, 0x002543E0,
        0x01E9DC78, 0x01E9DF58, 0x01E9D404,
        0x001B9570, 0x001E2A8C, 0x001E2D8C, 0x003CFE68, 0x003CFF2C, 0x003D002C,
    ]
    gb_targets = [0x00847000, 0x001007AC]

    ew_code, ew_ptr = scan_all_xrefs(ew, "ew", ew_targets)
    gb_code, gb_ptr = scan_all_xrefs(gb, "gb", gb_targets)

    targets = [
        ("N3.1-XREF-1: ew CUnitArmy::ChargeArmyGeneral (0x001f61b4)", ew, "ew", 0x001F61B4, ew_code, ew_ptr),
        ("N3.1-XREF-2: ew ChargeArmyGeneral Magic Bus Entry (0x081bc008)", ew, "ew", 0x081BC008, ew_code, ew_ptr),
        ("N3.1-XREF-3: ew SwapArea Mode 0/1 Entry (0x01ddf0dc)", ew, "ew", 0x01DDF0DC, ew_code, ew_ptr),
        ("N3.1-XREF-4: ew SwapArea Mode 2/3 Entry (0x0817c000)", ew, "ew", 0x0817C000, ew_code, ew_ptr),
        ("N3.1-XREF-5: gb Lua_EW6SwapArea Native Bridge (0x00847000)", gb, "gb", 0x00847000, gb_code, gb_ptr),
        ("N3.2-XREF-1: ew CCountry::TurnEnd (0x00204714)", ew, "ew", 0x00204714, ew_code, ew_ptr),
        ("N3.2-XREF-2: ew Mod Country TurnBegin Snapshot Loop (0x01e9d100)", ew, "ew", 0x01E9D100, ew_code, ew_ptr),
        ("N3.2-XREF-3: ew Mod Country TurnEnd Snapshot Loop (0x01e9d108)", ew, "ew", 0x01E9D108, ew_code, ew_ptr),
        ("N3.2-XREF-4: ew Mod TurnEnd Wrapper (0x01e9d25c)", ew, "ew", 0x01E9D25C, ew_code, ew_ptr),
        ("N3.2-XREF-5: ew CUnitArea::TurnEnd (0x001f40b8)", ew, "ew", 0x001F40B8, ew_code, ew_ptr),
        ("N3.2-XREF-6: gb LuacCUnitGetAreaTurnEnd (0x001007ac)", gb, "gb", 0x001007AC, gb_code, gb_ptr),
        ("N11.2-XREF-1: ew PlayMusicWrapper (0x016e4000)", ew, "ew", 0x016E4000, ew_code, ew_ptr),
        ("N11.2-XREF-2: ew CSoundSystem::PlayMusic (0x00242b68)", ew, "ew", 0x00242B68, ew_code, ew_ptr),
        ("N11.2-XREF-3: ew glClearColor@PLT (0x00160400)", ew, "ew", 0x00160400, ew_code, ew_ptr),
        ("N11.2-XREF-4: ew glBlendFunc@PLT (0x0015ae20)", ew, "ew", 0x0015AE20, ew_code, ew_ptr),
        ("N11.2-XREF-5: ew CSceneMain::OnEnter (0x00254104)", ew, "ew", 0x00254104, ew_code, ew_ptr),
        ("N11.2-XREF-6: ew CSceneMain::OnExit (0x002543e0)", ew, "ew", 0x002543E0, ew_code, ew_ptr),
        ("N7.2-XREF-1: ew TownVisual::LoadSettings (0x01e9dc78)", ew, "ew", 0x01E9DC78, ew_code, ew_ptr),
        ("N7.2-XREF-2: ew TownVisual::RebuildStyleGrid (0x01e9df58)", ew, "ew", 0x01E9DF58, ew_code, ew_ptr),
        ("N7.2-XREF-3: ew TownVisual::Render (0x01e9d404)", ew, "ew", 0x01E9D404, ew_code, ew_ptr),
        ("N6.3-XREF-1: ew CEntityMap::Render (0x001b9570)", ew, "ew", 0x001B9570, ew_code, ew_ptr),
        ("N6.3-XREF-2: ew CLayerOutline::Update (0x001e2a8c)", ew, "ew", 0x001E2A8C, ew_code, ew_ptr),
        ("N6.3-XREF-3: ew CLayerOutline::Render (0x001e2d8c)", ew, "ew", 0x001E2D8C, ew_code, ew_ptr),
        ("N6.3-XREF-4: ew ecSprite::SetZ (0x003cfe68)", ew, "ew", 0x003CFE68, ew_code, ew_ptr),
        ("N6.3-XREF-5: ew ecSprite::Render (0x003cff2c)", ew, "ew", 0x003CFF2C, ew_code, ew_ptr),
        ("N6.3-XREF-6: ew ecSprite::RenderEx (0x003d002c)", ew, "ew", 0x003D002C, ew_code, ew_ptr),
    ]

    out: list[str] = [
        "=== AG10 N0.5.1: COMPLETE XREF ENUMERATION & >=3 ALTERNATIVE-PATH 4-TUPLE PROOFS (N3.1 / N3.2 / N11.2 / N7.2 / N6.3) ===",
        "Command: python3 tools/generate_ag10_n05_xrefs.py",
        "",
    ]

    for title, img, _lab, tva, cmap, pmap in targets:
        exec_seg_cnt = sum(1 for s in img.loads if (s[4] & 1))
        xrefs = cmap[tva]
        ptr_xrefs = pmap[tva]
        out.append(
            f"--- {title} | scanned_exec_segments={exec_seg_cnt} | code_xrefs={len(xrefs)} | ptr_table_xrefs={len(ptr_xrefs)} ---"
        )
        for row in xrefs:
            out.append("  " + row)
        for prow in ptr_xrefs:
            out.append("  " + prow)
        out.append("")

    alt_blocks = [
        ("N3.1-ALT-1: SwapArea mode 0/1 requires occupied friendly target [dest+0x128]!=0 (cannot push into empty tile)", ew, "ew", 0x01DDF144, 0x01DDF174),
        ("N3.1-ALT-2: SwapArea mode 2/3 requires 2-step collinear neighbor (rejects 1-hex adjacent knockback)", ew, "ew", 0x0817C16C, 0x0817C1C8),
        ("N3.1-ALT-3: ChargeArmyGeneral magic 0x57553231 ('WU21') spawns new whitelist reinforcement via 0x1f1114 instead of moving existing army", ew, "ew", 0x05680150, 0x0568018C),
        ("N3.1-ALT-4: gb Lua_WritePointerOperation exports max 32-bit writes (0x102a84) without country territory list (0x1f1bfc) or sprite/map refresh", gb, "gb", 0x00102A84, 0x00102AB0),
        ("N3.2-ALT-1: Stock CCountry::TurnEnd loop 0x20479c..0x2047b8 is bypassed by unconditional b #0x1e9d280 at 0x204798", ew, "ew", 0x00204794, 0x002047C0),
        ("N3.2-ALT-2: ArriveArmy (0x1f1708 -> 0x2047c98) intentionally skips 0x1f1bfc on allied city territory in conquest mode", ew, "ew", 0x001F1728, 0x001F1748),
        ("N3.2-ALT-3: 0x1e9d108 filters solely by [area+0x120]==country without checking [army+0x28], skipping own unit on foreign tile", ew, "ew", 0x01E9D198, 0x01E9D1C4),
        ("N11.2-ALT-1: CSoundSystem::PlayMusic (0x242d10..0x242d34) early-exits when m_currentMusicPath already equals 'audio/begin.mp3'", ew, "ew", 0x00242D10, 0x00242D38),
        ("N11.2-ALT-2: CGOverlay (0x17a0a54..0x17a0a68 & 0x17a0b5c..0x17a0b70) overwrites glClearColor alpha to 1.0f while BeginFrame (0x16e070) never resets it", ew, "ew", 0x017A0A54, 0x017A0A6C),
        ("N11.2-ALT-2b: CRenderSystem::BeginFrame (0x16e070..0x16e094) calls glClear(0x4000) without glClearColor(0,0,0,0)", ew, "ew", 0x0016E070, 0x0016E094),
        ("N11.2-ALT-3: CRenderSystem::SetBlendMode (0x16e308..0x16e320) uses non-separate glBlendFunc(0x302, 0x303), squaring framebuffer alpha", ew, "ew", 0x0016E308, 0x0016E324),
        ("N7.2-ALT-1: TownVisual::LoadSettings (0x1e9dcf8..0x1e9dd04) rejects JSON array count > 128", ew, "ew", 0x01E9DCF4, 0x01E9DD08),
        ("N7.2-ALT-2: TownVisual::LoadSettings (0x1e9de24..0x1e9de3c) rejects X/Y > 1024 and Render (0x1e9d4ec) hardcodes UV 1/1024", ew, "ew", 0x01E9DE24, 0x01E9DE3C),
        ("N7.2-ALT-2b: TownVisual::Render (0x1e9d4e8..0x1e9d4f8) hardcodes mov w8, #0x3a800000 (1/1024.0f)", ew, "ew", 0x01E9D4E8, 0x01E9D4F8),
        ("N7.2-ALT-3: TownVisual::RebuildStyleGrid (0x1e9e18c..0x1e9e1a0) & outer ring (0x81c47dc..0x81c47ec) clamp any Style outside 1..5 to 1", ew, "ew", 0x01E9E18C, 0x01E9E1A0),
        ("N6.3-ALT-1: ChargeArmyGeneral 'EWFX' (0x5800034..0x5800058) accepts only integer op/anim_id without arbitrary rotation angle or selection-instant toggle", ew, "ew", 0x05800034, 0x05800058),
        ("N6.3-ALT-2: CLayerOutline::Update (0x1e2a8c..0x1e2ab4) wipes border hash tables and rebuilds country borders from [area+0x120]", ew, "ew", 0x001E2A8C, 0x001E2AB4),
        ("N6.3-ALT-3: CEntityCamera::ApplyGroundMatrix (0x1b5f54..0x1b5f78) & CEntityMap::Render (0x1b968c..0x1b96a0) separate 3D ground layer from 2D UI layer", ew, "ew", 0x001B5F54, 0x001B5F78),
    ]

    for title, img, lab, sva, eva in alt_blocks:
        out.append(f"=== {title} ===")
        for ln in dump_range(img, lab, sva, eva):
            out.append("  " + ln)
        out.append("")

    out_path = ROOT / "reports/ag10_evidence/N0_5_xrefs_and_alt_paths.txt"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text("\n".join(out), encoding="utf-8")
    print(f"Wrote {out_path} ({len(out)} lines)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
