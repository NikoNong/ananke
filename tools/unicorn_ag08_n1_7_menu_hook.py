#!/usr/bin/env python3
"""Compatibility entry point delegating to `tools/build_ag09_n1_1_n11.py` (AG10 N1.1 full-boot real-.so verification)."""
from __future__ import annotations

import shutil
from pathlib import Path
import build_ag09_n1_1_n11

ROOT = Path(__file__).resolve().parents[1]


def main() -> None:
    build_ag09_n1_1_n11.main()
    src = ROOT / "reports/offline/AG09_N1_1_unicorn_menu_hook.log"
    dst = ROOT / "reports/offline/AG08_N1_7_unicorn_menu_hook.log"
    if src.is_file():
        shutil.copyfile(src, dst)


if __name__ == "__main__":
    main()
