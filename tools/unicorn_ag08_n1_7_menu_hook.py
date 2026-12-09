#!/usr/bin/env python3
"""AG08 N1.7: Assemble so_patch/n11_menu_hook_proposal.S, measure exact cave byte size & instruction listing,
and run every entry/exit path of both hooks in Unicorn in-memory ONLY (zero modification to disk .so!).
"""
from __future__ import annotations

import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM
from unicorn import UC_HOOK_CODE, UC_PROT_ALL
from unicorn.arm64_const import (
    UC_ARM64_REG_D8,
    UC_ARM64_REG_LR,
    UC_ARM64_REG_PC,
    UC_ARM64_REG_S0,
    UC_ARM64_REG_S1,
    UC_ARM64_REG_S2,
    UC_ARM64_REG_S3,
    UC_ARM64_REG_SP,
    UC_ARM64_REG_W0,
    UC_ARM64_REG_W1,
    UC_ARM64_REG_W2,
    UC_ARM64_REG_W3,
    UC_ARM64_REG_W4,
    UC_ARM64_REG_W5,
    UC_ARM64_REG_X0,
    UC_ARM64_REG_X1,
    UC_ARM64_REG_X19,
    UC_ARM64_REG_X2,
    UC_ARM64_REG_X20,
    UC_ARM64_REG_X21,
    UC_ARM64_REG_X3,
    UC_ARM64_REG_X8,
)

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "so_patch"))

from patch_common import STOCK_SO_MD5, STOCK_SO_PATH, encode_b, encode_bl, md5_bytes
from unicorn_ew6_helper import create_arm64_uc, disasm_n02, map_elf_into_uc, parse_elf_image

CAVE_BASE = 0x01E61000
RW_STATE_BASE = 0x01E6F000

SYMBOLS = {
    "fn_CSceneMgr_GetTopScene": 0x001EBD14,
    "sym_vtable_CSceneMain": 0x008C2CC8,
    "str_lg_panel": 0x016EDBA2,
    "str_lc_cover_panel": 0x07F71C3A,
    "fn_CControl_GetChildByName": 0x002E51C4,
    "plt_glClearColor": 0x00160400,
    "plt_glClear": 0x00156960,
    "rw_state_01e6f000": RW_STATE_BASE,
    "str_BattleMode": 0x017A1B24,
    "str_BattleIdent": 0x017A1AC6,
    "fn_CGameApp_GetIntVar": 0x001DDC9C,
    "fn_Jni_getStaticMethodInfo": 0x00300A00,
    "fn_Jni_CallStaticVoid": 0x002CA93C,
    "plt_dlsym": 0x00164000,
    "plt_dlopen": 0x001629B0,
    "str_libGLESv2": 0x00047E6B,
    "orig_applyblend_01e9c6b8": 0x01E9C6B8,
}


def assemble_proposal() -> tuple[bytes, dict[str, int], str]:
    asm_path = ROOT / "so_patch/n11_menu_hook_proposal.S"
    with tempfile.TemporaryDirectory() as td:
        obj = Path(td) / "n11.o"
        elf = Path(td) / "n11.elf"
        raw = Path(td) / "n11.bin"
        subprocess.run(["aarch64-linux-gnu-as", "-o", str(obj), str(asm_path)], check=True)
        ld_cmd = [
            "aarch64-linux-gnu-ld",
            "-Ttext",
            f"0x{CAVE_BASE:x}",
            "--oformat=elf64-littleaarch64",
            "-e",
            "cave_hook1_beginframe",
        ]
        for k, v in SYMBOLS.items():
            ld_cmd.append(f"--defsym={k}=0x{v:x}")
        ld_cmd.extend(["-o", str(elf), str(obj)])
        subprocess.run(ld_cmd, check=True)
        nm_out = subprocess.check_output(["aarch64-linux-gnu-nm", str(elf)], text=True)
        sym_addrs: dict[str, int] = {}
        for ln in nm_out.splitlines():
            parts = ln.strip().split()
            if len(parts) == 3:
                sym_addrs[parts[2]] = int(parts[0], 16)
        objdump_txt = subprocess.check_output(["aarch64-linux-gnu-objdump", "-d", str(elf)], text=True)
        subprocess.run(["aarch64-linux-gnu-objcopy", "-O", "binary", "-j", ".text", str(elf), str(raw)], check=True)
        cave_bytes = raw.read_bytes()
    return cave_bytes, sym_addrs, objdump_txt


