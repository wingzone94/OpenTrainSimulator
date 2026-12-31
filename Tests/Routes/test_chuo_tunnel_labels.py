#!/usr/bin/env python3
# Regression: both cuts of the same simulated corridor must use the
# same ordered names for the two previously distinguished tunnel assets.
from pathlib import Path
import re, sys
root=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[2]
s=(root/'Source/OTGame/Private/Drive/CityTunnels.inl').read_text()
def names(route):
    return [n for n in re.findall(r'BranchRoute::'+route+r',\d+,\d+,"([^"]+)"',s)
            if '大日影' in n or '深沢' in n]
expected=['新深沢第二トンネル','新大日影第二トンネル']
assert names('ChuoEast')==expected, names('ChuoEast')
assert names('ChuoExpress')==expected, names('ChuoExpress')
print('PASS: shared corridor tunnel labels are consistent')
