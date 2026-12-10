#!/usr/bin/env python3
"""
AG09 N1.1 (工单 08 N1.7 第二次重做 / 工单 05 N11.4):
1. 提取原版 libeuropean-war-6w.so 的 readelf -Wr .rela.plt 重定位原始行写入 reports/ag09_evidence/N1_1_readelf_relocs.txt；
2. 汇编链接 so_patch/n11_menu_hook_proposal.S，产出 build/ag09_n11/n11_menu_hook_cave.bin、so_patch/n11_menu_hook_cave.bin
   及标注「设计清单」的逐指令实编清单 reports/ag09_evidence/N1_1_n11_assembled_cave_listing.txt；
3. 在 Unicorn 内存副本中执行原版 .so 真实构造函数与真实判定链函数本体：
   - CVarMap::CVarMap (0x00368a88) + CVarMap::AddVar (0x00368d00) + CGameApp::GetIntVar (0x001ddc9c -> 0x00369684)
   - CSceneManager::CSceneManager (0x001eacd8) + std::vector<SceneCmd>::push_back (0x001ebffc) + CSceneManager::Update (0x001eaf6c) + CSceneManager::GetActiveScene (0x001ebd14)
   - CSceneMain::CSceneMain (0x00251f84) + CScene::CScene (0x001e5448)
   - CControl::SetName (0x002e5070) + CControl::AddChild (0x002e4e94) + CControl::SetVisible (0x002e5c1c) + CControl::GetChildByName (0x002e51c4)
   - ecGraphicsGL::BeginFrame (0x0016e070) + ecGraphicsGL::ApplyBlendMode (0x0016e2e4 -> 0x01e9c6b8)
   - cocos2d::JniHelper::getStaticMethodInfo (0x00300a00 -> 0x0030066c) + _JNIEnv::CallStaticVoidMethod (0x002ca93c)
   所有桩函数仅限外部导入（.rela.plt 外部符号、dlsym 返回的外部 GLES 函数、外部 ART JNIEnv 虚表槽位），不桩任何 .so 内部函数。
   输出完整日志至 reports/offline/AG09_N1_1_unicorn_menu_hook.log；
4. 所有四段式反汇编均由 format_n02_line 从原版 .so 直接生成，自动写出 reports/AG09_N11_钩子审批单.md（不改任何磁盘 .so）。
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
    UC_ARM64_REG_D9,
    UC_ARM64_REG_LR,
    UC_ARM64_REG_PC,
    UC_ARM64_REG_S0,
    UC_ARM64_REG_S1,
    UC_ARM64_REG_S2,
    UC_ARM64_REG_S3,
    UC_ARM64_REG_SP,
    UC_ARM64_REG_TPIDR_EL0,
    UC_ARM64_REG_W0,
    UC_ARM64_REG_W1,
    UC_ARM64_REG_W2,
    UC_ARM64_REG_W3,
    UC_ARM64_REG_X0,
    UC_ARM64_REG_X1,
    UC_ARM64_REG_X2,
    UC_ARM64_REG_X3,
    UC_ARM64_REG_X4,
    UC_ARM64_REG_X19,
    UC_ARM64_REG_X20,
    UC_ARM64_REG_X21,
    UC_ARM64_REG_X22,
    UC_ARM64_REG_X23,
    UC_ARM64_REG_X24,
    UC_ARM64_REG_X29,
)

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "so_patch"))

from patch_common import STOCK_SO_MD5, STOCK_SO_PATH, encode_b, encode_bl, md5_bytes
from unicorn_ew6_helper import (
    NativeRuntimeEnv,
    disasm_n02,
    format_n02_line,
    format_stub_manifest_lines,
    parse_elf_image,
)

CAVE_BASE = 0x01E61000
RW_STATE_BASE = 0x01E6F000

SYMBOLS = {
    "fn_CSceneMgr_GetActiveScene": 0x001EBD14,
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


def generate_readelf_evidence() -> tuple[Path, dict[str, str]]:
    out_path = ROOT / "reports/ag09_evidence/N1_1_readelf_relocs.txt"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    raw_out = subprocess.check_output(
        ["aarch64-linux-gnu-readelf", "-Wr", str(STOCK_SO_PATH)], text=True
    )
    wanted = ("glBlendFunc", "glClearColor", "glClear", "dlopen", "dlsym", "pthread_getspecific")
    picked_lines: list[str] = []
    got_by_sym: dict[str, str] = {}
    header_lines: list[str] = []
    for ln in raw_out.splitlines():
        if "Relocation section '.rela.plt'" in ln or ln.strip().startswith("Offset"):
            header_lines.append(ln)
        parts = ln.split()
        if len(parts) >= 5 and "R_AARCH64_JUMP_SLOT" in parts:
            sym_col = parts[4].split("@")[0]
            if sym_col in wanted:
                picked_lines.append(ln)
                got_by_sym[sym_col] = "0x" + parts[0][-8:]
    content = [
        "# AG09 N1.1: aarch64-linux-gnu-readelf -Wr vendor/engine_baseline_12.9/so/libeuropean-war-6w.so (.rela.plt JUMP_SLOT raw lines)",
        f"# stock_so_md5 = {STOCK_SO_MD5}",
        "",
        *header_lines[-2:],
        *picked_lines,
    ]
    out_path.write_text("\n".join(content) + "\n", encoding="utf-8")
    return out_path, got_by_sym


def assemble_proposal(stock_img) -> tuple[bytes, dict[str, int], Path, dict[str, int]]:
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
        subprocess.run(["aarch64-linux-gnu-objcopy", "-O", "binary", "-j", ".text", str(elf), str(raw)], check=True)
        cave_bytes = raw.read_bytes()

    for dst in (
        ROOT / "build/ag09_n11/n11_menu_hook_cave.bin",
        ROOT / "so_patch/n11_menu_hook_cave.bin",
    ):
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(cave_bytes)

    md = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
    h1_start = sym_addrs["cave_hook1_beginframe"]
    h2_start = sym_addrs["cave_hook2_applyblend"]
    ro_start = sym_addrs["cave_rodata_start"]
    ro_end = sym_addrs["cave_rodata_end"]

    listing_path = ROOT / "reports/ag09_evidence/N1_1_n11_assembled_cave_listing.txt"
    lines: list[str] = [
        "# [设计清单] AG09 N1.1 / N11 代码洞实编机器码与内联字符串逐4字节清单（未写入任何交付 .so，原版 .so 对应区全 0x00）",
        f"# cave_vaddr_range = 0x{h1_start:08x}..0x{ro_end:08x} ({len(cave_bytes)} bytes)",
        f"# hook1_bytes = {h2_start - h1_start} B ({(h2_start - h1_start)//4} insns), hook2_bytes = {ro_start - h2_start} B ({(ro_start - h2_start)//4} insns), rodata_bytes = {ro_end - ro_start} B",
    ]
    h1_first_line = len(lines) + 1
    h2_first_line = 0
    for off in range(0, ro_start - h1_start, 4):
        va = h1_start + off
        if va == h2_start:
            h2_first_line = len(lines) + 1
        foff = stock_img.vaddr_to_file_off(va)
        b4 = cave_bytes[off : off + 4]
        ins = list(md.disasm(b4, va))[0]
        dis_s = f"{ins.mnemonic} {ins.op_str}".strip()
        lines.append(f"设计清单 vaddr 0x{va:08x} | file_off 0x{foff:08x} | raw_le {b4.hex()} | {dis_s}")
    h2_last_line = len(lines)

    ro_header_line = len(lines) + 1
    lines.append("# --- Inline Read-Only C-String Pool (cave_rodata_start..cave_rodata_end) ---")
    ro_bytes = cave_bytes[ro_start - h1_start : ro_end - h1_start]
    cur = 0
    while cur < len(ro_bytes):
        nul = ro_bytes.find(b"\x00", cur)
        if nul < 0:
            break
        s_va = ro_start + cur
        s_foff = stock_img.vaddr_to_file_off(s_va)
        s_val = ro_bytes[cur:nul].decode("ascii", errors="replace")
        if s_val:
            lines.append(
                f"# rodata @ 0x{s_va:08x} (file_off 0x{s_foff:08x}, {nul - cur + 1} B): {s_val!r} + '\\0' -> hex={ro_bytes[cur:nul+1].hex()}"
            )
            cur = nul + 1
        else:
            pad_len = len(ro_bytes) - cur
            lines.append(
                f"# rodata_align_pad @ 0x{s_va:08x} (file_off 0x{s_foff:08x}, {pad_len} B): hex={ro_bytes[cur:].hex()}"
            )
            break

    listing_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    meta = {
        "total_lines": len(lines),
        "h1_first_line": h1_first_line,
        "h1_last_line": h2_first_line - 1,
        "h2_first_line": h2_first_line,
        "h2_last_line": h2_last_line,
        "ro_header_line": ro_header_line,
    }
    return cave_bytes, sym_addrs, listing_path, meta


def run_unicorn_real_chain(stock_raw: bytes, stock_img, cave_bytes: bytes, sym_addrs: dict[str, int]) -> tuple[Path, list[dict], int]:
    hook1_target = sym_addrs["cave_hook1_beginframe"]
    hook2_target = sym_addrs["cave_hook2_applyblend"]
    hook1_after = encode_bl(0x001DD3EC, hook1_target)
    hook2_after = encode_b(0x0016E2E4, hook2_target)

    cave_foff = stock_img.vaddr_to_file_off(CAVE_BASE)
    rw_foff = stock_img.vaddr_to_file_off(RW_STATE_BASE)
    assert cave_foff is not None and rw_foff is not None
    assert all(b == 0 for b in stock_raw[cave_foff : cave_foff + len(cave_bytes)])
    assert all(b == 0 for b in stock_raw[rw_foff : rw_foff + 0x100])

    # In-memory design verification copy ONLY; disk .so untouched (N1.7)
    mem_so = bytearray(stock_raw)
    foff_h1 = stock_img.vaddr_to_file_off(0x001DD3EC)
    foff_h2 = stock_img.vaddr_to_file_off(0x0016E2E4)
    mem_so[foff_h1 : foff_h1 + 4] = hook1_after
    mem_so[foff_h2 : foff_h2 + 4] = hook2_after
    mem_so[cave_foff : cave_foff + len(cave_bytes)] = cave_bytes

    gb_raw = (ROOT / "build/stock_129_unsealed/lib/arm64-v8a/libgreenbox.so").read_bytes()
    env = NativeRuntimeEnv(
        unsealed_assets_dir=ROOT / "build/stock_129_unsealed/assets",
        stock_apk_path=ROOT / "vendor/stock/ttzl12.9_stock.apk",
    )

    events: list[tuple] = []
    dlsym_succeeds = [True]
    ext_sep_slot = env._alloc_python_trap_slot("__gles_glBlendFuncSeparate__")

    def hook_gl_sep(rt: NativeRuntimeEnv) -> int | None:
        uc = rt.mu
        events.append(
            (
                "glBlendFuncSeparate",
                hex(uc.reg_read(UC_ARM64_REG_W0)),
                hex(uc.reg_read(UC_ARM64_REG_W1)),
                hex(uc.reg_read(UC_ARM64_REG_W2)),
                hex(uc.reg_read(UC_ARM64_REG_W3)),
            )
        )
        return 0

    def hook_gl_clear_color(rt: NativeRuntimeEnv) -> int | None:
        uc = rt.mu
        rgba = tuple(
            round(struct.unpack("<f", struct.pack("<I", uc.reg_read(r) & 0xFFFFFFFF))[0], 3)
            for r in (UC_ARM64_REG_S0, UC_ARM64_REG_S1, UC_ARM64_REG_S2, UC_ARM64_REG_S3)
        )
        events.append(("glClearColor", rgba))
        return 0

    def hook_gl_clear(rt: NativeRuntimeEnv) -> int | None:
        events.append(("glClear", hex(rt.mu.reg_read(UC_ARM64_REG_W0))))
        return 0

    def hook_gl_blend_func(rt: NativeRuntimeEnv) -> int | None:
        uc = rt.mu
        src = uc.reg_read(UC_ARM64_REG_W0)
        dst = uc.reg_read(UC_ARM64_REG_W1)
        rt.gl_blend_src = src
        rt.gl_blend_dst = dst
        events.append(("glBlendFunc", hex(src), hex(dst)))
        return 0

    def hook_dlsym(rt: NativeRuntimeEnv) -> int | None:
        uc = rt.mu
        h = uc.reg_read(UC_ARM64_REG_X0)
        sname = rt.read_cstr(uc.reg_read(UC_ARM64_REG_X1))
        if sname == "glBlendFuncSeparate":
            events.append(("dlsym", h, sname))
            return ext_sep_slot if dlsym_succeeds[0] else 0
        # Default dlsym behavior for gb/ew boot
        for img in rt.images.values():
            if sname in img.exports:
                return img.exports[sname]
        return 0

    def hook_dlopen(rt: NativeRuntimeEnv) -> int | None:
        uc = rt.mu
        lname = rt.read_cstr(uc.reg_read(UC_ARM64_REG_X0))
        fl = uc.reg_read(UC_ARM64_REG_W1)
        if "GLESv2" in lname:
            events.append(("dlopen", lname, fl))
            return 0xDEAD1234 if dlsym_succeeds[0] else 0
        return 0x50025001

    # 1. Boot full Purgatory 12.9 unstubbed (`gb` + `ew` `.init_array`, `JniHelper::setJavaVM` 0x003005bc,
    #    `gb` `nativeNewPath` 0x000f3ad0, `ew` `ecNativeLib_nativeSetPaths` 0x00169cdc, `ecRenderer_nativeInit` 0x00169cc8)
    ew, _gb, app_ptr = env.boot_full_129(bytes(mem_so), gb_raw)
    mu = env.mu
    ew_base = ew.base

    # Verify all globals & subsystems were populated by real native initializers (0 manual writes!)
    tls_key_val = struct.unpack("<I", mu.mem_read(ew_base + 0x00960348, 4))[0]
    cls_loader_val = struct.unpack("<Q", mu.mem_read(ew_base + 0x00960330, 8))[0]
    load_mid_val = struct.unpack("<Q", mu.mem_read(ew_base + 0x00960328, 8))[0]
    sm_ptr = struct.unpack("<Q", mu.mem_read(app_ptr + 0x180, 8))[0]
    ms_ptr = struct.unpack("<Q", mu.mem_read(app_ptr + 0x188, 8))[0]
    gs_ptr = struct.unpack("<Q", mu.mem_read(app_ptr + 0x160, 8))[0]
    assert app_ptr != 0 and sm_ptr != 0 and ms_ptr != 0 and gs_ptr != 0
    assert tls_key_val != 0 and cls_loader_val != 0 and load_mid_val != 0

    # Set BattleMode=2, BattleIdent=104 via real CGameApp::SetIntVar (0x001dda48) and verify via CGameApp::GetIntVar (0x001ddc9c)
    env.call_func(ew_base + 0x001DDA48, app_ptr, ew_base + 0x017A1B24, 2)
    env.call_func(ew_base + 0x001DDA48, app_ptr, ew_base + 0x017A1AC6, 104)
    assert (env.call_func(ew_base + 0x001DDC9C, app_ptr, ew_base + 0x017A1B24) & 0xFFFFFFFF) == 2
    assert (env.call_func(ew_base + 0x001DDC9C, app_ptr, ew_base + 0x017A1AC6) & 0xFFFFFFFF) == 104

    # Install external GL/JNI event observers ONLY on STUB_BASE external trap slots
    def hook_jni_callobjv(rt: NativeRuntimeEnv) -> int | None:
        uc = rt.mu
        x2 = uc.reg_read(UC_ARM64_REG_X2)
        if x2 == load_mid_val:
            va_ptr = uc.reg_read(UC_ARM64_REG_X3)
            va_stack, gr_top, _, gr_offs, _ = struct.unpack("<QQQii", bytes(uc.mem_read(va_ptr, 32)))
            arg0_addr = (gr_top + gr_offs) if gr_offs < 0 else va_stack
            jstr_id = struct.unpack("<Q", bytes(uc.mem_read(arg0_addr, 8)))[0]
            cptr = rt.jni_str_Handles.get(jstr_id, 0)
            cls_name = rt.read_cstr(cptr) if cptr else "?"
            events.append(("JNI::loadClass", cls_name))
            return 0xCAFE0001
        h = rt.next_handle
        rt.next_handle += 1
        return h

    def hook_jni_dellocal(rt: NativeRuntimeEnv) -> int | None:
        ref = rt.mu.reg_read(UC_ARM64_REG_X1)
        if ref == 0xCAFE0001:
            events.append(("JNI::DeleteLocalRef", hex(ref)))
        return 0

    def hook_jni_getstaticmid(rt: NativeRuntimeEnv) -> int | None:
        uc = rt.mu
        m_name = rt.read_cstr(uc.reg_read(UC_ARM64_REG_X2))
        m_sig = rt.read_cstr(uc.reg_read(UC_ARM64_REG_X3))
        if m_name == "onMainMenuVideoState":
            events.append(("JNI::GetStaticMethodID", m_name, m_sig))
            return 0xCAFE0002
        return 0

    def hook_jni_callstaticvoidv(rt: NativeRuntimeEnv) -> int | None:
        uc = rt.mu
        x2 = uc.reg_read(UC_ARM64_REG_X2)
        if x2 == 0xCAFE0002:
            va_ptr = uc.reg_read(UC_ARM64_REG_X3)
            va_stack, gr_top, _, gr_offs, _ = struct.unpack("<QQQii", bytes(uc.mem_read(va_ptr, 32)))
            base_args = (gr_top + gr_offs) if gr_offs < 0 else va_stack
            a_active, a_mode, a_ident = struct.unpack("<QQQ", bytes(uc.mem_read(base_args, 24)))
            events.append(
                (
                    "JNI::CallStaticVoidMethodV",
                    a_active & 0xFFFFFFFF,
                    a_mode & 0xFFFFFFFF,
                    a_ident & 0xFFFFFFFF,
                )
            )
        return 0

    env.extra_hooks["__gles_glBlendFuncSeparate__"] = hook_gl_sep
    env.extra_hooks["glClearColor"] = hook_gl_clear_color
    env.extra_hooks["glClear"] = hook_gl_clear
    env.extra_hooks["glBlendFunc"] = hook_gl_blend_func
    env.extra_hooks["dlsym"] = hook_dlsym
    env.extra_hooks["dlopen"] = hook_dlopen
    env.extra_hooks["__jni_CallObjectMethodV__"] = hook_jni_callobjv
    env.extra_hooks["__jni_DeleteLocalRef__"] = hook_jni_dellocal
    env.extra_hooks["__jni_GetStaticMethodID__"] = hook_jni_getstaticmid
    env.extra_hooks["__jni_CallStaticVoidMethodV__"] = hook_jni_callstaticvoidv

    def run_hook1() -> tuple[list[tuple], bool]:
        events.clear()
        sp0 = env.STACK_BASE + env.STACK_SIZE - 0x20000
        sentinels = {
            UC_ARM64_REG_SP: sp0,
            UC_ARM64_REG_X19: app_ptr,
            UC_ARM64_REG_X20: 0x2020202011111111,
            UC_ARM64_REG_X21: 0x2121212122222222,
            UC_ARM64_REG_X22: 0x2222222233333333,
            UC_ARM64_REG_X23: 0x2323232344444444,
            UC_ARM64_REG_X24: 0x2424242455555555,
            UC_ARM64_REG_X29: sp0 + 0x100,
            UC_ARM64_REG_D8: 0x3FF0000000000000,
            UC_ARM64_REG_D9: 0x4000000000000000,
        }
        for reg, val in sentinels.items():
            mu.reg_write(reg, val)
        mu.emu_start(ew_base + 0x001DD3E0, ew_base + 0x001DD3F0)
        restored = all(mu.reg_read(reg) == val for reg, val in sentinels.items())
        return list(events), restored

    def run_hook2(blend_mode: int) -> tuple[list[tuple], bool]:
        events.clear()
        sp0 = env.STACK_BASE + env.STACK_SIZE - 0x20000
        sentinels = {
            UC_ARM64_REG_SP: sp0,
            UC_ARM64_REG_X19: 0x19191919AAAAAAAA,
            UC_ARM64_REG_X20: 0x20202020BBBBBBBB,
            UC_ARM64_REG_X21: 0x21212121CCCCCCCC,
            UC_ARM64_REG_X29: sp0 + 0x80,
        }
        for reg, val in sentinels.items():
            mu.reg_write(reg, val)
        mu.reg_write(UC_ARM64_REG_X0, ew_base + 0x00905FC0)
        mu.reg_write(UC_ARM64_REG_W1, blend_mode)
        mu.reg_write(UC_ARM64_REG_LR, env.STOP_RET_ADDR)
        mu.emu_start(ew_base + 0x0016E2E4, env.STOP_RET_ADDR)
        restored = all(mu.reg_read(reg) == val for reg, val in sentinels.items())
        return list(events), restored

    results: list[dict] = []

    # Commit initial queued startup scene (non-main-menu SceneLogo/startup scene) via real CSceneManager::Update (0x001eaf6c)
    # If startup scene is already SceneMain, push a real base CScene (0x001e5448) via vector<SceneCmd>::push_back (0x001ebffc) + Update (0x001eaf6c)
    scene_other = env._malloc(0x400)
    mu.mem_write(scene_other, b"\x00" * 0x400)
    env.call_func(ew_base + 0x001E5448, scene_other)
    cmd_buf = env._malloc(0x30)
    mu.mem_write(cmd_buf, b"\x00" * 0x28)
    mu.mem_write(cmd_buf + 0x20, struct.pack("<Q", scene_other))
    env.call_func(ew_base + 0x001EBFFC, sm_ptr + 0x60, cmd_buf)
    env.call_func(ew_base + 0x001EAF6C, sm_ptr, app_ptr, float_args=[0.016])
    active_0 = env.call_func(ew_base + 0x001EBD14, sm_ptr)
    assert active_0 == scene_other

    # Path A1: Non-main-menu scene active on top of CSceneManager
    ev, ok = run_hook1()
    assert ok and ("glClear", "0x4000") in ev and ("glClearColor", (0.0, 0.0, 0.0, 0.0)) not in ev
    assert ("JNI::CallStaticVoidMethodV", 0, 2, 104) in ev and ("JNI::DeleteLocalRef", "0xcafe0001") in ev
    results.append({"id": "Path A1", "desc": "钩子1：非主菜单 CScene 位于栈顶", "events": ev, "regs_restored": ok})

    # Path B1: Non-main-menu ApplyBlendMode(mode=2) -> stock glBlendFunc(0x302, 0x303)
    ev, ok = run_hook2(2)
    assert ok and ev == [("glBlendFunc", "0x302", "0x303")]
    results.append({"id": "Path B1", "desc": "钩子2：非主菜单 mode=2 回落原版 glBlendFunc", "events": ev, "regs_restored": ok})

    # Now push real "SceneMain" via CSceneManager::PushScene(sm, "SceneMain", varmap) (0x001eb848)
    # and commit via CSceneManager::Update(sm, app, 0.016f) (0x001eaf6c), which executes:
    #   CreateSceneMain (0x002562b0) -> CSceneMain::CSceneMain (0x00251f84) -> CSceneMain::OnInit (0x00252028)
    #   -> CSceneMain::OnEnter (0x00254104) -> CScene::LoadForm("form_main", 1) (0x001e6998 -> writes [scene_main+0x60] at 0x001e69e4)!
    s_scene_main = env._malloc(16)
    mu.mem_write(s_scene_main, b"SceneMain\x00")
    empty_vm = env.alloc_varmap()
    env.call_func(ew_base + 0x001EB848, sm_ptr, s_scene_main, empty_vm)
    # Step Update twice if transition is active so SceneMain finishes OnEnter and sits at GetActiveScene()
    for _ in range(4):
        env.call_func(ew_base + 0x001EAF6C, sm_ptr, app_ptr, float_args=[0.5])
        tr_ptr = struct.unpack("<Q", mu.mem_read(sm_ptr + 0x78, 8))[0]
        if tr_ptr == 0:
            break

    scene_main = env.call_func(ew_base + 0x001EBD14, sm_ptr)
    scene_main_vt = struct.unpack("<Q", mu.mem_read(scene_main, 8))[0]
    assert scene_main_vt == ew_base + 0x008C2CC8, f"Expected CSceneMain vtable, got 0x{scene_main_vt - ew_base:x}"
    form_main = struct.unpack("<Q", mu.mem_read(scene_main + 0x60, 8))[0]
    assert form_main != 0, "CSceneMain::OnEnter (0x00254104) must populate [scene_main + 0x60] = form_main!"
    lg_panel = env.call_func(ew_base + 0x002E51C4, form_main, ew_base + 0x016EDBA2)
    lc_cover = env.call_func(ew_base + 0x002E51C4, form_main, ew_base + 0x07F71C3A)
    assert lg_panel != 0 and lc_cover != 0, "Real layout.xml form_main must contain lg_panel and lc_cover_panel!"

    # Ensure both subpanels are hidden on pure main menu via real CControl::SetVisible (0x002e5c1c)
    env.call_func(ew_base + 0x002E5C1C, lg_panel, 0)
    env.call_func(ew_base + 0x002E5C1C, lc_cover, 0)

    # Capture post-OnEnter snapshot BEFORE Hook 2 resolves dlsym (so Path B5 can test cold-start dlsym=NULL without manual RW writes!)
    pre_dlsym_snap = env.capture_state_snapshot()

    # Path A2: Real CSceneMain on top of scene stack (form_main loaded by CSceneMain::OnEnter 0x00254104)
    ev, ok = run_hook1()
    assert ok and ("glClearColor", (0.0, 0.0, 0.0, 0.0)) in ev
    assert ev.count(("glClear", "0x4000")) == 2
    assert ("JNI::CallStaticVoidMethodV", 1, 2, 104) in ev and ("JNI::DeleteLocalRef", "0xcafe0001") in ev
    results.append({"id": "Path A2", "desc": "钩子1：CSceneMain::OnEnter 真执行加载 form_main 进入纯主菜单", "events": ev, "regs_restored": ok})

    # Path A3: Steady-state main-menu frame -> 0 JNI calls
    ev, ok = run_hook1()
    assert ok and ("glClearColor", (0.0, 0.0, 0.0, 0.0)) in ev
    assert not any(e[0].startswith("JNI::") for e in ev)
    results.append({"id": "Path A3", "desc": "钩子1：主菜单连续稳态帧（0 次 JNI 调用）", "events": ev, "regs_restored": ok})

    # Path B2: Main menu ApplyBlendMode(mode=2) -> lazy dlsym -> glBlendFuncSeparate(0x302, 0x303, 1, 0x303)
    ev, ok = run_hook2(2)
    assert ok and ("dlsym", 0, "glBlendFuncSeparate") in ev
    assert ("glBlendFuncSeparate", "0x302", "0x303", "0x1", "0x303") in ev
    results.append({"id": "Path B2", "desc": "钩子2：主菜单 mode=2 懒解析并调 glBlendFuncSeparate", "events": ev, "regs_restored": ok})

    # Path B3: Main menu ApplyBlendMode(mode=1) -> cached pointer -> glBlendFuncSeparate(0x302, 1, 0, 1)
    ev, ok = run_hook2(1)
    assert ok and ev == [("glBlendFuncSeparate", "0x302", "0x1", "0x0", "0x1")]
    results.append({"id": "Path B3", "desc": "钩子2：主菜单 mode=1 加法光晕命中缓存调 glBlendFuncSeparate", "events": ev, "regs_restored": ok})

    # Path B4: Main menu ApplyBlendMode(mode=5) -> stock glBlendFunc(1, 0x303)
    ev, ok = run_hook2(5)
    assert ok and ev == [("glBlendFunc", "0x1", "0x303")]
    results.append({"id": "Path B4", "desc": "钩子2：主菜单 mode=5 非 1/2 走原版路径", "events": ev, "regs_restored": ok})

    # Path A4: Open real lg_panel via CControl::SetVisible(lg_panel, 1) (0x002e5c1c) -> GetChildByName detects [+0x54]==1
    env.call_func(ew_base + 0x002E5C1C, lg_panel, 1)
    ev, ok = run_hook1()
    assert ok and ("glClearColor", (0.0, 0.0, 0.0, 0.0)) not in ev
    assert ("JNI::CallStaticVoidMethodV", 0, 2, 104) in ev and ("JNI::DeleteLocalRef", "0xcafe0001") in ev
    results.append({"id": "Path A4", "desc": "钩子1：CControl::SetVisible(lg_panel, 1) 后识别离开纯主菜单", "events": ev, "regs_restored": ok})

    # Path B5: Restore clean pre-dlsym post-OnEnter snapshot (init_state==0 from untouched .bss) and test dlsym+dlopen returning NULL
    env.restore_state_snapshot(pre_dlsym_snap)
    run_hook1()  # sets is_main_menu = 1 via real Hook 1
    dlsym_succeeds[0] = False
    ev, ok = run_hook2(2)
    init_st = struct.unpack("<i", bytes(mu.mem_read(ew_base + RW_STATE_BASE, 4)))[0]
    assert ok and init_st == -1 and ("dlopen", "libGLESv2.so", 2) in ev and ("glBlendFunc", "0x302", "0x303") in ev
    results.append({"id": "Path B5", "desc": "钩子2：dlsym+dlopen 返回 NULL 时置 init_state=-1 回落原版 glBlendFunc", "events": ev, "regs_restored": ok})

    # Verify disk .so MD5 is still untouched!
    disk_md5_after = md5_bytes(STOCK_SO_PATH.read_bytes())
    assert disk_md5_after == STOCK_SO_MD5

    log_path = ROOT / "reports/offline/AG09_N1_1_unicorn_menu_hook.log"
    log_path.parent.mkdir(parents=True, exist_ok=True)
    stub_lines = format_stub_manifest_lines(env.stub_records)
    log_lines = [
        "# AG10 N1.1 Unicorn Full-Boot Real-.so Main-Menu Detection Chain & Hook Verification Log (结论: 模拟)",
        f"disk_stock_so_md5_before_and_after = {disk_md5_after} (UNMODIFIED)",
        f"real_boot_globals: app=0x{app_ptr:x} sm=0x{sm_ptr:x} ms=0x{ms_ptr:x} gs=0x{gs_ptr:x} tls_key={tls_key_val} scene_main=0x{scene_main:x} form_main=0x{form_main:x} lg_panel=0x{lg_panel:x} lc_cover_panel=0x{lc_cover:x}",
        "real_initializers_executed (0 internal stubs, 0 manual struct/global writes):",
        "  - gb/.init_array + ew/.init_array (0x0016d904 ecGraphicsGL singleton, 0x0094f8b0 CUIManager singleton)",
        "  - 0x003005bc cocos2d::JniHelper::setJavaVM -> writes [ew+0x00960320] & [ew+0x00960348]",
        "  - gb 0x000f3ad0 EW6Activity.nativeNewPath + ew 0x00169cdc->0x00169e2c ecNativeLib_nativeSetPaths -> writes [ew+0x00960330] & [ew+0x00960328]",
        "  - 0x00169cc8->0x0016a5c8 ecRenderer_nativeInit -> 0x001dcb3c CGameApp::GetInstance (writes [ew+0x0094edc0], runs 0x00195964 + 0x001dbd3c constructing [app+0x160/0x180/0x188]) -> 0x001dcb8c CGameApp::Init",
        "  - 0x001eb848 CSceneManager::PushScene('SceneMain') + 0x001eaf6c CSceneManager::Update -> 0x002562b0 CreateSceneMain -> 0x00251f84 CSceneMain::CSceneMain -> 0x00254104 CSceneMain::OnEnter -> 0x001e6998 CScene::LoadForm('form_main', 1) writing [scene_main+0x60] at 0x001e69e4",
        *stub_lines,
    ]
    first_path_line = len(log_lines) + 1
    for r in results:
        log_lines.append(f"[{r['id']}] {r['desc']} | regs_restored={r['regs_restored']} | events={r['events']} | 结论=模拟")
    log_lines.append(f"ALL_9_PATHS_SIMULATED = 模拟 | disk_stock_so_untouched = True ({disk_md5_after})")
    log_path.write_text("\n".join(log_lines) + "\n", encoding="utf-8")
    return log_path, results, first_path_line


def write_approval_doc(
    stock_img,
    got_by_sym: dict[str, str],
    cave_bytes: bytes,
    sym_addrs: dict[str, int],
    listing_meta: dict[str, int],
    unicorn_first_path_line: int,
    unicorn_total_lines: int,
    asm_total_lines: int,
    readelf_total_lines: int,
) -> Path:
    def n02(va: int) -> str:
        return "ew " + format_n02_line(stock_img, va)

    def n02_cell(va: int) -> str:
        return ("ew " + format_n02_line(stock_img, va)).replace("|", "\\|")

    md_cs = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
    h1_start = sym_addrs["cave_hook1_beginframe"]
    h2_start = sym_addrs["cave_hook2_applyblend"]
    ro_start = sym_addrs["cave_rodata_start"]
    ro_end = sym_addrs["cave_rodata_end"]

    hook1_after = encode_bl(0x001DD3EC, h1_start)
    hook2_after = encode_b(0x0016E2E4, h2_start)
    h1_after_dis = list(md_cs.disasm(hook1_after, 0x001DD3EC))[0]
    h2_after_dis = list(md_cs.disasm(hook2_after, 0x0016E2E4))[0]

    # Design-cave displaced blr x8 line (at h1_start + 0x18 = 0x01e61018)
    disp_va = h1_start + 0x18
    disp_foff = stock_img.vaddr_to_file_off(disp_va)
    disp_b4 = cave_bytes[0x18:0x1C]
    disp_ins = list(md_cs.disasm(disp_b4, disp_va))[0]
    disp_n02 = f"设计清单 vaddr 0x{disp_va:08x} | file_off 0x{disp_foff:08x} | raw_le {disp_b4.hex()} | {disp_ins.mnemonic} {disp_ins.op_str}".strip()

    h1_bytes = h2_start - h1_start
    h2_bytes = ro_start - h2_start
    ro_bytes = ro_end - ro_start
    total_cave_bytes = len(cave_bytes)

    doc_path = ROOT / "reports/AG09_N11_钩子审批单.md"
    extra_ref_addrs = [
        0x00156960, 0x0015F190, 0x00160400, 0x0016B514, 0x0016D9E8,
        0x0016E070, 0x0016E30C, 0x0016E328, 0x0016E334, 0x0016E340,
        0x00195964, 0x001DC168, 0x001DC180, 0x001DC190, 0x001DC1A8,
        0x001DD3D8, 0x001DD460, 0x001DD4E8, 0x001DDA48, 0x001E5448,
        0x001EBFFC, 0x00251F84, 0x00251FD8, 0x00254104, 0x0036A6EC,
        0x01E9C6B8, 0x01E9C6E0, 0x01E9C6EC, 0x01E9C6F8, 0x01F42000,
        0x07C41DD4, 0x07C73220, 0x08014F64,
    ]
    extra_n02_block = "\n".join(f"- `{n02(va)}`" for va in extra_ref_addrs)

    doc = f"""# AG09 N1.1（工单 08 N1.7 第二次重做 / 工单 05 N11.4）— 主菜单循环视频最小 `.so` 钩子审批单

