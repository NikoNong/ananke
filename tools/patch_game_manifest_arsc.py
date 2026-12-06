#!/usr/bin/env python3
"""Binary-patch Purgatory 12.5 AndroidManifest.xml and resources.arsc for ANANKE (cn.lucian.ananke.game, 1.0.0)."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import struct
import subprocess
from pathlib import Path
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_STOCK = ROOT / "vendor/stock/ttzl12.5_sign.apk.1"
DEFAULT_OUT = ROOT / "build/patched_meta_125"
AAPT2 = Path(os.environ.get("ANDROID_HOME", "/opt/android-sdk")) / "build-tools/35.0.0/aapt2"

STOCK_PKG = "com.easytech.androidttzldomesday.ew6w3"
ANANKE_PKG = "cn.lucian.ananke.game"
STOCK_LABELS = ("European War 6: 1914", "Purgatory", "Domesday:Barbarian to the End")


def _read_u8_len(buf: bytes, pos: int) -> tuple[int, int]:
    b0 = buf[pos]
    if b0 & 0x80:
        b1 = buf[pos + 1]
        return ((b0 & 0x7F) << 8) | b1, pos + 2
    return b0, pos + 1


def _read_u16_len(buf: bytes, pos: int) -> tuple[int, int]:
    w0 = struct.unpack_from("<H", buf, pos)[0]
    if w0 & 0x8000:
        w1 = struct.unpack_from("<H", buf, pos + 2)[0]
        return ((w0 & 0x7FFF) << 16) | w1, pos + 4
    return w0, pos + 2


def _encode_u8_len(n: int) -> bytes:
    if n < 0x80:
        return bytes([n])
    return bytes([((n >> 8) & 0x7F) | 0x80, n & 0xFF])


def _encode_u16_len(n: int) -> bytes:
    if n < 0x8000:
        return struct.pack("<H", n)
    return struct.pack("<HH", ((n >> 16) & 0x7FFF) | 0x8000, n & 0xFFFF)


def rebuild_string_pool(chunk: bytes, transform) -> tuple[bytes, int]:
    ctype, hdr_size, chunk_size = struct.unpack_from("<HHI", chunk, 0)
    assert ctype == 0x0001 and hdr_size == 28, f"Unexpected ResStringPool header: {(ctype, hdr_size)}"
    str_count, style_count, flags, strings_start, styles_start = struct.unpack_from("<5I", chunk, 8)
    is_utf8 = bool(flags & 0x100)

    offsets = list(struct.unpack_from(f"<{str_count}I", chunk, hdr_size))
    styles_table = chunk[hdr_size + 4 * str_count : strings_start]

    strings: list[str] = []
    for off in offsets:
        pos = strings_start + off
        if is_utf8:
            _, pos = _read_u8_len(chunk, pos)
            byte_len, pos = _read_u8_len(chunk, pos)
            s = chunk[pos : pos + byte_len].decode("utf-8")
        else:
            char_len, pos = _read_u16_len(chunk, pos)
            s = chunk[pos : pos + char_len * 2].decode("utf-16-le")
        strings.append(s)

    new_strings, replaced = transform(strings)

    str_data = bytearray()
    new_offsets: list[int] = []
    for s in new_strings:
        new_offsets.append(len(str_data))
        if is_utf8:
            utf16_units = len(s.encode("utf-16-le")) // 2
            utf8_bytes = s.encode("utf-8")
            str_data += _encode_u8_len(utf16_units) + _encode_u8_len(len(utf8_bytes)) + utf8_bytes + b"\x00"
        else:
            utf16_bytes = s.encode("utf-16-le")
            utf16_units = len(utf16_bytes) // 2
            str_data += _encode_u16_len(utf16_units) + utf16_bytes + b"\x00\x00"

    styles_tail = chunk[styles_start:chunk_size] if (style_count > 0 and styles_start > 0) else b""
    pad_str = (-len(str_data)) % 4
    str_data += b"\x00" * pad_str

    new_styles_start = (strings_start + len(str_data)) if styles_tail else 0
    raw_new_size = strings_start + len(str_data) + len(styles_tail)
    tail_pad = (-raw_new_size) % 4
    new_chunk_size = raw_new_size + tail_pad

    header = struct.pack(
        "<HHI5I",
        ctype, hdr_size, new_chunk_size,
        str_count, style_count, flags, strings_start, new_styles_start,
    )
    rebuilt = bytearray()
    rebuilt += header
    rebuilt += struct.pack(f"<{str_count}I", *new_offsets)
    rebuilt += styles_table
    rebuilt += str_data
    rebuilt += styles_tail
    rebuilt += b"\x00" * tail_pad
    assert len(rebuilt) == new_chunk_size
    return bytes(rebuilt), replaced


def patch_manifest(raw: bytes) -> tuple[bytes, dict]:
    xml_type, xml_hdr, xml_size = struct.unpack_from("<HHI", raw, 0)
    assert xml_type == 0x0003 and xml_size == len(raw)
    sp_size = struct.unpack_from("<I", raw, xml_hdr + 4)[0]
    sp_chunk = raw[xml_hdr : xml_hdr + sp_size]

    counts = {"pkgStrings": 0, "verStrings": 0, "versionCode": 0}

    def transform(strings: list[str]) -> tuple[list[str], int]:
        out = []
        rep = 0
        for s in strings:
            if STOCK_PKG in s:
                s2 = s.replace(STOCK_PKG, ANANKE_PKG)
                counts["pkgStrings"] += 1
                rep += 1
                out.append(s2)
            elif s == "2.9.6":
                counts["verStrings"] += 1
                rep += 1
                out.append("1.0.0")
            else:
                out.append(s)
        return out, rep

    new_sp, _ = rebuild_string_pool(sp_chunk, transform)
    assert counts["pkgStrings"] >= 8 and counts["verStrings"] == 1, counts

    rest = bytearray(raw[xml_hdr + sp_size :])
    resources = ()
    pos = 0
    while pos < len(rest):
        kind, hdr, size = struct.unpack_from("<HHI", rest, pos)
        assert 8 <= hdr <= size <= len(rest) - pos
        if kind == 0x0180:  # RES_XML_RESOURCE_MAP_TYPE
            resources = struct.unpack_from("<" + "I" * ((size - hdr) // 4), rest, pos + hdr)
        elif kind == 0x0102:  # RES_XML_START_ELEMENT_TYPE
            attr_start, attr_size, attr_count = struct.unpack_from("<HHH", rest, pos + 24)
            for i in range(attr_count):
                at = pos + 16 + attr_start + i * attr_size
                name_idx = struct.unpack_from("<I", rest, at + 4)[0]
                if name_idx < len(resources) and resources[name_idx] == 0x0101021B:  # android:versionCode
                    dtype = rest[at + 15]
                    old_val = struct.unpack_from("<I", rest, at + 16)[0]
                    assert dtype in (16, 17) and old_val == 190, (dtype, old_val)
                    struct.pack_into("<I", rest, at + 16, 10000)
                    counts["versionCode"] += 1
        pos += size
    assert pos == len(rest) and counts["versionCode"] == 1, counts

    new_total = xml_hdr + len(new_sp) + len(rest)
    out = bytearray(raw[:xml_hdr])
    struct.pack_into("<I", out, 4, new_total)
    out += new_sp + rest
    assert len(out) == new_total
    return bytes(out), counts


def patch_resources_arsc(raw: bytes) -> tuple[bytes, dict]:
    t_type, t_hdr, t_size, pkg_count = struct.unpack_from("<HHII", raw, 0)
    assert t_type == 0x0002 and t_hdr == 12 and t_size == len(raw) and pkg_count >= 1
    sp_size = struct.unpack_from("<I", raw, t_hdr + 4)[0]
    sp_chunk = raw[t_hdr : t_hdr + sp_size]

    counts = {"appLabels": 0, "packageHeaderPatched": 0}

    def transform(strings: list[str]) -> tuple[list[str], int]:
        out = []
        rep = 0
        for s in strings:
            if s in STOCK_LABELS or s == STOCK_PKG:
                out.append("ANANKE" if s in STOCK_LABELS else ANANKE_PKG)
                counts["appLabels"] += 1
                rep += 1
            else:
                out.append(s)
        return out, rep

    new_sp, _ = rebuild_string_pool(sp_chunk, transform)
    assert counts["appLabels"] >= 3, counts

    rest = bytearray(raw[t_hdr + sp_size :])
    pos = 0
    while pos < len(rest):
        ck_type, ck_hdr, ck_size = struct.unpack_from("<HHI", rest, pos)
        if ck_type == 0x0200:  # RES_TABLE_PACKAGE_TYPE
            old_name = rest[pos + 12 : pos + 268].decode("utf-16-le").rstrip("\x00")
            if old_name == STOCK_PKG:
                encoded = ANANKE_PKG.encode("utf-16-le")
                assert len(encoded) < 256
                rest[pos + 12 : pos + 268] = encoded + b"\x00" * (256 - len(encoded))
                counts["packageHeaderPatched"] += 1
        pos += ck_size
    assert pos == len(rest) and counts["packageHeaderPatched"] == 1, counts

    new_total = t_hdr + len(new_sp) + len(rest)
    out = bytearray(raw[:t_hdr])
    struct.pack_into("<I", out, 4, new_total)
    out += new_sp + rest
    assert len(out) == new_total
    return bytes(out), counts


def verify_with_aapt2(manifest: Path, arsc: Path, scratch_apk: Path) -> dict:
    with ZipFile(scratch_apk, "w") as zf:
        zf.write(manifest, "AndroidManifest.xml")
        zf.write(arsc, "resources.arsc")
    badging = subprocess.check_output([str(AAPT2), "dump", "badging", str(scratch_apk)], text=True)
    xmltree = subprocess.check_output([str(AAPT2), "dump", "xmltree", str(scratch_apk), "--file", "AndroidManifest.xml"], text=True)

    assert "package: name='cn.lucian.ananke.game' versionCode='10000' versionName='1.0.0'" in badging, badging
    assert "application-label:'ANANKE'" in badging, badging
    assert "application-label-zh-CN:'ANANKE'" in badging, badging
    assert "application-label-zh-TW:'ANANKE'" in badging, badging
    assert STOCK_PKG not in badging and STOCK_PKG not in xmltree, "Leaked old package namespace!"
    for prov in (
        "cn.lucian.ananke.game.FacebookInitProvider",
        "cn.lucian.ananke.game.AudienceNetworkContentProvider",
        "cn.lucian.ananke.game.firebaseinitprovider",
        "cn.lucian.ananke.game.mobileadsinitprovider",
        "cn.lucian.ananke.game.androidx-startup",
    ):
        assert prov in xmltree, f"Missing rewritten provider authority: {prov}"
    return {
        "packageLine": badging.splitlines()[0],
        "labels": [l for l in badging.splitlines() if l.startswith("application-label")],
    }


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stock", type=Path, default=DEFAULT_STOCK)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = ap.parse_args()

    args.out.mkdir(parents=True, exist_ok=True)
    with ZipFile(args.stock) as zf:
        man_patched, man_counts = patch_manifest(zf.read("AndroidManifest.xml"))
        arsc_patched, arsc_counts = patch_resources_arsc(zf.read("resources.arsc"))

    man_out = args.out / "AndroidManifest.xml"
    arsc_out = args.out / "resources.arsc"
    man_out.write_bytes(man_patched)
    arsc_out.write_bytes(arsc_patched)

    probe = args.out / "meta-probe.apk"
    aapt2_summary = verify_with_aapt2(man_out, arsc_out, probe)
    probe.unlink(missing_ok=True)

    report = {
        "schema": 1,
        "status": "host_executed",
        "manifest": {
            "bytes": len(man_patched),
            "sha256": hashlib.sha256(man_patched).hexdigest(),
            "counts": man_counts,
        },
        "resourcesArsc": {
            "bytes": len(arsc_patched),
            "sha256": hashlib.sha256(arsc_patched).hexdigest(),
            "counts": arsc_counts,
        },
        "aapt2": aapt2_summary,
    }
    (args.out / "patch_meta_report.json").write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"PASS: Patched AndroidManifest.xml ({len(man_patched)} B) & resources.arsc ({len(arsc_patched)} B) -> {aapt2_summary['packageLine']}")


if __name__ == "__main__":
    main()
