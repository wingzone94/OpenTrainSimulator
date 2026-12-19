"""Raster and station semantics of the two-direction platform atlas."""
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
        with (ROOT/'Tools/RailArt/station_panels.csv').open(encoding='utf8') as f:
            cls.stations=list(csv.DictReader(f))

    def row(self,slot,y):
        i=(slot%4*1024+16)*3
        r=self.data[slot//4*256+8+y]
        return r[i-48:i],r[i:i+2976],r[i+2976:i+3024]

    def test_register(self):
        self.assertEqual(len(self.stations),32)
        names=(ROOT/'Source/OTGame/Private/Drive/StationNames.h').read_text()
        stops=re.findall(r'^    "([^"]+)",$',names,re.M)
        self.assertEqual(set(self.stations[0]),{'ja','kana','en','zh','ko','shape','photo'})
        for i,r in zip([*range(28),32,34,35,36],self.stations):
            self.assertEqual(r['ja'],stops[i])
            self.assertTrue(all(r.values()))

    def test_arrows_and_text(self):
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
                # Inspect both full gutters above the translations, excluding
                # only the typeset name. The long airport title begins at
                # x=315, so treating x=320 as blank sampled the first kanji.
                half_width={'airport':181,'terminal':136}.get(r['shape'])
                if half_width is None:half_width={2:118,3:145,4:163}[len(r['ja'])]
                margin=496-half_width
                for y in range(7,45):
                    _,line,_=self.row(s,y)
                    self.assertGreater(min(line[:margin*3]),205,(r['ja'],s,y,'left'))
                    edge=496+half_width+1
                    self.assertGreater(min(line[edge*3:]),205,(r['ja'],s,y,'right'))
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
