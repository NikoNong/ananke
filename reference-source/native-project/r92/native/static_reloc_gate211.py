"""P0 2.9.11 热修：静态链接下的「未重定位绝对指针」门禁。

背景：build_native92 用 zig cc 链接，zig 在 -O2 下默认开 LTO，最终命令是 `ld.lld --lto-O3 -static`（非 PIE）。
LTO 的最终代码生成按静态重定位模型做，各源文件的 -fPIC 不再保证 PC 相对：LLVM 可以把查找改写成指针表，
链接器把 R_AARCH64_ABS64 直接填成链接期常量，输出里不留任何重定位节——原来的 SHT_REL* 检查因此永远不会触发。
注入代码在运行期按「模块基址 b + 偏移」访问，链接期常量不加 b，真机（ASLR）上必错（2.9.11 atlas_card147 闪退）。

Gate A：用同一条 ld.lld 命令加 --emit-relocs 重链一次，先断言可装载节逐字节、逐地址与正式产物一致，
        再断言这些节上没有任何绝对 / GOT 类重定位（R_AARCH64_ABS*、MOVW_UABS*、*GOT*、PREL64）。
Gate B：兜底扫描注入的只读数据 / 数据节（非可执行的可装载节），8 字节对齐的值若落在注入代码 / 数据的
        链接地址范围内即判为疑似绝对指针。
"""
import os, shlex, struct, subprocess, tempfile
from pathlib import Path
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.enums import ENUM_RELOC_TYPE_AARCH64

_NAMES = {v: k for k, v in ENUM_RELOC_TYPE_AARCH64.items()}
FORBIDDEN = ('ABS64', 'ABS32', 'ABS16', 'MOVW_UABS', 'GOT', 'PREL64')


def link_command(verbose_output):
    """从 ZIG_VERBOSE_LINK=1 的输出里取出最终（LTO）链接命令。"""
    lines = [l for l in verbose_output.splitlines() if l.startswith('ld.lld ') and ' -r ' not in f' {l} ']
    if len(lines) != 1:
        raise ValueError('Gate A: cannot identify the single final ld.lld command (%d candidates); refusing to skip the gate' % len(lines))
    return shlex.split(lines[0])


def alloc_sections(elf):
    return {s.name: s for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_type'] != 'SHT_NOBITS' and s['sh_size']}


def relocations(elf):
    """返回落在可装载节上的全部重定位：(节名, 偏移, 类型名, 目标符号, addend)。"""
    symtab = elf.get_section_by_name('.symtab')
    out = []
    for sec in elf.iter_sections():
        if not isinstance(sec, RelocationSection):
            continue
        target = elf.get_section(sec['sh_info'])
        if not target['sh_flags'] & 2:
            continue
        for r in sec.iter_relocations():
            sym = symtab.get_symbol(r['r_info_sym'])
            name = sym.name or (elf.get_section(sym['st_shndx']).name if isinstance(sym['st_shndx'], int) else '')
            out.append((target.name, r['r_offset'], _NAMES.get(r['r_info_type'], str(r['r_info_type'])), name, r.entry.get('r_addend', 0)))
    return out


def forbidden(relocs):
    return [r for r in relocs if any(k in r[2] for k in FORBIDDEN)]


def gate_a(zig, verbose_output, elfpath, env):
    args = link_command(verbose_output)
    if args[0] != 'ld.lld' or '-o' not in args:
        raise ValueError('Gate A: unexpected link command')
    with tempfile.TemporaryDirectory(prefix='reloc_gate211_') as tmp:
        audit = Path(tmp) / 'emit-relocs.elf'
        args[args.index('-o') + 1] = str(audit)
        subprocess.run([str(zig), 'ld.lld', '--emit-relocs', *args[1:]], env=env, check=True)
        with open(elfpath, 'rb') as a, open(audit, 'rb') as b:
            shipped, audited = ELFFile(a), ELFFile(b)
            sa, sb = alloc_sections(shipped), alloc_sections(audited)
            if set(sa) != set(sb):
                raise ValueError('Gate A: --emit-relocs relink has different loadable sections')
            for name, s in sa.items():
                t = sb[name]
                if s['sh_addr'] != t['sh_addr'] or s.data() != t.data():
                    raise ValueError('Gate A: --emit-relocs relink differs from the shipped link in ' + name)
            relocs = relocations(audited)
    bad = forbidden(relocs)
    if bad:
        raise ValueError('Gate A: absolute/GOT relocations would bake link-time addresses into the native image '
                         '(no module base at runtime): %r' % [(s, hex(o), t, sym, a) for s, o, t, sym, a in bad[:20]])
    kinds = {}
    for r in relocs:
        kinds[r[2]] = kinds.get(r[2], 0) + 1
    return dict(passed=True, relocations=len(relocs), forbidden=0, kinds=kinds)


def gate_b(elfpath, ranges):
    """ranges: [(lo, hi)) 注入代码 / 数据的链接地址范围。"""
    hits = []
    scanned = 0
    with open(elfpath, 'rb') as f:
        elf = ELFFile(f)
        for name, s in alloc_sections(elf).items():
            if s['sh_flags'] & 4:  # 可执行节不在此扫描（AArch64 不放文字池）
                continue
            data, base = s.data(), s['sh_addr']
            start = (-base) % 8
            for off in range(start, len(data) - 7, 8):
                value, = struct.unpack_from('<Q', data, off)
                scanned += 1
                if any(lo <= value < hi for lo, hi in ranges):
                    hits.append((name, hex(base + off), hex(value)))
    if hits:
        raise ValueError('Gate B: injected data holds values inside the injected link-time address ranges '
                         '(probable unrelocated pointers): %r' % hits[:20])
    return dict(passed=True, wordsScanned=scanned, hits=0, ranges=[(hex(lo), hex(hi)) for lo, hi in ranges])
