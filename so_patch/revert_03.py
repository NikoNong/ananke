#!/usr/bin/env python3
"""Revert ANANKE88 SO-PATCH 03 (Map-layer facing overlay hook) back to baseline bytes and verify MD5."""
from __future__ import annotations

import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "so_patch"))
sys.path.insert(0, str(ROOT / "tools"))

from patch_03 import get_patch_03_chunks
from patch_common import STOCK_SO_MD5, STOCK_SO_PATH, md5_bytes, revert_chunks
from unicorn_ew6_helper import parse_elf_image


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("in_so", type=Path, help="Patched libeuropean-war-6w.so path")
    ap.add_argument("out_so", type=Path, help="Output reverted libeuropean-war-6w.so path")
    ap.add_argument("--allow-other-patches", action="store_true", help="Do not require final MD5 == stock if other patches remain")
    args = ap.parse_args()

    stock_img = parse_elf_image("libeuropean-war-6w.so", STOCK_SO_PATH.read_bytes(), 0x10000000)
    chunks = get_patch_03_chunks(stock_img)
    reverted = revert_chunks(args.in_so.read_bytes(), chunks)
    args.out_so.parent.mkdir(parents=True, exist_ok=True)
    args.out_so.write_bytes(reverted)
    got_md5 = md5_bytes(reverted)
    print(f"Reverted Patch 03 -> {args.out_so} | md5={got_md5} | stock_md5={STOCK_SO_MD5}")
    if not args.allow_other_patches and got_md5 != STOCK_SO_MD5:
        raise SystemExit(f"ERROR: Reverted MD5 {got_md5} != baseline {STOCK_SO_MD5}")


if __name__ == "__main__":
    main()
