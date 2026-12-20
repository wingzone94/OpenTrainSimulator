"""Generate the candidates for the cab overlay, offline on the author's machine.
MLIT national land information, JGD2011. N02-25 rail, N13-24 national
roads, N06-25 highways as of 2025 (only rows current in that release).
See docs/Navigation.md. The game never needs the source archives or the network.
"""
from pathlib import Path
from collections import defaultdict
from zipfile import ZipFile
import sys,re,json,hashlib,math,csv
import generate_alignment as al

def rows(path, suffix, match=()):
    with ZipFile(path) as z:
        filenames=[n for n in z.namelist() if n.endswith(suffix)]
        if len(filenames)!=1:raise ValueError(filenames)
        with z.open(filenames[0]) as f:
            for ln in f:
                if not ln.startswith(b'{ "type": "Feature",') or match and not any(m in ln for m in match):continue
                v=json.loads(ln.strip().rstrip(b','))
                if v['geometry'] is not None:yield v['properties'],v['geometry']['coordinates']

def tracks(source):
    seg=al.read(source)
    pack=json.loads((al.ROOT/'Data/Routes/yokosuka_local.json').read_text())
    sections=al.resolve(seg,pack)
    result={}
    for key,(length,marks,az) in sections.items():
        piece=[]
        for (a,ma),(b,mb) in zip(marks,marks[1:]):
            pts=seg[a,b]
            n=len(pts)-1
            ds=[p[0] for p in az[:n]]+[az[n-1][1]]
            assert abs(ds[0]-ma)<.01 and abs(ds[-1]-mb)<.01
            piece.extend(zip(ds,ds[1:],pts,pts[1:]))
            az=az[n:]
        assert not az
        result[key]=(marks[0][0],marks[-1][0],piece)
    orig=al.branches
    for company,route,file,prefix in [
      ('相模鉄道','相鉄本線','Sotetsu','so'),('ハピラインふくい','ハピラインふくい線','Hapi','hp')]:
        names=re.findall(r'\{"'+prefix+r'_[a-z_]+","([^"]+)",(\d+)\}',(al.OUT/(file+'.h')).read_text())
        # Shikibu opened after the N02 2025 survey. Keep both sides of
        # its location tied to the stations present in the snapshot.
        names=[(n.replace('ケ','ヶ'),int(m)) for n,m in names if n!='しきぶ']
        assert len(names)==(18 if prefix=='so' else 19)
        al.branches=[(route,' '.join(n for n,m in names))]
        def parts(which):
            return [(route,p.get('N02_005'),line) for p,line in rows(source,which+'.geojson',[company.encode()])
                    if p['N02_004']==company and p['N02_003']==route]
        try:seg=al.extract(parts('RailroadSection'),parts('Station'))
        finally:al.branches=orig
        pieces=[]
        for (a,ma),(b,mb) in zip(names,names[1:]):
            pts=seg[a,b]
            ds=[0.]
            for p,q in zip(pts,pts[1:]):ds.append(ds[-1]+al.dist(p,q))
            if abs((mb-ma)/ds[-1]-1.)>.3:print('check chainage',a,b,mb-ma,round(ds[-1]))
            ds=[ma+(mb-ma)*d/ds[-1] for d in ds]
            pieces.extend(zip(ds,ds[1:],pts,pts[1:]))
        result[prefix]=(names[0][0],names[-1][0],pieces)
    return result

def cells(p,q):
    for x in range(int(min(p[0],q[0])*200),int(max(p[0],q[0])*200)+1):
        for y in range(int(min(p[1],q[1])*200),int(max(p[1],q[1])*200)+1):
            yield x,y

def crossing(a,b,c,d):
    x,y=b[0]-a[0],b[1]-a[1]
    u,v=d[0]-c[0],d[1]-c[1]
    det=x*v-y*u
    if abs(det)<1e-16:return
    e,f=c[0]-a[0],c[1]-a[1]
    s,t=(e*v-f*u)/det,(e*y-f*x)/det
    if not (-1.e-8<=s<=1.00000001 and -1.e-8<=t<=1.00000001):return
    return s,a[0]+x*s,a[1]+y*s

def intersect(routes,folder,grids=(5239,5240,5336,5339,5340,5436)):
    buckets=defaultdict(list)
    for key,(start,end,parts) in routes.items():
        for da,db,p,q in parts:
            for c in cells(p,q):buckets[c].append((key,da,db,p,q))
    out=set()
    def line(pts,road,source,state):
        for p,q in zip(pts,pts[1:]):
            for c in cells(p,q):
                for key,da,db,a,b in buckets.get(c,()):
                    hit=crossing(a,b,p,q)
                    if hit:
                        s,x,y=hit
                        out.add((key,round(da+s*(db-da)),road,source,state,round(x,6),round(y,6)))
    for props,poly in rows(folder/'N06-25_GML.zip','HighwaySection.geojson'):
        if props['N06_002']<=2025<=props['N06_003']:
            for pts in poly:line(pts,props['N06_007'],'N06',str(props['N06_009']))
    for grid in grids:
        archive=folder/f'N13-24_{grid}_GEOJSON.zip'
        for props,poly in rows(archive,'.geojson',[b'"N13_003": "1"',b'"N13_003": "4"']):
            line(poly,'national' if props['N13_003']=='1' else 'motorway','N13',props['N13_004'])
        print('grid',grid,'points so far',len(out),flush=True)
    return sorted(out)

def main():
    base=Path(sys.argv[1])
    rail=Path(sys.argv[2])
    routes=tracks(rail)
    print('routes',len(routes),flush=True)
    (base/'lines.json').write_text(json.dumps(routes,ensure_ascii=False))
    found=intersect(routes,base)
    with (base/'candidates.csv').open('w',encoding='utf-8-sig') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['segment','m','road','dataset','kind','lng','lat','map','from','to'])
        for key,m,road,source,kind,x,y in found:
            w.writerow([key,m,road,source,kind,x,y,f'https://maps.gsi.go.jp/#15/{y}/{x}/&base=std',*routes[key][:2]])
    with (base/'sources.sha256').open('w') as f:
        for p in [rail,*sorted(base.glob('N*.zip'))]:
            h=hashlib.sha256()
            with p.open('rb') as stream:
                while data:=stream.read(1048576):h.update(data)
            f.write(h.hexdigest()+'  '+p.name+'\n')

if __name__=='__main__':main()