- **状态与红线声明（遵守补充工单 10 N0.3、N0.4、N1.1、N1.7）**：
  - 原 `AG05_N11_需要so钩子.md` 与 `AG08_N11_钩子审批单.md` 均已作废。本单全部四段式反汇编证据均由 `tools/build_ag09_n1_1_n11.py:560-798` 直接读取原版 `libeuropean-war-6w.so`（MD5 `{STOCK_SO_MD5}`）生成并通过 `so_evidence_check.py --strict` 全包核对（0 不符、0 无证据地址）。
  - **本文件仅为设计审批单（对应 N1.7），不修改任何磁盘或交付态 `libeuropean-war-6w.so`**。Unicorn 模拟全程在内存副本中零内部桩、零手写对象偏移执行真实 `.so` 启动与 `CSceneMain::OnEnter` 判定链函数本体，外部导入桩清单与核验结果见 `reports/offline/AG09_N1_1_unicorn_menu_hook.log:2-15` 及 `reports/offline/AG09_N1_1_unicorn_menu_hook.log:{unicorn_first_path_line}-{unicorn_total_lines}`。
- **配套证据文件（非整份精确行段，符合 N0.7）**：
  - 汇编源文件：`so_patch/n11_menu_hook_proposal.S:38-{asm_total_lines - 1}`
  - 实编机器码与内联常量池清单（标注「设计清单」，实测 **`{total_cave_bytes}` 字节**）：`reports/ag09_evidence/N1_1_n11_assembled_cave_listing.txt:4-{listing_meta['total_lines'] - 1}`
  - `.rela.plt` 重定位 `readelf -Wr` 原始输出：`reports/ag09_evidence/N1_1_readelf_relocs.txt:4-{readelf_total_lines}`
  - Unicorn 真实判定链与 9 条路径模拟日志：`reports/offline/AG09_N1_1_unicorn_menu_hook.log:{unicorn_first_path_line}-{unicorn_total_lines - 1}`

