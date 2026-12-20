"""Find candidate grade separations on the existing N02 centreline using
the staged OpenStreetMap transportation layer via OpenFreeMap. One point per
intersected carriageway or railway. Retain a geometric estimate of skew.
The z13 layer cannot establish every road, level crossing or bridge height.
"""
from collections import defaultdict
from pathlib import Path
import csv,math
from navigation_crossings import crossing
from vtiles import vector,paths
from nfetch import merc,lines

def extract():
    # In tile pixel space, north points up and Y increases to the right of
    # an eastbound train. Positive yaw turns toward the train's right.
    cells=defaultdict(list)
    def touched(a,b):
        for i in range(int(min(a[0],b[0])/40),1+int(max(a[0],b[0])/40)):
            for j in range(int(min(a[1],b[1])/40),1+int(max(a[1],b[1])/40)):
                yield i,j
    for key in ('gt','ng','na','un','ab','so','hp'):
        for m,n,a,b in lines[key][2]:
            p,q=[tuple(v*256 for v in merc(z)) for z in (a,b)]
            for ij in touched(p,q):cells[ij].append((key,m,n,p,q))
    hits=set()
    for tile in sorted(Path("map").glob("*_*")):
        tx,ty=map(int,tile.name.split('_'))
        for layer,d,typ,raw,size in vector(tile,{'transportation'}):
            c=d.get('class','')
            if c not in ('service','minor','tertiary','motorway','trunk','primary','secondary','rail','transit'):continue
            kind=d.get('brunnel','-')
            if c in ('rail','transit') and kind=='-':continue
            for coords in paths(raw,size):
                poly=[(tx*512+x,ty*512+y) for x,y in coords]
                for u,v in zip(poly,poly[1:]):
                    for ij in touched(u,v):
                        for code,m,n,a,b in cells.get(ij,()):
                            meet=crossing(a,b,u,v)
                            if not meet:continue
                            t,_,_=meet
                            skew=(math.degrees(math.atan2(v[1]-u[1],v[0]-u[0])-math.atan2(b[1]-a[1],b[0]-a[0])))%180-90
                            if c in ('rail','transit') and abs(skew)>70:continue
                            hits.add((code,round(m+t*(n-m),1),c,kind,round(skew,1)))
    out=sorted(hits)
    print(len(out),'crossings')
    with Path('../transportation.csv').open('w',newline='') as fp:
        w=csv.writer(fp);w.writerow(['key','m','class','brunnel','skew']);w.writerows(out)
    return out

def compile_levels(hits):
    # Road and rail elevations remain visual estimates. Where a rail tag
    # belongs to the intersecting line, do not lower our embankment.
    import re
    import statistics
    drive=Path(__file__).resolve().parents[2]/'Source/OTGame/Private/Drive'
    road=(drive/'RoadCrossings.inl').read_text()
    specs=re.findall(r'\{"(gt|na|ng|un|ab)",([0-9]+)\.,"([^"]+)",true\}',road)
    result=[]
    for code in ('gt','ng','na','un','ab'):
        candidates=[(float(m),c,b,float(a)) for key,m,c,b,a in hits if key==code]
        rows=[]
        for key,value,title in specs:
            if key!=code:continue
            m=int(value)
            near=[(p,b,a)for p,c,b,a in candidates if abs(m-p)<=45 and c in ('trunk','motorway')]
            assert near,(key,m,title)
            # Heavily skewed decks have longer edges. Limit distortion
            # of the proxy, retaining the unsimplified angle in the evidence.
            angle=statistics.median(v[2]for v in near)
            level='RoadOver' if any(v[1]=='bridge' for v in near) else 'RoadUnder'
            rows.append((m,level,angle,True,title))
        for m,c,b,angle in candidates:
            if any(abs(m-r[0])<36 for r in rows):continue
            if b=='bridge' and c in ('rail','transit'):
                op='RailOver'
            elif b=='bridge':op='RoadOver'
            elif b=='tunnel':op='RoadUnder'
            else:continue
            rows.append((round(m),op,angle,False,c))
        for m,op,angle,fast,reason in sorted(rows):
            result.append((code,m,op,round(max(-48,min(48,angle)),1),fast,reason))
    out=['// Approximate intersections from N02, N13, N06 and OSM via OpenFreeMap.',
         '// Regenerate offline with Tools/Routes/crossing_levels.py.',
         'inline constexpr GradeSite GradeSites[]={']
    for key,m,op,a,fast,why in result:
        out.append(f'    {{"{key}",{m},Grade::{op},{a:.1f}f,{str(fast).lower()}}}, // {why}')
    out.append('};')
    assert len(specs)==sum(r[4] for r in result)
    assert ('gt',1845,'RoadOver',39.9,True,'小田原厚木道路') in result
    (drive/'GradeSites.inl').write_text('\n'.join(out)+'\n')
    print('Total',len(result),'separated candidates,',len(specs),'motorway groups')

if __name__=='__main__':
    import sys
    if '--cached' in sys.argv:
        with Path('../transportation.csv').open() as f:
            src=csv.reader(f); next(src); data=list(src)
    else:data=extract()
    compile_levels(data)
