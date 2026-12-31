#!/usr/bin/env python3
# Illustrative game-model-only transverse clearance; no route measurement.
# This test does NOT calculate curved mesh placement or the in-game train sweep.
from pathlib import Path
import re, sys
root=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[2]
mesh=(root/'Tools/RailArt/tama.py').read_text()
code=(root/'Source/OTGame/Private/Drive/BuildBranchLand.inl').read_text()
model=re.search(r'y=([0-9.]+)\+s\*([0-9.]+)',mesh)
assert model, 'model anchor changed; revisit the check'
mid,half=map(float,model.groups())
m=re.search(r'if\(TsurumiRiver[^\n]*?Chord\(TC_TamaTruss,A,B,([^,]+),([^,]+),',code)
assert m, 'placement changed; revisit the check'
# Hypothetical straight, ordinary game two-track segment only.
origin=2.0
def transform(expr):
    if expr=='Centre': return origin
    if expr=='Centre-2.': return origin-2.0
    raise AssertionError('unexpected origin: '+expr)
for anchor in (transform(m[1]),transform(m[2])):
    # The visual mesh end-post half-width is .244. The post must not
    # occupy either rail centre. More demanding train envelopes need rendering.
    for post in (anchor+mid-half,anchor+mid+half):
        assert all(abs(post-rail)>1.0 for rail in (0.,4.)), 'post encroaches on illustrative game rail envelope'
print('PASS: straight two-track game mesh anchor sanity check')
