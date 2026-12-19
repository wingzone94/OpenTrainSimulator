"""Check the paired E235 fascia arcs from the geometry fed into Blender.
This tests the chosen profile and assembly; it is not a real-car measurement.
"""
from pathlib import Path
import json,math,sys,unittest
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/RailArt'))
import commuter_rim as rim
TOP=json.loads((ROOT/'Tools/RailArt/stock.json').read_text())['E235']['roof']

class Mask:
    def __init__(self,lod):
        self.m=self
        self.z=TOP
        self.lod=lod
        self.faces=[]
    def face(self,vertices,material,smooth=True):
        self.faces.append((vertices,material))
    def pos(self,y,z,depth):
        return (-.024*(z-1.96)+depth,y,z)

class MouldedRim(unittest.TestCase):
    def test_symmetry(self):
        for lod in range(3):
            for p in rim.profiles(TOP,lod):
                for (y,z),(q,h) in zip(p,p[::-1]):
                    self.assertAlmostEqual(y,-q,places=9)
                    self.assertAlmostEqual(z,h,places=9)
                self.assertTrue(all(a[0]<b[0] for a,b in zip(p,p[1:])))
                self.assertAlmostEqual(p[-1][1],rim.SPRING)
                self.assertAlmostEqual(p[0][1],rim.SPRING)

    def test_width_and_shoulders(self):
        for lod in range(3):
            outer,_,_,inner=rim.profiles(TOP,lod)
            self.assertAlmostEqual(outer[0][0],-rim.HALF)
            self.assertAlmostEqual(outer[-1][0],rim.HALF)
            self.assertAlmostEqual(max(z for y,z in outer),TOP)
            for a,b in zip(outer,inner):
                self.assertAlmostEqual(math.hypot(a[0]-b[0],a[1]-b[1]),rim.RIM,places=8)
            limit=(.00027,.001,.004)[lod]
            C=rim.HALF-TOP+rim.SPRING
            for a,b in zip(outer,outer[1:]):
                y=(a[0]+b[0])*.5;z=(a[1]+b[1])*.5
                d=math.hypot(max(0.,abs(y)-C),z-rim.SPRING)
                self.assertLess((TOP-rim.SPRING)-d,limit)

    def test_bezel_winding_and_span(self):
        for lod in range(3):
            sheet=Mask(lod)
            outside=rim.moulding(sheet)
            self.assertEqual(len(sheet.faces),4*(len(outside)-1))
            for pts,material in sheet.faces:
                self.assertIn(material,('azure','ink'))
                self.assertEqual(len(pts),len(set(pts)))
                area=sum(a[1]*b[2]-a[2]*b[1] for a,b in zip(pts,pts[1:]+[pts[0]]))
                self.assertGreater(area,1.e-7)

    def test_vertical_rim_continues_around_both_lower_corners(self):
        for lod in range(3):
            sheet=Mask(lod)
            rim.stiles(sheet)
            pts=set(p for quad,_ in sheet.faces for p in quad)
            for pad,depth in zip(rim.STEPS,rim.LIP):
                for sign in (-1,1):
                    self.assertIn(sheet.pos(sign*(rim.HALF-pad),rim.SPRING,depth),pts)
            for x,y,z in pts:
                self.assertIn((x,-y,z),pts)

if __name__=='__main__':unittest.main()
