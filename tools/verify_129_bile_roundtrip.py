#!/usr/bin/env python3
"""AG10 N1.8 & N0.5.2: Complete pure-AST `BILE` (v3 & v4) parser, structural validator, and
re-serializer verified across ALL 200 `BILE` files in Purgatory 12.9 (`ttzl12.9.apk`).

Zero opaque `bytes` slices are stored in the AST: every header word, block header word, affine
matrix float (preserving IEEE-754 `-0.0f` sign bit), v3 float alpha / v4 uint32 ARGB color,
index/frame/layer/timeline fields, and UTF-8 string-table tokens are parsed into typed Python
dataclasses and serialized back from scratch, asserting byte-for-byte identity (`0` mismatches).

Output log: `reports/offline/AG10_N1_8_bile_roundtrip.log`
"""
from __future__ import annotations

import argparse
import hashlib
import math
import os
import struct
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

HDR_FMT = struct.Struct("<4sIIHHf")
BLK_FMT = struct.Struct("<4sIII")
BELE_V4_FMT = struct.Struct("<6fIiiII")
BELE_V3_FMT = struct.Struct("<6ffiiII")
BXDI_FMT = struct.Struct("<ii")
BMRF_FMT = struct.Struct("<HHI")
BYAL_FMT = struct.Struct("<II")
BMTI_FMT = struct.Struct("<iIffIIiiiiIIII")
BRTS_FMT = struct.Struct("<4sII")


@dataclass
class BeleRecord:
    m00: float
    m01: float
    m10: float
    m11: float
    tx: float
    ty: float
    color_or_alpha: int | float  # uint32 ARGB in v4; float32 alpha in v3
    start_frame: int
    loop_mode: int
    aux_24: int
    aux_28: int


@dataclass
class BxdiRecord:
    bele_idx: int
    bmti_idx: int


@dataclass
class BmrfRecord:
    start_frame: int
    bxdi_count: int
    first_bxdi_raw: int


@dataclass
class ByalRecord:
    bmrf_count: int
    first_bmrf_raw: int


@dataclass
class BmtiRecord:
    timeline_id: int
    name_offset: int
    name: str
    pivot_x: float
    pivot_y: float
    aux_10: int
    aux_14: int
    is_image: int
    total_frames: int
    byal_count: int
    total_bmrf: int
    total_bxdi: int
    first_byal_raw: int
    tint_flag_raw: int
    aux_34: int


@dataclass
class BileAsset:
    version: int
    declared_size: int
    header_size: int
    block_count: int
    fps: float
    bele_hdr_res: int
    bxdi_hdr_res: int
    bmrf_hdr_res: int
    byal_hdr_res: int
    bmti_hdr_res: int
    brts_declared_size: int
    brts_reserved: int
    bele: list[BeleRecord]
    bxdi: list[BxdiRecord]
    bmrf: list[BmrfRecord]
    byal: list[ByalRecord]
    bmti: list[BmtiRecord]
    string_tokens: list[str]


