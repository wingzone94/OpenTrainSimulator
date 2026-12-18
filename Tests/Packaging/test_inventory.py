import tempfile
from pathlib import Path
import unittest
from inventory import inventory


class InventoryTest(unittest.TestCase):
    def test_sizes(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            for name in ['a','b']:
                (root/name).write_bytes(b'123')
            result=inventory(root,'standard')
            self.assertEqual(result['logical_bytes'],6)
            self.assertEqual(result['logical_minus_limit'],6-8*10**9)
            self.assertEqual(list(result['duplicates'].values()),[['a','b']])
            self.assertEqual(inventory(root,'extended')['logical_minus_target'],6-10**10)

    def test_reject_local(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            with self.assertRaises(ValueError):
                inventory(root,'standard')
            (root/'LocalImports').mkdir()
            with self.assertRaises(ValueError):
                inventory(root,'extended')


if __name__=='__main__':
    unittest.main()
