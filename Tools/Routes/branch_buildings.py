"""Measured buildings beside a branch line, from Project PLATEAU 3D Tiles.
出典 国土交通省 Project PLATEAU（横浜市、CC BY 4.0）、地理院タイル（標高タイル）を加工して作成
Usage: branch_buildings.py TILES_DIR GEO_DIR DRACO_DYLIB OUT.csv   (offline)
Each row: metre along the line, lateral of the centre (right positive), length
along the building, depth, height, yaw to the line, base above the rail head
terrain, and kind (h house, a flats, o office, s shed).
"""
import csv,ctypes as C,json,math,struct,sys,statistics
from pathlib import Path
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Revision2'))
from ground_sections import coordinates,tile
A,E2=6378137.,.00669437999014
KEY='ng'

def decoder(path):
    d=C.cdll.LoadLibrary(path)
    for n,r,a in (('decoderCreate',C.c_void_p,[]),('decoderRelease',None,[C.c_void_p]),
        ('decoderDecode',C.c_bool,[C.c_void_p,C.c_void_p,C.c_size_t]),
        ('decoderReadAttribute',C.c_bool,[C.c_void_p,C.c_uint32,C.c_size_t,C.c_char_p]),
        ('decoderGetVertexCount',C.c_uint32,[C.c_void_p]),
        ('decoderGetAttributeByteLength',C.c_size_t,[C.c_void_p,C.c_uint32]),
        ('decoderCopyAttribute',None,[C.c_void_p,C.c_uint32,C.c_void_p])):
        f=getattr(d,n);f.restype=r;f.argtypes=a
    return d
def attribute(d,h,i,ctype,kind,dt):
    assert d.decoderReadAttribute(h,i,ctype,kind)
    n=d.decoderGetAttributeByteLength(h,i);b=C.create_string_buffer(n)
    d.decoderCopyAttribute(h,i,b);return np.frombuffer(b.raw,dt)
def geodetic(p):
    x,y,z=p.T
    r=np.hypot(x,y);lat=np.arctan2(z,r*(1-E2))
    for _ in range(5):
        n=A/np.sqrt(1-E2*np.sin(lat)**2);h=r/np.cos(lat)-n;lat=np.arctan2(z,r*(1-E2*n/(n+h)))
    return np.degrees(np.arctan2(y,x)),np.degrees(lat),h
def tiles(folder,dll):
    for f in sorted(folder.glob('*-ku/*.b3dm')):
        b=f.read_bytes();fj,fb,bj,bb=struct.unpack('<4I',b[12:28])
        g=b[28+fj+fb+bj+bb:];l=struct.unpack('<I',g[12:16])[0];j=json.loads(g[20:20+l]);binary=g[28+l:]
        table=json.loads(b[28+fj+fb:28+fj+fb+bj]);rows=table.get('attributes') or []
        uses=[str((q or {}).get('bldg:usage') or '') for q in rows]
        centre=np.array(j['extensions']['CESIUM_RTC']['center'])
        for mesh in j['meshes']:
            for prim in mesh['primitives']:
                x=prim['extensions']['KHR_draco_mesh_compression'];v=j['bufferViews'][x['bufferView']]
                raw=binary[v.get('byteOffset',0):][:v['byteLength']]
                h=dll.decoderCreate();assert dll.decoderDecode(h,raw,len(raw)),f
                p=attribute(dll,h,x['attributes']['POSITION'],5126,b'VEC3','<f4').reshape(-1,3).astype(float)
                ct=j['accessors'][prim['attributes']['_BATCHID']]['componentType']
                ids=attribute(dll,h,x['attributes']['_BATCHID'],ct,b'SCALAR',{5121:'u1',5123:'<u2',5126:'<f4',5125:'<u4'}[ct])
                dll.decoderRelease(h)
                # glTF is y-up; 3D Tiles rotates it to z-up before RTC.
                q=np.stack([p[:,0],-p[:,2],p[:,1]],1)+centre
                yield uses,q,ids.astype(int)
def hull(p):
    p=sorted(set(map(tuple,np.round(p,2))))
    def half(q):
        o=[]
        for c in q:
            while len(o)>1 and (o[-1][0]-o[-2][0])*(c[1]-o[-2][1])-(o[-1][1]-o[-2][1])*(c[0]-o[-2][0])<=0:o.pop()
            o.append(c)
        return o[:-1]
    return np.array(half(p)+half(p[::-1]))
