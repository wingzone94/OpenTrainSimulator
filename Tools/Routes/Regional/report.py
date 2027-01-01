"""Materialize the actual menu, formations, calls and review queues. No estimated completions."""
import csv,json,sys
from pathlib import Path
from collections import Counter,defaultdict
run=Path(sys.argv[1])
base=Path('Reports/RegionalExpansion')
base.mkdir(parents=True,exist_ok=True)
def read(name):
    return list(csv.reader((run/name).open(),delimiter='\t'))
def write(file,headers,rows):
    with (base/file).open('w',encoding='utf8',newline='') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(headers.split())
        w.writerows(rows)
old=read('old.tsv')
alltrips=read('new.tsv')
assert len(old)==323 and len({x[1] for x in old})==107
assert sorted(old)==sorted(x for x in alltrips if int(x[0])<323)
assert len({x[1] for x in alltrips})==155 and len(alltrips)==421
east=read('east.tsv')
assert len(east)==90 and len({r[1] for r in east})==9
write('TOZAI_EAST.csv','slot service kind station m side error_m track_spacing_m',east)
info={
'関西本線':(8,'名古屋市街・山間・大和路の推定。亀山と加茂で区切る','亀山・加茂の乗換動線、キハ120・75、環状線直通、年代別配線'),
'高山本線':(10,'宮トンネル・4信号場と河川を近似。岐阜・猪谷を接続','飛騨川・宮川、鉄橋、積雪、岐阜の方向転換、旧ひだのキハ85'),
'旧北陸本線':(10,'北陸・頸城トンネルと旧線の一体運転。現行事業者は駅間表参照','交流・直流切替、第三セクター境界、寝台・特急編成と固有ダイヤ'),
'ほくほく線':(5,'14坑道と河川橋を近似。越後湯沢・直江津・金沢接続','信号場、坑口、美佐島、高速走行、HK100・681・683'),
'大糸線':(8,'南小谷で電化境界。仁科三湖と西側18坑道を近似','仁科三湖・北アルプス・姫川、積雪、キハ120・52'),
'京葉線':(5,'東京地下・湾岸高架と河川、蘇我から勝浦・大網経由成東','誉田の分割併合の実機映像、外房・東金の橋梁と景観、正確な配線'),
'武蔵野線':(5,'小平・東村山・大宮支線の地下、国立掘割、むさしの号とドリーム','国立支線実測、与野の合流、分岐器、ホーム、当時の編成と停車駅')}
checks={'東西線':'快速通過線、駅柵、勾配、荒川・中川、橋脚、妙典、原木中山、西船橋',
'横須賀':'田浦ドア、逗子分割、大船・横浜・新川崎・武蔵小杉・品川・東京地下・千葉の配線と車窓',
'小田急江ノ島':'藤沢のスイッチバック、乗換と開扉、対向車、可動計器'}
rows=[];summary=defaultdict(list)
for r in sorted(alltrips,key=lambda x:int(x[0])):
    n,path,service,line,origin,end,formation,cars,kind,count,transfer=r
    trial=int(n)>=323
    label='関西本線' if line=='大和路線（関西本線）' else line.split('（')[0]
    size,scene,todo=info[label] if trial else (8 if label=='関西本線' else 5,'既存の景観と専用区間。RC5候補の映像で要照合',next((v for k,v in checks.items() if k in line),'停車位置・ホーム・開扉・対向・架線・乗換・車窓'))
    era='既存運用・年代別確認要'
    if trial:
        era=('架空運用' if '架空' in kind else '復刻想定・創作時刻' if '復刻' in kind or '旧型' in kind or 'あずさ' in kind else
             '試走・代走含む' if '試走' in kind else 'ゲーム用時刻・実在ダイヤ未照合')
    rows.append(r+['部分実装' if trial else '実装済み（経路・運用）',era,scene,todo,size,'未配賦','実機検証待ち','未完了'])
    summary[line].append(r)
write('ROUTE_COVERAGE.csv','番号 経路ID 列車ID 路線 始発 終着 編成ID 両数 種別 停車駅数 乗換案内駅数_始発除く 実装区分 運用区分 景観 未完の範囲 上限GB 専用容量 RC5実機 総合判定',rows)
with (base/'IMPLEMENTATION_STATUS.md').open('w') as f:
    f.write('# RC5候補 実装状況\n\n[RC5の修正内容と検証範囲](RC5_INTEGRATION.md) · [試験結果](TEST_RESULTS.md)\n\n')
    for label,items in [('拡張前',old),('拡張後',alltrips)]:
        f.write(f'{label}は {len(set(r[1] for r in items))} 経路、{len(items)} 列車、{sum(int(r[9]) for r in items):,} 停車枠。始発を除く乗換先表示ありは延べ {sum(int(r[10]) for r in items):,} 駅。\n\n')
    f.write('比較元はPR #3先端 e645dd5 の運行枠。メニューを構築して再集計した。経路数は方向・系統を含み、物理的な路線長を意味しない。従来323列車の番号と表示、編成、停車数を同一ソースの拡張有無で照合した。\n\n')
    f.write('新規7群で、全区間・上下の運行、分岐・停車、電源・ホーム・扉、実物との一致、車両、全景観の映像、両OSの性能・配布まで全条件を満たすのは **0/7（0%）**。暫定試走・代走を含む。各路線の実装済み区間、未確認事項、車両と容量は [列車別表](ROUTE_COVERAGE.csv) と [駅間表](REGIONAL_LEGS.csv) を参照。\n\n')
    f.write('|メニュー群|経路|列車|編成数|走行データ|RC5実機・動画全区間|\n|---|---:|---:|---:|---|---|\n')
    for line,items in summary.items():
        f.write(f'|{line}|{len(set(r[1] for r in items))}|{len(items)}|{len(set(r[6] for r in items))}|'+('部分実装・実機待ち' if all(int(r[0])>=323 for r in items) else '既存＋部分実装・実機待ち' if any(int(r[0])>=323 for r in items) else '既存経路あり')+'|未認定|\n')
