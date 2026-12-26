"""Create private CSV evidence sheets without copying source images.
Agreement of long-axis drawing inputs and evidence of individual vehicles
are deliberately separate. Absent data never becomes a passing check.
"""
from pathlib import Path
from urllib.parse import urlparse
import argparse,csv,json,re
from collector_layout import layout,dest,drive,root,docs
types={'113':'113系 横須賀色','E217':'E217系','E235':'E235系1000番台'}
types.update(re.findall(r'\{"(\w+)","([^"]+)",\d+,', (drive/'TrafficPlan.h').read_text().split('constexpr Series Types[]={',1)[1].split('};',1)[0]))
f=json.loads((docs/'formations.json').read_text())
d=json.loads((docs/'vehicle_spec.json').read_text())
driver=json.loads((root/'Tools/RailArt/stock.json').read_text())
verified,fail,unknown,absent='照合済','不一致','未確認','非該当'
fields=['車番','向き','実寸','扉位置','窓位置','帯','表示器','台車','床下','屋根','車内','運転台','出典','利用条件']
statuses=[verified,fail,unknown,absent]
def csv_out(path,rows):
    with path.open('w',encoding='utf-8-sig',newline='') as stream:
        w=csv.DictWriter(stream,fieldnames=rows[0].keys(),lineterminator='\n')
        w.writeheader();w.writerows(rows)

def part(id,i,n):
    first,last=i==1,i==n
    if id in ('113','E217','E235'):
        if i in (1,11,12,15):return 'Front' if i in (1,12) else 'Rear'
        return ('Green5' if i==7 else 'Green4' if i==8 else 'Coach')
    if id=='E2337000':return 'Rear' if first else 'Front' if last else 'Coach'
    if id=='E231s':
        if i in (10,11):return 'Rear' if i==10 else 'Front'
        if i in (4,5):return 'Double'
    if id=='285':
        if i in (7,8):return 'Link'
        return ['Front','Coach','Solo','Suite','Seats','Coach','Rear'][(i-1)%7]
    if id=='373' and i in (3,4):return 'Link'
    if (id=='2090K' and i==6) or (id=='205Y' and i==2):return 'Six'
    if id in ('E2310','E231900') and i==5:return 'Six'
    return 'Front' if first else 'Rear' if last else 'Coach'

def ide(id,i):
    if id in ('113','E217','E235'):
        return str(12-i) if i<=11 else '増'+str(16-i)
    if id in ('285','373','E231s','N700S','N700A','E2337000','2090K','209500K','E2331000','205Y','E2336000','E2350'):return str(i)
    if id in ('E233Boso','E259'):return str(7-i)
    return '資料順'+str(i)

def dimensions(id,i,n,body):
    spec=d[id]
    end=body in ('Front','Rear','Link')
    green=body in ('Double','Green4','Green5')
    length=spec.get('green') if green and spec.get('green') else spec['head' if end else 'mid']
    width=spec.get('gwidth',spec['width']) if green else spec['width']
    height=spec['height'] if end else spec.get('midHeight',spec['height'])
    # Independent model inputs. Exactness of numbers does not verify photos.
    if id in driver:
        t=driver[id]
        if green:t=t[body.lower()]
        door=t.get('doors',t.get('cabDoors' if end else 'ordinaryDoors',[]))
        centre=' '.join(str(round(x*1000.)) for x in door)
        return length,width,height,round(1000.*t['pitch']),round(1000.*t['width']),centre
    pitch=(18000 if id=='Keikyu1000' else (27350 if end else 25000) if id in ('N700A','N700S') else
           (21670 if end else 21300) if id=='285' else 21300 if id=='373' else
           (21430 if end else 20500) if id=='E259' else
           {'Metro05':20270,'Metro07':20070,'Metro15000':20520}.get(id,20000) if end else 20000)
    modelwidth={'2090K':2800,'209500K':2950,'E2331000':2950,'205Y':2800,'E2336000':2950,'E2350':2950,
        '115':2900,'215':2900,'209500':2950,'209900':2800,'2092000':2800,
        'E2310':2950,'E231900':2950,'E231s':2900 if green else 2950,
        'Metro05':2850,'Metro07':2850,'Metro15000':2850,'Metro5000':2800,
        'E257500':2946,'E1310':2950,'E1311000':2778,'E2337000':2950,'N700S':3360,
        'N700A':3360,'Keikyu1000':2830,'285':2935,'373':2947,'E233Boso':2950,'E259':2946}[id]
    centres=[]
    if id=='Keikyu1000':centres=[-6470,-430,5510] if end else [-6360,0,6360]
    elif id in ('E2337000','E2331000','E2336000'):centres=[-7410,-2470,2470,6080] if end else [-7410,-2470,2470,7410]
    elif id=='E2350':centres=[-7240,-2820,1600,6020] if end else [-7200,-2400,2400,7200]
    elif id=='115':centres=[-7000,-260,6480] if end else [-7000,0,7000]
    elif id=='215' or green:centres=[-7770,6140 if end else 7770]
    elif body=='Six':centres=[-8000,-4800,-1600,1600,4800,8000]
    elif id=='E257500':centres=[-8020,6090] if first_body(body) else [-8020]
    elif id in ('N700S','N700A'):centres=[-12175,-1525] if end else [-11000,11000]
    elif id=='285':centres=[-8519]
    elif id=='373':centres=[-7521,6137 if end else 7521]
    elif id=='E259':centres=[-8811]+([7389] if body=='Rear' else [] if end else [8721])
    elif end:centres={'Metro07':[-7750,-3080,1610,6220],'Metro15000':[-7740,-3080,1580,6240]}.get(id,[-7680,-2970,1740,6450])
    else:centres=[-7305,-2435,2435,7305]
    return length,width,height,pitch,modelwidth,' '.join(map(str,centres))
