"""Regression checks on the light and screen carriers before FBX export."""
import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'Tools'/'RailArt'))
from bullet_profile import Nose


class BulletTests(unittest.TestCase):
    def test_clearance_and_profile(self):
        for supreme in (False, True):
            p=Nose(supreme)
            for lod in range(3):
                cuts=list(p.cuts(lod))
                self.assertIn(13.675,cuts)
                self.assertEqual(sorted(set(cuts)),cuts)
                self.assertTrue(set(p.xs).issubset(cuts))
            for k in range(1001):
                x=-13.505+27.18*k/1000.
                w,base,crown,edge,sill=p.sample(x)
                self.assertTrue(.04<=w<=1.68001)
                self.assertTrue(.299<base<sill<edge<crown<=3.60001)
                s=p.section(x)
                self.assertTrue(all(0.<z<=3.60001 for y,z in s))
                self.assertEqual(sorted(set(y for y,z in s[:10])),[y for y,z in s[:10]])
                for u in (0,.27,.5,.9,1.):
                    _,a,h=p.upper(x,u)
                    _,b,g=p.upper(x,-u)
                    self.assertAlmostEqual(a,-b)
                    self.assertAlmostEqual(h,g)
                    self.assertGreater(h,base)

    def test_sides_are_distinct(self):
        a,s=Nose(False),Nose(True)
        self.assertEqual(a.sample(3.5),s.sample(3.5))
        self.assertGreater(s.sample(12.81)[0],a.sample(12.81)[0])
        self.assertGreater(s.upper(10,.9)[2],a.upper(10,.9)[2])
        for p in (a,s):
            self.assertGreater(p.upper(7.9,0)[2],p.upper(9.4,0)[2])
            self.assertGreater(p.upper(12.8,.8)[2],1.4)


if __name__=='__main__':
    unittest.main()
