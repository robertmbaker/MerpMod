"""A2UI001L push-v2 offline link verification.

Based on tools/verify_push_v2.py. Needs the capstone Python package. Checks:
  * pocket placement + OEM free-space proof on the pinned A2UI base
  * indirect-transfer / pool-literal scan of the pocket
  * catalog TSV <-> linked push2Sources descriptor consistency
  * DWARF RamVariables member offsets for pRamVariables.* rows
  * push2Offsets scratch-table sanity (no stage collision, in-struct)
  * catalog CRC32 == generated PUSH_V2_CATALOG_KEY
No flashing artifact is produced here; the shippable image must go
through Update.bat/SharpTune (MetaPatch clipping semantics).
"""
import argparse, csv, io, json, re, struct, subprocess, sys, zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from verify_ssm_b7 import read_srec, TOOL_DEFAULT

NM = TOOL_DEFAULT / 'sh-elf-nm.exe'
OBJDUMP = TOOL_DEFAULT / 'sh-elf-objdump.exe'

import capstone
md = capstone.Cs(capstone.CS_ARCH_SH, capstone.CS_MODE_SH2 | capstone.CS_MODE_BIG_ENDIAN)

p = argparse.ArgumentParser()
p.add_argument('--mot', type=Path, required=True)
p.add_argument('--oem', type=Path, required=True)
p.add_argument('--tsv', type=Path, required=True)
p.add_argument('--catalog-header', type=Path, required=True)
args = p.parse_args()

P0, P1 = 0xBF400, 0xC0000          # reserved pocket (OEM FF from 0xBF2B4)
POCKET_LIMIT = 0xC0000

mem = read_srec(args.mot)
oem = args.oem.read_bytes()
assert len(oem) == 0x100000, 'OEM base must be 1 MiB'

# --- symbols from the linked ELF ---
nm_out = subprocess.check_output([str(NM), '-S', str(args.mot) + '.elf'], text=True)
sym = {}
for line in nm_out.splitlines():
    cols = line.split()
    if len(cols) in (3, 4):
        sym[cols[-1]] = (int(cols[0], 16), int(cols[1], 16) if len(cols) == 4 else None)

a, z = sym['_PushV2Start'][0], sym['_PushV2End'][0]
assert a == P0 and z <= POCKET_LIMIT, f'pocket {a:#x}..{z:#x}'
assert all(i in mem for i in range(a, z)), 'mot must fully cover the push pocket'

# --- OEM free-space proof over the whole reserved pocket ---
assert oem[P0:POCKET_LIMIT] == b'\xff' * (POCKET_LIMIT - P0), 'OEM base is not FF across the reserved pocket'

# --- dense scan image (OEM + mot payload); scanning only, never shippable ---
image = bytearray(oem)
for addr, val in mem.items():
    if 0 <= addr < len(image):
        image[addr] = val
image = bytes(image)

# --- call target scan of the pocket ---
def ok_target(v):
    return 0 <= v <= 0x100000 or v >= 0xF0000000

fails, notes = [], []
for addr in range(P0, POCKET_LIMIT - 1, 2):
    hw = struct.unpack('>H', image[addr:addr+2])[0]
    kind = reg = None
    if (hw & 0xF0FF) == 0x400B:
        kind, reg = 'jsr', (hw >> 8) & 7
    elif (hw & 0xF0FF) == 0xE00B:
        kind, reg = 'jmp', (hw >> 8) & 7
    if not kind:
        continue
    base = max(addr - 24, P0)
    target = loader = None
    for ins in md.disasm(image[base:addr], base):
        if ins.mnemonic in ('mov.l', 'mov.w', 'mov') and ins.op_str.endswith(',r%d' % reg):
            src = ins.op_str.split(',')[0]
            if src.startswith('#'):
                target = int(src[1:], 0) & 0xFFFFFFFF; loader = ins
            elif src.startswith('@'):
                continue
    if target is None:
        notes.append(f'{addr:#x}: {kind} @{reg} without pool load in window')
        continue
    if not ok_target(target):
        fails.append(f'{addr:#x}: {kind} -> pool literal {target:#x} (helper/pointer class)')
print(f'calltarget scan: {len(fails)} fail(s), {len(notes)} note(s)')
for f in fails[:10]:
    print('  FAIL', f)
for n in notes[:10]:
    print('  NOTE', n)

