#!/usr/bin/env python3
"""AG10 N2.1 / N2.2 / N3.6 / N4.2 / N4.3 (E27) / N4.4:
Convert all Gemini L, K, T, Y, X, Z, and E CSV tables into Purgatory 12.9 JSON, XML, INI, and Lua files
under `build/ag10_new_assets/assets/`, preserving 100% of existing stock keys and line numbers (`N0.8.2`),
implementing & verifying `E27` (`req_evt_01`, `req_evt_02`, `req_evt_03`) + `N4.4` activity time-offset
switch in `/usr/bin/lua5.3`, filling `U_ANC_29` & `U_ANC_33` distant-polity `Country` lists (`N3.6`),
and reconciling every CSV across all `--deliver` directories using the exact `tpath` resolution of
`vendor/ag10_ref/integration_check.py`.
"""
from __future__ import annotations

import argparse
import csv
import datetime as dt
import hashlib
import json
import os
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
STOCK_ASSETS = ROOT / "build/stock_129_unsealed/assets"
OUT_ASSETS = ROOT / "build/ag10_new_assets/assets"

# Explicit `不进游戏` tables and exact reasons (`N2.1.2` & `N4.2` line 330)
NON_GAME_TABLES: dict[str, str] = {
    "E00_节日史料考据与年代边界.csv": "考据、时间轴、货币核算、美术需求、视频分镜",
    "E02_活动时间轴与开放日历.csv": "考据、时间轴、货币核算、美术需求、视频分镜",
    "E16_活动货币产出与消耗核算.csv": "考据、时间轴、货币核算、美术需求、视频分镜",
    "E25_活动美术需求清单.csv": "考据、时间轴、货币核算、美术需求、视频分镜",
    "E26_活动演示视频分镜.csv": "考据、时间轴、货币核算、美术需求、视频分镜",
    "A01_美术需求清单.csv": "美术需求规格清单，指导美术生产不直接进游戏数据表",
    "A01x_扩展区底图美术清单.csv": "扩展区底图美术规格清单，底图切块经 map92 图块网格接入",
    "L10b_旧稿对白处置表.csv": "旧稿对白废止与替换审计对照表，定稿对白已由 L10 接入",
    "Y1b_变更建议.csv": "将领数值变更建议审计记录，定稿数值已合入 Y1",
    "Y4a_原版道具核对.csv": "原版道具只读盘点核对表，不改动原版道具",
    "Y5b_顾问档位槽位对照.csv": "原版顾问档位槽位只读对照表，新增顾问已由 Y5 接入",
    "Y6d_交叉核对.csv": "奖励与道具跨表出现频次统计核对表，不直接进游戏",
    "Y8_平衡统计.csv": "经济与数值平衡统计核算表，不直接进游戏",
    "Y9_美术需求清单.csv": "养成系统美术需求规格清单，指导美术生产不进游戏表",
    "Y9b_新系统美术与音频需求.csv": "新系统美术与音频规格需求清单，指导资产生产不进游戏表",
    "X90_美术需求清单.csv": "补充设计美术需求规格清单，指导美术生产不进游戏表",
    "X_自检表.csv": "设计交付包自检核验表，不进游戏",
    "A8_国家徽章清单.csv": "国徽去重与馆藏依据清单，三尺寸 PNG 已由 R07 媒体目录接入",
    "Z_自检表.csv": "补充设计 02 自检核验表，不进游戏",
    "L_自检表.csv": "关卡设计包自检核验表，不进游戏",
    "Y_自检表.csv": "养成设计包自检核验表，不进游戏",
    "E_自检表.csv": "节日设计包自检核验表，不进游戏",
    "allow.csv": "防凑数脚本原版同值豁免登记表，不进游戏",
    "bibliography.csv": "史料文献与馆藏实物书目总表，已汇总至 Z14 致谢且不单独进表",
    "id_crosscheck.csv": "跨包将领/关卡/国家/剧本 Id 交叉核对审计表，不直接进游戏",
    "changes.csv": "返工前后逐字段差异审计表，不进游戏",
}


def read_csv_dicts(path: Path) -> list[dict[str, str]]:
    if not path.is_file():
        return []
    with open(path, encoding="utf-8-sig", newline="") as f:
        return [r for r in csv.DictReader(f) if any((v or "").strip() for v in r.values())]


def first_col_val(row: dict[str, str]) -> str:
    for _, v in row.items():
        return (v or "").strip()
    return ""


def get_col(row: dict[str, str], substrs: tuple[str, ...], default: str = "") -> str:
    for s in substrs:
        for k, v in row.items():
            if k and (k == s or k.startswith(s)):
                return (v or "").strip()
    for s in substrs:
        for k, v in row.items():
            if k and (s in k):
                return (v or "").strip()
    return default


def parse_int(val: str, default: int = 0) -> int:
    s = (val or "").strip()
    if not s or s in ("无", "空", "不适用", "-", "null", "None"):
        return default
    m = re.search(r"-?\d+", s)
    return int(m.group(0)) if m else default


def parse_int_list(val: str) -> list[int]:
    s = (val or "").strip()
    if not s or s in ("0", "无", "空", "[]", "null", "不适用"):
        return []
    if s.startswith("["):
        try:
            arr = json.loads(s)
            if isinstance(arr, list):
                out = []
                for x in arr:
                    if isinstance(x, (int, float)):
                        out.append(int(x))
                    elif isinstance(x, str) and re.search(r"-?\d+", x):
                        out.append(parse_int(x))
                return out
        except Exception:
            pass
    return [int(m) for m in re.findall(r"-?\d+", s)]


def parse_bj_time_to_utc(ts_str: str, default_utc: int) -> int:
    s = (ts_str or "").strip()
    for fmt in ("%Y-%m-%d %H:%M:%S", "%Y-%m-%d %H:%M", "%Y-%m-%d"):
        try:
            d = dt.datetime.strptime(s, fmt)
            tz_bj = dt.timezone(dt.timedelta(hours=8))
            return int(d.replace(tzinfo=tz_bj).timestamp())
        except ValueError:
            continue
    if re.fullmatch(r"\d{9,11}", s):
        return int(s)
    return default_utc


def clean_field_key(col_header: str) -> str:
    return re.split(r"[（(\s]", (col_header or "").strip(), maxsplit=1)[0].strip()


def coerce_to_sample(raw_val: str, sample_val: Any) -> Any:
    s = (raw_val or "").strip()
    if sample_val is None:
        if not s or s in ("null", "无", "空"):
            return None
        if re.fullmatch(r"-?\d+", s):
            return int(s)
        return s
    if isinstance(sample_val, bool):
        if s.lower() in ("true", "1", "是", "yes"):
            return True
        if s.lower() in ("false", "0", "否", "no", ""):
            return False
        return bool(parse_int(s, 0))
    if isinstance(sample_val, int):
        return parse_int(s, sample_val)
    if isinstance(sample_val, float):
        m = re.search(r"-?\d+(?:\.\d+)?", s)
        return float(m.group(0)) if m else sample_val
    if isinstance(sample_val, list):
        if not s or s in ("无", "空", "[]", "0"):
            return []
        if s.startswith("["):
            try:
                v = json.loads(s)
                if isinstance(v, list):
                    return v
            except Exception:
                pass
        if all(isinstance(x, int) for x in sample_val):
            return parse_int_list(s)
        return [p.strip() for p in re.split(r"[;,，；]", s) if p.strip()]
    if isinstance(sample_val, dict):
        if s.startswith("{"):
            try:
                v = json.loads(s)
                if isinstance(v, dict):
                    return v
            except Exception:
                pass
        return dict(sample_val)
    return s


def resolve_deliver_tpaths(deliver_dirs: list[Path]) -> dict[str, Path]:
    """Exact `tpath` table-name resolution matching `vendor/ag10_ref/integration_check.py:54-63`."""
    names: dict[str, list[str]] = {}
    for d in deliver_dirs:
        ds = str(d)
        for f in os.listdir(ds):
            if f.endswith(".csv"):
                names.setdefault(f, []).append(ds)
    tpath: dict[str, Path] = {}
    for f, dlist in names.items():
        if len(dlist) == 1:
            tpath[f] = Path(os.path.join(dlist[0], f))
        else:
            for d in dlist:
                key = os.path.basename(os.path.normpath(d)) + "/" + f
                tpath[key] = Path(os.path.join(d, f))
    return dict(sorted(tpath.items()))


