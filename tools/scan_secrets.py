#!/usr/bin/env python3
"""ANANKE pre-delivery & repository-wide secret and key-file scanner (AG05 N1.6 / AG06 N5 / AG07 N1.1).

Rules:
- Never hardcodes or prints any password/token value.
- Reads password strings strictly from environment variables:
    ANANKE_KS_PASS, ANANKE_OLD_KS_PASS, ANANKE_OLD_ZIP_PASS, ANANKE_OLD_P12_PASS
  (plus any ANANKE_SCAN_SECRET_* variables if set).
- Detects key files by both extension (*.jks, *.p12, *.keystore, *.pem, *.seed, *.pk8, *.pfx)
  and binary/text file headers (JKS 0xFEEDFEED, JCEKS 0xCECECECE, PKCS#12 v3 ASN.1 header,
  PEM PRIVATE KEY header), without dumping private key contents.
- Unpacks nested .zip / .apk / .jar archives recursively (including APK classes.dex).
- Exits with code 1 if any hit is found (unless --record-before is passed for pre-remediation baseline logging).
"""
from __future__ import annotations

import argparse
import io
import json
import os
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path

KEY_EXTENSIONS = (".jks", ".p12", ".keystore", ".pem", ".seed", ".pk8", ".pfx")
ARCHIVE_EXTENSIONS = (".zip", ".apk", ".jar")

PEM_PRIVATE_MARKERS = tuple(
    b"-----BEGIN " + kind + b"-----"
    for kind in (
        b"PRIVATE KEY",
        b"RSA PRIVATE KEY",
        b"EC PRIVATE KEY",
        b"DSA PRIVATE KEY",
        b"OPENSSH PRIVATE KEY",
        b"ENCRYPTED PRIVATE KEY",
    )
)

SECRET_ENV_KEYS = (
    ("CLASS1_OLD_KS_PASS", "ANANKE_OLD_KS_PASS"),
    ("CLASS1_NEW_KS_PASS", "ANANKE_KS_PASS"),
    ("CLASS2_OLD_ZIP_PASS", "ANANKE_OLD_ZIP_PASS"),
    ("CLASS3_OLD_P12_PASS", "ANANKE_OLD_P12_PASS"),
)


def load_env_secrets(require_all: bool = False) -> list[tuple[str, bytes]]:
    secrets_list: list[tuple[str, bytes]] = []
    missing: list[str] = []
    for label, env_name in SECRET_ENV_KEYS:
        val = os.environ.get(env_name, "")
        if not val:
            missing.append(env_name)
            continue
        secrets_list.append((label, val.encode("utf-8")))
    for k, v in sorted(os.environ.items()):
        if k.startswith("ANANKE_SCAN_SECRET_") and v:
            secrets_list.append((k, v.encode("utf-8")))
    if require_all and missing:
        raise SystemExit(f"ERROR: Missing required secret scan env vars: {', '.join(missing)}")
    if not secrets_list:
        raise SystemExit(
            "ERROR: No password environment variables provided. "
            "Set ANANKE_KS_PASS / ANANKE_OLD_KS_PASS / ANANKE_OLD_ZIP_PASS / ANANKE_OLD_P12_PASS."
        )
    return secrets_list


def detect_key_header(head: bytes) -> str | None:
    if len(head) >= 4:
        if head[:4] == b"\xfe\xed\xfe\xed":
            return "JKS_MAGIC_FEEDFEED"
        if head[:4] == b"\xce\xce\xce\xce":
            return "JCEKS_MAGIC_CECECECE"
    # PKCS#12 PFX PDU: SEQUENCE (0x30 0x82 len_hi len_lo) -> INTEGER version=3 (0x02 0x01 0x03) -> SEQUENCE contentInfo (0x30 0x82)
    if len(head) >= 12 and head[0] == 0x30 and head[1] == 0x82 and head[4:7] == b"\x02\x01\x03" and head[7] == 0x30:
        return "PKCS12_PFX_V3_ASN1"
    for line in head.splitlines():
        s = line.strip()
        if s in PEM_PRIVATE_MARKERS:
            return "PEM_PRIVATE_KEY_HEADER"
    return None


def is_key_filename(path_str: str) -> bool:
    low = path_str.lower()
    return low.endswith(KEY_EXTENSIONS)


class ScanRecorder:
    def __init__(self) -> None:
        self.key_hits: list[str] = []
        self.pw_hits: list[tuple[str, str, str, int]] = []  # (scope, ref, label, count)
        self.files_scanned = 0
        self.archives_scanned = 0

    def record_key(self, scope: str, ref: str, reason: str) -> None:
        self.key_hits.append(f"[KEYFILE] scope={scope} ref={ref} reason={reason}")

    def record_pw(self, scope: str, ref: str, label: str, count: int) -> None:
        self.pw_hits.append((scope, ref, label, count))


