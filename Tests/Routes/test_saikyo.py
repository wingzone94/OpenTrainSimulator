"""Geometry checks in local metres without launching Blender or the game."""
from pathlib import Path
import math,sys,unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tools/RailArt'))
from saikyo import Body,portals,lettering,TINT,coach_uv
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
                self.assertAlmostEqual(max(abs(y) for x,y,z in xyz),1.475)
                self.assertAlmostEqual(max(z for x,y,z in xyz),4.0115)
    def test_both_sides_all_distances(self):
        for role in ('Front','Rear','Coach'):
            for lod in range(3):
                m=Body(role,lod)
                self.assertEqual(m.doors,(-7.41,-2.47,2.47,6.08 if m.cab else 7.41))
                for side in (-1,1):
                    with self.subTest(role=role,lod=lod,side=side):
                        def spans(part,key):
                            return sorted((round(min(x for x,y,z in pts),4),round(max(x for x,y,z in pts),4))
                                          for section,pts,mat,_,_ in m.faces if section==part and mat==key
                                          and all(y*side>1.4 for x,y,z in pts))
                        pairs=spans('asymmetric double sash','sideGlass')
                        self.assertEqual(len(pairs),2 if m.cab else 3)
                        self.assertEqual(len(spans('short cab-end single sash','sideGlass')),int(m.cab))
                        self.assertEqual(len(spans('end single sash','sideGlass')),1 if m.cab else 2)
                        self.assertEqual(spans('one central side destination display','blackglass'),[(-.2865,.2865)])
                        self.assertEqual(len(spans('crew door and corner window','jade')),int(m.cab))
                        for a,b in pairs:self.assertAlmostEqual(b-a,2.036,places=3)
                        for i,x in enumerate(m.doors,1):
                            section=f'passenger door {i}'
                            leaves=spans(section,'jade')
                            self.assertEqual(len(leaves),2)
                            self.assertEqual(len(spans(section,'sideGlass')),2)
                            self.assertLess(leaves[0][1],x)
                            self.assertGreater(leaves[1][0],x)
                            self.assertLess(leaves[1][0]-leaves[0][1],.03)
                            self.assertAlmostEqual(leaves[0][0]+leaves[1][1],2*x,places=3)
                ac=[x for part,pts,*_ in m.faces if part=='rooftop climate unit' for x,y,z in pts]
                self.assertAlmostEqual((max(ac)+min(ac))/2,-.804 if m.cab else 0.,delta=.01)
    def test_cab_fairing(self):
        from saikyo import BLACK,FRP_BOTTOM,FRP_BROW,wind
        for role in ('Front','Rear','Coach'):
            for lod in range(3):
                m=Body(role,lod)
                cheeks=[p for name,pts,k,_,smooth in m.faces if k=='fibreglass' and smooth for p in pts]
                if not m.cab:
                    self.assertFalse(cheeks)
                    continue
                self.assertAlmostEqual(min(z for x,y,z in cheeks),FRP_BOTTOM)
                self.assertAlmostEqual(max(z for x,y,z in cheeks),FRP_BROW)
                self.assertEqual(min(z for _,pts,k,*_ in m.faces if k=='jade' for x,y,z in pts if x>9.33),FRP_BOTTOM)
                for sign in (-1,1):
                    side=[(x,z) for x,y,z in cheeks if sign*y>0]
                    self.assertAlmostEqual(min(x for x,z in side),m.b)
                    self.assertGreater(max(x for x,z in side if z<1.81)-m.b,.46)
                    # Compare the shoulder above the same lateral station as
                    # the top of the green band. The visor turns inward from
                    # 1.141 to .883 m, so its innermost point is not the
                    # outboard shoulder. Interpolate even on the coarse LOD.
                    brow=sorted(set((abs(y),x) for x,y,z in cheeks
                                    if sign*y>0 and abs(z-FRP_BROW)<1.e-8))
                    station=dict(BLACK)[1.817]
                    segment=next(((a,x,b,y) for (a,x),(b,y) in zip(brow,brow[1:])
                                  if a<=station<b),None)
                    self.assertIsNotNone(segment)
                    a,x,b,y=segment
                    shoulder=x+(station-a)*(y-x)/(b-a)-m.b
                    self.assertGreater(shoulder,.22)
                    self.assertLess(shoulder,.27)
                    # Check the inboard lip separately. It must follow the
                    # new glazing, exactly 14 mm forward of the visor surface.
                    self.assertAlmostEqual(brow[0][0],dict(BLACK)[FRP_BROW])
                    self.assertAlmostEqual(brow[0][1]-wind(brow[0][0],FRP_BROW)[0],.014)
                    self.assertGreater(brow[0][1]-m.b,.30)
                    self.assertLess(brow[0][1]-m.b,.34)
                    self.assertTrue(all(x>=m.b and x<=m.tip+.001 for x,z in side))
    def test_actual_actor_conversion(self):
        class Receiver:
            def __init__(self):self.records=[]
            def face(self,pts,material,*,tex,ao,smooth):
                self.records.append((self.part,material,ao,pts,tex,smooth))
        for role in ('Front','Rear','Coach'):
            m=Body(role,0)
            target=Receiver()
            m.send(target)
            self.assertEqual(len(m.faces),len(target.records))
            for source,(part,mat,col,pts,tex,smooth) in zip(m.faces,target.records):
                section,poly,_,_,soft=source
                self.assertEqual((part,smooth),(section,soft))
                self.assertEqual(pts,[(x,-y,z) for x,y,z in reversed(poly)])
                # Vertex order and UV order must reverse together or the window
                # and door detail on the nose will be visibly mirrored.
                self.assertEqual(len(tex),len(pts))
                self.assertEqual(tex,coach_uv(poly)[::-1])
                self.assertTrue(all(math.isfinite(u) and math.isfinite(v) for u,v in tex))
                self.assertIn(mat,PALETTE)
                if part.startswith('passenger door ') and mat=='turq':
                    self.assertEqual(col[0][0:3],TINT['jade'][1] if col[0][0]>.1 else TINT['jadeEdge'][1])
    def test_display(self):
        table=lettering()
        for c in '各駅停車埼京線10ID-':
            width,rows=table[c]
            self.assertTrue(0<max(rows)<1<<width)
if __name__=='__main__':unittest.main()
