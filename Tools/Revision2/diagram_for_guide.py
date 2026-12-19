"""Build an offline, single-sheet trip reference with the same station list as the game.

The guide is usable before UE asset cooking. Pass the export from test_area to
compare the independent figure to the HUD and use its exact positions.
"""
import argparse
import csv
import json
from pathlib import Path
import re

ROOT=Path(__file__).resolve().parents[2]
DRIVE=ROOT/'Source/OTGame/Private/Drive'

def network():
    area=(DRIVE/'AreaNetwork.h').read_text()
    result={}
    for name,rows in re.findall(r'Point (\w+)\[\]=\{(.*?)\};',area,re.S):
        ps=[]
        for title,key,other,index in re.findall(r'\{"([^"]+)"(?:,"([^"]+)")?\}|(\w+)\[(\d+)\]',rows):
            ps.append((title,key) if title else result[other][int(index)])
        result[name]=ps
    return result

def schedules():
    main={}
    extra={}
    for path in ('Slice/kurihama_zushi_slice','Routes/yokosuka_local','Routes/yokosuka_sobu_network'):
        data=json.loads((ROOT/'Data'/(path+'.json')).read_text())
        lengths={edge['id']:edge['lengthM'] for edge in data['edges']}
        for s in data['services']:
            match=next(p for p in data['paths'] if p['id']==s['pathId'])
            distances=[0]
            for key in match['edgeIds']:distances.append(distances[-1]+lengths[key])
            table=[[v['nodeId'],distances[v['vertex']],v['arrS'],v['depS']] for v in s['calls']]
            target=extra if path.endswith('network') else main
            target[s['id']]=table
    base=main['svc_kimitsu_e235_local']
    rapid=base[:19]
    assert rapid[-1][0]=='tokyo' and rapid[-1][1]==38500
    start=rapid[-1][3]
    for metres,key,arrival in re.findall(r'\{"e_\w+","e_\w+",\d+,(\d+),"(\w+)","[^"]+",(\d+)\}',(DRIVE/'Sobu.h').read_text()):
        t=start+int(arrival)
        rapid.append([key,rapid[-1][1]+int(metres),t,t+(0 if key=='chiba' else 30)])
    assert len(rapid)==28 and rapid[-1][1]==60000
    returning=[['chiba',0,0,0]]
    for i in range(27,0,-1):
        key,dist,_,dep=rapid[i-1]
        arr=returning[-1][3]+rapid[i][2]-dep
        returning.append([key,60000-dist,arr,arr+(30 if i>1 else 0)])
    trip=base[5:19]
    a,t=trip[0][1],trip[0][3]
    local=[[k,m-a,max(0,x-t),y-t] for k,m,x,y in trip]
    local[-1][3]=local[-1][2]
    all_services={**{'svc_chiba_'+k:rapid for k in ('e235','e217','113')},
                  **{'svc_down_'+k:returning for k in ('e235','e217','113')},
                  'svc_zushi_tokyo_e235':local,**main,**extra}
    assert len(all_services)==23 and sum(map(len,all_services.values()))==403
    return all_services

