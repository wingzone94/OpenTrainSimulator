"""Layout and raster invariants independent of Blender, FreeType and UE."""
import hashlib
import itertools
from pathlib import Path
import sys
import unittest

from check_cabride import png_info,rows
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools'/'RailArt'))
from sign_layout import WIDTH,HEIGHT,STEP,RECTS,rect,mark


class Boards(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        png=png_info(ROOT/'Art/Textures/CarSigns.png')
        if png[:3]!=(WIDTH,HEIGHT,3):
            raise ValueError('unexpected atlas')
        cls.data=list(rows(png,HEIGHT))

    def panel(self,name,page):
        x,y,w,h=rect(name,page)
        return b''.join(row[x*3:(x+w)*3] for row in self.data[y:y+h])

    def test_gutters(self):
        regions=[]
        for k,(x,y,w,h) in RECTS.items():
            for page in range(8 if x<3072 else 1):
                a,b,w,h=rect(k,page)
                self.assertTrue(6<=a and a+w<=WIDTH-6 and 6<=b and b+h<=HEIGHT-6)
                regions.append((a-6,b-6,a+w+6,b+h+6,k,page))
        for a,b in itertools.combinations(regions,2):
            self.assertFalse(a[0]<b[2] and b[0]<a[2] and a[1]<b[3] and b[1]<a[3],(a,b))

    def test_ink(self):
        for name in RECTS:
            panels=[self.panel(name,page) for page in range(8)]
            expected=7 if name=='train113' else 8 if rect(name)[0]<3072 else 1
            self.assertEqual(len({hashlib.sha256(b).digest() for b in panels}),expected,name)
            if name=='train113':
                # Narita and Katsuura have different services ending with the same 61.
                self.assertEqual(panels[1],panels[7])
            for b in panels:
                self.assertGreater(max(b)-min(b),122,name)
                self.assertGreater(len(set(b)),35,name)
        self.assertEqual(self.panel('side113',0),self.panel('zushi',0))
        self.assertNotEqual(self.panel('side113',0),self.panel('curtain',0))
        self.assertNotEqual(self.panel('route113',0),self.panel('zushi',0))

    def test_dynamic_windows(self):
        # The same offsets are implemented with normalized coordinates in UE.
        x,y,w,h=rect('curtain')
        for i,k in enumerate(('route113','side113','zushi')):
            self.assertEqual(rect(k),(x+1792,y+(i+3)*STEP,w,h))
        for key in ('line217','unit','set235','set113'):
            self.assertTrue(rect(key)[1]+rect(key)[3]<.5*HEIGHT)
        for page in (-1,8):
            with self.assertRaises(ValueError):
                rect('run',page)

    def test_orientation(self):
        class Dummy:
            def face(self,pts,mat,uv):
                self.p=pts
                self.tex=uv
        for axis,side in [('x',1),('y',1),('y',-1)]:
            m=Dummy()
            mark(m,'rapid',(10,1,3.4),1.25,.2,axis,side,-.025)
            a,b,c,d=m.p
            self.assertGreater(b[2],a[2])
            self.assertGreater(m.tex[1][1],m.tex[0][1])
            self.assertGreater(m.tex[2][0],m.tex[1][0])
            if axis=='x':
                self.assertGreater(a[1],d[1])
            else:
                self.assertGreater((d[0]-a[0])*side,0)
        self.assertLess(rect('rapid')[0]+rect('rapid')[2],.313*WIDTH)


if __name__=='__main__':
    unittest.main()
