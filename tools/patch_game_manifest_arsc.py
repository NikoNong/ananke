#!/usr/bin/env python3
"""Binary-patch Purgatory 12.9 (and 12.5) AndroidManifest.xml and resources.arsc for ANANKE (cn.lucian.ananke.game, 1.0.0-ag10, versionCode=10010),
including injection of isolated :ananke_savebridge provider & transparent fallback activity."""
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
DEFAULT_STOCK = ROOT / "vendor/stock/ttzl12.9_stock.apk"
DEFAULT_OUT = ROOT / "build/patched_meta_129"
AAPT2 = Path(os.environ.get("ANDROID_HOME", "/opt/android-sdk")) / "build-tools/35.0.0/aapt2"

STOCK_PKG = "com.easytech.androidttzldomesday.ew6w3"
ANANKE_PKG = "cn.lucian.ananke.game"
ANANKE_VERSION_CODE = 10010
ANANKE_VERSION_NAME = "1.0.0-ag10"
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
    new_str_count = len(new_strings)
    new_strings_start = hdr_size + 4 * new_str_count + len(styles_table)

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

    new_styles_start = (new_strings_start + len(str_data)) if styles_tail else 0
    raw_new_size = new_strings_start + len(str_data) + len(styles_tail)
    tail_pad = (-raw_new_size) % 4
    new_chunk_size = raw_new_size + tail_pad

    header = struct.pack(
        "<HHI5I",
        ctype, hdr_size, new_chunk_size,
        new_str_count, style_count, flags, new_strings_start, new_styles_start,
    )
    rebuilt = bytearray()
    rebuilt += header
    rebuilt += struct.pack(f"<{new_str_count}I", *new_offsets)
    rebuilt += styles_table
    rebuilt += str_data
    rebuilt += styles_tail
    rebuilt += b"\x00" * tail_pad
    assert len(rebuilt) == new_chunk_size
    return bytes(rebuilt), replaced


def _build_start_element(line: int, name_idx: int, attrs: list[tuple[int, int, int, int, int]]) -> bytes:
    """Build a RES_XML_START_ELEMENT_TYPE (0x0102) chunk with 20-byte ResXMLTree_attrExt records."""
    hdr = 16
    attr_start = 20
    attr_size = 20
    attr_count = len(attrs)
    size = 16 + attr_start + attr_count * attr_size
    buf = bytearray()
    buf += struct.pack("<HHIii", 0x0102, hdr, size, line, -1)
    buf += struct.pack("<ii6H", -1, name_idx, attr_start, attr_size, attr_count, 0, 0, 0)
    for ans, aname, araw, atype, adata in attrs:
        # typedValue: size=8 (H), res0=0 (B), dataType (B), data (i/I unsigned packed)
        buf += struct.pack("<3iHBBI", ans, aname, araw, 8, 0, atype, adata & 0xFFFFFFFF)
    assert len(buf) == size
    return bytes(buf)


def _build_end_element(line: int, name_idx: int) -> bytes:
    """Build a RES_XML_END_ELEMENT_TYPE (0x0103) chunk."""
    return struct.pack("<HHI4i", 0x0103, 16, 24, line, -1, -1, name_idx)