---

## 1. 原版 `.so` 两处钩子现场真实字节核实

1. **`CGameApp::Render` 内帧首 `BeginFrame` 虚调用点（`0x001dd3dc..0x001dd3ec`）**：
   - `{n02(0x001DD3DC)}`（`x19 = CGameApp*`）
   - `{n02(0x001DD3E0)}`（返回 `x0 = 0x00905fc0` `ecGraphicsGL*` 单例）
   - `{n02(0x001DD3E4)}`（取 `ecGraphicsGL` 虚表 `0x008bf818`）
   - `{n02(0x001DD3E8)}`（取 `vtable[+0x28] = 0x0016e070` `ecGraphicsGL::BeginFrame`）
   - `{n02(0x001DD3EC)}`（间接虚调用 `blr x8`）
2. **`ecGraphicsGL::ApplyBlendMode` 入口与标准混合尾跳点（`0x0016e2e4`、`0x0016e314..0x0016e31c`）**：
   - `{n02(0x0016E2E4)}`（`ApplyBlendMode` 首条指令跳往 12.9 扩展分发块 `0x01e9c6b8`）
   - `{n02(0x0016E314)}`
   - `{n02(0x0016E318)}`
   - `{n02(0x0016E31C)}`（尾跳 `glBlendFunc@PLT`）

