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
        source = '#include "EcuHacks.h"\n#include "SsmB7Write.h"\n#include "SsmExtendedRead.h"\n'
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

    def test_default_enables_a8_and_b7_without_bench_override(self):
        r = self.compile(assertions='''
#if SSM_EXTENDED_READ != 1 || SSM_B7_WRITE != 1 || SSM_B7_TARGET_VALIDATED != 1
#error "A2UI001L services not enabled by default"
#endif
#ifdef SSM_PORT_TEST_BUILD
#error "default profile must not use the bench override"
#endif
''')
        self.assertEqual(r.returncode, 0, r.stderr)

    def test_explicit_qualification_compiles(self):
        r = self.compile(('SSM_B7_WRITE=1', 'SSM_PORT_TEST_BUILD=1'))
        self.assertEqual(r.returncode, 0, r.stderr)

    def test_explicit_override_can_disable_a8(self):
        r = self.compile(('SSM_EXTENDED_READ=0',), assertions='''
#if SSM_EXTENDED_READ != 0
#error "explicit opt-out was ignored"
#endif
''')
        self.assertEqual(r.returncode, 0, r.stderr)

    def test_explicit_override_can_disable_b7(self):
        r = self.compile(('SSM_B7_WRITE=0',), assertions='''
#if SSM_B7_WRITE != 0
#error "explicit opt-out was ignored"
#endif
''')
        self.assertEqual(r.returncode, 0, r.stderr)

    def test_verified_oem_profile_relations(self):
        r = self.compile(assertions='''
#if sSsmXrReceive != SSM_B7_RECV || sSsmXrQueue != SSM_B7_SEND || \\
    sSsmXrReject != SSM_B7_NRC || sSsmXrFinish != SSM_B7_FINAL || \\
    dSsmXrTrailer != SSM_B7_TRAILER
#error "A8 and B7 disagree about a stock helper"
#endif
#if pSsmXrScratchEnd > SSM_B7_TX_COUNT
#error "A8 scratch RAM reaches the B7 reply count"
#endif
#if pRamHoleStart < 0xFFFFAD50 || pRamHoleEnd >= 0xFFFFBF00
#error "reservation crosses reviewed RAM boundaries"
#endif
#if SSM_B7_WINDOW_START != 0x00FFAEC4 || SSM_B7_WINDOW_END != 0x00FFBF00
#error "candidate window differs from reviewed linked layout"
#endif
''')
        self.assertEqual(r.returncode, 0, r.stderr)


if __name__ == '__main__':
    unittest.main(verbosity=2)
