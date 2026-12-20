"""Land-use observations for private 25 m scenery sections.

Use offline OpenStreetMap vector geometry via OpenFreeMap, never a map
screenshot. Distances are measured on the game's station-normalised N02
centreline. The result suggests plausible scenery; it is not a survey of
individual building footprints, railway crossings or bridge dimensions.
"""
import sys,math,json,csv
from collections import Counter,defaultdict
from pathlib import Path
from PIL import Image,ImageDraw
from branch_survey import coordinates,marks
from vtiles import vector,paths
from nfetch import merc,lines
root=Path(__file__).resolve().parents[2]
letters='.rciwpgfbu'
# The masks are independent so a street never erases a river below it.
def observe(file):
    base=Image.new('L',(1024,1024))
    channels=Image.new('L',base.size)
    linear=Image.new('L',base.size)
    bd=ImageDraw.Draw(base)
    wd=ImageDraw.Draw(channels)
    ld=ImageDraw.Draw(linear)
    grouped=defaultdict(list)
    for layer,attr,t,data,size in vector(file,{'water','transportation','waterway','landuse','landcover','park','building'}):
        typ=attr.get('class','')
        ink='.'
        target=bd
        stroke=0
        if layer=='transportation':
            if typ in ('rail','transit'):
                if attr.get('brunnel')!='bridge':continue
                stroke=3;ink='b';target=ld
            else:
                if typ not in ('motorway','trunk','primary','secondary','tertiary','minor','service','street'):continue
                stroke=4 if typ in ('motorway','trunk','primary') else 2
                ink='u';target=ld
        elif layer=='water':
            target=wd
            ink='w'
        elif layer=='waterway':
            if typ not in ('river','canal','stream'):continue
            target=wd;ink='w';stroke=3 if typ!='stream' else 1
        elif layer=='building':ink='r'
        elif layer=='park':ink='p'
        elif typ in ('wood','forest','scrub','tree'):ink='g'
        elif typ in ('grass','cemetery','garden','park','recreation_ground','meadow'):ink='p'
        elif typ in ('farmland','farm','orchard','vineyard','field'):ink='f'
        elif typ in ('commercial','retail'):ink='c'
        elif typ in ('residential','school','hospital'):ink='r'
        elif typ in ('industrial','quarry'):ink='i'
        if ink=='.':continue
        group=2 if layer=='building' else 3 if t==2 else 1 if layer=='landuse' else 0
        grouped[group].append((target,ink,data,size,stroke))
    for group in sorted(grouped):
        for target,ink,data,size,stroke in grouped[group]:
            value=letters.index(ink)
            for path in paths(data,size):
                pts=[(2*x,2*y) for x,y in path]
                if stroke and len(pts)>1:target.line(pts,value,stroke)
                elif len(pts)>2:target.polygon(pts,value)
    return base,channels,linear

def extract():
    requests=defaultdict(list)
    samples=defaultdict(list)
    counts={}
    for code in ('gt','ng','un','ab','na','so','hp'):
        parts=lines[code][2]
        position=coordinates(marks(parts))
        counts[code]=math.ceil(parts[-1][1]/25)
        for i in range(counts[code]):
            for delta in (5,12.5,20):
                m=min(parts[-1][1],i*25+delta)
                for side in (-130,-90,-62,-47,-32,-23,-16,-7,0,7,16,23,32,47,62,90,130):
                    a,b=merc(position(m,side))
                    x,y=int(a*.5),int(b*.5)
                    u,v=int(512*(a-2*x)),int(512*(b-2*y))
                    requests[x,y].append((code,i,side,u,v))
    for seq,((x,y),points) in enumerate(sorted(requests.items())):
        if seq%20==0:print('vector tile',seq,'of',len(requests),flush=True)
        a,b,c=observe(Path('map')/f'{x}_{y}')
        land,water,line=a.load(),b.load(),c.load()
        for code,i,d,u,v in points:
            samples[code,i].append((d,letters[land[u,v]],bool(water[u,v]),letters[line[u,v]]))
    header=['// OpenStreetMap (ODbL) via OpenFreeMap and MLIT N02. See docs/Navigation.md.',
            '// Five bytes per 25 m. Route data only. No raw photographs or imagery.']
    lines_out=[]
    by_code=[]
    def zone(values):
        if sum(w for t,w in values)>=len(values)*.52:return 'w'
        votes=Counter(t for t,w in values if not w)
        if votes['i']>=2:return 'i'
        if votes['c']>=2:return 'c'
        if votes['r']>=3:return 'r'
        return votes.most_common(1)[0][0] if votes else '.'
    for code,n in counts.items():
        tokens=[]
        for i in range(n):
            obs=samples[code,i]
            assert len(obs)==51
            region=[]
            for sign in (-1,1):
                for lower,upper in ((16,48),(61,131)):
                    area=[(l,w) for d,l,w,t in obs if lower<=sign*d<=upper]
                    region.append(zone(area))
            mid=[(w,t) for d,l,w,t in obs if abs(d)<=7]
            water=sum(w for w,t in mid)
            road=sum(t=='u' for w,t in mid)
            bridge=sum(t=='b' for w,t in mid)
            cross='w' if water>=3 or water and bridge else 'b' if bridge>=2 else 'u' if road>=2 else '.'
            tokens.append(''.join(region)+cross)
            lines_out.append([code,i*25,*region,cross,water,road,bridge])
        print(code,n,dict(Counter(''.join(tokens))),dict(Counter(t[4] for t in tokens)),flush=True)
        header.append(f'inline constexpr char cover_{code}[]=')
        for j in range(0,n,22):header.append('    "'+''.join(tokens[j:j+22])+'"')
        header[-1]+=';'
        by_code.append('    {"'+code+'",cover_'+code+','+str(n)+'},')
    header+=['inline constexpr Surrounding CoverTable[]={',*by_code,'};']
    (root/'Source/OTGame/Private/Drive/BranchLand.inl').write_text('\n'.join(header)+'\n')
    with open('../land-use.csv','w',newline='') as f:
        out=csv.writer(f)
        out.writerow('line m left_near left_far right_near right_far centre water road rail_bridge'.split())
        out.writerows(lines_out)
if __name__=='__main__':extract()