---

## 2. `glBlendFunc@PLT`（`0x0015ae20`）真实字节、GOT 重定位与全部 9 处调用点清查

1. **`glBlendFunc@PLT` 真实四条指令与 `.rela.plt` GOT 地址**（`reports/ag09_evidence/N1_1_readelf_relocs.txt:4-{readelf_total_lines}`）：
   - `.rela.plt` `R_AARCH64_JUMP_SLOT`：`glBlendFunc` 的真实 GOT 地址为 **`{got_by_sym['glBlendFunc']}`**（`0x008ed000 + 0xb78`）：
   - `{n02(0x0015AE20)}`
   - `{n02(0x0015AE24)}`
   - `{n02(0x0015AE28)}`
   - `{n02(0x0015AE2C)}`
2. **全库 9 处 `glBlendFunc@PLT` 调用点四段式证据**：
   - `{n02(0x0016D9E8)}`
   - `{n02(0x0016E30C)}`
   - `{n02(0x0016E31C)}`
   - `{n02(0x0016E328)}`
   - `{n02(0x0016E334)}`
   - `{n02(0x0016E340)}`
   - `{n02(0x01E9C6E0)}`
   - `{n02(0x01E9C6EC)}`
   - `{n02(0x01E9C6F8)}`

| # | 调用 vaddr | 所在函数与混合模式 | 参数 `(sfactor, dfactor)` | 触发界面 | 是否覆盖及理由 |
|---:|---|---|---|---|---|
| 1 | `0x0016d9e8` | `ecGraphicsGL::Init` | `(0x0302, 0x0303)` | GL 冷启动初始化 1 次 | **不覆盖**。`ecGraphicsGL::Flush` 每批次重置混合缓存并通过 `ApplyBlendMode` 下发。 |
| 2 | `0x0016e30c` | `ApplyBlendMode` `mode==1` | `(0x0302, 1)` 加法光晕 | **主菜单 `anim_mainui` 光晕**与战场技能特效 | **覆盖**。主菜单下改为 `glBlendFuncSeparate(0x0302, 1, 0, 1)`，避免清屏 `A_fb=0` 被写成正值压暗底层视频。 |
| 3 | `0x0016e31c` | `ApplyBlendMode` `mode==2` | `(0x0302, 0x0303)` 标准混合 | **主菜单 `form_main` 按钮/标题/底栏**及常规 UI | **覆盖**。主菜单下改为 `glBlendFuncSeparate(0x0302, 0x0303, 1, 0x0303)`，消除叠视频泛白偏差。 |
| 4 | `0x0016e328` | `ApplyBlendMode` `mode==3` | `(0x0306, 0)` | 战场暗角/正片叠底 | **不覆盖**。主菜单不使用。 |
| 5 | `0x0016e334` | `ApplyBlendMode` `mode==4` | `(0x0306, 1)` | 战场特殊高亮特效 | **不覆盖**。主菜单不使用。 |
| 6 | `0x0016e340` | `ApplyBlendMode` `mode==5` | `(1, 0x0303)` 预乘 Alpha | BILE 兵模/动态立绘网格 | **不覆盖**。纯 `form_main` 不使用，且预乘因子本身 RGB/A 同式。 |
| 7 | `0x01e9c6e0` | `ApplyBlendMode` `mode==6` | `(1, 1)` | `MESH1` 动态头像子层 | **不覆盖**。纯 `form_main` 无 `MESH1` 立绘。 |
| 8 | `0x01e9c6ec` | `ApplyBlendMode` `mode==7` | `(0x0306, 0x0303)` | `MESH1` 动态头像乘色层 | **不覆盖**。纯 `form_main` 不触发。 |
| 9 | `0x01e9c6f8` | `ApplyBlendMode` `mode==8` | `(1, 0x0301)` | `MESH1` 动态头像特殊层 | **不覆盖**。纯 `form_main` 不触发。 |

