"""Compile continuous game schedules from existing city surveys (times are fictional)."""
from pathlib import Path
import re
from collections import defaultdict
root=Path(__file__).resolve().parents[2]/'Source/OTGame/Private/Drive'
read=lambda name:(root/(name+'.inl')).read_text()
stops=read('CityStops')
shapes=read('CityShapes')
corr=re.findall(r'Route::(\w+),"(.+?)","(.+?)","(.+?)",',read('CityCorridors'))
parts=re.findall(r'\{"(\w+)",(\d+),(\d+),(\d+),(\d+),(true|false),"([A-Z]+)"',shapes)
lanes=re.findall(r'\{"([.a-z]+)","([.a-z]+)"',shapes)
assert len(parts)==len(corr)==len(lanes)-4
out=defaultdict(list)
def emit(kind,line):
    out[kind].append('    '+line)
routes=[
 ('TokyoOtsuki','中央線快速','ChuoRapidJr','ch ce','Otsuki','Otsuki'),
 ('OtsukiTokyo','中央線快速','ChuoRapidJr','-ce -ch','Board','TokyoRapid'),
 ('TorideOdawara','常磐緩行・千代田・小田原線','ChiyodaLocal','cu od','Local','JobanOdawara'),
 ('OdawaraToride','小田原・千代田・常磐緩行線','ChiyodaLocal','ou cy','Toride','120'),
 ('TorideTama','常磐緩行・千代田・多摩線','ChiyodaLocal','cu od ot','Karakida','JobanTama'),
 ('TamaToride','多摩・千代田・常磐緩行線','ChiyodaLocal','oy ou cy','Toride','120'),
 ('ShinjukuSea','小田急江ノ島線','OdakyuEno','od oe of','Enoshima','117'),
 ('SeaShinjuku','小田急江ノ島線','OdakyuEno','oz ow ou','LocalUp','107'),
 ('ShinjukuTama','小田急多摩線','OdakyuTama','od ot','Karakida','118'),
 ('TamaShinjuku','小田急多摩線','OdakyuTama','oy ou','LocalUp','107')]
def table(name):
    return stops.split(' '+name+'[]={')[1].split('};')[0]
def rows(key):
    idx=next(i for i,c in enumerate(corr) if c[1]==key.strip('-'))
    name=corr[idx][0]
    raw=re.findall(r'\{"([^"]+)","([^"]+)",(\d+),(-?\d+),(-?\d+)\}',table(name+('Rapid' if name=='ChuoRapid' else '')+'Stops'))
    return idx,[(k,n,int(m),int(a),int(d),i) for i,(k,n,m,a,d) in enumerate(raw)]