def draw(net,calls):
    """Independent diagram in the 1280x720 HUD coordinates for a print preview."""
    rows=[]
    selected={c[0]:ix for ix,c in enumerate(calls)}
    through=net['through']
    used=[i for i,p in enumerate(through,1) if p[1] in selected]
    def on(i):return min(used)<=i<max(used)
    def link(x,y,X,Y,active=False,width=4):rows.append(['rail','',-1,x,y,X,Y,width,int(active)])
    def chain(points,active=False,width=4):
        for a,b in zip(points,points[1:]):link(*a,*b,active,width)
    def dot(x,y):rows.append(['dot','',-1,x,y,0,0,0,0])
    def label(text,x,y):rows.append(['caption',text,-1,x,y,0,0,0,0])
    def add(p,x,y,z=1.04,below=False,offset=0,style='station'):
        n=selected.get(p[1],-1)
        rows.append([style,p[0],n,x,y,z,int(below),offset,int(n>=0)])
    def flat(p,x,y,offset=-18):add(p,x,y,1.07,False,offset,'short')
    west=lambda i:60+61*(i-1)
    local=lambda i:54+57*(18-i)
    east=lambda i:54+48*(i-28)
    narita=lambda i:390+60*i
    branch='kashima_jingu' in selected
    inside='kimitsu' in selected
    outside='kazusa_ichinomiya' in selected
    both=inside or outside
    for i in range(1,19):link(west(i),127,west(i+1),127,on(i),6)
    chain([(west(19),127),(1208,127),(1238,157),(1238,216),(1210,244),(1184,244)],on(19),6)
    link(1184,244,1133,244,on(20),6)
    link(1133,244,local(1),244,on(21),6)
    left=local(1)
    indexes={p[0]:i for i,p in enumerate(through,1)}
    for i,p in enumerate(net['local'][2:],2):
        if p[0] in indexes:
            link(left,244,local(i),244,on(indexes[p[0]]-1),6)
            left=local(i)
    link(local(0),259,local(18),259)
    x=local(next(i for i,p in enumerate(net['local']) if p[0]=='西船橋'))
    chain([(x,259),(x,301),(x+89,301),(x+81,295)],False,3)
    link(x+89,301,x+81,307,False,3)
    label('東西線',x+48,315)
    link(54,244,54,380,both or on(28),5)
    link(54,380,54,486,both,5)
    for i in range(28,35):link(east(i),380,east(i+1),380,on(i),5)
    for i in range(14):link(narita(i),380,narita(i+1),380,branch and i<6,5)
    chain([(294,380),(294,500),(1170,500),(1170,380)])
    chain([(390,380),(390,483),(500,483)],on(35),5)
    link(500,483,654,483,on(36),5)
    link(390,448,714,448)
    chain([(750,380),(750,448),(1086,448)],branch,5)
    chain([(54,486),(77,460),(176,460)],inside)
    link(176,460,267,460,'tateyama' in selected)
    chain([(54,486),(77,529),(156,529)],outside)
    link(156,529,218,529,'ohara' in selected)
    link(218,529,267,529,'katsuura' in selected)
    for i in range(1,20):add(through[i-1],west(i),127,1.09)
    add(through[19],1184,244)
    add(through[20],1133,244)
    for i,p in enumerate(net['local']):
        ix=indexes.get(p[0])
        if ix:link(local(i),244,local(i),259,False,3)
        dot(local(i),259)
        if ix:add(through[ix-1],local(i),244)
        else:add(p,local(i),244,style='parallel')
    label('中央・総武線各停',1143,280)
    for i in range(29,36):add(through[i-1],east(i),380,1.03)
    for i in range(1,15):add(net['naritaEast'][i],narita(i),380)
    for i in range(1,10):add(net['abiko'][i],390+i*36,448,.91)
    for i in range(1,15):add(net['mainEast'][i],294+876*i/15,500,1.04,True)
    flat(through[35],500,483)
    flat(through[36],654,483)
    for i in range(1,5):flat(net['kashima'][i],750+84*i,448)
    for txt,x,y in [('鹿島線',1117,448),('成田線',970,402),('総武本線',1209,500),('内房',37,444),('外房',37,548)]:label(txt,x,y)
    flat(net['boso'][2],54,486,21)
    for i,x in zip([3,8,9,15,21],[80,129,176,222,267]):flat(net['uchibo'][i],x,460)
    for i,x in zip([4,10,15,18],[87,156,218,267]):flat(net['sotobo'][i],x,529,20)
    return rows

def figures(hud=None):
    net=network()
    services=schedules()
    actual={}
    if hud:
        with Path(hud).open(encoding='utf-8-sig') as f:
            rd=csv.reader(f)
            next(rd)
            for key,kind,name,*args in rd:
                actual.setdefault(key,[]).append([kind,name,int(args[0]),*map(float,args[1:])])
        assert set(actual)==set(services)
    names={id_:name for points in net.values() for name,id_ in points if id_}
    result={}
    for key,table in services.items():
        rows=draw(net,table)
        if actual:
            assert len(actual[key])==len(rows)
            for a,b in zip(actual[key],rows):
                assert a[:3]==b[:3] and all(abs(x-y)<.02 for x,y in zip(a[3:8],b[3:8])),(key,a,b)
                if b[0]=='rail':assert a[8]==b[8],(key,a,b)
            rows=actual[key]
        labels=[r[1] for r in rows if r[0] in ('station','short','parallel')]
        assert len(set(labels))==len(labels)
        assert all(p[0] in labels for group in ['through','local','mainEast','naritaEast','abiko','kashima'] for p in net[group])
        assert [r[1] for r in sorted((r for r in rows if r[2]>=0),key=lambda r:r[2])]==[names[r[0]] for r in table]
        label=' / '.join([names[table[0][0]]+' → '+names[table[-1][0]],'E235系' if '235' in key else 'E217系' if '217' in key else '113系'])
        if key.endswith('_local'):label+='　各駅版'
        if key.startswith('svc_') and key.rsplit('_',1)[0] in ('svc_narita_airport','svc_kashima_jingu','svc_kimitsu','svc_tateyama_113','svc_kazusa_ichinomiya','svc_ohara','svc_katsuura'):label+='　旧ダイヤ'
        result[key]=dict(title=label,calls=[[names[node],m,a,d] for node,m,a,d in table],diagram=rows)
    return result

def render(services):
    # Geometry is common. Store only stop indices and active rails per timetable.
    geometry=[[r[0],r[1],*r[3:8]] for r in next(iter(services.values()))['diagram']]
    choices=[]
    for s in services.values():
        rows=s['diagram']
        assert [[r[0],r[1],*r[3:8]] for r in rows]==geometry
        choices.append(dict(title=s['title'],calls=s['calls'],flags=[(r[8] if r[0]=='rail' else r[2]) for r in rows]))
    body=Path(__file__).with_name('diagram_for_guide.html').read_text()
    return body.replace('/*GEOMETRY*/',json.dumps(geometry,ensure_ascii=False)).replace('/*SERVICES*/',json.dumps(choices,ensure_ascii=False))

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('output',type=Path)
    p.add_argument('--hud',type=Path)
    a=p.parse_args()
    doc=figures(a.hud)
    a.output.write_text(render(doc),encoding='utf-8')
    print(len(doc),sum(len(s['calls']) for s in doc.values()),'HUD CSV' if a.hud else 'editorial diagram')
