"""Geometry checks in local metres without launching Blender or the game."""
from pathlib import Path
import sys,unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tools/RailArt'))
from saikyo import Body,portals,lettering,TINT
from palette import PALETTE

class Saikyo(unittest.TestCase):
    def test_lod_and_envelope(self):
        for role in ('Front','Rear','Coach'):
            previous=10**6
            for lod in (0,1,2):
                m=Body(role,lod)
                xyz=[p for _,ps,*_ in m.faces for p in ps]
                faces={section for section,*_ in m.faces}
                mats={key for _,_,key,_,_ in m.faces}
                self.assertLess(len(m.faces),previous)
                previous=len(m.faces)
                self.assertEqual(len(m.doors),4)
                self.assertEqual(tuple(sorted(m.doors)),portals(m.cab))
                self.assertEqual(len([s for s in faces if s.startswith('passenger door ')]),4)
                self.assertEqual(m.cab,'crew door and corner window' in faces)
                self.assertEqual(m.cab,'tapered jade front panel and polished sill' in faces)
                self.assertEqual(m.front,'ledwhite' in mats if lod else ('marker' in mats))
                self.assertIn('jade',mats)
                self.assertTrue(all(TINT.get(i,(i,))[0] in PALETTE for i in mats))
                self.assertTrue(all(len(pts)==len(set(pts)) for _,pts,*_ in m.faces))
                self.assertAlmostEqual(m.tip-m.a,19.57 if m.cab else 19.50)
                self.assertAlmostEqual(max(abs(x) for x,y,z in xyz),10.)
                self.assertLessEqual(max(abs(y) for x,y,z in xyz),1.475001)
                if lod<2:self.assertAlmostEqual(max(abs(y) for x,y,z in xyz),1.475)
    def test_display(self):
        table=lettering()
        for c in '各駅停車埼京線10ID-':
            width,rows=table[c]
            self.assertTrue(0<max(rows)<1<<width)
if __name__=='__main__':unittest.main()