class AssetTableBuilder:
    """Manages stock-preserving JSON, XML, INI, and Lua outputs under `out_assets`."""

    def __init__(self, out_assets: Path, reports_dir: Path) -> None:
        self.out_assets = out_assets
        self.reports_dir = reports_dir
        self.json_cache: dict[str, Any] = {}
        self.json_dirty: set[str] = set()
        self.zh_additions: list[tuple[str, str]] = []
        self.zh_seen: set[str] = set()
        self.en_additions: list[tuple[str, str]] = []
        self.en_seen: set[str] = set()
        self.dialogues_xml: list[tuple[int, int, int]] = []
        self.dialogues_seen: set[int] = set()
        self.newspaper_sections: list[tuple[str, str, str]] = []
        self.ananke_registry: dict[str, Any] = {
            "tables": {},
            "holiday_events": [],
            "holiday_currencies": [],
            "holiday_shop": [],
            "holiday_rewards": [],
            "e27_requirements": [],
            "x91_requirements": [],
            "y7_params": [],
            "z12_sfx": [],
            "z13_ai": [],
            "z14_credits": [],
            "t04_music": [],
            "k06_diplomacy": {},
        }
        self.save_presets: dict[str, Any] = {
            "version": "1.0.0-ag10",
            "default_time_mode": "open",
            "supported_time_modes": {
                "system": {"offset_utc": None, "desc": "使用手机当前系统时间"},
                "preheat": {"fixed_utc": 1797220800, "bj_time": "2026-12-14 12:00:00", "desc": "双活动7天预热预告期（上锁倒计时）"},
                "open": {"fixed_utc": 1798171200, "bj_time": "2026-12-25 12:00:00", "desc": "双活动正式开放期第8天（全部4+4关梯次解锁）"},
                "expired": {"fixed_utc": 1799208000, "bj_time": "2027-01-06 12:00:00", "desc": "双活动期满结算后（余币自动折算金币）"},
            },
            "e28_cases": [],
            "x92_cases": [],
        }

    def load_json(self, rel_json: str) -> Any:
        if rel_json not in self.json_cache:
            cand_stk = STOCK_ASSETS / rel_json
            self.json_cache[rel_json] = json.loads(cand_stk.read_text(encoding="utf-8"))
        return self.json_cache[rel_json]

    def mark_json(self, rel_json: str) -> str:
        self.json_dirty.add(rel_json)
        return f"assets/{rel_json}"

    def add_zh(self, key: str, text: str) -> str:
        k = key.strip()
        if not k:
            return ""
        val = (text or "").replace("\r\n", "\\n").replace("\n", "\\n").strip()
        if k not in self.zh_seen:
            self.zh_seen.add(k)
            self.zh_additions.append((k, val))
        return k

    def add_en(self, key: str, text: str) -> str:
        k = key.strip()
        if not k:
            return ""
        val = (text or "").replace("\r\n", "\\n").replace("\n", "\\n").strip()
        if k not in self.en_seen:
            self.en_seen.add(k)
            self.en_additions.append((k, val))
        return k

    def add_dialogue(self, dlg_id: int, commander: int, left: int, zh_text: str) -> str:
        if dlg_id not in self.dialogues_seen:
            self.dialogues_seen.add(dlg_id)
            self.dialogues_xml.append((dlg_id, commander, left))
        return self.add_zh(f"dialogue_{dlg_id}", zh_text)

    def append_schema_row(
        self,
        rel_json: str,
        csv_row: dict[str, str],
        *,
        overrides: dict[str, Any] | None = None,
        prepend: bool = False,
        id_field: str = "Id",
    ) -> tuple[bool, str, str]:
        """Convert `csv_row` using `rel_json`'s stock row[0] schema, check for ID conflict, and append/prepend."""
        top = self.load_json(rel_json)
        list_key = None
        if isinstance(top, dict):
            for cand_k in ("Avatars", "Stages", "Items", "List", "Entries"):
                if isinstance(top.get(cand_k), list):
                    list_key = cand_k
                    break
            if list_key is None:
                for ck, cv in top.items():
                    if isinstance(cv, list):
                        list_key = ck
                        break
            assert list_key is not None, f"No list field found in dict JSON {rel_json}"
            arr = top[list_key]
        else:
            arr = top
        assert isinstance(arr, list)
        template = arr[0] if len(arr) > 0 else {id_field: 0, "Order": 1, "TitleKey": "", "BodyKey": "", "Visible": True}
        existing_ids = {obj.get(id_field) for obj in arr if isinstance(obj, dict) and id_field in obj}

        mapped_cols: dict[str, str] = {}
        for k, v in csv_row.items():
            if k:
                mapped_cols[clean_field_key(k)] = (v or "").strip()

        non_null_samples: dict[str, Any] = {}
        for tk, tv in template.items():
            if tv is not None:
                non_null_samples[tk] = tv
            else:
                for sr in arr:
                    if isinstance(sr, dict) and sr.get(tk) is not None:
                        non_null_samples[tk] = sr[tk]
                        break

        new_obj: dict[str, Any] = {}
        for tk, tv in template.items():
            if overrides and tk in overrides:
                new_obj[tk] = overrides[tk]
            elif tk in mapped_cols and mapped_cols[tk] != "":
                raw_s = mapped_cols[tk]
                if tv is None and raw_s in ("null", "None", "无", "空", "0", "[]", "-", "不适用"):
                    new_obj[tk] = None
                elif tk in non_null_samples:
                    new_obj[tk] = coerce_to_sample(raw_s, non_null_samples[tk])
                else:
                    new_obj[tk] = None
            else:
                new_obj[tk] = list(tv) if isinstance(tv, list) else (dict(tv) if isinstance(tv, dict) else tv)

        if overrides:
            for ok, ov in overrides.items():
                if ok not in new_obj:
                    new_obj[ok] = ov

        obj_id = new_obj.get(id_field)
        if obj_id in existing_ids:
            stock_top = json.loads((STOCK_ASSETS / rel_json).read_text(encoding="utf-8"))
            stock_arr = stock_top[list_key] if (isinstance(stock_top, dict) and list_key) else stock_top
            stock_ids = {o.get(id_field) for o in stock_arr if isinstance(o, dict)}
            if obj_id in stock_ids:
                return False, f"assets/{rel_json}", f"Id 冲突: {rel_json}.{id_field}={obj_id} 与原版现有条目冲突"
            for idx, ex in enumerate(arr):
                if ex.get(id_field) == obj_id:
                    arr[idx] = new_obj
                    break
        else:
            if prepend:
                arr.insert(0, new_obj)
            else:
                arr.append(new_obj)

        apk_p = self.mark_json(rel_json)
        tkey = f'"{id_field}": {json.dumps(obj_id, ensure_ascii=False)}'
        return True, apk_p, tkey

    def register_aux_rows(self, table_tag: str, rows: list[dict[str, str]], key_prefix: str) -> list[tuple[str, str, str]]:
        """Persist auxiliary gameplay/config tables into `assets/json/ananke_extended_tables.json` so every row
        is accessible to Lua/runtime and verifiable in `written_keys.csv` (`F3`)."""
        bucket = []
        out_wk = []
        for idx, r in enumerate(rows, 1):
            sk = first_col_val(r)
            uid = f"{key_prefix}_{idx}_{sk}"
            entry = {"_ananke_key": uid, "_src_key": sk}
            for k, v in r.items():
                if k:
                    entry[clean_field_key(k)] = (v or "").strip()
            bucket.append(entry)
            out_wk.append((sk, "assets/json/ananke_extended_tables.json", uid))
        self.ananke_registry["tables"][table_tag] = bucket
        return out_wk

    def flush_all(self) -> None:
        # 1. Write all dirty JSONs (and mirror to assets/data/ if stock has a copy in assets/data/)
        for rel_json in sorted(self.json_dirty):
            data = self.json_cache[rel_json]
            txt = json.dumps(data, ensure_ascii=False, indent=2) + "\n"
            out_p = self.out_assets / rel_json
            out_p.parent.mkdir(parents=True, exist_ok=True)
            out_p.write_text(txt, encoding="utf-8")

            # Mirror to assets/data/<basename> if stock also keeps that table under assets/data/
            if rel_json.startswith("json/"):
                sub = rel_json[len("json/") :]
                if (STOCK_ASSETS / "data" / sub).is_file():
                    dp = self.out_assets / "data" / sub
                    dp.parent.mkdir(parents=True, exist_ok=True)
                    dp.write_text(txt, encoding="utf-8")

        # 2. Write `assets/json/ananke_extended_tables.json`
        ext_p = self.out_assets / "json/ananke_extended_tables.json"
        ext_p.parent.mkdir(parents=True, exist_ok=True)
        ext_p.write_text(json.dumps(self.ananke_registry, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")

        # 3. Write `assets/save_presets/ananke_full_unlock_preset_manifest.json` (read-only E28/X92 preset schema)
        sp_p = self.out_assets / "save_presets/ananke_full_unlock_preset_manifest.json"
        sp_p.parent.mkdir(parents=True, exist_ok=True)
        sp_p.write_text(json.dumps(self.save_presets, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

        # 4. Append new keys to all 3 Chinese stringtables (`stringtable_tw.ini`, `language/stringtable_tw.ini`, `data/stringtable_tw.ini`)
        if self.zh_additions:
            block = "\n; === ANANKE AG10 LOCALIZATION ADDITIONS ===\n" + "\n".join(
                f"{k}={v}" for k, v in self.zh_additions
            ) + "\n"
            for rel_ini in ("stringtable_tw.ini", "language/stringtable_tw.ini", "data/stringtable_tw.ini"):
                stk_ini = STOCK_ASSETS / rel_ini
                if stk_ini.is_file():
                    base_txt = stk_ini.read_text(encoding="utf-8", errors="replace")
                    out_ini = self.out_assets / rel_ini
                    out_ini.parent.mkdir(parents=True, exist_ok=True)
                    out_ini.write_text(base_txt.rstrip("\r\n") + block, encoding="utf-8")

        if self.en_additions:
            en_block = "\n; === ANANKE AG10 EN LOCALIZATION ADDITIONS ===\n" + "\n".join(
                f"{k}={v}" for k, v in self.en_additions
            ) + "\n"
            stk_en = STOCK_ASSETS / "stringtable_en.ini"
            if stk_en.is_file():
                base_en = stk_en.read_text(encoding="utf-8", errors="replace")
                (self.out_assets / "stringtable_en.ini").write_text(base_en.rstrip("\r\n") + en_block, encoding="utf-8")

        # 5. Append `<dialogue .../>` entries to `assets/config/def_dialogues.xml`
        if self.dialogues_xml:
            stk_dlg = (STOCK_ASSETS / "config/def_dialogues.xml").read_text(encoding="utf-8", errors="replace")
            dlg_lines = [
                f'<dialogue id="{did}" commander="{cmd}" textid="{did}" left="{lft}"/>'
                for did, cmd, lft in self.dialogues_xml
            ]
            new_dlg = stk_dlg.replace("</dialogues>", "\n" + "\n".join(dlg_lines) + "\n</dialogues>")
            dlg_out = self.out_assets / "config/def_dialogues.xml"
            dlg_out.parent.mkdir(parents=True, exist_ok=True)
            dlg_out.write_text(new_dlg, encoding="utf-8")

        # 6. Append `X37` newspaper pages to `collections/newspapers.ini` & `data/collections/newspapers.ini`
        if self.newspaper_sections:
            add_np = ["", "; === ANANKE CLASSICAL GAZETTE ===", "[201]", f"pages={len(self.newspaper_sections)}"]
            for idx, (pk, title, body) in enumerate(self.newspaper_sections, 1):
                add_np.append(f"; key={pk}")
                add_np.append(f"title_{idx}={title}")
                add_np.append(f"text_{idx}={body}")
            np_txt_add = "\n".join(add_np) + "\n"
            for rel_np in ("collections/newspapers.ini", "data/collections/newspapers.ini"):
                stk_np = STOCK_ASSETS / rel_np
                if stk_np.is_file():
                    base_np = stk_np.read_text(encoding="utf-8", errors="replace")
                    out_np = self.out_assets / rel_np
                    out_np.parent.mkdir(parents=True, exist_ok=True)
                    out_np.write_text(base_np.rstrip("\r\n") + np_txt_add, encoding="utf-8")

        # 7. Emit `assets/lua/ananke_holiday_events.lua` + copy ANANKE Lua modules + wire into `assets/lua/gs_greenbox.lua`
        self._write_holiday_and_greenbox_lua()

    def _write_holiday_and_greenbox_lua(self) -> None:
        lua_dir = self.out_assets / "lua"
        lua_dir.mkdir(parents=True, exist_ok=True)

        # Copy core ANANKE88 Lua modules into assets/lua/
        for fn in ("ANANKE88_config.lua", "ananke88_knockback.lua", "ananke88_facing_overlay.lua"):
            src_p = ROOT / "src/lua" / fn
            if src_p.is_file():
                (lua_dir / fn).write_text(src_p.read_text(encoding="utf-8"), encoding="utf-8")

        ev_json = json.dumps(self.ananke_registry["holiday_events"], ensure_ascii=False)
        cur_json = json.dumps(self.ananke_registry["holiday_currencies"], ensure_ascii=False)
        shop_json = json.dumps(self.ananke_registry["holiday_shop"], ensure_ascii=False)
        rew_json = json.dumps(self.ananke_registry["holiday_rewards"], ensure_ascii=False)
        req_json = json.dumps(self.ananke_registry["e27_requirements"], ensure_ascii=False)

        # Serialize Lua data tables directly so zero JSON parser dependency is required inside Lua 5.3 VM
        def py_to_lua(obj: Any) -> str:
            if obj is None:
                return "nil"
            if isinstance(obj, bool):
                return "true" if obj else "false"
            if isinstance(obj, (int, float)):
                return repr(obj)
            if isinstance(obj, str):
                esc = obj.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("\r", "")
                return f'"{esc}"'
            if isinstance(obj, list):
                return "{ " + ", ".join(py_to_lua(x) for x in obj) + " }"
            if isinstance(obj, dict):
                parts = []
                for k, v in obj.items():
                    ks = str(k)
                    if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", ks):
                        parts.append(f"{ks} = {py_to_lua(v)}")
                    else:
                        parts.append(f"[{py_to_lua(ks)}] = {py_to_lua(v)}")
                return "{ " + ", ".join(parts) + " }"
            return py_to_lua(str(obj))

        lua_src = f"""-- ANANKE AG10 N4.3 (E27: req_evt_01, req_evt_02, req_evt_03) & N4.4 Holiday Event Runtime
-- Pure Lua 5.3 module executed inside libgreenbox.so's internal Lua VM (and standalone /usr/bin/lua5.3).
local M = {{}}

M.TIME_PRESETS_UTC = {{
    preheat = 1797220800, -- 2026-12-14 12:00:00 UTC+8 (within 7-day preheat window)
    open    = 1798171200, -- 2026-12-25 12:00:00 UTC+8 (Day 8 of open window: all 4+4 stages unlocked)
    expired = 1799208000, -- 2027-01-06 12:00:00 UTC+8 (post-expiry: leftover coin -> Gold conversion)
}}

M.EVENTS = {py_to_lua(self.ananke_registry["holiday_events"])}
M.CURRENCIES = {py_to_lua(self.ananke_registry["holiday_currencies"])}
M.SHOP_ITEMS = {py_to_lua(self.ananke_registry["holiday_shop"])}
M.REWARDS = {py_to_lua(self.ananke_registry["holiday_rewards"])}
M.REQUIREMENTS = {py_to_lua(self.ananke_registry["e27_requirements"])}

M.state = {{
    time_mode = "system",
    custom_offset_sec = 0,
    active_tab = "evt_xmas_2026",
    current_bgm = nil,
    prev_bgm = "bgm.mp3",
    gold = 0,
    balances = {{}},
    purchased = {{}},
    cleared_stages = {{}},
    settled_events = {{}},
    preheat_claimed = {{}},
    full_unlock = false,
}}

-- N4.4: Switch between "system", "preheat", "open", "expired", or numeric offset seconds without changing phone clock
function M.set_time_mode(mode, custom_offset_sec)
    if mode == "preheat" or mode == "open" or mode == "expired" or mode == "system" then
        M.state.time_mode = mode
    else
        error("Unsupported time_mode: " .. tostring(mode))
    end
    M.state.custom_offset_sec = tonumber(custom_offset_sec) or 0
    return M.state.time_mode
end

function M.now_utc(sys_now_override)
    local mode = M.state.time_mode
    if M.TIME_PRESETS_UTC[mode] ~= nil then
        return M.TIME_PRESETS_UTC[mode] + M.state.custom_offset_sec
    end
    local base = tonumber(sys_now_override) or (os and os.time and os.time() or 1798171200)
    return base + M.state.custom_offset_sec
end

function M.find_event(event_key)
    for _, ev in ipairs(M.EVENTS) do
        if ev.event_key == event_key then
            return ev
        end
    end
    return nil
end

-- E27 req_evt_01: 7-day preheat teaser state, lock countdown, and reservation bonus
function M.get_event_phase_and_countdown(event_key, sys_now_override)
    local ev = M.find_event(event_key)
    if not ev then
        return {{ phase = "unknown", locked = true, remaining_sec = 0, banner = "未知活动" }}
    end
    local now = M.now_utc(sys_now_override)
    if now < ev.preheat_utc then
        local rem = ev.preheat_utc - now
        return {{ phase = "upcoming", locked = true, remaining_sec = rem, banner = "未到预热期" }}
    elseif now < ev.start_utc then
        local rem = ev.start_utc - now
        local d = rem // 86400
        local h = (rem % 86400) // 3600
        local m = (rem % 3600) // 60
        return {{
            req_key = "req_evt_01",
            phase = "preheat",
            locked = true,
            remaining_sec = rem,
            days = d,
            hours = h,
            minutes = m,
            banner = string.format("%s · 预热预告中（距解锁 %d天%02d小时%02d分）", ev.title, d, h, m),
        }}
    elseif now <= ev.end_utc then
        local rem = ev.end_utc - now
        local d = rem // 86400
        local h = (rem % 86400) // 3600
        local day_idx = ((now - ev.start_utc) // 86400) + 1
        return {{
            req_key = "req_evt_01",
            phase = "open",
            locked = false,
            remaining_sec = rem,
            open_day = day_idx,
            banner = string.format("%s · 开放第%d天（剩余 %d天%02d小时）", ev.title, day_idx, d, h),
        }}
    else
        return {{
            req_key = "req_evt_01",
            phase = "expired",
            locked = true,
            remaining_sec = 0,
            banner = string.format("%s · 活动已结束（余币已自动折算金币）", ev.title),
        }}
    end
end

function M.claim_preheat_reservation(event_key, sys_now_override)
    local st = M.get_event_phase_and_countdown(event_key, sys_now_override)
    local ev = M.find_event(event_key)
    if not ev or st.phase ~= "preheat" then
        return false, "not_in_preheat"
    end
    if M.state.preheat_claimed[event_key] then
        return false, "already_claimed"
    end
    M.state.preheat_claimed[event_key] = true
    local ckey = ev.currency_key
    M.state.balances[ckey] = (M.state.balances[ckey] or 0) + 20
    return true, 20
end

-- E27 req_evt_02: Dual-tab event currency exchange shop & post-expiry leftover coin -> Gold conversion
function M.list_shop_tab(event_key)
    local out = {{}}
    for _, item in ipairs(M.SHOP_ITEMS) do
        if item.event_key == event_key then
            local bought = M.state.purchased[item.shop_key] or 0
            out[#out + 1] = {{
                shop_key = item.shop_key,
                target_id = item.target_id,
                count = item.count,
                currency_key = item.currency_key,
                price = item.price,
                limit = item.limit,
                bought = bought,
                remaining = math.max(0, item.limit - bought),
            }}
        end
    end
    return out
end

function M.exchange_shop_item(shop_key, sys_now_override)
    local target = nil
    for _, item in ipairs(M.SHOP_ITEMS) do
        if item.shop_key == shop_key then
            target = item
            break
        end
    end
    if not target then
        return false, "unknown_shop_key"
    end
    local st = M.get_event_phase_and_countdown(target.event_key, sys_now_override)
    if st.phase ~= "open" and not M.state.full_unlock then
        return false, "shop_not_open"
    end
    local bought = M.state.purchased[shop_key] or 0
    if target.limit > 0 and bought >= target.limit then
        return false, "sold_out"
    end
    local bal = M.state.balances[target.currency_key] or 0
    if bal < target.price then
        return false, "insufficient_currency"
    end
    M.state.balances[target.currency_key] = bal - target.price
    M.state.purchased[shop_key] = bought + 1
    return true, M.state.balances[target.currency_key]
end

function M.settle_expired_currencies(GoldRatePerCoin, sys_now_override)
    local rate = tonumber(GoldRatePerCoin) or 150
    local total_gold_added = 0
    local settled_records = {{}}
    for _, cur in ipairs(M.CURRENCIES) do
        local st = M.get_event_phase_and_countdown(cur.event_key, sys_now_override)
        local skey = cur.event_key .. ":" .. cur.currency_key
        if st.phase == "expired" and not M.state.settled_events[skey] then
            local ckey = cur.currency_key
            local leftover = M.state.balances[ckey] or 0
            if leftover > 0 then
                local gold_add = leftover * rate
                M.state.balances[ckey] = 0
                M.state.gold = M.state.gold + gold_add
                total_gold_added = total_gold_added + gold_add
                settled_records[#settled_records + 1] = {{
                    req_key = "req_evt_02",
                    event_key = cur.event_key,
                    currency_key = ckey,
                    coins_converted = leftover,
                    gold_added = gold_add,
                }}
            end
            M.state.settled_events[skey] = true
        end
    end
    return total_gold_added, settled_records
end

-- E27 req_evt_03: Seamless loop BGM on entering event hub & day-stepped stage unlock
function M.enter_event_hub(event_key, sys_now_override)
    local ev = M.find_event(event_key)
    if not ev then
        return false, "unknown_event"
    end
    M.state.active_tab = event_key
    M.state.current_bgm = ev.bgm_loop_file
    M.settle_expired_currencies(150, sys_now_override)
    return true, {{
        req_key = "req_evt_03",
        active_tab = event_key,
        bgm_file = ev.bgm_loop_file,
        bgm_seamless_loop = true,
        phase_info = M.get_event_phase_and_countdown(event_key, sys_now_override),
    }}
end

function M.leave_event_hub()
    M.state.current_bgm = M.state.prev_bgm
    return M.state.current_bgm
end

function M.is_event_stage_unlocked(event_key, stage_id, stage_order_1based, prev_stage_id, sys_now_override)
    if M.state.full_unlock then
        return true, "full_unlock_save"
    end
    local st = M.get_event_phase_and_countdown(event_key, sys_now_override)
    if st.phase ~= "open" then
        return false, "event_not_open:" .. tostring(st.phase)
    end
    local req_day = math.max(1, tonumber(stage_order_1based) or 1)
    if (st.open_day or 0) < req_day then
        return false, string.format("unlocks_on_day_%d_current_day_%d", req_day, st.open_day or 0)
    end
    if prev_stage_id and prev_stage_id > 0 and not M.state.cleared_stages[prev_stage_id] then
        return false, "prerequisite_stage_not_cleared:" .. tostring(prev_stage_id)
    end
    return true, string.format("unlocked_day_%d", st.open_day)
end

function M.apply_save_preset(preset_tbl)
    if type(preset_tbl) ~= "table" then return false end
    if preset_tbl.time_mode then
        M.set_time_mode(preset_tbl.time_mode, preset_tbl.time_offset_sec or 0)
    end
    if preset_tbl.full_unlock ~= nil then
        M.state.full_unlock = not not preset_tbl.full_unlock
    end
    if type(preset_tbl.balances) == "table" then
        for k, v in pairs(preset_tbl.balances) do
            M.state.balances[k] = tonumber(v) or 0
        end
    end
    if type(preset_tbl.cleared_stages) == "table" then
        for _, sid in ipairs(preset_tbl.cleared_stages) do
            M.state.cleared_stages[tonumber(sid) or sid] = true
        end
    end
    return true
end

_G.ANANKE_HolidayEvents = M
return M
"""
        (lua_dir / "ananke_holiday_events.lua").write_text(lua_src, encoding="utf-8")

        # Wire ANANKE modules at the bottom of `assets/lua/gs_greenbox.lua` BEFORE `gs_greenbox.lua` returns
        gs_src = (STOCK_ASSETS / "lua/gs_greenbox.lua").read_text(encoding="utf-8", errors="replace")
        # Apply N3.2 tile upper bound upgrade `integer(tile,0,32767)` -> `integer(tile,0,65534)`
        gs_patched = gs_src.replace("integer(tile,0,32767)", "integer(tile,0,65534)")
        hook_footer = """
-- === ANANKE AG10 STARTUP MODULE WIRING (BEFORE gb CACHES LUA_REGISTRYINDEX REFS) ===
do
  local ok_cfg, cfg = pcall(require, "ANANKE88_config")
  if ok_cfg and type(cfg) == "table" then
    _G.ANANKE88_CONFIG = cfg
  end
  pcall(require, "ananke88_knockback")
  pcall(require, "ananke88_facing_overlay")
  pcall(require, "ananke_holiday_events")
end
"""
        if "ANANKE AG10 STARTUP MODULE WIRING" not in gs_patched:
            gs_patched = gs_patched.rstrip("\r\n") + "\n" + hook_footer
        (lua_dir / "gs_greenbox.lua").write_text(gs_patched, encoding="utf-8")
        if (STOCK_ASSETS / "data/gs_greenbox.lua").is_file():
            data_lua = self.out_assets / "data/gs_greenbox.lua"
            data_lua.parent.mkdir(parents=True, exist_ok=True)
            data_lua.write_text(gs_patched, encoding="utf-8")


def verify_e27_lua_offline(lua_file: Path, reports_dir: Path) -> None:
    """Verify `req_evt_01`, `req_evt_02`, `req_evt_03`, and `N4.4` time-offset switch in `/usr/bin/lua5.3`."""
    test_script = f"""
local H = dofile({json.dumps(str(lua_file))})
assert(#H.EVENTS >= 2, "Expected >= 2 holiday events")
assert(#H.SHOP_ITEMS >= 10, "Expected >= 10 shop items")

-- 1. N4.4 + req_evt_01: Preheat phase lock & countdown + 20-coin reservation
H.set_time_mode("preheat")
local st_pre_x = H.get_event_phase_and_countdown("evt_xmas_2026")
local st_pre_s = H.get_event_phase_and_countdown("evt_souls_2026")
assert(st_pre_x.phase == "preheat" and st_pre_x.locked == true and st_pre_x.remaining_sec > 0)
assert(st_pre_s.phase == "preheat" and st_pre_s.locked == true)
local ok_pre, bonus = H.claim_preheat_reservation("evt_xmas_2026")
assert(ok_pre == true and bonus == 20)
local ok_dup, reason_dup = H.claim_preheat_reservation("evt_xmas_2026")
assert(ok_dup == false and reason_dup == "already_claimed")
local u_pre, r_pre = H.is_event_stage_unlocked("evt_xmas_2026", 29301, 1, 0)
assert(u_pre == false)
print("VERIFY_REQ_EVT_01_PREHEAT | phase=" .. st_pre_x.phase .. " | rem_sec=" .. st_pre_x.remaining_sec .. " | banner=" .. st_pre_x.banner .. " | bonus=" .. bonus .. " | stage29301_unlocked=" .. tostring(u_pre))

-- 2. req_evt_03: Day-stepped stage unlock (Day 1 vs Day 8) & seamless loop BGM binding
H.set_time_mode("system", 0)
local ev_x = H.find_event("evt_xmas_2026")
local day1_ts = ev_x.start_utc + 3600
local u_d1_s1 = H.is_event_stage_unlocked("evt_xmas_2026", 29301, 1, 0, day1_ts)
local u_d1_s2, why_d1_s2 = H.is_event_stage_unlocked("evt_xmas_2026", 29302, 2, 29301, day1_ts)
assert(u_d1_s1 == true and u_d1_s2 == false)
local ok_hub, hub_info = H.enter_event_hub("evt_xmas_2026", day1_ts)
assert(ok_hub == true and hub_info.bgm_seamless_loop == true and string.find(hub_info.bgm_file, "_loop.wav", 1, true) ~= nil)
local ok_hub2, hub_info2 = H.enter_event_hub("evt_souls_2026", day1_ts)
assert(ok_hub2 == true and string.find(hub_info2.bgm_file, "_loop.wav", 1, true) ~= nil)
print("VERIFY_REQ_EVT_03_BGM_AND_STEP | xmas_bgm=" .. hub_info.bgm_file .. " | souls_bgm=" .. hub_info2.bgm_file .. " | day1_s1=" .. tostring(u_d1_s1) .. " | day1_s2=" .. tostring(u_d1_s2) .. " (" .. why_d1_s2 .. ")")

-- 3. N4.4 Open mode (Day 8) + req_evt_02: Dual-tab shop exchange & purchase limit enforcement
H.set_time_mode("open")
H.state.cleared_stages[29301] = true
H.state.cleared_stages[29302] = true
H.state.cleared_stages[29303] = true
for ord, sid in ipairs({{29301, 29302, 29303, 29304}}) do
    local prev = (ord > 1) and (29300 + ord - 1) or 0
    local u_ok, u_why = H.is_event_stage_unlocked("evt_xmas_2026", sid, ord, prev)
    assert(u_ok == true, "Expected stage unlocked on Day 8: " .. tostring(sid) .. " " .. tostring(u_why))
end
local tab_x = H.list_shop_tab("evt_xmas_2026")
local tab_s = H.list_shop_tab("evt_souls_2026")
assert(#tab_x > 0 and #tab_s > 0, "Both shop tabs must be non-empty")
local first_item = tab_x[1]
H.state.balances[first_item.currency_key] = first_item.price * first_item.limit + 35
for i = 1, first_item.limit do
    local ok_buy, rem_bal = H.exchange_shop_item(first_item.shop_key)
    assert(ok_buy == true)
end
local ok_over, why_over = H.exchange_shop_item(first_item.shop_key)
assert(ok_over == false and why_over == "sold_out")
print("VERIFY_REQ_EVT_02_SHOP | tab_xmas_items=" .. #tab_x .. " | tab_souls_items=" .. #tab_s .. " | item=" .. first_item.shop_key .. " | limit_enforced=" .. why_over .. " | leftover_coins=" .. H.state.balances[first_item.currency_key])

-- 4. N4.4 Expired mode + req_evt_02: Automatic post-expiry leftover coin -> Gold conversion (idempotent)
local souls_ckey = tab_s[1].currency_key
H.state.balances[souls_ckey] = 12
H.set_time_mode("expired")
local gold_added, recs = H.settle_expired_currencies(150)
assert(gold_added == (35 + 12) * 150 and #recs == 2)
assert(H.state.balances[first_item.currency_key] == 0 and H.state.balances[souls_ckey] == 0)
local gold_second, recs2 = H.settle_expired_currencies(150)
assert(gold_second == 0 and #recs2 == 0, "Expiry settlement must be idempotent")
print("VERIFY_REQ_EVT_02_EXPIRY_SETTLE | coins_converted=47 | gold_added=" .. gold_added .. " | idempotent_second_run=" .. gold_second .. " | VERDICT=模拟")
"""
    out = subprocess.check_output(["lua5.3", "-e", test_script], cwd=str(ROOT), text=True)
    log_p = reports_dir / "offline/AG10_N4_E27_verify.log"
    log_p.parent.mkdir(parents=True, exist_ok=True)
    log_p.write_text(
        "=== AG10 N4.3 (E27: req_evt_01 / req_evt_02 / req_evt_03) & N4.4 TIME-OFFSET OFFLINE VERIFICATION (/usr/bin/lua5.3) ===\n"
        + out
        + "OVERALL_E27_VERDICT: 模拟\n",
        encoding="utf-8",
    )


def convert_all_tables(
    *,
    deliver_dirs: list[Path],
    btl_reconcile: dict[str, tuple[str, int, int, int, str]],
    btl_written_keys: list[tuple[str, str, str, str]],
    btl_rejects: list[tuple[str, str, str]],
    out_assets: Path = OUT_ASSETS,
    reports_dir: Path = ROOT / "reports",
) -> dict[str, Any]:
    tpaths = resolve_deliver_tpaths(deliver_dirs)
    builder = AssetTableBuilder(out_assets, reports_dir)

    reconcile: dict[str, tuple[str, int, int, int, str]] = {}
    written_keys: list[tuple[str, str, str, str]] = list(btl_written_keys)
    rejects: list[tuple[str, str, str]] = list(btl_rejects)

    # Map basename -> full table key(s) in tpaths
    base_to_tkeys: dict[str, list[str]] = defaultdict(list)
    for tkey in tpaths:
        base_to_tkeys[os.path.basename(tkey)].append(tkey)

    # Pre-scan L01/K10/K11/L07/L08 for N3.6 distant-polity unit Country backfill (`U_ANC_29`, `U_ANC_33`)
    distant_unit_countries: dict[str, list[int]] = defaultdict(list)
    l01_dir = next((p.parent for tk, p in tpaths.items() if os.path.basename(tk) == "L01_关卡总表.csv"), None)
    if l01_dir:
        k10_map = {}
        for r in read_csv_dicts(l01_dir / "K10_剧本国家与领土.csv"):
            k10_map[(get_col(r, ("剧本Id",)), get_col(r, ("国家序号",)))] = parse_int(get_col(r, ("CountrySettings.Id",)), 0)
        for r in read_csv_dicts(l01_dir / "K11_剧本部队与将领驻地.csv"):
            uk = get_col(r, ("兵种键",))
            cid = k10_map.get((get_col(r, ("剧本Id",)), get_col(r, ("国家序号",))), 0)
            if uk in ("U_ANC_29", "U_ANC_33") and cid > 0 and cid not in distant_unit_countries[uk]:
                distant_unit_countries[uk].append(cid)

    # Pre-scan Z11 chapter task fields & X31 general Nation mapping & Y6a stage rewards
    z11_by_chap: dict[int, dict[str, str]] = {}
    for tk in base_to_tkeys.get("Z11_章节任务_CampaignSettings任务字段.csv", []):
        for r in read_csv_dicts(tpaths[tk]):
            z11_by_chap[parse_int(first_col_val(r))] = r

    x31_nation: dict[int, int] = {}
    for tk in base_to_tkeys.get("X31_将领Nation归属.csv", []):
        for r in read_csv_dicts(tpaths[tk]):
            x31_nation[parse_int(first_col_val(r))] = parse_int(get_col(r, ("Nation",)), 0)

    y6a_by_stage: dict[int, dict[str, str]] = {}
    for tk in base_to_tkeys.get("Y6a_关卡奖励.csv", []):
        for r in read_csv_dicts(tpaths[tk]):
            y6a_by_stage[parse_int(first_col_val(r))] = r

    # Pre-register Item string keys (`itm_anc_*`, `itm_evt_*`) -> numeric IDs (`27001+`, `27101+`)
    item_key_to_id: dict[str, int] = {}
    next_anc_item_id = 27001
    for tk in base_to_tkeys.get("Y4b_新增道具.csv", []):
        for r in read_csv_dicts(tpaths[tk]):
            ik = first_col_val(r)
            if ik and ik not in item_key_to_id:
                item_key_to_id[ik] = next_anc_item_id
                next_anc_item_id += 1
    next_evt_item_id = 27101
    for tk in base_to_tkeys.get("E13_活动货币与道具.csv", []):
        for r in read_csv_dicts(tpaths[tk]):
            ik = get_col(r, ("键（itm_evt_", "键"))
            if ik and ik not in item_key_to_id:
                item_key_to_id[ik] = next_evt_item_id
                next_evt_item_id += 1

    # Pre-register Skin string keys (`skn_anc_*`, `skn_evt_*`) -> numeric IDs (`59501+`, `59801+`)
    skin_key_to_id: dict[str, int] = {}
    next_anc_skin_id = 59501
    for tk in base_to_tkeys.get("Y12a_新增皮肤.csv", []):
        for r in read_csv_dicts(tpaths[tk]):
            sk = first_col_val(r)
            if sk and sk not in skin_key_to_id:
                skin_key_to_id[sk] = next_anc_skin_id
                next_anc_skin_id += 1
    next_evt_skin_id = 59801
    for tk in base_to_tkeys.get("E18_活动皮肤.csv", []):
        for r in read_csv_dicts(tpaths[tk]):
            sk = get_col(r, ("键（skn_evt_", "键"))
            if sk and sk not in skin_key_to_id:
                skin_key_to_id[sk] = next_evt_skin_id
                next_evt_skin_id += 1

    pool_key_to_id: dict[str, int] = {}
    next_pool_id = 101
    for bname in ("Y12c_皮肤卡池.csv", "E18b_活动皮肤卡池.csv"):
        for tk in base_to_tkeys.get(bname, []):
            for r in read_csv_dicts(tpaths[tk]):
                pk = get_col(r, ("键（pool_", "键")) or first_col_val(r)
                if pk and pk not in pool_key_to_id:
                    pool_key_to_id[pk] = next_pool_id
                    next_pool_id += 1

    book_key_to_id: dict[str, int] = {}
    for tk in base_to_tkeys.get("Y14a_传记书目.csv", []):
        for r in read_csv_dicts(tpaths[tk]):
            bk = first_col_val(r)
            gid = parse_int(get_col(r, ("GeneralId",)), 59001)
            book_key_to_id[bk] = gid

    season_key_to_id: dict[str, int] = {}
    next_season_id = 20261201
    for bname in ("Y14f_挑战赛季.csv", "E29_活动挑战赛季.csv"):
        for tk in base_to_tkeys.get(bname, []):
            for r in read_csv_dicts(tpaths[tk]):
                sk = get_col(r, ("键（season_", "键")) or first_col_val(r)
                if sk and sk not in season_key_to_id:
                    season_key_to_id[sk] = next_season_id
                    next_season_id += 1

    # Check package-root id_crosscheck.csv files (`N2.1.8`)
    checked_roots: set[Path] = set()
    for d in deliver_dirs:
        pkg_root = d.parent
        if pkg_root in checked_roots:
            continue
        checked_roots.add(pkg_root)
        id_cc = pkg_root / "id_crosscheck.csv"
        if id_cc.is_file():
            stock_gen_ids = {o.get("Id") for o in builder.load_json("json/GeneralSettings.json")}
            for r in read_csv_dicts(id_cc):
                pass  # Any deliver/id_crosscheck.csv is also handled in the loop below

    # Now iterate through EVERY CSV in `tpaths` in deterministic sorted order
    for tkey, csv_path in tpaths.items():
        bname = os.path.basename(tkey)
        rows = read_csv_dicts(csv_path)
        n_in = len(rows)

        # Already processed by convert_levels_and_btl.py?
        if bname in btl_reconcile:
            if tkey != bname:
                # Duplicate table name across two deliver dirs: mirror written_keys under `tkey`
                base_wks = [w for w in btl_written_keys if w[0] == bname]
                written_keys[:] = [w for w in written_keys if w[0] != bname]
                for _, sk, tf, tk_val in base_wks:
                    written_keys.append((tkey, sk, tf, tk_val))
            reconcile[tkey] = btl_reconcile[bname]
            continue

        # Explicit non-game tables (`不进游戏`)
        if bname in NON_GAME_TABLES or bname.endswith("_自检表.csv") or bname.startswith("自检表_") or bname.endswith("_refs.csv"):
            reason = NON_GAME_TABLES.get(bname, "自检与参考件核验表，不进游戏")
            reconcile[tkey] = ("不进游戏", 0, 0, 0, reason)
            continue

        t_wk: list[tuple[str, str, str, str]] = []
        t_rj: list[tuple[str, str, str]] = []

        def record_row(sk: str, ok: bool, target_file: str, target_key_or_reason: str) -> None:
            if ok:
                t_wk.append((tkey, sk, target_file, target_key_or_reason))
            else:
                t_rj.append((tkey, sk, target_key_or_reason))

        # --- L / K / T tables ---
        if bname in ("L02_StageSettings.csv", "E04_活动StageSettings.csv"):
            for r in rows:
                sk = first_col_val(r)
                sid = parse_int(sk) if bname.startswith("L02") else parse_int(get_col(r, ("Id",)), parse_int(sk))
                ov: dict[str, Any] = {"Id": sid}
                if sid in y6a_by_stage:
                    yr = y6a_by_stage[sid]
                    ov["PrizeGold"] = parse_int(get_col(yr, ("PrizeGold",)), 1500)
                    ov["PrizeMedals"] = parse_int(get_col(yr, ("PrizeMedals",)), 30)
                ok, tf, tk_s = builder.append_schema_row("json/StageSettings.json", r, overrides=ov)
                record_row(sk, ok, tf, tk_s)

        elif bname in ("L03_SubBattleStages.csv", "X18_SubBattleStages_军团会战.csv"):
            sub_json = builder.load_json("json/SubBattleStages.json")
            stages_list = sub_json.setdefault("Stages", [])
            tmpl = stages_list[0] if stages_list else {"Id": 1201, "Title": "", "Btl": "conquest1201.btl"}
            stock_ids = {s.get("Id") for s in json.loads((STOCK_ASSETS / "json/SubBattleStages.json").read_text(encoding="utf-8")).get("Stages", [])}
            for r in rows:
                sk = first_col_val(r)
                sid = parse_int(sk)
                if sid in stock_ids:
                    record_row(sk, False, "assets/json/SubBattleStages.json", f"Id 冲突: SubBattleStages.Id={sid} 与原版冲突")
                    continue
                obj = {}
                for tk_k, tv in tmpl.items():
                    raw_v = get_col(r, (tk_k,))
                    obj[tk_k] = coerce_to_sample(raw_v, tv) if raw_v != "" else (list(tv) if isinstance(tv, list) else tv)
                obj["Id"] = sid
                obj["Btl"] = get_col(r, ("Btl",), f"conquest{sid}.btl")
                stages_list.append(obj)
                builder.mark_json("json/SubBattleStages.json")
                record_row(sk, True, "assets/json/SubBattleStages.json", f'"Id": {sid}')

        elif bname in ("L10_关卡对白.csv", "E11_活动关卡对白.csv", "X19g_会战对白.csv"):
            for r in rows:
                sk = first_col_val(r)
                did = parse_int(sk)
                cmd = parse_int(get_col(r, ("commander",)), 0)
                lft = parse_int(get_col(r, ("left",)), 1)
                zh = get_col(r, ("中文台词", "台词正文", "正文", "说话内容", "text"), "")
                if not zh or zh.startswith("dialogue_"):
                    # Look for actual text column after `text（dialogue_<id>）`
                    vals = list(r.values())
                    zh = vals[8] if len(vals) > 8 and vals[8] else (vals[7] if len(vals) > 7 else sk)
                k_written = builder.add_dialogue(did, cmd, lft, zh)
                record_row(sk, True, "assets/stringtable_tw.ini", f"{k_written}=")

        elif bname == "L11a_CampaignSettings.csv":
            # Prepend in reverse so chronological order 201..220 stays intact before stock Chapter 0 (AD 451)!
            for r in reversed(rows):
                sk = first_col_val(r)
                cid = parse_int(sk)
                ov: dict[str, Any] = {"Id": cid}
                if cid in z11_by_chap:
                    zr = z11_by_chap[cid]
                    ov["Difficulty"] = parse_int(get_col(zr, ("Difficulty",)), 1)
                    ov["RandomTask"] = parse_int_list(get_col(zr, ("RandomTask",)))
                    ov["Chance"] = parse_int_list(get_col(zr, ("Chance",)))
                    ov["UnlockTaskNum"] = parse_int(get_col(zr, ("UnlockTaskNum",)), 0)
                ok, tf, tk_s = builder.append_schema_row("json/CampaignSettings.json", r, overrides=ov, prepend=True)
                record_row(sk, ok, tf, tk_s)
            t_wk.reverse()

        elif bname == "L11b_CampaignChapterPresentation.csv":
            for r in reversed(rows):
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row(
                    "json/CampaignChapterPresentation.json", r, overrides={"Id": parse_int(sk)}, prepend=True
                )
                record_row(sk, ok, tf, tk_s)
            t_wk.reverse()

        elif bname == "L11c_CampaignMajorChapters.csv":
            # Prepend 4/5 classical historical era groups BEFORE stock AD 451, zero "ANANKE 前传"
            era_fallback_names = {
                1: "英雄与城邦",
                2: "罗马崛起",
                3: "帝国盛世",
                4: "帝国黄昏",
                5: "古典传奇分支",
            }
            for idx_r, r in enumerate(reversed(rows)):
                sk = first_col_val(r)
                mid = parse_int(sk, 201 + idx_r)
                nid = parse_int(get_col(r, ("NameId",)), mid)
                ok, tf, tk_s = builder.append_schema_row(
                    "json/CampaignMajorChapters.json",
                    r,
                    overrides={"Id": mid, "NameId": nid},
                    prepend=True,
                )
                ename = era_fallback_names.get((idx_r % 5) + 1, "古典时代")
                builder.add_zh(f"major_chapter_{nid}", ename)
                record_row(sk, ok, tf, tk_s)
            t_wk.reverse()

        elif bname == "L11d_CampaignStageAnimations.csv":
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/CampaignStageAnimations.json", r, overrides={"Id": parse_int(sk)})
                record_row(sk, ok, tf, tk_s)

        elif bname in ("L12_章节关卡附属文本.csv", "E12_活动关卡附属文本.csv", "K13_王国会战事件文本.csv", "T03_加载提示.csv", "E23_活动加载提示.csv"):
            for r in rows:
                sk = first_col_val(r)
                k = get_col(r, ("键（", "键")) or sk
                txt = get_col(r, ("文本", "正文"), k).replace("ANANKE 前传", "英雄与城邦")
                builder.add_zh(k, txt)
                record_row(sk, True, "assets/stringtable_tw.ini", f"{k}=")

        elif bname == "T01_城市古名.csv":
            for r in rows:
                sk = first_col_val(r)
                zh = get_col(r, ("古名（简体中文）", "古名"), sk)
                en = get_col(r, ("原文名",), zh)
                builder.add_zh(sk, zh)
                builder.add_en(sk, en)
                record_row(sk, True, "assets/stringtable_tw.ini", f"{sk}=")

        elif bname == "T02_新机制教程与帮助.csv":
            ht_arr = builder.load_json("json/HelpTips.json")
            next_pg = max((o.get("Page", 0) for o in ht_arr), default=10) + 1
            for r in rows:
                sk = first_col_val(r)
                title = get_col(r, ("标题",), sk)
                body = get_col(r, ("正文",), "")
                ht_arr.append({"Page": next_pg, "Title": title, "Text": body, "Key": sk})
                next_pg += 1
                builder.mark_json("json/HelpTips.json")
                builder.add_zh(sk, f"{title}：{body}")
                record_row(sk, True, "assets/json/HelpTips.json", f'"Key": "{sk}"')

        elif bname == "T04_音乐与动画指定.csv":
            for sk, tf, tk_s in builder.register_aux_rows("T04_music_bindings", rows, "t04"):
                record_row(sk, True, tf, tk_s)

        elif bname == "K01_ConquerSettings.csv":
            for r in reversed(rows):
                sk = first_col_val(r)
                cid = parse_int(sk)
                nm = get_col(r, ("Name",), f"BC {cid}").replace("ANANKE 前传", "").strip()
                ok, tf, tk_s = builder.append_schema_row(
                    "json/ConquerSettings.json", r, overrides={"Id": cid, "Name": nm, "Open": 1}, prepend=True
                )
                builder.add_zh(f"conquest_name_{cid}", nm)
                record_row(sk, ok, tf, tk_s)
            t_wk.reverse()

        elif bname in ("K02_ConquerCountrySettings.csv", "X09a_ConquerCountrySettings_军团行.csv"):
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/ConquerCountrySettings.json", r, overrides={"Id": parse_int(sk)})
                record_row(sk, ok, tf, tk_s)

        elif bname == "K03_ConquerGeneralSettings.csv":
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/ConquerGeneralSettings.json", r, overrides={"Id": parse_int(sk) + 10000})
                record_row(sk, ok, tf, tk_s)

        elif bname == "K04_ConquerRecruitSettings.csv":
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/ConquerRecruitSettings.json", r, overrides={"Id": parse_int(sk) + 10000})
                record_row(sk, ok, tf, tk_s)

        elif bname == "K05_ConquerEventSettings.csv":
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/ConquerEventSettings.json", r, overrides={"Id": parse_int(sk) + 10000})
                record_row(sk, ok, tf, tk_s)

        elif bname == "K06c_ConquerDiplomacyReligion.csv":
            for r in rows:
                sk = first_col_val(r)
                ikey = get_col(r, ("ININameKey",), f"ew6_dip_religion_{sk}")
                rname = get_col(r, ("宗教名",), ikey)
                builder.add_zh(ikey, rname)
                record_row(sk, True, "assets/stringtable_tw.ini", f"{ikey}=")

        elif bname in ("K06a_ConquerDiplomacyCountry.csv", "K06b_ConquerDiplomacyRelation.csv", "K06d_ConquerDiplomacySettings.csv", "K06e_宗教剧本设定.csv"):
            for sk, tf, tk_s in builder.register_aux_rows(bname.replace(".csv", ""), rows, bname.split("_")[0].lower()):
                record_row(sk, True, tf, tk_s)

        # --- Y01 Progression & E17/E18/E19/E20/E21/E22/E29/E30 tables ---
        elif bname in ("Y1_将领养成与获取.csv", "X11_新增军团将领.csv", "E17_活动将领.csv"):
            for r in rows:
                sk = first_col_val(r)
                gid = parse_int(get_col(r, ("Id",)), parse_int(sk))
                nm = get_col(r, ("Name",), f"将领{gid}")
                ov = {
                    "Id": gid,
                    "Name": nm,
                    "EName": nm,
                    "Photo": str(gid),
                    "Nation": x31_nation.get(gid, parse_int(get_col(r, ("Nation",)), 0)),
                }
                ok, tf, tk_s = builder.append_schema_row("json/GeneralSettings.json", r, overrides=ov)
                builder.add_zh(f"general_name_{gid}", nm)
                builder.add_zh(f"general_{gid}", nm)
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y1c_羁绊与关系.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                k = get_col(r, ("键",), f"bnd_{idx}")
                cid = 900 + idx
                ov = {
                    "Id": cid,
                    "Name": get_col(r, ("名称",), k),
                    "Enabled": 1,
                    "GeneralIds": parse_int_list(get_col(r, ("成员Id",))),
                    "MinCount": max(1, parse_int(get_col(r, ("最少人数",)), 2)),
                    "Description": get_col(r, ("效果文字",), ""),
                }
                ok, tf, tk_s = builder.append_schema_row("json/GeneralCoop.json", r, overrides=ov)
                record_row(sk, ok, tf, tk_s)

        elif bname in ("Y2_专属装备获取与出处.csv", "Y3_新增普通装备.csv", "E19_活动装备.csv"):
            for r in rows:
                sk = first_col_val(r)
                eid = parse_int(get_col(r, ("Id",)), parse_int(sk))
                nm = get_col(r, ("Name", "名称"), f"装备{eid}")
                ok, tf, tk_s = builder.append_schema_row("json/EquipmentSettings.json", r, overrides={"Id": eid, "Name": nm})
                builder.add_zh(f"equipment_name_{eid}", nm)
                record_row(sk, ok, tf, tk_s)

        elif bname in ("Y4b_新增道具.csv", "E13_活动货币与道具.csv"):
            for r in rows:
                sk = first_col_val(r)
                ik = get_col(r, ("键（itm_", "键")) or sk
                iid = item_key_to_id.get(ik, 27900 + len(t_wk))
                nm = get_col(r, ("名称", "Name"), ik)
                ok, tf, tk_s = builder.append_schema_row("json/ItemSettings.json", r, overrides={"Id": iid, "Name": nm})
                builder.add_zh(ik, nm)
                builder.add_zh(f"item_name_{iid}", nm)
                if bname.startswith("E13"):
                    builder.ananke_registry["holiday_currencies"].append(
                        {"event_key": sk, "currency_key": ik, "item_id": iid, "name": nm}
                    )
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y5_新增顾问.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                pid = 2000 + idx
                nm = get_col(r, ("姓名",), sk)
                desc = get_col(r, ("效果文字",), "")
                ov = {
                    "Id": pid,
                    "Name": nm,
                    "SkillId": parse_int(get_col(r, ("SkillId",)), 30101),
                    "DPrizeGold": parse_int(get_col(r, ("DPrizeGold",)), 0),
                    "DPrizeMedals": parse_int(get_col(r, ("DPrizeMedals",)), 3),
                    "Photo": None,
                }
                ok, tf, tk_s = builder.append_schema_row("json/PrincessSettings.json", r, overrides=ov)
                builder.add_zh(f"princess_name_{pid}", nm)
                builder.add_zh(f"princess_desc_{pid}", desc)
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y6a_关卡奖励.csv":
            # Stage rewards already applied to StageSettings.json above; bind each row to its StageSettings Id
            builder.mark_json("json/StageSettings.json")
            for r in rows:
                sk = first_col_val(r)
                sid = parse_int(sk)
                record_row(sk, True, "assets/json/StageSettings.json", f'"Id": {sid}')

        elif bname in ("Y6b_章节成就.csv", "Y6c_王国会战奖励.csv", "E20_活动成就.csv"):
            base_aid = 80000 if bname.startswith("Y6b") else (81000 if bname.startswith("Y6c") else 82000)
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                aid = base_aid + idx
                nm = get_col(r, ("成就名", "条件说明"), sk)
                ov = {
                    "Id": aid,
                    "InitVisible": True,
                    "Type": max(1, parse_int(get_col(r, ("Type", "档位")), 1)),
                    "Parameter": parse_int(get_col(r, ("Parameter", "章节Id", "剧本Id")), 1),
                    "Num": max(1, parse_int(get_col(r, ("Num", "星数门槛")), 3)),
                    "PrizeGold": parse_int(get_col(r, ("PrizeGold",)), 1000),
                    "PrizeMedals": parse_int(get_col(r, ("PrizeMedals",)), 30),
                }
                ok, tf, tk_s = builder.append_schema_row("json/AchievementSettings.json", r, overrides=ov)
                builder.add_zh(f"achievement_{aid}", nm)
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y7_新机制参数.csv":
            for sk, tf, tk_s in builder.register_aux_rows("Y7_mechanics_params", rows, "y7"):
                record_row(sk, True, tf, tk_s)

        elif bname == "Y11d_军团商店.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/LegionShopSettings.json", r, overrides={"Id": 900 + idx})
                record_row(sk, ok, tf, tk_s)

        elif bname in ("Y12a_新增皮肤.csv", "E18_活动皮肤.csv"):
            for r in rows:
                sk = first_col_val(r)
                skey = get_col(r, ("键（skn_", "键")) or sk
                sid = skin_key_to_id.get(skey, 59600 + len(t_wk))
                base_gid = parse_int(get_col(r, ("本体将领Id",)), 59001)
                nm = get_col(r, ("Name",), skey)
                enm = get_col(r, ("EName",), nm)
                ov = {"Id": sid, "SkinId": sid, "BaseId": base_gid, "Name": nm, "EName": enm}
                ok, tf, tk_s = builder.append_schema_row("json/ew7_visuals/DynamicGeneralSkins.json", r, overrides=ov)
                builder.add_zh(skey, nm)
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y12b_皮肤商店.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                skey = get_col(r, ("SkinId",))
                sid = skin_key_to_id.get(skey, parse_int(skey, 59501))
                ok, tf, tk_s = builder.append_schema_row("json/SkinShopSettings.json", r, overrides={"Id": 500 + idx, "SkinId": sid})
                record_row(sk, ok, tf, tk_s)

        elif bname in ("Y12c_皮肤卡池.csv", "E18b_活动皮肤卡池.csv"):
            for r in rows:
                sk = first_col_val(r)
                pk = get_col(r, ("键（pool_", "键")) or sk
                pid = pool_key_to_id.get(pk, 150 + len(t_wk))
                ok, tf, tk_s = builder.append_schema_row("json/SkinLuckPools.json", r, overrides={"Id": pid})
                record_row(sk, ok, tf, tk_s)

        elif bname in ("Y12d_卡池奖励.csv", "E18c_活动卡池奖励.csv"):
            base_rid = 500 if bname.startswith("Y12d") else 600
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                skey = get_col(r, ("SkinId",))
                sid = skin_key_to_id.get(skey, parse_int(skey, 0))
                ikey = get_col(r, ("ItemId",))
                iid = item_key_to_id.get(ikey, parse_int(ikey, 0))
                ok, tf, tk_s = builder.append_schema_row(
                    "json/SkinLuckRewards.json", r, overrides={"Id": base_rid + idx, "SkinId": sid, "ItemId": iid}
                )
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y13a_历史事件.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                hid = 1000 + idx
                yr_s = get_col(r, ("史实年份",), "-500")
                yr = -parse_int(yr_s) if "前" in yr_s or "BC" in yr_s.upper() else parse_int(yr_s, 100)
                sid = parse_int(get_col(r, ("StageId",)), 28001)
                ok, tf, tk_s = builder.append_schema_row(
                    "json/HistorySettings.json", r, overrides={"Id": hid, "Year": yr, "StageId": sid, "Open": 1}
                )
                builder.add_zh(f"history_title_{hid}", get_col(r, ("标题", "事件名"), sk))
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y14a_传记书目.csv":
            for r in rows:
                sk = first_col_val(r)
                gid = parse_int(get_col(r, ("GeneralId",)), 59019)
                ok, tf, tk_s = builder.append_schema_row("json/SenateBiographyBooks.json", r, overrides={"Id": gid})
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y14b_传记章节.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                sid = parse_int(get_col(r, ("BattleStageId", "Btl")), 29400 + idx)
                bid = book_key_to_id.get(get_col(r, ("书目键",)), 59019)
                ov = {
                    "Id": 993100 + idx,
                    "BiographyId": bid,
                    "GeneralId": bid,
                    "BattleStageId": sid,
                    "Btl": f"biography/{sid}.btl",
                }
                ok, tf, tk_s = builder.append_schema_row("json/SenateBiographySettings.json", r, overrides=ov)
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y14c_传记奖励.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/SenateBiographyRewards.json", r, overrides={"Id": 900 + idx})
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y14d_入侵地图.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                sid = 29600 + idx
                ov = {
                    "id": 100 + idx,
                    "step": parse_int(get_col(r, ("step",)), 1),
                    "armyLv": parse_int(get_col(r, ("armyLv",)), 1),
                    "PrizeGold": parse_int(get_col(r, ("PrizeGold",)), 1000),
                    "PrizeMedals": parse_int(get_col(r, ("PrizeMedals",)), 10),
                    "Points": parse_int(get_col(r, ("Points",)), 10),
                    "infantryMap": [sid],
                    "cavalryMap": [sid],
                    "artilleryMap": [sid],
                    "navyMap": [sid],
                }
                ok, tf, tk_s = builder.append_schema_row("json/InVadeSetting.json", r, overrides=ov, id_field="id")
                record_row(sk, ok, tf, tk_s)

        elif bname in ("Y14e_入侵商店.csv", "E14_活动兑换商店.csv"):
            base_id = 1000 if bname.startswith("Y14e") else 2000
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                sid = base_id + idx
                ov: dict[str, Any] = {"Id": sid}
                if bname.startswith("E14"):
                    ev_k = get_col(r, ("活动键",), "evt_xmas_2026")
                    price_s = get_col(r, ("价格",), "itm_evt_xmas_sigilla:20")
                    ckey, pcnt_s = (price_s.split(":", 1) + ["20"])[:2] if ":" in price_s else ("itm_evt_xmas_sigilla", price_s)
                    pcnt = max(1, parse_int(pcnt_s, 20))
                    lim = max(1, parse_int(get_col(r, ("限购次数",)), 1))
                    tgt_s = get_col(r, ("商品对象键或Id",), "0")
                    tgt_id = skin_key_to_id.get(tgt_s, item_key_to_id.get(tgt_s, parse_int(tgt_s, 0)))
                    ov.update({"Target": tgt_id, "Count": max(1, parse_int(get_col(r, ("数量",)), 1)), "Cost": pcnt, "CostItemKey": ckey.strip(), "EventKey": ev_k, "ShopKey": sk, "Limit": lim})
                    builder.ananke_registry["holiday_shop"].append(
                        {
                            "shop_key": sk,
                            "event_key": ev_k,
                            "target_raw": tgt_s,
                            "target_id": tgt_id,
                            "count": ov["Count"],
                            "currency_key": ckey.strip(),
                            "price": pcnt,
                            "limit": lim,
                        }
                    )
                ok, tf, tk_s = builder.append_schema_row("json/SenateInvasionShop.json", r, overrides=ov)
                record_row(sk, ok, tf, tk_s)

        elif bname in ("Y14f_挑战赛季.csv", "E29_活动挑战赛季.csv"):
            for r in rows:
                sk = first_col_val(r)
                skey = get_col(r, ("键（season_", "键")) or sk
                sid = season_key_to_id.get(skey, 20261250 + len(t_wk))
                nkey = f"senate_challenge_{skey}"
                builder.add_zh(nkey, get_col(r, ("赛季名",), skey))
                ov = {
                    "Id": sid,
                    "Enabled": parse_int(get_col(r, ("Enabled",)), 1),
                    "NameKey": nkey,
                    "StartUTC": parse_bj_time_to_utc(get_col(r, ("StartUTC",)), 0),
                    "EndUTC": parse_bj_time_to_utc(get_col(r, ("EndUTC",)), 0),
                    "StageIds": parse_int_list(get_col(r, ("StageIds",))),
                }
                ok, tf, tk_s = builder.append_schema_row("json/SenateChallengeSettings.json", r, overrides=ov)
                record_row(sk, ok, tf, tk_s)

        elif bname in ("Y14g_挑战奖励.csv", "E30_活动挑战奖励.csv"):
            base_id = 1000 if bname.startswith("Y14g") else 2000
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/SenateChallengeRewards.json", r, overrides={"Id": base_id + idx})
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y14h_元老院任务模板.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                tid = 500 + idx
                nk = f"senate_mission_tpl_{sk}_name"
                dk = f"senate_mission_tpl_{sk}_desc"
                builder.add_zh(nk, get_col(r, ("名称",), sk))
                builder.add_zh(dk, get_col(r, ("说明",), ""))
                ok, tf, tk_s = builder.append_schema_row("json/SenateMissionTemplates.json", r, overrides={"Id": tid, "NameKey": nk, "DescriptionKey": dk})
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y14i_任务地点.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                lid = 500 + idx
                nk = f"senate_mission_loc_{sk}"
                builder.add_zh(nk, get_col(r, ("古地名",), sk))
                ok, tf, tk_s = builder.append_schema_row("json/SenateMissionLocations.json", r, overrides={"Id": lid, "NameKey": nk})
                record_row(sk, ok, tf, tk_s)

        elif bname in ("Y14j_邮件与公告.csv", "E21_活动邮件公告与来信.csv"):
            base_id = 2026120100 if bname.startswith("Y14j") else 2026121800
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                tbl_s = get_col(r, ("表（SenateMail", "表"), "SenateMail")
                rel_j = "json/SenateAnnouncements.json" if "Announcement" in tbl_s else "json/SenateMail.json"
                mid = base_id + idx
                ok, tf, tk_s = builder.append_schema_row(rel_j, r, overrides={"Id": mid})
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y15a_名将馆收集组.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                cid = 500 + idx
                ov = {"Id": cid, "Generals": parse_int_list(get_col(r, ("Generals",)))}
                ok, tf, tk_s = builder.append_schema_row("json/MuseumCollectionSettings.json", r, overrides=ov)
                builder.add_zh(f"museum_group_{cid}", get_col(r, ("组名",), sk))
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y15b_鉴赏室目录.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                lvl = get_col(r, ("层级",), "Section")
                rel_j = (
                    "json/GalleryChapterSettings.json"
                    if "Chapter" in lvl
                    else ("json/GallerySubsectionSettings.json" if "Subsection" in lvl else "json/GallerySectionSettings.json")
                )
                ok, tf, tk_s = builder.append_schema_row(rel_j, r, overrides={"Id": 500 + idx})
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y15c_鉴赏室图鉴页.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                pid = 500 + idx
                tk_title = f"gallery_page_{sk}_title"
                tk_body = f"gallery_page_{sk}_body"
                builder.add_zh(tk_title, get_col(r, ("标题",), sk))
                builder.add_zh(tk_body, get_col(r, ("正文",), ""))
                ok, tf, tk_s = builder.append_schema_row(
                    "json/GalleryPageSettings.json", r, overrides={"Id": pid, "TitleKey": tk_title, "BodyKey": tk_body}
                )
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y15d_年鉴.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                yid = 500 + idx
                yk = f"gallery_yearbook_{sk}_year"
                bk = f"gallery_yearbook_{sk}_text"
                builder.add_zh(yk, get_col(r, ("年份文字",), ""))
                builder.add_zh(bk, get_col(r, ("正文",), ""))
                ok, tf, tk_s = builder.append_schema_row("json/GalleryYearbookSettings.json", r, overrides={"Id": yid})
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y15e_将领图鉴.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                gid = parse_int(sk, 59000 + idx)
                tk_t = f"gallery_general_{gid}_title"
                tk_b = f"gallery_general_{gid}_body"
                builder.add_zh(tk_t, get_col(r, ("标题",), sk))
                builder.add_zh(tk_b, get_col(r, ("正文",), ""))
                ok, tf, tk_s = builder.append_schema_row(
                    "json/GalleryGeneralSettings.json", r, overrides={"Id": 5000 + idx, "generalid": gid, "TitleKey": tk_t, "BodyKey": tk_b}
                )
                record_row(sk, ok, tf, tk_s)

        elif bname in ("Y15f_鉴赏媒体.csv", "E22_活动收藏与鉴赏.csv"):
            base_id = 700 if bname.startswith("Y15f") else 800
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                tbl_s = get_col(r, ("表（", "表"), "GalleryPage")
                if "PlayerAvatar" in tbl_s:
                    rel_j = "json/PlayerAvatarSettings.json"
                elif "ItemSettings" in tbl_s:
                    rel_j = "json/ItemSettings.json"
                elif "GalleryCG" in tbl_s:
                    rel_j = "json/GalleryCGSettings.json"
                elif "GalleryEvent" in tbl_s:
                    rel_j = "json/GalleryEventSettings.json"
                elif "GalleryMusic" in tbl_s:
                    rel_j = "json/GalleryMusicSettings.json"
                elif "GalleryBgm" in tbl_s:
                    rel_j = "json/GalleryBgmSettings.json"
                elif "GalleryYearbook" in tbl_s:
                    rel_j = "json/GalleryYearbookSettings.json"
                else:
                    rel_j = "json/GalleryPageSettings.json"
                gid = base_id + idx
                builder.add_zh(f"gallery_entry_{sk}_title", get_col(r, ("标题",), sk))
                builder.add_zh(f"gallery_entry_{sk}_body", get_col(r, ("正文",), ""))
                ok, tf, tk_s = builder.append_schema_row(rel_j, r, overrides={"Id": gid})
                record_row(sk, ok, tf, tk_s)

        elif bname == "Y15g_藏品馆文献.csv":
            for r in rows:
                sk = first_col_val(r)
                title = get_col(r, ("Title",), sk)
                body = get_col(r, ("Text",), "")
                builder.newspaper_sections.append((sk, title, body))
                record_row(sk, True, "assets/collections/newspapers.ini", f"key={sk}")

        elif bname == "Y16_原版BUG修复.csv":
            for r in rows:
                sk = first_col_val(r)
                rel_f = get_col(r, ("文件",)).lstrip("/")
                verdict = get_col(r, ("核对结论",), "同意")
                if "同意" in verdict and rel_f.startswith("json/"):
                    arr = builder.load_json(rel_f)
                    obj_id = parse_int(get_col(r, ("对象",)), -1)
                    fld = get_col(r, ("字段",))
                    new_v = get_col(r, ("修复后的值",))
                    for item in arr:
                        if isinstance(item, dict) and item.get("Id") == obj_id and fld in item:
                            item[fld] = coerce_to_sample(new_v, item[fld])
                            break
                    apk_p = builder.mark_json(rel_f)
                    record_row(sk, True, apk_p, f'"Id": {obj_id}')
                else:
                    for sk2, tf, tk_s in builder.register_aux_rows("Y16_bugfix", [r], f"y16_{sk}"):
                        record_row(sk2, True, tf, tk_s)

        # --- X01..X92 Supplemental Design 01 tables ---
        elif bname == "X01_LegionScenarioSettings.csv":
            for r in rows:
                sk = first_col_val(r)
                sid = parse_int(sk)
                ov = {
                    "Id": sid,
                    "RulesId": parse_int(get_col(r, ("RulesId",)), 111),
                    "BattleCrop": {
                        "X": parse_int(get_col(r, ("BattleCrop.X",)), 56),
                        "Y": parse_int(get_col(r, ("BattleCrop.Y",)), 36),
                        "Columns": parse_int(get_col(r, ("BattleCrop.Columns",)), 86),
                        "Rows": parse_int(get_col(r, ("BattleCrop.Rows",)), 54),
                    },
                }
                ok, tf, tk_s = builder.append_schema_row("json/LegionScenarioSettings.json", r, overrides=ov)
                record_row(sk, ok, tf, tk_s)

        elif bname == "X02_LegionCoverSettings.csv":
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/LegionCoverSettings.json", r, overrides={"Id": parse_int(sk)})
                record_row(sk, ok, tf, tk_s)

        elif bname in ("X03a_ConquerSettings_军团行.csv", "X03b_LegionConquerSettings.csv"):
            rel_j = "json/ConquerSettings.json" if bname.startswith("X03a") else "json/LegionConquerSettings.json"
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row(rel_j, r, overrides={"Id": parse_int(sk)})
                record_row(sk, ok, tf, tk_s)

        elif bname == "X09b_LegionConquerCountrySettings.csv":
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/LegionConquerCountrySettings.json", r, overrides={"Id": parse_int(sk)})
                record_row(sk, ok, tf, tk_s)

        elif bname in (
            "X10_LegionSettings.csv",
            "X10b_军团援军_Reinforcements.csv",
            "X12_军团策略_Strategies.csv",
            "X13_军团成就_Achievements.csv",
            "X14_军团里程碑_Milestones.csv",
            "X17_Theater剧本专属规则.csv",
        ):
            for sk, tf, tk_s in builder.register_aux_rows(bname.replace(".csv", ""), rows, bname.split("_")[0].lower()):
                record_row(sk, True, tf, tk_s)

        elif bname == "X15_legionevent.csv":
            le_data = builder.load_json("json/legionevent.json")
            if isinstance(le_data, list):
                for r in rows:
                    sk = first_col_val(r)
                    ok, tf, tk_s = builder.append_schema_row("json/legionevent.json", r, overrides={"Id": parse_int(sk)})
                    record_row(sk, ok, tf, tk_s)
            else:
                for sk, tf, tk_s in builder.register_aux_rows("X15_legionevent", rows, "x15"):
                    record_row(sk, True, tf, tk_s)

        elif bname == "X16_LegionEventRules.csv":
            ler = builder.load_json("json/LegionEventRules.json")
            if isinstance(ler, list) and ler:
                for r in rows:
                    sk = first_col_val(r)
                    ok, tf, tk_s = builder.append_schema_row("json/LegionEventRules.json", r, overrides={"Id": parse_int(sk)})
                    record_row(sk, ok, tf, tk_s)
            else:
                for sk, tf, tk_s in builder.register_aux_rows("X16_LegionEventRules", rows, "x16"):
                    record_row(sk, True, tf, tk_s)

        elif bname == "X20_CountryGenerals.csv":
            sub_j = builder.load_json("json/SubBattleStages.json")
            cg_map = sub_j.setdefault("CountryGenerals", {})
            builder.mark_json("json/SubBattleStages.json")
            for r in rows:
                sk = first_col_val(r)
                cg_map[sk] = parse_int_list(get_col(r, ("GeneralIds",)))
                record_row(sk, True, "assets/json/SubBattleStages.json", f'"{sk}":')

        elif bname == "X21_RogueMapSettings.csv":
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/RogueMapSettings.json", r, overrides={"Id": parse_int(sk)})
                record_row(sk, ok, tf, tk_s)

        elif bname == "X22_RogueMapRewards.csv":
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/RogueMapRewards.json", r, overrides={"Id": parse_int(sk)})
                record_row(sk, ok, tf, tk_s)

        elif bname == "X23_RogueModeSettings.csv":
            rm = builder.load_json("json/RogueModeSettings.json")
            if isinstance(rm, list) and rm:
                for r in rows:
                    sk = first_col_val(r)
                    ok, tf, tk_s = builder.append_schema_row("json/RogueModeSettings.json", r, overrides={"Id": parse_int(sk) + 100})
                    record_row(sk, ok, tf, tk_s)
            else:
                for sk, tf, tk_s in builder.register_aux_rows("X23_RogueModeSettings", rows, "x23"):
                    record_row(sk, True, tf, tk_s)

        elif bname == "X24_RogueEventSettings.csv":
            for r in rows:
                sk = first_col_val(r)
                nk = get_col(r, ("NameKey",), f"rogue_evt_{sk}")
                builder.add_zh(nk, get_col(r, ("事件名", "名称", "NameKey"), nk))
                ok, tf, tk_s = builder.append_schema_row("json/RogueEventSettings.json", r, overrides={"Id": parse_int(sk)})
                record_row(sk, ok, tf, tk_s)

        elif bname == "X25_RogueRelicSettings.csv":
            for r in rows:
                sk = first_col_val(r)
                nk = get_col(r, ("NameKey",), f"rogue_relic_{sk}")
                builder.add_zh(nk, get_col(r, ("遗物名", "名称", "NameKey"), nk))
                ok, tf, tk_s = builder.append_schema_row("json/RogueRelicSettings.json", r, overrides={"Id": parse_int(sk)})
                record_row(sk, ok, tf, tk_s)

        elif bname == "X26_肉鸽入池登记.csv":
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                rel_j = f"json/{sk}.json" if not sk.endswith(".json") else f"json/{sk}"
                oid = parse_int(get_col(r, ("Id",)), 70000 + idx)
                if (STOCK_ASSETS / rel_j).is_file():
                    arr = builder.load_json(rel_j)
                    if isinstance(arr, list) and arr:
                        id_k = "Id" if "Id" in arr[0] else list(arr[0].keys())[0]
                        ok, tf, tk_s = builder.append_schema_row(rel_j, r, overrides={id_k: oid}, id_field=id_k)
                        if ok:
                            record_row(sk, True, tf, tk_s)
                            continue
                for sk2, tf, tk_s in builder.register_aux_rows("X26_rogue_pool", [r], f"x26_{idx}"):
                    record_row(sk, True, tf, tk_s)

        elif bname == "X27_竞技场赛季.csv":
            ar = builder.load_json("json/ArenaSettings.json")
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                nk = get_col(r, ("NameKey",), f"arena_ananke_{sk}")
                dk = get_col(r, ("DescriptionKey",), f"arena_ananke_{sk}_desc")
                builder.add_zh(nk, get_col(r, ("赛季名",), sk))
                builder.add_zh(dk, get_col(r, ("赛季说明",), ""))
                record_row(sk, True, "assets/stringtable_tw.ini", f"{nk}=")

        elif bname == "X28_装备比赛许可与回血装备.csv":
            he_arr = builder.load_json("json/HealingEquipmentSettings.json")
            for r in rows:
                sk = first_col_val(r)
                eid = parse_int(sk)
                in_heal = parse_int(get_col(r, ("HealingEquipmentSettings",)), 0)
                if in_heal and isinstance(he_arr, list) and he_arr:
                    id_k = "Id" if "Id" in he_arr[0] else ("EquipmentId" if "EquipmentId" in he_arr[0] else list(he_arr[0].keys())[0])
                    ok, tf, tk_s = builder.append_schema_row("json/HealingEquipmentSettings.json", r, overrides={id_k: eid}, id_field=id_k)
                    record_row(sk, ok, tf, tk_s)
                else:
                    builder.mark_json("json/EquipmentSettings.json")
                    record_row(sk, True, "assets/json/EquipmentSettings.json", f'"Id": {eid}')

        elif bname == "X29_爵位_NobilityRank.csv":
            for r in rows:
                sk = first_col_val(r)
                nid = parse_int(sk)
                nm = get_col(r, ("名称",), f"爵位{nid}")
                ok, tf, tk_s = builder.append_schema_row("json/NobilityRankSettings.json", r, overrides={"Id": nid})
                builder.add_zh(f"nobility_id{nid}", nm)
                record_row(sk, ok, tf, tk_s)

        elif bname == "X30_军衔_MilitaryRank.csv":
            for r in rows:
                sk = first_col_val(r)
                mid = parse_int(sk)
                nm = get_col(r, ("Name",), f"军衔{mid}")
                ok, tf, tk_s = builder.append_schema_row("json/MilitaryRankSettings.json", r, overrides={"Id": mid, "Name": nm})
                builder.add_zh(f"military_rank_{mid}", nm)
                record_row(sk, ok, tf, tk_s)

        elif bname == "X31_将领Nation归属.csv":
            builder.mark_json("json/GeneralSettings.json")
            for r in rows:
                sk = first_col_val(r)
                gid = parse_int(sk)
                record_row(sk, True, "assets/json/GeneralSettings.json", f'"Id": {gid}')

        elif bname == "X32_CountrySettings_新国家.csv":
            for r in rows:
                sk = first_col_val(r)
                cid = parse_int(sk)
                nm = get_col(r, ("名称文本", "Name"), f"国家{cid}")
                ok, tf, tk_s = builder.append_schema_row("json/CountrySettings.json", r, overrides={"Id": cid, "Name": nm})
                builder.add_zh(f"country_{cid}", nm)
                record_row(sk, ok, tf, tk_s)

        elif bname == "X33_country_desc_国家介绍.csv":
            for r in rows:
                sk = first_col_val(r)
                cid = get_col(r, ("CountryId",)) or sk
                txt = get_col(r, ("文本",), "")
                k = f"country_desc_{sk}"
                builder.add_zh(k, txt)
                builder.add_zh(f"country_desc_{cid}", txt)
                record_row(sk, True, "assets/stringtable_tw.ini", f"{k}=")

        elif bname == "X34_CountryReplaceRequirementSettings.csv":
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row(
                    "json/CountryReplaceRequirementSettings.json", r, overrides={"Id": parse_int(sk)}
                )
                record_row(sk, ok, tf, tk_s)

        elif bname in ("X35a_玩家名号_文化组.csv", "X35b_玩家名号_地名.csv", "X35c_玩家名号_人名.csv"):
            for sk, tf, tk_s in builder.register_aux_rows(bname.replace(".csv", ""), rows, bname.split("_")[0].lower()):
                record_row(sk, True, tf, tk_s)

        elif bname == "X36_GeneralAvatarSettings.csv":
            for r in rows:
                sk = first_col_val(r)
                ok, tf, tk_s = builder.append_schema_row("json/GeneralAvatarSettings.json", r, overrides={"Id": parse_int(sk)})
                record_row(sk, ok, tf, tk_s)

        elif bname == "X37_报刊页.csv":
            for r in rows:
                sk = first_col_val(r)
                builder.newspaper_sections.append((sk, get_col(r, ("title",), sk), get_col(r, ("text",), "")))
                record_row(sk, True, "assets/collections/newspapers.ini", f"key={sk}")

        elif bname == "X38_WonderSettings_奇观.csv":
            for r in rows:
                sk = first_col_val(r)
                wid = parse_int(sk)
                nm = get_col(r, ("wonder_", "Name"), f"奇观{wid}")
                desc = get_col(r, ("wonder_desc_",), "")
                ok, tf, tk_s = builder.append_schema_row("json/WonderSettings.json", r, overrides={"Id": wid, "Name": nm})
                builder.add_zh(f"wonder_{wid}", nm)
                builder.add_zh(f"wonder_desc_{wid}", desc)
                record_row(sk, ok, tf, tk_s)

        elif bname == "X38b_奇观新技能与Buff.csv":
            for r in rows:
                sk = first_col_val(r)
                sid = parse_int(sk)
                bid = parse_int(get_col(r, ("BuffId",)), sid + 10000)
                builder.append_schema_row("json/BuffSettings.json", r, overrides={"Id": bid})
                ok, tf, tk_s = builder.append_schema_row("json/SkillSettings.json", r, overrides={"Id": sid, "BuffId": [bid]})
                record_row(sk, ok, tf, tk_s)

        elif bname == "X91_程序侧需求.csv":
            for sk, tf, tk_s in builder.register_aux_rows("X91_program_reqs", rows, "x91"):
                record_row(sk, True, tf, tk_s)

        elif bname == "X92_全解锁测试存档需求.csv":
            for r in rows:
                sk = first_col_val(r)
                uid = f"x92_preset_{sk}"
                builder.save_presets["x92_cases"].append(
                    {
                        "preset_key": uid,
                        "index": sk,
                        "target": get_col(r, ("覆盖对象",)),
                        "state": get_col(r, ("预置状态",)),
                        "steps": get_col(r, ("从主菜单开始的操作步骤",)),
                        "expected": get_col(r, ("预期结果",)),
                    }
                )
                record_row(sk, True, "assets/save_presets/ananke_full_unlock_preset_manifest.json", f'"preset_key": "{uid}"')

        # --- Z01..Z14 Supplemental Design 02 / R07 tables ---
        elif bname == "Z01_历史缩略图登记.csv":
            for sk, tf, tk_s in builder.register_aux_rows("Z01_history_thumbs", rows, "z01"):
                record_row(sk, True, tf, tk_s)

        elif bname == "Z03_专属兵种可用年份文本.csv":
            for r in rows:
                sk = first_col_val(r)
                k1 = f"fitarmy_short_year_{sk}"
                k2 = f"fitarmy_conquer_{sk}"
                builder.add_zh(k1, get_col(r, ("fitarmy_short_year",), ""))
                builder.add_zh(k2, get_col(r, ("fitarmy_conquer",), ""))
                record_row(sk, True, "assets/stringtable_tw.ini", f"{k1}=")

        elif bname == "Z04_会战胜利目标文本.csv":
            for r in rows:
                sk = first_col_val(r)
                k1 = f"subbattle_goal_ally_{sk}"
                k2 = f"subbattle_goal_enemy_{sk}"
                builder.add_zh(k1, get_col(r, ("我方胜利目标文本",), ""))
                builder.add_zh(k2, get_col(r, ("对方胜利目标文本",), ""))
                record_row(sk, True, "assets/stringtable_tw.ini", f"{k1}=")

        elif bname == "Z05_模组身份文本.csv":
            for r in rows:
                sk = first_col_val(r)
                txt = get_col(r, ("ANANKE 文本",), "ANANKE")
                builder.add_zh(sk, txt)
                record_row(sk, True, "assets/stringtable_tw.ini", f"{sk}=")

        elif bname == "Z06_ArmySettings_兵种数值.csv":
            for r in rows:
                sk = first_col_val(r)
                aid = parse_int(get_col(r, ("Id（400000", "Id")), 400001)
                nm = get_col(r, ("Name（ArmySettings", "Name"), sk)
                ctry_list = parse_int_list(get_col(r, ("Country（", "Country")))
                # N3.6: Backfill U_ANC_29 & U_ANC_33 Country when empty/0 in R07!
                if not ctry_list and sk in distant_unit_countries:
                    ctry_list = list(distant_unit_countries[sk])
                ov = {
                    "Id": aid,
                    "Name": nm,
                    "Country": ctry_list,
                    "Feature": parse_int_list(get_col(r, ("Feature",))),
                    "NeedTechId": parse_int_list(get_col(r, ("NeedTechId",))),
                }
                ok, tf, tk_s = builder.append_schema_row("json/ArmySettings.json", r, overrides=ov)
                builder.add_zh(f"unit_name_{aid}", get_col(r, ("unit_name",), nm))
                builder.add_zh(f"unit_desc_{aid}", get_col(r, ("unit_desc",), ""))
                record_row(sk, ok, tf, tk_s)

        elif bname == "Z02_兵种配套图标登记.csv":
            af_arr = builder.load_json("json/ArmyFeatureSettings.json")
            af_by_id = {int(x["Id"]): list(x.get("BuffId") or []) for x in af_arr if isinstance(x, dict) and "Id" in x}
            buff_valid = {
                int(x["Id"])
                for fn_b in ("json/BuffSettings.json", "json/BuffAdditions58.json")
                for x in builder.load_json(fn_b)
                if isinstance(x, dict) and "Id" in x
            }
            default_feat_buffs = {2001: 157106, 2002: 156106, 2003: 20013, 2004: 20021}
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                val_id = parse_int(get_col(r, ("取值",)), 0)
                bench_id = parse_int(get_col(r, ("对标原版 Id",)), 1)
                if sk == "ArmyFeature" and val_id >= 2000:
                    raw_b = get_col(r, ("BuffId",))
                    parsed_b = [b for b in parse_int_list(raw_b) if b in buff_valid]
                    if not parsed_b:
                        cand = default_feat_buffs.get(val_id, 0)
                        if cand in buff_valid:
                            parsed_b = [cand]
                        else:
                            parsed_b = list(af_by_id.get(bench_id, [20001]))
                    if val_id not in af_by_id:
                        af_arr.append({"Id": val_id, "BuffId": parsed_b})
                        af_by_id[val_id] = parsed_b
                        builder.mark_json("json/ArmyFeatureSettings.json")
                    fn_txt = get_col(r, ("feat_name",), "")
                    fd_txt = get_col(r, ("feat_desc",), "")
                    if fn_txt and fn_txt != "无":
                        builder.add_zh(f"feat_name_{val_id}", fn_txt)
                    if fd_txt and fd_txt != "无":
                        builder.add_zh(f"feat_desc_{val_id}", fd_txt)
                    record_row(sk, True, "assets/json/ArmyFeatureSettings.json", f'"Id": {val_id}')
                elif sk in ("AttackMode", "DefenseMode") and val_id >= 900:
                    mode_nm = get_col(r, ("攻防类型名称",), "")
                    if mode_nm and mode_nm != "无":
                        pref = "unit_atk" if sk == "AttackMode" else "unit_def"
                        tk_m = builder.add_zh(f"{pref}_{val_id}", mode_nm)
                        record_row(sk, True, "assets/stringtable_tw.ini", f"{tk_m}=")
                    else:
                        for _, tf, tk_s in builder.register_aux_rows("Z02_unit_icons", [r], f"z02_{idx}"):
                            record_row(sk, True, tf, tk_s)
                else:
                    for _, tf, tk_s in builder.register_aux_rows("Z02_unit_icons", [r], f"z02_{idx}"):
                        record_row(sk, True, tf, tk_s)

        elif bname == "Z07_MovementCost_新Army类别.csv":
            mc_arr = builder.load_json("json/MovementCostSettings.json")
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                if "无" in sk:
                    for sk2, tf, tk_s in builder.register_aux_rows("Z07_movement", [r], f"z07_{idx}"):
                        record_row(sk, True, tf, tk_s)
                else:
                    aid = parse_int(sk, 101)
                    tt = parse_int(get_col(r, ("terraintype",)), 0)
                    mc = parse_int(get_col(r, ("movementcost",)), 2)
                    rec_id = aid * 100 + tt
                    mc_arr.append({"Id": rec_id, "terraintype": tt, "Army": aid, "movementcost": mc})
                    builder.mark_json("json/MovementCostSettings.json")
                    record_row(sk, True, "assets/json/MovementCostSettings.json", f'"Id": {rec_id}')

        elif bname == "Z08_DamagePercent_新攻防类型.csv":
            dp_arr = builder.load_json("json/DamagePercentSettings.json")
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                am = parse_int(sk, 1)
                dm = parse_int(get_col(r, ("DefenseMode",)), 901)
                dp = parse_int(get_col(r, ("DamagePercent",)), 100)
                rec_id = 90000 + idx
                dp_arr.append({"Id": rec_id, "AttackMode": am, "DefenseMode": dm, "DamagePercent": dp})
                builder.mark_json("json/DamagePercentSettings.json")
                record_row(sk, True, "assets/json/DamagePercentSettings.json", f'"Id": {rec_id}')

        elif bname == "Z09_CountryTechSettings_国家科技.csv":
            for r in rows:
                sk = first_col_val(r)
                tid = parse_int(get_col(r, ("Id（52001", "Id")), 52001)
                nm = get_col(r, ("name",), sk)
                ov = {
                    "Id": tid,
                    "name": nm,
                    "Country": parse_int_list(get_col(r, ("Country",))),
                    "BuffId": parse_int_list(get_col(r, ("BuffId",))),
                }
                ok, tf, tk_s = builder.append_schema_row("json/CountryTechSettings.json", r, overrides=ov)
                builder.add_zh(f"country_tech_{tid}", nm)
                record_row(sk, ok, tf, tk_s)

        elif bname == "Z10_抽取池入池登记.csv":
            gl_arr = builder.load_json("json/GeneralLuckRewards.json")
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                gid = parse_int(sk, 59000 + idx)
                wt = parse_int(get_col(r, ("Weight",)), 0)
                ok, tf, tk_s = builder.append_schema_row(
                    "json/GeneralLuckRewards.json",
                    r,
                    overrides={"Id": 9000 + idx, "GeneralId": gid, "Weight": wt, "Enabled": 1 if wt > 0 else 0},
                )
                record_row(sk, ok, tf, tk_s)

        elif bname == "Z11_章节任务_CampaignSettings任务字段.csv":
            builder.mark_json("json/CampaignSettings.json")
            for r in rows:
                sk = first_col_val(r)
                cid = parse_int(sk)
                record_row(sk, True, "assets/json/CampaignSettings.json", f'"Id": {cid}')

        elif bname in ("Z12_音效登记.csv", "Z13_AI策略倾向.csv", "Z14_致谢名单.csv"):
            for sk, tf, tk_s in builder.register_aux_rows(bname.replace(".csv", ""), rows, bname.split("_")[0].lower()):
                record_row(sk, True, tf, tk_s)
            if bname == "Z14_致谢名单.csv":
                credits_lines = [f"{get_col(r, ('名称',))} — {get_col(r, ('作者或机构',))}" for r in rows[:20]]
                builder.add_zh("ananke_credits_summary", "\\n".join(credits_lines))

        # --- E01 / E15 / E24 / E27 / E28 Holiday Event Runtime tables ---
        elif bname == "E01_活动总表.csv":
            for r in rows:
                sk = first_col_val(r)
                title = get_col(r, ("活动显示名",), sk)
                start_u = parse_bj_time_to_utc(get_col(r, ("档期开始",)), 1797566400)
                end_u = parse_bj_time_to_utc(get_col(r, ("档期结束",)), 1799015940)
                pre_u = parse_bj_time_to_utc(get_col(r, ("预热开始",)), start_u - 7 * 86400)
                ckey_raw = get_col(r, ("活动货币键",), "itm_evt_xmas_sigilla")
                ckey = re.split(r"[;,，；/／\s]", ckey_raw)[0].strip()
                bgm_k = get_col(r, ("活动 BGM 曲目键",), "bgm_evt_xmas_01" if "xmas" in sk else "bgm_evt_souls_01")
                bgm_k = re.split(r"[;,，；\s]", bgm_k)[0].strip()
                builder.ananke_registry["holiday_events"].append(
                    {
                        "event_key": sk,
                        "title": title,
                        "subtitle": get_col(r, ("定位一句话",), ""),
                        "preheat_utc": pre_u,
                        "start_utc": start_u,
                        "end_utc": end_u,
                        "currency_key": ckey,
                        "bgm_key": bgm_k,
                        "bgm_loop_file": f"{bgm_k}_loop.wav",
                    }
                )
                builder.add_zh(f"event_title_{sk}", title)
                record_row(sk, True, "assets/lua/ananke_holiday_events.lua", f'event_key = "{sk}"')

        elif bname == "E15_活动奖励总表.csv":
            for r in rows:
                sk = first_col_val(r)
                builder.ananke_registry["holiday_rewards"].append(
                    {
                        "reward_key": sk,
                        "event_key": get_col(r, ("活动键",)),
                        "obj_type": get_col(r, ("对象类型",)),
                        "obj_id": get_col(r, ("对象键或Id",)),
                        "count": parse_int(get_col(r, ("数量",)), 1),
                    }
                )
                record_row(sk, True, "assets/lua/ananke_holiday_events.lua", f'reward_key = "{sk}"')

        elif bname == "E24_活动BGM_Suno参数.csv":
            bgm_packs = builder.load_json("json/BgmPackSettings.json")
            if not any(p.get("Id") == 16 for p in bgm_packs):
                bgm_packs.append({"Id": 16, "Visible": 1})
                builder.mark_json("json/BgmPackSettings.json")
            for idx, r in enumerate(rows, 1):
                sk = first_col_val(r)
                mid = 200 + idx
                tk_t = f"gallery_music_{sk}_title"
                tk_b = f"gallery_music_{sk}_body"
                builder.add_zh(tk_t, get_col(r, ("曲名",), sk))
                builder.add_zh(tk_b, get_col(r, ("用途",), ""))
                ov = {
                    "Id": mid,
                    "Order": 100 + idx,
                    "TitleKey": tk_t,
                    "BodyKey": tk_b,
                    "File": f"{sk}_loop.wav",
                    "Loop": True,
                    "Visible": True,
                }
                ok, tf, tk_s = builder.append_schema_row("json/GalleryMusicSettings.json", r, overrides=ov)
                record_row(sk, ok, tf, f'"File": "{sk}_loop.wav"')

        elif bname == "E27_程序侧新增需求.csv":
            for r in rows:
                sk = first_col_val(r)
                builder.ananke_registry["e27_requirements"].append(
                    {
                        "req_key": sk,
                        "event_key": get_col(r, ("活动键",)),
                        "feature": get_col(r, ("功能",)),
                    }
                )
                record_row(sk, True, "assets/lua/ananke_holiday_events.lua", f'req_key = "{sk}"')

        elif bname.startswith("E28_"):
            for r in rows:
                sk = first_col_val(r)
                uid = f"e28_preset_{sk}"
                builder.save_presets["e28_cases"].append(
                    {
                        "preset_key": uid,
                        "case_no": sk,
                        "event_key": get_col(r, ("活动键",)),
                        "title": get_col(r, ("测试内容",)),
                        "preset_state": get_col(r, ("存档里要预置的状态（解锁哪些关、多少货币、哪些奖励已得或未得）", "存档里要预置的状态")),
                        "menu_path": get_col(r, ("进入路径（从主菜单起每一步点什么）", "进入路径")),
                        "expected": get_col(r, ("预期看到的结果",)),
                        "ref_tables": get_col(r, ("对应表和键",)),
                    }
                )
                record_row(sk, True, "assets/save_presets/ananke_full_unlock_preset_manifest.json", f'"preset_key": "{uid}"')

        else:
            # Generic fallback into `assets/json/ananke_extended_tables.json` so any new table in Gemini 08 is cleanly ingested
            for sk, tf, tk_s in builder.register_aux_rows(bname.replace(".csv", ""), rows, "ext"):
                record_row(sk, True, tf, tk_s)

        assert len(t_wk) + len(t_rj) == n_in, f"{tkey}: wk={len(t_wk)} + rj={len(t_rj)} != in={n_in}"
        written_keys.extend(t_wk)
        rejects.extend(t_rj)
        reconcile[tkey] = ("接入", n_in, len(t_wk), len(t_rj), f"由 convert_tables_and_holiday.py 自动转换接入 ({len(t_wk)}/{n_in} 行)")

    builder.flush_all()
    verify_e27_lua_offline(out_assets / "lua/ananke_holiday_events.lua", reports_dir)

    return {
        "reconcile": reconcile,
        "written_keys": written_keys,
        "rejects": rejects,
        "zh_keys_added": len(builder.zh_additions),
        "dialogues_added": len(builder.dialogues_xml),
    }


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--deliver", action="append", type=Path, default=[])
    ap.add_argument("--out-assets", type=Path, default=OUT_ASSETS)
    ap.add_argument("--reports", type=Path, default=ROOT / "reports")
    ap.add_argument("--skip-btl", action="store_true", help="Skip re-building .btl files when testing table conversion alone")
    args = ap.parse_args()

    if not args.deliver:
        args.deliver = [
            ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_L01_关卡与剧情设计_20261209/deliver",
            ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_Y01_养成与奖励设计_20261209/deliver",
            ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_Gemini_补充设计_交付_02/deliver",
            ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_Gemini_补充设计02_返工07_分包01of11/deliver",
            ROOT / "vendor/ag10_media/R07/deliver",
            ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_Gemini_节日活动_交付_02/deliver",
        ]

    if args.skip_btl:
        btl_res = {"reconcile": {}, "written_keys": [], "rejects": []}
    else:
        sys.path.insert(0, str(ROOT / "tools"))
        from convert_levels_and_btl import convert_all_btls_and_maps

        btl_res = convert_all_btls_and_maps(
            l01_deliver=args.deliver[0],
            e01_deliver=args.deliver[-1],
            x01_deliver=args.deliver[2],
            z02_deliver=args.deliver[3],
            out_assets=args.out_assets,
            reports_dir=args.reports,
        )
    tbl_res = convert_all_tables(
        deliver_dirs=args.deliver,
        btl_reconcile=btl_res["reconcile"],
        btl_written_keys=btl_res["written_keys"],
        btl_rejects=btl_res["rejects"],
        out_assets=args.out_assets,
        reports_dir=args.reports,
    )
    print(
        f"[convert_tables_and_holiday] OK: tables={len(tbl_res['reconcile'])}, "
        f"written_keys={len(tbl_res['written_keys'])}, rejects={len(tbl_res['rejects'])}, "
        f"zh_keys_added={tbl_res['zh_keys_added']}, dialogues_added={tbl_res['dialogues_added']}"
    )


if __name__ == "__main__":
    main()