def main() -> None:
    stock_raw = STOCK_SO_PATH.read_bytes()
    assert md5_bytes(stock_raw) == STOCK_SO_MD5
    stock_img = parse_elf_image("libeuropean-war-6w.so", stock_raw, 0x10000000)

    cave_bytes, sym_addrs, objdump_txt = assemble_proposal()
    hook1_target = sym_addrs["cave_hook1_beginframe"]
    hook2_target = sym_addrs["cave_hook2_applyblend"]
    code_end = sym_addrs["cave_rodata_start"]

    hook1_after = encode_bl(0x001DD3EC, hook1_target)
    hook2_after = encode_b(0x0016E2E4, hook2_target)

    # Verify cave & state slots in untouched stock .so are zero-filled
    cave_foff = stock_img.vaddr_to_file_off(CAVE_BASE)
    rw_foff = stock_img.vaddr_to_file_off(RW_STATE_BASE)
    assert cave_foff is not None and rw_foff is not None
    assert all(b == 0 for b in stock_raw[cave_foff : cave_foff + len(cave_bytes)])
    assert all(b == 0 for b in stock_raw[rw_foff : rw_foff + 0x100])

    # Build IN-MEMORY ONLY buffer for Unicorn verification (disk .so is NEVER modified!)
    mem_so = bytearray(stock_raw)
    foff_h1 = stock_img.vaddr_to_file_off(0x001DD3EC)
    foff_h2 = stock_img.vaddr_to_file_off(0x0016E2E4)
    assert foff_h1 is not None and foff_h2 is not None
    mem_so[foff_h1 : foff_h1 + 4] = hook1_after
    mem_so[foff_h2 : foff_h2 + 4] = hook2_after
    mem_so[cave_foff : cave_foff + len(cave_bytes)] = cave_bytes

    mem_img = parse_elf_image("libeuropean-war-6w.so", bytes(mem_so), 0x10000000)
    mu = create_arm64_uc()
    STUB_PAGE = 0x50000000
    mu.mem_map(STUB_PAGE, 0x20000, UC_PROT_ALL)
    stub_alloc = [STUB_PAGE]
    stub_syms: dict[int, str] = {}
    map_elf_into_uc(mu, mem_img, stub_alloc, stub_syms)

    STACK_BASE = 0x70000000
    HEAP_BASE = 0x60000000
    mu.mem_map(STACK_BASE, 0x20000, UC_PROT_ALL)
    mu.mem_map(HEAP_BASE, 0x40000, UC_PROT_ALL)

    b = mem_img.base
    events: list[tuple] = []
    child_vis: dict[str, int] = {}
    int_vars: dict[str, int] = {"BattleMode": 2, "BattleIdent": 104}
    dlsym_succeeds = True

    FAKE_BEGINFRAME = HEAP_BASE + 0x100
    FAKE_SEP_FN = HEAP_BASE + 0x110
    FAKE_DEL_LOCAL = HEAP_BASE + 0x120
    FAKE_JNI_ENV = HEAP_BASE + 0x200
    FAKE_JNI_VTBL = HEAP_BASE + 0x300
    mu.mem_write(FAKE_BEGINFRAME, struct.pack("<I", 0xD65F03C0))
    mu.mem_write(FAKE_SEP_FN, struct.pack("<I", 0xD65F03C0))
    mu.mem_write(FAKE_DEL_LOCAL, struct.pack("<I", 0xD65F03C0))
    mu.mem_write(FAKE_JNI_ENV, struct.pack("<Q", FAKE_JNI_VTBL))
    mu.mem_write(FAKE_JNI_VTBL + 0xB8, struct.pack("<Q", FAKE_DEL_LOCAL))

    def read_cstr(addr: int) -> str:
        raw = mu.mem_read(addr, 64)
        e = raw.find(b"\x00")
        return raw[: (e if e >= 0 else 64)].decode("utf-8", errors="replace")

    def on_stub(uc, address, size, user_data):
        lr = uc.reg_read(UC_ARM64_REG_LR)
        if address == FAKE_BEGINFRAME:
            events.append(("BeginFrame", uc.reg_read(UC_ARM64_REG_X0)))
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == b + 0x002E51C4:  # CControl::GetChildByName
            cname = read_cstr(uc.reg_read(UC_ARM64_REG_X1))
            if cname in child_vis:
                ctrl_p = HEAP_BASE + (0x5000 if cname == "lg_panel" else 0x5400)
                uc.mem_write(ctrl_p + 0x154, bytes([child_vis[cname]]))
                uc.reg_write(UC_ARM64_REG_X0, ctrl_p)
            else:
                uc.reg_write(UC_ARM64_REG_X0, 0)
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == b + 0x00160400:  # glClearColor
            rgba = tuple(
                round(struct.unpack("<f", struct.pack("<I", uc.reg_read(r) & 0xFFFFFFFF))[0], 3)
                for r in (UC_ARM64_REG_S0, UC_ARM64_REG_S1, UC_ARM64_REG_S2, UC_ARM64_REG_S3)
            )
            events.append(("glClearColor", rgba))
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == b + 0x00156960:  # glClear
            events.append(("glClear", hex(uc.reg_read(UC_ARM64_REG_W0))))
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == b + 0x001DDC9C:  # CGameApp::GetIntVar
            vname = read_cstr(uc.reg_read(UC_ARM64_REG_X1))
            uc.reg_write(UC_ARM64_REG_W0, int_vars.get(vname, 0) & 0xFFFFFFFF)
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == b + 0x00300A00:  # JniHelper::getStaticMethodInfo
            out_jmi = uc.reg_read(UC_ARM64_REG_X0)
            cls_s = read_cstr(uc.reg_read(UC_ARM64_REG_X1))
            mtd_s = read_cstr(uc.reg_read(UC_ARM64_REG_X2))
            sig_s = read_cstr(uc.reg_read(UC_ARM64_REG_X3))
            uc.mem_write(out_jmi, struct.pack("<QQQ", FAKE_JNI_ENV, 0xCAFE0001, 0xCAFE0002))
            events.append(("getStaticMethodInfo", cls_s, mtd_s, sig_s))
            uc.reg_write(UC_ARM64_REG_W0, 1)
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == b + 0x002CA93C:  # CallStaticVoidMethod
            events.append(
                (
                    "CallStaticVoidMethod",
                    uc.reg_read(UC_ARM64_REG_W3),
                    uc.reg_read(UC_ARM64_REG_W4),
                    uc.reg_read(UC_ARM64_REG_W5),
                )
            )
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == FAKE_DEL_LOCAL:
            events.append(("DeleteLocalRef", hex(uc.reg_read(UC_ARM64_REG_X1))))
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == b + 0x00164000:  # dlsym
            sym = read_cstr(uc.reg_read(UC_ARM64_REG_X1))
            events.append(("dlsym", uc.reg_read(UC_ARM64_REG_X0), sym))
            uc.reg_write(UC_ARM64_REG_X0, FAKE_SEP_FN if dlsym_succeeds else 0)
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == b + 0x001629B0:  # dlopen
            lib = read_cstr(uc.reg_read(UC_ARM64_REG_X0))
            events.append(("dlopen", lib, uc.reg_read(UC_ARM64_REG_W1)))
            uc.reg_write(UC_ARM64_REG_X0, 0xDEAD1234 if dlsym_succeeds else 0)
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == FAKE_SEP_FN:
            events.append(
                (
                    "glBlendFuncSeparate",
                    hex(uc.reg_read(UC_ARM64_REG_W0)),
                    hex(uc.reg_read(UC_ARM64_REG_W1)),
                    hex(uc.reg_read(UC_ARM64_REG_W2)),
                    hex(uc.reg_read(UC_ARM64_REG_W3)),
                )
            )
            uc.reg_write(UC_ARM64_REG_PC, lr)
        elif address == b + 0x0015AE20:  # glBlendFunc@PLT
            events.append(("glBlendFunc", hex(uc.reg_read(UC_ARM64_REG_W0)), hex(uc.reg_read(UC_ARM64_REG_W1))))
            uc.reg_write(UC_ARM64_REG_PC, lr)

    for ha in (
        FAKE_BEGINFRAME,
        b + 0x002E51C4,
        b + 0x00160400,
        b + 0x00156960,
        b + 0x001DDC9C,
        b + 0x00300A00,
        b + 0x002CA93C,
        FAKE_DEL_LOCAL,
        b + 0x00164000,
        b + 0x001629B0,
        FAKE_SEP_FN,
        b + 0x0015AE20,
    ):
        mu.hook_add(UC_HOOK_CODE, on_stub, begin=ha, end=ha)

    # Construct CGameApp -> CSceneManager -> Linked node -> CSceneMain in Unicorn RAM
    app_ptr = HEAP_BASE + 0x1000
    sm_ptr = HEAP_BASE + 0x2000
    node_ptr = HEAP_BASE + 0x3000
    scene_ptr = HEAP_BASE + 0x4000
    form_ptr = HEAP_BASE + 0x4800

    mu.mem_write(app_ptr + 0x180, struct.pack("<Q", sm_ptr))
    mu.mem_write(sm_ptr + 0x28, struct.pack("<Q", node_ptr))
    mu.mem_write(sm_ptr + 0x38, struct.pack("<Q", 1))       # count = 1 (executed by REAL 0x001ebd14!)
    mu.mem_write(sm_ptr + 0x78, struct.pack("<Q", 0))       # no transition overlay
    mu.mem_write(node_ptr + 0x10, struct.pack("<Q", scene_ptr))
    mu.mem_write(scene_ptr + 0x60, struct.pack("<Q", form_ptr))

    def run_hook1(vptr: int) -> tuple[list[tuple], bool]:
        events.clear()
        mu.mem_write(scene_ptr + 0x00, struct.pack("<Q", vptr))
        sp0 = STACK_BASE + 0x18000
        mu.reg_write(UC_ARM64_REG_SP, sp0)
        mu.reg_write(UC_ARM64_REG_X0, b + 0x00905FC0)
        mu.reg_write(UC_ARM64_REG_X8, FAKE_BEGINFRAME)
        mu.reg_write(UC_ARM64_REG_X19, app_ptr)
        mu.reg_write(UC_ARM64_REG_X20, 0x1122334455667788)
        mu.reg_write(UC_ARM64_REG_X21, 0x8877665544332211)
        mu.reg_write(UC_ARM64_REG_D8, 0xABCDEF0123456789)
        mu.emu_start(b + 0x001DD3EC, b + 0x001DD3F0)
        regs_ok = (
            mu.reg_read(UC_ARM64_REG_SP) == sp0
            and mu.reg_read(UC_ARM64_REG_X19) == app_ptr
            and mu.reg_read(UC_ARM64_REG_X20) == 0x1122334455667788
            and mu.reg_read(UC_ARM64_REG_X21) == 0x8877665544332211
            and mu.reg_read(UC_ARM64_REG_D8) == 0xABCDEF0123456789
        )
        return list(events), regs_ok

    def run_hook2(blend_mode: int) -> tuple[list[tuple], bool]:
        events.clear()
        ret_sentinel = HEAP_BASE + 0x140
        mu.mem_write(ret_sentinel, struct.pack("<I", 0xD65F03C0))
        sp0 = STACK_BASE + 0x18000
        mu.reg_write(UC_ARM64_REG_SP, sp0)
        mu.reg_write(UC_ARM64_REG_LR, ret_sentinel)
        mu.reg_write(UC_ARM64_REG_X0, b + 0x00905FC0)
        mu.reg_write(UC_ARM64_REG_W1, blend_mode)
        mu.reg_write(UC_ARM64_REG_X19, 0xCAFEBABE11112222)
        mu.reg_write(UC_ARM64_REG_X20, 0x3333444455556666)
        mu.emu_start(b + 0x0016E2E4, ret_sentinel)
        regs_ok = (
            mu.reg_read(UC_ARM64_REG_SP) == sp0
            and mu.reg_read(UC_ARM64_REG_X19) == 0xCAFEBABE11112222
            and mu.reg_read(UC_ARM64_REG_X20) == 0x3333444455556666
        )
        return list(events), regs_ok

    log = [
        "=== AG08 N1.7 (N11.4 REWORK): UNICORN IN-MEMORY HOOK ENTRY/EXIT VERIFICATION LOG ===",
        f"Disk Baseline .so MD5 (UNMODIFIED): {md5_bytes(STOCK_SO_PATH.read_bytes())}",
        f"Code Cave Vaddr..End              : 0x{CAVE_BASE:08x}..0x{CAVE_BASE + len(cave_bytes):08x} ({len(cave_bytes)} bytes total; machine code 0x{CAVE_BASE:08x}..0x{code_end:08x} = {code_end - CAVE_BASE} bytes, inline strings = {CAVE_BASE + len(cave_bytes) - code_end} bytes)",
        f"Hook 1 (0x001dd3ec)               : before 00013fd6 (blr x8) -> after {hook1_after.hex()} (bl #0x{hook1_target:x})",
        f"Hook 2 (0x0016e2e4)               : before f5b87414 (b #0x1e9c6b8) -> after {hook2_after.hex()} (b #0x{hook2_target:x})",
        "",
    ]

    # Path A1: Non-main-menu scene (e.g., SceneGallery vptr != 0x008c2cc8)
    ev, ok = run_hook1(b + 0x008C3000)
    assert ok and ev[0][0] == "BeginFrame" and ("glClearColor", (0.0, 0.0, 0.0, 0.0)) not in ev
    log.append(f"[Path A1] Hook1 Non-Menu Scene (SceneGallery) : regs_restored={ok} | events={ev} | 判定=通过")

    # Path B1: Hook2 while off-menu (mode 2) -> runs stock 0x01e9c6b8 -> glBlendFunc(0x302, 0x303)
    ev, ok = run_hook2(2)
    assert ok and ev == [("glBlendFunc", "0x302", "0x303")]
    log.append(f"[Path B1] Hook2 Off-Menu Mode 2               : regs_restored={ok} | events={ev} | 判定=通过")

    # Path A2: Enter pure CSceneMain (vptr == b + 0x008c2cc8, lg_panel=0, lc_cover_panel=0)
    child_vis = {"lg_panel": 0, "lc_cover_panel": 0}
    ev, ok = run_hook1(b + 0x008C2CC8)
    assert ok and ("glClearColor", (0.0, 0.0, 0.0, 0.0)) in ev and ("CallStaticVoidMethod", 1, 2, 104) in ev
    log.append(f"[Path A2] Hook1 Enter Pure Main Menu          : regs_restored={ok} | events={ev} | 判定=通过")

    # Path A3: Steady-state Main Menu frame -> 0 JNI calls!
    ev, ok = run_hook1(b + 0x008C2CC8)
    assert ok and ("glClearColor", (0.0, 0.0, 0.0, 0.0)) in ev and not any(x[0] == "CallStaticVoidMethod" for x in ev)
    log.append(f"[Path A3] Hook1 Steady-State Main Menu (0 JNI): regs_restored={ok} | events={ev} | 判定=通过")

    # Path B2: Hook2 on Main Menu, mode 2 (Call site #3) -> dlsym + glBlendFuncSeparate(0x302, 0x303, 0x1, 0x303)
    ev, ok = run_hook2(2)
    assert ok and ("glBlendFuncSeparate", "0x302", "0x303", "0x1", "0x303") in ev
    log.append(f"[Path B2] Hook2 Main Menu Mode 2 (UI Alpha)   : regs_restored={ok} | events={ev} | 判定=通过")

    # Path B3: Hook2 on Main Menu, mode 1 (Call site #2 anim_mainui glow) -> cached pfn, 0 dlsym, glBlendFuncSeparate(0x302, 0x1, 0x0, 0x1)
    ev, ok = run_hook2(1)
    assert ok and ev == [("glBlendFuncSeparate", "0x302", "0x1", "0x0", "0x1")]
    log.append(f"[Path B3] Hook2 Main Menu Mode 1 (Glow Add)   : regs_restored={ok} | events={ev} | 判定=通过")

    # Path B4: Hook2 on Main Menu, mode 5 -> stock 0x01e9c6b8 -> glBlendFunc(0x1, 0x303)
    ev, ok = run_hook2(5)
    assert ok and ev == [("glBlendFunc", "0x1", "0x303")]
    log.append(f"[Path B4] Hook2 Main Menu Mode 5 (Stock Path) : regs_restored={ok} | events={ev} | 判定=通过")

    # Path A4: lg_panel becomes visible ([ctrl+0x154] == 1) on form_main -> transitions is_main_menu 1 -> 0 & fires JNI(0, 2, 104)
    child_vis["lg_panel"] = 1
    ev, ok = run_hook1(b + 0x008C2CC8)
    assert ok and ("CallStaticVoidMethod", 0, 2, 104) in ev and ("glClearColor", (0.0, 0.0, 0.0, 0.0)) not in ev
    log.append(f"[Path A4] Hook1 lg_panel Visible -> Exit Menu : regs_restored={ok} | events={ev} | 判定=通过")

    # Path B5: dlsym + dlopen failure fallback (reset init_state=0, is_main_menu=1, dlsym_succeeds=False)
    dlsym_succeeds = False
    mu.mem_write(b + RW_STATE_BASE, struct.pack("<iiQ", 0, 1, 0))
    ev, ok = run_hook2(2)
    assert ok and ("glBlendFunc", "0x302", "0x303") in ev
    log.append(f"[Path B5] Hook2 dlsym+dlopen NULL Fallback    : regs_restored={ok} | events={ev} | 判定=通过")

    # Re-verify disk .so untouched
    assert md5_bytes(STOCK_SO_PATH.read_bytes()) == STOCK_SO_MD5
    log.append("")
    log.append(f"Post-Run Disk Baseline .so MD5 Check: {md5_bytes(STOCK_SO_PATH.read_bytes())} (UNMODIFIED)")
    log.append("OVERALL_N1_7_UNICORN_VERDICT: 通过")

    off_dir = ROOT / "reports/offline"
    ev_dir = ROOT / "reports/ag08_evidence"
    off_dir.mkdir(parents=True, exist_ok=True)
    ev_dir.mkdir(parents=True, exist_ok=True)
    (off_dir / "AG08_N1_7_unicorn_menu_hook.log").write_text("\n".join(log) + "\n", encoding="utf-8")

    # Also dump exact N0.2 instruction listing of the assembled cave
    cs = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
    cave_listing = [
        f"=== ASSEMBLED CAVE LISTING AT vaddr 0x{CAVE_BASE:08x} (file_off 0x{cave_foff:08x}, total={len(cave_bytes)} bytes) ===",
        f"Hook 1 vaddr=0x{hook1_target:08x}, Hook 2 vaddr=0x{hook2_target:08x}, Rodata strings start=0x{code_end:08x}",
        "",
    ]
    for off in range(0, code_end - CAVE_BASE, 4):
        va = CAVE_BASE + off
        fo = cave_foff + off
        b4 = cave_bytes[off : off + 4]
        ins = list(cs.disasm(b4, va))
        txt = f"{ins[0].mnemonic} {ins[0].op_str}".strip() if ins else f".word 0x{struct.unpack('<I', b4)[0]:08x}"
        cave_listing.append(f"vaddr 0x{va:08x} | file_off 0x{fo:08x} | raw_le {b4.hex()} | {txt}")
    cave_listing.append("")
    cave_listing.append(f"--- Inline C-Strings (vaddr 0x{code_end:08x}..0x{CAVE_BASE + len(cave_bytes):08x}, {CAVE_BASE + len(cave_bytes) - code_end} bytes) ---")
    for off in range(code_end - CAVE_BASE, len(cave_bytes), 4):
        va = CAVE_BASE + off
        fo = cave_foff + off
        b4 = cave_bytes[off : off + 4]
        cave_listing.append(f"vaddr 0x{va:08x} | file_off 0x{fo:08x} | raw_le {b4.hex()} | ascii={b4!r}")
    (ev_dir / "N1_7_assembled_cave_listing.txt").write_text("\n".join(cave_listing) + "\n", encoding="utf-8")

    print("\n".join(log))


if __name__ == "__main__":
    main()