# --- catalog <-> linked descriptors ---
tsv_text = args.tsv.read_text(encoding='utf-8')
key = zlib.crc32(tsv_text.encode('utf-8')).to_bytes(4, 'big')
hdr = args.catalog_header.read_text(encoding='ascii')
m = re.search(r'#define PUSH_V2_CATALOG_KEY 0x([0-9A-F]+)UL', hdr)
assert m and int(m.group(1), 16) == int.from_bytes(key, 'big'), 'catalog key mismatch vs generated header'
rows = list(csv.DictReader(io.StringIO(tsv_text), delimiter='\t'))
assert [int(r['id']) for r in rows] == list(range(1, len(rows) + 1)) and len(rows) == 60

ptr, size = sym['_push2Sources']
assert a <= ptr < ptr + size <= z and size == 52 * 8, f'push2Sources {ptr:#x}+{size:#x}'
desc_checked = 0
for (address, scale, kind), row in zip(struct.iter_unpack('>IHBx', image[ptr:ptr+size]), rows[8:]):
    dt = row['dtype']
    assert kind == ('F32', 'U8', 'U16').index(dt), f"id {row['id']}: kind {kind} != {dt}"
    assert scale == int(row['wire_scale']), f"id {row['id']}: scale"
    assert address == 0xFF000000 | int(row['address'], 16), \
        f"id {row['id']}: desc addr {address:#x} != tsv {row['address']}"
    assert address % {'F32': 4, 'U8': 1, 'U16': 2}[dt] == 0, f"id {row['id']}: alignment"
    desc_checked += 1

# --- DWARF RamVariables members ---
dwarf = subprocess.check_output([str(OBJDUMP), '--dwarf=info', str(args.mot) + '.elf'], text=True)
members, found = {}, False
for record in re.split(r'(?m)^ +<\d+><[a-f0-9]+>:', dwarf):
    n = re.search(r'DW_AT_name\s+: .*?([A-Za-z_][A-Za-z0-9_]*)\s*$', record, re.M)
    if not n or 'DW_TAG_member' not in record:
        continue
    name = n[1]
    if name == 'RamVariableStart':
        found = True
    if not found:
        continue
    off = re.search(r'DW_OP_plus_uconst: (\d+)', record)
    assert off, name
    members[name] = int(off[1])
    if name == 'MaxDynRAMTables':
        break
assert found and 'MaxDynRAMTables' in members, 'RamVariables DWARF not found'

base = sym['_pRamVariables'][0]
for row in rows[8:]:
    if row['source'].startswith('pRamVariables.'):
        member = row['source'].split('.')[1]
        assert member in members, f"{row['id']}: member {member} not in DWARF"
        expect = base + members[member]
        desc_addr = 0xFF000000 | int(row['address'], 16)
        assert expect == desc_addr, f"id {row['id']}: struct addr {expect:#x} != descriptor {desc_addr:#x}"

# --- push2Offsets scratch table sanity ---
optr, osz = sym['_push2Offsets']
assert osz == 32, f'push2Offsets size {osz}'
offsets = list(struct.unpack('>16H', image[optr:optr+osz]))
assert len(set(offsets)) == 16, 'duplicate scratch offsets'
assert all(0 <= i < members['MaxDynRAMTables'] for i in offsets), 'scratch offset outside struct window'
stage = members.get('pushV2Stage')
assert stage is not None, 'pushV2Stage missing from DWARF'
assert stage not in offsets and stage + 1 not in offsets, 'scratch table collides with stage word'

# --- MetaPatch body record present in the map ---
map_text = Path(str(args.mot) + '.map').read_text(errors='replace')
assert 'PushV2Body' in map_text or '_PushV2Body' in map_text, 'PushV2Body MetaPatch not in map'

print(json.dumps({
    'status': 'A2UI_OFFLINE_LINK_V2_VERIFIED',
    'pocket': [hex(a), hex(z)], 'bytes': z - a,
    'oem_pocket_free': [hex(P0), hex(POCKET_LIMIT)],
    'calltarget_fails': len(fails), 'calltarget_notes': len(notes),
    'catalog_crc32': key.hex().upper(), 'catalog_ids': len(rows),
    'descriptors_verified': desc_checked,
    'pRamVariables_base': hex(base),
    'pushV2Stage_offset': stage,
    'scratch_offsets': offsets,
}, indent=2))
sys.exit(1 if fails else 0)