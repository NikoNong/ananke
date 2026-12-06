"""Check the final speed text storage after link-time optimization.

Intermediate object checks are insufficient: LTO can lower the same source
into a different lookup table. The embedded module has no runtime relocator.
"""
LABELS=('1×','2×','3×','4×','5×','6×','8×','10×')  # r95
def validate(elf):
    symbol=next(s for s in elf.get_section_by_name('.symtab').iter_symbols()if s.name=='labels52')
    section=elf.get_section(symbol['st_shndx'])
    offset=symbol['st_value']-section['sh_addr']
    actual=section.data()[offset:offset+symbol['st_size']]
    wanted=b''.join(s.encode('utf8').ljust(8,b'\0')for s in LABELS)
    assert actual==wanted, 'Speed text must be inline UTF-8, not link-time pointers requiring load-base fixups'
    assert section['sh_flags']&2 and not(section['sh_flags']&1)
    return dict(passed=True,labels=len(LABELS),finalLinkedStorageChecked=True,inlineUTF8=True,absolutePointersRejected=True)
