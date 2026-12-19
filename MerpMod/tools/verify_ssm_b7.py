"""Verify linked B7 code, target constants and SharpTune records; no ECU access.

Usage: python tools/verify_ssm_b7.py build.mot [--elf build.mot.elf]
       [--image offline_patched.bin] [--report report.json]
A passing result does NOT certify the rest of a rebuilt MerpMod ROM for flashing.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess

BENCH_HANDLER_SHA='4ff152145daa44cd944f2329095d20399fd945fb6a96703af278cd11cc7939c5'
BENCH_CODE_SHA='7b03d8b824ce1ec0e14e409f34abe0893729c11962be8c3059587f191a094ad7'
TOOL_DEFAULT=Path(r'C:\Program Files (x86)\Renesas\Hew\Tools\KPIT\GNUSH-ELF\v13.01\sh-elf\bin')


def nm_symbols(elf):
    name='sh-elf-nm'
    configured=os.environ.get('GNUSH_BIN')
    exe=(str(Path(configured)/(name+'.exe' if os.name=='nt' else name)) if configured
         else shutil.which(name) or str(TOOL_DEFAULT/(name+'.exe')))
    proc=subprocess.run([exe,'-n',str(elf)],input='',capture_output=True,text=True,check=True)
    symbols={}
    for line in proc.stdout.splitlines():
        pieces=line.split()
        if len(pieces)==3 and pieces[1]!='U':
            if pieces[2].startswith('.') or pieces[2][0] in 'Ll': continue
            value=int(pieces[0],16)
            if pieces[2] in symbols and symbols[pieces[2]]!=value:
                raise ValueError('ambiguous symbol: '+pieces[2])
            symbols[pieces[2]]=value
    return symbols


def read_srec(path):
    memory={}
    for number,line in enumerate(path.read_text().splitlines(),1):
        if not line: continue
        if not line.startswith('S') or len(line)<4:
            raise ValueError(f'invalid S-record line {number}')
        raw=bytes.fromhex(line[2:])
        if not raw or len(raw)!=raw[0]+1 or sum(raw)&255!=255:
            raise ValueError(f'S-record count/checksum failure at line {number}')
        width={'1':2,'2':3,'3':4}.get(line[1])
        if width:
            address=int.from_bytes(raw[1:1+width],'big')
            for offset,value in enumerate(raw[1+width:-1]):
                here=address+offset
                if here in memory and memory[here]!=value:
                    raise ValueError(f'conflicting S-record at {here:x}')
                memory[here]=value
    if not memory: raise ValueError('empty S-record payload')
    return memory


def take(memory,address,count):
    try: return bytes(memory[a] for a in range(address,address+count))
    except KeyError as exc: raise ValueError(f'S-record missing address {exc.args[0]:x}') from exc


def verify(mot,elf,image=None):
    if elf.read_bytes()[:6]!=bytes.fromhex('7f454c460102'):
        raise ValueError('expected a 32-bit big-endian ELF')
    symbols=nm_symbols(elf)
    memory=read_srec(mot)
    enabled=symbols.get('MP_B7_ENABLED')
    if enabled not in (0,1): raise ValueError('missing/invalid B7 feature flag in linked build')
    if any('SvcWriteB7RamInjectStart' in name for name in symbols):
        raise ValueError('legacy B7 stub-hook metadata/section is still present')
    records=('_SvcWriteB7DispatchPatch','_SvcWriteB7BodyPatch')
    if not enabled:
        if '_RamtuneWriteSvc' in symbols or any(name in symbols for name in records):
            raise ValueError('disabled B7 feature still contributes code or patch metadata')
        return {'status':'DISABLED_VERIFIED','B7_enabled':False,'mot':str(mot),'elf':str(elf),
                'legacy_stub_hook_present':False}
    missing=[name for name in ('_RamtuneWriteSvc','_RamtuneWriteSvcEnd',*records) if name not in symbols]
    if missing: raise ValueError('enabled B7 metadata missing: '+', '.join(missing))
    entry=symbols['_RamtuneWriteSvc']; end=symbols['_RamtuneWriteSvcEnd']
    if entry!=symbols['MP_B7_ROM_START'] or entry%4 or end-entry!=276 or end>symbols['MP_B7_ROM_LIMIT']:
        raise ValueError('B7 placement, size or ROM limit mismatch')
    body=take(memory,entry,end-entry)
    # These generated pointers contain actual linked RAM addresses, including
    # preceding RamHole objects and linker padding. The host must write the
    # offset header as well as MaxDynRAMTables; offsetof from a nominal hole
    # start alone does not establish either address.
    registry=struct.unpack('>I',take(memory,symbols['_pROMtoRAMArrayOffs'],4))[0]
    max_tables=struct.unpack('>I',take(memory,symbols['_pMaxRAMTables'],4))[0]
    if (registry & 0x00FFFFFF)!=symbols['MP_B7_WINDOW_START'] or max_tables!=registry+4:
        raise ValueError('B7 window does not match the actual linked RAM-tuning registry')
    if hashlib.sha256(body[:232]).hexdigest()!=BENCH_CODE_SHA:
        raise ValueError('B7 instruction stream differs from the bench-tested implementation')
    fields=('RX_STAGING','TX_BUFFER','TX_COUNT','RAM_PREFIX','WINDOW_START','WINDOW_END',
            'RECV','SEND','TRAILER','FINAL','NRC')
    expected=tuple(symbols['MP_B7_'+field] for field in fields)
    if struct.unpack('>11I',body[232:])!=expected:
        raise ValueError('B7 literal pool does not match selected target constants')
    loads=0
    for offset in range(0,232,2):
        word=int.from_bytes(body[offset:offset+2],'big')
        if word>>12==0xD:
            loads+=1
            slot=((entry+offset+4)&~3)+(word&255)*4
            if not (entry+232<=slot<end) or slot%4:
                raise ValueError('B7 literal load resolves outside the verified pool')
    dispatch=struct.unpack('>4I',take(memory,symbols[records[0]],16))
    wanted=(0x12340003,symbols['MP_B7_DISPATCH_PTR'],symbols['MP_B7_ORIGINAL_HANDLER'],entry)
    if dispatch!=wanted: raise ValueError('guarded direct-dispatch metadata is incorrect')
    body_record=struct.unpack('>3I',take(memory,symbols[records[1]],12))
    if body_record!=(0x12340004,entry,end-1):
        raise ValueError('explicit body metadata range is incorrect')
    result={'status':'SOURCE_BUILD_VERIFIED_NOT_FULL_ROM_ECU_VALIDATED','B7_enabled':True,
            'mot':str(mot),'elf':str(elf),'entry':hex(entry),'end_exclusive':hex(end),
            'handler_bytes':len(body),'handler_sha256':hashlib.sha256(body).hexdigest(),
            'instruction_stream_matches_bench':True,'full_handler_matches_A2TB_bench':hashlib.sha256(body).hexdigest()==BENCH_HANDLER_SHA,
            'literal_loads_checked':loads,'pool_words_checked':len(fields),
            'guarded_dispatch_metadata':[hex(v) for v in dispatch],
            'linked_registry_verified':True,'registry_start':hex(registry),
            'max_tables_address':hex(max_tables),
            'window_end_exclusive':hex(symbols['MP_B7_WINDOW_END']),
            'body_metadata':[hex(v) for v in body_record]}
    if image:
        data=image.read_bytes(); pointer=symbols['MP_B7_DISPATCH_PTR']
        if data[entry:end]!=body or data[pointer:pointer+4]!=struct.pack('>I',entry):
            raise ValueError('SharpTune image does not contain the verified B7 body/direct dispatch')
        result.update(image=str(image),image_sha256=hashlib.sha256(data).hexdigest(),
                      SharpTune_body_and_dispatch_readback=True)
    return result


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mot',type=Path)
    parser.add_argument('--elf',type=Path)
    parser.add_argument('--image',type=Path)
    parser.add_argument('--report',type=Path)
    args=parser.parse_args()
    result=verify(args.mot,args.elf or Path(str(args.mot)+'.elf'),args.image)
    text=json.dumps(result,indent=2)+'\n'
    if args.report:
        args.report.parent.mkdir(parents=True,exist_ok=True)
        args.report.write_text(text)
    print(text,end='')
