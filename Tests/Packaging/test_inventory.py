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
            self.assertEqual(result['logical_minus_limit'],6-12*10**9)
            self.assertEqual(list(result['duplicates'].values()),[['a','b']])
            self.assertEqual(inventory(root,'extended')['logical_minus_target'],6-12*10**9)
            self.assertEqual(inventory(root,'short')['logical_minus_limit'],6-5*10**9)
            self.assertEqual(inventory(root,'extended')['maximum_bytes'],16*10**9)
            self.assertEqual(result['recommended_bytes'],8*10**9)
            self.assertFalse(result['limit_exceeded'])

    def test_hardlinks(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)/'candidate'
            root.mkdir()
            src=root/'asset'
            src.write_bytes(b'1234')
            (root/'other').hardlink_to(src)
            result=inventory(root,'standard')
            self.assertEqual(result['allocated_bytes'],result['files'][0]['allocated'])
            self.assertEqual(result['logical_bytes'],8)
            (root.parent/'outside').hardlink_to(src)
            with self.assertRaises(ValueError):
                inventory(root,'standard')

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