def scan_blob_bytes(
    data: bytes,
    scope: str,
    ref: str,
    secrets_list: list[tuple[str, bytes]],
    rec: ScanRecorder,
    zip_decrypt_pw: bytes | None = None,
    depth: int = 0,
    file_path_on_disk: Path | None = None,
) -> None:
    rec.files_scanned += 1
    if is_key_filename(ref):
        rec.record_key(scope, ref, "extension_match")
        return  # N0.9: never read/inspect private key contents

    hdr_reason = detect_key_header(data[:4096])
    if hdr_reason:
        rec.record_key(scope, ref, hdr_reason)
        return

    low = ref.lower()
    if low.endswith(ARCHIVE_EXTENSIONS) and depth < 5:
        rec.archives_scanned += 1
        try:
            with zipfile.ZipFile(io.BytesIO(data), "r") as zf:
                infos = zf.infolist()
                has_encrypted_entries = False
                for info in infos:
                    if info.filename.endswith("/"):
                        continue
                    child_ref = f"{ref}!/{info.filename}"
                    is_enc = bool(info.flag_bits & 0x1)
                    if is_key_filename(info.filename):
                        rec.record_key(scope, child_ref, f"archive_entry_extension(encrypted={is_enc})")
                        continue
                    if is_enc:
                        has_encrypted_entries = True
                        continue
                    child_bytes = zf.read(info.filename)
                    scan_blob_bytes(
                        child_bytes, scope, child_ref, secrets_list, rec, zip_decrypt_pw, depth + 1
                    )
                if has_encrypted_entries and zip_decrypt_pw and file_path_on_disk is not None:
                    import tempfile
                    excl = [f"*{ext}" for ext in KEY_EXTENSIONS]
                    with tempfile.TemporaryDirectory(prefix="_ananke_zscan_") as tdir:
                        subprocess.run(
                            ["unzip", "-q", "-P", zip_decrypt_pw.decode("utf-8"), str(file_path_on_disk), "-d", tdir, "-x", *excl],
                            stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL,
                            check=False,
                        )
                        tpath = Path(tdir)
                        for sub_p in sorted(tpath.rglob("*")):
                            if sub_p.is_file():
                                rel_sub = sub_p.relative_to(tpath).as_posix()
                                scan_blob_bytes(
                                    sub_p.read_bytes(),
                                    scope,
                                    f"{ref}!/{rel_sub}",
                                    secrets_list,
                                    rec,
                                    zip_decrypt_pw,
                                    depth + 1,
                                )
            return
        except zipfile.BadZipFile:
            pass

    for label, needle in secrets_list:
        cnt = data.count(needle)
        if cnt:
            rec.record_pw(scope, ref, label, cnt)


def scan_worktree(root: Path, secrets_list: list[tuple[str, bytes]], rec: ScanRecorder) -> None:
    skip_top = {".git", "vendor", "build", ".gemini", ".gradle", ".cache", ".android", "upload"}
    for dirpath, dirnames, filenames in os.walk(root):
        rel_dir = Path(dirpath).relative_to(root)
        if rel_dir == Path("."):
            dirnames[:] = [d for d in sorted(dirnames) if d not in skip_top]
        else:
            dirnames.sort()
        for fn in sorted(filenames):
            p = Path(dirpath) / fn
            if p.is_symlink() or not p.is_file():
                continue
            rel = p.relative_to(root).as_posix()
            scope = "pages" if rel.startswith("docs/") else "worktree"
            if is_key_filename(rel):
                rec.files_scanned += 1
                rec.record_key(scope, rel, "extension_match")
                continue
            if p.stat().st_size > 200 * 1024 * 1024:
                continue
            scan_blob_bytes(p.read_bytes(), scope, rel, secrets_list, rec, file_path_on_disk=p)