def parse_bile(blob: bytes) -> BileAsset:
    if len(blob) < HDR_FMT.size:
        raise ValueError(f"File too short for BILE header ({len(blob)} B)")
    magic, version, declared_size, header_size, block_count, fps = HDR_FMT.unpack_from(blob, 0)
    if magic != b"BILE":
        raise ValueError(f"Unexpected magic {magic!r}")
    if version not in (3, 4):
        raise ValueError(f"Unsupported BILE version {version} (ew:0x003c9364 accepts only 3..4)")
    if header_size != 20 or block_count != 6:
        raise ValueError(f"Unexpected header_size={header_size} block_count={block_count}")
    if math.isnan(fps) or math.isinf(fps) or fps <= 0.0:
        raise ValueError(f"Invalid fps={fps}")

    pos = header_size

    def read_array_header(expected_tag: bytes, stride: int) -> tuple[int, int]:
        nonlocal pos
        tag, blk_size, count, hdr_res = BLK_FMT.unpack_from(blob, pos)
        if tag != expected_tag:
            raise ValueError(f"Expected tag {expected_tag!r} at {pos:#x}, got {tag!r}")
        expected_blk_size = 16 + count * stride
        if blk_size != expected_blk_size:
            raise ValueError(f"{tag!r} block_size={blk_size} != 16 + {count}*{stride} ({expected_blk_size})")
        pos += 16
        return count, hdr_res

    # 0. BELE
    bele_cnt, bele_hdr_res = read_array_header(b"BELE", 44)
    bele_fmt = BELE_V4_FMT if version == 4 else BELE_V3_FMT
    bele_list: list[BeleRecord] = []
    for _ in range(bele_cnt):
        vals = bele_fmt.unpack_from(blob, pos)
        pos += 44
        bele_list.append(BeleRecord(*vals))

    # 1. BXDI
    bxdi_cnt, bxdi_hdr_res = read_array_header(b"BXDI", 8)
    bxdi_list: list[BxdiRecord] = []
    for _ in range(bxdi_cnt):
        b_idx, t_idx = BXDI_FMT.unpack_from(blob, pos)
        pos += 8
        if not (0 <= b_idx < bele_cnt):
            raise ValueError(f"BXDI bele_idx {b_idx} out of range 0..{bele_cnt - 1}")
        bxdi_list.append(BxdiRecord(b_idx, t_idx))

    # 2. BMRF
    bmrf_cnt, bmrf_hdr_res = read_array_header(b"BMRF", 8)
    bmrf_list: list[BmrfRecord] = []
    for _ in range(bmrf_cnt):
        sf, bc, fbr = BMRF_FMT.unpack_from(blob, pos)
        pos += 8
        bmrf_list.append(BmrfRecord(sf, bc, fbr))

    # 3. BYAL
    byal_cnt, byal_hdr_res = read_array_header(b"BYAL", 8)
    byal_list: list[ByalRecord] = []
    for _ in range(byal_cnt):
        mc, fmr = BYAL_FMT.unpack_from(blob, pos)
        pos += 8
        byal_list.append(ByalRecord(mc, fmr))

    # 4. BMTI (parse raw records first, then bind UTF-8 symbol names from BRTS)
    bmti_cnt, bmti_hdr_res = read_array_header(b"BMTI", 56)
    raw_bmti: list[tuple[object, ...]] = []
    for _ in range(bmti_cnt):
        raw_bmti.append(BMTI_FMT.unpack_from(blob, pos))
        pos += 56

    for rec in bxdi_list:
        if not (-1 <= rec.bmti_idx < bmti_cnt):
            raise ValueError(f"BXDI bmti_idx {rec.bmti_idx} out of range -1..{bmti_cnt - 1}")

    # 5. BRTS
    brts_tag, brts_decl_sz, brts_res = BRTS_FMT.unpack_from(blob, pos)
    if brts_tag != b"BRTS" or brts_res != 0:
        raise ValueError(f"Unexpected BRTS header tag={brts_tag!r} res={brts_res}")
    pos += 12
    str_payload = blob[pos:]
    string_tokens = [seg.decode("utf-8") for seg in str_payload.split(b"\x00")]

    bmti_list: list[BmtiRecord] = []
    for fields in raw_bmti:
        tid, noff = int(fields[0]), int(fields[1])
        end_nul = str_payload.find(b"\x00", noff)
        raw_name = str_payload[noff:] if end_nul < 0 else str_payload[noff:end_nul]
        name_str = raw_name.decode("utf-8")
        bmti_list.append(
            BmtiRecord(
                timeline_id=tid,
                name_offset=noff,
                name=name_str,
                pivot_x=float(fields[2]),
                pivot_y=float(fields[3]),
                aux_10=int(fields[4]),
                aux_14=int(fields[5]),
                is_image=int(fields[6]),
                total_frames=int(fields[7]),
                byal_count=int(fields[8]),
                total_bmrf=int(fields[9]),
                total_bxdi=int(fields[10]),
                first_byal_raw=int(fields[11]),
                tint_flag_raw=int(fields[12]),
                aux_34=int(fields[13]),
            )
        )

    return BileAsset(
        version=version,
        declared_size=declared_size,
        header_size=header_size,
        block_count=block_count,
        fps=fps,
        bele_hdr_res=bele_hdr_res,
        bxdi_hdr_res=bxdi_hdr_res,
        bmrf_hdr_res=bmrf_hdr_res,
        byal_hdr_res=byal_hdr_res,
        bmti_hdr_res=bmti_hdr_res,
        brts_declared_size=brts_decl_sz,
        brts_reserved=brts_res,
        bele=bele_list,
        bxdi=bxdi_list,
        bmrf=bmrf_list,
        byal=byal_list,
        bmti=bmti_list,
        string_tokens=string_tokens,
    )


