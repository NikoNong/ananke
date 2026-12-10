#!/usr/bin/env python3
"""Download main BGM 54 WAVs and preview Gemini media packages from Google Drive."""
from __future__ import annotations

import concurrent.futures
import hashlib
import os
import re
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT_ROOT = ROOT / "vendor" / "ag10_media"

FOLDERS = [
    ("bgm", "1QkAGQ7NrSrREBP6YOa06B02OQxIja6sB", False),
    ("Art05b_zips", "1AIjqBX9AoBbadOMqMmUcdRhQHDapxeAf", True),
    ("Art06b_zips", "1MzbjmfRtSgQlwINGE-KF8uO43f6kzoPM", True),
    ("FA02_zips", "1a9Rta8JQIPgbpk6J5JVGxwCg6H5yztzq", True),
    ("R07_zips", "1Kd2QUeDWqYB-2vyIFyI87RKsENttWPa_", True),
]


def list_folder(fid: str) -> list[tuple[str, str]]:
    url = f"https://drive.google.com/embeddedfolderview?id={fid}#list"
    html = urllib.request.urlopen(url, timeout=20).read().decode("utf-8", errors="replace")
    return re.findall(
        r'flip-entry" id="entry-([^"]+)".*?<div class="flip-entry-title">([^<]+)</div>',
        html,
        re.S,
    )


def download_file(fid: str, dest: Path) -> tuple[str, int]:
    dest.parent.mkdir(parents=True, exist_ok=True)
    if dest.is_file() and dest.stat().st_size > 256:
        return str(dest), dest.stat().st_size
    if len(fid) >= 40:
        url = f"https://docs.google.com/document/d/{fid}/export?format=txt"
    else:
        url = f"https://drive.usercontent.google.com/download?id={fid}&export=download&confirm=t"
    req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
    tmp = dest.with_suffix(dest.suffix + ".part")
    sz = 0
    with urllib.request.urlopen(req, timeout=120) as resp, open(tmp, "wb") as fh:
        while True:
            chunk = resp.read(1 << 20)
            if not chunk:
                break
            fh.write(chunk)
            sz += len(chunk)
    tmp.replace(dest)
    return str(dest), sz


def main() -> None:
    OUT_ROOT.mkdir(parents=True, exist_ok=True)
    tasks: list[tuple[str, Path, str | None]] = []
    for name, fid, is_zip_dir in FOLDERS:
        items = list_folder(fid)
        print(f"[LIST] {name}: {len(items)} entries", flush=True)
        for eid, title in items:
            title = title.strip()
            if name == "bgm":
                if not title.lower().endswith((".wav", ".csv")):
                    continue
                tasks.append((eid, OUT_ROOT / "bgm" / title, None))
            else:
                if not title.lower().endswith((".zip", ".md", ".csv")):
                    continue
                unpack_tag = name.replace("_zips", "")
                tasks.append((eid, OUT_ROOT / name / title, unpack_tag if title.lower().endswith(".zip") else None))

    print(f"[DL] Downloading {len(tasks)} files with 6 workers...", flush=True)
    to_unpack: list[tuple[Path, Path]] = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=6) as ex:
        fut_map = {ex.submit(download_file, eid, dest): (dest, utag) for eid, dest, utag in tasks}
        done = 0
        for fut in concurrent.futures.as_completed(fut_map):
            dest, utag = fut_map[fut]
            done += 1
            path_s, sz = fut.result()
            print(f"[{done}/{len(tasks)}] {dest.name} ({sz:,} B)", flush=True)
            if utag:
                to_unpack.append((dest, OUT_ROOT / utag))

    for zpath, udir in sorted(to_unpack):
        udir.mkdir(parents=True, exist_ok=True)
        if zipfile.is_zipfile(zpath):
            with zipfile.ZipFile(zpath) as zf:
                zf.extractall(udir)
            print(f"[UNPACK] {zpath.name} -> {udir}", flush=True)
    print("[DONE] All media fetched and unpacked.", flush=True)


if __name__ == "__main__":
    main()