def first_body(body):return body=='Front'
def record(path):
    assert len(types)==32 and types.keys()==f.keys()==d.keys()
    assert layout()[0]==dest.read_text()
    path.mkdir(exist_ok=True,parents=True)
    fleet=[];cars=[];sources=[];review=[];candidate=[];shot=[]
    for ix,key in enumerate(types):
        item=f[key];spec=d[key];model=types[key];n=len(item['ids'])
        nknown=sum(x!='?' for x in item['ids'])
        origin=item['source']
        label='運転' if ix<3 else '対向・並走'
        group='初期22枠' if ix<22 else '追加4枠' if ix<26 else '神奈川追加5枠' if ix<31 else '総武線追加1枠'
        paired=key in ('113','E217','E235','E231s','285','373')
        linked='同日の併結記録あり' if paired and key not in ('113','373') else '相手特定待ち' if paired else '単独ユニット'
        if not item['date']:photo='撮影年月未確定'
        elif '（' in item['date']:photo='撮影日未確定'
        elif item['side']:photo='同日・編成側面あり'
        else:photo='日付記録あり・資料範囲要照合'
        base={'区分':group,'種別':label,'形式ID':key,'形式':model}
        sources_map={}
        def source(url,role):
            if not url:return ''
            assert url.startswith(('https://','http://')),url
            if url not in sources_map:
                rid=f'{ix+1:02d}-{len(sources_map)+1:02d}'
                sources_map[url]=rid
                sources.append({**base,'資料ID':rid,'役割':role,'掲載元':urlparse(url).netloc,
                    '参照先':url,'参照日':'2026-12-19','使用範囲':'編成・形状の照合のみ。写真、図版、ロゴの取込みなし',
                    '掲載物の再利用許諾':'未確認','公開判定':'非公開限定'})
            return sources_map[url]
        photoID=source(origin,'編成番号・車番資料')
        source(item['reference'],'形式・写真資料')
        source(item['extra'],'補足・時期資料')
        dimID=source(spec['ref'],'車両寸法の参考値')
        for tag in ('width_ref','green_reference','length_ref','body_ref'):
            source(spec.get(tag),{'width_ref':'幅','green_reference':'グリーン車','length_ref':'長さ','body_ref':'車体区分'}[tag])
        gearIDs=' '.join(source(v,'集電機器') for v in spec['collectors_sources'])
        for record in spec.get('side_refs',[]):source(record['url'],record['role'])
        refCount=len(sources_map)
        audit={**base,'基準年月':item['epoch'],'編成候補':item['train'],'撮影・記録日':item['date'] or '確認待ち',
            '写真の範囲':photo,'撮影面':item['side'] or '確認待ち','記載順':item['toward'],'両数':n,
            '車番記載数':nknown,'車番記載率':f'{nknown/n:.1%}','併結確認':linked,
            '形式の一次資料':'あり' if item['primary'] else '確認待ち','参照数':refCount,
            '選定根拠と保留':item['note'],'寸法の注意':spec['note'],'集電装置の注意':spec['collectors_note'],
            '完全準拠':'保留','照合元':origin}
        fleet.append(audit)
        for c,reason,certainty in [(item['train'],item['note'],photo),(item['alt'],'比較候補。採用編成の不明な部分をこの車で補わない','写真・改造時期を未照合')]:
            if not c:continue
            active=c==item['train']
            candidate.append({**base,'候補編成':c,'段階':'暫定採用' if active else '予備候補','撮影年月と編成の確度':certainty,
                '車番資料の記載率':audit['車番記載率'] if active else '未集計','形式の一次資料':audit['形式の一次資料'] if active else unknown,
                '理由・残課題':reason,'出典':origin if active else ''})
        for idx,number in enumerate(item['ids'],1):
            body=part(key,idx,n);cab=body in ('Front','Rear','Link')
            length,width,height,pitch,mw,doors=dimensions(key,idx,n,body)
            evidence=number!='?'
            if not evidence:length=width=height=None
            gear=spec['collectors'].get(str(idx),'')
            prefix={**base,'基準年月':item['epoch'],'編成':item['train'],'資料順':idx,'号車・位置':ide(key,idx),
                    '車番候補':number if evidence else '未特定','編成方向':item['toward'],'形状':body}
            door_count=len(doors.split())
            def check(a,b):
                return unknown if a is None else '参考値一致' if a==b else fail
            # This denominator counts the presence of a specific kind of
            # source, irrespective of whether the model matches it.
            evidence_bits=[evidence,evidence and bool(item['side']),length is not None,width is not None,height is not None,
                bool(gear) and evidence,evidence and bool(item['side']) and bool(item['date'])]
            cars.append({**prefix,'資料項目あり':sum(evidence_bits),'資料項目数':len(evidence_bits),
                         '資料充足率（7項目）':f'{sum(evidence_bits)/len(evidence_bits):.1%}',
                         '参考連結面間mm':length or '','参考車幅mm':width or '','参考高さmm':height or '',
                         '設計連結面間mm':pitch,'設計車体幅mm':mw,'連結面間の数値比較':check(length,pitch),
                         '車幅の数値比較':check(width,mw),'設計扉中心mm':doors,'設計片側旅客扉数':door_count,
                         '集電装置案':gear or 'なし（案）','編成資料':photoID,'寸法資料':dimID,'屋根資料':gearIDs,
                         '資料の扱い':'非公開の目視照合のみ','出典URL':origin,'当該号車の完全準拠':'保留'})
            state={k:unknown for k in fields}
            if not cab and evidence:state['運転台']=absent
            if evidence and (check(length,pitch)==fail or check(width,mw)==fail):state['実寸']=fail
            if evidence:state['出典']=verified
            note='中間車で制御車・運転台の設定なし。根拠は編成資料 '+photoID if state['運転台']==absent else ''
            if not evidence:note='組合せが未確定。車体と機器の配置は試作値'
            if label=='対向・並走':
                # The traffic shell has no independently modelled passenger compartment.
                state['車内']=fail
                if cab:state['運転台']=fail
            review.append({**prefix,**state,'非該当の根拠と注記':note,'完全準拠':'保留','参照':photoID})
        for view in ['正面','後面','左側面','右側面','屋根','床下','車内','運転台']:
            shot.append({**base,'基準年月':item['epoch'],'編成':item['train'],'視点':view,'比較画像':'','焦点距離・基準点':'未記録',
                       '対応資料':photoID,'照合結果':unknown,'状態':'NOT TESTED'})
    assert len(fleet)==32 and len(cars)==308 and len(review)==308 and len(shot)==256
    assert all(r[k] in statuses for r in review for k in fields)
    assert all(r['非該当の根拠と注記'] for r in review if absent in r.values())
    for sheet,rows in [('01_形式別',fleet),('02_候補比較',candidate),('03_号車別',cars),
            ('04_照合状態',review),('05_資料と権利',sources),('06_撮影条件',shot)]:
        csv_out(path/(sheet+'.csv'),rows)
    print(f'PASS 32 families, {len(cars)} vehicles, {len(sources)} evidence sources, 0 certified')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('dir',type=Path);record(p.parse_args().dir)
