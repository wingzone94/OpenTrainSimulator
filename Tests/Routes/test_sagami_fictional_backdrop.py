#!/usr/bin/env python3
"""Abstract fictional visual scenery test. No route/track data or coordinates."""
from pathlib import Path
import itertools,re,sys,unittest
root=Path(sys.argv.pop(1)) if len(sys.argv)>1 else Path(__file__).resolve().parents[2]
d=root/'Source/OTGame/Private/Drive'
class Backdrop(unittest.TestCase):
    def test_scope_and_exclusions(self):
        h=(d/'FictionalBackdropPolicy.h').read_text()
        x=re.search(r'bool eligible.*?return (.*?);',h,re.S).group(1)
        expr=re.sub(r'(?<=[\d.])f\b','',x).replace('&&',' and ')
        keys=('enabled','scoped','noDeck','openPlot','space','noLane')
        for bits in itertools.product((False,True),repeat=len(keys)):
            for variant in (0.,.65,.66,1.):
                value=eval(expr,{'__builtins__':{}},dict(zip(keys,bits))|{'variant':variant})
                self.assertEqual(value,all(bits) and variant>.65)
    def test_decorative_wiring(self):
        txt=(d/'BuildBranchLand.inl').read_text()
        self.assertIn('OTFictionalRailBackdrop',txt)
        self.assertIn('CorridorId==BranchKind::SagamiLine',txt)
        self.assertIn('!HasDecor && !NgDeck',txt)
        self.assertIn('!NearPlatform && !AtStation && !Elevated && !Banked',txt)
        self.assertIn('BranchLine.lane(M,Side>0,0)<=0.',txt)
        self.assertIn('if(Fictional)',txt)
        block=txt.split('if(Fictional){',1)[1].split('}else Place(TC_Shed',1)[0]
        self.assertIn('Chord(TC_TokyoDeck',block)
        self.assertIn('Place(TC_TokyoPier',block)
        self.assertNotIn('RunRail',block)
        world=(d/'OTWorld.cpp').read_text()
        self.assertIn('#include "FictionalBackdropPolicy.h"',world)
        self.assertIn('Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision)',world)
        self.assertIn('Comp->SetCanEverAffectNavigation(false)',world)
if __name__=='__main__':unittest.main()
