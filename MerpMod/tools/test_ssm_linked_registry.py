"""Regression checks against real linked MerpMod fixtures (no ECU access)."""
import importlib.util
import os
from pathlib import Path
import unittest

ROOT = Path(os.environ['MERPMOD_ROOT'])
SPEC = importlib.util.spec_from_file_location('b7_verify', ROOT / 'tools/verify_ssm_b7.py')
assert SPEC is not None and SPEC.loader is not None
B7 = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(B7)


class LinkedRegistryTests(unittest.TestCase):
    def test_b7_window_matches_actual_linked_registry(self):
        mot = Path(os.environ['SSM_LINKED_FIXTURE'])
        result = B7.verify(mot, Path(str(mot) + '.elf'))
        self.assertIn('linked_registry_verified', result)
        self.assertTrue(result['linked_registry_verified'])


if __name__ == '__main__':
    unittest.main(verbosity=2)
