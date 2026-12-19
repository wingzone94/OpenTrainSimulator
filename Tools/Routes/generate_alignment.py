"""Author the visual turn sequence for the built-in prototype. Optional offline
tool, uses the versioned N02 2025 UTF-8 release (JGD2011). No SDK or GIS
dataset is needed at runtime. Distribution and edits: docs/Alignment.md.
Source: MLIT, 国土数値情報（鉄道データ）2025, CC BY 4.0.
https://nlftp.mlit.go.jp/ksj/gml/datalist/KsjTmplt-N02-2025.html
"""
from zipfile import ZipFile
from math import degrees, atan2
import argparse, re, hashlib
from pathlib import Path
from collections import defaultdict
from math import hypot,cos,radians
import heapq,json

branches=[
 ('横須賀線','久里浜 衣笠 横須賀 田浦 東逗子 逗子 鎌倉 北鎌倉 大船'),
 ('東海道線','大船 戸塚 東戸塚 保土ヶ谷 横浜 新川崎 武蔵小杉 西大井 品川 新橋 東京'),
 ('総武線','東京 新日本橋 馬喰町 錦糸町 亀戸 平井 新小岩 小岩 市川 本八幡 下総中山 西船橋 船橋 東船橋 津田沼 幕張本郷 幕張 新検見川 稲毛 西千葉 千葉 東千葉 都賀 四街道 物井 佐倉'),
 ('成田線','佐倉 酒々井 成田 空港第2ビル 成田空港'),
 ('成田線','成田 久住 滑河 下総神崎 大戸 佐原 香取'),
 ('鹿島線','香取 十二橋 潮来 延方 鹿島神宮'),
 ('外房線','千葉 本千葉 蘇我 鎌取 誉田 土気 大網 永田 本納 新茂原 茂原 八積 上総一ノ宮 東浪見 太東 長者町 三門 大原 浪花 御宿 勝浦'),
 ('内房線','蘇我 浜野 八幡宿 五井 姉ヶ崎 長浦 袖ヶ浦 巌根 木更津 君津 青堀 大貫 佐貫町 上総湊 竹岡 浜金谷 保田 安房勝山 岩井 富浦 那古船形 館山')]

def dist(a,b):return hypot((a[0]-b[0])*111317*cos(radians((a[1]+b[1])/2)),(a[1]-b[1])*110958)
def trace(graph,src,target):
    d={src:0};heap=[(0,src)];prev={}
    while heap:
        cost,q=heapq.heappop(heap)
        if cost>d[q]:continue
        if q==target:
            path=[q]
            while q!=src:
                q=prev[q]
                path.append(q)
            return cost,path[::-1]
        for z,w in graph[q].items():
            v=cost+w
            if v<d.get(z,1e10):
                d[z]=v;prev[z]=q
                heapq.heappush(heap,(v,z))
    return 1e10,[]
def extract(rails,stations):
    routes={}
    for line,way in branches:
        nodes=way.split()
        graph=defaultdict(dict)
        choose=defaultdict(list)
        for k,_,pts in rails:
            if k!=line:continue
            for a,b in zip(map(tuple,pts),map(tuple,pts[1:])):
                graph[a][b]=graph[b][a]=dist(a,b)
        for k,n,pts in stations:
            if k!=line or n not in nodes:continue
            p=tuple((a+b)*.5 for a,b in zip(pts[0],pts[-1]))
            # Pick one of the station's OWN vertices. A spatially closer
            # point on the adjacent parallel line can introduce backtracking.
            v=min((tuple(a) for a in pts if tuple(a) in graph),key=lambda q:dist(q,p))
            choose[n].append(v)
        tab={v:(0,{}) for v in choose[nodes[0]]}
        for start,end in zip(nodes,nodes[1:]):
            opt={}
            for target in choose[end]:
                for src,(cum,ph) in tab.items():
                    cost,pts=trace(graph,src,target)
                    if cum+cost<opt.get(target,(1e10,))[0]:
                        opt[target]=cum+cost,{**ph,(start,end):pts}
            if not opt:
                raise ValueError((line,start,end))
            tab=opt
        total,path=min(tab.values(),key=lambda p:p[0])
        if not 9000.<total<92000.:raise ValueError(line)
        routes.update(path)
    return routes


ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/'Source/OTGame/Private/Drive'
ARCHIVE='aaf76af133b2e771e538fabc4646d2e443dc1d5a67b221382a28d744e706cc9f'
def read(path):
    if hashlib.sha256(path.read_bytes()).hexdigest()!=ARCHIVE:raise ValueError('expected N02-25_GML.zip')
    archive=ZipFile(path)
    company='東日本旅客鉄道'
    def items(layer):
        # This release has one GeoJSON feature per line. Read only the target
        # operator and the suitable sections inside the study area.
        rows=[]
        with archive.open(f'N02-25_GML/UTF-8/N02-25_{layer}.geojson') as f:
            for row in f:
                if company.encode() not in row:continue
                e=json.loads(row.strip().rstrip(b','))
                p=e['properties']
                if p['N02_004']!=company:continue
                pts=e['geometry']['coordinates']
                if not 34.78<=pts[0][1]<=36.23 or not 139.31<=pts[0][0]<=140.95:continue
                rows.append((p['N02_003'],p.get('N02_005'),pts))
        return rows
    return extract(items('RailroadSection'),items('Station'))