def rectangle(p):
    h=hull(p)
    if len(h)<3:return None
    best=None
    for i in range(len(h)):
        d=h[(i+1)%len(h)]-h[i];a=math.atan2(d[1],d[0]);u=np.array([math.cos(a),math.sin(a)]);v=np.array([-u[1],u[0]])
        s,t=h@u,h@v;w,k=np.ptp(s),np.ptp(t)
        if best is None or w*k<best[0]:best=(w*k,w,k,a,u*(s.max()+s.min())/2+v*(t.max()+t.min())/2)
    area=.5*abs(np.dot(h[:,0],np.roll(h[:,1],-1))-np.dot(h[:,1],np.roll(h[:,0],-1)))
    return (*best[1:],area/max(best[0],.01))
def main(folder,geo,lib,out):
    parts=json.loads((geo/'corridors.json').read_text())[KEY][2]
    curve=[[m,*p] for m,n,p,q in parts]+[[parts[-1][1],*parts[-1][-1]]]
    lon0,lat0=139.6,35.4;kx=111317*math.cos(math.radians(lat0));ky=110958.
    pos=coordinates(curve);end=parts[-1][1]
    mm=np.arange(0,end+1,5.);line=np.array([pos(float(m),0.) for m in mm]);line=(line-[lon0,lat0])*[kx,ky]
    tang=np.gradient(line,axis=0);tang/=np.linalg.norm(tang,axis=1)[:,None]
    cache={}
    def ground(lon,lat):
        k,(x,y)=tile(lon,lat)
        if k not in cache:
            f=geo/'gsi'/f'{k[0]}_{k[1]}.txt'
            cache[k]=[r.split(',') for r in f.read_text().splitlines()] if f.exists() else None
        t=cache[k]
        return None if t is None or t[y][x]=='e' else float(t[y][x])
    found={};dll=decoder(lib);offset=[]
    for uses,p,ids in tiles(folder,dll):
        lon,lat,h=geodetic(p);e=np.stack([(lon-lon0)*kx,(lat-lat0)*ky],1)
        for i in np.unique(ids):
            s=ids==i;r=rectangle(e[s])
            if r is None:continue
            w,d,a,c,fill=r;lo,hi=h[s].min(),h[s].max()
            if hi-lo<2.4 or w*d<14:continue
            n=np.argmin(((line-c)**2).sum(1));rel=c-line[n];t=tang[n]
            along=rel@t;side=rel@np.array([t[1],-t[0]])
            if n in(0,len(line)-1) and abs(along)>12:continue
            z=ground(lon0+c[0]/kx,lat0+c[1]/ky)
            if z is not None:offset.append(lo-z)
            if abs(side)>230:continue
            yaw=math.degrees(math.atan2(t[1],t[0])-a)
            found[round(c[0]),round(c[1])]=[float(mm[n]+along),float(side),w,d,float(hi-lo),yaw,float(lo),fill,uses[i] if i<len(uses) else '']
    geoid=statistics.median(offset)
    print('buildings',len(found),'geoid offset',round(geoid,2),'dem tiles missing',sum(v is None for v in cache.values()))
    rows=[]
    for m,s,w,d,hi,yaw,lo,fill,z in found.values():
        yaw=(yaw+90)%180-90
        if abs(yaw)>45:w,d,yaw=d,w,yaw-math.copysign(90,yaw)
        rows.append([round(m,1),round(s,1),round(w,1),round(d,1),round(hi,1),round(yaw,1),round(lo-geoid,1),round(fill,2),z])
    rows.sort()
    with open(out,'w',newline='') as f:
        x=csv.writer(f);x.writerow('m lateral length depth height yaw base fill use'.split());x.writerows(rows)
    # Terrain across the track, for cuttings and banks: every 25 m.
    with open(Path(out).with_name('sections.csv'),'w',newline='') as f:
        x=csv.writer(f);cols=[-230,-120,-60,-28,-14,0,14,28,60,120,230];x.writerow(['m',*cols])
        for m in range(0,int(end)+1,25):x.writerow([m,*[ground(*pos(float(m),float(c))) for c in cols]])
    a=np.array([r[:8] for r in rows]);print(__import__('collections').Counter(r[8] for r in rows).most_common(16))
    for k in range(0,int(end),1000):
        q=a[(a[:,0]>=k)&(a[:,0]<k+1000)];n=q[np.abs(q[:,1])-q[:,3]/2<60]
        print(k//1000,'all',len(q),'<60m',len(n),'max h',q[:,4].max() if len(q) else 0,'median h',round(float(np.median(q[:,4])),1) if len(q) else 0)
if __name__=='__main__':main(Path(sys.argv[1]),Path(sys.argv[2]),sys.argv[3],sys.argv[4])
