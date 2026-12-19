"""Compiler qualification tests for the A2UI001L read/write port; no ECU access."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class A2UIPortTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(os.environ['MERPMOD_ROOT'])
        cls.tc = Path(os.environ.get('GNUSH_ROOT',
            'C:/Program Files (x86)/Renesas/Hew/Tools/KPIT/GNUSH-ELF/v13.01/sh-elf'))
        cls.scratch = Path(tempfile.gettempdir())

    def compile(self, flags=(), assertions=''):
        source = '#include "EcuHacks.h"\n#include "SsmB7Write.h"\n#include "SsmA8Read.h"\n'
        source += assertions
        with tempfile.TemporaryDirectory(prefix='a2ui-profile-', dir=self.scratch) as d:
            probe = Path(d) / 'probe.c'
            probe.write_text(source)
            env = dict(os.environ)
            env['PATH'] = str(self.tc / 'bin') + os.pathsep + str(
                self.tc / 'libexec/gcc/sh-elf/4.7-GNUSH_v13.01') + os.pathsep + env['PATH']
            cmd = [str(self.tc / 'bin/sh-elf-gcc.exe'), '-x', 'c', '-m2e', '-mb',
                   '-mrenesas', '-mieee', '-nostdinc', '-fsyntax-only',
                   '-D_TARGET_HEADER_=A2UI001L.h']
            for inc in (self.tc / 'sh-elf/sh-elf/optlibinc',
                        self.tc / 'sh-elf/lib/gcc/sh-elf/4.7-GNUSH_v13.01/optlibinc',
                        self.root / 'include', self.root / 'Targets/A2UI001L'):
                cmd.extend(['-I', str(inc)])
            cmd.extend('-D' + f for f in flags)
            return subprocess.run(cmd + [str(probe)], env=env, capture_output=True, text=True)

    def test_default_enables_b7_without_bench_override(self):
        r = self.compile(assertions='''
#if A8_ENHANCED != 0 || SSM_B7_WRITE != 1 || SSM_A8_TARGET_VALIDATED != 1 || SSM_B7_TARGET_VALIDATED != 1
#error "bench-validated A2UI001L profile not enabled by default"
#endif
#ifdef SSM_PORT_TEST_BUILD
#error "default profile must not use the bench override"
#endif
''')
        self.assertEqual(r.returncode, 0, r.stderr)

    def test_explicit_qualification_compiles(self):
        r = self.compile(('SSM_B7_WRITE=1', 'SSM_PORT_TEST_BUILD=1'))
        self.assertEqual(r.returncode, 0, r.stderr)

    def test_a8_without_its_source_is_rejected(self):
        r = self.compile(('A8_ENHANCED=1',))
        self.assertNotEqual(r.returncode, 0)
        self.assertIn('not included in this repository', r.stderr)

    def test_explicit_override_can_disable_b7(self):
        r = self.compile(('SSM_B7_WRITE=0',), assertions='''
#if SSM_B7_WRITE != 0
#error "explicit opt-out was ignored"
#endif
''')
        self.assertEqual(r.returncode, 0, r.stderr)

    def test_verified_oem_profile_relations(self):
        r = self.compile(assertions='''
#if SSM_A8_RX_BASE + 2 != SSM_B7_RX_STAGING || SSM_A8_RX_BASE != 0xFFFFA700
#error "A8 count/receive base mismatch"
#endif
#if SSM_A8_TX_HDR != SSM_B7_TX_BUFFER || SSM_A8_TX_VALUES != SSM_A8_TX_HDR + 1
#error "response buffer mismatch"
#endif
#if pRamHoleStart < 0xFFFFB800 || pRamHoleEnd >= 0xFFFFBD00
#error "reservation crosses reviewed RAM boundaries"
#endif
#if SSM_B7_WINDOW_START != 0x00FFB974 || SSM_B7_WINDOW_END != 0x00FFBD00
#error "candidate window differs from reviewed linked layout"
#endif
''')
        self.assertEqual(r.returncode, 0, r.stderr)


if __name__ == '__main__':
    unittest.main(verbosity=2)