def guides():
    text=(OUT/'RouteGuide.h').read_text()
    return {(e,name.replace('ケ','ヶ')):int(m) for e,m,name in
        re.findall(r'\{"(e_\w+)",(\d+),"(.+?)","[^"]+",(?:true|false)\}',text)}
def resolve(segments,bundle):
    names={q['id']:q['name'].replace('ケ','ヶ') for q in bundle['nodes']}
    offsets=guides()
    result={}
    for edge in bundle['edges']:
        key=edge['id']
        src,dest=names[edge['from']],names[edge['to']]
        stations=next(line.split() for _,line in branches if src in line.split() and dest in line.split()
                      and line.split().index(src)<line.split().index(dest))
        sections=stations[stations.index(src):stations.index(dest)+1]
        shape=[];marks=[0.];length=0.
        for a,b in zip(sections,sections[1:]):
            q=segments[a,b]
            if len(q)!=len(set(q)):raise ValueError((a,b))
            if shape and shape[-1][1]!=q[0]:raise ValueError('not connected '+a)
            if not shape:shape.append((0.,q[0]))
            initial=length
            for p,n in zip(q,q[1:]):
                length+=dist(p,n)
                shape.append((length,n))
            if length-initial>dist(q[0],q[-1])*1.61:raise ValueError('detour '+b)
            marks.append(length)
        schedule=[(0,0.)]
        for i,n in enumerate(sections[1:-1],1):
            if (key,n) in offsets:schedule.append((i,offsets[key,n]))
        schedule.append((len(sections)-1,edge['lengthM']))
        anchors=[0]*len(marks)
        for (i,a),(j,b) in zip(schedule,schedule[1:]):
            if b<=a:raise ValueError(key)
            for k in range(i,j+1):
                anchors[k]=a+(b-a)*(marks[k]-marks[i])/(marks[j]-marks[i])
        bearings=[]
        j=0
        for (da,p),(db,q) in zip(shape,shape[1:]):
            if da>=marks[j+1] and j<len(marks)-2:j+=1
            def location(d):
                return anchors[j]+(d-marks[j])/(marks[j+1]-marks[j])*(anchors[j+1]-anchors[j])
            az=degrees(atan2((q[0]-p[0])*111317*cos(radians((p[1]+q[1])/2)),(q[1]-p[1])*110958))
            if bearings:
                prev=bearings[-1][2]
                az=prev+(az-prev+180.)%360.-180.
            bearings.append((location(da),location(db),az))
        result[key]=(edge['lengthM'],list(zip(sections,anchors)),bearings)
    return result

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('zip',type=Path)
    parser.add_argument('output',type=Path,help='New offline diagnostic JSON file')
    parser.add_argument('--route',choices=['yokosuka_local','yokosuka_sobu_network'],default='yokosuka_local')
    args=parser.parse_args()
    pack=json.loads((ROOT/'Data/Routes'/(args.route+'.json')).read_text(encoding='utf-8'))
    traces=resolve(read(args.zip),pack)
    data={}
    for key,(length,stations,bearings) in traces.items():
        if (not bearings or abs(bearings[0][0])>.01 or abs(bearings[-1][1]-length)>.01 or
            any(b<=a for a,b,_ in bearings) or any(abs(a[1]-b[0])>.01 for a,b in zip(bearings,bearings[1:]))):
            raise ValueError('invalid chainage '+key)
        data[key]=dict(length_m=length,anchors=stations,bearings=bearings)
    args.output.parent.mkdir(exist_ok=True,parents=True)
    with args.output.open('x',encoding='utf-8') as stream:
        json.dump(dict(source='国土数値情報（鉄道データ）2025 国土交通省',
                       url='https://nlftp.mlit.go.jp/ksj/gml/datalist/KsjTmplt-N02-2025.html',
                       licence='https://creativecommons.org/licenses/by/4.0/',
                       changes='抽出した駅間の方位を試作ゲームの距離に合わせて再配分',
                       route=args.route,offline_only=True,edges=data),stream,ensure_ascii=False,allow_nan=False)
    print(args.route,len(traces),'edges',sum(len(v['bearings']) for v in data.values()),'segments')
if __name__=='__main__':main()