def patch_manifest(raw: bytes) -> tuple[bytes, dict]:
    xml_type, xml_hdr, xml_size = struct.unpack_from("<HHI", raw, 0)
    assert xml_type == 0x0003 and xml_size == len(raw)
    sp_size = struct.unpack_from("<I", raw, xml_hdr + 4)[0]
    sp_chunk = raw[xml_hdr : xml_hdr + sp_size]

    counts = {
        "pkgStrings": 0,
        "verStrings": 0,
        "versionCode": 0,
        "saveBridgeInjected": 0,
    }
    added_meta: dict[str, int] = {}

    def transform(strings: list[str]) -> tuple[list[str], int]:
        out = []
        rep = 0
        for s in strings:
            if STOCK_PKG in s:
                s2 = s.replace(STOCK_PKG, ANANKE_PKG)
                counts["pkgStrings"] += 1
                rep += 1
                out.append(s2)
            elif s in ("2.9.6", "2.9.7"):
                counts["verStrings"] += 1
                rep += 1
                out.append(ANANKE_VERSION_NAME)
            else:
                out.append(s)

        # Verify stock res-map slots we rely on before inserting 'process' at index 48
        assert out[0] == "theme" and out[3] == "name" and out[7] == "exported" and out[10] == "excludeFromRecents" and out[11] == "authorities"
        assert "process" not in out[:48]
        out.insert(48, "process")
        added_meta["attr_process"] = 48

        for key, val in (
            ("cls_provider", f"{ANANKE_PKG}.AnankeSaveBridgeProvider"),
            ("auth_provider", f"{ANANKE_PKG}.savebridge"),
            ("proc_bridge", ":ananke_savebridge"),
            ("cls_activity", f"{ANANKE_PKG}.AnankeSaveBridgeActivity"),
        ):
            added_meta[key] = len(out)
            out.append(val)
        return out, rep

    new_sp, _ = rebuild_string_pool(sp_chunk, transform)
    assert counts["pkgStrings"] >= 8 and counts["verStrings"] == 1, counts

    def remap(idx: int) -> int:
        if idx < 0:
            return idx
        return idx + 1 if idx >= 48 else idx

    # Locate key stock string indices after remapping +1 for >= 48
    idx_ns_android = remap(200)     # http://schemas.android.com/apk/res/android
    idx_provider_tag = remap(214)   # provider
    idx_activity_tag = remap(54)    # activity
    idx_application_tag = remap(110)

    rest_in = raw[xml_hdr + sp_size :]
    chunks_out = bytearray()
    resources = ()
    pos = 0
    injected = False

    while pos < len(rest_in):
        kind, hdr, size = struct.unpack_from("<HHI", rest_in, pos)
        assert 8 <= hdr <= size <= len(rest_in) - pos
        chunk = bytearray(rest_in[pos : pos + size])

        if kind == 0x0180:  # RES_XML_RESOURCE_MAP_TYPE
            res_count = (size - hdr) // 4
            assert res_count == 48, f"Expected 48 stock resource map entries, got {res_count}"
            resources = struct.unpack_from(f"<{res_count}I", chunk, hdr)
            new_resources = resources + (0x01010011,)  # android:process at index 48
            new_size = hdr + len(new_resources) * 4
            chunk = bytearray(struct.pack("<HHI", kind, hdr, new_size))
            chunk += struct.pack(f"<{len(new_resources)}I", *new_resources)
            resources = new_resources
            chunks_out += chunk

        elif kind in (0x0100, 0x0101):  # START / END NAMESPACE
            line, comment, prefix, uri = struct.unpack_from("<4i", chunk, 8)
            struct.pack_into("<4i", chunk, 8, line, remap(comment), remap(prefix), remap(uri))
            chunks_out += chunk

        elif kind == 0x0102:  # START_ELEMENT
            line, comment, ns, name = struct.unpack_from("<4i", chunk, 8)
            struct.pack_into("<4i", chunk, 8, line, remap(comment), remap(ns), remap(name))
            attr_start, attr_size, attr_count = struct.unpack_from("<HHH", chunk, 24)
            for i in range(attr_count):
                at = 16 + attr_start + i * attr_size
                ans, aname, araw, asz, az, atype, adata = struct.unpack_from("<3iHBBi", chunk, at)
                # Note: aname is always < 48 in stock manifest, remap is still safe
                new_aname = remap(aname)
                new_adata = remap(adata) if atype == 0x03 else adata
                if 0 <= new_aname < len(resources) and resources[new_aname] == 0x0101021B:  # android:versionCode
                    assert atype in (16, 17) and adata in (190, 194), (atype, adata)
                    new_adata = ANANKE_VERSION_CODE
                    counts["versionCode"] += 1
                struct.pack_into("<3iHBBi", chunk, at, remap(ans), new_aname, remap(araw), asz, az, atype, new_adata)
            chunks_out += chunk

        elif kind == 0x0103:  # END_ELEMENT
            line, comment, ns, name = struct.unpack_from("<4i", chunk, 8)
            new_name = remap(name)
            struct.pack_into("<4i", chunk, 8, line, remap(comment), remap(ns), new_name)
            if new_name == idx_application_tag:
                assert not injected, "Duplicate </application> encountered"
                # Inject <provider> and <activity> right before </application>
                # Attributes MUST be strictly ordered by ascending Android resource ID:
                # provider: name (0x01010003=3), exported (0x01010010=7), process (0x01010011=48), authorities (0x01010018=11)
                prov_start = _build_start_element(
                    300,
                    idx_provider_tag,
                    [
                        (idx_ns_android, 3, added_meta["cls_provider"], 0x03, added_meta["cls_provider"]),
                        (idx_ns_android, 7, -1, 0x12, 0xFFFFFFFF),
                        (idx_ns_android, 48, added_meta["proc_bridge"], 0x03, added_meta["proc_bridge"]),
                        (idx_ns_android, 11, added_meta["auth_provider"], 0x03, added_meta["auth_provider"]),
                    ],
                )
                prov_end = _build_end_element(300, idx_provider_tag)

                # activity: theme (0x01010000=0), name (0x01010003=3), exported (0x01010010=7),
                #           process (0x01010011=48), excludeFromRecents (0x01010017=10)
                act_start = _build_start_element(
                    305,
                    idx_activity_tag,
                    [
                        (idx_ns_android, 0, -1, 0x01, 0x01030010),  # @android:style/Theme.Translucent.NoTitleBar
                        (idx_ns_android, 3, added_meta["cls_activity"], 0x03, added_meta["cls_activity"]),
                        (idx_ns_android, 7, -1, 0x12, 0xFFFFFFFF),
                        (idx_ns_android, 48, added_meta["proc_bridge"], 0x03, added_meta["proc_bridge"]),
                        (idx_ns_android, 10, -1, 0x12, 0xFFFFFFFF),
                    ],
                )
                act_end = _build_end_element(305, idx_activity_tag)

                chunks_out += prov_start + prov_end + act_start + act_end
                injected = True
                counts["saveBridgeInjected"] = 2

            chunks_out += chunk
        else:
            raise AssertionError(f"Unexpected AXML chunk type: 0x{kind:04x}")

        pos += size

    assert pos == len(rest_in) and counts["versionCode"] == 1 and injected, (pos, counts, injected)

    new_total = xml_hdr + len(new_sp) + len(chunks_out)
    out = bytearray(raw[:xml_hdr])
    struct.pack_into("<I", out, 4, new_total)
    out += new_sp + chunks_out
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

    assert f"package: name='{ANANKE_PKG}' versionCode='{ANANKE_VERSION_CODE}' versionName='{ANANKE_VERSION_NAME}'" in badging, badging
    assert "application-label:'ANANKE'" in badging, badging
    assert "application-label-zh-CN:'ANANKE'" in badging, badging
    assert "application-label-zh-TW:'ANANKE'" in badging, badging
    assert STOCK_PKG not in badging and STOCK_PKG not in xmltree, "Leaked old package namespace!"
    for prov in (
        f"{ANANKE_PKG}.FacebookInitProvider",
        f"{ANANKE_PKG}.AudienceNetworkContentProvider",
        f"{ANANKE_PKG}.firebaseinitprovider",
        f"{ANANKE_PKG}.mobileadsinitprovider",
        f"{ANANKE_PKG}.androidx-startup",
        f"{ANANKE_PKG}.AnankeSaveBridgeProvider",
        f"{ANANKE_PKG}.savebridge",
        f"{ANANKE_PKG}.AnankeSaveBridgeActivity",
        ":ananke_savebridge",
    ):
        assert prov in xmltree, f"Missing manifest component/authority: {prov}"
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
