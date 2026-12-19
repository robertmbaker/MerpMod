"""Offline enhanced A8 ELF/S-record/profile verifier; never accesses an ECU."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from verify_ssm_b7 import nm_symbols, read_srec, take

A2TB_HANDLER_SHA = 'b093e61e7c7751a68b8c65e7481dbcf24f345f01bcb021cf116e4685c2475597'
CODE_SHA = '5d3e4360d180969cc33f43e2a1306e920b11e745cdf034023b0de3c6ad98ed73'


def verify(mot, elf, image=None):
    if elf.read_bytes()[:6] != bytes.fromhex('7f454c460102'):
        raise ValueError('expected a 32-bit big-endian ELF')
    symbols = nm_symbols(elf)
    memory = read_srec(mot)
    enabled = symbols.get('MP_A8_ENABLED')
    if enabled not in (0, 1):
        raise ValueError('missing/invalid target-profiled A8 feature flag')
    names = ('_SsmA8ReadStart', '_SsmA8ReadEnd', '_SvcReadA8EnhancedStart')
    if not enabled:
        if any(name in symbols for name in names):
            raise ValueError('disabled A8 still emits code or metadata')
        return {'status': 'DISABLED_VERIFIED', 'A8_enabled': False}
    entry = symbols['_SsmA8ReadStart']
    end = symbols['_SsmA8ReadEnd']
    if (entry != symbols['MP_A8_ROM_START'] or entry % 4 or
            end != symbols['MP_A8_ROM_LIMIT'] or end - entry != 372):
        raise ValueError('A8 in-place span mismatch')
    body = take(memory, entry, end - entry)
    if hashlib.sha256(body[:302]).hexdigest() != CODE_SHA:
        raise ValueError('A8 instruction stream changed from A2TB reference')
    if struct.unpack('>H', body[302:304])[0] != symbols['MP_A8_ID_LIMIT']:
        raise ValueError('A8 getter ID limit mismatch')
    fields = ('RX_BASE', 'RECV', 'GETTERS', 'TX_VALUES', 'NRC', 'TX_HDR',
              'SEND', 'TRAILER', 'FINAL')
    if struct.unpack('>9I', body[304:340]) != tuple(symbols['MP_A8_' + f] for f in fields):
        raise ValueError('A8 target literal pool mismatch')
    if body[340:] != bytes(32):
        raise ValueError('A8 trailing OEM replacement padding mismatch')
    loads = 0
    for offset in range(0, 302, 2):
        word = int.from_bytes(body[offset:offset + 2], 'big')
        if word >> 12 == 0xD:
            slot = ((entry + offset + 4) & ~3) + (word & 255) * 4
            if not entry + 304 <= slot < entry + 340 or slot % 4:
                raise ValueError('A8 long literal load outside its pool')
            loads += 1
        if word >> 12 == 0x9:
            slot = entry + offset + 4 + (word & 255) * 2
            if slot != entry + 302:
                raise ValueError('A8 word literal is not the getter limit')
    record = struct.unpack('>3I', take(memory, symbols['_SvcReadA8EnhancedStart'], 12))
    if record != (0x12340002, entry, end - 1):
        raise ValueError('A8 metadata does not cover exactly the in-place body')
    result = {'status': 'SOURCE_BUILD_VERIFIED_NOT_HARDWARE_VALIDATED',
              'A8_enabled': True, 'entry': hex(entry), 'end_exclusive': hex(end),
              'handler_bytes': len(body), 'handler_sha256': hashlib.sha256(body).hexdigest(),
              'A2TB_full_handler_matches': hashlib.sha256(body).hexdigest() == A2TB_HANDLER_SHA,
              'instruction_stream_matches_A2TB': True, 'literal_loads_checked': loads,
              'pool_words_checked': len(fields), 'metadata': [hex(v) for v in record]}
    if image:
        data = image.read_bytes()
        if data[entry:end] != body:
            raise ValueError('ROM image A8 body differs from linked output')
        result.update(image=str(image), image_sha256=hashlib.sha256(data).hexdigest(),
                      image_body_readback=True)
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mot', type=Path)
    parser.add_argument('--elf', type=Path)
    parser.add_argument('--image', type=Path)
    parser.add_argument('--report', type=Path)
    args = parser.parse_args()
    result = verify(args.mot, args.elf or Path(str(args.mot) + '.elf'), args.image)
    text = json.dumps(result, indent=2) + '\n'
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(text)
    print(text, end='')
