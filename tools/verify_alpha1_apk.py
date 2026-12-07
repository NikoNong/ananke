#!/usr/bin/env python3
"""6-Gate End-to-End Verification for ANANKE-1.0.0-alpha1-placeholder.apk & ANANKE-Installer-1.0.0-alpha1.apk."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from zipfile import ZipFile

from cryptography.hazmat.primitives import padding as sym_padding
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools")]
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va

ANDROID_SDK = Path(os.environ.get("ANDROID_HOME", "/opt/android-sdk"))
BUILD_TOOLS = ANDROID_SDK / "build-tools/35.0.0"

DEFAULT_GAME_APK = ROOT / "build/dist/ANANKE-Game-1.0.0-alpha1.apk"
DEFAULT_INSTALLER_APK = ROOT / "build/dist/ANANKE-Installer-1.0.0-alpha1.apk"
DEFAULT_STOCK_APK = ROOT / "vendor/stock/ttzl12.5_sign.apk.1"
DEFAULT_GUARD_TEMPLATE = ROOT / "build/toolchain/guard/original-guard-template.bin"
DEFAULT_CERT_ENVELOPE = ROOT / "build/toolchain/guard/certificate-envelope.bin"
DEFAULT_NATIVE_REPORT = ROOT / "reports/ananke_native_125_report.json"
DEFAULT_SEALED_DIR = ROOT / "build/sealed_assets_125"
DEFAULT_PLACEHOLDERS = ROOT / "build/placeholders"
DEFAULT_RETAINED = ROOT / "build/assets_retained"
DEFAULT_GROK_RUNTIME = ROOT / "build/grok_runtime_assets"
DEFAULT_FONTS_DIR = ROOT / "build/fonts_125"
DEFAULT_GAME_BRIDGE_DEX = ROOT / "build/game_bridge/classes7.dex"
DEFAULT_OUT_REPORT = ROOT / "reports/alpha1_apk_verification.json"

HANGUL_RE = re.compile(r"[\uac00-\ud7a3]")
FORBIDDEN_BRAND = ("天命之轮", "TMZL", "Crownless", "Ember Chronicle", "薪火史")


def sha256_file(path: Path) -> str:
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def zip_data_offsets(apk_path: Path, target_names: set[str]) -> dict[str, dict]:
    """Read local header data start offsets and compression methods directly from APK."""
    info = {}
    with ZipFile(apk_path) as zf, apk_path.open("rb") as f:
        for zi in zf.infolist():
            if zi.filename in target_names or zi.filename.endswith(".so"):
                f.seek(zi.header_offset)
                lh = f.read(30)
                assert lh[:4] == b"PK\x03\x04", f"Bad local header for {zi.filename}"
                nlen, elen = struct.unpack_from("<HH", lh, 26)
                data_off = zi.header_offset + 30 + nlen + elen
                info[zi.filename] = {
                    "method": zi.compress_type,
                    "size": zi.file_size,
                    "dataOffset": data_off,
                    "mod16384": data_off % 16384,
                    "mod4": data_off % 4,
                }
    return info


def extract_cert_sha256(apksigner_output: str) -> str:
    m = re.search(r"Signer #1 certificate SHA-256 digest:\s*([0-9a-fA-F]{64})", apksigner_output)
    if not m:
        raise ValueError(f"Could not parse signer cert SHA-256 from apksigner output:\n{apksigner_output}")
    return m.group(1).lower()


def verify_apk(
    game_apk: Path,
    installer_apk: Path,
    stock_apk: Path,
    guard_template: Path,
    cert_envelope: Path,
    native_report_path: Path,
    sealed_dir: Path,
    placeholders_dir: Path,
    retained_dir: Path,
    grok_runtime_dir: Path,
    fonts_dir: Path,
    bridge_dex: Path,
    out_report: Path,
) -> dict:
    apksigner = str(BUILD_TOOLS / "apksigner")
    zipalign = str(BUILD_TOOLS / "zipalign")
    aapt2 = str(BUILD_TOOLS / "aapt2")

    # === Gate 1: Signature & 16KB / 4B Alignment ===
    game_sig_out = subprocess.check_output([apksigner, "verify", "--verbose", "--print-certs", str(game_apk)], text=True)
    inst_sig_out = subprocess.check_output([apksigner, "verify", "--verbose", "--print-certs", str(installer_apk)], text=True)
    assert "Verifies" in game_sig_out
    assert "Verified using v1 scheme (JAR signing): true" in game_sig_out, game_sig_out
    assert "Verified using v2 scheme (APK Signature Scheme v2): true" in game_sig_out, game_sig_out
    assert "Verified using v3 scheme (APK Signature Scheme v3): true" in game_sig_out, game_sig_out
    assert "Verifies" in inst_sig_out
    assert "Verified using v2 scheme (APK Signature Scheme v2): true" in inst_sig_out, inst_sig_out
    assert "Verified using v3 scheme (APK Signature Scheme v3): true" in inst_sig_out, inst_sig_out
    game_cert_sha = extract_cert_sha256(game_sig_out)

    subprocess.check_call([zipalign, "-c", "-P", "16", "4", str(game_apk)], stdout=subprocess.DEVNULL)
    subprocess.check_call([zipalign, "-c", "-P", "16", "4", str(installer_apk)], stdout=subprocess.DEVNULL)

    offsets = zip_data_offsets(game_apk, {"resources.arsc"})
    for so_name, meta in offsets.items():
        if so_name.startswith("lib/") and so_name.endswith(".so"):
            assert meta["method"] == 0, f"{so_name} not STORED: {meta}"
            assert meta["mod16384"] == 0, f"{so_name} not 16KB aligned: {meta}"
    assert offsets["resources.arsc"]["method"] == 0 and offsets["resources.arsc"]["mod4"] == 0, offsets["resources.arsc"]

    # === Gate 2: Package, Labels & Provider Authorities ===
    badging = subprocess.check_output([aapt2, "dump", "badging", str(game_apk)], text=True)
    xmltree = subprocess.check_output([aapt2, "dump", "xmltree", str(game_apk), "--file", "AndroidManifest.xml"], text=True)
    inst_badging = subprocess.check_output([aapt2, "dump", "badging", str(installer_apk)], text=True)

    assert "package: name='cn.lucian.ananke.game' versionCode='10003' versionName='1.0.0'" in badging
    assert "application-label:'ANANKE'" in badging
    assert "application-label-zh-CN:'ANANKE'" in badging
    assert "application-label-zh-TW:'ANANKE'" in badging
    assert "com.easytech.androidttzldomesday.ew6w3" not in badging
    assert "com.easytech.androidttzldomesday.ew6w3" not in xmltree
    for prov in (
        "cn.lucian.ananke.game.FacebookInitProvider",
        "cn.lucian.ananke.game.AudienceNetworkContentProvider",
        "cn.lucian.ananke.game.firebaseinitprovider",
        "cn.lucian.ananke.game.mobileadsinitprovider",
        "cn.lucian.ananke.game.androidx-startup",
        "cn.lucian.ananke.game.AnankeSaveBridgeProvider",
        "cn.lucian.ananke.game.savebridge",
        "cn.lucian.ananke.game.AnankeSaveBridgeActivity",
        ":ananke_savebridge",
    ):
        assert prov in xmltree, f"Missing provider/bridge component {prov}"

    assert "package: name='cn.lucian.ananke.installer' versionCode='10003' versionName='1.0.0-alpha3'" in inst_badging
    assert "application-label:'ANANKE Installer'" in inst_badging

    native_report = json.loads(native_report_path.read_text(encoding="utf-8"))
    tmpl = guard_template.read_bytes()
    env = cert_envelope.read_bytes()

    with ZipFile(game_apk) as gz, ZipFile(stock_apk) as sz:
        # === Gate 3: Native Engine Integrity ===
        engine_bytes = gz.read("lib/arm64-v8a/libeuropean-war-6w.so")
        engine_sha = hashlib.sha256(engine_bytes).hexdigest()
        assert engine_sha == native_report["outputSHA256"], (engine_sha, native_report["outputSHA256"])

        # === Gate 4: Guard & Crypto Chain ===
        guard_bytes = gz.read("lib/arm64-v8a/libew6guard.so")
        assert len(guard_bytes) == len(tmpl), (len(guard_bytes), len(tmpl))
        slot_pos = tmpl.find(b"PUF82_DEVICE_INDEX_PUBLIC_KEY___")
        assert slot_pos == 0x91080
        puf82_pub = guard_bytes[slot_pos : slot_pos + 32]
        assert guard_bytes[:slot_pos] == tmpl[:slot_pos] and guard_bytes[slot_pos + 32 :] == tmpl[slot_pos + 32 :]

        gidx = gz.read("assets/ew6guard/runtime.gidx")
        assert gidx[:8] == b"EW6GIDX1"
        gidx_count = struct.unpack_from("<I", gidx, 12)[0]
        gidx_payload_len = struct.unpack_from("<Q", gidx, 40)[0]
        assert gidx_payload_len == len(gidx) - 112
        Ed25519PublicKey.from_public_bytes(puf82_pub).verify(gidx[-64:], gidx[:-64])

        gidx_rows: dict[str, tuple[int, int, bytes]] = {}
        pos = 56
        info_map = {zi.filename: zi for zi in gz.infolist()}
        for _ in range(gidx_count):
            plen, flags, sz_val = struct.unpack_from("<HHQ", gidx, pos)
            dig = gidx[pos + 12 : pos + 44]
            path = gidx[pos + 44 : pos + 44 + plen].decode("utf-8")
            pos += 44 + plen
            gidx_rows[path] = (flags, sz_val, dig)
            zi = info_map.get(path)
            assert zi is not None and not zi.is_dir(), f"Missing entry registered in runtime.gidx: {path}"
            assert zi.file_size == sz_val, f"Size mismatch in runtime.gidx for {path}: {zi.file_size} != {sz_val}"
        assert pos == len(gidx) - 64

        sealed_paths = [str(p.relative_to(sealed_dir)) for p in sorted(sealed_dir.rglob("*")) if p.is_file()]
        placeholder_paths = [str(p.relative_to(placeholders_dir)) for p in sorted(placeholders_dir.rglob("*")) if p.is_file()]
        retained_paths = [str(p.relative_to(retained_dir)) for p in sorted(retained_dir.rglob("*")) if p.is_file()]
        grok_res_paths = [str(p.relative_to(grok_runtime_dir)) for p in sorted((grok_runtime_dir / "res").rglob("*")) if p.is_file()]
        grok_asset_paths = [str(p.relative_to(grok_runtime_dir)) for p in sorted((grok_runtime_dir / "assets").rglob("*")) if p.is_file()]
        grok_asset_set = set(grok_asset_paths)
        active_placeholder_paths = [p for p in placeholder_paths if p not in grok_asset_set]
        font_paths = [str(p.relative_to(fonts_dir)) for p in sorted(fonts_dir.rglob("*")) if p.is_file()]

        stock_samples = [
            "assets/json_e/GeneralSettings.json",
            "assets/config/def_motion.xml",
            "assets/image/1.png",
            "assets/stage/stage10101.btl",
            "assets/stage/conquest1.btl",
        ]
        blake_check_paths = sorted(set(
            sealed_paths
            + active_placeholder_paths
            + retained_paths
            + ["classes7.dex"]
            + font_paths
            + grok_res_paths
            + grok_asset_paths
            + [
                "AndroidManifest.xml",
                "resources.arsc",
                "lib/arm64-v8a/libeuropean-war-6w.so",
                "lib/arm64-v8a/libew6guard.so",
                "assets/unit_while.bin",
                *stock_samples,
            ]
        ))
        for p in blake_check_paths:
            flags, sz_val, expected_dig = gidx_rows[p]
            raw_entry = gz.read(p)
            actual_dig = hashlib.blake2b(raw_entry, digest_size=32).digest()
            assert len(raw_entry) == sz_val and actual_dig == expected_dig, f"BLAKE2b mismatch for {p}"

        # Check assets/unit_while.bin decrypts to signer cert SHA-256 hex
        unit_while = gz.read("assets/unit_while.bin")
        assert len(unit_while) == 136
        dec = Cipher(algorithms.AES(env[136:168]), modes.CBC(env[168:184])).decryptor()
        padded_plain = dec.update(unit_while[56:136]) + dec.finalize()
        unpad = sym_padding.PKCS7(128).unpadder()
        cert_ascii = (unpad.update(padded_plain) + unpad.finalize()).decode("ascii")
        assert cert_ascii == game_cert_sha, (cert_ascii, game_cert_sha)

        # === Gate 5: Sealed Data, EW6GRD1 & Non-Null XML ===
        chacha_key = elf_va(guard_bytes, 0x12A0, 16) + elf_va(guard_bytes, 0x1310, 16)
        issuer_pub = Ed25519PublicKey.from_public_bytes(guard_bytes[0x91030:0x91050])

        def unseal(path: str) -> bytes:
            pkt = gz.read(path)
            assert pkt.startswith(b"EW6GRD1\x00"), f"Expected EW6GRD1 sealed asset: {path}"
            assert gidx_rows[path][0] & 1 == 1, f"Sealed asset flag LSB must be 1 in runtime.gidx: {path} flags={gidx_rows[path][0]}"
            return decrypt_ew6grd1(pkt, path.removeprefix("assets/"), chacha_key, issuer_pub)

        for p in sealed_paths:
            _ = unseal(p)

        # Verify untouched json_e
        assert gz.read("assets/json_e/GeneralSettings.json") == sz.read("assets/json_e/GeneralSettings.json")

        for gen_path in ("assets/json/GeneralSettings.json", "assets/data/GeneralSettings.json"):
            gens = json.loads(unseal(gen_path).decode("utf-8"))
            gids = {r["Id"] for r in gens}
            assert set(range(59001, 59098)).issubset(gids), gen_path
        for eq_path in ("assets/json/EquipmentSettings.json", "assets/data/EquipmentSettings.json"):
            eqs = json.loads(unseal(eq_path).decode("utf-8"))
            assert set(range(26101, 26198)).issubset({r["Id"] for r in eqs}), eq_path
        for sk_path in ("assets/json/SkillSettings.json", "assets/data/SkillSettings.json"):
            sks = json.loads(unseal(sk_path).decode("utf-8"))
            sk_map = {r["Id"]: r for r in sks}
            assert set(range(880001, 880098)).issubset(sk_map)
            for sid in range(880001, 880098):
                assert sk_map[sid]["IsActive"] is False and sk_map[sid]["CD"] == 0
        for ar_path in ("assets/json/ArmySettings.json", "assets/data/ArmySettings.json"):
            ars = json.loads(unseal(ar_path).decode("utf-8"))
            assert set(range(400001, 400021)).issubset({r["Id"] for r in ars}), ar_path

        majors = json.loads(unseal("assets/json/CampaignMajorChapters.json").decode("utf-8"))
        assert majors[0]["Id"] == 201 and majors[0]["ChapterId"] == list(range(201, 207))
        assert majors[1]["Id"] == 202 and majors[1]["ChapterId"] == list(range(207, 210))
        assert majors[2]["Id"] == 203 and majors[2]["ChapterId"] == [210]
        assert majors[3]["Id"] == 204 and majors[3]["ChapterId"] == [211, 212]
        assert majors[4]["Id"] == 1
        camps = json.loads(unseal("assets/json/CampaignSettings.json").decode("utf-8"))
        assert set(range(201, 213)).issubset({r["Id"] for r in camps})
        stages = json.loads(unseal("assets/json/StageSettings.json").decode("utf-8"))
        assert set(range(28001, 28049)).issubset({r["Id"] for r in stages})
        for cq_path in ("assets/json/ConquerSettings.json", "assets/diplomacy/ConquerSettings.json"):
            cqs = json.loads(unseal(cq_path).decode("utf-8"))
            cq_ids = {r["Id"] for r in cqs}
            assert len(cqs) == 43 and set(range(101, 111)).issubset(cq_ids) and {1, 31, 970, 1899}.issubset(cq_ids)
        countries = json.loads(unseal("assets/json/CountrySettings.json").decode("utf-8"))
        assert set(range(2001, 2092)).issubset({r["Id"] for r in countries})
        conq_countries = json.loads(unseal("assets/json/ConquerCountrySettings.json").decode("utf-8"))
        assert set(range(101, 111)).issubset({r["ConquestId"] for r in conq_countries})

        for ini_path in ("assets/stringtable_tw.ini", "assets/data/stringtable_tw.ini", "assets/language/stringtable_tw.ini"):
            txt = unseal(ini_path).decode("utf-8-sig")
            assert "main_conquest=王国会战" in txt.splitlines(), ini_path
            assert "阿喀琉斯" in txt and "埃提乌斯" in txt
            assert "天命之轮" not in txt and "Ember Chronicle" not in txt and "薪火史" not in txt
            # Check trailing ANANKE section has 0 Hangul
            idx = txt.find("rg_app_display_name=ANANKE")
            assert idx >= 0 and not HANGUL_RE.search(txt[idx:])
        en_txt = unseal("assets/stringtable_en.ini").decode("utf-8-sig")
        assert "main_conquest=Kingdoms at War" in en_txt.splitlines()

        layout_txt = unseal("assets/layout.xml").decode("utf-8")
        ET.fromstring(layout_txt.encode("utf-8"))
        for ad_id in ("btn_showAd", "img_ad_switch"):
            m = re.search(r'<[^>]*\bid\s*=\s*"' + ad_id + r'"[^>]*>', layout_txt)
            assert m and 'visible="false"' in m.group(0), f"Ad node protection failed for {ad_id}"
        dialogues_txt = unseal("assets/config/def_dialogues.xml").decode("utf-8")
        assert "2800101" in dialogues_txt and "2804809" in dialogues_txt, "Missing Grok prequel dialogues in def_dialogues.xml"
        font_res_txt = unseal("assets/font_resource.xml").decode("utf-8")
        assert "font/noto_black" in font_res_txt, "Missing font/noto_black mapping in font_resource.xml"

        stock_chacha = elf_va(sz.read("lib/arm64-v8a/libew6guard.so"), 0x12A0, 16) + elf_va(sz.read("lib/arm64-v8a/libew6guard.so"), 0x1310, 16)
        stock_pub = Ed25519PublicKey.from_public_bytes(elf_va(sz.read("lib/arm64-v8a/libew6guard.so"), 0x13B0, 32))
        expected_stage_btl = decrypt_ew6grd1(sz.read("assets/stage/stage10101.btl"), "stage/stage10101.btl", stock_chacha, stock_pub)
        expected_conq_btl = decrypt_ew6grd1(sz.read("assets/stage/conquest1.btl"), "stage/conquest1.btl", stock_chacha, stock_pub)
        for sid in range(28001, 28049):
            assert unseal(f"assets/stage/stage{sid}.btl") == expected_stage_btl
        for cid in range(101, 111):
            c_btl = unseal(f"assets/stage/conquest{cid}.btl")
            assert len(c_btl) == len(expected_conq_btl) and c_btl != expected_conq_btl, cid
            assert struct.unpack_from("<I", c_btl, 24)[0] == 41
            c_cids = [struct.unpack_from("<I", c_btl, 136 + i * 276 + 4)[0] for i in range(41)]
            assert len(set(c_cids)) == 41 and any(2001 <= x <= 2091 for x in c_cids), (cid, c_cids)

        # === Gate 6: Grok Runtime Assets, Bold Fonts, classes7.dex & No Test-Save Leakage ===
        assert gz.read("classes6.dex") == sz.read("classes6.dex"), "classes6.dex modified unexpectedly"
        assert gidx_rows["classes7.dex"][0] == 4, gidx_rows["classes7.dex"]
        dex7_bytes = gz.read("classes7.dex")
        assert dex7_bytes == bridge_dex.read_bytes() and dex7_bytes.startswith(b"dex\n03"), "classes7.dex invalid or mismatch"

        assert len(font_paths) == 2, font_paths
        for p in font_paths:
            assert gidx_rows[p][0] == 2, f"Font entry flags!=2: {p} got {gidx_rows[p][0]}"
            assert gz.read(p) == (fonts_dir / p).read_bytes(), f"Font mismatch: {p}"

        tmap_xml = unseal("assets/config/def_tacticalmap.xml").decode("utf-8")
        for cid in range(101, 111):
            assert f'id="{cid}"' in tmap_xml, cid
        assert "image_flags_ananke.xml" in unseal("assets/image_resource.xml").decode("utf-8")
        flags_xml = unseal("assets/image/image_flags_ananke.xml").decode("utf-8")
        assert "flag_2001.png" in flags_xml and "flag_2091.png" in flags_xml

        assert len(grok_res_paths) == 22, len(grok_res_paths)
        for p in grok_res_paths:
            assert gidx_rows[p][0] == 4, f"Res entry flags!=4: {p} got {gidx_rows[p][0]}"
            assert gz.read(p) == (grok_runtime_dir / p).read_bytes(), f"Grok res mismatch: {p}"

        assert len(grok_asset_paths) == 270, len(grok_asset_paths)
        assert {"assets/image/ananke/logo.png", "assets/image/ananke/themes/t13.png", "assets/image/ananke/ui/icon_scroll.png", "assets/image/image_flags_ananke.png", "assets/ui/ad124/paper_large.png"}.issubset(grok_asset_set)
        for p in grok_asset_paths:
            assert gidx_rows[p][0] == 2, f"Grok asset entry flags!=2: {p} got {gidx_rows[p][0]}"
            assert gz.read(p) == (grok_runtime_dir / p).read_bytes(), f"Grok asset mismatch: {p}"

        assert len(placeholder_paths) == 108 and len(active_placeholder_paths) == 108, (len(placeholder_paths), len(active_placeholder_paths))
        assert len(retained_paths) == 974
        for src_dir, rels in ((placeholders_dir, active_placeholder_paths), (retained_dir, retained_paths)):
            for p in rels:
                assert gidx_rows[p][0] == 2, f"Plain image entry should have flags==2: {p} got {gidx_rows[p][0]}"
                assert gz.read(p) == (src_dir / p).read_bytes(), f"Image content mismatch: {p}"

        forbidden_save_tokens = ("ananke_save_meta.json", "README_全解锁测试档使用说明.txt", "headquarter.sav", "headquarter.bak", "Full-Unlock")
        for name in gz.namelist():
            for tok in forbidden_save_tokens:
                assert tok not in name, f"Test save leakage detected in formal game APK: {name}"

    report = {
        "schema": 1,
        "status": "PASS",
        "state": "host_executed",
        "device_validated": False,
        "gameApk": {
            "path": str(game_apk.resolve().relative_to(ROOT)),
            "bytes": game_apk.stat().st_size,
            "sha256": sha256_file(game_apk),
            "signerCertSHA256": game_cert_sha,
            "libeuropeanWar6w": {
                "sha256": engine_sha,
                **offsets["lib/arm64-v8a/libeuropean-war-6w.so"],
            },
            "libew6guard": {
                "size": len(guard_bytes),
                **offsets["lib/arm64-v8a/libew6guard.so"],
            },
            "resourcesArsc": offsets["resources.arsc"],
        },
        "installerApk": {
            "path": str(installer_apk.resolve().relative_to(ROOT)),
            "bytes": installer_apk.stat().st_size,
            "sha256": sha256_file(installer_apk),
        },
        "gates": {
            "gate1_signature_and_16kb_align": "PASS",
            "gate2_package_label_providers": "PASS",
            "gate3_native_engine_integrity": "PASS",
            "gate4_guard_puf82_gidx_unit_while": f"PASS ({gidx_count} gidx rows checked, {len(blake_check_paths)} BLAKE2b verified)",
            "gate5_sealed_data_and_nonnull_xml": f"PASS ({len(sealed_paths)} EW6GRD1 files decrypted & schema-verified, 0 json_e mutated)",
            "gate6_grok_fonts_dex7_and_no_test_save_leak": f"PASS ({len(grok_res_paths)} res + {len(grok_asset_paths)} assets + {len(font_paths)} bold fonts + classes7.dex + {len(active_placeholder_paths)} active placeholders + {len(retained_paths)} retained covers, 0 test-save leak)",
        },
    }
    out_report.parent.mkdir(parents=True, exist_ok=True)
    out_report.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return report


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--game-apk", type=Path, default=DEFAULT_GAME_APK)
    ap.add_argument("--installer-apk", type=Path, default=DEFAULT_INSTALLER_APK)
    ap.add_argument("--stock-apk", type=Path, default=DEFAULT_STOCK_APK)
    ap.add_argument("--guard-template", type=Path, default=DEFAULT_GUARD_TEMPLATE)
    ap.add_argument("--cert-envelope", type=Path, default=DEFAULT_CERT_ENVELOPE)
    ap.add_argument("--native-report", type=Path, default=DEFAULT_NATIVE_REPORT)
    ap.add_argument("--sealed-dir", type=Path, default=DEFAULT_SEALED_DIR)
    ap.add_argument("--placeholders", type=Path, default=DEFAULT_PLACEHOLDERS)
    ap.add_argument("--retained", type=Path, default=DEFAULT_RETAINED)
    ap.add_argument("--grok-runtime", type=Path, default=DEFAULT_GROK_RUNTIME)
    ap.add_argument("--fonts-dir", type=Path, default=DEFAULT_FONTS_DIR)
    ap.add_argument("--bridge-dex", type=Path, default=DEFAULT_GAME_BRIDGE_DEX)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT_REPORT)
    args = ap.parse_args()
    verify_apk(
        args.game_apk, args.installer_apk, args.stock_apk,
        args.guard_template, args.cert_envelope, args.native_report,
        args.sealed_dir, args.placeholders, args.retained,
        args.grok_runtime, args.fonts_dir, args.bridge_dex,
        args.out,
    )
