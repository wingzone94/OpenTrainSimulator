"""Raster and station semantics of the two-direction JO platform atlas."""
from pathlib import Path
import csv
import re
import unittest
from check_cabride import png_info,rows

ROOT=Path(__file__).resolve().parents[2]

class PlatformPanels(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        png=png_info(ROOT/'Art/Textures/PlatformPanels.png')
        if png[:3]!=(4096,4096,3):
            raise ValueError('Expected a 4K opaque atlas')
        cls.data=list(rows(png,4096))
        with (ROOT/'Tools/RailArt/jo_panels.csv').open(encoding='utf8') as f:
            cls.stations=list(csv.DictReader(f))

    def row(self,slot,y):
        i=(slot%4*1024+16)*3
        r=self.data[slot//4*256+8+y]
        return r[i-48:i],r[i:i+2976],r[i+2976:i+3024]

    def test_register(self):
        self.assertEqual(len(self.stations),32)
        numbers=(ROOT/'Source/OTGame/Private/Drive/StationNumbers.h').read_text()
        tabs=dict(re.findall(r'\{"([^"]+)","([A-Z]{3})"\}',numbers))
        self.assertEqual(len(tabs),8)
        self.assertEqual(tabs.get('川崎'),'KWS')
        for n,r in zip([*range(1,29),33,35,36,37],self.stations):
            self.assertEqual(r['code'],f'JO{n:02d}')
            self.assertTrue(all(r[key] for key in ('ja','kana','en','zh','ko','photo')))
            self.assertEqual(r['js']=='1',6<=n<=16)
            self.assertEqual(tabs.get(r['ja'],''),r['hub'])
            self.assertIn('{"%s","%s"}'%(r['code'],r['ja']),numbers)

    def test_arrows_and_hubs(self):
        def rgb(i,x,y):return tuple(self.row(i,y)[1][x*3:x*3+3])
        def green(i,x,y):
            r,g,b=rgb(i,x,y)
            return g>r*1.37 and g>b*1.35
        def blue(i,x,y):
            r,g,b=rgb(i,x,y)
            return b>r*2 and b>g*1.55
        for i,r in enumerate(self.stations):
            for s in (i,i+32):
                self.assertTrue(blue(s,495,171 if r['shape']=='chiba' else 141))
                if r['shape']=='normal':
                    self.assertEqual(green(s,6,157),s<32)
                    self.assertEqual(green(s,985,157),s>=32)
                if r['shape']=='both':
                    self.assertFalse(green(s,6,157) or green(s,985,157))
                # Hub tabs have a dark field above the route patch, fully
                # inside the face and unaffected by the direction of travel.
                black=sum(max(rgb(s,x,16))<90 for x in range(25,337))
                self.assertEqual(black>22,bool(r['hub']),(s,black))
                for y in (0,10,82,124,169,195,239):
                    a,b,c=self.row(s,y)
                    self.assertEqual(a,b[:3]*16)
                    self.assertEqual(c,b[-3:]*16)
            # Text is never mirrored on a reverse face.
            for y in (36,61,99):
                self.assertEqual(self.row(i,y)[1],self.row(i+32,y)[1])
        self.assertTrue(blue(14,285,193) or blue(14,294,205))
        for i in (14,46):
            # Leave white space between the lower branch and Musashi-Kosugi.
            self.assertGreater(min(rgb(i,x,y)[0] for x in range(337,355) for y in range(193,228)),215)
        self.assertTrue(green(15,699,120) and green(15,699,202))

if __name__=='__main__':unittest.main()