for j,(route,label,group,path,sign,train) in enumerate(routes):
    key='x'+str(j)
    model='SeriesE233_0' if j<2 else 'Odakyu4000'
    svc='svc_b3_'+key+'_through'
    segments=[rows(k) for k in path.split()]
    def seam(i):
        a,b=segments[i][1],segments[i+1][1]
        return next(x[1] for x in a if x[1] in {y[1] for y in b})
    result=[];bands=[];forms='';plates=[];near=['','']
    for h,(idx,points) in enumerate(segments):
        name,_,line,company=corr[idx]
        reverse=path.split()[h].startswith('-')
        if reverse:points=points[::-1]
        names=[x[1] for x in points]
        start=names.index(seam(h-1)) if h else names.index('大月') if j==1 else 0
        end=names.index(seam(h)) if h+1<len(segments) else names.index('大月') if j==0 else len(names)-1
        run=points[start:end+1]
        m0,m1=run[0][2],run[-1][2]
        lo,hi=sorted((m0,m1))
        base=0;time=0
        if result:
            assert result[-1][1]==run[0][1]
            base=result[-1][2]
            time=result[-1][3]+(150 if run[0][1]=='藤沢' else 60)
            result[-1][4]=time
        emit('Segments',f'{{Route::{route},Route::{name},{base},{m0},{m1},"{line}"}},')
        chain,_,station,board,_,turned,pattern=parts[idx]
        for node,n,m,a,d,i in run[int(h>0):]:
            if a>=0:
                a,d=(run[0][3]-d,run[0][3]-a) if reverse else (a-run[0][4],d-run[0][4])
                a+=time;d+=time
            result.append([node,n,base+abs(m-m0),a,d])
            plates.append(int(board)+int(station)+(len(pattern)-1-i if turned=='true' else i))
            form=pattern[i]
            if (turned=='true')!=reverse:form=form.translate(str.maketrans('SLR','ZRL'))
            forms+=form
            for side in range(2):near[side]+=lanes[idx][side^reverse][i]
        def span(a,b):
            a=max(lo,int(a));b=min(hi,int(b))
            if a>=b:return None
            return (base+hi-b,base+hi-a) if reverse else (base+a-lo,base+b-lo)
        limits=re.findall(r'\{(\d+),(\d+)\}',table(name+'Limits'))
        for k,(a,v) in enumerate(limits):
            interval=span(a,limits[k+1][0] if k+1<len(limits) else hi)
            if interval:bands.append((interval[0],int(v)))
        for a,b,title in re.findall(r'BranchRoute::'+name+r',(\d+),(\d+),"([^"]+)"',read('CityTunnels')):
            t=span(a,b)
            if t:emit('Tunnels',f'{{BranchRoute::{route},{t[0]},{t[1]},"{title}"}},')
        for kind in ['Lanes','Quads','Singles']:
            section=shapes.split(' City'+kind+'[]={')[1].split('};')[0]
            for data in re.findall(r'\{'+str(idx)+r',([-0-9,]+)\}',section):
                *front,a,b=map(int,data.split(','))
                t=span(a,b)
                if t:
                    if reverse and front:front[0]*=-1
                    emit(kind,'{'+','.join(map(str,[len(parts)+j+(4 if front else 0),*front,*t]))+'},')
        for at in re.findall(r'Route::'+name+r',-1,stock\(data::TrainSeries::\w+\),(\d+)\}',(root/'BranchMeets.h').read_text()):
            if lo+500<int(at)<hi-500:emit('Meets',f'{{Route::{route},-1,stock(data::TrainSeries::{model}),{base+abs(int(at)-m0)}}},')
    result[0][3:]=[0,0]
    result[-1][4]=result[-1][3]
    assert len(set(r[0] for r in result))==len(result)
    dest=result[-1][1]
    print(route,len(result),result[-1])
    emit('Enums',route+',')
    emit('Parts',f'{{"{key}",0,0,0,{result[-1][2]},false,"{forms}"}},')
    emit('Sides','{"'+'","'.join(near)+'"},')
    emit('Boards','{'+','.join(map(str,plates))+'},')
    emit('Stops','inline constexpr Stop '+route+'Stops[]={')
    for node,n,m,a,d in result:emit('Stops',f'    {{"{node}","{n}",{m},{a},{d}}},')
    emit('Stops','};')
    emit('Stops','inline constexpr Band '+route+'Limits[]={'+','.join('{%d,%d}'%b for b in sorted(bands))+'};')
    emit('Corridors',f'{{Route::{route},"{key}","{label}","{corr[segments[0][0]][3]}",{route}Stops,{len(result)},{route}Limits,{len(bands)}}},')
    pattern=',"rapid"' if j<2 else ''
    emit('Services',f'{{Route::{route},stock(data::TrainSeries::{model}),"{dest}",{425+13*j},"{svc}"{pattern}}},')
    emit('Groups',f'case R::{route}:return {group};')
    emit('Signs',f'case Route::{route}:return oncoming?"{routes[j^1][4]}":"{sign}";')
    hail='east' if j in (0,1,2,4) else 'odakyu'
    intro='Train_'+train if train else ''
    emit('Speech','{"'+svc+'","","Hail_'+hail+'","'+intro+'",{"","",""},{"Priority","Manner",""},{{0,""},{0,""}}},')
for kind,lines in out.items():
    (root/('Through'+kind+'.inl')).write_text('// Generated by Tools/Routes/through.py\n'+'\n'.join(lines)+'\n')
