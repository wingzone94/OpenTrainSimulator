"""Check the final UE mesh bounds against the independent presentation datums.
A passing envelope test does not certify the real-world dimensions of a train.
"""
from pathlib import Path
import csv,re,argparse
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('log',type=Path)
p.add_argument('csv',type=Path)
a=p.parse_args()
text=a.log.read_text(errors='replace')
pattern=r'OTArt built Opp(\w+?)_(Front|Rear|Double|Coach|Six|Solo|Suite|Seats|Link) min=X=([^ ]+) Y=([^ ]+) Z=([^ ]+) max=X=([^ ]+) Y=([^ ]+) Z=([^ ]+) lods=(\d+)'
matches=re.findall(pattern,text)
types=(Path(__file__).resolve().parents[2]/'Source/OTGame/Private/Drive/TrafficPlan.h').read_text()
expected=dict(re.findall(r'\{"(\w+)","[^"]+",(\d+),',types.split('constexpr Series Types[]={',1)[1].split('};',1)[0]))
gear=re.findall(r'OTArt built OppRoof_(\w+) min=.*? lods=(\d+)',text)
if (len(matches)!=93 or len(set(x[:2] for x in matches))!=93 or
        set(x[0] for x in matches)!=expected.keys() or len(expected)!=28 or
        'OTArt imported 98 meshes' not in text):
    raise SystemExit(f'Incomplete readback {len(matches)}/93 bodies, {len(gear)}/5 roof assemblies')
if len(gear)!=5 or {name for name,n in gear if n=='3'}!={'Single','Diamond','FoldSingle','FoldDiamond','ExpressArm'}:
    raise SystemExit('Incomplete collector LODs')
bad=[]
with a.csv.open('w',encoding='utf-8-sig',newline='') as f:
    w=csv.writer(f)
    w.writerow(['形式ID','部位','仮想連結面間mm','後端mm','前端mm','全要素幅mm','下端mm','上端mm','LOD数','前後干渉検査'])
    for train,part,x0,y0,z0,x1,y1,z1,lods in matches:
        lead=part in ('Front','Rear','Link')
        size=(18000 if train=='Keikyu1000' else
              (21670 if lead else 21300) if train=='285' else
              (21430 if lead else 20500) if train=='E259' else 21300 if train=='373' else
              (27350 if lead else 25000) if train in ('N700A','N700S') else
              {'Metro05':20270,'Metro07':20070,'Metro15000':20520}.get(train,20000) if lead else 20000)
        left,right=round(float(x0)*10,2),round(float(x1)*10,2)
        valid=int(lods)==3 and abs(-left-size/2)<122 and abs(right-size/2)<122
        if not valid:bad.append((train,part,left,right,size))
        w.writerow([train,part,size,left,right,round((float(y1)-float(y0))*10,2),round(float(z0)*10,2),round(float(z1)*10,2),lods,'PASS' if valid else 'FAIL'])
if bad:raise SystemExit(str(bad))
print('PASS 93 bodies and 5 roof assemblies x 3 LOD, 28 series, longitudinal envelope only')