def scan_git_history(root: Path, secrets_list: list[tuple[str, bytes]], rec: ScanRecorder) -> None:
    revs = subprocess.check_output(["git", "rev-list", "--all"], cwd=root, text=True).splitlines()
    blob_to_locs: dict[str, list[tuple[str, str]]] = {}
    for rev in revs:
        tree = subprocess.check_output(["git", "ls-tree", "-r", rev], cwd=root, text=True).splitlines()
        for entry in tree:
            meta, path = entry.split("\t", 1)
            blob = meta.split()[2]
            if is_key_filename(path):
                rec.record_key("git_history", f"commit={rev} path={path}", "extension_match")
                continue
            blob_to_locs.setdefault(blob, []).append((rev, path))

    if not blob_to_locs:
        return

    proc = subprocess.Popen(
        ["git", "cat-file", "--batch"],
        cwd=root,
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
    )
    out, _ = proc.communicate(("\n".join(blob_to_locs.keys()) + "\n").encode("ascii"))
    pos = 0
    while pos < len(out):
        nl = out.index(b"\n", pos)
        hdr = out[pos:nl].decode("ascii").split()
        blob_sha, _, bsize = hdr[0], hdr[1], int(hdr[2])
        body = out[nl + 1 : nl + 1 + bsize]
        pos = nl + 1 + bsize + 1
        rec.files_scanned += 1
        hdr_reason = detect_key_header(body[:4096])
        if hdr_reason:
            for rev, path in blob_to_locs[blob_sha]:
                rec.record_key("git_history", f"commit={rev} path={path}", hdr_reason)
            continue
        for label, needle in secrets_list:
            cnt = body.count(needle)
            if cnt:
                for rev, path in blob_to_locs[blob_sha]:
                    rec.record_pw("git_history", f"commit={rev} path={path}", label, cnt)


def scan_github_releases(
    repo: str,
    root: Path,
    secrets_list: list[tuple[str, bytes]],
    rec: ScanRecorder,
    use_local_cache: bool = False,
) -> None:
    headers = {"Accept": "application/vnd.github+json", "User-Agent": "ananke-secret-scanner"}
    tok = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
    if tok:
        headers["Authorization"] = f"Bearer {tok}"
    req = urllib.request.Request(f"https://api.github.com/repos/{repo}/releases", headers=headers)
    with urllib.request.urlopen(req, timeout=30) as r:
        rels = json.loads(r.read().decode("utf-8"))

    old_zip_pw = os.environ.get("ANANKE_OLD_ZIP_PASS", "").encode("utf-8") or None
    dist_dir = root / "build/dist"
    tmp_dl = Path("/tmp/_ananke_scan_dl_asset.bin")

    for rel in rels:
        tag = rel["tag_name"]
        for asset in rel.get("assets", []):
            aname = asset["name"]
            ref = f"release:{tag}/{aname}"
            local_cand = dist_dir / aname
            disk_path: Path | None = None
            if use_local_cache and local_cand.is_file() and local_cand.stat().st_size == asset["size"]:
                raw = local_cand.read_bytes()
                disk_path = local_cand
            else:
                dl_headers = {"User-Agent": "ananke-secret-scanner"}
                if tok:
                    dl_headers["Authorization"] = f"Bearer {tok}"
                    dl_headers["Accept"] = "application/octet-stream"
                    dl_url = asset["url"]
                else:
                    dl_url = asset["browser_download_url"]
                with urllib.request.urlopen(urllib.request.Request(dl_url, headers=dl_headers), timeout=180) as ar:
                    raw = ar.read()
                tmp_dl.write_bytes(raw)
                disk_path = tmp_dl
            try:
                scan_blob_bytes(
                    raw,
                    "github_release",
                    ref,
                    secrets_list,
                    rec,
                    zip_decrypt_pw=old_zip_pw,
                    file_path_on_disk=disk_path,
                )
            finally:
                if tmp_dl.exists():
                    tmp_dl.unlink()


def scan_local_misc(secrets_list: list[tuple[str, bytes]], rec: ScanRecorder) -> None:
    hist = Path.home() / ".bash_history"
    if hist.is_file():
        scan_blob_bytes(hist.read_bytes(), "shell_history", str(hist), secrets_list, rec)
    for tdir_str in ("/tmp", "/var/tmp"):
        tdir = Path(tdir_str)
        if not tdir.is_dir():
            continue
        for p in sorted(tdir.iterdir()):
            if p.name == "_ananke_scan_dl_asset.bin":
                continue
            if p.is_symlink() or not p.is_file():
                continue
            if is_key_filename(p.name):
                rec.files_scanned += 1
                rec.record_key("tmp_dir", str(p), "extension_match")
                continue
            if p.stat().st_size > 100 * 1024 * 1024:
                continue
            try:
                scan_blob_bytes(p.read_bytes(), "tmp_dir", str(p), secrets_list, rec, file_path_on_disk=p)
            except PermissionError:
                continue


