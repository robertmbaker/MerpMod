"""Offline B7 source integration tests; no ECU/flash access.

Set GNUSH_BIN to the cross-toolchain bin directory if it is not on PATH.
Set MERPMOD_B7_TEST_DIR to control generated test files.
"""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]
DEFAULT_TOOLS=Path(r'C:\Program Files (x86)\Renesas\Hew\Tools\KPIT\GNUSH-ELF\v13.01\sh-elf\bin')
GOLDEN='4ff152145daa44cd944f2329095d20399fd945fb6a96703af278cd11cc7939c5'


def tool(name):
    configured=os.environ.get('GNUSH_BIN')
    if configured:
        return str(Path(configured)/(name+'.exe' if os.name=='nt' else name))
    found=shutil.which(name)
    return found or str(DEFAULT_TOOLS/(name+'.exe'))


def invoke(name,*args,success=True):
    p=subprocess.run([tool(name),*map(str,args)],input='',capture_output=True,text=True,timeout=60)
    if success and p.returncode:
        raise AssertionError(f'{name} failed:\n{p.stdout}\n{p.stderr}')
    return p


class B7SourceTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory(dir=os.environ.get('MERPMOD_B7_TEST_DIR'))
        self.addCleanup(self.temp.cleanup)
        self.work=Path(self.temp.name)

    def c_args(self,target='A2TB000N.h',extra=()):
        return ['-m2e','-mb','-mrenesas','-mieee','-nostdinc',
                '-I',self.work,'-I',ROOT/'include','-I',ROOT/'Targets'/'A2TB000N',
                # The knock recorder shares DynamicRamtune.c but needs symbols from other files.
                '-D','KNOCK_SLOT_RECORDER=0','-D','_TARGET_HEADER_='+target,*extra]

    def build_writer(self,target='A2TB000N.h',extra=(),base=0xEFB00):
        invoke('sh-elf-gcc',*self.c_args(target,extra),'-S',ROOT/'ecuhacks'/'DynamicRamtune.c',
               '-o',self.work/'DynamicRamtune.s')
        invoke('sh-elf-as','--isa=sh2e','--big','--renesas','--fatal-warnings',
               '-I',self.work,'-I',ROOT/'asm',ROOT/'asm'/'DynamicRamtunePatch.s',
               '-o',self.work/'writer.o')
        linker=self.work/'writer.ld'
        linker.write_text('SECTIONS { .writer '+hex(base)+' : { *(SvcWriteB7Code) } }\n')
        invoke('sh-elf-ld','-EB','-renesas','--defsym','_pRamVariables=0xFFFFAFB0',
               '-T',linker,'-o',self.work/'writer.elf',self.work/'writer.o')
        symbols=invoke('sh-elf-nm',self.work/'writer.elf').stdout
        if not any(line.split()[-1]=='_RamtuneWriteSvc' for line in symbols.splitlines() if line.split()):
            return b''
        invoke('sh-elf-objcopy','-O','binary','-j','.writer',
               self.work/'writer.elf',self.work/'writer.bin')
        return (self.work/'writer.bin').read_bytes()

    def profile(self, overrides):
        text='#include "A2TB000N.h"\n'
        for name,value in overrides.items():
            text+=f'#undef {name}\n#define {name} {value}\n'
        (self.work/'PortProbe.h').write_text(text)
        return 'PortProbe.h'

    def compile_failure(self, overrides, diagnostic):
        target=self.profile(overrides)
        proc=invoke('sh-elf-gcc',*self.c_args(target),'-S',ROOT/'ecuhacks'/'DynamicRamtune.c',
                    '-o',self.work/'failed.s',success=False)
        self.assertNotEqual(proc.returncode,0)
        self.assertIn(diagnostic,proc.stderr)

    def test_disabled_feature_emits_no_writer_or_metadata(self):
        self.assertEqual(self.build_writer(extra=('-D','SSM_B7_WRITE=0')),b'')
        invoke('sh-elf-gcc',*self.c_args(extra=('-D','SSM_B7_WRITE=0')),'-c',
               ROOT/'ecuhacks'/'Metadata.c','-o',self.work/'metadata.o')
        symbols=invoke('sh-elf-nm',self.work/'metadata.o').stdout
        self.assertNotIn('SvcWriteB7DispatchPatch',symbols)
        self.assertNotIn('SvcWriteB7BodyPatch',symbols)
        self.assertNotIn('SvcWriteB7RamInjectStart',symbols)

    def test_enabled_metadata_has_body_and_guarded_dispatch_not_stub_hook(self):
        invoke('sh-elf-gcc',*self.c_args(),'-c',ROOT/'ecuhacks'/'Metadata.c',
               '-o',self.work/'metadata.o')
        symbols=invoke('sh-elf-nm',self.work/'metadata.o').stdout
        self.assertIn('SvcWriteB7DispatchPatch',symbols)
        self.assertIn('SvcWriteB7BodyPatch',symbols)
        self.assertNotIn('SvcWriteB7RamInjectStart',symbols)

    def test_unvalidated_target_is_rejected(self):
        self.compile_failure({'SSM_B7_TARGET_VALIDATED':'0'},'requires a validated target profile')

    def test_missing_helper_is_rejected(self):
        (self.work/'PortProbe.h').write_text('#include "A2TB000N.h"\n#undef SSM_B7_RECV\n')
        proc=invoke('sh-elf-gcc',*self.c_args('PortProbe.h'),'-S',
                    ROOT/'ecuhacks'/'DynamicRamtune.c','-o',self.work/'failed.s',success=False)
        self.assertNotEqual(proc.returncode,0)
        self.assertIn('target profile is incomplete',proc.stderr)

    def test_changed_ram_layout_is_rejected(self):
        self.compile_failure({'SSM_B7_WINDOW_START':'0x00FFB128'},'ssm_b7_window_layout_must_match')

    def test_unsupported_target_default_is_off(self):
        proc=invoke('sh-elf-gcc','-E','-dM','-x','c','-I',ROOT/'include',
                    '-include','Switch.h','-')
        self.assertIn('#define SSM_B7_WRITE 0',proc.stdout)

    def test_parameterized_synthetic_port_changes_pools_not_instructions(self):
        import struct
        overrides={
            'SSM_B7_ROM_START':'0x000EFC00','SSM_B7_DISPATCH_PTR':'0x00092004',
            'SSM_B7_ORIGINAL_HANDLER':'0x00092010',
            'pRamHoleStart':'0xFFFFA000','pRamHoleEnd':'0xFFFFAFDF',
            'SSM_B7_WINDOW_START':'0x00FFA174','SSM_B7_WINDOW_END':'0x00FFAFE0',
            'SSM_B7_RX_STAGING':'0xFFFF9000','SSM_B7_TX_BUFFER':'0xFFFF9100',
            'SSM_B7_TX_COUNT':'0xFFFF9200','SSM_B7_RECV':'0x00091000',
            'SSM_B7_SEND':'0x00091020','SSM_B7_NRC':'0x00091040',
            'SSM_B7_FINAL':'0x00091060','SSM_B7_TRAILER':'0x00091080'}
        original=self.build_writer()
        alternate=self.build_writer(target=self.profile(overrides),base=0xEFC00)
        self.assertEqual(len(alternate),276)
        self.assertEqual(original[:232],alternate[:232])
        self.assertEqual(struct.unpack('>11I',alternate[232:]),(
            0xFFFF9000,0xFFFF9100,0xFFFF9200,0xFF000000,0x00FFA174,0x00FFAFE0,
            0x00091000,0x00091020,0x00091080,0x00091060,0x00091040))

    def test_a2tb_native_source_matches_bench_handler(self):
        self.assertTrue((ROOT/'asm'/'SsmB7Write.inc').is_file(),
                        'shared B7 source is not integrated')
        actual=self.build_writer()
        self.assertEqual(len(actual),276)
        self.assertEqual(hashlib.sha256(actual).hexdigest(),GOLDEN)


if __name__=='__main__':
    unittest.main(verbosity=2)