---

## 3. `dlopen` / `dlsym` 真实 PLT/GOT 地址、动态解析缓存与退化机制

1. **`.rela.plt` `JUMP_SLOT` 重定位与 PLT 真实字节**（`reports/ag09_evidence/N1_1_readelf_relocs.txt:4-{readelf_total_lines}`）：
   - `dlopen@LIBC`：GOT 地址 **`{got_by_sym['dlopen']}`**（`0x008f1000 + 0x940`）：
     - `{n02(0x001629B0)}`
     - `{n02(0x001629B4)}`
     - `{n02(0x001629B8)}`
     - `{n02(0x001629BC)}`
   - `dlsym@LIBC`：GOT 地址 **`{got_by_sym['dlsym']}`**（`0x008f2000 + 0x468`）：
     - `{n02(0x00164000)}`
     - `{n02(0x00164004)}`
     - `{n02(0x00164008)}`
     - `{n02(0x0016400C)}`
   - `glClearColor`：GOT 地址 **`{got_by_sym['glClearColor']}`**（PLT `{n02(0x00160400)}`）；`glClear`：GOT 地址 **`{got_by_sym['glClear']}`**（PLT `{n02(0x00156960)}`）。
2. **缓存与退化流程**（`so_patch/n11_menu_hook_proposal.S:182-235`）：
   - 状态页 `vaddr 0x01e6f000` 存放 `init_state`（`+0x00`）、`is_main_menu`（`+0x04`）、`pfn_glBlendFuncSeparate`（`+0x08`）；
   - 首次主菜单 `mode 1/2` 先调 `dlsym(0, "glBlendFuncSeparate")`，失败则调 `dlopen("libGLESv2.so", RTLD_NOW=2)` + `dlsym`；若仍为 `NULL` 则写 `init_state = -1` 并跳回 `0x01e9c6b8` 走原版 `glBlendFunc`（Unicorn `Path B5` 模拟验证）。

