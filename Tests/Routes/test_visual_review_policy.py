#!/usr/bin/env python3
"""Static and abstract fixture checks; no engine or real-world geometry."""
from pathlib import Path
import itertools,re,sys,unittest
root=Path(sys.argv.pop(1)) if len(sys.argv)>1 else Path(__file__).resolve().parents[2]
d=root/'Source/OTGame/Private/Drive'
class Policy(unittest.TestCase):
    def test_deck_expression(self):
        s=(d/'VisualReviewPolicy.h').read_text()
        expr=re.search(r'bool showDeck.*?return (.*?);',s,re.S).group(1)
        expr=expr.replace('&&',' and ').replace('||',' or ').replace('!',' not ')
        for scope,wide,has,clear in itertools.product((False,True),repeat=4):
            result=eval(expr,{'__builtins__':{}},dict(scoped=scope,wideOwn=wide,hasDecor=has,clear=clear))
            if not scope:self.assertEqual(result,has and not wide)
            if not has or (wide and not clear):self.assertFalse(result)
            if scope and has and wide and clear:self.assertTrue(result)
    def test_building_expression(self):
        s=(d/'VisualReviewPolicy.h').read_text()
        expr=re.search(r'bool usePlant.*?return (.*?);',s,re.S).group(1)
        expr=re.sub(r'(?<=[\d.])f\b','',expr).replace('&&',' and ')
        for scope,variant in itertools.product((False,True),(0.,.62,.63,1.)):
            result=eval(expr,{'__builtins__':{}},dict(scoped=scope,variant=variant))
            self.assertEqual(result,scope and variant>.62)
    def test_roof_expression(self):
        s=(d/'VisualReviewPolicy.h').read_text()
        expr=re.search(r'float roofFactor.*?return (.*?);',s,re.S).group(1)
        cond,choices=expr.split('?'); yes,no=choices.split(':')
        clean=lambda z:re.sub(r'(?<=[\d.])f\b','',z)
        for scope,variant in itertools.product((False,True),(0.,.5,1.)):
            result=eval(clean(yes if scope else no),{'__builtins__':{}},{'variant':variant})
            if not scope:self.assertEqual(result,1.)
            self.assertGreaterEqual(result,.84);self.assertLessEqual(result,1.)
    def test_wiring_and_scope(self):
        s=(d/'BuildBranchLand.inl').read_text()
        self.assertIn('!RapidPair && !Old && (!WideOwn || VisualScope)',s)
        self.assertIn('showDeck(VisualScope,WideOwn,HasDecor,Side*Beside>=Side*Edge+6.f)',s)
        self.assertIn('keihin(CorridorId) || CorridorId==BranchKind::TokaidoKansai',s)
        self.assertIn('usePlant(CorridorId==BranchKind::TokaidoKansai,Vary(162))',s)
        self.assertIn("detail(Plot,Side,Channel) : Vary(Channel)",s)
        self.assertIn("(VisualScope || CorridorId==BranchKind::SagamiLine) && !Old",s)
        self.assertIn('roofFactor(CorridorId==BranchKind::TokaidoKansai,Detail(163))',s)
        self.assertIn('else Place(TC_Shed,X,Y(22.3f)',s)
        self.assertIn('#include "VisualReviewPolicy.h"',(d/'OTWorld.cpp').read_text())
if __name__=='__main__':unittest.main()
