"""Trace the lines of Tools/Routes/city.py on N02-25 through every station.

Usage: city_trace.py N02-25_GML.zip FOLDER   writes FOLDER/trace-KEY.json
"""
import json,zipfile,math,heapq,collections,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from city_tables import LINES,stations
def d(a,b):
    k=math.cos(math.radians((a[1]+b[1])/2));return 111195*math.hypot((a[0]-b[0])*k,a[1]-b[1])
norm=lambda n:n.replace('ヶ','ケ').split('（')[0].split('(')[0]
def main(source,folder):
    z=zipfile.ZipFile(source) if zipfile.is_zipfile(source) else None
    read=(lambda n:z.read(n)) if z else (lambda n:(Path(source)/n).read_bytes())
    sec=json.loads(read('N02-25_GML/UTF-8/N02-25_RailroadSection.geojson'))['features']
    sta=json.loads(read('N02-25_GML/UTF-8/N02-25_Station.geojson'))['features']
    firms=('東日本旅客鉄道','東海旅客鉄道','東京地下鉄','東葉高速鉄道','小田急電鉄','東急電鉄','東京急行電鉄','横浜高速鉄道')
    for key,line in LINES.items():
        if not line['n02'] or (folder/f'trace-{key}.json').exists():continue
        L=set(line['n02']);G=collections.defaultdict(list);cent=collections.defaultdict(list)
        for f in sec:
            p=f['properties']
            if p['N02_003'] in L and p['N02_004'] in firms:
                c=f['geometry']['coordinates']
                for a,b in zip(c,c[1:]):
                    l=d(a,b);G[tuple(a)].append((tuple(b),l));G[tuple(b)].append((tuple(a),l))
        for f in sta:
            p=f['properties']
            if p['N02_003'] in L and p['N02_004'] in firms:
                c=f['geometry']['coordinates'];cent[norm(p['N02_005'])].append((tuple(c[len(c)//2]),p['N02_003']))
        # Another company's line meets ours at the platforms: a cross-over there.
        cross=set()
        for rows in cent.values():
            for (a,la) in rows:
                for (b,lb) in rows:
                    if la<lb and a in G and b in G and d(a,b)<420:
                        G[a].append((b,d(a,b)));G[b].append((a,d(a,b)));cross|={(a,b),(b,a)}
        def search(starts):
            D={s:v for s,v in starts.items()};P={};H=[(v,s) for s,v in starts.items()];heapq.heapify(H)
            while H:
                q,u=heapq.heappop(H)
                if q>D[u] or q>40000+min(starts.values()):continue
                for v,l in G[u]:
                    if q+l<D.get(v,1e18):D[v]=q+l;P[v]=u;heapq.heappush(H,(q+l,v))
            return D,P
        table=stations(key);layers=[]
        first=[c for c,n in cent[norm(table[0][0])] if c in G]
        # Best chain through one platform line of every station: the length of
        # each leg is weighed against its commercial distance.
        cost={c:(0.,None) for c in first};layers.append(cost)
        paths=[]
        for (a,_,ka,_),(b,_,kb,_) in zip(table,table[1:]):
            want=[c for c,n in cent[norm(b)] if c in G and (b!=table[-1][0] or n==line.get('end',n))];new={};keep={}
            for s,(base,_) in layers[-1].items():
                D,P=search({s:0.})
                for g in want:
                    if g not in D:continue
                    err=abs(D[g]-(kb-ka)*1000) if None not in(ka,kb) else .02*D[g]
                    if g not in new or base+err<new[g][0]:
                        path=[g]
                        while path[-1] in P:path.append(P[path[-1]])
                        new[g]=(base+err,s);keep[g]=path[::-1]
            if not new:raise SystemExit((key,'no path',a,b,len(want)))
            layers.append(new);paths.append(keep)
        end=min(layers[-1],key=lambda c:layers[-1][c][0]);legs=[];at=end
        for i in range(len(paths)-1,-1,-1):legs.append(paths[i][at]);at=layers[i+1][at][1]
        legs.reverse()
        # Unknown kilometres follow the surveyed length between known ones.
        size=[sum(d(p,q) for p,q in zip(l,l[1:]))/1000 for l in legs];k=[t[2] for t in table];i=0
        while i<len(k):
            if k[i] is None:
                j=next(j for j in range(i,len(k)) if k[j] is not None);span=k[j]-k[i-1];whole=sum(size[i-1:j]);base=k[i-1];run=0.
                print('  fit',key,table[i-1][0],table[j][0],round(whole,2),round(span,2))
                for x in range(i,j):run+=size[x-1];k[x]=round(base+run*span/whole,1)
                i=j
            i+=1
        table=[(a,b,v,s) for (a,b,_,s),v in zip(table,k)]
        line_=[legs[0][0]];km=[0.];marks=[0]
        for (a,_,ka,_),(b,_,kb,_),leg in zip(table,table[1:],legs):
            run=[0.]
            for p,q in zip(leg,leg[1:]):run.append(run[-1]+d(p,q))
            if abs(run[-1]/1000/(kb-ka)-1)>.05:print('  ratio',key,a,b,round(run[-1]/1000,2),round(kb-ka,2))
            for p,r in zip(leg[1:],run[1:]):line_.append(p);km.append(ka+(kb-ka)*r/run[-1])
            marks.append(len(line_)-1)
        # The cross-over is drawn out to an easy slant of some 600 metres.
        for i in [i for i in range(1,len(line_)) if (line_[i-1],line_[i]) in cross and d(line_[i-1],line_[i])>12]:
            lo=max((j for j in range(i) if km[j]<=km[i-1]-.35),default=0);hi=min((j for j in range(i,len(line_)) if km[j]>=km[i]+.35),default=len(line_)-1)
            a,b=line_[lo],line_[hi]
            print('  cross-over',key,round(km[i],2),round(d(line_[i-1],line_[i])),'m')
            for j in range(lo+1,hi):
                k=(km[j]-km[lo])/(km[hi]-km[lo]);line_[j]=(a[0]+(b[0]-a[0])*k,a[1]+(b[1]-a[1])*k)
        # A turn back within a station throat shows as a sharp reversal.
        back=[(round(km[i],2)) for i in range(1,len(line_)-1) if d(line_[i-1],line_[i+1])<.3*(d(line_[i-1],line_[i])+d(line_[i],line_[i+1]))]
        print(key,len(table),'stations',len(line_),'points',km[-1],'reversals',back)
        (folder/f'trace-{key}.json').write_text(json.dumps(dict(line=line_,km=km,stations=[(s[0],i,k) for s,i,k in zip(table,marks,[t[2] for t in table])]),ensure_ascii=False))
if __name__=='__main__':main(sys.argv[1],Path(sys.argv[2]))
