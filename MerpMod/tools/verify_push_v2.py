"""Compare v2 with the compact-v2 A2TB000N SH build and an OEM image offline."""
import argparse
import csv
import zlib
import json
from pathlib import Path
import struct
import subprocess
import os
import shutil
import re

from verify_ssm_b7 import read_srec, TOOL_DEFAULT

name = 'sh-elf-nm'
configured = os.environ.get('GNUSH_BIN')
exe = (str(Path(configured) / (name + '.exe' if os.name == 'nt' else name)) if configured
       else shutil.which(name) or str(TOOL_DEFAULT / (name + '.exe')))

p = argparse.ArgumentParser()
p.add_argument('baseline', type=Path)
p.add_argument('candidate', type=Path)
p.add_argument('oem', type=Path)
p.add_argument('--v1-baseline', type=Path, required=True)
args = p.parse_args()

def symbols(mot):
    data = subprocess.check_output([exe, '-S', str(mot) + '.elf'], text=True)
    result = {}
    for line in data.splitlines():
        cols = line.split()
        if len(cols) in (3, 4):
            result[cols[-1]] = (int(cols[0], 16), int(cols[1], 16) if len(cols) == 4 else None)
    return result

def block(image, start, size):
    return bytes(image[i] for i in range(start, start + size))

def ram_members(mot):
    objdump = str(Path(exe).with_name(Path(exe).name.replace('nm', 'objdump')))
    text = subprocess.check_output([objdump, '--dwarf=info', str(mot) + '.elf'], text=True)
    # A CU’s first full RamVariables struct begins with RamVariableStart and
    # ends with MaxDynRAMTables. Decode the linked compiler's member offsets.
    members = {}
    found = False
    for record in re.split(r'(?m)^ +<\d+><[a-f0-9]+>:', text):
        n = re.search(r'DW_AT_name\s+: .*?([A-Za-z_][A-Za-z0-9_]*)\s*$', record, re.M)
        if not n or 'DW_TAG_member' not in record:
            continue
        name = n[1]
        if name == 'RamVariableStart': found = True
        if not found: continue
        offset = re.search(r'DW_OP_plus_uconst: (\d+)', record)
        assert offset, name
        members[name] = int(offset[1])
        if name == 'MaxDynRAMTables': return members
    raise AssertionError('linked RamVariables DWARF not found')

before, after = map(read_srec, [args.baseline, args.candidate])
s0, s1 = map(symbols, [args.baseline, args.candidate])
a, z = (s1[n][0] for n in ('_PushV2Start', '_PushV2End'))
assert 0xBF400 == a < z <= 0xC0000
legacy = read_srec(args.v1_baseline)
legacy_symbols = symbols(args.v1_baseline)
assert all(i not in before and i not in legacy for i in range(a, z))
oem = args.oem.read_bytes()
assert len(oem) == 0x100000 and oem[0x2000:0x2008] == b'A2TB000N'
assert oem[a:z] == b'\xff' * (z-a)
assert len(block(after, a, z - a)) == z - a
meta = s1['_PushV2Body'][0]
assert block(after, meta, 12) == struct.pack('>III', 0x12340004, a, z - 1)
for name in ('_ccm08', '_ccm09', '_ccm10', '_ccm11'):
    x, n = s0[name]
    y, m = s1[name]
    l, k = legacy_symbols[name]
    assert n == m == k and block(legacy, l, k) == block(before, x, n) == block(after, y, m), name
legacy_read, size = legacy_symbols['_readPushSignal']
actual_read, actual_size = s1['_readPushSignal']
assert size == actual_size and block(legacy, legacy_read, size) == block(after, actual_read, actual_size)
for name in ('_pRamVariables', '_pMaxRAMTables'):
    assert s0[name][1] == s1[name][1], name
assert s0['_pRamVariables'] == s1['_pRamVariables']
assert block(before, s0['_pMaxRAMTables'][0], 4) == block(after, s1['_pMaxRAMTables'][0], 4)
for start, size in ((0xEFB00, 276),):
    assert block(legacy, start, size) == block(after, start, size)
    assert block(before, start, size) == block(after, start, size)
