"""Mapped surroundings for the later corridors, replacing provisional classes.
Usage: B=FOLDER land_append.py PROVISIONAL (FOLDER/geo/lines.json, FOLDER/geo/nav/map tiles)
Writes ShinetsuLand.inl, SotokyuLand.inl and the marked tail of GradeSites.inl.
Same sampling and votes as branch_land.py. Centre class: w river, b rail bridge,
v long viaduct, u level crossing. OpenStreetMap (ODbL) via OpenFreeMap.
"""
import bisect,math,sys
from collections import Counter,defaultdict
from pathlib import Path
from nfetch import merc,lines
from vtiles import vector,paths
from branch_land import observe,letters,root
from navigation_crossings import crossing
drive=root/'Source/OTGame/Private/Drive'
SIDES=(-130,-90,-62,-47,-32,-23,-16,-7,0,7,16,23,32,47,62,90,130)
ROADS=('service','minor','tertiary','motorway','trunk','primary','secondary')
KEYS={'st':('st','tk','su','sn','my'),'eo':('eo',),'yo':('yo',),'ek':('ek',),'yk':('yk',)}
CUT={'tk':(0,101400),'su':(101400,142800),'sn':(142800,217200),'my':(217200,292200),'st':(0,292200)}
def position(parts):
    starts=[p[0] for p in parts]
    def at(m,side):
        a,b,p,q=parts[max(0,bisect.bisect_right(starts,m)-1)]
        k=(m-a)/max(1e-6,b-a);lon=p[0]+k*(q[0]-p[0]);lat=p[1]+k*(q[1]-p[1])
        c=math.cos(math.radians(lat));e=(q[0]-p[0])*c;n=q[1]-p[1];l=math.hypot(e,n) or 1
        # Positive side is right of travel: east component n, north component -e.
        return lon+side*n/l/111320/c,lat-side*e/l/111320
    return at
def zone(values):
    if sum(w for _,w in values)>=len(values)*.52:return 'w'
    votes=Counter(t for t,w in values if not w)
    if votes['i']>=2:return 'i'
    if votes['c']>=2:return 'c'
    if votes['r']>=3:return 'r'
    return votes.most_common(1)[0][0] if votes else '.'
def land():
    need=defaultdict(list);seen=defaultdict(list);count={}
    for code in KEYS:
        parts=lines[code][2];at=position(parts);end=parts[-1][1];count[code]=math.ceil(end/25-1e-6)
        for i in range(count[code]):
            for d in (5,12.5,20):
                for side in SIDES:
                    a,b=merc(at(min(end,i*25+d),side));x,y=int(a*.5),int(b*.5)
                    need[x,y].append((code,i,side,int(512*(a-2*x)),int(512*(b-2*y))))
    lost=0
    for (x,y),points in sorted(need.items()):
        f=Path('map')/f'{x}_{y}'
        if not f.exists():lost+=len(points);continue
        a,b,c=(v.load() for v in observe(f))
        for code,i,d,u,v in points:seen[code,i].append((d,letters[a[u,v]],bool(b[u,v]),letters[c[u,v]]))
    print('tiles',len(need),'samples without a tile',lost,flush=True)
    out={}
    for code,n in count.items():
        near=[];mid=[]
        for i in range(n):
            obs=seen[code,i];t=''
            for sign in (-1,1):
                for lo,hi in ((16,48),(61,131)):t+=zone([(l,w) for d,l,w,_ in obs if lo<=sign*d<=hi])
            near.append(t);m=[(w,k) for d,_,w,k in obs if abs(d)<=7]
            water=sum(w for w,_ in m);road=sum(k=='u' for _,k in m);bridge=sum(k=='b' for _,k in m)
            mid.append('w' if water>=3 or water and bridge else 'b' if bridge>=2 else 'u' if road>=2 else '.')
        # A long run of bridge deck is an elevated line, not a row of underpasses.
        i=0
        while i<n:
            j=i
            while j<n and mid[j] in 'bw':j+=1
            if j-i>=6:
                for k in range(i,j):
                    if mid[k]=='b':mid[k]='v'
            i=max(j,i+1)
        # A stream following the track is no crossing of a river.
        i=0
        while i<n:
            j=i
            while j<n and mid[j]=='w':j+=1
            if j-i>16:mid[i:j]=['.']*(j-i)
            i=max(j,i+1)
        # Parallel streets along the line are not level crossings.
        for i in range(n):
            if mid[i]=='u' and any(0<=k<n and mid[k]=='u' for k in (i-2,i+2)):mid[i]='.'
        out[code]=[a+b for a,b in zip(near,mid)]
        print(code,n,'near',Counter(''.join(near)).most_common(),'centre',Counter(mid).most_common(),flush=True)
    return out
