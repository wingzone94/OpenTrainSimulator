"""Build station-normalised links from MLIT N02-25. Route names are distinct from marketing names.
Run with a folder for intermediate output and the official UTF-8 zip as arguments.
"""
from collections import defaultdict
import sys,os,math,csv,json,hashlib
from pathlib import Path
import generate_alignment as al
from navigation_crossings import rows

here=Path(__file__).resolve().parent
routes=json.loads((here/'corridors.json').read_text())
def with_midpoints(track,stations):
    # The ends of a Station LineString can be several hundred metres apart.
    # Split its corresponding rail edge at half the platform centreline length
    # to avoid snapping a stop to the nearer platform end.
    split={}
    targets=[]
    for name,stop,pts in stations:
        lengths=[al.dist(a,b) for a,b in zip(pts,pts[1:])]
        left=sum(lengths)*.5
        for a,b,length in zip(pts,pts[1:],lengths):
            if left>length:
                left-=length
                continue
            if left<.01 or length-left<.01:mid=a if left<.01 else b
            else:
                mid=[p+(q-p)*left/length for p,q in zip(a,b)]
                split[tuple(a),tuple(b)]=mid
                split[tuple(b),tuple(a)]=mid
            targets.append((name,stop,[mid]))
            break
    out=[]
    for name,unused,pts in track:
        rail=[pts[0]]
        for a,b in zip(pts,pts[1:]):
            if (v:=split.get((tuple(a),tuple(b)))) is not None:rail.append(v)
            rail.append(b)
        out.append((name,unused,rail))
    assert len(targets)==len(stations)
    return out,targets

def generate(src,dest):
    if hashlib.sha256(src.read_bytes()).hexdigest()!=al.ARCHIVE:raise ValueError("Expected N02-25_GML.zip")
    byline={(v["line"],v["company"]):key for key,v in routes.items()}
    result={}
    def read(layer):
        d=defaultdict(list)
        for props,pts in rows(src,'_'+layer+'.geojson',[c[0].encode() for c in byline]):
            k=(props['N02_003'],props['N02_004'])
            if k in byline:d[byline[k]].append((k[0],props.get('N02_005'),pts))
        return d
    track,station=read("RailroadSection"),read("Station")
    table=[['route','from_name','to_name','from_m','to_m','ellipsoid_approx_m','ratio','lon','lat','end_lon','end_lat']]
    for key,info in routes.items():
        stops=info['stops']
        save=al.branches
        try:
            al.branches=[(info['line'],' '.join(s[1] for s in stops))]
            if key=='na':
                al.branches=[('総武線',' '.join(s[1] for s in stops[:6])),
                             ('成田線',' '.join(s[1] for s in stops[5:]))]
                segs=al.extract(*with_midpoints(track[key]+track['ab'],station[key]+station['ab']))
            else:segs=al.extract(*with_midpoints(track[key],station[key]))
        finally:al.branches=save
        chain=[]
        for (_,s,a),(_,t,b) in zip(stops,stops[1:]):
            pts=segs[s,t]
            if chain and chain[-1][-1]!=pts[0]:
                join=al.dist(chain[-1][-1],pts[0])
                if key!='na' or s!='佐倉' or join>275.:raise ValueError(s+" break "+str(join))
                print('Sakura station centres offset',round(join,2))
                pts=[chain[-1][-1],*pts[1:]]
            lengths=[0.]
            for x,y in zip(pts,pts[1:]):
                meters=al.dist(x,y)
                if meters<=0:raise ValueError("zero length")
                lengths.append(lengths[-1]+meters)
            ratio=(b-a)/lengths[-1]
            table.append([key,s,t,a,b,round(lengths[-1],2),round(ratio,6),*pts[0],*pts[-1]])
            if abs(ratio-1)>.1:print('inspect',key,s,t,b-a,round(lengths[-1],1))
            m=[a+d*ratio for d in lengths];m[-1]=float(b)
            chain.extend(zip(m,m[1:],pts,pts[1:]))
        assert chain[0][0]==0 and chain[-1][1]==stops[-1][-1]
        assert all(p[1]==q[0] and p[-1]==q[-2] for p,q in zip(chain,chain[1:]))
        result[key]=(stops[0][1],stops[-1][1],chain)
        print(key,len(stops),len(chain),round(chain[-1][1]),round(sum(al.dist(p,q) for a,b,p,q in chain)))
    dest.mkdir(exist_ok=True,parents=True)
    with (dest/'segments.csv').open('w',newline='',encoding='utf-8-sig') as f:csv.writer(f).writerows(table)
    (dest/'corridors.json').write_text(json.dumps(result,ensure_ascii=False))
    assert len(table)==1+sum(len(i["stops"])-1 for i in routes.values())
if __name__=='__main__':generate(Path(sys.argv[2]),Path(sys.argv[1]))
