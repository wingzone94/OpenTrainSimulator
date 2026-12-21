"""Check side spacing against the fixed passenger doors and keep the cab light clear."""
import json
from pathlib import Path
import sys
import unittest
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/RailArt'))
import side_bays

class Bodyside(unittest.TestCase):
    def test_sheets(self):
        db=json.loads((ROOT/'Tools/RailArt/stock.json').read_text())
        for name,(inset,_,_,_,_,_,_) in side_bays.OFFSETS.items():
            row=db[name]
            first=-row['body']/2
            for cab in (False,True):
                doors=row['cabDoors' if cab else 'ordinaryDoors']
                front=first+row['cabLength' if cab else 'body']
                end=front-inset if cab else front
                edges=zip([first]+[x+row['leaf'] for x in doors],
                          [x-row['leaf'] for x in doors]+[end])
                for j,(low,high) in enumerate(edges):
                    if cab and j==len(doors):
                        bays=side_bays.cab_bays(name,front,low)
                        self.assertEqual(bays[-1][1],high)
                        self.assertEqual(bays[0][0],low)
                        self.assertEqual(len(bays[0][2]),int(name=='113'))
                        self.assertGreater(bays[-1][3],bays[1][3]+.2)
                        for left,right,centres,*rest in bays:
                            for centre,width in centres:
                                self.assertGreater(centre-width/2,left)
                                self.assertLess(centre+width/2,right)
                        continue
                    windows=side_bays.saloon_bays(name,cab,j,len(doors),low,high)
                    for k,(x,w,t,r) in enumerate(windows):
                        a=(x+windows[k-1][0])/2 if k else low
                        b=(x+windows[k+1][0])/2 if k+1<len(windows) else high
                        self.assertGreater(x-w/2,a,(name,j,x,w,a))
                        self.assertLess(x+w/2,b,(name,j,x,w,b))
                        self.assertTrue(all(abs(y)<w/2-.051 for y in r))
                    if 0<j<len(doors):
                        if name=='113':
                            self.assertEqual([w[2] for w in windows],[0,2,2,0])
                        elif cab and j==len(doors)-1:
                            self.assertLess(windows[0][1],.86)
                        else:
                            self.assertAlmostEqual(windows[0][1],2.12,delta=.1)
                            self.assertEqual(len(windows[0][3]),2 if name=='E217' else 1)
if __name__=='__main__':
    unittest.main()