def scan_target_path(target: Path, secrets_list: list[tuple[str, bytes]], rec: ScanRecorder) -> None:
    if target.is_file():
        scan_blob_bytes(target.read_bytes(), "target", target.as_posix(), secrets_list, rec, file_path_on_disk=target)
    elif target.is_dir():
        for dirpath, dirnames, filenames in os.walk(target):
            dirnames.sort()
            for fn in sorted(filenames):
                p = Path(dirpath) / fn
                if p.is_symlink() or not p.is_file():
                    continue
                rel = p.relative_to(target).as_posix()
                if is_key_filename(rel):
                    rec.files_scanned += 1
                    rec.record_key("target", rel, "extension_match")
                    continue
                scan_blob_bytes(p.read_bytes(), "target", rel, secrets_list, rec, file_path_on_disk=p)
    else:
        raise SystemExit(f"ERROR: Target path does not exist: {target}")


def main() -> None:
    ap = argparse.ArgumentParser(description="ANANKE secret & key-file scanner (zero plaintext output).")
    ap.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    ap.add_argument("--full-audit", action="store_true", help="Scan worktree, Pages, git history, Releases, tmp, shell history")
    ap.add_argument("--repo", default="NikoNong/ananke", help="GitHub owner/repo for --full-audit release scan")
    ap.add_argument("--use-local-release-cache", action="store_true", help="Use byte-size-matched local build/dist files when scanning Releases")
    ap.add_argument("--target", type=Path, action="append", default=[], help="Specific file/zip/directory to scan prior to upload")
    ap.add_argument("--require-all-env", action="store_true", help="Require all 4 standard password env vars to be populated")
    ap.add_argument("--record-before", action="store_true", help="Exit 0 even when hits are found (for pre-remediation baseline log only)")
    ap.add_argument("--out", type=Path, help="Optional output report path")
    args = ap.parse_args()

    secrets_list = load_env_secrets(require_all=args.require_all_env)
    rec = ScanRecorder()

    scopes_run: list[str] = []
    if args.full_audit:
        scopes_run.extend(["worktree", "pages(docs/)", "git_history(--all)", f"github_releases({args.repo})", "tmp_and_shell_history"])
        scan_worktree(args.root, secrets_list, rec)
        scan_git_history(args.root, secrets_list, rec)
        scan_github_releases(args.repo, args.root, secrets_list, rec, use_local_cache=args.use_local_release_cache)
        scan_local_misc(secrets_list, rec)

    for t in args.target:
        scopes_run.append(f"target({t})")
        scan_target_path(t, secrets_list, rec)

    if not scopes_run:
        raise SystemExit("ERROR: Specify --full-audit and/or at least one --target <path>.")

    import hashlib
    target_meta_lines: list[str] = []
    for t in args.target:
        if t.is_file():
            raw_t = t.read_bytes()
            t_sha = hashlib.sha256(raw_t).hexdigest()
            target_meta_lines.append(
                f"TargetFile: {t.as_posix()} | TargetSizeBytes: {len(raw_t)} | TargetSHA256: {t_sha}"
            )

    total_pw_occurrences = sum(c for _, _, _, c in rec.pw_hits)
    lines = [
        "=== ANANKE SECRET & KEY-FILE SCAN REPORT ===",
        f"Scopes: {', '.join(scopes_run)}",
        *target_meta_lines,
        f"PasswordCategoriesLoaded: {', '.join(lbl for lbl, _ in secrets_list)}",
        f"FilesOrBlobsScanned: {rec.files_scanned}",
        f"ArchivesUnpacked: {rec.archives_scanned}",
        f"KeyFileHitsCount: {len(rec.key_hits)}",
        f"PasswordHitLocationsCount: {len(rec.pw_hits)}",
        f"PasswordTotalOccurrences: {total_pw_occurrences}",
        "",
        "--- Key File Hits ---",
    ]
    if rec.key_hits:
        lines.extend(rec.key_hits)
    else:
        lines.append("(none)")

    lines.append("")
    lines.append("--- Password Hits (scope | path_or_commit | category | count) ---")
    if rec.pw_hits:
        for scope, ref, label, cnt in rec.pw_hits:
            lines.append(f"[PASSWORD] scope={scope} | {ref} | category={label} | count={cnt}")
    else:
        lines.append("(none)")

    report_txt = "\n".join(lines) + "\n"
    # Self-verify zero password leakage in output
    report_bytes = report_txt.encode("utf-8")
    for label, needle in secrets_list:
        if needle in report_bytes:
            raise RuntimeError(f"INTERNAL SAFETY ABORT: secret {label} appeared in report output!")

    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(report_txt, encoding="utf-8")

    sys.stdout.write(report_txt)

    if (rec.key_hits or rec.pw_hits) and not args.record_before:
        sys.exit(1)


if __name__ == "__main__":
    main()
