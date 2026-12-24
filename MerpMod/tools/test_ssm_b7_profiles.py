"""Compiler-backed B7 profile regression tests; no ECU access.

Set MERPMOD_ROOT to the integrated MerpMod source tree. GNUSH_ROOT optionally
selects the GNU SH toolchain. All mutated profiles below are TEST FIXTURES,
not validated profiles for another ECU.
"""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class ProfileTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(os.environ['MERPMOD_ROOT'])
        cls.tc = Path(os.environ.get('GNUSH_ROOT',
            'C:/Program Files (x86)/Renesas/Hew/Tools/KPIT/GNUSH-ELF/v13.01/sh-elf'))

    def compile_profile(self, overrides='', enabled=True, reader_target=None):
        source = '#include "EcuHacks.h"\n' + overrides
        source += '\n#include "SsmB7Write.h"\n'
        if not enabled:
            source += '\n#if SSM_B7_WRITE\n#error "unexpected B7 opt-in"\n#endif\n'
        with tempfile.TemporaryDirectory(prefix='b7-profile-') as directory:
            probe = Path(directory) / 'probe.c'
            probe.write_text(source)
            if reader_target is not None:
                (Path(directory) / 'SsmExtendedReadTarget.h').write_text(reader_target)
            env = dict(os.environ)
            env['PATH'] = str(self.tc / 'bin') + os.pathsep + str(
                self.tc / 'libexec/gcc/sh-elf/4.7-GNUSH_v13.01') + os.pathsep + env['PATH']
            cmd = [str(self.tc / 'bin/sh-elf-gcc.exe'), '-x', 'c', '-m2e', '-mb',
                   '-mrenesas', '-mieee', '-nostdinc', '-fsyntax-only',
                   '-D_TARGET_HEADER_=A2TB000N.h']
            # The fixture folder comes first so that its header hides the real one.
            for include in (Path(directory), self.tc / 'sh-elf/sh-elf/optlibinc',
                            self.tc / 'sh-elf/lib/gcc/sh-elf/4.7-GNUSH_v13.01/optlibinc',
                            self.root / 'include', self.root / 'Targets/A2TB000N'):
                cmd.extend(['-I', str(include)])
            return subprocess.run(cmd + [str(probe)], env=env, capture_output=True, text=True)

    def test_a2tb_profile_compiles(self):
        result = self.compile_profile()
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_unvalidated_profile_rejected(self):
        result = self.compile_profile('#undef SSM_B7_TARGET_VALIDATED\n')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('validated target profile', result.stderr)

    def test_feature_off_ignores_unvalidated_profile(self):
        result = self.compile_profile(
            '#undef SSM_B7_TARGET_VALIDATED\n#undef SSM_B7_WRITE\n#define SSM_B7_WRITE 0\n',
            enabled=False)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_invalid_profiles_rejected(self):
        cases = (
            ('SSM_B7_ROM_START', '0xEFB02', 'ROM placement'),
            ('SSM_B7_ROM_LIMIT', '0xEFB04', 'ROM placement'),
            ('SSM_B7_DISPATCH_PTR', '0x93F4E', 'ROM placement'),
            ('SSM_B7_RECV', '0x96843', 'helper addresses'),
            ('SSM_B7_TX_COUNT', '0xFFFFAAB9', 'aligned TX-count'),
            ('SSM_B7_RX_STAGING', '0xFFFFBFFF', 'RAM bounds'),
            ('SSM_B7_TX_BUFFER', '0xFFFFB200', 'overlap'),
            ('SSM_B7_WINDOW_START', '0x00FFB123', 'negative'),
            ('SSM_B7_WINDOW_END', '0x00FFBF91', 'reserved RAM-hole'),
            ('DYN_RAMTUNING', '0', 'requires DYN_RAMTUNING'),
            ('RAM_PERSIST', '0', 'requires DYN_RAMTUNING'),
        )
        for name, value, diagnostic in cases:
            with self.subTest(name=name):
                result = self.compile_profile('#undef ' + name + '\n#define ' + name + ' ' + value + '\n')
                self.assertNotEqual(result.returncode, 0, name + ' accepted')
                self.assertIn(diagnostic, result.stderr)

    def test_incomplete_profile_rejected(self):
        result = self.compile_profile('#undef SSM_B7_SEND\n')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('profile is incomplete', result.stderr)

    def test_rom_relocation_fixture_compiles(self):
        # Synthetic relocation only: does not claim free space in a real ROM.
        result = self.compile_profile('#undef SSM_B7_ROM_START\n#define SSM_B7_ROM_START 0xEFC00\n')
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_unsupported_target_defaults_off(self):
        # Re-evaluate Switch.h without the A2TB capability declaration.
        result = self.compile_profile(
            '#undef SSM_B7_TARGET_VALIDATED\n#undef SSM_B7_WRITE\n#include "Switch.h"\n',
            enabled=False)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_unsupported_reader_defaults_off(self):
        result = self.compile_profile(
            '#undef SSM_EXTENDED_READ\n#include "Switch.h"\n#include "SsmExtendedRead.h"\n'
            '#if SSM_EXTENDED_READ\n#error "reader unexpectedly enabled without a target profile"\n#endif\n')
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_explicit_port_qualification_build(self):
        result = self.compile_profile(
            '#undef SSM_B7_TARGET_VALIDATED\n#define SSM_PORT_TEST_BUILD 1\n')
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_reader_profile_compiles(self):
        result = self.compile_profile('#include "SsmExtendedRead.h"\n')
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_reader_incomplete_profile_rejected(self):
        header = self.root / 'Targets/A2TB000N/SsmExtendedReadTarget.h'
        lines = [l for l in header.read_text().splitlines() if 'sSsmXrQueue' not in l]
        result = self.compile_profile('#include "SsmExtendedRead.h"\n',
                                      reader_target='\n'.join(lines) + '\n')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('stock SSM helper address is missing', result.stderr)

    def test_zero_helper_rejected(self):
        for helper in ('RECV', 'SEND', 'NRC', 'FINAL', 'TRAILER'):
            with self.subTest(helper=helper):
                result = self.compile_profile(
                    '#undef SSM_B7_' + helper + '\n#define SSM_B7_' + helper + ' 0\n')
                self.assertNotEqual(result.returncode, 0, 'zero ' + helper + ' accepted')
                self.assertIn('helper addresses', result.stderr)


if __name__ == '__main__':
    unittest.main(verbosity=2)
