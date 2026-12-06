"""Apply the reviewed catalogue delta with the producer's actual preimage gate."""
from pathlib import Path
import json
import struct


def apply_growth2937(patch, branch, symbols, state):
    plan = json.loads(Path(__file__).with_name('growth_patchplan2937.json').read_bytes())
    count = plan['count']
    assert 208 < count <= plan['capacity'] == 256
    assert plan['combinedIDs'] == sorted(set(plan['originalIDs']) | set(plan['authoredIDs']))
    targets = dict(table=symbols['equipment_growth_ids2937'],
                   **{key: state+offset for key, offset in plan['offsets'].items()})
    stack = (count*4+15)&~15
    for row in plan['rows']:
        va = int(row['va'], 0); before = row['before']; kind = row['kind']
        old = struct.unpack('<I', bytes.fromhex(before))[0]
        if kind == 'branch':
            branch(va, row['target'], before)
            continue
        if kind == 'adrp':
            delta = (targets[row['target']] >> 12)-(va >> 12)
            assert -(1<<20) <= delta < (1<<20)
            delta &= (1<<21)-1
            word = 0x90000000 | ((delta & 3) << 29) | ((delta >> 2) << 5) | row['register']
        elif kind == 'add_address':
            reg = row['register']
            word = 0x91000000 | ((targets[row['target']] & 4095) << 10) | (reg << 5) | reg
        elif kind in ('mov_count', 'mov_stack_bytes', 'mov_cost_bytes_low', 'mov_cost_bytes_high'):
            value = {'mov_count': count, 'mov_stack_bytes': stack,
                     'mov_cost_bytes_low': (count*0x168)&0xffff,
                     'mov_cost_bytes_high': (count*0x168)>>16}[kind]
            word = (old & ~(0xffff<<5)) | (value<<5)
        else:
            value = {'cmp_last':count-1, 'stack_bytes':stack,
                     'cmp_record_bound':(count*0x68-1)>>7}[kind]
            assert value < 4096
            word = (old & ~(4095<<10)) | (value<<10)
        patch(va, word, before, 'equipment_growth2937_'+kind)
    return plan