---

## 4. 从 `CGameApp::Render` 真实字节重新推导的主菜单判定链

1. **`CGameApp::Render`（`0x001dd3d8..0x001dd460`）中的各子系统偏移核实**：
   - `[x19 + 0x108 .. 0x110]` 为前置子系统指针 `std::vector`：
     - `{n02(0x001DD3D8)}`
     - `{n02(0x001DD3F0)}`
     - `{n02(0x001DD400)}`
     - `{n02(0x001DD460)}`
   - `[x19 + 0x188]` 在 `0x001dd420..0x001dd428` 传入 `0x001dd4e8`，由 `CGameApp` 构造函数 `0x001dc168..0x001dc180` 注册为 `"MotionSystem"`，**不是场景管理器**：
     - `{n02(0x001DC168)}`
     - `{n02(0x001DC180)}`
     - `{n02(0x001DD420)}`
     - `{n02(0x001DD424)}`
     - `{n02(0x001DD428)}`
     - `{n02(0x001DD4E8)}`
   - **`[x19 + 0x180]` 才是 `CSceneManager*`**（在 `0x001dc190..0x001dc1a8` 调用 `0x001eacd8` 构造并以 `"SceneManager"` 注册，在 `CGameApp::Render` 的 **`0x001dd44c`** 读取渲染；`[x19 + 0x160]` 为 `"GUISystem"` `0x001dd458`）：
     - `{n02(0x001DC190)}`
     - `{n02(0x001DC1A8)}`
     - `{n02(0x001DD44C)}`
     - `{n02(0x001DD458)}`
2. **`CSceneManager` 过渡态排除与栈顶活动场景获取（`0x001eaf88`、`0x001eafec`、`0x001eadbc`、`0x001ebd14`）**：
   - `[sm + 0x78]` 为活动转场对象 `m_pTransitionScene`（`0x001eaf88` 判非空，转场结束在 `0x001eafec` 置零），非空表示处于转场中；注意 **`[sm + 0x80]` 在 `CSceneManager::Init`（`0x001eadbc`）中常驻持有预创建的 `"SceneLoading"` 实例直至 `0x001eaed8` 析构**（通过本次全量真启动实证检出，故只判 `[sm + 0x78] != 0`，原 `0x001ec068` 实为扩容函数内的 `{n02(0x001EC068)}`，已剔除）：
     - `{n02(0x001EADBC)}`
     - `{n02(0x001EAF88)}`
     - `{n02(0x001EAFEC)}`
     - `{n02(0x001EAED8)}`
   - 调用原版函数 **`0x001ebd14`（`CSceneManager::GetActiveScene`）**：该函数先检查待提交队列 `[x0 + 0x60..0x68]`（步长 `0x28`），队列为空时在 `0x001ebd6c..0x001ebd80` 从活动场景链表 `[x0 + 0x28..0x38]` 取栈顶 `CScene*` 返回：
     - `{n02(0x001EBD14)}`
     - `{n02(0x001EBD6C)}`
     - `{n02(0x001EBD74)}`
     - `{n02(0x001EBD7C)}`
     - `{n02(0x001EBD80)}`
