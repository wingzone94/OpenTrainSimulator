"""Pack the measured buildings and ground sections for the game (offline).
Usage: emit_buildings.py SURVEY_DIR   -> Source/OTGame/Private/Drive/NegishiTown.inl
Survey files come from branch_buildings.py. Lateral zero is the centre between tracks.
"""
import bisect,csv,re,statistics,sys
from pathlib import Path
root=Path(__file__).resolve().parents[2]/'Source/OTGame/Private/Drive'
folder=Path(sys.argv[1])
bores=[(int(a),int(b)) for a,b in re.findall(r'BranchRoute::Negishi,(\d+),(\d+)',(root/'BranchTunnels.inl').read_text())]
sec=[[float(v) if v else None for v in r] for r in list(csv.reader((folder/'sections.csv').open()))[1:]]
hidden=lambda m,pad=25:any(a-pad<=m<=b+pad for a,b in bores)
# Rail head height, metres. DEM10B averages a cutting with its banks and shows
# the street under a viaduct, so the line is drawn between open, level places
# at no more than about 14 per mille and checked against the cab-view video.
# This is an estimate, not a published longitudinal section.
RAIL=[(0,12.4),(1500,13.3),(2639,18.6),(3600,24.),(6100,41.),(6600,40.8),(8000,41.),(10400,13.),(11000,11.),
      (12150,9.4),(12600,5.6),(13300,3.6),(14000,2.6),(14350,4.6),(14600,8.),(14900,5.6),(15500,5.2),(16183,9.),
      (17100,20.),(17300,20.),(18154,11.6),(19000,10.2),(20100,10.2),(21300,9.8),(22100,10.8)]
def rail(m):
    i=max(0,min(len(RAIL)-2,bisect.bisect_right(RAIL,(m,1e9))-1));(a,u),(b,v)=RAIL[i],RAIL[i+1]
    return u+(v-u)*max(0,min(1,(m-a)/(b-a)))
# Ground beside the line relative to the rails: ten columns, smoothed along the line.
cols=[1,2,3,4,5,6,7,8,9,10,11]
raw=[]
for r in sec:
    v=[r[c] for c in cols]
    for i in range(len(v)):
        if v[i] is None:v[i]=next((v[j] for d in range(1,11) for j in (i-d,i+d) if 0<=j<11 and v[j] is not None),rail(r[0]))
    raw.append([x-rail(r[0]) for x in v])
land=[]
for i in range(len(raw)):
    w=raw[max(0,i-2):i+3];land.append([sum(x[c] for x in w)/len(w) for c in range(11)])
rows=[]
for r in list(csv.reader((folder/'ng.csv').open()))[1:]:
    m,s,l,d,h,yaw,base,fill=map(float,r[:8]);near=abs(s)-d/2
    if m<0 or m>22100 or l*d<18:continue
    if near>105 and h<14:continue
    if near<4.2:
        if abs(s)<6 or d>30:continue        # footbridges and halls over the line are drawn by the stations
        s+=(1 if s>0 else -1)*(4.2-near);near=4.2
    if fill<.72:                             # keep the face towards the train, trim the open corner
        cut=d*(1-max(.5,fill));d-=cut;s+=(1 if s<0 else -1)*(cut*.5)
    area=l*d;seed=int(abs(m*37+s*101))
    if h<11.5:kind=(14+seed%3) if area<170 else 0 if h>7.5 and area<420 else 8 if area<420 else 12 if h>7 else 13
    elif h<18:kind=(1 if seed%3 else 2) if d<17 else 9
    elif h<28:kind=(3 if seed%3 else 4) if d<19 else 9
    elif h<39:kind=5 if d<22 and seed%3 else 10
    elif h<62:kind=6 if d<30 and seed%4 else 10
    else:kind=7 if d<34 and seed%2 else 11
    if area>1600 and h<24:kind=13 if h>8 else 12
    rows.append((m,s,l,d,h,yaw,base-rail(m),kind))
rows.sort()
out=['// Project PLATEAU（横浜市、CC BY 4.0）と国土地理院の標高タイルを加工して作成。See Tools/Routes/emit_buildings.py.',
     '// metre, lateral, length, depth, height, base: decimetres. yaw: tenths of a degree.',
     'struct TownBuilding {int m;short lateral,length,depth,height,yaw,base;short kind;};',
     'inline constexpr TownBuilding NegishiTown[]={']
line=[]
for r in rows:
    line.append('{%d,%d,%d,%d,%d,%d,%d,%d}'%(*[round(v*10) for v in r[:5]],round(r[5]*10),round(max(-120,min(600,r[6]*10))),r[7]))
    if len(line)==6:out.append(','.join(line)+',');line=[]
if line:out.append(','.join(line)+',')
out+=['};','// Ground relative to the rail bed at -230,-120,-60,-28,-14,0,14,28,60,120,230 m; decimetres, every 25 m.',
      'inline constexpr short NegishiGround[][11]={']
for i in range(0,len(land),4):out.append(','.join('{'+','.join(str(round(max(-15,min(60,v))*10)) for v in r)+'}' for r in land[i:i+4])+',')
out.append('};')
(root/'NegishiTown.inl').write_text('\n'.join(out)+'\n')
import collections
print('kept',len(rows),'kinds',sorted(collections.Counter(r[7] for r in rows).items()))
per=collections.Counter(int(r[0]//500) for r in rows);print('per 500 m max',max(per.values()),'mean',round(len(rows)/44))
for m in (700,3600,6300,6600,7200,8000,8300,9000,10600,11500,12600,14000,14800,15500,17200,18000,19000):print(m,[round(v,1) for v in land[m//25]],'rail',round(rail(m),1))
for a in range(6300,9800,100):
    q=[round(r[6],1) for r in rows if a<=r[0]<a+100 and -40<r[1]<0];w=[round(r[6],1) for r in rows if a<=r[0]<a+100 and 0<r[1]<40]
    if q or w:print(a,'left base',q[:7],'right base',w[:7],'hidden' if hidden(a+50,0) else '')
