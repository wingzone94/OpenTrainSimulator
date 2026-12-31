"""Use MLIT N02-25 rail sections and station segments to construct track chains.
The imported line work is not a survey. No inferred chords between disconnected paths.
"""
from collections import defaultdict
from functools import lru_cache
import heapq,json,math,sys
from pathlib import Path

def dist(a,b):
    return math.hypot((b[0]-a[0])*111320*math.cos(math.radians((a[1]+b[1])/2)),(a[1]-b[1])*110960)

def load(base):
    for kind in ('RailroadSection','Station'):
        features=json.loads((base/('N02-25_'+kind+'.geojson')).read_text())['features']
        for row in features:
            p=row['properties']
            line=p['N02_003']
            if line not in lines:continue
            points=list(map(tuple,row['geometry']['coordinates']))
            if kind=='Station':
                stations[line][p['N02_005']].append(points)
            else:
                for a,b in zip(points,points[1:]):
                    if a==b:continue
                    graph[line][a][b]=graph[line][b][a]=dist(a,b)

def chain(line,start,end):
    g=graph[line]
    def seeds(name):
        match=[]
        for points in stations[line][name]:
            center=points[len(points)//2]
            if len(points)==2:center=tuple((x+y)/2 for x,y in zip(*points))
            nodes=[p for p in points if p in g]
            if not nodes:nodes=[min(g,key=lambda q:dist(q,center))]
            match.append((min(nodes,key=lambda q:dist(q,center)),center))
        assert match,(line,name)
        return match
    origin=seeds(start)
    dest=dict(seeds(end))
    prev={}
    candidates=[(0.,p,None) for p,c in origin]
    heapq.heapify(candidates)
    while candidates:
        d,node,parent=heapq.heappop(candidates)
        if node in prev:continue
        prev[node]=parent
        if node in dest:break
        for neighbor,w in g[node].items():
            if neighbor not in prev:heapq.heappush(candidates,(d+w,neighbor,node))
    else:raise ValueError((line,start,end,'no path'))
    path=[]
    while node is not None:
        path.append(node)
        node=prev[node]
    path.reverse()
    where={p:i for i,p in enumerate(path)}
    stops=[]
    for name in stations[line]:
        for node,center in seeds(name):
            if node in where:
                stops.append((where[node],name))
                break
    # Oji is on the parallel station segment. Tie it to the closest main-line point.
    if line=='関西線' and end=='JR難波' and '王寺' not in dict(stops).values():
        offset,i=min((dist(x,p),i) for x in stations[line]['王寺'][0] for i,p in enumerate(path))
        assert offset<130
        stops.append((i,'王寺'))
    return path,sorted(stops)

# Keep actual operators distinct. Each chain ends at a station or operating boundary.
sections=[
('ka','関西線','名古屋','亀山'),('kb','関西線','亀山','加茂'),('kc','関西線','加茂','JR難波'),
('ng','東海道線','名古屋','岐阜'),('ta','高山線','岐阜','猪谷'),('tb','高山線','猪谷','富山'),
('ha','北陸線','米原','敦賀'),('hb','ハピラインふくい線','敦賀','大聖寺'),
('hc','IRいしかわ鉄道線','大聖寺','倶利伽羅'),('hd','あいの風とやま鉄道線','倶利伽羅','市振'),
('he','日本海ひすいライン','市振','直江津'),
('ya','上越線','越後湯沢','六日町'),('hh','ほくほく線','六日町','犀潟'),('yn','信越線','犀潟','直江津'),
('oa','大糸線','松本','南小谷'),('ob','大糸線','南小谷','糸魚川'),
('ke','京葉線','東京','蘇我'),('kw','京葉線','市川塩浜','西船橋'),('ks','京葉線','西船橋','南船橋'),
('sb','外房線','蘇我','勝浦'),('tg','東金線','大網','成東'),
('mb','武蔵野線','新小平','与野'),('mu','武蔵野線','府中本町','西船橋'),('mc','中央線','八王子','国立'),('my','東北線','与野','大宮')]
lines={r[1] for r in sections}
graph=defaultdict(lambda:defaultdict(dict))
stations=defaultdict(lambda:defaultdict(list))
if __name__=='__main__':
    load(Path(sys.argv[1]))
    for key,line,a,b in sections:
        try:
            path,stops=chain(line,a,b)
            print(key,len(path),round(sum(map(dist,path,path[1:]))/1000,2),' '.join(x for i,x in stops))
        except ValueError as e:print(e)
