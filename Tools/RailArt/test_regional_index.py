import unittest
from regional_index import merge_partial

class TestIndex(unittest.TestCase):
    def test_scoped(self):
        before = dict(palette=[1],stock={'T3000':1,'T3000R':2},meshes={'Other':3},extra=4)
        after = dict(palette=[1],stock={'T3000':5,'T3000R':6},meshes={'MeetT3000R_End':7})
        merged = merge_partial(before,after)
        self.assertEqual(merged['stock'],{'T3000':1,'T3000R':6})
        self.assertEqual(merged['meshes'],{'Other':3,'MeetT3000R_End':7})
        self.assertEqual(merged['extra'],4)
        self.assertEqual(before['meshes'],{'Other':3})
        after['meshes']={'RSO_B3P05_End':8}
        self.assertEqual(merge_partial(before,after)['stock'],before['stock'])
        after['palette']=[2]
        with self.assertRaises(ValueError):
            merge_partial(before,after)
if __name__=='__main__':
    unittest.main()
