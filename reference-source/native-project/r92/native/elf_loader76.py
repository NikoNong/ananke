"""ELF64 program-header bounds required by Android's ElfReader::CheckPhdr.

This is a structural gate, not a substitute for loading/running the game.
"""
import struct


def headers(data):
    if data[:6] != b'\x7fELF\x02\x01':
        raise ValueError('Expected little-endian ELF64')
    offset = struct.unpack_from('<Q', data, 32)[0]
    size, count = struct.unpack_from('<HH', data, 54)
    if size != 56 or count == 0 or offset + size * count > len(data):
        raise ValueError('Invalid program-header table')
    return offset, [struct.unpack_from('<IIQQQQQQ', data, offset + i * size)
                    for i in range(count)]


def validate(data):
    offset, rows = headers(data)
    length = len(rows) * 56
    phdr = next((r for r in rows if r[0] == 6), None)
    loads = [r for r in rows if r[0] == 1]
    for r in loads:
        _, flags, file_offset, va, _, file_size, memory_size, align = r
        if file_size > memory_size or file_offset + file_size > len(data):
            raise ValueError('PT_LOAD exceeds its file or memory bounds')
        if align and (align & (align - 1) or file_offset % align != va % align):
            raise ValueError('PT_LOAD has invalid alignment')
    if phdr:
        loaded = phdr[3]
        if phdr[2] != offset or phdr[5] != length or phdr[6] != length:
            raise ValueError('PT_PHDR does not describe the complete table')
    else:
        first = next((r for r in loads if r[2] == 0), None)
        if first is None:
            raise ValueError('No loaded program-header location')
        loaded = first[3] + offset
    # Same p_filesz containment as Bionic CheckPhdr; mmap page rounding is
    # deliberately insufficient, and p_memsz alone cannot satisfy this.
    host = next((r for r in loads
                 if r[3] <= loaded and loaded + length <= r[3] + r[5]
                 and r[2] + loaded - r[3] == offset), None)
    if host is None:
        raise ValueError('loaded phdr not in loadable segment')
    return {'phoff': offset, 'phnum': len(rows), 'phdrVA': loaded,
            'phdrBytes': length, 'hostVA': host[3], 'hostFileBytes': host[5],
            'androidRuntimeTest': False}


def extend_table_host(original, table):
    """Extend only the existing PHDR host into verified zero padding.

    Keep every original VA, file offset, instruction and allocation. Refuse
    overlap or non-padding data rather than silently relocating author code.
    """
    offset, rows = headers(original)
    validate(original)
    old_length, new_length = len(rows) * 56, len(table)
    if new_length <= old_length or new_length % 56:
        raise ValueError('Expected an expanded table')
    phdr = next(r for r in rows if r[0] == 6)
    host_index = next(i for i, r in enumerate(rows)
                      if r[0] == 1 and r[3] <= phdr[3]
                      and phdr[3] + old_length <= r[3] + r[5]
                      and r[2] + phdr[3] - r[3] == offset)
    host = rows[host_index]
    end = offset + new_length
    if end > len(original) or any(original[offset + old_length:end]):
        raise ValueError('Expanded PHDR would replace non-padding data')
    required = end - host[2]
    memory = max(host[6], required)
    for i, r in enumerate(rows):
        if i == host_index or r[0] != 1:
            continue
        if host[3] < r[3] + r[6] and r[3] < host[3] + memory:
            raise ValueError('Expanded PHDR host overlaps another load segment')
        if required > host[5] and r[5] and host[2] + host[5] < r[2] + r[5] and r[2] < end:
            raise ValueError('Expanded PHDR file span overlaps another segment')
    struct.pack_into('<QQ', table, host_index * 56 + 32,
                     max(host[5], required), memory)
    return {'hostIndex': host_index, 'oldFileBytes': host[5],
            'newFileBytes': max(host[5], required), 'oldMemoryBytes': host[6],
            'newMemoryBytes': memory, 'virtualAddressesUnchanged': True}
