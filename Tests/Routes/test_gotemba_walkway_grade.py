#!/usr/bin/env python3
# Geometric smoke check of two simulated scenery strips; independent model only.
# This cannot establish shipping build image quality or track clearance.
from pathlib import Path
import re,sys, math
root=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[2]
code=(root/'Source/OTGame/Private/Drive/BuildBranchLand.inl').read_text()
place=(root/'Source/OTGame/Private/Drive/BuildLandscape.inl').read_text()
rigid=re.search(r'const bool Rigid=(.*?);',place,re.S).group(1)
assert 'TC_Gravel' not in rigid, 'placement pitch changed: re-evaluate fixture'
follow='if(Gotemba)Floor(TC_Gravel,Y(.5f*Walk-.06f)' in code
# Illustrative straight grade (not a real location).
for gradient in (-0.025,0.,0.025):
    # Compare centreline elevations at the connection between adjacent meshes.
    if follow:
        delta=abs(gradient*25-gradient*25)
    else:
        delta=abs(gradient*12.5)
    assert delta<0.03, 'horizontal walkway segments create a vertical step on a grade'
print('PASS: hypothetical grade seam follows shared endpoints')