m0, m1 = map(ram_members, [args.baseline, args.candidate])
old_only = {'asdf3'}
new_only = {'pushV2RevPadding', 'pushV2ProgPadding', 'pushV2Stage'}
recorder = '_knockSlotEdges' in s1
if recorder:
    assert s1['_knockSlotEdges'] == (0xFFFFAFB0, 4)
    new_only.update(('knockDecisionTag', 'knockQualifiedTag', 'knockUnknown'))
assert m0.keys() - m1.keys() == old_only and m1.keys() - m0.keys() == new_only
assert all(m0[k] == m1[k] for k in m0.keys() & m1.keys())
assert m1['pushV2RevPadding'] == m0['FFSGear'] + 1 == m0['RevLimCut'] - 1
assert m1['pushV2ProgPadding'] == m0['asdf3'] == m0['ProgModeValue'] - 3
assert m1['pushV2Stage'] == m0['TimingHackEnabled'] + 1 == m0['BaseTiming'] - 2
names = ('blank0', 'blank1', 'blank2', 'randomTimer', 'ecuHacksMainCtr', 'swblank',
         'SDempty', 'sdempty1', 'celunused', 'pushV2ProgPadding', '+1', '+2',
         'bhempty', 'bhempty1', 'bhempty2', 'pushV2RevPadding')
expected = [m1[k] if not k.startswith('+') else m1['pushV2ProgPadding']+int(k) for k in names]
addr, n = s1['_push2Offsets']
assert n == 32 and list(struct.unpack('>16H', block(after, addr, n))) == expected
assert len(set(expected)) == 16 and all(0 <= i < m1['MaxDynRAMTables'] for i in expected)
assert m1['pushV2Stage'] not in expected and m1['pushV2Stage']+1 not in expected
with (Path(__file__).resolve().parent.parent / 'Targets/A2TB000N/push_v2.tsv').open(encoding='utf8') as f:
    content = f.read()
if recorder:
    content += Path(f.name).with_name('push_v2_knock.tsv').read_text(encoding='utf8')
key, count = (0x3EDD62F0, 64) if recorder else (0x5FAB1BD5, 60)
assert zlib.crc32(content.encode('utf8')) == key
assert struct.pack('>I', key) in block(after, a, z-a)
rows = list(csv.DictReader(content.splitlines(), delimiter='\t'))
assert [int(row['id']) for row in rows] == list(range(1, count + 1))
ptr, size = s1['_push2Sources']
assert a <= ptr < ptr + size <= z and size == (count - 8) * 8
for (address, scale, kind), row in zip(struct.iter_unpack('>IHBx', block(after, ptr, size)), rows[8:]):
    dt = row['dtype']
    assert kind == ('F32', 'U8', 'U16').index(dt), row['id']
    assert scale == int(row['wire_scale']), row['id']
    assert address == 0xFF000000 | int(row['address'], 16), row['id']
    assert address % {'F32': 4, 'U8': 1, 'U16': 2}[dt] == 0, row['id']
    if row['source'].startswith('pRamVariables.'):
        assert address == s1['_pRamVariables'][0] + m1[row['source'].split('.')[1]], row['id']
print(json.dumps({'catalog_crc32': f'{key:08X}', 'catalog_ids': count, 'verified_linked_descriptors': count - 8,
                  'v1_baseline_guarded_handlers_byte_identical': True, 'status': 'OFFLINE_LINKED_V2_VERIFIED', 'pocket': [hex(a), hex(z)], 'bytes': z - a,
                  'fixed_mailboxes_unchanged': True, 'b7_handler_byte_identical': True,
                  'ram_layout_unchanged': True, 'existing_v1_readers_unchanged': True,
                  'layout_ram_offsets': expected, 'stage_timer_offset': m1['pushV2Stage']}, indent=2))