progress=json.loads(Path('docs/VEHICLE_MODEL_PROGRESS.json').read_text())
vehicles=progress['vehicles']
assert len(vehicles)==272
units=[]
for k,r in vehicles.items():
    v=r['mac_rc4']
    signals=r['breakdown']
    units.append([k,r['name'],v['subseries'],v['formation'],v['role'],v['cars'],r['initial'],r['latest'],r['best'],
                  *[signals[a] for a in 'ABCDEFG'],len(v['bodies_and_desks']),len(v['desks']),
                  '未認定',' '.join(v['images']),r.get('rc5',{}).get('source',v['reference'][0] if v['reference'] else ''),r.get('rc5',{}).get('expected',v['issue']),r.get('rc5',{}).get('next',r['next'])])
portions=progress['rc5_portions']
assert {v['formation'] for v in portions.values()}=={'f_keiyo_4','f_keiyo_6','f_keiyo_4_6'}
for key,v in portions.items():
    assert len(v['bodies'])==v['cars'] and key not in vehicles
    units.append([key,v['name'],'5000番台',v['variant'],v['role'],v['cars'],v['initial'],v['latest'],v['best'],
                  *[v['breakdown'][a] for a in 'ABCDEFG'],len(set(v['bodies']+v['desks'])),len(v['desks']),v['status'],
                  ' '.join(v['images']),v['sources'][0],v['issue'],v['next']])
write('VEHICLE_STATUS.csv','ID 形式 番台 編成参照 運用 両数 初期 最新 最高 A B C D E F G 再取込部品数 運転台対象数 合否 画像 参考URL 課題 次作業',units)
requested=['313 315 キハ120 221 201 キハ75','キハ25 キハ75 キハ120 HC85 キハ85',
           '521 413 415-800 475 681 683 485 489 EF81 24 285','HK100 681 683-8000',
           'E127 E353 E257 211 キハ120 キハ52','103 201 205 209-500 E231-0 E233-1000 E233-5000','103 201 205 209-500 E231-0 E233-1000 E233-5000']
import re
# A through service has just one menu group. For an otherwise unassigned
# Keiyo family, check the actual path for a Keiyo main or branch leg.
# Calling at Nishi-Funabashi alone does not establish use of Keiyo track.
with (base/'REGIONAL_LEGS.csv').open(encoding='utf8',newline='') as f:
    keiyo_paths={'p_b3_'+leg['key'] for leg in csv.DictReader(f)
                 if leg['section'] in ('ke','kw','ks') and int(leg['end_m'])>int(leg['start_m'])}
keiyo_through=[r for r in alltrips if int(r[0])>=323 and r[1] in keiyo_paths
               and r[3].split('（')[0]=='武蔵野線']
coverage=[]
for line,series in zip(info,requested):
    runs=[r for r in alltrips if int(r[0])>=323 and (r[3]==line or r[3].startswith(line+'（') or (line=='関西本線' and r[3]=='大和路線（関西本線）'))]
    for family in series.split():
        pattern='^f_'+family.lower().replace('-','_')+'(?:_|$)'
        if family=='24':pattern='^f_ef81_24$'
        if family=='209-500':pattern='^f_209_(500|keiyo|musashino)$'
        if family=='E231-0':pattern='^f_e231_(0|musashino)$'
        if family.startswith('キハ'):pattern='^f_kiha'+family[2:]+'$'
        if family=='E233-5000':pattern='^f_(e233_5000|keiyo_(4_6|6|4))$'
        forms=sorted(set(r[6] for r in runs if re.search(pattern,r[6])))
        status='運用あり・番台と塗装は個別確認' if forms else '当該路線への割当未実装'
        if line=='京葉線' and not forms:
            through=[r for r in keiyo_through if re.search(pattern,r[6])]
            if through:
                forms=sorted({r[6] for r in through})
                slots='・'.join(str(n) for n in sorted({int(r[0]) for r in through}))
                status=f'武蔵野線直通（{slots}）で京葉線の一部区間のみ走行・京葉線専用割当は未対応'
        coverage.append([line,family,' '.join(forms),status,'未認定'])
write('REQUESTED_FLEET.csv','路線 指定形式 運用編成 実装状態 個別合否',coverage)
print('paths / trips / menu groups / vehicles',len(set(r[1] for r in alltrips)),len(alltrips),len(summary),len(units))
