"""JR Musashi-Kosugi stands on a viaduct beside the Shinkansen.

The map tags its platforms as plain ground, so the strips read from it broke the
viaduct off at the station. The through lines get it back here, from 700 m before
the stop to 400 m beyond it. Run after sotokyu.py and land_infill.py, before
fujisawa.py, which copies the strips of "ek".
"""
import re
from pathlib import Path
D=Path(__file__).resolve().parents[2]/'Source/OTGame/Private/Drive';f=D/'SotokyuLand.inl';text=f.read_text()
stops=(D/'SotokyuStops.inl').read_text()
for key,name in(('ek','EbinaKawagoe'),('yk','ShonanKawagoe')):
    at=int(re.search(r'"sk_musashikosugi","武蔵小杉",(\d+)',stops.split(name+'Stops[]={')[1]).group(1))
    a=text.index(f'char cover_{key}[]=');b=text.index(';',a);body=text[a:b]
    s=''.join(re.findall('"([^"]*)"',body));z=[s[i:i+5] for i in range(0,len(s),5)];n=0
    for i in range((at-700)//25,(at+400)//25):
        if z[i][4]!='v':z[i]=z[i][:4]+'v';n+=1
    s=''.join(z);text=text[:a]+f'char cover_{key}[]=\n'+'\n'.join('    "%s"'%s[i:i+110] for i in range(0,len(s),110))+text[b:]
    print(key,at,'raised strips added',n)
f.write_text(text)