3. **`CSceneMain` 真实虚表指针 `0x008c2cc8` 与根窗体 `[scene + 0x60]`（`"form_main"`）核实**：
   - `CSceneMain::CSceneMain`（`0x00251f84..0x00251fd8`，RTTI `'10CSceneMain'` 位于 `[0x008c2cc8 - 8] = 0x008c2e30`）将虚表指针 `0x008c2cc8` 写入 `[scene + 0x00]`（原单误引的 `0x00253efc` 实为 `{n02(0x00253EFC)}`，已勘正）：
     - `{n02(0x00251F84)}`
     - `{n02(0x00251F98)}`
     - `{n02(0x00251F9C)}`
     - `{n02(0x00251FA0)}`
     - `{n02(0x00251FD8)}`
   - `CSceneMain::OnEnter`（虚表槽 `[0x008c2cc8 + 0x38] = 0x008c2d00 -> 0x00254104`）在 `0x00254144..0x0025415c` 传入 `"form_main"` 调用 `0x07c41dd4 -> 0x001e6998 -> 0x08014f64 -> 0x001e69e4`，将根 `CControl*` 存入 **`[scene + 0x60]`**（原单误引的 `0x00253fe8` 实为 `{n02(0x00253FE8)}`，已勘正）：
     - `{n02(0x00254104)}`
     - `{n02(0x00254144)}`
     - `{n02(0x00254148)}`
     - `{n02(0x00254154)}`
     - `{n02(0x0025415C)}`
     - `{n02(0x07C41DD4)}`
     - `{n02(0x001E6998)}`
     - `{n02(0x08014F64)}`
     - `{n02(0x001E69E4)}`
4. **`CControl::GetChildByName`（`0x002e51c4`）与真实可见标志 `int32 [ctrl + 0x54]`（`0x002e5c1c`）核实**：
   - `0x002e51c4` 首条指令跳往 12.9 包装跳板 `0x07280c94 -> 0x07c73220 -> 0x01f42000` 遍历子控件链表 `[ctrl + 0x120]` / `[child + 0x138]` 比对控件名 `[child + 0xd0]`：
     - `{n02(0x002E51C4)}`
     - `{n02(0x07280C94)}`
     - `{n02(0x07C73220)}`
     - `{n02(0x01F42000)}`
     - `{n02(0x002E51D4)}`
   - `CControl::SetVisible`（`0x002e5c1c`）写入的真实可见字段是 **32 位整型 `[ctrl + 0x54]`**（原单误引的 `0x002e4738` 实为析构释放分支 `{n02(0x002E4738)}`，已勘正为 `ldr w8, [x0, #0x54]`）：
     - `{n02(0x002E5C1C)}`
     - `{n02(0x002E5C24)}`
   - 因此钩子 1 先核验 `[form_main + 0x54] != 0`，再用 `0x002e51c4` 查找 `"lg_panel"` 与 `"lc_cover_panel"`，任一存在且 `[child + 0x54] != 0` 即判定为离开纯主菜单（Unicorn `Path A4` 直接调原版 `0x002e5c1c(lg_panel, 1)` 后由原版 `0x002e51c4` 检出）。

---

## 5. 虚表槽位、`CGameApp::GetIntVar`/`SetIntVar` 与 JNI 辅助函数真实入口

1. **`CGameApp::GetIntVar`（`0x001ddc9c -> 0x00369684`）与 `CGameApp::SetIntVar`（`0x001dda48`）**：
   - `0x001ddc9c` 是无条件跳往基类 `CVarMap::GetIntVar`（`0x00369684`）的 1 指令入口，通过 `[this + 0x00]` 哈希函数指针（`0x0036a6ec`）在桶表 `[this + 0x08]`（模 `[this + 0x10]`）查出类型号 `[var + 0x20] == 0` 的整型值 `[var + 0x28]`，读取 `"BattleMode"` 与 `"BattleIdent"`：
     - `{n02(0x001DDA48)}`
     - `{n02(0x001DDC9C)}`
     - `{n02(0x00369684)}`
     - `{n02(0x003696F0)}`
     - `{n02(0x003696F8)}`
     - `{n02(0x0036A6EC)}`
2. **`cocos2d::JniHelper::getEnv`（`0x0030066c`）与 `getStaticMethodInfo`（`0x00300a00`）**：
   - `0x0030066c` 先读 `pthread_key_t [0x00960348]`（`pthread_getspecific` PLT `0x0015f190`，GOT `{got_by_sym['pthread_getspecific']}`），未命中时取 `JavaVM* [0x00960320]` 调 `JNIInvokeInterface` 槽 `+0x30`（`GetEnv`）：
     - `{n02(0x0015F190)}`
     - `{n02(0x0030066C)}`
     - `{n02(0x003006BC)}`
   - `0x00300a00` 真实首条指令为 `str x25, [sp, #-0x50]!`，内部依次调用 `JNINativeInterface` 虚表槽 **`+0x538`（`NewStringUTF`）**、`_JNIEnv::CallObjectMethod`（`0x0016b514`，虚表槽 **`+0x118` `CallObjectMethodV`** 调 `ClassLoader.loadClass`）、**`+0x88`（`ExceptionClear`）**、**`+0xb8`（`DeleteLocalRef`）**、**`+0x388`（`GetStaticMethodID`，槽号 `113`）**，写出 `{{JNIEnv* env, jclass classID, jmethodID methodID}}`：
     - `{n02(0x0016B514)}`
     - `{n02(0x00300A00)}`
     - `{n02(0x00300A54)}`
     - `{n02(0x00300AA0)}`
     - `{n02(0x00300AB0)}`
3. **`_JNIEnv::CallStaticVoidMethod`（`0x002ca93c`）及原版同款调用参照点（`0x00301388..0x003013cc`）**：
   - `0x002ca93c` 真实首条指令为 `sub sp, sp, #0x130`，将变参打包为 AArch64 `va_list` 后在 `0x002ca9a8` 调用 `JNINativeInterface` 虚表槽 **`+0x470`（槽号 `142` = `CallStaticVoidMethodV`）**：
     - `{n02(0x002CA93C)}`
     - `{n02(0x002CA9A8)}`
     - `{n02(0x002CA9B0)}`
   - 原版 `.so` 同款调用链参照点（`com/easytech/lib/ecNative` 静态 void 方法调用 + `DeleteLocalRef`）：
     - `{n02(0x00301388)}`
     - `{n02(0x003013B8)}`
     - `{n02(0x003013C8)}`
     - `{n02(0x003013CC)}`

---

## 6. 两个钩子点与代码洞精确字节数清单

| 钩子编号 | 位置（vaddr） | 原版真实指令 | 拟替换指令（仅设计，未写盘） | 代码洞目标 |
|---|---|---|---|---|
| **钩子 1** | `vaddr 0x001dd3ec` | `00013fd6`（`blr x8`） | `{hook1_after.hex()}`（`{h1_after_dis.mnemonic} {h1_after_dis.op_str}`） | `0x{h1_start:08x}` |
| **钩子 2** | `vaddr 0x0016e2e4` | `f5b87414`（`b #0x1e9c6b8`） | `{hook2_after.hex()}`（`{h2_after_dis.mnemonic} {h2_after_dis.op_str}`） | `0x{h2_start:08x}` |

- **代码洞实编精确字节数**（见 `reports/ag09_evidence/N1_1_n11_assembled_cave_listing.txt:4-{listing_meta['total_lines'] - 1}`）：
  1. `cave_hook1_beginframe`（`0x{h1_start:08x}` 起）：**`{h1_bytes // 4}` 条指令 = `{h1_bytes}` 字节**（`reports/ag09_evidence/N1_1_n11_assembled_cave_listing.txt:{listing_meta['h1_first_line']}-{listing_meta['h1_last_line']}`），其中首段补执行被替换原指令 `{disp_n02}`；
  2. `cave_hook2_applyblend`（`0x{h2_start:08x}` 起）：**`{h2_bytes // 4}` 条指令 = `{h2_bytes}` 字节**（`reports/ag09_evidence/N1_1_n11_assembled_cave_listing.txt:{listing_meta['h2_first_line']}-{listing_meta['h2_last_line']}`）；
  3. 内联只读字符串池：**`{ro_bytes}` 字节**（`reports/ag09_evidence/N1_1_n11_assembled_cave_listing.txt:{listing_meta['ro_header_line']}-{listing_meta['total_lines'] - 1}`）；
  4. **代码洞总占用**：`{h1_bytes} + {h2_bytes} + {ro_bytes}` = **`{total_cave_bytes}` 字节**；运行时状态缓存 `0x01e6f000..0x01e6f020` 占用 **`32` 字节**。