def grades(centre):
    cells=defaultdict(list)
    def touched(a,b):
        for i in range(int(min(a[0],b[0])/40),1+int(max(a[0],b[0])/40)):
            for j in range(int(min(a[1],b[1])/40),1+int(max(a[1],b[1])/40)):yield i,j
    for key in KEYS:
        for m,n,a,b in lines[key][2]:
            p,q=[tuple(v*256 for v in merc(z)) for z in (a,b)]
            for ij in touched(p,q):cells[ij].append((key,m,n,p,q))
    hits=set()
    for tile in sorted(Path('map').glob('*_*')):
        tx,ty=map(int,tile.name.split('_'))
        for layer,d,typ,raw,size in vector(tile,{'transportation'}):
            c=d.get('class','');kind=d.get('brunnel','-')
            if c not in ROADS+('rail','transit') or kind=='-':continue
            for coords in paths(raw,size):
                poly=[(tx*512+x,ty*512+y) for x,y in coords]
                for u,v in zip(poly,poly[1:]):
                    for ij in touched(u,v):
                        for code,m,n,a,b in cells.get(ij,()):
                            meet=crossing(a,b,u,v)
                            if not meet:continue
                            skew=(math.degrees(math.atan2(v[1]-u[1],v[0]-u[0])-math.atan2(b[1]-a[1],b[0]-a[0])))%180-90
                            if abs(skew)>62:continue
                            hits.add((code,round(m+meet[0]*(n-m)),c,kind,round(skew,1)))
    rows=[]
    for code in KEYS:
        kept=[];rank={'motorway':0,'trunk':1,'primary':2}
        for m,c,b,a in sorted((h[1:] for h in hits if h[0]==code),key=lambda h:(rank.get(h[1],3),h[0])):
            i=min(len(centre[code])-1,m//25)
            # No road or railway deck over our own viaducts and river spans.
            if centre[code][i][4] in 'vwb' or any(abs(m-k[0])<62 for k in kept):continue
            op='RailOver' if c in ('rail','transit') else 'RoadOver'
            if b!='bridge':
                if c in ('rail','transit'):continue
                op='RoadUnder'
            kept.append((m,op,max(-48,min(48,a)),c in ('motorway','trunk') and op=='RoadOver',c))
        for key in KEYS[code]:
            lo,hi=CUT.get(key,(0,1e9))
            rows+=[f'    {{"{key}",{m-lo},Grade::{op},{a:.1f}f,{str(f).lower()}}}, // {c}' for m,op,a,f,c in sorted(kept) if lo<=m<hi]
        print(code,'separated crossings',len(kept),Counter(k[1] for k in kept),flush=True)
    f=drive/'GradeSites.inl';mark='    // Later corridors. See Tools/Routes/land_append.py.'
    base=f.read_text().split(mark)[0].rstrip().removesuffix('};').rstrip()
    f.write_text(base+'\n'+'\n'.join([mark,*rows,'};'])+'\n')
def fill(out):
    # Unmapped plots take the provisional class kept by the corridor scripts.
    import re
    folder=Path(sys.argv[1])
    for name in ('ShinetsuLand','SotokyuLand'):
        text=(folder/(name+'.inl')).read_text()
        for code,body in re.findall(r'cover_(\w+)\[\]=\s*((?:"[^"]*"\s*)+)',text):
            old=''.join(re.findall(r'"([^"]*)"',body));assert len(old)==5*len(out[code]),code
            out[code]=[''.join(old[5*i+k] if v=='.' and k<4 else v for k,v in enumerate(s)) for i,s in enumerate(out[code])]
            print(code,'filled',Counter(''.join(s[:4] for s in out[code])).most_common())
def emit(name,codes,out,table):
    text=['// OpenStreetMap (ODbL) via OpenFreeMap. Generated by Tools/Routes/land_append.py.']
    for c in codes:
        t=out[c];text+=[f'inline constexpr char cover_{c}[]=',*['    "'+''.join(t[j:j+22])+'"' for j in range(0,len(t),22)],';']
    (drive/(name+'.inl')).write_text('\n'.join(text+table)+'\n')
if __name__=='__main__':
    out=land();grades(out);fill(out)
    emit('ShinetsuLand',['st'],out,[f'inline constexpr Surrounding ShinetsuCover{{"st",cover_st,{len(out["st"])}}};'])
    so=['eo','yo','ek','yk']
    emit('SotokyuLand',so,out,['inline constexpr Surrounding SotokyuCover[]={',*[f'    {{"{c}",cover_{c},{len(out[c])}}},' for c in so],'};'])
