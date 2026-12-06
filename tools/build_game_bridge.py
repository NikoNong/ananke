#!/usr/bin/env python3
"""Compile ANANKE game-side SAF bridge into build/game_bridge/classes7.dex and run host validator tests."""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC_DIR = ROOT / "src/game_bridge"
OUT_DIR = ROOT / "build/game_bridge"
ANDROID_SDK = Path(os.environ.get("ANDROID_HOME", "/opt/android-sdk"))
BUILD_TOOLS = ANDROID_SDK / "build-tools/35.0.0"
ANDROID_JAR = ANDROID_SDK / "platforms/android-34/android.jar"


def run(verify_zip: Path | None = None) -> dict:
    cls_host = OUT_DIR / "classes_host"
    cls_dex = OUT_DIR / "classes_dex"
    dex_tmp = OUT_DIR / "dex_tmp"
    for d in (cls_host, cls_dex, dex_tmp):
        if d.exists():
            shutil.rmtree(d)
        d.mkdir(parents=True, exist_ok=True)

    # 1. Host JVM compile + test of pure-Java AnankeSaveValidator + AnankeSaveValidatorTest
    validator_java = SRC_DIR / "cn/lucian/ananke/game/AnankeSaveValidator.java"
    test_java = ROOT / "tests/AnankeSaveValidatorTest.java"
    subprocess.check_call([
        "javac", "--release", "17", "-Xlint:unchecked",
        "-d", str(cls_host),
        str(validator_java), str(test_java),
    ])
    cmd_run = ["java", "-cp", str(cls_host), "cn.lucian.ananke.game.AnankeSaveValidatorTest"]
    if verify_zip is not None:
        cmd_run.append(str(verify_zip))
    test_out = subprocess.check_output(cmd_run, text=True).strip()
    print(test_out)

    # 2. Android compile + D8 dex -> classes7.dex
    bridge_javas = sorted(str(p) for p in SRC_DIR.rglob("*.java"))
    subprocess.check_call([
        "javac", "--release", "17", "-Xlint:unchecked",
        "-classpath", str(ANDROID_JAR),
        "-d", str(cls_dex),
        *bridge_javas,
    ])
    bridge_jar = OUT_DIR / "game_bridge.jar"
    with zipfile.ZipFile(bridge_jar, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for p in sorted(cls_dex.rglob("*.class")):
            zf.write(p, str(p.relative_to(cls_dex)))

    subprocess.check_call([
        str(BUILD_TOOLS / "d8"),
        "--min-api", "21",
        "--lib", str(ANDROID_JAR),
        "--output", str(dex_tmp),
        str(bridge_jar),
    ])
    dex_out = dex_tmp / "classes.dex"
    assert dex_out.is_file(), "d8 did not produce classes.dex"
    target_dex = OUT_DIR / "classes7.dex"
    shutil.copy2(dex_out, target_dex)

    res = {
        "schema": 1,
        "status": "PASS",
        "classes7DexBytes": target_dex.stat().st_size,
        "hostTestOutput": test_out,
    }
    print(json.dumps(res, ensure_ascii=False, indent=2))
    return res


if __name__ == "__main__":
    arg_zip = Path(sys.argv[1]) if len(sys.argv) > 1 else None
    run(arg_zip)
