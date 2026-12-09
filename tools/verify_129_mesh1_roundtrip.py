#!/usr/bin/env python3
"""AG05 N13.2: Purgatory 12.9 动态头像 44 文件全量格式清点与 22 个 EW7MESH1 结构化解析->重序列化往返校验。

规则（严格遵守 N0.1 / N0.2 / N13.2）：
1. 直接从原版 12.9 APK（通过 --stock 参数传入，不硬编码容器临时路径）读取
   assets/data/ew7_visuals/mesh/* 及解封 json/ew7_visuals/PortraitVisualSettings.json、
   data/ew7_visuals/PortraitVisualSettings.json、json/ew7_visuals/DynamicGeneralSkins.json。
2. 对全部 44 个有效 .mesh 文件（及 1 个隐藏残留临时文件）按魔数分类：
   EW7MESH1 / EW7CMP03 / EW7CMP04 / EW7IDX04，提取帧数、时长、三角形/部件条数、视口与体积。
3. 对全部 22 个 EW7MESH1 文件执行【纯结构化字段解析 -> 从零重序列化】（严禁原字节切片透传），
   逐个核对 MD5 / SHA-256 是否与原文件逐字节一致（特别注意浮点 -0.0 / NaN bit pattern 用 IEEE754 32-bit float 解码或验证）。
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
import struct
import sys
from dataclasses import dataclass
from pathlib import Path
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey


@dataclass
class Mesh1Vertex:
    x: float
    y: float
    u: float
    v: float
    color_abgr: int
    # Also record raw IEEE-754 u32 bits ONLY to detect if stock files contain -0.0 or non-canonical NaNs
    raw_bits: tuple[int, int, int, int]


@dataclass
class Mesh1Triangle:
    blend_mode: int
    flags: int
    v0: Mesh1Vertex
    v1: Mesh1Vertex
    v2: Mesh1Vertex


@dataclass
class Mesh1Document:
    frame_count: int
    duration_ms: int
    version: int
    max_triangles: int
    reserved: int
    full_bbox: tuple[float, float, float, float]
    view_rect: tuple[float, float, float, float]
    frames: list[list[Mesh1Triangle]]


def parse_ew7mesh1(data: bytes) -> tuple[Mesh1Document, list[str]]:
    """从字节流完整解析全部结构化字段（不保留任何原始字节块切片）。"""
    notes: list[str] = []
    if len(data) < 64:
        raise ValueError(f"File too short for EW7MESH1 header: {len(data)}")
    magic = data[:8]
    if magic != b"EW7MESH1":
        raise ValueError(f"Unexpected magic: {magic!r}")

    file_size, frame_count, duration_ms, version, max_triangles, reserved = struct.unpack_from(
        "<6I", data, 8
    )
    if file_size != len(data):
        notes.append(f"header.file_size={file_size} != actual={len(data)}")

    full_bbox = struct.unpack_from("<4f", data, 0x20)
    view_rect = struct.unpack_from("<4f", data, 0x30)

    off_table_end = 0x40 + (frame_count + 1) * 4
    if off_table_end > len(data):
        raise ValueError("Frame offset table exceeds file size")
    offsets = struct.unpack_from(f"<{frame_count + 1}I", data, 0x40)

    if offsets[0] != off_table_end:
        notes.append(f"offsets[0]={offsets[0]} != expected={off_table_end}")
    if offsets[-1] != len(data):
        notes.append(f"offsets[-1]={offsets[-1]} != len={len(data)}")

    neg_zero_count = 0
    frames: list[list[Mesh1Triangle]] = []
    for f_idx in range(frame_count):
        s = offsets[f_idx]
        e = offsets[f_idx + 1]
        if s + 4 > e or e > len(data):
            raise ValueError(f"Invalid frame {f_idx} slice [{s}, {e}]")
        (tri_count,) = struct.unpack_from("<I", data, s)
        expected_end = s + 4 + tri_count * 68
        if expected_end != e:
            notes.append(f"frame {f_idx}: expected_end={expected_end} != next_off={e}")
        tris: list[Mesh1Triangle] = []
        pos = s + 4
        for _ in range(tri_count):
            blend_mode, flags = struct.unpack_from("<2I", data, pos)
            pos += 8
            verts: list[Mesh1Vertex] = []
            for _v in range(3):
                fx, fy, fu, fv, col = struct.unpack_from("<4fI", data, pos)
                bx, by, bu, bv = struct.unpack_from("<4I", data, pos)
                for bval in (bx, by, bu, bv):
                    if bval == 0x80000000:
                        neg_zero_count += 1
                verts.append(Mesh1Vertex(fx, fy, fu, fv, col, (bx, by, bu, bv)))
                pos += 20
            tris.append(Mesh1Triangle(blend_mode, flags, verts[0], verts[1], verts[2]))
        frames.append(tris)

    if neg_zero_count:
        notes.append(f"neg_zero_floats={neg_zero_count}")
    return (
        Mesh1Document(
            frame_count=frame_count,
            duration_ms=duration_ms,
            version=version,
            max_triangles=max_triangles,
            reserved=reserved,
            full_bbox=full_bbox,
            view_rect=view_rect,
            frames=frames,
        ),
        notes,
    )


def serialize_ew7mesh1_float(doc: Mesh1Document) -> bytes:
    """严格用 Python float (<4f) 从结构化对象重新生成完整二进制（测试标准 IEEE-754 float 序列化）。"""
    frame_Count = len(doc.frames)
    off_table_size = (frame_Count + 1) * 4
    cur_off = 64 + off_table_size
    offsets: list[int] = [cur_off]
    frame_blobs: list[bytes] = []
    computed_max_tri = 0

    for tris in doc.frames:
        if len(tris) > computed_max_tri:
            computed_max_tri = len(tris)
        parts = [struct.pack("<I", len(tris))]
        for t in tris:
            parts.append(
                struct.pack(
                    "<2I 4fI 4fI 4fI",
                    t.blend_mode,
                    t.flags,
                    t.v0.x, t.v0.y, t.v0.u, t.v0.v, t.v0.color_abgr,
                    t.v1.x, t.v1.y, t.v1.u, t.v1.v, t.v1.color_abgr,
                    t.v2.x, t.v2.y, t.v2.u, t.v2.v, t.v2.color_abgr,
                )
            )
        blob = b"".join(parts)
        frame_blobs.append(blob)
        cur_off += len(blob)
        offsets.append(cur_off)

    total_size = cur_off
    header = struct.pack(
        "<8s 6I 4f 4f",
        b"EW7MESH1",
        total_size,
        frame_Count,
        doc.duration_ms,
        doc.version,
        doc.max_triangles,
        doc.reserved,
        *doc.full_bbox,
        *doc.view_rect,
    )
    off_bytes = struct.pack(f"<{frame_Count + 1}I", *offsets)
    return header + off_bytes + b"".join(frame_blobs)


def inspect_other_magic(data: bytes) -> dict:
    """解析 EW7CMP03 / EW7CMP04 / EW7IDX04 头部公共字段。"""
    magic = data[:8].decode("ascii", errors="replace")
    info = {"magic": magic, "size": len(data)}
    if len(data) >= 64 and magic in ("EW7CMP03", "EW7CMP04", "EW7IDX04"):
        vals_u32 = struct.unpack_from("<14I", data, 8)
        vals_f32 = struct.unpack_from("<8f", data, 0x20)
        info["u32_header"] = vals_u32
        info["f32_20_3f"] = vals_f32
    return info


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stock", type=Path, default=ROOT / "vendor/stock/ttzl12.9_stock.apk")
    ap.add_argument("--out-log", type=Path, default=ROOT / "reports/offline/AG05_N13_mesh1_roundtrip.txt")
    ap.add_argument("--out-csv", type=Path, default=ROOT / "reports/ag05_evidence/N13_2_44_mesh_inventory.csv")
    ap.add_argument("--out-settings-diff", type=Path, default=ROOT / "reports/ag05_evidence/N13_2_portrait_settings_diff.txt")
    args = ap.parse_args()

    args.out_log.parent.mkdir(parents=True, exist_ok=True)
    args.out_csv.parent.mkdir(parents=True, exist_ok=True)

    stock_sha256 = hashlib.sha256(args.stock.read_bytes()).hexdigest()

    with ZipFile(args.stock, "r") as zf:
        guard = zf.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        stock_pub = Ed25519PublicKey.from_public_bytes(elf_va(guard, 0x13B0, 32))

        def read_plain_asset(rel_after_assets: str) -> bytes:
            raw = zf.read("assets/" + rel_after_assets)
            if raw.startswith(b"EW6GRD1\x00"):
                return decrypt_ew6grd1(raw, rel_after_assets, chacha_key, stock_pub)
            return raw

        pvs_json = json.loads(read_plain_asset("json/ew7_visuals/PortraitVisualSettings.json").decode("utf-8"))
        pvs_data = json.loads(read_plain_asset("data/ew7_visuals/PortraitVisualSettings.json").decode("utf-8"))
        dyn_skins = json.loads(read_plain_asset("json/ew7_visuals/DynamicGeneralSkins.json").decode("utf-8"))

        mesh_entries = sorted(
            n for n in zf.namelist()
            if n.startswith("assets/data/ew7_visuals/mesh/") and not n.endswith("/")
        )

        # Map mesh path -> PortraitVisualSettings row(s)
        pvs_by_mesh = {}
        for row in pvs_json:
            m = row.get("Mesh", "")
            pvs_by_mesh.setdefault(m, []).append(row)

        inventory_rows = []
        mesh1_results = []
        hidden_temp_files = []

        for entry in mesh_entries:
            rel_after = entry[len("assets/"):]
            fname = Path(entry).name
            data = zf.read(entry)
            md5_orig = hashlib.md5(data).hexdigest()
            sha256_orig = hashlib.sha256(data).hexdigest()
            magic = data[:8].decode("ascii", errors="replace")

            if fname.startswith("."):
                hdr_sz = struct.unpack_from("<I", data, 8)[0] if len(data) >= 12 else -1
                hidden_temp_files.append((entry, len(data), hdr_sz, magic, md5_orig))
                continue

            pvs_rows = pvs_by_mesh.get(rel_after, [])
            pvs_ids = ";".join(str(r.get("Id")) for r in pvs_rows) or "-"
            pvs_photos = ";".join(str(r.get("Photo")) for r in pvs_rows) or "-"

            if magic == "EW7MESH1":
                doc, notes = parse_ew7mesh1(data)
                rebuilt = serialize_ew7mesh1_float(doc)
                md5_rebuilt = hashlib.md5(rebuilt).hexdigest()
                exact = (rebuilt == data)
                diff_pos = -1
                if not exact:
                    for idx in range(min(len(data), len(rebuilt))):
                        if data[idx] != rebuilt[idx]:
                            diff_pos = idx
                            break
                    if diff_pos == -1:
                        diff_pos = min(len(data), len(rebuilt))
                mesh1_results.append({
                    "file": fname,
                    "rel_path": rel_after,
                    "size": len(data),
                    "frames": doc.frame_count,
                    "duration_ms": doc.duration_ms,
                    "max_triangles": doc.max_triangles,
                    "view_rect": doc.view_rect,
                    "md5_orig": md5_orig,
                    "md5_rebuilt": md5_rebuilt,
                    "exact": exact,
                    "first_diff_offset": diff_pos,
                    "notes": "; ".join(notes) if notes else "clean",
                })
                inventory_rows.append({
                    "index": len(inventory_rows) + 1,
                    "filename": fname,
                    "rel_path": rel_after,
                    "pvs_id": pvs_ids,
                    "photo": pvs_photos,
                    "magic": magic,
                    "item_or_max_tri_count": doc.max_triangles,
                    "frame_count": doc.frame_count,
                    "duration_ms": doc.duration_ms,
                    "viewport": f"({doc.view_rect[0]:.2f}, {doc.view_rect[1]:.2f}, {doc.view_rect[2]:.2f}, {doc.view_rect[3]:.2f})",
                    "size_bytes": len(data),
                    "md5": md5_orig,
                })
            else:
                # Inspect CMP03 / CMP04 / IDX04 header fields
                # Let's dump raw header integers & floats so our report & subagent findings cross-verify
                u32s = struct.unpack_from("<14I", data, 8) if len(data) >= 64 else ()
                f32s = struct.unpack_from("<8f", data, 0x20) if len(data) >= 64 else ()
                inventory_rows.append({
                    "index": len(inventory_rows) + 1,
                    "filename": fname,
                    "rel_path": rel_after,
                    "pvs_id": pvs_ids,
                    "photo": pvs_photos,
                    "magic": magic,
                    "item_or_max_tri_count": f"hdr_u32={u32s[:6]}",
                    "frame_count": u32s[1] if len(u32s) > 1 else "-",
                    "duration_ms": u32s[2] if len(u32s) > 2 else "-",
                    "viewport": f"f32@0x20..0x3f=({', '.join(f'{v:.2f}' for v in f32s)})",
                    "size_bytes": len(data),
                    "md5": md5_orig,
                })

    # Write CSV inventory
    with args.out_csv.open("w", newline="", encoding="utf-8") as cf:
        writer = csv.DictWriter(
            cf,
            fieldnames=[
                "index", "filename", "rel_path", "pvs_id", "photo", "magic",
                "item_or_max_tri_count", "frame_count", "duration_ms", "viewport",
                "size_bytes", "md5"
            ],
        )
        writer.writeheader()
        writer.writerows(inventory_rows)

    # Compare json/ vs data/ PortraitVisualSettings.json
    diff_lines = [
        "=== AG05 N13.2 PortraitVisualSettings (json/ vs data/) & DynamicGeneralSkins Audit ===",
        f"Source Stock APK: ttzl12.9_stock.apk (sha256={stock_sha256})",
        f"json/ew7_visuals/PortraitVisualSettings.json rows: {len(pvs_json)}",
        f"data/ew7_visuals/PortraitVisualSettings.json rows: {len(pvs_data)}",
        f"json/ew7_visuals/DynamicGeneralSkins.json rows: {len(dyn_skins)}",
        "",
    ]
    j_by_id = {r.get("Id"): r for r in pvs_json}
    d_by_id = {r.get("Id"): r for r in pvs_data}
    all_ids = sorted(set(j_by_id) | set(d_by_id))
    diff_ids = []
    for pid in all_ids:
        jr = j_by_id.get(pid)
        dr = d_by_id.get(pid)
        if jr != dr:
            diff_ids.append(pid)
            diff_lines.append(f"DIFF Id={pid}:")
            diff_lines.append(f"  json/: {json.dumps(jr, ensure_ascii=False, sort_keys=True)}")
            diff_lines.append(f"  data/: {json.dumps(dr, ensure_ascii=False, sort_keys=True)}")
    if not diff_ids:
        diff_lines.append("RESULT: 0 row differences between json/ and data/ PortraitVisualSettings.json.")
    else:
        diff_lines.append(f"RESULT: {len(diff_ids)} differing Id(s): {diff_ids}")

    diff_lines.append("")
    diff_lines.append("--- Missing .mesh references in PortraitVisualSettings.json ---")
    existing_rels = {r["rel_path"] for r in inventory_rows}
    for r in pvs_json:
        if r.get("Mesh") not in existing_rels:
            diff_lines.append(f"  MISSING MESH: Id={r.get('Id')} Photo={r.get('Photo')} Mesh={r.get('Mesh')}")
    diff_lines.append("")
    diff_lines.append("--- Unreferenced .mesh files in APK ---")
    ref_meshes = {r.get("Mesh") for r in pvs_json}
    for r in inventory_rows:
        if r["rel_path"] not in ref_meshes:
            diff_lines.append(f"  UNREFERENCED MESH: {r['rel_path']} (magic={r['magic']}, size={r['size_bytes']})")
    for h in hidden_temp_files:
        diff_lines.append(f"  HIDDEN TRUNCATED TEMP FILE: {h[0]} (actual_size={h[1]}, header_file_size={h[2]}, magic={h[3]}, md5={h[4]})")

    args.out_settings_diff.write_text("\n".join(diff_lines) + "\n", encoding="utf-8")

    # Write round-trip log
    pass_cnt = sum(1 for r in mesh1_results if r["exact"])
    log = [
        "=== AG05 N13.2: 22 STOCK EW7MESH1 STRUCTURAL PARSE -> RE-SERIALIZE ROUND-TRIP LOG ===",
        f"Source Stock APK: ttzl12.9_stock.apk (sha256={stock_sha256})",
        f"Total valid .mesh files in APK: {len(inventory_rows)} (hidden temp files excluded: {len(hidden_temp_files)})",
        f"Total EW7MESH1 files tested: {len(mesh1_results)}",
        f"Exact byte-for-byte & MD5 round-trip matches: {pass_cnt}/{len(mesh1_results)}",
        "",
        f"{'#':<3} {'STATUS':<6} {'REL_PATH':<50} {'SIZE_B':>10} {'FRAMES':>6} {'DUR_MS':>7} {'MAX_TRI':>7}  {'MD5_ORIG':<32}  {'MD5_REBUILT':<32}  NOTES",
    ]
    for idx, r in enumerate(mesh1_results, 1):
        st = "PASS" if r["exact"] else "FAIL"
        note = r["notes"]
        if not r["exact"]:
            note += f" (first_diff_offset=0x{r['first_diff_offset']:x})"
        log.append(
            f"{idx:<3} {st:<6} {r['rel_path']:<50} {r['size']:>10} {r['frames']:>6} {r['duration_ms']:>7} "
            f"{r['max_triangles']:>7}  {r['md5_orig']:<32}  {r['md5_rebuilt']:<32}  {note}"
        )

    args.out_log.write_text("\n".join(log) + "\n", encoding="utf-8")
    print("\n".join(log))
    return 0 if pass_cnt == len(mesh1_results) else 2


if __name__ == "__main__":
    raise SystemExit(main())
