"""Offline map compilation. Rendered OSM data via OpenFreeMap; GSI national aerial tiles."""
from vtiles import *
from nfetch import merc,lines
from PIL import Image, ImageDraw
from collections import defaultdict
import csv,zlib,hashlib,re
root=Path(os.environ['Q'])
sys.path.insert(0,str(root/'Tools/Routes'))
from navigation_crossings import crossing
out=root/'Source/OTGame/Private/Drive'
lookup=defaultdict(list)
def world(a):return tuple(v*256 for v in merc(a))
def geodata():
    table=['// MLIT N02-25, local interpolation into Web Mercator pixels at z14.','inline constexpr RasterKnot RasterTrack[]={']
    indices=[];idx=0
    for key,(a,b,parts) in lines.items():
        first=idx
        for i,(m,n,A,B) in enumerate(parts):
            x,y=world(A);u,v=world(B)
            for X in range(int(min(x,u)//512),int(max(x,u)//512)+1):
                for Y in range(int(min(y,v)//512),int(max(y,v)//512)+1):
                    lookup[X,Y].append((key,m,n,(x-X*512,y-Y*512),(u-X*512,v-Y*512)))
            if not i:table.append(f'    {{{m:.3f},{x:.4f},{y:.4f}}},');idx+=1
            table.append(f'    {{{n:.3f},{u:.4f},{v:.4f}}},');idx+=1
        indices.append('    {"%s",%d,%d},'%(key,first,idx))
    table.extend(['};','inline constexpr RasterEdge RasterSections[]={',*indices,'};'])
    (out/'NavigationAxis.inl').write_text('\n'.join(table)+'\n')
geodata()
# A light street map for the default navigation view. Apply the palette
# once to OSM features, never to the aerial tiles or at game-frame time.
def raster(file):
    X,Y=map(int,file.name.split('_'))
    img=Image.new("RGB",(512,512),"#f5f2e9")
    d=ImageDraw.Draw(img)
    jobs=defaultdict(list)
    for layer,info,t,data,sz in vector(file,{'transportation','transportation_name','water','waterway','landuse','landcover','park','building'}):
        role=info.get('class','')
        if layer=='transportation_name':
            num=str(info.get('ref',''))
            if role not in ('primary','secondary','tertiary') or not re.fullmatch(r'[1-9][0-9]{0,2}',num):continue
            title=str(info.get('name',''))
            if '国道' in title or '高速' in title or '市道' in title or '農道' in title or 'IC' in title:continue
            for xy in paths(data,sz):
                for a,b in zip(xy,xy[1:]):
                    for key,m,n,c,e in lookup[X,Y]:
                        hit=crossing(c,e,a,b)
                        if not hit:continue
                        h,x,y=hit
                        if 0<=x<512 and 0<=y<512:
                            u=(X+x/512)/8192;v=(Y+y/512)/8192
                            lon=u*360-180;lat=math.degrees(math.atan(math.sinh(math.pi*(1-2*v))))
                            hits.add((key,round(m+h*(n-m)),num,title,round(lon,6),round(lat,6),role))
            continue
        if layer=='transportation':
            if role in ('motorway','trunk','primary','secondary','tertiary'):
                c={'motorway':'#ee8491','trunk':'#ffad56','primary':'#ffd66c','secondary':'#fff1a8','tertiary':'#fffef6'}[role]
                jobs[7].append((data,sz,'#bca67f',4 if role in ('motorway','trunk') else 3))
                jobs[8].append((data,sz,c,2 if role!='tertiary' else 1))
            elif role in ('rail','transit'):jobs[9].append((data,sz,'#818c99',1))
            elif role in ('minor','service','street','busway'):jobs[6].append((data,sz,'#ffffff',1))
        elif layer=='waterway':jobs[5].append((data,sz,'#78bcec',2))
        elif t==3:
            if layer=='building':jobs[4].append((data,sz,'#d3cfc8',0))
            elif layer=='water':jobs[3].append((data,sz,'#92cef0',0))
            elif layer in ('park','landcover') or role in ('cemetery','park','garden','recreation_ground'):
                jobs[2].append((data,sz,'#9dce9b' if role in ('wood','forest') else '#b6dfaa',0))
            else: jobs[1].append((data,sz,{'residential':'#ebe9e3','industrial':'#e1dde9','farmland':'#e3edbd','commercial':'#f3e0dd'}.get(role,'#f0eee6'),0))
    for order in sorted(jobs):
        for data,sz,color,w in jobs[order]:
            for xy in paths(data,sz):
                if w and len(xy)>1:d.line(xy,color,w)
                elif not w and len(xy)>2:d.polygon(xy,color)
    return img
keys=json.loads(Path('cells.json').read_text())
if 'vector' in sys.argv:
    hits=set()
    Path('render').mkdir(exist_ok=True)
    for i,file in enumerate(sorted(Path('map').glob('*'))):
        im=raster(file)
        im.save(Path('render')/(file.name+'.png'),compress_level=2)
        if not i%30:print(i,len(hits),flush=True)
    with Path('pref.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f);w.writerow(['edge','mark','ref','name','lng','lat','class']);w.writerows(sorted(hits))
    print('pref',len(hits),flush=True)
if 'pack' in sys.argv:
    import numpy as np
    def encode(img):
        a=np.asarray(img.convert("RGB"),dtype=np.uint16)
        v=((a[:,:,0]>>3)<<11)|((a[:,:,1]>>2)<<5)|(a[:,:,2]>>3)
        return zlib.compress(v.astype('<u2').tobytes(),2)
    bank=[];cache={};missing=[]
    for x,y in keys:
        src=Path('render')/f'{x//2}_{y//2}.png'
        if src not in cache:cache={src:Image.open(src)}
        xx=x%2*256;yy=y%2*256
        col=encode(cache[src].crop((xx,yy,xx+256,yy+256)))
        file=Path('air')/f'{x}_{y}'
        if not file.is_file() or file.stat().st_size<300:missing.append((x,y));air=b''
        else:
            with Image.open(file) as photo:
                assert photo.size==(256,256)
                air=encode(photo)
        bank.append((x,y,col,air))
    print('missing air',len(missing),missing[:8]);assert len(missing)<18
    dest=root/'Data/Routes/CabMap.bin'
    with dest.open('wb') as f:
        f.write(struct.pack('<4sI',b'OTM2',len(bank)))
        cursor=8+len(bank)*16
        for x,y,c,a in bank:
            f.write(struct.pack('<HHIII',x,y,cursor,len(c),len(a)))
            cursor+=len(c)+len(a)
        for x,y,c,a in bank:f.write(c);f.write(a)
    print('bytes',dest.stat().st_size,'total',len(bank))
    with open('sources.csv','w',newline='') as outcsv:
        w=csv.writer(outcsv)
        w.writerow(['type','tile','bytes','sha256'])
        for kind in ['map','air']:
            for p in sorted(Path(kind).glob('*')):w.writerow([kind,p.name,p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest()])
