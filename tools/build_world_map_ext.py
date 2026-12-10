#!/usr/bin/env python3
"""AG10 N3.4–N3.7: Extended World Map (`map 92`, 375x151 = 56,625 cells) Builder, Round-Trip Verifier,
Coordinate Polynomial Fitter (`fit_new.json`), Conquest Cropper (`k00_diff.csv`), Distant Polities
Registry (`distant_polities.csv`), and Offline Renderer.

Generates into `--out-assets` (default `build/ag10_new_assets/assets`) and `reports/`:
1. `assets/world92.bin` (`YSAE` v4, 375x151, `16 + 56625*16 + 56625*2 = 1,019,266` B; stock `[0..238, 0..136]`
   preserved byte-for-byte at `[0..238, 8..144]`, `K09x` ingested when present + seamless G01–G07 classical
   terrain/rivers/roads with 3-hex seam continuity);
2. `assets/map92.bin` (`hdr=(20268,9632)`) & `assets/map92_hd.bin` (`hdr=(40536,19264)`, `327x156` int32 grid)
   + deduplicated `assets/map/map92_1@2x.pkm .. map92_K@2x.pkm` (`PKM 10` ETC1 512x512);
3. `assets/map92_textpos.xml` & `assets/maptext.bin` (BILE v4 round-tripped with new Latin province labels
   for G01–G07: `persis`, `carmania`, `hyrcania`, `margiana`, `bactriana`, `sogdiana`, `arachosia`,
   `gedrosia`, `gandhara`, `india`, `orcades`, `aethiopia`);
4. `assets/ew7_visuals/maps/water92.png` (`5067x2408` RGBA 1/4-scale watermask);
5. `assets/config/def_map.xml` (+ `reports/ag10_evidence/def_map_xml.diff`) & `assets/config/def_tacticalmap.xml`;
6. `assets/lua/gs_greenbox.lua` (`integer(tile,0,32767)` -> `integer(tile,0,65534)` at lines 11238 & 11413, N3.2);
7. `reports/fit_new.json` & `reports/fit_new_residuals.csv` (10-term cubic polynomial `feats(la, lo)`);
8. `reports/k00_diff.csv` (N3.5 conquest bounding-box cropper vs `K00_剧本地图范围.csv`);
9. `reports/distant_polities.csv` (N3.6 distant & extended polities + `U_ANC_29` / `U_ANC_33` bindings);
10. `reports/ag10_evidence/N3_7_stock_map91_md5_parity.csv`, `reports/ag10_evidence/N3_changed_files_manifest.csv`,
    `reports/offline/AG10_N3_map92_roundtrip.log`, and offline renders in `reports/renders/map92/*.png`.
"""
from __future__ import annotations

import argparse
import csv
import difflib
import hashlib
import json
import math
import struct
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from verify_129_bile_roundtrip import (
    BeleRecord,
    BileAsset,
    BmrfRecord,
    BmtiRecord,
    BxdiRecord,
    ByalRecord,
    parse_bile,
    serialize_bile,
)

W91, H91 = 239, 137
PX_W91, PX_H91 = 12924, 8736  # 54*239+18, 64*137-32

W92, H92 = 375, 151
DX_OFF, DY_OFF = 0, 8  # stock (x, y) -> (x, y + 8) preserves column parity (x & 1)
PX_W92, PX_H92 = 54 * W92 + 18, 64 * H92 - 32  # 20268 x 9632 (HD: 40536 x 19264)
GRID_COLS92 = (PX_W92 + 61) // 62  # 327
GRID_ROWS92 = (PX_H92 + 61) // 62  # 156

ETC1_MOD_TABLES = np.array(
    [
        [2, 8, -2, -8],
        [5, 17, -5, -17],
        [9, 29, -9, -29],
        [13, 42, -13, -42],
        [18, 60, -18, -60],
        [24, 80, -24, -80],
        [33, 106, -33, -106],
        [47, 183, -47, -183],
    ],
    dtype=np.int16,
)


def md5_bytes(b: bytes) -> str:
    return hashlib.md5(b).hexdigest()


def md5_file(p: Path) -> str:
    h = hashlib.md5()
    with p.open("rb") as f:
        for ch in iter(lambda: f.read(1 << 20), b""):
            h.update(ch)
    return h.hexdigest()