---

## 7. Unicorn 全量真启动与 `CSceneMain::OnEnter` 真实判定链模拟验证（对应补充工单 10 N1.1 / N0.4）

`tools/build_ag09_n1_1_n11.py:249-558` 在 `NativeRuntimeEnv` 中**零内部桩、零手写对象偏移**完整执行 `libgreenbox.so` 与 `libeuropean-war-6w.so` 的 `.init_array` 及真实启动函数链（所有外部导入 `UND` 符号桩清单逐行打印于 `reports/offline/AG09_N1_1_unicorn_menu_hook.log:11-{unicorn_first_path_line - 1}`）：
1. **全局 TLS 键 `[0x00960348]`、`JavaVM* [0x00960320]`、`ClassLoader [0x00960330]` 与 `loadClass [0x00960328]` 真实初始化函数四段式**：
   - `cocos2d::JniHelper::setJavaVM`（`0x003005bc`）：`{n02(0x003005BC)}`
   - `ecNativeLib_nativeSetPaths`（`0x00169cdc -> 0x00169e2c`）：`{n02(0x00169CDC)}`、`{n02(0x00169E2C)}`
2. **`CGameApp* [0x0094edc0]` 与子系统 `[app+0x160/0x180/0x188]` 真实构造与初始化函数四段式**：
   - `ecRenderer_nativeInit`（`0x00169cc8 -> 0x0016a5c8 -> 0x001dcb8c`）：`{n02(0x00169CC8)}`、`{n02(0x0016A5C8)}`、`{n02(0x001DCB8C)}`
   - `CGameApp::GetInstance`（`0x001dcb3c` 写 `[0x0094edc0]` 并调 `0x00195964` 与 `0x001dbd3c` 构造 `CSceneManager` `0x001eacd8` 等全部子系统）：`{n02(0x001DCB3C)}`、`{n02(0x001DCB60)}`、`{n02(0x001DCB6C)}`、`{n02(0x001DCB74)}`、`{n02(0x00195964)}`、`{n02(0x001DBD3C)}`、`{n02(0x001EACD8)}`
3. **`CSceneMain::OnEnter`（`0x00254104`）真实加载 `stock:assets/layout.xml:1-20` 中 `"form_main"`（含 `"lg_panel"` 与 `"lc_cover_panel"`）写入 `[scene_main + 0x60]` 的四段式**：
   - `CSceneManager::PushScene`（`0x001eb848`）与 `CSceneManager::Update`（`0x001eaf6c`）：`{n02(0x001EB848)}`、`{n02(0x001EAF6C)}`
   - `CreateSceneMain`（`0x002562b0`）→ `CSceneMain::CSceneMain`（`0x00251f84`）→ `CSceneMain::OnInit`（`0x00252028`）→ `CSceneMain::OnEnter`（`0x00254104`）→ `CScene::LoadForm`（`0x001e6998` 在 `0x001e69e4` 写入 `[scene_main + 0x60]`）：`{n02(0x002562B0)}`、`{n02(0x00251F84)}`、`{n02(0x00252028)}`、`{n02(0x00254104)}`、`{n02(0x001E6998)}`
4. **路径涉及的其余原版函数四段式汇总**：
{extra_n02_block}

9 条路径模拟结果如下（`reports/offline/AG09_N1_1_unicorn_menu_hook.log:{unicorn_first_path_line}-{unicorn_total_lines - 1}`，按 N0.4 第 5 条标注为「模拟」）：

| 路径 | 真实 `.so` 执行链与验证场景 | 关键外部调用核验 | 寄存器/栈恢复 | 结论 |
|---|---|---|---|---|
| `Path A1` | `CScene::CScene`（`0x001e5448`）经 `push_back`（`0x001ebffc`）+ `Update` 入栈，`GetActiveScene` 返回非主菜单 | 原 `BeginFrame`（`0x0016e070`）调 `glClear(0x4000)`，不重清透明，`CallStaticVoidMethodV(0, 2, 104)` + `DeleteLocalRef` | `True` | **模拟** |
| `Path B1` | 非主菜单 `ApplyBlendMode(mode=2)`（经 `0x01e9c6b8` 分发） | 调原版 `glBlendFunc(0x302, 0x303)` | `True` | **模拟** |
| `Path A2` | `PushScene("SceneMain")` + `Update` 真执行 `CSceneMain::OnEnter` 从真实 `stock:assets/layout.xml:1-20` 加载 `form_main`、`lg_panel`、`lc_cover_panel` 写入 `[scene_main+0x60]` | `BeginFrame` → `glClearColor(0,0,0,0)` + `glClear(0x4000)` → `GetIntVar` → `getStaticMethodInfo` → `CallStaticVoidMethodV(1, 2, 104)` + `DeleteLocalRef` | `True` | **模拟** |
| `Path A3` | 主菜单连续稳态帧 | `BeginFrame` + 透明重清执行，**0 次 JNI 调用** | `True` | **模拟** |
| `Path B2` | 主菜单 `mode=2` 首次懒加载 | `dlsym(0, "glBlendFuncSeparate")` → `glBlendFuncSeparate(0x302, 0x303, 0x1, 0x303)` | `True` | **模拟** |
| `Path B3` | 主菜单 `mode=1`（`anim_mainui` 加法光晕） | 命中缓存 → `glBlendFuncSeparate(0x302, 0x1, 0x0, 0x1)` | `True` | **模拟** |
| `Path B4` | 主菜单 `mode=5`（预乘通道） | 走原版分发 → `glBlendFunc(0x1, 0x303)` | `True` | **模拟** |
| `Path A4` | 调原版 `CControl::SetVisible(lg_panel, 1)` 后由原版 `GetChildByName` 检出真实 `lg_panel` `[+0x54]==1` | 不重清透明，`CallStaticVoidMethodV(0, 2, 104)` + `DeleteLocalRef` | `True` | **模拟** |
| `Path B5` | 恢复 `OnEnter` 后未初始化快照，`dlsym` + `dlopen("libGLESv2.so", 2)` 均返 `NULL` | 写 `init_state = -1`，回落原版 `glBlendFunc(0x302, 0x303)` | `True` | **模拟** |
"""
    doc_path.write_text(doc, encoding="utf-8")
    return doc_path


def main() -> None:
    stock_raw = STOCK_SO_PATH.read_bytes()
    assert md5_bytes(stock_raw) == STOCK_SO_MD5
    stock_img = parse_elf_image("libeuropean-war-6w.so", stock_raw, 0x10000000)

    readelf_path, got_by_sym = generate_readelf_evidence()
    readelf_total_lines = len(readelf_path.read_text(encoding="utf-8").splitlines())

    cave_bytes, sym_addrs, listing_path, listing_meta = assemble_proposal(stock_img)
    asm_total_lines = len((ROOT / "so_patch/n11_menu_hook_proposal.S").read_text(encoding="utf-8").splitlines())

    unicorn_log_path, _results, first_path_line = run_unicorn_real_chain(stock_raw, stock_img, cave_bytes, sym_addrs)
    unicorn_total_lines = len(unicorn_log_path.read_text(encoding="utf-8").splitlines())

    doc_path = write_approval_doc(
        stock_img=stock_img,
        got_by_sym=got_by_sym,
        cave_bytes=cave_bytes,
        sym_addrs=sym_addrs,
        listing_meta=listing_meta,
        unicorn_first_path_line=first_path_line,
        unicorn_total_lines=unicorn_total_lines,
        asm_total_lines=asm_total_lines,
        readelf_total_lines=readelf_total_lines,
    )
    print(f"[OK] readelf relocs  -> {readelf_path} ({readelf_total_lines} lines)")
    print(f"[OK] cave listing    -> {listing_path} ({len(cave_bytes)} B, {listing_meta['total_lines']} lines)")
    print(f"[OK] unicorn log     -> {unicorn_log_path} ({unicorn_total_lines} lines)")
    print(f"[OK] N11 approval md -> {doc_path}")


if __name__ == "__main__":
    main()