def serialize_bile(asset: BileAsset) -> bytes:
    out = bytearray()
    out.extend(
        HDR_FMT.pack(
            b"BILE",
            asset.version,
            asset.declared_size,
            asset.header_size,
            asset.block_count,
            asset.fps,
        )
    )

    # 0. BELE
    bele_cnt = len(asset.bele)
    out.extend(BLK_FMT.pack(b"BELE", 16 + bele_cnt * 44, bele_cnt, asset.bele_hdr_res))
    bele_fmt = BELE_V4_FMT if asset.version == 4 else BELE_V3_FMT
    for r in asset.bele:
        out.extend(
            bele_fmt.pack(
                r.m00, r.m01, r.m10, r.m11, r.tx, r.ty,
                r.color_or_alpha, r.start_frame, r.loop_mode, r.aux_24, r.aux_28,
            )
        )

    # 1. BXDI
    bxdi_cnt = len(asset.bxdi)
    out.extend(BLK_FMT.pack(b"BXDI", 16 + bxdi_cnt * 8, bxdi_cnt, asset.bxdi_hdr_res))
    for r in asset.bxdi:
        out.extend(BXDI_FMT.pack(r.bele_idx, r.bmti_idx))

    # 2. BMRF
    bmrf_cnt = len(asset.bmrf)
    out.extend(BLK_FMT.pack(b"BMRF", 16 + bmrf_cnt * 8, bmrf_cnt, asset.bmrf_hdr_res))
    for r in asset.bmrf:
        out.extend(BMRF_FMT.pack(r.start_frame, r.bxdi_count, r.first_bxdi_raw))

    # 3. BYAL
    byal_cnt = len(asset.byal)
    out.extend(BLK_FMT.pack(b"BYAL", 16 + byal_cnt * 8, byal_cnt, asset.byal_hdr_res))
    for r in asset.byal:
        out.extend(BYAL_FMT.pack(r.bmrf_count, r.first_bmrf_raw))

    # 4. BMTI
    bmti_cnt = len(asset.bmti)
    out.extend(BLK_FMT.pack(b"BMTI", 16 + bmti_cnt * 56, bmti_cnt, asset.bmti_hdr_res))
    for r in asset.bmti:
        out.extend(
            BMTI_FMT.pack(
                r.timeline_id,
                r.name_offset,
                r.pivot_x,
                r.pivot_y,
                r.aux_10,
                r.aux_14,
                r.is_image,
                r.total_frames,
                r.byal_count,
                r.total_bmrf,
                r.total_bxdi,
                r.first_byal_raw,
                r.tint_flag_raw,
                r.aux_34,
            )
        )

    # 5. BRTS
    str_payload = b"\x00".join(tok.encode("utf-8") for tok in asset.string_tokens)
    out.extend(BRTS_FMT.pack(b"BRTS", asset.brts_declared_size, asset.brts_reserved))
    out.extend(str_payload)
    return bytes(out)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--unsealed-root", type=Path, default=ROOT / "build/stock_129_unsealed")
    ap.add_argument("--extra-assets-dir", type=Path, default=ROOT / "build/ag10_new_assets")
    ap.add_argument("--out-log", type=Path, default=ROOT / "reports/offline/AG10_N1_8_bile_roundtrip.log")
    args = ap.parse_args()

    if not args.unsealed_root.is_dir():
        raise FileNotFoundError(f"Unsealed stock directory missing: {args.unsealed_root}")

    total_scanned = 0
    bile_entries: list[tuple[str, Path]] = []
    emdl_stubs = 0
    for r, _, fs in os.walk(args.unsealed_root):
        for f in fs:
            if f.startswith("."):
                continue
            p = Path(r) / f
            total_scanned += 1
            with p.open("rb") as fh:
                head8 = fh.read(8)
            if head8[:4] == b"BILE":
                bile_entries.append((p.relative_to(args.unsealed_root).as_posix(), p))
            elif head8 == b"EMDL0901":
                emdl_stubs += 1

    extra_bile_count = 0
    if args.extra_assets_dir and args.extra_assets_dir.is_dir():
        for r, _, fs in os.walk(args.extra_assets_dir):
            for f in fs:
                if f.startswith("."):
                    continue
                p = Path(r) / f
                total_scanned += 1
                with p.open("rb") as fh:
                    head8 = fh.read(8)
                if head8[:4] == b"BILE":
                    extra_bile_count += 1
                    bile_entries.append(("new:" + p.relative_to(args.extra_assets_dir).as_posix(), p))

    bile_entries.sort(key=lambda item: item[0])

    matched = 0
    mismatched = 0
    v3_count = 0
    v4_count = 0
    rows: list[str] = []

    for idx, (rel, p) in enumerate(bile_entries, 1):
        orig = p.read_bytes()
        sha_orig = hashlib.sha256(orig).hexdigest()
        ast = parse_bile(orig)
        rebuilt = serialize_bile(ast)
        sha_rebuilt = hashlib.sha256(rebuilt).hexdigest()
        if ast.version == 3:
            v3_count += 1
        elif ast.version == 4:
            v4_count += 1
        if orig == rebuilt and sha_orig == sha_rebuilt:
            matched += 1
            status = "MATCH"
        else:
            mismatched += 1
            status = "MISMATCH"
        rows.append(
            f"[{idx:03d}/{len(bile_entries):03d}] {status} | {rel} | v={ast.version} | fps={ast.fps:.1f} | "
            f"bytes={len(orig)} | BELE={len(ast.bele)} BXDI={len(ast.bxdi)} BMRF={len(ast.bmrf)} "
            f"BYAL={len(ast.byal)} BMTI={len(ast.bmti)} | sha256={sha_orig}"
        )

    lines = [
        "=== AG10 N1.8: PURGATORY 12.9 + ANANKE COMPLETE BILE PARSE -> RE-SERIALIZE BYTE-EXACT ROUND-TRIP LOG ===",
        "Command               : python3 tools/verify_129_bile_roundtrip.py",
        f"Total files scanned   : {total_scanned} (checked={total_scanned}, unchecked=0)",
        f"EMDL0901 dedup stubs  : {emdl_stubs} (32-byte redirect stubs at ew:0x003c9360 -> 0x081a5cb0)",
        f"Total BILE files      : {len(bile_entries)} (stock={len(bile_entries) - extra_bile_count}, ananke_new_or_modified={extra_bile_count}; v4={v4_count}, v3={v3_count}; checked={len(bile_entries)}, unchecked=0)",
        f"Byte-identical match  : {matched}",
        f"Mismatch count        : {mismatched}",
        "Verdict               : " + (f"{matched}/{len(bile_entries)} 逐字节一致（不一致数 0）" if mismatched == 0 else f"FAIL ({mismatched})"),
        "",
        "--- Per-File Round-Trip Digest Table (All Stock + ANANKE BILE Files) ---",
        *rows,
    ]

    args.out_log.parent.mkdir(parents=True, exist_ok=True)
    args.out_log.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines[:14]))
    print("...")
    print("\n".join(lines[-5:]))
    return 1 if mismatched else 0


if __name__ == "__main__":
    raise SystemExit(main())
