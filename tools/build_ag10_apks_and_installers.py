#!/usr/bin/env python3
"""AG10 End-to-End Purgatory 12.9 Installer, Main Game APK, 4 Patch-03 Switch-Combo Installers,
2 N1.3.3 Fallback Game APKs, Unsealed Final Tree, `asset_diff*.csv`, and Signing Evidence Builder.

Strict compliance with `补充工单 10`:
- `N0.8.1`: Generates `asset_diff.csv`, `reports/asset_diff_fallback_L1.csv`, and `reports/asset_diff_fallback_L2.csv`
  (`路径,原md5,新md5,类型,工单条目`) directly comparing `vendor/stock/ttzl12.9_stock.apk` against each built Game APK.
- `N0.9.1` & `N0.9.2`: Signs every Installer and Game APK with `v1 + v2 + v3` (`16 KiB` `.so` page alignment) using
  `build/keystore/ananke-dev.jks` (cert SHA-256 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729`,
  passphrase read strictly from `ANANKE_KS_PASS` env var — never printed or logged), then invokes
  `tools/extract_apk_signing_info.py --require-v1` to write `reports/aapt_badging.txt` & `reports/apksigner_out.txt`.
- `N1.3.1` & `N1.3.3`: Pairs all Patch-02 APKs with `2048x2048` `assets/ew7_visuals/towns/houses.png` and
  `188`-row `assets/json/ew7_visuals/TownVisualSettings.json` (except Fallback L1 which pairs Patch-02 + `2048x2048`
  `houses.png` + stock `68`-row `TownVisualSettings.json`, and Fallback L2 which pairs stock `.so` + stock `1024x1024`
  `houses.png` + stock `68`-row `TownVisualSettings.json`).
- `N1.5.3` & `N5.3`: Emits all 4 `facing.arrow` x `facing.rear_highlight` combination installers.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from build_installer import build_xor_delta, ensure_dev_keystore, ensure_launcher_icon, strip_jar_for_d8

STOCK_APK = ROOT / "vendor/stock/ttzl12.9_stock.apk"
STOCK_SO = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
EW_P123_SO = ROOT / "build/ag10_so/combined_123/libeuropean-war-6w.so"
EW_P2_SO = ROOT / "build/ag10_so/single_02/libeuropean-war-6w.so"

PATCHED_META_129 = ROOT / "build/patched_meta_129"
GAME_BRIDGE_DEX = ROOT / "build/game_bridge/classes7.dex"
GROK_RES_DIR = ROOT / "build/grok_runtime_assets/res"
NEW_ASSETS_DIR = ROOT / "build/ag10_new_assets/assets"
STOCK_UNSEALED_DIR = ROOT / "build/stock_129_unsealed"

HOUSES_2048_PNG = ROOT / "assets_patch02/houses_2048_placeholder_calibration.png"
TOWN_VISUAL_188_JSON = ROOT / "assets_patch02/TownVisualSettings_188.json"

GUARD_TEMPLATE = ROOT / "build/toolchain/guard/original-guard-template.bin"
CERT_ENVELOPE = ROOT / "build/toolchain/guard/certificate-envelope.bin"
BCPROV_JAR = ROOT / "build/toolchain/libs/bcprov-jdk18on-1.80.jar"
KEYSTORE_PATH = ROOT / "build/keystore/ananke-dev.jks"
KEY_ALIAS = "ananke_dev"

INSTALLER_DIR = ROOT / "installer"
BUILD_INSTALLER_DIR = ROOT / "build/installer_129"
DIST_DIR = ROOT / "build/dist"
UNSEALED_FINAL_DIR = ROOT / "build/ag10_unsealed_final"

ANDROID_SDK = Path(os.environ.get("ANDROID_HOME", "/opt/android-sdk"))
BUILD_TOOLS = ANDROID_SDK / "build-tools/35.0.0"
ANDROID_JAR = ANDROID_SDK / "platforms/android-34/android.jar"
APKSIGNER_JAR = BUILD_TOOLS / "lib/apksigner.jar"

VERSION_CODE = "10010"
VERSION_NAME = "1.0.0-ag10"
EXPECTED_STOCK_BYTES = 2662805461
EXPECTED_STOCK_SHA256 = "77310eaf1ad0aa94ada14bbf73760936c783b7577569b03ab73304e68b1dc7c6"


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for ch in iter(lambda: f.read(1 << 20), b""):
            h.update(ch)
    return h.hexdigest()


def md5_zip_entry(zf: zipfile.ZipFile, name: str) -> str:
    h = hashlib.md5()
    with zf.open(name) as f:
        for ch in iter(lambda: f.read(1 << 20), b""):
            h.update(ch)
    return h.hexdigest()


def build_facing_config_bytes(base_lua: str, arrow_on: bool, rear_on: bool) -> bytes:
    if arrow_on and rear_on:
        assert "arrow          = true," in base_lua and "rear_highlight = true," in base_lua
        return base_lua.encode("utf-8")
    s, n1 = re.subn(
        r"^(\s*arrow\s*=\s*)(true|false)(,.*)$",
        rf"\g<1>{'true' if arrow_on else 'false'}\g<3>",
        base_lua,
        count=1,
        flags=re.MULTILINE,
    )
    s, n2 = re.subn(
        r"^(\s*rear_highlight\s*=\s*)(true|false)(,.*)$",
        rf"\g<1>{'true' if rear_on else 'false'}\g<3>",
        s,
        count=1,
        flags=re.MULTILINE,
    )
    if n1 != 1 or n2 != 1:
        raise RuntimeError(f"Failed to toggle facing switches in ANANKE88_config.lua (n1={n1}, n2={n2})")
    return s.encode("utf-8")


def classify_work_order_item(path: str, mode_tag: str = "main") -> str:
    if path == "lib/arm64-v8a/libeuropean-war-6w.so":
        return "N1.3" if mode_tag == "fallback_l1" else "N1.2;N1.3;N1.4;N3.2"
    if path in ("lib/arm64-v8a/libew6guard.so", "assets/unit_while.bin", "assets/ew6guard/runtime.gidx"):
        return "N0.9;N1.3"
    if path in ("AndroidManifest.xml", "resources.arsc", "classes7.dex") or path.startswith("res/"):
        return "N0.9"
    if path in ("assets/ew7_visuals/towns/houses.png", "assets/json/ew7_visuals/TownVisualSettings.json"):
        return "N1.3"
    if path == "assets/lua/ANANKE88_config.lua":
        return "N1.2;N1.4;N1.6"
    if path == "assets/lua/ananke88_knockback.lua":
        return "N1.2"
    if path == "assets/lua/ananke88_facing_overlay.lua":
        return "N1.4"
    if path == "assets/lua/ananke_holiday_events.lua":
        return "N4.2;N4.3;N4.4"
    if path == "assets/lua/gs_greenbox.lua":
        return "N1.2;N1.4;N4.3"
    if path in (
        "assets/world92.bin",
        "assets/map92.bin",
        "assets/map92_hd.bin",
        "assets/map92_textpos.xml",
        "assets/maptext.bin",
        "assets/ew7_visuals/maps/water92.png",
        "assets/config/def_map.xml",
        "assets/config/def_tacticalmap.xml",
    ) or path.startswith("assets/map/map92_"):
        return "N2.3;N3.4"
    if re.match(r"^assets/(world|map)\d+(_hd)?\.bin$", path) or path.startswith("assets/map/map3"):
        return "N2.3"
    if path.startswith("assets/stage/conquest"):
        return "N2.2;N3.4;N3.5"
    if path.startswith("assets/stage/stage293"):
        return "N4.2"
    if path.startswith("assets/stage/"):
        return "N2.3;N3.5"
    if path.startswith("assets/font/"):
        return "N0.12"
    if path.startswith("assets/audio/16/") or "evt_" in path or "/2930" in path or "/2931" in path:
        return "N4.1;N4.2"
    if path.startswith("assets/audio/") or path.startswith("assets/sound/"):
        return "N2.2"
    if path.startswith("assets/ew7_visuals/portraits/") or path in (
        "assets/json/ew7_visuals/PortraitVisualSettings.json",
        "assets/json/ew7_visuals/DynamicGeneralSkins.json",
    ):
        return "N2.4;N4.2"
    if path.startswith("assets/image_ananke_") or path == "assets/image_resource.xml":
        return "N2.2;N3.6;N4.2"
    if path.startswith("assets/"):
        return "N2.2;N3.4;N3.6;N4.2"
    return "N0.8"


def generate_asset_diff_csv(stock_apk: Path, game_apk: Path, out_csv: Path, mode_tag: str = "main") -> int:
    skip = lambda n: n.startswith("META-INF/") and n.upper().endswith((".SF", ".RSA", ".EC", ".DSA", ".MF"))
    rows: list[list[str]] = []
    with zipfile.ZipFile(stock_apk, "r") as sz, zipfile.ZipFile(game_apk, "r") as gz:
        sn = set(sz.namelist())
        gn = set(gz.namelist())
        for n in sorted(sn | gn):
            if skip(n) or n.endswith("/"):
                continue
            if n not in gn:
                rows.append([n, md5_zip_entry(sz, n), "", "删除", classify_work_order_item(n, mode_tag)])
            elif n not in sn:
                rows.append([n, "", md5_zip_entry(gz, n), "新增", classify_work_order_item(n, mode_tag)])
            else:
                si = sz.getinfo(n)
                gi = gz.getinfo(n)
                if si.CRC == gi.CRC and si.file_size == gi.file_size:
                    continue
                m0 = md5_zip_entry(sz, n)
                m1 = md5_zip_entry(gz, n)
                if m0 != m1:
                    rows.append([n, m0, m1, "修改", classify_work_order_item(n, mode_tag)])

    out_csv.parent.mkdir(parents=True, exist_ok=True)
    with out_csv.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["路径", "原md5", "新md5", "类型", "工单条目"])
        w.writerows(rows)
    return len(rows)


def compile_installer_base() -> tuple[Path, list[Path], str]:
    """Compile installer resources (`base_unaligned.apk` without payload) and Java classes/DEXes once."""
    ensure_launcher_icon()
    ensure_dev_keystore()

    if BUILD_INSTALLER_DIR.exists():
        shutil.rmtree(BUILD_INSTALLER_DIR)
    res_zip = BUILD_INSTALLER_DIR / "res.zip"
    gen_dir = BUILD_INSTALLER_DIR / "gen"
    cls_dir = BUILD_INSTALLER_DIR / "classes"
    dex_dir = BUILD_INSTALLER_DIR / "dex"
    for d in (gen_dir, cls_dir, dex_dir, DIST_DIR):
        d.mkdir(parents=True, exist_ok=True)

    subprocess.check_call([
        str(BUILD_TOOLS / "aapt2"), "compile",
        "--dir", str(INSTALLER_DIR / "res"),
        "-o", str(res_zip),
    ])
    base_res_apk = BUILD_INSTALLER_DIR / "base_res.apk"
    subprocess.check_call([
        str(BUILD_TOOLS / "aapt2"), "link",
        "-o", str(base_res_apk),
        "-I", str(ANDROID_JAR),
        "--manifest", str(INSTALLER_DIR / "AndroidManifest.xml"),
        "--java", str(gen_dir),
        "--min-sdk-version", "26",
        "--target-sdk-version", "34",
        "--version-code", VERSION_CODE,
        "--version-name", VERSION_NAME,
        str(res_zip),
    ])

    java_files = sorted(
        [str(p) for p in (INSTALLER_DIR / "src").rglob("*.java")]
        + [str(p) for p in gen_dir.rglob("*.java")]
    )
    javac_cp = os.pathsep.join([str(ANDROID_JAR), str(BCPROV_JAR), str(APKSIGNER_JAR)])
    subprocess.check_call([
        "javac", "--release", "17",
        "-Xlint:unchecked",
        "-classpath", javac_cp,
        "-d", str(cls_dir),
        *java_files,
    ])

    clean_bcprov = strip_jar_for_d8(BCPROV_JAR, BUILD_INSTALLER_DIR / "clean_bcprov.jar")
    clean_apksig = strip_jar_for_d8(APKSIGNER_JAR, BUILD_INSTALLER_DIR / "clean_apksigner.jar")
    app_classes_jar = BUILD_INSTALLER_DIR / "installer_app.jar"
    with zipfile.ZipFile(app_classes_jar, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for p in sorted(cls_dir.rglob("*.class")):
            zf.write(p, str(p.relative_to(cls_dir)))

    subprocess.check_call([
        str(BUILD_TOOLS / "d8"),
        "--min-api", "26",
        "--lib", str(ANDROID_JAR),
        "--output", str(dex_dir),
        str(app_classes_jar),
        str(clean_bcprov),
        str(clean_apksig),
    ])
    dex_files = sorted(dex_dir.glob("classes*.dex"))
    if not dex_files:
        raise RuntimeError("d8 produced no classes*.dex")

    host_cp = os.pathsep.join([str(cls_dir), str(BCPROV_JAR), str(APKSIGNER_JAR)])
    return base_res_apk, dex_files, host_cp


def pack_and_sign_installer(
    base_res_apk: Path,
    dex_files: list[Path],
    payload_files: dict[str, Path],
    out_apk: Path,
    work_dir: Path,
) -> None:
    work_dir.mkdir(parents=True, exist_ok=True)
    unaligned = work_dir / "unaligned.apk"
    aligned = work_dir / "aligned.apk"
    shutil.copy2(base_res_apk, unaligned)
    with zipfile.ZipFile(unaligned, "a") as zf:
        for dex in dex_files:
            zf.write(dex, dex.name, compress_type=zipfile.ZIP_DEFLATED)
        for rel_name, src_p in sorted(payload_files.items()):
            ctype = zipfile.ZIP_STORED if src_p.suffix == ".zip" else zipfile.ZIP_DEFLATED
            zf.write(src_p, f"assets/payload/{rel_name}", compress_type=ctype)

    subprocess.check_call([
        str(BUILD_TOOLS / "zipalign"), "-P", "16", "-f", "4",
        str(unaligned), str(aligned),
    ])
    out_apk.parent.mkdir(parents=True, exist_ok=True)
    if out_apk.exists():
        out_apk.unlink()
    subprocess.check_call([
        str(BUILD_TOOLS / "apksigner"), "sign",
        "--min-sdk-version", "26",
        "--v1-signing-enabled", "true",
        "--v2-signing-enabled", "true",
        "--v3-signing-enabled", "true",
        "--v4-signing-enabled", "false",
        "--ks", str(KEYSTORE_PATH),
        "--ks-key-alias", KEY_ALIAS,
        "--ks-pass", "env:ANANKE_KS_PASS",
        "--key-pass", "env:ANANKE_KS_PASS",
        "--out", str(out_apk),
        str(aligned),
    ])
    subprocess.check_call([
        str(BUILD_TOOLS / "zipalign"), "-c", "-P", "16", "4", str(out_apk)
    ])


def run_host_assembler(host_cp: str, installer_apk: Path, out_game_apk: Path) -> None:
    if out_game_apk.exists():
        out_game_apk.unlink()
    subprocess.check_call([
        "java",
        "-Xmx6g",
        "-cp", host_cp,
        "cn.lucian.ananke.installer.AnankeHostAssemblerMain",
        str(STOCK_APK),
        str(installer_apk),
        str(KEYSTORE_PATH),
        KEY_ALIAS,
        str(out_game_apk),
    ])
    subprocess.check_call([
        str(BUILD_TOOLS / "zipalign"), "-c", "-P", "16", "4", str(out_game_apk)
    ])


def build_unsealed_final_tree(main_game_apk: Path, out_dir: Path) -> int:
    """Create `<新游戏APK全量解封目录>` (`build/ag10_unsealed_final`) for `integration_check.py --unsealed`:
    - Starts from clean `build/stock_129_unsealed` (via hardlinks where unmodified so it builds in <3s and zero extra GBs),
    - Overlays every non-`EW6GRD1` entry modified/added in `main_game_apk` directly from `main_game_apk`!
    """
    if out_dir.exists():
        shutil.rmtree(out_dir)
    shutil.copytree(STOCK_UNSEALED_DIR, out_dir, copy_function=os.link)

    updated = 0
    with zipfile.ZipFile(STOCK_APK, "r") as sz, zipfile.ZipFile(main_game_apk, "r") as gz:
        sn = set(sz.namelist())
        for n in gz.namelist():
            if n.endswith("/") or (n.startswith("META-INF/") and n.upper().endswith((".SF", ".RSA", ".EC", ".DSA", ".MF"))):
                continue
            need_write = False
            if n not in sn:
                need_write = True
            else:
                si = sz.getinfo(n)
                gi = gz.getinfo(n)
                if si.CRC != gi.CRC or si.file_size != gi.file_size:
                    need_write = True
            if need_write:
                data = gz.read(n)
                if data.startswith(b"EW6GRD1\x00"):
                    raise RuntimeError(f"Unexpected EW6GRD1 sealed modified asset in {main_game_apk}: {n}")
                dst = out_dir / n
                if dst.exists():
                    dst.unlink()
                dst.parent.mkdir(parents=True, exist_ok=True)
                dst.write_bytes(data)
                updated += 1
    return updated


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--skip-unsealed-tree", action="store_true")
    args = ap.parse_args()

    if not os.environ.get("ANANKE_KS_PASS"):
        raise SystemExit("ERROR: ANANKE_KS_PASS environment variable is required (never hardcode passwords).")

    for req in (
        STOCK_APK,
        STOCK_SO,
        EW_P123_SO,
        EW_P2_SO,
        PATCHED_META_129 / "AndroidManifest.xml",
        PATCHED_META_129 / "resources.arsc",
        GAME_BRIDGE_DEX,
        NEW_ASSETS_DIR,
        STOCK_UNSEALED_DIR,
        HOUSES_2048_PNG,
        TOWN_VISUAL_188_JSON,
        GUARD_TEMPLATE,
        CERT_ENVELOPE,
    ):
        if not req.exists():
            raise FileNotFoundError(f"Missing required AG10 APK build input: {req}")

    if STOCK_APK.stat().st_size != EXPECTED_STOCK_BYTES:
        raise ValueError(f"Stock 12.9 APK byte size mismatch: {STOCK_APK.stat().st_size}")

    print("[1/7] Compiling ANANKE Installer 1.0.0-ag10 (Purgatory 12.9) resources & DEX...", flush=True)
    base_res_apk, dex_files, host_cp = compile_installer_base()

    man_path = PATCHED_META_129 / "AndroidManifest.xml"
    arsc_path = PATCHED_META_129 / "resources.arsc"
    man_sha = sha256_file(man_path)
    arsc_sha = sha256_file(arsc_path)
    guard_sha = sha256_file(GUARD_TEMPLATE)
    env_sha = sha256_file(CERT_ENVELOPE)

    stock_so_bytes = STOCK_SO.read_bytes()
    ew_p123_bytes = EW_P123_SO.read_bytes()
    ew_p2_bytes = EW_P2_SO.read_bytes()
    stock_so_sha = sha256_bytes(stock_so_bytes)

    delta_p123 = build_xor_delta(stock_so_bytes, ew_p123_bytes)
    delta_p123_path = BUILD_INSTALLER_DIR / "game_p123.delta"
    delta_p123_path.write_bytes(delta_p123)

    base_cfg_lua = (ROOT / "src/lua/ANANKE88_config.lua").read_text(encoding="utf-8")
    kb_lua_path = ROOT / "src/lua/ananke88_knockback.lua"
    fo_lua_path = ROOT / "src/lua/ananke88_facing_overlay.lua"

    # Paths placed in overlay.zip (metadata, DEX, launcher icons, and ANANKE88 Lua files so combo installers only swap overlay.zip!)
    overlay_reserved: set[str] = {
        "AndroidManifest.xml",
        "resources.arsc",
        "classes7.dex",
        "assets/lua/ANANKE88_config.lua",
        "assets/lua/ananke88_knockback.lua",
        "assets/lua/ananke88_facing_overlay.lua",
    }
    res_icons: list[tuple[str, Path]] = []
    if GROK_RES_DIR.is_dir():
        for p in sorted(GROK_RES_DIR.rglob("*")):
            if p.is_file():
                rel = f"res/{p.relative_to(GROK_RES_DIR).as_posix()}"
                overlay_reserved.add(rel)
                res_icons.append((rel, p))

    print("[2/7] Building shared content.zip (all AG10 converted assets + Patch-02 2048 houses & 188 TownVisual rows)...", flush=True)
    content_zip_main = BUILD_INSTALLER_DIR / "content_main.zip"
    content_paths: set[str] = set()
    # Compression choice: store already-compressed binary media (mp3, pkm, png, webp, ogg) at level 1/STORED for speed, deflate JSON/XML/BTL/OTF
    fast_store_exts = {".mp3", ".pkm", ".png", ".webp", ".ogg"}
    with zipfile.ZipFile(content_zip_main, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        zf.write(HOUSES_2048_PNG, "assets/ew7_visuals/towns/houses.png", compress_type=zipfile.ZIP_STORED)
        content_paths.add("assets/ew7_visuals/towns/houses.png")
        zf.write(TOWN_VISUAL_188_JSON, "assets/json/ew7_visuals/TownVisualSettings.json", compress_type=zipfile.ZIP_DEFLATED)
        content_paths.add("assets/json/ew7_visuals/TownVisualSettings.json")

        for p in sorted(NEW_ASSETS_DIR.rglob("*")):
            if not p.is_file():
                continue
            rel = f"assets/{p.relative_to(NEW_ASSETS_DIR).as_posix()}"
            if rel in overlay_reserved or rel in content_paths:
                continue
            content_paths.add(rel)
            ctype = zipfile.ZIP_STORED if p.suffix.lower() in fast_store_exts else zipfile.ZIP_DEFLATED
            zf.write(p, rel, compress_type=ctype)
    content_main_sha = sha256_file(content_zip_main)
    print(f"      content_main.zip entries={len(content_paths)} bytes={content_zip_main.stat().st_size}", flush=True)

    def make_overlay_and_props(tag: str, arrow_on: bool, rear_on: bool, so_bytes: bytes, delta_path: Path, c_zip: Path, c_sha: str, extra_overlay: dict[str, Path] | None = None) -> dict[str, Path]:
        wdir = BUILD_INSTALLER_DIR / f"payload_{tag}"
        wdir.mkdir(parents=True, exist_ok=True)
        ov_zip = wdir / "overlay.zip"
        with zipfile.ZipFile(ov_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
            zf.write(man_path, "AndroidManifest.xml")
            zf.write(arsc_path, "resources.arsc")
            zf.write(GAME_BRIDGE_DEX, "classes7.dex")
            for rel, ip in res_icons:
                zf.write(ip, rel)
            if extra_overlay is None:
                zf.writestr("assets/lua/ANANKE88_config.lua", build_facing_config_bytes(base_cfg_lua, arrow_on, rear_on))
                zf.write(kb_lua_path, "assets/lua/ananke88_knockback.lua")
                zf.write(fo_lua_path, "assets/lua/ananke88_facing_overlay.lua")
            else:
                for rel, ep in sorted(extra_overlay.items()):
                    zf.write(ep, rel)
        props = {
            "profile": "ananke-12.9",
            "original": EXPECTED_STOCK_SHA256,
            "originalBytes": str(EXPECTED_STOCK_BYTES),
            "engineBase": stock_so_sha,
            "engineBytes": str(len(so_bytes)),
            "engineResult": sha256_bytes(so_bytes),
            "overlay": sha256_file(ov_zip),
            "content": c_sha,
            "delta": sha256_file(delta_path),
            "guardTemplate": guard_sha,
            "certificateEnvelope": env_sha,
            "manifest": man_sha,
            "resources": arsc_sha,
        }
        props_p = wdir / "patch.properties"
        props_p.write_text("\n".join(f"{k}={v}" for k, v in props.items()) + "\n", encoding="utf-8")
        return {
            "overlay.zip": ov_zip,
            "content.zip": c_zip,
            "game.delta": delta_path,
            "original-guard-template.bin": GUARD_TEMPLATE,
            "certificate-envelope.bin": CERT_ENVELOPE,
            "patch.properties": props_p,
        }

    print("[3/7] Packing & v1+v2+v3 signing Main Installer + 4 Patch-03 Facing-Switch-Combo Installers...", flush=True)
    main_installer_apk = DIST_DIR / f"ANANKE-Installer-{VERSION_NAME}.apk"
    main_payload = make_overlay_and_props("main", True, True, ew_p123_bytes, delta_p123_path, content_zip_main, content_main_sha)
    pack_and_sign_installer(base_res_apk, dex_files, main_payload, main_installer_apk, BUILD_INSTALLER_DIR / "sign_main")

    combo_apks: list[tuple[str, Path]] = []
    for a_bit, r_bit in [(1, 1), (1, 0), (0, 1), (0, 0)]:
        tag = f"arrow{a_bit}_rear{r_bit}"
        c_apk = DIST_DIR / f"ANANKE-Installer-{VERSION_NAME}-facing-arrow{a_bit}-rear{r_bit}.apk"
        c_payload = make_overlay_and_props(tag, bool(a_bit), bool(r_bit), ew_p123_bytes, delta_p123_path, content_zip_main, content_main_sha)
        pack_and_sign_installer(base_res_apk, dex_files, c_payload, c_apk, BUILD_INSTALLER_DIR / f"sign_{tag}")
        combo_apks.append((f"installer_facing_arrow{a_bit}_rear{r_bit}", c_apk))

    print("[4/7] Offline-synthesizing Main Game APK via AnankeHostAssemblerMain...", flush=True)
    main_game_apk = DIST_DIR / f"ANANKE-Game-{VERSION_NAME}.apk"
    run_host_assembler(host_cp, main_installer_apk, main_game_apk)

    print("[5/7] Synthesizing 2 N1.3.3 (工单 05 N7.6) Fallback Game APKs via AnankeHostAssemblerMain...", flush=True)
    empty_content_zip = BUILD_INSTALLER_DIR / "content_empty.zip"
    with zipfile.ZipFile(empty_content_zip, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        pass
    empty_content_sha = sha256_file(empty_content_zip)

    # Fallback L1: Patch-02 .so + 2048x2048 houses.png + stock 68-row TownVisualSettings.json (omitted from overlay so stock 68 rows kept!)
    delta_p2 = build_xor_delta(stock_so_bytes, ew_p2_bytes)
    delta_p2_path = BUILD_INSTALLER_DIR / "game_p2.delta"
    delta_p2_path.write_bytes(delta_p2)
    l1_payload = make_overlay_and_props(
        "fallback_l1",
        False,
        False,
        ew_p2_bytes,
        delta_p2_path,
        empty_content_zip,
        empty_content_sha,
        extra_overlay={"assets/ew7_visuals/towns/houses.png": HOUSES_2048_PNG},
    )
    l1_tmp_inst = BUILD_INSTALLER_DIR / "tmp_installer_fallback_l1.apk"
    pack_and_sign_installer(base_res_apk, dex_files, l1_payload, l1_tmp_inst, BUILD_INSTALLER_DIR / "sign_l1")
    fallback_l1_apk = DIST_DIR / f"ANANKE-Game-{VERSION_NAME}-fallback-L1-stock68rows.apk"
    run_host_assembler(host_cp, l1_tmp_inst, fallback_l1_apk)

    # Fallback L2: Stock .so + Stock 1024x1024 houses.png + Stock 68-row TownVisualSettings.json
    delta_stock_path = BUILD_INSTALLER_DIR / "game_stock.delta"
    delta_stock_path.write_bytes(b"")
    l2_payload = make_overlay_and_props(
        "fallback_l2",
        False,
        False,
        stock_so_bytes,
        delta_stock_path,
        empty_content_zip,
        empty_content_sha,
        extra_overlay={},
    )
    l2_tmp_inst = BUILD_INSTALLER_DIR / "tmp_installer_fallback_l2.apk"
    pack_and_sign_installer(base_res_apk, dex_files, l2_payload, l2_tmp_inst, BUILD_INSTALLER_DIR / "sign_l2")
    fallback_l2_apk = DIST_DIR / f"ANANKE-Game-{VERSION_NAME}-fallback-L2-stock1024.apk"
    run_host_assembler(host_cp, l2_tmp_inst, fallback_l2_apk)

    print("[6/7] Generating asset_diff.csv, fallback asset_diff CSVs, and build/ag10_unsealed_final...", flush=True)
    n_diff_main = generate_asset_diff_csv(STOCK_APK, main_game_apk, ROOT / "asset_diff.csv", "main")
    shutil.copy2(ROOT / "asset_diff.csv", ROOT / "reports/asset_diff.csv")
    n_diff_l1 = generate_asset_diff_csv(STOCK_APK, fallback_l1_apk, ROOT / "reports/asset_diff_fallback_L1.csv", "fallback_l1")
    n_diff_l2 = generate_asset_diff_csv(STOCK_APK, fallback_l2_apk, ROOT / "reports/asset_diff_fallback_L2.csv", "fallback_l2")

    n_unsealed = 0
    if not args.skip_unsealed_tree:
        n_unsealed = build_unsealed_final_tree(main_game_apk, UNSEALED_FINAL_DIR)

    print("[7/7] Extracting verbatim aapt & apksigner outputs (N0.9.1) across all 8 APKs...", flush=True)
    apk_specs = [
        f"main_installer={main_installer_apk}",
        f"main_game={main_game_apk}",
        f"fallback_L1={fallback_l1_apk}",
        f"fallback_L2={fallback_l2_apk}",
        *[f"{lbl}={p}" for lbl, p in combo_apks],
    ]
    cmd = [sys.executable, "-u", str(ROOT / "tools/extract_apk_signing_info.py"), "--require-v1"]
    for s in apk_specs:
        cmd.extend(["--apk", s])
    subprocess.check_call(cmd, cwd=str(ROOT))

    print(
        json.dumps(
            {
                "main_installer": str(main_installer_apk.relative_to(ROOT)),
                "main_game": str(main_game_apk.relative_to(ROOT)),
                "main_game_bytes": main_game_apk.stat().st_size,
                "fallback_l1": str(fallback_l1_apk.relative_to(ROOT)),
                "fallback_l2": str(fallback_l2_apk.relative_to(ROOT)),
                "asset_diff_rows": {"main": n_diff_main, "l1": n_diff_l1, "l2": n_diff_l2},
                "unsealed_overlay_files": n_unsealed,
            },
            ensure_ascii=False,
            indent=2,
        )
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
