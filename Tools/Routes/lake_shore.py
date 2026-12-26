import sys,math,json
sys.path.insert(0,'Tools/Routes')
from nfetch import merc,lines
from branch_land import observe
from land_append import position
from pathlib import Path
from functools import lru_cache
@lru_cache(None)
def tile(x,y):
    f=Path('map')/f'{x}_{y}'
    return observe(f)[1].load() if f.exists() else None
code,sign,far=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
parts=lines[code][2];at=position(parts);end=parts[-1][1]
row=[]
for m in range(0,int(end),100):
    ds=[]
    for d in range(20,far,20):
        a,b=merc(at(m,sign*d));x,y=int(a*.5),int(b*.5);t=tile(x,y)
        ds.append(None if t is None else bool(t[int(512*(a-2*x)),int(512*(b-2*y))]))
    first=next((20+20*i for i in range(len(ds)-10) if all(ds[i:i+10])),0)
    row.append((m,first,sum(v is None for v in ds)))
for i in range(0,len(row),20):print(row[i][0]/1000,[r[1] for r in row[i:i+20]],max(r[2] for r in row[i:i+20]))
if len(sys.argv)>4:
    v=[min(255,r[1]//10) for r in row]
    # Pools and river mouths are not the lake; close short gaps in the shore.
    v=[x if x and sum(1 for y in v[max(0,i-4):i+5] if y)>=6 else 0 for i,x in enumerate(v)]
    v=[sorted(v[max(0,i-1):i+2])[len(v[max(0,i-1):i+2])//2] if x else 0 for i,x in enumerate(v)]
    t=['// Distance from the Kosei line to the shore of Lake Biwa on its right, tens of','// metres every 100 m, 0 where there is none. OpenStreetMap water (ODbL).','inline constexpr unsigned char LakeShore[]={']
    t+=['    '+','.join(map(str,v[i:i+25]))+',' for i in range(0,len(v),25)]+['};']
    open(sys.argv[4],'w').write('\n'.join(t)+'\n');print(len(v),min(x for x in v if x))