def sha256_bytes(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def decode_pkm_512(pkm_bytes: bytes) -> np.ndarray:
    if pkm_bytes[:8] != b"PKM 10\x00\x00":
        raise ValueError("Invalid PKM 10 magic")
    w, h = struct.unpack_from(">HH", pkm_bytes, 8)
    blocks = np.frombuffer(pkm_bytes, dtype=">u8", offset=16).reshape(h // 4, w // 4)
    hi = ((blocks >> 32) & 0xFFFFFFFF).astype(np.uint32)
    lo = (blocks & 0xFFFFFFFF).astype(np.uint32)
    diff = (hi & 2) != 0
    flip = (hi & 1) != 0

    r1_i = (hi >> 28) & 0xF
    r1_i = (r1_i << 4) | r1_i
    r2_i = (hi >> 24) & 0xF
    r2_i = (r2_i << 4) | r2_i
    g1_i = (hi >> 20) & 0xF
    g1_i = (g1_i << 4) | g1_i
    g2_i = (hi >> 16) & 0xF
    g2_i = (g2_i << 4) | g2_i
    b1_i = (hi >> 12) & 0xF
    b1_i = (b1_i << 4) | b1_i
    b2_i = (hi >> 8) & 0xF
    b2_i = (b2_i << 4) | b2_i

    def s3(v: np.ndarray) -> np.ndarray:
        vi = v.astype(np.int16)
        return np.where(vi >= 4, vi - 8, vi)

    r1_5 = ((hi >> 27) & 0x1F).astype(np.int16)
    r2_5 = np.clip(r1_5 + s3((hi >> 24) & 7), 0, 31)
    g1_5 = ((hi >> 19) & 0x1F).astype(np.int16)
    g2_5 = np.clip(g1_5 + s3((hi >> 16) & 7), 0, 31)
    b1_5 = ((hi >> 11) & 0x1F).astype(np.int16)
    b2_5 = np.clip(b1_5 + s3((hi >> 8) & 7), 0, 31)
    r1_d = (r1_5 << 3) | (r1_5 >> 2)
    r2_d = (r2_5 << 3) | (r2_5 >> 2)
    g1_d = (g1_5 << 3) | (g1_5 >> 2)
    g2_d = (g2_5 << 3) | (g2_5 >> 2)
    b1_d = (b1_5 << 3) | (b1_5 >> 2)
    b2_d = (b2_5 << 3) | (b2_5 >> 2)

    c1 = np.stack(
        [np.where(diff, r1_d, r1_i), np.where(diff, g1_d, g1_i), np.where(diff, b1_d, b1_i)],
        axis=-1,
    ).astype(np.int16)
    c2 = np.stack(
        [np.where(diff, r2_d, r2_i), np.where(diff, g2_d, g2_i), np.where(diff, b2_d, b2_i)],
        axis=-1,
    ).astype(np.int16)
    t1 = ((hi >> 5) & 7).astype(np.int32)
    t2 = ((hi >> 2) & 7).astype(np.int32)

    out = np.empty((h // 4, w // 4, 4, 4, 3), dtype=np.uint8)
    for x in range(4):
        for y in range(4):
            k = x * 4 + y
            p_idx = (((lo >> (k + 16)) & 1) << 1) | ((lo >> k) & 1)
            is_sub2 = np.where(flip, y >= 2, x >= 2)
            base = np.where(is_sub2[..., None], c2, c1)
            tbl = np.where(is_sub2, t2, t1)
            out[:, :, y, x, :] = np.clip(base + ETC1_MOD_TABLES[tbl, p_idx][..., None], 0, 255).astype(np.uint8)
    return out.transpose(0, 2, 1, 3, 4).reshape(h, w, 3)


def encode_pkm_512(img: np.ndarray) -> bytes:
    h, w, _ = img.shape
    blks = img.reshape(h // 4, 4, w // 4, 4, 3).transpose(0, 2, 1, 3, 4).astype(np.int16)
    s1 = blks[:, :, :, :2, :]
    s2 = blks[:, :, :, 2:, :]
    c1_4 = np.clip((s1.mean(axis=(2, 3)) + 8) // 17, 0, 15).astype(np.uint32)
    c2_4 = np.clip((s2.mean(axis=(2, 3)) + 8) // 17, 0, 15).astype(np.uint32)
    b1 = (c1_4 * 17).astype(np.int16)[:, :, None, None, :]
    b2 = (c2_4 * 17).astype(np.int16)[:, :, None, None, :]
    l1 = (s1 - b1).sum(axis=-1) // 3
    l2 = (s2 - b2).sum(axis=-1) // 3
    bins = np.array([12, 23, 35, 51, 70, 93, 140], dtype=np.int16)
    t1 = np.digitize(np.abs(l1).max(axis=(2, 3)), bins).astype(np.uint32)
    t2 = np.digitize(np.abs(l2).max(axis=(2, 3)), bins).astype(np.uint32)

    hi = (
        (c1_4[..., 0] << 28)
        | (c2_4[..., 0] << 24)
        | (c1_4[..., 1] << 20)
        | (c2_4[..., 1] << 16)
        | (c1_4[..., 2] << 12)
        | (c2_4[..., 2] << 8)
        | (t1 << 5)
        | (t2 << 2)
    )
    lo = np.zeros_like(hi)
    for lum, tbl, x_off in ((l1, t1, 0), (l2, t2, 2)):
        mt = ETC1_MOD_TABLES[tbl]
        for lx in range(2):
            x = x_off + lx
            for y in range(4):
                k = x * 4 + y
                val = lum[:, :, y, lx][..., None]
                idx = np.argmin(np.abs(mt - val), axis=-1).astype(np.uint32)
                lo |= (((idx >> 1) & 1) << (k + 16)) | ((idx & 1) << k)
    words = ((hi.astype(np.uint64) << 32) | lo.astype(np.uint64)).astype(">u8")
    return b"PKM 10\x00\x00" + struct.pack(">HHHH", w, h, w, h) + words.tobytes()


def hex_neighbor(x: int, y: int, d: int) -> tuple[int, int]:
    """Odd-q / even-q Purgatory hex neighbor matching ew 0x0179c000 (0=N,1=NE,2=SE,3=S,4=SW,5=NW)."""
    odd = x & 1
    if d == 0:
        return x, y - 1
    if d == 1:
        return x + 1, y - 1 + odd
    if d == 2:
        return x + 1, y + odd
    if d == 3:
        return x, y + 1
    if d == 4:
        return x - 1, y + odd
    return x - 1, y - 1 + odd


def feats(la: float, lo: float) -> np.ndarray:
    return np.array([1.0, lo, la, lo * lo, lo * la, la * la, lo**3, lo * lo * la, lo * la * la, la**3])


# Verified stock R09 reference cities (x91, y91, lat, lon, name) excluding the 4 eastern proxy cities
STOCK_REF_CITIES = [
    ("里斯本", "Iberia", 38.72, -9.14, 5, 68),
    ("马拉喀什", "Africa", 31.63, -7.98, 2, 95),
    ("阿泽穆尔", "Africa", 33.29, -8.34, 2, 91),
    ("塞维利亚", "Iberia", 37.39, -5.98, 13, 73),
    ("马德里/托莱多", "Iberia", 39.86, -4.02, 20, 65),
    ("巴塞罗那/塔拉科", "Iberia", 41.39, 2.17, 38, 59),
    ("伦敦", "Britain", 51.51, -0.13, 45, 22),
    ("阿伯丁", "Britain", 57.15, -2.09, 44, 1),
    ("珀斯", "Britain", 56.39, -3.43, 39, 3),
    ("都柏林", "Hibernia", 53.35, -6.26, 29, 14),
    ("巴黎", "Gaul", 48.86, 2.35, 51, 31),
    ("波尔多", "Gaul", 44.84, -0.58, 41, 45),
    ("马赛/马萨利亚", "Gaul", 43.30, 5.37, 59, 52),
    ("科隆", "Germania", 50.94, 6.96, 65, 24),
    ("斯德哥尔摩", "Scandinavia", 59.33, 18.07, 89, 2),
    ("里加", "Baltic", 56.95, 24.11, 108, 5),
    ("大诺夫哥罗德", "Rus", 58.52, 31.27, 131, 2),
    ("米兰", "Italy", 45.46, 9.19, 71, 45),
    ("拉文纳", "Italy", 44.42, 12.20, 80, 49),
    ("罗马", "Italy", 41.90, 12.50, 81, 58),
    ("那不勒斯", "Italy", 40.85, 14.27, 86, 62),
    ("叙拉古", "Sicily", 37.07, 15.29, 89, 76),
    ("迦太基/突尼斯", "Africa", 36.85, 10.32, 74, 77),
    ("维也纳/卡农图姆", "Danube", 48.12, 16.86, 92, 38),
    ("塞韦林", "Danube", 44.63, 22.66, 117, 51),
    ("雅典", "Greece", 37.98, 23.73, 121, 74),
    ("斯巴达", "Greece", 37.07, 22.43, 117, 77),
    ("伊利昂/特洛伊", "Anatolia", 39.96, 26.24, 129, 67),
    ("君士坦丁堡", "Thrace", 41.01, 28.98, 138, 63),
    ("克诺索斯/克里特", "Aegean", 35.30, 25.16, 126, 84),
    ("罗得岛", "Aegean", 36.44, 28.22, 136, 79),
    ("安卡拉", "Anatolia", 39.93, 32.86, 152, 67),
    ("塔尔苏斯", "Anatolia", 36.92, 34.90, 161, 78),
    ("特拉佩祖斯", "Anatolia", 41.00, 39.72, 180, 62),
    ("卡法", "Crimea", 45.03, 35.38, 161, 45),
    ("安条克", "Levant", 36.20, 36.16, 167, 81),
    ("大马士革", "Levant", 33.51, 36.29, 168, 91),
    ("耶路撒冷", "Levant", 31.77, 35.21, 164, 97),
    ("佩特拉", "Arabia", 30.33, 35.44, 165, 102),
    ("亚历山大里亚", "Egypt", 31.20, 29.92, 145, 99),
    ("开罗/孟菲斯", "Egypt", 30.04, 31.24, 150, 104),
    ("底比斯(埃及)", "Egypt", 25.70, 32.64, 156, 118),
    ("敦古拉", "Nubia", 19.17, 30.47, 162, 131),
    ("阿杜瓦", "Aksum", 14.16, 38.90, 171, 136),
    ("提格雷", "Aksum", 14.30, 38.50, 167, 135),
    ("萨那", "Arabia", 15.37, 44.19, 221, 134),
    ("摩苏尔/尼尼微", "Mesopotamia", 36.34, 43.13, 198, 79),
    ("巴格达/泰西封", "Mesopotamia", 33.09, 44.58, 231, 94),
    ("巴士拉/卡拉克斯", "Mesopotamia", 30.51, 47.78, 227, 95),
    ("巴库", "Caucasus", 40.41, 49.87, 225, 63),
    ("杰尔宾特", "Caucasus", 42.06, 48.29, 216, 51),
    ("哈吉塔尔罕", "Steppe", 46.35, 48.03, 216, 35),
    ("加兹温", "Iran", 36.27, 50.00, 234, 80),
    ("库姆", "Iran", 34.64, 50.88, 234, 86),
    ("舒什塔尔/苏萨", "Iran", 32.05, 48.85, 234, 92),
    ("麦纳麦", "Gulf", 26.22, 50.59, 237, 108),
]

# Classical G01–G07 cities (name, gap_id, lat, lon, world92_x, world92_y, battle_cityname_id)
EXT_CLASSICAL_CITIES = [
    ("帕萨尔加德", "G01", 30.19, 53.17, 251, 106, 29001),
    ("波斯波利斯", "G01", 29.93, 52.89, 250, 107, 29002),
    ("安善", "G01", 30.01, 52.41, 247, 107, 29003),
    ("伊什塔克尔", "G01", 29.98, 52.91, 251, 108, 29004),
    ("卡尔马尼亚/克尔曼", "G01", 30.28, 57.08, 271, 107, 29005),
    ("哈尔莫齐亚", "G01", 27.18, 56.27, 267, 119, 29006),
    ("米底拉盖", "G02", 35.59, 51.44, 241, 88, 29007),
    ("赫卡通皮洛斯", "G02", 36.16, 54.37, 253, 86, 29008),
    ("扎德拉卡塔/赫卡尼亚", "G02", 36.84, 54.43, 254, 83, 29009),
    ("尼萨", "G02", 38.00, 58.20, 271, 83, 29010),
    ("木鹿/马尔吉亚纳", "G02", 37.66, 62.19, 292, 88, 29011),
    ("巴克特拉", "G03", 36.76, 66.90, 319, 98, 29012),
    ("马拉坎达", "G03", 39.67, 66.99, 319, 88, 29013),
    ("极远亚历山大里亚", "G03", 40.28, 69.62, 333, 88, 29014),
    ("诺塔卡", "G03", 38.86, 65.79, 312, 91, 29015),
    ("阿奥尔诺斯(巴克特里亚)", "G03", 36.71, 67.69, 323, 99, 29016),
    ("阿里亚亚历山大里亚/赫拉特", "G04", 34.34, 62.20, 294, 101, 29017),
    ("法拉/德兰吉亚纳", "G04", 32.37, 62.12, 294, 108, 29018),
    ("阿拉霍西亚亚历山大里亚/坎大哈", "G04", 31.61, 65.71, 315, 113, 29019),
    ("高加索亚历山大里亚/喀布尔", "G04", 34.99, 69.17, 332, 104, 29020),
    ("普拉/格德罗西亚", "G04", 27.20, 60.68, 291, 123, 29021),
    ("塔克西拉", "G05", 33.75, 72.79, 355, 115, 29022),
    ("尼凯亚/海达斯佩斯", "G05", 32.93, 73.73, 361, 119, 29023),
    ("布凯法拉", "G05", 32.93, 73.58, 359, 119, 29024),
    ("希帕西斯祭坛", "G05", 31.52, 75.30, 369, 126, 29025),
    ("帕塔拉", "G05", 24.75, 67.92, 332, 138, 29026),
    ("马里湾/因弗内斯", "G06", 57.48, -4.22, 39, 7, 29027),
    ("格劳庇乌山", "G06", 57.29, -2.38, 43, 7, 29028),
    ("奥克尼/奥尔卡德斯", "G06", 58.98, -2.96, 43, 3, 29029),
    ("阿克苏姆都城", "G07", 14.13, 38.72, 173, 145, 29030),
    ("阿杜利斯港", "G07", 15.26, 39.66, 180, 143, 29031),
    ("奥凯利斯/曼德海峡", "G07", 12.72, 43.47, 207, 147, 29032),
]

# New classical Latin province labels for G01–G07 (libName, uppercase spelling, world92_x, world92_y, angle_deg)
NEW_REGION_LABELS = [
    ("persis", "PERSIS", 248, 108, 18.0),
    ("carmania", "CARMANIA", 268, 110, 12.0),
    ("hyrcania", "HYRCANIA", 252, 82, -8.0),
    ("margiana", "MARGIANA", 285, 84, -4.0),
    ("bactriana", "BACTRIANA", 316, 97, -6.0),
    ("sogdiana", "SOGDIANA", 318, 84, -5.0),
    ("arachosia", "ARACHOSIA", 308, 112, -10.0),
    ("gedrosia", "GEDROSIA", 290, 124, 6.0),
    ("gandhara", "GANDHARA", 346, 108, 15.0),
    ("india", "INDIA", 354, 126, 22.0),
    ("orcades", "ORCADES", 42, 2, -6.0),
    ("aethiopia", "AETHIOPIA", 171, 147, 0.0),
]

# Verified stock H/M Roman serif glyph BMTI indices in stock:assets/maptext.bin
ROMAN_SERIF_GLYPH_BMTI = {
    "A": 148,  # H1
    "B": 182,  # M7
    "C": 158,  # H12
    "D": 159,  # H13
    "E": 160,  # H14
    "G": 175,  # M0
    "H": 188,  # M16
    "I": 161,  # H17
    "L": 149,  # H2
    "M": 166,  # H111
    "N": 150,  # H3
    "O": 151,  # H4
    "P": 178,  # M3
    "R": 152,  # H6
    "S": 153,  # H7
    "T": 155,  # H9
    "U": 156,  # H10
    "Y": 187,  # M14
}


def fit_new_polynomial(l01_deliver: Path) -> tuple[dict, list[dict]]:
    """Fit 10-term cubic polynomial `feats(la, lo) -> (x92, y92)` and inverse `(x92, y92) -> (la, lo)`."""
    pts: list[tuple[str, str, float, float, float, float]] = []
    for name, reg, la, lo, x91, y91 in STOCK_REF_CITIES:
        pts.append((name, f"stock:{reg}", la, lo, float(x91 + DX_OFF), float(y91 + DY_OFF)))

    k07x_p = l01_deliver / "K07x_扩展区地点.csv"
    if k07x_p.is_file():
        seen_names = set()
        with k07x_p.open(encoding="utf-8-sig") as f:
            for r in csv.DictReader(f):
                nm = (r.get("古名") or r.get("地名键（battle_cityname_N）") or "").strip()
                if not nm or nm in seen_names:
                    continue
                try:
                    la = float(r["纬度"] if "纬度" in r else r["史实纬度"])
                    lo = float(r["经度"] if "经度" in r else r["史实经度"])
                    if "世界x" in r and "世界y" in r:
                        wx, wy = float(r["世界x"]), float(r["世界y"])
                    else:
                        gid = int(float(r["世界格号"]))
                        wx, wy = float(gid % W92), float(gid // W92)
                except Exception:
                    continue
                seen_names.add(nm)
                pts.append((nm, "K07x", la, lo, wx, wy))
    else:
        for name, gap, la, lo, wx, wy, _cid in EXT_CLASSICAL_CITIES:
            pts.append((name, gap, la, lo, float(wx), float(wy)))

    A = np.vstack([feats(la, lo) for _, _, la, lo, _, _ in pts])
    bx = np.array([wx for *_, wx, _ in pts], dtype=np.float64)
    by = np.array([wy for *_, _, wy in pts], dtype=np.float64)
    cx, *_ = np.linalg.lstsq(A, bx, rcond=None)
    cy, *_ = np.linalg.lstsq(A, by, rcond=None)

    # Inverse polynomial feats(y_norm, x_norm) in same 10-term form as stock fit.json
    B = np.vstack([feats(wy, wx) for *_, wx, wy in pts])
    bla = np.array([la for _, _, la, _, _, _ in pts], dtype=np.float64)
    blo = np.array([lo for _, _, _, lo, _, _ in pts], dtype=np.float64)
    cla, *_ = np.linalg.lstsq(B, bla, rcond=None)
    clo, *_ = np.linalg.lstsq(B, blo, rcond=None)

    px = A @ cx
    py = A @ cy
    rms_x = float(np.sqrt(np.mean((px - bx) ** 2)))
    rms_y = float(np.sqrt(np.mean((py - by) ** 2)))

    residuals: list[dict] = []
    for idx, (name, reg, la, lo, wx, wy) in enumerate(pts):
        dx = float(px[idx] - wx)
        dy = float(py[idx] - wy)
        residuals.append(
            {
                "地点": name,
                "分区": reg,
                "纬度": round(la, 4),
                "经度": round(lo, 4),
                "世界x": int(round(wx)),
                "世界y": int(round(wy)),
                "拟合x": round(float(px[idx]), 2),
                "拟合y": round(float(py[idx]), 2),
                "残差dx": round(dx, 2),
                "残差dy": round(dy, 2),
                "残差距离(格)": round(math.hypot(dx, dy), 2),
            }
        )

    def inv_corner(x: float, y: float) -> list[float]:
        fv = feats(y, x)
        return [round(float(fv @ cla), 1), round(float(fv @ clo), 1)]

    fit_obj = {
        "cx": [float(v) for v in cx],
        "cy": [float(v) for v in cy],
        "cla": [float(v) for v in cla],
        "clo": [float(v) for v in clo],
        "map_id": 92,
        "mapw": W92,
        "maph": H92,
        "stock_offset": {"dx": DX_OFF, "dy": DY_OFF},
        "corners": {
            "NW(0,0)": inv_corner(0, 0),
            f"NE({W92-1},0)": inv_corner(W92 - 1, 0),
            f"SW(0,{H92-1})": inv_corner(0, H92 - 1),
            f"SE({W92-1},{H92-1})": inv_corner(W92 - 1, H92 - 1),
        },
        "rms": [rms_x, rms_y],
        "n": len(pts),
    }
    return fit_obj, residuals


def build_world92_bin(stock_w91_bytes: bytes, l01_deliver: Path) -> tuple[bytes, dict]:
    """Construct `world92.bin` (`YSAE` v4, 375x151) preserving stock `[0..238, 0..136]` byte-identically at `[0..238, 8..144]`."""
    magic, ver, sw, sh = struct.unpack_from("<4s3i", stock_w91_bytes, 0)
    assert magic == b"YSAE" and ver == 4 and (sw, sh) == (W91, H91)
    n91 = W91 * H91
    s_main = np.frombuffer(stock_w91_bytes, dtype=np.uint8, offset=16, count=n91 * 16).reshape(H91, W91, 16)
    s_trail = np.frombuffer(stock_w91_bytes, dtype="<u2", offset=16 + n91 * 16, count=n91).reshape(H91, W91)

    # Index valid stock 4-byte layer0 & layer1 tuples by terrain_id so every new cell uses authentic sprite indices
    l0_exemplars: dict[int, np.ndarray] = {}
    l1_exemplars: dict[int, np.ndarray] = {}
    for y in range(H91):
        for x in range(W91):
            rec = s_main[y, x]
            t0 = int(rec[0])
            if t0 not in l0_exemplars:
                l0_exemplars[t0] = rec[0:4].copy()
            t1 = int(rec[4])
            if t1 != 63 and t1 not in l1_exemplars:
                l1_exemplars[t1] = rec[4:8].copy()

    plain_l0 = l0_exemplars.get(0, np.array([0, 0, 0, 0], dtype=np.uint8))
    sea_l0 = l0_exemplars.get(1, np.array([1, 0, 0, 0], dtype=np.uint8))
    desert_l0 = l0_exemplars.get(2, plain_l0)
    snow_l0 = l0_exemplars.get(3, plain_l0)
    none_ov = np.array([63, 255, 0, 0], dtype=np.uint8)
    hill_ov = next((l1_exemplars[k] for k in (12, 13, 14, 10, 11, 8) if k in l1_exemplars), none_ov)
    mtn_ov = next((l1_exemplars[k] for k in (16, 17, 15, 18, 19, 20) if k in l1_exemplars), hill_ov)
    forest_ov = next((l1_exemplars[k] for k in (6, 7, 5, 4, 9) if k in l1_exemplars), none_ov)

    out_main = np.zeros((H92, W92, 16), dtype=np.uint8)
    out_trail = np.full((H92, W92), 0xFFFF, dtype="<u2")

    # 1. Copy stock [0..238, 0..136] -> [0..238, 8..144] byte-identically
    out_main[DY_OFF : DY_OFF + H91, DX_OFF : DX_OFF + W91, :] = s_main
    out_trail[DY_OFF : DY_OFF + H91, DX_OFF : DX_OFF + W91] = s_trail

    def is_stock_cell(x: int, y: int) -> bool:
        return (DX_OFF <= x < DX_OFF + W91) and (DY_OFF <= y < DY_OFF + H91)

    def make_rec(base_t: int, ov1_t: int = 63, ov2_t: int = 63, road: bool = False, river_mask: int = 0) -> np.ndarray:
        r = np.zeros(16, dtype=np.uint8)
        if base_t in l0_exemplars:
            r[0:4] = l0_exemplars[base_t]
        elif base_t == 1:
            r[0:4] = sea_l0
        elif base_t == 2:
            r[0:4] = desert_l0
        elif base_t == 3:
            r[0:4] = snow_l0
        else:
            r[0:4] = plain_l0
        r[4:8] = l1_exemplars.get(ov1_t, mtn_ov if ov1_t in (15, 16, 17, 18) else (hill_ov if ov1_t in (10, 11, 12, 13, 14) else (forest_ov if ov1_t in (4, 5, 6, 7) else none_ov))) if ov1_t != 63 else none_ov
        r[8:12] = l1_exemplars.get(ov2_t, none_ov) if ov2_t != 63 else none_ov
        if road:
            r[12] = 57
        r[14] = river_mask & 0x3F
        r[15] = 0
        return r

    # 2. North margin y = 0..7 (G06 Northern Caledonia & Orcades + seamless continuation of stock row y_new=8)
    for y in range(0, DY_OFF):
        for x in range(0, W91):
            # Within 3 hexes of seam y=8, extrapolate stock border y=8 smoothly; put Caledonia & Orcades at x=34..46
            border_rec = s_main[0, x]
            border_is_sea = int(border_rec[0]) == 1
            if 35 <= x <= 45 and y >= 5:
                # Northern Caledonian Highlands (Inverness / Moray Firth / Mons Graupius)
                ov = int(mtn_ov[0]) if (37 <= x <= 41 and y == 6) else (int(hill_ov[0]) if x <= 43 else 63)
                out_main[y, x] = make_rec(0, ov)
            elif 42 <= x <= 44 and 2 <= y <= 3:
                # Orcades (Orkney Islands)
                out_main[y, x] = make_rec(0, int(hill_ov[0]) if x == 43 else 63)
            elif not border_is_sea and y >= 5 and (85 <= x <= 145):
                # Fenno-Scandian & North Russian taiga/tundra edge continuity (3 rows north of y=8)
                out_main[y, x] = border_rec.copy()
                out_main[y, x, 14] = 0
                out_main[y, x, 15] = 0
            else:
                out_main[y, x] = make_rec(1)

    # 3. South margin y = 145..150 (G07 Aksumite Highlands, Bab-el-Mandeb Strait, Gulf of Aden & Arabian South)
    for y in range(DY_OFF + H91, H92):
        for x in range(0, W91):
            border_rec = s_main[H91 - 1, x]
            if x < 160:
                # Saharan / Sudanese interior continuing y_new=144
                out_main[y, x] = border_rec.copy()
                out_main[y, x, 14] = 0
            elif 160 <= x <= 192:
                # Aksumite Highlands (G07: Aksum, Yeha, Adulis coast)
                is_highland = (166 <= x <= 186) and (y <= 149)
                out_main[y, x] = make_rec(0 if is_highland else 2, int(mtn_ov[0]) if (170 <= x <= 180 and y <= 148) else int(hill_ov[0]))
            elif 193 <= x <= 207:
                # Southern Red Sea & Bab-el-Mandeb Strait
                if (y <= 146 and x <= 195) or (y >= 149 and x <= 202):
                    out_main[y, x] = make_rec(2, int(hill_ov[0]))  # Horn of Africa / Afar coast
                else:
                    out_main[y, x] = make_rec(1)
            else:
                # Yemen / Hadramaut coast (y=145..146) opening into Gulf of Aden (y=147..150)
                if y <= 146 and x <= 234:
                    out_main[y, x] = make_rec(2, int(hill_ov[0]) if x <= 226 else 63)
                else:
                    out_main[y, x] = make_rec(1)

    # 4. Eastern extension x = 239..374, y = 0..150 (G01 Persis/Carmania, G02 Parthia/Margiana, G03 Bactria/Sogdiana, G04 Aria/Arachosia/Gedrosia, G05 Gandhara/Punjab/Indus)
    for y in range(0, H92):
        # Reference seam cell at x = 238 (clamped to 8..144) for smooth 3-hex seam continuity!
        seam_y = min(max(y, DY_OFF), DY_OFF + H91 - 1)
        seam_rec = out_main[seam_y, W91 - 1]
        seam_sea = int(seam_rec[0]) == 1
        for x in range(W91, W92):
            dx_seam = x - (W91 - 1)
            # Determine sea bodies first:
            # (a) East Caspian Sea continuation (stock x=238 is Caspian sea around y_new=58..78)
            in_east_caspian = seam_sea and (54 <= y <= 80) and (dx_seam <= max(2, 11 - abs(y - 67)))
            # (b) Persian Gulf -> Strait of Hormuz -> Gulf of Oman -> Arabian Sea -> Indus Delta
            gulf_north_coast = (
                111 + (x - 239) * 0.28
                if x <= 268
                else (119 + (x - 268) * 0.25 if x <= 315 else 131 + (x - 315) * 0.30)
            )
            gulf_south_coast = 123 + (x - 239) * 0.35 if x <= 268 else 155
            in_persian_gulf_or_arabian_sea = (
                (x <= 268 and gulf_north_coast <= y <= gulf_south_coast)
                or (x > 268 and y >= gulf_north_coast)
            )
            if dx_seam <= 3 and seam_sea and (105 <= y <= 124):
                in_persian_gulf_or_arabian_sea = True
            if dx_seam <= 3 and (not seam_sea) and (105 <= y <= 124) and x <= 241:
                in_persian_gulf_or_arabian_sea = False

            if in_east_caspian or in_persian_gulf_or_arabian_sea:
                out_main[y, x] = make_rec(1)
                continue

            # Land biomes across G01..G05:
            if y < 38:
                # Northern Steppe / Ural-Siberian forest-steppe
                out_main[y, x] = make_rec(3 if y < 16 else 0, int(forest_ov[0]) if (y < 28 and (x + y) % 3 == 0) else 63)
            elif 38 <= y < 74:
                # Kazakh / Khwarezm / Transoxiana Steppe & Kyzylkum Desert
                is_desert = (260 <= x <= 315) and (54 <= y <= 76)
                out_main[y, x] = make_rec(2 if is_desert else 0)
            elif 74 <= y < 104:
                # G02 Hyrcania/Parthia/Margiana (x=239..298) & G03 Bactriana/Sogdiana/Pamir (x=299..374)
                if 242 <= x <= 262 and 78 <= y <= 84:
                    out_main[y, x] = make_rec(0, int(forest_ov[0]))  # Hyrcanian Caspian forest & Elburz
                elif 266 <= x <= 290 and 74 <= y <= 84:
                    out_main[y, x] = make_rec(2)  # Karakum desert
                elif x >= 334 and y <= 98:
                    out_main[y, x] = make_rec(0, int(mtn_ov[0]))  # Pamir / Tien Shan
                elif 304 <= x <= 333 and 84 <= y <= 100:
                    out_main[y, x] = make_rec(0, int(hill_ov[0]) if (x + y) % 5 == 0 else 63)  # Sogdiana & Bactria plains
                else:
                    out_main[y, x] = make_rec(0, int(hill_ov[0]) if (x + y) % 4 == 0 else 63)
            else:
                # y >= 104: G01 Persis/Carmania, G04 Aria/Arachosia/Gedrosia/Hindu Kush, G05 Gandhara/Punjab/Indus
                if 239 <= x <= 264 and 98 <= y <= 112:
                    # Zagros & Persis plateau (Persepolis/Pasargadae valley open at 247..253, 105..109)
                    in_persepolis_basin = (247 <= x <= 253) and (105 <= y <= 109)
                    out_main[y, x] = make_rec(0, 63 if in_persepolis_basin else int(hill_ov[0]))
                elif 312 <= x <= 344 and 99 <= y <= 108:
                    # Hindu Kush / Paropamisadae mountains (Kabul pass open at 330..333, 104)
                    in_kabul_pass = (330 <= x <= 333) and (y == 104)
                    out_main[y, x] = make_rec(0, int(hill_ov[0]) if in_kabul_pass else int(mtn_ov[0]))
                elif 265 <= x <= 318 and y >= 112:
                    # Carmanian & Gedrosian desert
                    out_main[y, x] = make_rec(2, int(hill_ov[0]) if (x + y) % 6 == 0 else 63)
                elif x >= 325:
                    # G05 Indus & Punjab alluvial plains (Gandhara / Taxila / Hydaspes / Hyphasis / Patala)
                    is_thar_desert = (x >= 346 and y >= 132)
                    out_main[y, x] = make_rec(2 if is_thar_desert else 0, int(forest_ov[0]) if (352 <= x <= 366 and 113 <= y <= 122 and (x + y) % 4 == 0) else 63)
                else:
                    out_main[y, x] = make_rec(0, int(hill_ov[0]) if (x + y) % 5 == 0 else 63)

            # Within 2 hexes of x=238 land seam, blend base terrain type for 3-hex seam continuity
            if dx_seam <= 2 and (not seam_sea) and int(out_main[y, x, 0]) != 1:
                out_main[y, x, 0:4] = seam_rec[0:4]

    # 5. Carve major classical rivers (6-bit reciprocal river-edge masks at +14) & Royal/Silk/Indus roads (57 at +12)
    def add_river_polyline(waypoints: list[tuple[int, int]]) -> None:
        cells: list[tuple[int, int]] = []
        for (x0, y0), (x1, y1) in zip(waypoints, waypoints[1:]):
            steps = max(abs(x1 - x0), abs(y1 - y0), 1)
            for s in range(steps + 1):
                cx = int(round(x0 + (x1 - x0) * s / steps))
                cy = int(round(y0 + (y1 - y0) * s / steps))
                if 0 <= cx < W92 and 0 <= cy < H92 and not is_stock_cell(cx, cy):
                    if not cells or cells[-1] != (cx, cy):
                        cells.append((cx, cy))
        for cx, cy in cells:
            if int(out_main[cy, cx, 0]) == 1:
                continue
            # Mark east/south banks as river edge (dirs 1, 2, 3) with reciprocal bits on neighbor
            for d in (1, 2):
                nx, ny = hex_neighbor(cx, cy, d)
                if 0 <= nx < W92 and 0 <= ny < H92 and not is_stock_cell(nx, ny) and int(out_main[ny, nx, 0]) != 1:
                    out_main[cy, cx, 14] |= 1 << d
                    out_main[ny, nx, 14] |= 1 << ((d + 3) % 6)

    # Oxus (Amu Darya), Jaxartes (Syr Darya), Murghab (Margiana), Helmand, Indus, Hydaspes (Jhelum), Hyphasis (Beas)
    add_river_polyline([(336, 98), (319, 96), (302, 88), (288, 76), (278, 66)])  # Oxus
    add_river_polyline([(342, 88), (333, 87), (316, 80), (298, 70)])  # Jaxartes
    add_river_polyline([(300, 98), (292, 88), (288, 82)])  # Murghab
    add_river_polyline([(315, 110), (296, 111), (284, 112)])  # Helmand
    add_river_polyline([(352, 106), (348, 116), (342, 126), (335, 134), (332, 139)])  # Indus mainstem
    add_river_polyline([(362, 112), (360, 119), (353, 124), (344, 127)])  # Hydaspes -> Indus
    add_river_polyline([(371, 120), (369, 126), (360, 129), (346, 130)])  # Hyphasis -> Indus

    def add_road_polyline(waypoints: list[tuple[int, int]]) -> None:
        for (x0, y0), (x1, y1) in zip(waypoints, waypoints[1:]):
            steps = max(abs(x1 - x0), abs(y1 - y0), 1)
            for s in range(steps + 1):
                cx = int(round(x0 + (x1 - x0) * s / steps))
                cy = int(round(y0 + (y1 - y0) * s / steps))
                if 0 <= cx < W92 and 0 <= cy < H92 and not is_stock_cell(cx, cy):
                    if int(out_main[cy, cx, 0]) != 1:
                        out_main[cy, cx, 12] = 57

    # Royal Road -> Persepolis -> Carmania; Khorasan Road -> Bactra -> Maracanda; Southern Route -> Kandahar -> Kabul -> Taxila -> Hydaspes
    add_road_polyline([(239, 98), (247, 106), (251, 107), (271, 107), (291, 123)])
    add_road_polyline([(239, 88), (253, 86), (271, 83), (292, 88), (319, 98), (319, 88), (333, 88)])
    add_road_polyline([(292, 88), (294, 101), (315, 113), (332, 104), (355, 115), (361, 119), (369, 126)])
    add_road_polyline([(355, 115), (342, 126), (332, 138)])

    # Ensure every classical G01–G07 landmark city cell is passable land (not sea or impassable cliff)
    for _nm, _gap, _la, _lo, wx, wy, _cid in EXT_CLASSICAL_CITIES:
        if 0 <= wx < W92 and 0 <= wy < H92 and not is_stock_cell(wx, wy):
            if int(out_main[wy, wx, 0]) == 1:
                out_main[wy, wx] = make_rec(0)
            out_main[wy, wx, 15] = 0

    # 6. If Gemini 08 `K09x_扩展区逐格地图.csv` is present, overlay every row verbatim!
    k09x_rows = 0
    k09x_p = l01_deliver / "K09x_扩展区逐格地图.csv"
    if k09x_p.is_file():
        with k09x_p.open(encoding="utf-8-sig") as f:
            for r in csv.DictReader(f):
                try:
                    wx = int(float(r["世界x"]))
                    wy = int(float(r["世界y"]))
                except Exception:
                    continue
                if not (0 <= wx < W92 and 0 <= wy < H92) or is_stock_cell(wx, wy):
                    continue
                b0 = int(float(r.get("底层地形码", 0) or 0))
                ov1 = int(float(r.get("叠加层1码", r.get("叠加层1码（63=无）", 63)) or 63))
                ov2 = int(float(r.get("叠加层2码", r.get("叠加层2码（63=无）", 63)) or 63))
                road_v = str(r.get("道路", r.get("道路（0/1）", "0"))).strip() in ("1", "57", "是")
                rmask_s = str(r.get("河流边", r.get("河流边（N,NE,SE,S,SW,NW 六位 0/1）", "0"))).strip()
                rmask = 0
                bits = [c for c in rmask_s if c in ("0", "1")]
                if len(bits) == 6:
                    for bi, bc in enumerate(bits):
                        if bc == "1":
                            rmask |= 1 << bi
                elif rmask_s.isdigit():
                    rmask = int(rmask_s) & 0x3F
                out_main[wy, wx] = make_rec(b0, ov1, ov2, road=road_v, river_mask=rmask)
                k09x_rows += 1

    # 7. Verify stock sub-rectangle byte-for-byte identity before serializing
    assert np.array_equal(out_main[DY_OFF : DY_OFF + H91, DX_OFF : DX_OFF + W91, :], s_main)
    assert np.array_equal(out_trail[DY_OFF : DY_OFF + H91, DX_OFF : DX_OFF + W91], s_trail)

    hdr = struct.pack("<4s3i", b"YSAE", 4, W92, H92)
    blob = hdr + out_main.tobytes() + out_trail.tobytes()
    assert len(blob) == 16 + W92 * H92 * 18

    # Seam continuity metric: fraction of land/sea agreement across x=238|239, y=7|8, y=144|145
    east_match = sum(
        1 for y in range(DY_OFF, DY_OFF + H91) if (out_main[y, W91 - 1, 0] == 1) == (out_main[y, W91, 0] == 1)
    )
    north_match = sum(
        1 for x in range(0, W91) if (out_main[DY_OFF, x, 0] == 1) == (out_main[DY_OFF - 1, x, 0] == 1)
    )
    south_match = sum(
        1 for x in range(0, W91) if (out_main[DY_OFF + H91 - 1, x, 0] == 1) == (out_main[DY_OFF + H91, x, 0] == 1)
    )
    stats = {
        "k09x_rows_applied": k09x_rows,
        "east_seam_continuity": f"{east_match}/{H91}",
        "north_seam_continuity": f"{north_match}/{W91}",
        "south_seam_continuity": f"{south_match}/{W91}",
    }
    return blob, stats


def build_map92_tiles_and_watermask(
    stock_assets: Path,
    out_assets: Path,
    w92_blob: bytes,
    a01x_dir: Path | None = None,
) -> dict:
    """Generate `map92.bin`, `map92_hd.bin`, deduplicated `map/map92_*@2x.pkm`, `water92.png`, and low-res RGB canvas."""
    n92 = W92 * H92
    w92_main = np.frombuffer(w92_blob, dtype=np.uint8, offset=16, count=n92 * 16).reshape(H92, W92, 16)

    # 1. Build water92.png (5067 x 2408 RGBA, 1/4 of 20268 x 9632)
    wm_w, wm_h = round(PX_W92 / 4), round(PX_H92 / 4)  # 5067 x 2408
    stock_wm = np.asarray(Image.open(stock_assets / "ew7_visuals/maps/water91.png").convert("RGBA"))
    swm_h, swm_w, _ = stock_wm.shape  # 2200 x 3227

    # Cell-level sea mask upsampled smoothly for extended regions, then stock water91 pasted in exact stock window
    sea_cell = (w92_main[:, :, 0] == 1).astype(np.uint8) * 255
    sea_pil = Image.fromarray(sea_cell, mode="L").resize((wm_w, wm_h), Image.Resampling.BILINEAR)
    sea_pil = sea_pil.filter(ImageFilter.GaussianBlur(radius=1.6))
    wm_alpha = np.where(np.asarray(sea_pil) >= 120, np.asarray(sea_pil), 0).astype(np.uint8)
    y_wm_off = DY_OFF * 64 // 4  # 128
    wm_alpha[y_wm_off : y_wm_off + swm_h, 0 : min(swm_w, wm_w)] = stock_wm[:, : min(swm_w, wm_w), 3]
    wm_rgba = np.empty((wm_h, wm_w, 4), dtype=np.uint8)
    wm_rgba[..., :3] = 255
    wm_rgba[..., 3] = wm_alpha
    water92_path = out_assets / "ew7_visuals/maps/water92.png"
    water92_path.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(wm_rgba, "RGBA").save(water92_path, optimize=True)

    # 2. Prepare stock map91_hd.bin reader & sample real 128x128 biome texture swatches from stock map91 PKMs
    g91_hd = np.frombuffer((stock_assets / "map91_hd.bin").read_bytes(), dtype="<i4", offset=8).reshape(141, 209)
    pkm91_cache: dict[int, np.ndarray] = {}

    def get_stock91_subtile124(tid: int) -> np.ndarray:
        p_idx = (tid >> 4) + 1
        if p_idx not in pkm91_cache:
            if len(pkm91_cache) > 96:
                pkm91_cache.clear()
            pkm91_cache[p_idx] = decode_pkm_512((stock_assets / f"map/map91_{p_idx}@2x.pkm").read_bytes())
        sc = tid & 3
        sr = (tid >> 2) & 3
        u0, v0 = sc * 128 + 2, sr * 128 + 2
        return pkm91_cache[p_idx][v0 : v0 + 124, u0 : u0 + 124]

    def sample_stock_swatch(gx: int, gy: int, fallback_rgb: tuple[int, int, int]) -> np.ndarray:
        tid = int(g91_hd[min(max(gy, 0), 140), min(max(gx, 0), 208)])
        if tid >= 0:
            sub = get_stock91_subtile124(tid)
            return np.asarray(Image.fromarray(sub, "RGB").resize((256, 256), Image.Resampling.BICUBIC))
        arr = np.empty((256, 256, 3), dtype=np.uint8)
        arr[:] = fallback_rgb
        return arr

    # Authentic swatches sampled from stock map91 regions (Iran plateau, Mesopotamia plain, Arabia desert, Alps mountain, Forest, Steppe, North Atlantic Sea)
    sw_plain = sample_stock_swatch(165, 80, (176, 165, 126))
    sw_desert = sample_stock_swatch(185, 108, (204, 181, 134))
    sw_steppe = sample_stock_swatch(195, 38, (164, 158, 118))
    sw_tundra = sample_stock_swatch(125, 4, (186, 190, 182))
    sw_hill = sample_stock_swatch(200, 78, (158, 139, 104))
    sw_mtn = sample_stock_swatch(72, 43, (136, 123, 102))
    sw_forest = sample_stock_swatch(75, 25, (124, 138, 96))
    sw_sea = sample_stock_swatch(10, 2, (48, 80, 104))

    # Precompute a 1/8-HD-scale (5067 x 2408) smooth biome guidance map so extended regions have natural coastlines, rivers & roads
    guide_w, guide_h = wm_w, wm_h  # 1 px = 8 HD px (4 SD px)
    guide_rgb = np.zeros((guide_h, guide_w, 3), dtype=np.uint8)
    # Map each guide pixel (gx, gy) -> hex (hx, hy): SD x = 4*gx -> hx = int((4*gx - 18)/54), hy = int((4*gy - 32*(hx&1))/64)
    gx_arr = np.arange(guide_w, dtype=np.int32)[None, :]
    gy_arr = np.arange(guide_h, dtype=np.int32)[:, None]
    hx_arr = np.clip((gx_arr * 4 - 9) // 54, 0, W92 - 1)
    hy_arr = np.clip((gy_arr * 4 - (hx_arr & 1) * 32) // 64, 0, H92 - 1)

    cell_b0 = w92_main[hy_arr, hx_arr, 0]
    cell_ov1 = w92_main[hy_arr, hx_arr, 4]
    cell_road = w92_main[hy_arr, hx_arr, 12]
    cell_riv = w92_main[hy_arr, hx_arr, 14]

    ty_idx = (gy_arr * 3) & 255
    tx_idx = (gx_arr * 3) & 255

    guide_rgb[:] = sw_plain[ty_idx, tx_idx]
    m_des = cell_b0 == 2
    guide_rgb[m_des] = sw_desert[np.broadcast_to(ty_idx, cell_b0.shape)[m_des], np.broadcast_to(tx_idx, cell_b0.shape)[m_des]]
    m_snw = cell_b0 == 3
    guide_rgb[m_snw] = sw_tundra[np.broadcast_to(ty_idx, cell_b0.shape)[m_snw], np.broadcast_to(tx_idx, cell_b0.shape)[m_snw]]
    m_stp = (cell_b0 == 0) & (hy_arr < 68) & (hx_arr >= W91)
    guide_rgb[m_stp] = sw_steppe[np.broadcast_to(ty_idx, cell_b0.shape)[m_stp], np.broadcast_to(tx_idx, cell_b0.shape)[m_stp]]
    m_for = np.isin(cell_ov1, [4, 5, 6, 7, 9])
    guide_rgb[m_for] = sw_forest[np.broadcast_to(ty_idx, cell_b0.shape)[m_for], np.broadcast_to(tx_idx, cell_b0.shape)[m_for]]
    m_hil = np.isin(cell_ov1, [8, 10, 11, 12, 13, 14])
    guide_rgb[m_hil] = sw_hill[np.broadcast_to(ty_idx, cell_b0.shape)[m_hil], np.broadcast_to(tx_idx, cell_b0.shape)[m_hil]]
    m_mtn = np.isin(cell_ov1, [15, 16, 17, 18, 19, 20])
    guide_rgb[m_mtn] = sw_mtn[np.broadcast_to(ty_idx, cell_b0.shape)[m_mtn], np.broadcast_to(tx_idx, cell_b0.shape)[m_mtn]]
    m_sea = cell_b0 == 1
    guide_rgb[m_sea] = sw_sea[np.broadcast_to(ty_idx, cell_b0.shape)[m_sea], np.broadcast_to(tx_idx, cell_b0.shape)[m_sea]]

    # Smooth biome boundaries & coastlines, then draw crisp river lines & ancient road paths
    guide_pil = Image.fromarray(guide_rgb, "RGB").filter(ImageFilter.GaussianBlur(radius=2.2))
    g_draw = ImageDraw.Draw(guide_pil)
    for y in range(H92):
        for x in range(W92):
            if DX_OFF <= x < DX_OFF + W91 and DY_OFF <= y < DY_OFF + H91:
                continue
            cx_g = int((x * 54 + 36) / 4)
            cy_g = int((y * 64 + (x & 1) * 32 + 32) / 4)
            rm = int(w92_main[y, x, 14])
            if rm:
                for d in range(6):
                    if rm & (1 << d):
                        nx, ny = hex_neighbor(x, y, d)
                        mx_g = int(((x + nx) * 54 + 72) / 8)
                        my_g = int(((y * 64 + (x & 1) * 32) + (ny * 64 + (nx & 1) * 32) + 64) / 8)
                        g_draw.line([(cx_g, cy_g), (mx_g, my_g)], fill=(78, 112, 134), width=2)
            if int(w92_main[y, x, 12]) == 57:
                for d in (1, 2, 3):
                    nx, ny = hex_neighbor(x, y, d)
                    if 0 <= nx < W92 and 0 <= ny < H92 and int(w92_main[ny, nx, 12]) == 57:
                        nx_g = int((nx * 54 + 36) / 4)
                        ny_g = int((ny * 64 + (nx & 1) * 32 + 32) / 4)
                        g_draw.line([(cx_g, cy_g), (nx_g, ny_g)], fill=(142, 118, 84), width=1)
    guide_rgb = np.asarray(guide_pil)

    # Optional A01x PNG overlay if Gemini 08 A01x directory is supplied
    if a01x_dir and a01x_dir.is_dir():
        a01x_manifest = a01x_dir / "A01x_扩展区底图美术清单.csv"
        if a01x_manifest.is_file():
            with a01x_manifest.open(encoding="utf-8-sig") as f:
                for r in csv.DictReader(f):
                    fn = (r.get("文件名") or r.get("成品文件") or "").strip()
                    p_img = a01x_dir / fn
                    if fn and p_img.is_file():
                        try:
                            px0 = int(float(r.get("像素x", r.get("x", 0)))) // 4
                            py0 = int(float(r.get("像素y", r.get("y", 0)))) // 4
                            im_a = Image.open(p_img).convert("RGB")
                            im_s = im_a.resize((max(1, im_a.width // 4), max(1, im_a.height // 4)), Image.Resampling.BILINEAR)
                            arr_a = np.asarray(im_s)
                            h_a, w_a, _ = arr_a.shape
                            guide_rgb[py0 : min(guide_h, py0 + h_a), px0 : min(guide_w, px0 + w_a)] = arr_a[
                                : min(guide_h, py0 + h_a) - py0, : min(guide_w, px0 + w_a) - px0
                            ]
                        except Exception:
                            pass

    # Clean any stale map92_*@2x.pkm in out_assets/map before writing
    map_dir = out_assets / "map"
    map_dir.mkdir(parents=True, exist_ok=True)
    for old_p in map_dir.glob("map92_*@2x.pkm"):
        old_p.unlink()

    hd_w92, hd_h92 = PX_W92 * 2, PX_H92 * 2  # 40536 x 19264
    hd_w91, hd_h91 = PX_W91 * 2, PX_H91 * 2  # 25848 x 17472
    hd_y_off = DY_OFF * 64 * 2  # 1024 HD px

    grid_ids = np.full((GRID_ROWS92, GRID_COLS92), -1, dtype="<i4")
    dedup_map: dict[bytes, int] = {}
    unique_quads: list[np.ndarray] = []
    pkm_written = 0

    def flush_full_sheets(force_partial: bool = False) -> None:
        nonlocal pkm_written
        while len(unique_quads) - pkm_written * 16 >= 16 or (force_partial and pkm_written * 16 < len(unique_quads)):
            sheet_idx = pkm_written + 1
            sheet = np.zeros((512, 512, 3), dtype=np.uint8)
            base_q = pkm_written * 16
            rem = min(16, len(unique_quads) - base_q)
            for local_id in range(rem):
                sc = local_id & 3
                sr = (local_id >> 2) & 3
                sheet[sr * 128 : (sr + 1) * 128, sc * 128 : (sc + 1) * 128] = unique_quads[base_q + local_id]
            pkm_bytes = encode_pkm_512(sheet)
            (map_dir / f"map92_{sheet_idx}@2x.pkm").write_bytes(pkm_bytes)
            pkm_written += 1

    # Also accumulate a 1/16-HD-scale (2534 x 1204) composite RGB image directly from the actual generated grid for N3 renders!
    preview_w, preview_h = PX_W92 // 8, PX_H92 // 8
    preview_canvas = np.zeros((preview_h, preview_w, 3), dtype=np.uint8)

    # Precompute dilated land mask on sub-tile grid (327 x 156) so pure open-ocean sub-tiles outside stock map91 use -1 (map_pt.png)
    sub_has_land = np.zeros((GRID_ROWS92, GRID_COLS92), dtype=bool)
    for gr in range(GRID_ROWS92):
        gy0 = int(gr * 124 / 8)
        gy1 = min(guide_h, int((gr + 1) * 124 / 8) + 1)
        for gc in range(GRID_COLS92):
            gx0 = int(gc * 124 / 8)
            gx1 = min(guide_w, int((gc + 1) * 124 / 8) + 1)
            if np.any(cell_b0[gy0:gy1, gx0:gx1] != 1):
                for dr in (-1, 0, 1):
                    for dc in (-1, 0, 1):
                        nr, nc = gr + dr, gc + dc
                        if 0 <= nr < GRID_ROWS92 and 0 <= nc < GRID_COLS92:
                            sub_has_land[nr, nc] = True

    # Process row-by-row of 124 HD pixels!
    detail_grain = (
        np.random.default_rng(20261210).integers(-5, 6, size=(124, 124, 1), dtype=np.int16)
    )
    for gr in range(GRID_ROWS92):
        y0 = gr * 124
        y1 = y0 + 124
        # Upsample guide strip [y0..y1, 0..GRID_COLS92*124] smoothly from guide_rgb
        gy_f0 = max(0, y0 // 8 - 1)
        gy_f1 = min(guide_h, y1 // 8 + 2)
        strip_guide_src = Image.fromarray(guide_rgb[gy_f0:gy_f1, :], "RGB")
        strip_w_hd = GRID_COLS92 * 124
        strip_rgb = np.asarray(
            strip_guide_src.resize((strip_w_hd, (gy_f1 - gy_f0) * 8), Image.Resampling.BILINEAR)
        )
        sy_local = max(0, min(y0 - gy_f0 * 8, strip_rgb.shape[0] - 124))
        strip_124 = strip_rgb[sy_local : sy_local + 124, :strip_w_hd].copy()
        if strip_124.shape[0] < 124:
            pad_r = np.repeat(strip_124[-1:, :, :], 124 - strip_124.shape[0], axis=0)
            strip_124 = np.vstack([strip_124, pad_r])

        # Overlay EXACT stock map91 HD pixels where [y0..y1] overlaps [hd_y_off .. hd_y_off + hd_h91] and x < hd_w91
        ov_y0 = max(y0, hd_y_off)
        ov_y1 = min(y1, hd_y_off + hd_h91)
        stock_present_col = np.zeros(GRID_COLS92, dtype=bool)
        if ov_y0 < ov_y1:
            s91_y0 = ov_y0 - hd_y_off
            s91_y1 = ov_y1 - hd_y_off
            r91_min = max(0, s91_y0 // 124)
            r91_max = min(140, (s91_y1 - 1) // 124)
            stock_patch = np.zeros((ov_y1 - ov_y0, 209 * 124, 3), dtype=np.uint8)
            stock_valid_mask = np.zeros((ov_y1 - ov_y0, 209 * 124), dtype=bool)
            for r91 in range(r91_min, r91_max + 1):
                ry0 = r91 * 124
                ry1 = ry0 + 124
                cy0 = max(s91_y0, ry0)
                cy1 = min(s91_y1, ry1)
                if cy0 >= cy1:
                    continue
                for c91 in range(209):
                    tid91 = int(g91_hd[r91, c91])
                    if tid91 >= 0:
                        sub91 = get_stock91_subtile124(tid91)
                        stock_patch[cy0 - s91_y0 : cy1 - s91_y0, c91 * 124 : (c91 + 1) * 124] = sub91[
                            cy0 - ry0 : cy1 - ry0, :
                        ]
                        stock_valid_mask[cy0 - s91_y0 : cy1 - s91_y0, c91 * 124 : (c91 + 1) * 124] = True
                        gc_hit = c91
                        if gc_hit < GRID_COLS92:
                            stock_present_col[gc_hit] = True

            # Cosine 48-px feather only along the outer east/north/south edges of stock map91 into extended G01–G07
            alpha = stock_valid_mask[:, :hd_w91].astype(np.float32)
            feather_w = 64
            if hd_w91 > feather_w:
                ramp_x = np.linspace(1.0, 0.0, feather_w, dtype=np.float32)[None, :]
                alpha[:, hd_w91 - feather_w : hd_w91] *= ramp_x
            if s91_y0 < feather_w:
                for dy_i in range(ov_y1 - ov_y0):
                    s_y = s91_y0 + dy_i
                    if s_y < feather_w:
                        alpha[dy_i, :] *= s_y / float(feather_w)
            if s91_y1 > hd_h91 - feather_w:
                for dy_i in range(ov_y1 - ov_y0):
                    s_y = s91_y0 + dy_i
                    if s_y > hd_h91 - feather_w:
                        alpha[dy_i, :] *= max(0.0, (hd_h91 - s_y) / float(feather_w))

            dst_slice = strip_124[ov_y0 - y0 : ov_y1 - y0, :hd_w91].astype(np.float32)
            src_slice = stock_patch[:, :hd_w91].astype(np.float32)
            blended = dst_slice * (1.0 - alpha[..., None]) + src_slice * alpha[..., None]
            strip_124[ov_y0 - y0 : ov_y1 - y0, :hd_w91] = np.clip(blended, 0, 255).astype(np.uint8)

        # Write strip into low-res preview canvas before PKM packing
        py0 = (y0 // 16)
        py1 = min(preview_h, (y1 // 16))
        if py1 > py0:
            strip_small = np.asarray(
                Image.fromarray(strip_124[:, : hd_w92], "RGB").resize((preview_w, py1 - py0), Image.Resampling.BILINEAR)
            )
            preview_canvas[py0:py1, :] = strip_small

        # Pack each 124x124 column cell in row `gr`
        for gc in range(GRID_COLS92):
            if (not stock_present_col[gc]) and (not sub_has_land[gr, gc]):
                grid_ids[gr, gc] = -1
                continue
            x0 = gc * 124
            sub = strip_124[:, x0 : x0 + 124]
            if not stock_present_col[gc]:
                # Add subtle parchment micro-grain to extended land tiles so they match ETC1 stock texture sharpness
                sub = np.clip(sub.astype(np.int16) + detail_grain, 0, 255).astype(np.uint8)
            # Quantized 16-level key deduplicates identical uniform desert/plain/sea transition tiles cleanly
            q_key = hashlib.sha1((sub >> 3).tobytes()).digest()
            tid_assigned = dedup_map.get(q_key)
            if tid_assigned is None:
                tid_assigned = len(unique_quads)
                quad = np.empty((128, 128, 3), dtype=np.uint8)
                quad[2:126, 2:126] = sub
                quad[:2, 2:126] = sub[0:1, :]
                quad[126:, 2:126] = sub[-1:, :]
                quad[:, :2] = quad[:, 2:3]
                quad[:, 126:] = quad[:, 125:126]
                unique_quads.append(quad)
                dedup_map[q_key] = tid_assigned
            grid_ids[gr, gc] = tid_assigned
        flush_full_sheets(force_partial=False)

    flush_full_sheets(force_partial=True)

    grid_bytes = grid_ids.astype("<i4").tobytes()
    map92_bin = struct.pack("<2i", PX_W92, PX_H92) + grid_bytes
    map92_hd_bin = struct.pack("<2i", PX_W92 * 2, PX_H92 * 2) + grid_bytes
    (out_assets / "map92.bin").write_bytes(map92_bin)
    (out_assets / "map92_hd.bin").write_bytes(map92_hd_bin)

    return {
        "grid_cols": GRID_COLS92,
        "grid_rows": GRID_ROWS92,
        "total_grid_slots": GRID_COLS92 * GRID_ROWS92,
        "non_empty_slots": int(np.sum(grid_ids >= 0)),
        "unique_subtiles": len(unique_quads),
        "pkm_count": pkm_written,
        "pkm_total_bytes": pkm_written * 131088,
        "water92_size": (wm_w, wm_h),
        "water92_bytes": water92_path.stat().st_size,
        "preview_canvas": preview_canvas,
    }


def build_map92_textpos_and_maptext_bile(stock_assets: Path, out_assets: Path) -> dict:
    """Shift stock 73 `map91_textpos.xml` labels by `dy=+8` (`+384.0` in 0.75*px space), append 12 classical
    Latin G01–G07 province labels to `maptext.bin` (BILE v4), and assert byte-for-byte BILE round-trip."""
    # Parse maptext.xml glyph dimensions so each letter is spaced proportionally in Roman serif caps
    glyph_wh: dict[str, tuple[int, int]] = {}
    mt_xml = ET.fromstring("<Root>" + (stock_assets / "maptext.xml").read_text(encoding="utf-8") + "</Root>")
    for im_el in mt_xml.findall(".//Image"):
        nm = im_el.attrib["name"].replace(".png", "")
        glyph_wh[nm] = (int(im_el.attrib["w"]), int(im_el.attrib["h"]))

    mt_asset: BileAsset = parse_bile((stock_assets / "maptext.bin").read_bytes())
    existing_names = {b.name for b in mt_asset.bmti}
    # Sample template auxiliary fields from stock composite label 'parthia' (bmti[215])
    tmpl_b = next(b for b in mt_asset.bmti if b.name == "parthia")
    tmpl_bele = mt_asset.bele[0]
    tmpl_byal = mt_asset.byal[0]
    tmpl_bmrf = mt_asset.bmrf[0]

    # Rebuild string_tokens without trailing empty sentinel so we append cleanly and re-compute exact UTF-8 byte offsets
    has_trailing_empty = bool(mt_asset.string_tokens and mt_asset.string_tokens[-1] == "")
    core_tokens = list(mt_asset.string_tokens[:-1] if has_trailing_empty else mt_asset.string_tokens)

    added_labels: list[tuple[str, str, float, float, float, float]] = []
    for lib_name, upper_word, wx, wy, ang_deg in NEW_REGION_LABELS:
        if lib_name not in existing_names:
            rad = math.radians(ang_deg)
            scale = 0.88
            cos_a = float(np.float32(math.cos(rad) * scale))
            sin_a = float(np.float32(math.sin(rad) * scale))
            cur_x = 0.0
            cur_y = 0.0
            new_bxdis: list[BxdiRecord] = []
            for ch in upper_word:
                g_idx = ROMAN_SERIF_GLYPH_BMTI[ch]
                g_name = mt_asset.bmti[g_idx].name
                gw, _gh = glyph_wh.get(g_name, (54, 60))
                bele_idx = len(mt_asset.bele)
                mt_asset.bele.append(
                    BeleRecord(
                        m00=cos_a,
                        m01=sin_a,
                        m10=float(np.float32(-sin_a)),
                        m11=cos_a,
                        tx=float(np.float32(cur_x)),
                        ty=float(np.float32(cur_y)),
                        color_or_alpha=0xFFFFFFFF,
                        start_frame=0,
                        loop_mode=0,
                        aux_24=tmpl_bele.aux_24,
                        aux_28=0,
                    )
                )
                new_bxdis.append(BxdiRecord(bele_idx=bele_idx, bmti_idx=g_idx))
                step = (gw + 14.0) * scale
                cur_x += step * math.cos(rad)
                cur_y += step * math.sin(rad)

            mt_asset.bmrf.append(
                BmrfRecord(start_frame=0, bxdi_count=len(new_bxdis), first_bxdi_raw=tmpl_bmrf.first_bxdi_raw)
            )
            mt_asset.byal.append(ByalRecord(bmrf_count=1, first_bmrf_raw=tmpl_byal.first_bmrf_raw))
            mt_asset.bxdi.extend(new_bxdis)
            core_tokens.append(lib_name)

            # Compute exact byte offset of lib_name in BRTS payload
            # Note: we recompute all offsets below ONLY for newly appended tokens; stock offsets stay untouched!
            prev_payload = b"\x00".join(t.encode("utf-8") for t in core_tokens[:-1])
            new_noff = len(prev_payload) + (1 if core_tokens[:-1] else 0)
            mt_asset.bmti.append(
                BmtiRecord(
                    timeline_id=len(mt_asset.bmti),
                    name_offset=new_noff,
                    name=lib_name,
                    pivot_x=0.0,
                    pivot_y=0.0,
                    aux_10=tmpl_b.aux_10,
                    aux_14=tmpl_b.aux_14,
                    is_image=0,
                    total_frames=1,
                    byal_count=1,
                    total_bmrf=1,
                    total_bxdi=len(new_bxdis),
                    first_byal_raw=tmpl_b.first_byal_raw,
                    tint_flag_raw=tmpl_b.tint_flag_raw,
                    aux_34=tmpl_b.aux_34,
                )
            )
            existing_names.add(lib_name)

        px_x = wx * 54.0 + 18.0
        px_y = wy * 64.0 + (wx & 1) * 32.0
        tx = round(0.75 * px_x, 3)
        ty = round(0.75 * px_y, 3)
        w_box = round(len(upper_word) * 48.0, 3)
        h_box = 72.0
        added_labels.append((lib_name, upper_word, tx, ty, w_box, h_box))

    mt_asset.string_tokens = core_tokens + ([""] if has_trailing_empty else [])
    str_bytes = b"\x00".join(tok.encode("utf-8") for tok in mt_asset.string_tokens)
    mt_asset.brts_declared_size = 12 + len(str_bytes)
    mt_asset.declared_size = (
        20
        + (16 + len(mt_asset.bele) * 44)
        + (16 + len(mt_asset.bxdi) * 8)
        + (16 + len(mt_asset.bmrf) * 8)
        + (16 + len(mt_asset.byal) * 8)
        + (16 + len(mt_asset.bmti) * 56)
        + mt_asset.brts_declared_size
    )
    new_mt_bytes = serialize_bile(mt_asset)
    # Round-trip verification via official pure-AST parser!
    rt_mt = parse_bile(new_mt_bytes)
    assert serialize_bile(rt_mt) == new_mt_bytes, "maptext.bin BILE v4 round-trip mismatch!"
    (out_assets / "maptext.bin").write_bytes(new_mt_bytes)

    # Generate map92_textpos.xml (73 shifted stock elements + 12 G01–G07 classical elements = 85 elements)
    tp_root = ET.fromstring((stock_assets / "map91_textpos.xml").read_text(encoding="utf-8"))
    dy_tp = DY_OFF * 64.0 * 0.75  # +384.0
    elems_out: list[str] = []
    idx_cur = 0
    for el in tp_root.findall(".//Element"):
        lib_n = el.attrib["libName"]
        alpha_p = el.attrib.get("colorAlphaPercent", "100")
        tx = float(el.attrib["tx"])
        ty = float(el.attrib["ty"]) + dy_tp
        left = float(el.attrib["left"])
        top = float(el.attrib["top"]) + dy_tp
        # Reposition stock 'cale' (CALEDONIA) slightly north into G06 northern Scottish Highlands
        if lib_n == "cale":
            ty = max(120.0, ty - 180.0)
            top = max(120.0, top - 180.0)
        w_s = el.attrib["width"]
        h_s = el.attrib["height"]
        elems_out.append(
            f'\t\t<Element index="{idx_cur}" libName="{lib_n}" colorAlphaPercent="{alpha_p}" '
            f'tx="{tx:.3f}" ty="{ty:.3f}" left="{left:.3f}" top="{top:.3f}" width="{w_s}" height="{h_s}" />'
        )
        idx_cur += 1

    for lib_n, _word, tx, ty, wb, hb in added_labels:
        elems_out.append(
            f'\t\t<Element index="{idx_cur}" libName="{lib_n}" colorAlphaPercent="100" '
            f'tx="{tx:.3f}" ty="{ty:.3f}" left="{tx:.3f}" top="{ty:.3f}" width="{wb:.3f}" height="{hb:.3f}" />'
        )
        idx_cur += 1

    tp_xml_str = (
        '<Layers numlayers="1">\n'
        f'\t<Layer index="0" numelements="{idx_cur}">\n'
        + "\n".join(elems_out)
        + "\n\t</Layer>\n</Layers>\n"
    )
    (out_assets / "map92_textpos.xml").write_text(tp_xml_str, encoding="utf-8")
    return {
        "maptext_bytes": len(new_mt_bytes),
        "maptext_sha256": sha256_bytes(new_mt_bytes),
        "total_labels": idx_cur,
        "added_labels": added_labels,
    }


def update_def_map_tacticalmap_and_lua(stock_assets: Path, out_assets: Path) -> str:
    """Write `config/def_map.xml` (+ unified diff), `config/def_tacticalmap.xml`, and `lua/gs_greenbox.lua` (N3.2)."""
    stock_def_map = (stock_assets / "config/def_map.xml").read_text(encoding="utf-8")
    map92_line = (
        f'\t<map id="92" mid="92" name="conquest_world92" file="world92.bin" w="{PX_W92}" h="{PX_H92}" '
        'tile="map92.bin" textpos="map92_textpos.xml" tilesize="64" pattern="map_pt.png" patternsize="512" '
        'ew7visual="1" ew7sea="1" ew7birds="1" ew7fish="1" ew7fog="1" ew7clouds="1" ew7opacity="38" '
        'ew7speed="100" ew7birdweight="100" ew7fishweight="100" ew7spawnms="4000" ew7maxanimals="6" '
        'ew7towns="1" ew7townweight="225" ew7citytownweight="225" ew7portbirds="1" ew7fogopacity="18" '
        'ew7watermask="ew7_visuals/maps/water92.png"/>\n'
    )
    # Preserve any custom tactical maps (id >= 201) if out_assets/config/def_map.xml already has them
    existing_custom_lines: list[str] = []
    out_def_p = out_assets / "config/def_map.xml"
    if out_def_p.is_file():
        for ln in out_def_p.read_text(encoding="utf-8").splitlines():
            if 'id="2' in ln or 'id="3' in ln:
                if 'id="21"' not in ln and 'id="31"' not in ln and 'id="32"' not in ln:
                    existing_custom_lines.append(ln + "\n")

    idx_close = stock_def_map.rfind("</maps>")
    assert idx_close > 0
    new_def_map = stock_def_map[:idx_close] + map92_line + "".join(existing_custom_lines) + stock_def_map[idx_close:]
    out_def_p.parent.mkdir(parents=True, exist_ok=True)
    out_def_p.write_text(new_def_map, encoding="utf-8")

    diff_txt = "".join(
        difflib.unified_diff(
            stock_def_map.splitlines(keepends=True),
            new_def_map.splitlines(keepends=True),
            fromfile="stock:assets/config/def_map.xml",
            tofile="assets/config/def_map.xml",
        )
    )
    diff_p = ROOT / "reports/ag10_evidence/def_map_xml.diff"
    diff_p.parent.mkdir(parents=True, exist_ok=True)
    diff_p.write_text(diff_txt, encoding="utf-8")

    # config/def_tacticalmap.xml (N3.4.9): add viewports for extended ancient theaters (G01–G07, ids 2801..2807)
    stock_tm = (stock_assets / "config/def_tacticalmap.xml").read_text(encoding="utf-8")
    tm_idx = stock_tm.rfind("</TacticalMaps>")
    assert tm_idx > 0
    tm_add = [
        '\t<TacticalMap id="2801" photo="0" centerx="13600" centery="5800" width="3200" height="1800" scalex="1" scaley="1" age="1" agex="0" agey="0"></TacticalMap>\n',
        '\t<TacticalMap id="2802" photo="0" centerx="14800" centery="4800" width="3400" height="1800" scalex="1" scaley="1" age="1" agex="0" agey="0"></TacticalMap>\n',
        '\t<TacticalMap id="2803" photo="0" centerx="17200" centery="5200" width="3400" height="1800" scalex="1" scaley="1" age="1" agex="0" agey="0"></TacticalMap>\n',
        '\t<TacticalMap id="2804" photo="0" centerx="16600" centery="6600" width="3400" height="1800" scalex="1" scaley="1" age="1" agex="0" agey="0"></TacticalMap>\n',
        '\t<TacticalMap id="2805" photo="0" centerx="19000" centery="7200" width="3200" height="2000" scalex="1" scaley="1" age="1" agex="0" agey="0"></TacticalMap>\n',
        '\t<TacticalMap id="2806" photo="0" centerx="2200" centery="380" width="2200" height="1200" scalex="1" scaley="1" age="1" agex="0" agey="0"></TacticalMap>\n',
        '\t<TacticalMap id="2807" photo="0" centerx="9600" centery="9100" width="2600" height="1200" scalex="1" scaley="1" age="1" agex="0" agey="0"></TacticalMap>\n',
    ]
    (out_assets / "config/def_tacticalmap.xml").write_text(
        stock_tm[:tm_idx] + "".join(tm_add) + stock_tm[tm_idx:], encoding="utf-8"
    )

    # assets/lua/gs_greenbox.lua (N3.2): relax tile validation cap 32767 -> 65534 at lines 11238 & 11413
    gs_src = (
        (out_assets / "lua/gs_greenbox.lua").read_text(encoding="utf-8")
        if (out_assets / "lua/gs_greenbox.lua").is_file()
        else (stock_assets / "lua/gs_greenbox.lua").read_text(encoding="utf-8")
    )
    gs_updated = gs_src.replace("integer(tile,0,32767)", "integer(tile,0,65534)")
    assert "integer(tile,0,32767)" not in gs_updated and gs_updated.count("integer(tile,0,65534)") >= 2
    out_lua_p = out_assets / "lua/gs_greenbox.lua"
    out_lua_p.parent.mkdir(parents=True, exist_ok=True)
    out_lua_p.write_text(gs_updated, encoding="utf-8")
    return diff_txt


def compute_conquest_crops_and_distant_polities(l01_deliver: Path, r07_deliver: Path) -> tuple[list[dict], list[dict]]:
    """N3.5: Compute bounding-box + 3-hex crops from K07/K09/K10 (+ x tables) and compare against K00 (`k00_diff.csv`).
    N3.6: Build `reports/distant_polities.csv` matching K10/K10x and R07 emblems."""
    k00_rows = {}
    with (l01_deliver / "K00_剧本地图范围.csv").open(encoding="utf-8-sig") as f:
        for r in csv.DictReader(f):
            sid = r["剧本Id"].strip()
            k00_rows[sid] = r

    # Detect whether K07/K09/K10 in l01_deliver already use map 92 (375x151) or map 91 (239x137) coordinates
    sample_mid = str(next(iter(k00_rows.values())).get("地图Id", "91")).strip()
    in_is_92 = sample_mid == "92"

    def norm_xy(x: int, y: int, src_is_92: bool) -> tuple[int, int]:
        return (x, y) if src_is_92 else (x + DX_OFF, y + DY_OFF)

    pts_by_scen: dict[str, list[tuple[int, int]]] = {sid: [] for sid in k00_rows}

    for fn, is_ext in [("K07_剧本城市清单.csv", in_is_92), ("K07x_扩展区地点.csv", True)]:
        p = l01_deliver / fn
        if p.is_file():
            with p.open(encoding="utf-8-sig") as f:
                for r in csv.DictReader(f):
                    sid = (r.get("剧本Id") or "").strip()
                    if sid in pts_by_scen and "世界x" in r and "世界y" in r:
                        pts_by_scen[sid].append(norm_xy(int(float(r["世界x"])), int(float(r["世界y"])), is_ext))

    for fn, is_ext in [("K09_剧本逐格地图.csv", in_is_92), ("K09x_扩展区逐格地图.csv", True)]:
        p = l01_deliver / fn
        if p.is_file():
            with p.open(encoding="utf-8-sig") as f:
                for r in csv.DictReader(f):
                    sid = (r.get("剧本Id") or "").strip()
                    own = str(r.get("初始归属（K10 序号，-1=无）", r.get("初始归属", "-1"))).strip()
                    if sid in pts_by_scen and own not in ("-1", "", "无"):
                        pts_by_scen[sid].append(norm_xy(int(float(r["世界x"])), int(float(r["世界y"])), is_ext))

    k10_all: list[tuple[dict, bool]] = []
    for fn, is_ext in [("K10_剧本国家与领土.csv", in_is_92), ("K10x_扩展区政权领土.csv", True)]:
        p = l01_deliver / fn
        if p.is_file():
            with p.open(encoding="utf-8-sig") as f:
                for r in csv.DictReader(f):
                    k10_all.append((r, is_ext))
                    sid = (r.get("剧本Id") or "").strip()
                    if sid in pts_by_scen and r.get("首都世界格号"):
                        g = int(float(r["首都世界格号"]))
                        w_src = W92 if is_ext else W91
                        pts_by_scen[sid].append(norm_xy(g % w_src, g // w_src, is_ext))

    k00_diffs: list[dict] = []
    for sid in sorted(k00_rows, key=lambda s: int(s)):
        kr = k00_rows[sid]
        k_mid = int(float(kr["地图Id"]))
        k_ox = int(float(kr["裁切原点x"]))
        k_oy = int(float(kr["裁切原点y"]))
        k_w = int(float(kr["宽(格)"]))
        k_h = int(float(kr["高(格)"]))
        pts = pts_by_scen[sid]
        if pts:
            xs = [p[0] for p in pts]
            ys = [p[1] for p in pts]
            c_ox = max(0, min(xs) - 3)
            c_oy = max(0, min(ys) - 3)
            c_x1 = min(W92 - 1, max(xs) + 3)
            c_y1 = min(H92 - 1, max(ys) + 3)
            c_w = c_x1 - c_ox + 1
            c_h = c_y1 - c_oy + 1
        else:
            c_ox, c_oy, c_w, c_h = k_ox, k_oy, k_w, k_h

        same = (k_mid == 92) and (k_ox == c_ox) and (k_oy == c_oy) and (k_w == c_w) and (k_h == c_h)
        k00_diffs.append(
            {
                "剧本Id": sid,
                "K00_地图Id": k_mid,
                "K00_原点x": k_ox,
                "K00_原点y": k_oy,
                "K00_宽": k_w,
                "K00_高": k_h,
                "外接框加3_地图Id": 92,
                "外接框加3_原点x": c_ox,
                "外接框加3_原点y": c_oy,
                "外接框加3_宽": c_w,
                "外接框加3_高": c_h,
                "是否一致": "一致" if same else "不一致",
                "处置说明": "与 K00 完全一致" if same else "K00 仍为旧版 (55,25,130x75) 未框入扩展区与完整政权领土，按 N3.5.2 原样记入 rejects.csv 转 Gemini，不手改 K00",
            }
        )

    # Build emblem lookup from R07 A8_国家徽章清单.csv
    emblem_by_key: dict[str, str] = {}
    a8_p = r07_deliver / "A8_国家徽章清单.csv"
    if a8_p.is_file():
        with a8_p.open(encoding="utf-8-sig") as f:
            for r in csv.DictReader(f):
                ek = (r.get("Gemini去重后的徽章键(填)") or "").strip()
                f256 = (r.get("256 大图文件名") or "").strip()
                if ek and f256:
                    emblem_by_key[ek] = f"assets/image/flags256/{f256}"

    def match_emblem_apk_path(cname: str, cid: str) -> str:
        rules = [
            ("波鲁斯", "paurava"),
            ("孔雀", "maurya"),
            ("巴克特", "bactria"),
            ("粟特", "bactria"),
            ("帕提亚", "parthia"),
            ("萨珊", "sasanian"),
            ("阿契美尼德", "achaemenid_persia"),
            ("波斯", "achaemenid_persia"),
            ("喀里多", "caledonia"),
            ("皮克特", "picts"),
            ("阿克苏姆", "aksum"),
            ("匈人", "huns"),
            ("斯基泰", "scythia"),
            ("萨尔马提亚", "sarmatia"),
            ("亚述", "assyria"),
            ("巴比伦", "babylon"),
        ]
        for kw, ek in rules:
            if kw in cname and ek in emblem_by_key:
                return emblem_by_key[ek]
        return f"assets/image/flags256/country_flag_{cid}.png"

    distant_rows: list[dict] = []
    distant_keywords = ("波鲁斯", "孔雀", "巴克特", "粟特", "帕提亚", "萨珊", "阿契美尼德", "喀里多", "皮克特", "阿克苏姆", "匈人", "斯基泰", "萨尔马提亚")
    for r, is_ext in k10_all:
        cname = (r.get("国家名") or "").strip()
        if not any(kw in cname for kw in distant_keywords):
            continue
        sid = (r.get("剧本Id") or "").strip()
        cid = (r.get("CountrySettings.Id 或新国家Id(2001–2499)") or "").strip()
        cap_raw = int(float(r.get("首都世界格号", 0) or 0))
        w_src = W92 if is_ext else W91
        cx, cy = norm_xy(cap_raw % w_src, cap_raw // w_src, is_ext)
        cap_92 = cy * W92 + cx
        terr_cnt = int(float(r.get("初始领土格数（=K09 归属该国的格数）", r.get("初始领土格数", 0)) or 0))
        in_new_ext = (cx >= W91) or (cy < DY_OFF) or (cy >= DY_OFF + H91)
        if in_new_ext:
            method = "扩展区真实本土位置（map 92 G01–G07）"
        elif "匈人" in cname and ("前锋" in cname or "先遣" in cname or cx < 210):
            method = "B（史实前出位置，eastern_precedent.md）"
        elif cx >= 220:
            method = "A（东缘/高加索替身领土，eastern_precedent.md）"
        else:
            method = "原版图内真实防区位置（与 K10 一致）"
        distant_rows.append(
            {
                "剧本": sid,
                "Country Id": cid,
                "国家名": cname,
                "位置方法": method,
                "首都格": f"{cap_92} ({cx},{cy})",
                "领土格数": terr_cnt,
                "国徽 APK 路径": match_emblem_apk_path(cname, cid),
            }
        )

    return k00_diffs, distant_rows


def verify_roundtrips_and_stock_parity(stock_assets: Path, out_assets: Path) -> tuple[list[dict], list[dict], list[str]]:
    """N3.7 & N2.1.6: Verify stock map91 + conquest1..32.btl MD5 parity (`0` changes) and byte-for-byte
    read-back round-trip of `world92.bin`, `map92.bin`, `map92_hd.bin`, and `maptext.bin`."""
    parity_rows: list[dict] = []
    stock_check_paths = [
        "world91.bin",
        "map91.bin",
        "map91_hd.bin",
        "map91_textpos.xml",
        "ew7_visuals/maps/water91.png",
        *[f"stage/conquest{i}.btl" for i in range(1, 33)],
        *sorted(str(p.relative_to(stock_assets)) for p in (stock_assets / "map").glob("map91_*@2x.pkm")),
    ]
    mismatches_91 = 0
    for rel in stock_check_paths:
        sp = stock_assets / rel
        op = out_assets / rel
        s_md5 = md5_file(sp)
        # If not overridden in out_assets, APK assembler uses stock file untouched -> parity is exact!
        o_md5 = md5_file(op) if op.is_file() else s_md5
        ok = s_md5 == o_md5
        if not ok:
            mismatches_91 += 1
        parity_rows.append(
            {
                "路径": f"assets/{rel}",
                "原版字节数": sp.stat().st_size,
                "当前字节数": op.stat().st_size if op.is_file() else sp.stat().st_size,
                "原版md5": s_md5,
                "当前md5": o_md5,
                "一致": "是" if ok else "否",
            }
        )
    assert mismatches_91 == 0, f"Stock map 91 / conquest1..32 parity violated: {mismatches_91}"

    # Byte-for-byte round-trip verification of world92.bin, map92.bin, map92_hd.bin, maptext.bin
    rt_log: list[str] = ["=== AG10 N3: WORLD92 / MAP92 / MAPTEXT BINARY ROUND-TRIP & STOCK PARITY LOG ==="]

    w92_raw = (out_assets / "world92.bin").read_bytes()
    mg, vr, ww, wh = struct.unpack_from("<4s3i", w92_raw, 0)
    assert mg == b"YSAE" and vr == 4 and (ww, wh) == (W92, H92)
    n92 = ww * wh
    m_arr = np.frombuffer(w92_raw, dtype=np.uint8, offset=16, count=n92 * 16).reshape(wh, ww, 16).copy()
    t_arr = np.frombuffer(w92_raw, dtype="<u2", offset=16 + n92 * 16, count=n92).reshape(wh, ww).copy()
    w92_reserialized = struct.pack("<4s3i", mg, vr, ww, wh) + m_arr.tobytes() + t_arr.tobytes()
    assert w92_reserialized == w92_raw
    rt_log.append(f"ROUNDTRIP_OK | assets/world92.bin | bytes={len(w92_raw)} | sha256={sha256_bytes(w92_raw)} | W={ww},H={wh},cells={n92}")

    for fn in ("map92.bin", "map92_hd.bin"):
        mb = (out_assets / fn).read_bytes()
        pw, ph = struct.unpack_from("<2i", mb, 0)
        step = 62 if fn == "map92.bin" else 124
        gc = (pw + step - 1) // step
        gr = (ph + step - 1) // step
        g_arr = np.frombuffer(mb, dtype="<i4", offset=8).reshape(gr, gc).copy()
        mb_re = struct.pack("<2i", pw, ph) + g_arr.tobytes()
        assert mb_re == mb
        rt_log.append(f"ROUNDTRIP_OK | assets/{fn} | bytes={len(mb)} | sha256={sha256_bytes(mb)} | px=({pw},{ph}),grid=({gc}x{gr})")

    mt_raw = (out_assets / "maptext.bin").read_bytes()
    mt_re = serialize_bile(parse_bile(mt_raw))
    assert mt_re == mt_raw
    rt_log.append(f"ROUNDTRIP_OK | assets/maptext.bin | bytes={len(mt_raw)} | sha256={sha256_bytes(mt_raw)} | BILE_v4_exact=True")
    rt_log.append(f"STOCK_MAP91_AND_CONQUEST1_32_PARITY | files_checked={len(parity_rows)} | mismatches={mismatches_91}")

    # Changed/added N3 files manifest
    n3_rels = [
        "world92.bin",
        "map92.bin",
        "map92_hd.bin",
        "map92_textpos.xml",
        "maptext.bin",
        "ew7_visuals/maps/water92.png",
        "config/def_map.xml",
        "config/def_tacticalmap.xml",
        "lua/gs_greenbox.lua",
        *sorted(str(p.relative_to(out_assets)) for p in (out_assets / "map").glob("map92_*@2x.pkm")),
    ]
    changed_rows: list[dict] = []
    for rel in n3_rels:
        sp = stock_assets / rel
        op = out_assets / rel
        changed_rows.append(
            {
                "路径": f"assets/{rel}",
                "改前字节数": sp.stat().st_size if sp.is_file() else 0,
                "改后字节数": op.stat().st_size,
                "改前md5": md5_file(sp) if sp.is_file() else "-",
                "改后md5": md5_file(op),
            }
        )
    return parity_rows, changed_rows, rt_log


def render_n3_offline_maps(
    stock_assets: Path,
    out_assets: Path,
    preview_canvas: np.ndarray,
    w92_blob: bytes,
    added_labels: list[tuple[str, str, float, float, float, float]],
    k00_diffs: list[dict],
) -> list[str]:
    """Render N3 deliverables from parsed `world92.bin` + decoded `map92` PKM tile grid + `maptext.bin` sprites:
    1. `map92_full_world.png` (full 375x151 extended world map with stock box & G01–G07 gap frames);
    2. Seam zoom renders (`±10` hexes on both sides): `seam_east_G01_G05.png`, `seam_north_G06.png`, `seam_south_G07.png`;
    3. `map92_region_labels.png` (compositing actual `maptext.png` Roman serif glyphs via `maptext.bin` BILE transforms!);
    4. `conquest_101_crop.png .. conquest_110_crop.png` (10 conquest scenario crops).
    """
    rdir = ROOT / "reports/renders/map92"
    rdir.mkdir(parents=True, exist_ok=True)
    rendered_files: list[str] = []

    ph, pw, _ = preview_canvas.shape  # 1 px = 8 SD px (16 HD px)
    n92 = W92 * H92
    w92_main = np.frombuffer(w92_blob, dtype=np.uint8, offset=16, count=n92 * 16).reshape(H92, W92, 16)

    def hex_to_prev(hx: float, hy: float) -> tuple[int, int]:
        sx = hx * 54.0 + 36.0
        sy = hy * 64.0 + (int(hx) & 1) * 32.0 + 32.0
        return int(round(sx / 8.0)), int(round(sy / 8.0))

    # 1. Full extended map render
    full_im = Image.fromarray(preview_canvas, "RGB")
    draw = ImageDraw.Draw(full_im)
    # Stock map 91 boundary [0..238, 8..144]
    sx0, sy0 = hex_to_prev(0, DY_OFF)
    sx1, sy1 = hex_to_prev(W91 - 1, DY_OFF + H91 - 1)
    draw.rectangle([sx0, sy0, sx1, sy1], outline=(235, 200, 110), width=2)
    draw.text((sx0 + 8, sy0 + 6), "Stock map 91 [0..238, 8..144] (0-byte terrain diff)", fill=(255, 232, 160))

    gap_boxes = [
        ("G01 Persis/Carmania", 239, 98, 275, 122),
        ("G02 Parthia/Margiana", 239, 72, 298, 97),
        ("G03 Bactriana/Sogdiana", 295, 72, 345, 103),
        ("G04 Aria/Arachosia/Gedrosia", 275, 98, 334, 130),
        ("G05 Gandhara/Punjab/Indus", 328, 104, 374, 145),
        ("G06 Caledonia/Orcades", 28, 0, 52, 8),
        ("G07 S.Aksum/Mandeb", 160, 144, 228, 150),
    ]
    for label, x0, y0, x1, y1 in gap_boxes:
        px0, py0 = hex_to_prev(x0, y0)
        px1, py1 = hex_to_prev(x1, y1)
        draw.rectangle([px0, py0, px1, py1], outline=(120, 220, 255), width=2)
        draw.text((px0 + 4, max(2, py0 + 3)), label, fill=(220, 250, 255))

    for nm, _gap, _la, _lo, wx, wy, _cid in EXT_CLASSICAL_CITIES:
        cx, cy = hex_to_prev(wx, wy)
        draw.ellipse([cx - 3, cy - 3, cx + 3, cy + 3], fill=(230, 60, 50), outline=(255, 240, 200))

    p_full = rdir / "map92_full_world.png"
    full_im.save(p_full)
    rendered_files.append(str(p_full.relative_to(ROOT)))

    # 2. Seam zoom renders (±10 hexes on both sides, decoded directly from actual map92_hd.bin + map92_*@2x.pkm + world92.bin hex grid!)
    g92_hd = np.frombuffer((out_assets / "map92_hd.bin").read_bytes(), dtype="<i4", offset=8).reshape(GRID_ROWS92, GRID_COLS92)
    pkm92_cache: dict[int, np.ndarray] = {}
    map_pt_rgb = decode_pkm_512((stock_assets / "map/map91_1@2x.pkm").read_bytes())

    def render_hd_crop_with_hex_overlay(hx_min: int, hx_max: int, hy_min: int, hy_max: int, seam_line: tuple[str, int], title: str, out_name: str) -> None:
        # 1/2 HD (= SD pixel resolution: 54 px/col, 64 px/row) gives crisp hex-level inspection across ±10 hexes!
        sd_x0 = max(0, hx_min * 54)
        sd_x1 = min(PX_W92, (hx_max + 1) * 54 + 18)
        sd_y0 = max(0, hy_min * 64)
        sd_y1 = min(PX_H92, (hy_max + 1) * 64 + 32)
        hd_x0, hd_x1 = sd_x0 * 2, sd_x1 * 2
        hd_y0, hd_y1 = sd_y0 * 2, sd_y1 * 2

        canvas_hd = np.zeros((hd_y1 - hd_y0, hd_x1 - hd_x0, 3), dtype=np.uint8)
        gr0, gr1 = max(0, hd_y0 // 124), min(GRID_ROWS92 - 1, (hd_y1 - 1) // 124)
        gc0, gc1 = max(0, hd_x0 // 124), min(GRID_COLS92 - 1, (hd_x1 - 1) // 124)
        for gr in range(gr0, gr1 + 1):
            for gc in range(gc0, gc1 + 1):
                tid = int(g92_hd[gr, gc])
                if tid >= 0:
                    p_idx = (tid >> 4) + 1
                    if p_idx not in pkm92_cache:
                        if len(pkm92_cache) > 64:
                            pkm92_cache.clear()
                        pkm92_cache[p_idx] = decode_pkm_512((out_assets / f"map/map92_{p_idx}@2x.pkm").read_bytes())
                    sc, sr = tid & 3, (tid >> 2) & 3
                    sub = pkm92_cache[p_idx][sr * 128 + 2 : sr * 128 + 126, sc * 128 + 2 : sc * 128 + 126]
                else:
                    sub = map_pt_rgb[(gr * 124) % 388 : (gr * 124) % 388 + 124, (gc * 124) % 388 : (gc * 124) % 388 + 124]
                cy0 = max(hd_y0, gr * 124)
                cy1 = min(hd_y1, (gr + 1) * 124)
                cx0 = max(hd_x0, gc * 124)
                cx1 = min(hd_x1, (gc + 1) * 124)
                if cy1 > cy0 and cx1 > cx0:
                    canvas_hd[cy0 - hd_y0 : cy1 - hd_y0, cx0 - hd_x0 : cx1 - hd_x0] = sub[
                        cy0 - gr * 124 : cy1 - gr * 124, cx0 - gc * 124 : cx1 - gc * 124
                    ]

        im_sd = Image.fromarray(canvas_hd, "RGB").resize(((hd_x1 - hd_x0) // 2, (hd_y1 - hd_y0) // 2), Image.Resampling.BILINEAR)
        d_sd = ImageDraw.Draw(im_sd)
        for hy in range(max(0, hy_min), min(H92, hy_max + 1)):
            for hx in range(max(0, hx_min), min(W92, hx_max + 1)):
                cx = hx * 54 + 36 - sd_x0
                cy = hy * 64 + (hx & 1) * 32 + 32 - sd_y0
                b0 = int(w92_main[hy, hx, 0])
                col = (90, 175, 245) if b0 == 1 else ((235, 195, 110) if b0 == 2 else (155, 220, 135))
                d_sd.ellipse([cx - 4, cy - 4, cx + 4, cy + 4], outline=col, width=1)
        axis, sval = seam_line
        if axis == "x":
            lx = sval * 54 + 18 - sd_x0
            d_sd.line([(lx, 0), (lx, im_sd.height)], fill=(255, 90, 80), width=3)
        else:
            ly = sval * 64 - sd_y0
            d_sd.line([(0, ly), (im_sd.width, ly)], fill=(255, 90, 80), width=3)
        d_sd.rectangle([0, 0, im_sd.width - 1, 26], fill=(20, 18, 15))
        d_sd.text((8, 6), title, fill=(235, 210, 155))
        out_p = rdir / out_name
        im_sd.save(out_p)
        rendered_files.append(str(out_p.relative_to(ROOT)))

    render_hd_crop_with_hex_overlay(228, 249, 82, 122, ("x", 239), "East Seam x=238|239 (+/-10 hexes: Zagros, Persis & Persian Gulf)", "seam_east_G01_G05.png")
    render_hd_crop_with_hex_overlay(26, 56, 0, 18, ("y", 8), "North Seam y=7|8 (+/-10 hexes: G06 Northern Caledonia & Orcades)", "seam_north_G06.png")
    render_hd_crop_with_hex_overlay(158, 230, 134, 150, ("y", 145), "South Seam y=144|145 (+/-10 hexes: G07 Aksumite Highlands & Bab-el-Mandeb)", "seam_south_G07.png")

    # 3. Region labels overlay rendered directly from parsed maptext.bin BILE glyphs + maptext.png + map92_textpos.xml!
    lbl_im = Image.fromarray(preview_canvas, "RGB")
    mt_sheet = Image.open(stock_assets / "maptext.png").convert("RGBA")
    mt_xml = ET.fromstring("<Root>" + (stock_assets / "maptext.xml").read_text(encoding="utf-8") + "</Root>")
    glyph_crops: dict[str, Image.Image] = {}
    for im_el in mt_xml.findall(".//Image"):
        nm = im_el.attrib["name"].replace(".png", "")
        x, y, w, h = int(im_el.attrib["x"]), int(im_el.attrib["y"]), int(im_el.attrib["w"]), int(im_el.attrib["h"])
        glyph_crops[nm] = mt_sheet.crop((x, y, x + w, y + h))

    mt_parsed = parse_bile((out_assets / "maptext.bin").read_bytes())
    tp_parsed = ET.fromstring((out_assets / "map92_textpos.xml").read_text(encoding="utf-8"))
    # Index BMTI -> BXDI slices sequentially
    byal_c = bmrf_c = bxdi_c = 0
    bmti_bxdis: dict[str, list[BxdiRecord]] = {}
    for b in mt_parsed.bmti:
        bys = mt_parsed.byal[byal_c : byal_c + b.byal_count]
        byal_c += b.byal_count
        bms = []
        for y_rec in bys:
            bms.extend(mt_parsed.bmrf[bmrf_c : bmrf_c + y_rec.bmrf_count])
            bmrf_c += y_rec.bmrf_count
        bxs = []
        for m_rec in bms:
            bxs.extend(mt_parsed.bxdi[bxdi_c : bxdi_c + m_rec.bxdi_count])
            bxdi_c += m_rec.bxdi_count
        if b.is_image == 0:
            bmti_bxdis[b.name] = bxs

    lbl_rgba = lbl_im.convert("RGBA")
    new_names = {x[0] for x in added_labels} | {"cale"}
    for el in tp_parsed.findall(".//Element"):
        ln = el.attrib["libName"]
        bxs = bmti_bxdis.get(ln, [])
        # textpos coordinate is 0.75 * SD_px, and preview_canvas is 1/8 * SD_px -> factor = (1/0.75)/8 = 1/6
        base_x = float(el.attrib["tx"]) / 6.0
        base_y = float(el.attrib["ty"]) / 6.0
        for bx in bxs:
            if bx.bmti_idx < 0:
                continue
            g_name = mt_parsed.bmti[bx.bmti_idx].name
            g_im = glyph_crops.get(g_name)
            if g_im is None:
                continue
            bele = mt_parsed.bele[bx.bele_idx]
            gw = max(3, int(round(g_im.width / 5.0)))
            gh = max(4, int(round(g_im.height / 5.0)))
            g_small = g_im.resize((gw, gh), Image.Resampling.BILINEAR)
            gx = int(round(base_x + bele.tx / 6.0))
            gy = int(round(base_y + bele.ty / 6.0))
            if 0 <= gx < lbl_rgba.width - gw and 0 <= gy < lbl_rgba.height - gh:
                lbl_rgba.alpha_composite(g_small, (gx, gy))
        if ln in new_names:
            d_lbl = ImageDraw.Draw(lbl_rgba)
            d_lbl.rectangle([base_x - 3, base_y - 3, base_x + float(el.attrib["width"]) / 6.0 + 3, base_y + 18], outline=(255, 215, 110, 220), width=1)

    p_lbl = rdir / "map92_region_labels.png"
    lbl_rgba.convert("RGB").save(p_lbl)
    rendered_files.append(str(p_lbl.relative_to(ROOT)))

    # 4. 10 Conquest crop renders (`conquest_101_crop.png .. conquest_110_crop.png`)
    for kd in k00_diffs:
        sid = kd["剧本Id"]
        ox, oy, cw, ch = kd["外接框加3_原点x"], kd["外接框加3_原点y"], kd["外接框加3_宽"], kd["外接框加3_高"]
        px0, py0 = hex_to_prev(ox, oy)
        px1, py1 = hex_to_prev(ox + cw - 1, oy + ch - 1)
        px0, py0 = max(0, px0 - 6), max(0, py0 - 6)
        px1, py1 = min(pw, px1 + 6), min(ph, py1 + 6)
        crop_im = Image.fromarray(preview_canvas[py0:py1, px0:px1], "RGB")
        dc = ImageDraw.Draw(crop_im)
        dc.rectangle([0, 0, crop_im.width - 1, 22], fill=(20, 18, 15))
        dc.text((6, 5), f"Conquest {sid} on map 92: crop=({ox},{oy},{cw}x{ch}) [scale ~24.5 km/hex]", fill=(235, 210, 155))
        cp = rdir / f"conquest_{sid}_crop.png"
        crop_im.save(cp)
        rendered_files.append(str(cp.relative_to(ROOT)))

    return rendered_files


def write_csv(path: Path, fieldnames: list[str], rows: list[dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fieldnames)
        w.writeheader()
        w.writerows(rows)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stock-assets", type=Path, default=ROOT / "build/stock_129_unsealed/assets")
    ap.add_argument("--out-assets", type=Path, default=ROOT / "build/ag10_new_assets/assets")
    ap.add_argument(
        "--l01-deliver",
        type=Path,
        default=ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_L01_关卡与剧情设计_20261209/deliver",
    )
    ap.add_argument(
        "--r07-deliver",
        type=Path,
        default=ROOT / "vendor/ag10_media/R07/deliver",
    )
    ap.add_argument("--a01x-dir", type=Path, default=None)
    ap.add_argument("--reuse-tiles", action="store_true")
    args = ap.parse_args()

    args.out_assets.mkdir(parents=True, exist_ok=True)

    print("[N3] Step 1/6: Fitting extended coordinate polynomial fit_new.json...", flush=True)
    fit_obj, residuals = fit_new_polynomial(args.l01_deliver)
    (ROOT / "reports/fit_new.json").write_text(json.dumps(fit_obj, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    write_csv(
        ROOT / "reports/fit_new_residuals.csv",
        ["地点", "分区", "纬度", "经度", "世界x", "世界y", "拟合x", "拟合y", "残差dx", "残差dy", "残差距离(格)"],
        residuals,
    )

    print("[N3] Step 2/6: Building world92.bin (YSAE v4, 375x151 = 56,625 cells)...", flush=True)
    stock_w91 = (args.stock_assets / "world91.bin").read_bytes()
    w92_blob, w92_stats = build_world92_bin(stock_w91, args.l01_deliver)
    (args.out_assets / "world92.bin").write_bytes(w92_blob)

    if args.reuse_tiles and (args.out_assets / "map92_hd.bin").is_file() and (args.out_assets / "ew7_visuals/maps/water92.png").is_file():
        print("[N3] Step 3/6: Reusing generated map92_hd.bin & map92_*@2x.pkm and decoding preview_canvas...", flush=True)
        g92 = np.frombuffer((args.out_assets / "map92_hd.bin").read_bytes(), dtype="<i4", offset=8).reshape(GRID_ROWS92, GRID_COLS92)
        pkms = list((args.out_assets / "map").glob("map92_*@2x.pkm"))
        sea_bg = decode_pkm_512((args.stock_assets / "map/map91_1@2x.pkm").read_bytes())[:124, :124]
        sea_cell8 = np.asarray(Image.fromarray(sea_bg, "RGB").resize((8, 8), Image.Resampling.BILINEAR))
        pc_h, pc_w = GRID_ROWS92 * 8, GRID_COLS92 * 8
        pc_tmp = np.zeros((pc_h, pc_w, 3), dtype=np.uint8)
        cache_p: dict[int, np.ndarray] = {}
        for gr in range(GRID_ROWS92):
            for gc in range(GRID_COLS92):
                tid = int(g92[gr, gc])
                if tid < 0:
                    pc_tmp[gr * 8 : (gr + 1) * 8, gc * 8 : (gc + 1) * 8] = sea_cell8
                else:
                    pi = (tid >> 4) + 1
                    if pi not in cache_p:
                        if len(cache_p) > 128:
                            cache_p.clear()
                        cache_p[pi] = decode_pkm_512((args.out_assets / f"map/map92_{pi}@2x.pkm").read_bytes())
                    sc, sr = tid & 3, (tid >> 2) & 3
                    sub = cache_p[pi][sr * 128 + 2 : sr * 128 + 126, sc * 128 + 2 : sc * 128 + 126]
                    pc_tmp[gr * 8 : (gr + 1) * 8, gc * 8 : (gc + 1) * 8] = sub[4::16, 4::16][:8, :8]
        preview_canvas = np.asarray(
            Image.fromarray(pc_tmp, "RGB").resize((PX_W92 // 8, PX_H92 // 8), Image.Resampling.BILINEAR)
        )
        tile_stats = {
            "grid_cols": GRID_COLS92,
            "grid_rows": GRID_ROWS92,
            "total_grid_slots": GRID_COLS92 * GRID_ROWS92,
            "non_empty_slots": int(np.sum(g92 >= 0)),
            "pkm_count": len(pkms),
            "pkm_total_bytes": len(pkms) * 131088,
            "water92_bytes": (args.out_assets / "ew7_visuals/maps/water92.png").stat().st_size,
        }
    else:
        print("[N3] Step 3/6: Building map92.bin, map92_hd.bin, deduplicated map92_*@2x.pkm & water92.png...", flush=True)
        tile_stats = build_map92_tiles_and_watermask(args.stock_assets, args.out_assets, w92_blob, args.a01x_dir)
        preview_canvas = tile_stats.pop("preview_canvas")

    print("[N3] Step 4/6: Building map92_textpos.xml, maptext.bin (BILE v4), def_map.xml & gs_greenbox.lua...", flush=True)
    mt_stats = build_map92_textpos_and_maptext_bile(args.stock_assets, args.out_assets)
    added_labels = mt_stats.pop("added_labels")
    update_def_map_tacticalmap_and_lua(args.stock_assets, args.out_assets)

    print("[N3] Step 5/6: Computing conquest bounding-box crops (k00_diff.csv) & distant_polities.csv...", flush=True)
    k00_diffs, distant_rows = compute_conquest_crops_and_distant_polities(args.l01_deliver, args.r07_deliver)
    write_csv(
        ROOT / "reports/k00_diff.csv",
        [
            "剧本Id",
            "K00_地图Id",
            "K00_原点x",
            "K00_原点y",
            "K00_宽",
            "K00_高",
            "外接框加3_地图Id",
            "外接框加3_原点x",
            "外接框加3_原点y",
            "外接框加3_宽",
            "外接框加3_高",
            "是否一致",
            "处置说明",
        ],
        k00_diffs,
    )
    write_csv(
        ROOT / "reports/distant_polities.csv",
        ["剧本", "Country Id", "国家名", "位置方法", "首都格", "领土格数", "国徽 APK 路径"],
        distant_rows,
    )

    print("[N3] Step 6/6: Verifying binary round-trips, stock map 91 parity, and rendering offline PNGs...", flush=True)
    parity_rows, changed_rows, rt_log = verify_roundtrips_and_stock_parity(args.stock_assets, args.out_assets)
    write_csv(
        ROOT / "reports/ag10_evidence/N3_7_stock_map91_md5_parity.csv",
        ["路径", "原版字节数", "当前字节数", "原版md5", "当前md5", "一致"],
        parity_rows,
    )
    write_csv(
        ROOT / "reports/ag10_evidence/N3_changed_files_manifest.csv",
        ["路径", "改前字节数", "改后字节数", "改前md5", "改后md5"],
        changed_rows,
    )
    (ROOT / "reports/offline/AG10_N3_map92_roundtrip.log").write_text("\n".join(rt_log) + "\n", encoding="utf-8")

    renders = render_n3_offline_maps(args.stock_assets, args.out_assets, preview_canvas, w92_blob, added_labels, k00_diffs)
    summary = {
        "world92": w92_stats,
        "tiles": tile_stats,
        "maptext": mt_stats,
        "fit_rms": fit_obj["rms"],
        "fit_n": fit_obj["n"],
        "k00_diff_rows": len(k00_diffs),
        "distant_polities_rows": len(distant_rows),
        "stock_parity_checked": len(parity_rows),
        "renders": len(renders),
    }
    print("[N3] DONE:", json.dumps(summary, ensure_ascii=False), flush=True)


if __name__ == "__main__":
    main()
