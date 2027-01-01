"""Append yet-unscored RC4 families to the ledger without borrowing donor evidence."""
from pathlib import Path
import json,re
root=Path('Source/OTGame/Private/Drive')
p=Path('docs/VEHICLE_MODEL_PROGRESS.json')
ledger=json.loads(p.read_text())
vehicles=ledger['vehicles']
stock=(root/'BranchStock.h').read_text().split('SeriesHK100,"hk100"',1)
rows=re.findall(r'Series(\w+),"([^"]+)","([^"]+)",(\d+),[^\n]+?,"(\w+)",\d+}', 'SeriesHK100,"hk100"'+stock[1])
assert len(rows)==22
source={'HK100':'https://www.hokuhoku.co.jp/hk100.html','HK681':'https://www.hokuhoku.co.jp/hakutaka.html',
        'HK683':'https://www.hokuhoku.co.jp/hakutaka.html','OT120':'https://www.city.itoigawa.lg.jp/uploaded/attachment/12007.pdf#page=9',
        'OT52':'https://www.city.itoigawa.lg.jp/uploaded/attachment/12007.pdf#page=9',
        'KB75':'https://ttakewebpage.com/archives/22718845.html',
        'K201':'https://www.jreast.co.jp/chiba/news/pdf/20110526heddoma-ku201.pdf'}
for series,code,name,count,mesh in rows:
    files=[str(f) for f in sorted(Path('Data/Coastal').glob(mesh+'_*.otm'))]
    if files:
        renderer='OTD3'
        issue='車体色、行先、共用運転台と実車の差、戸袋と扉の位置、点灯色を確認'
    elif mesh=='HR521':
        renderer='R521_M/T, JR521_Band, JR521_Leaf, HF_Head/Tail'
        issue='既存車体と帯・灯具の重なり、北陸仕様の色と表示を確認'
    else:
        renderer='RegionalBody.h'
        issue='車体断面、乗降口、運転台、室内と床下、台車、実機描画を個別照合'
    if mesh=='HR81':issue+='。日本海とトワイライトの客車組成と塗色を別に照合'
    if mesh in ('HK681','HK683'):issue+='。北陸架空運用の塗色と併結位置は要確認'
    if mesh=='OT120':issue+='。関西本線と大糸線の塗り分けは未確認'
    url=source.get(mesh)
    key='drive-'+code
    vehicles.setdefault(key,dict(name=name,variant=series,sources=[url] if url else [],focus=issue,bodies=files,overlay=None,
        initial=0,latest=0,best=0,breakdown=dict.fromkeys('ABCDEFG',0),iterations=[],changes=[renderer+' / '+mesh],
        deductions=['実機比較未実施'],renders=[],detail_study=None,validation={},approved=False,status='IMPROVING',
        next='編成と撮影時期を特定し、12視点と走行中の映像を比較',
        round3={'triangles_L0_before_after':{},'note':'RC4再点検で追加'},
        mac_rc4=dict(series=name,subseries=series,formation=mesh,reference_month=None,cars=int(count),role='drive',
            reference=[url,'運用・形式の参考。外観一致は未確認'] if url else [],search=None,bodies_and_desks=[],desks=[],
            images=[],issue=issue,conditions='rc4_regional_review',verified_in_motion=False,individual_review_complete=False)))
ledger['rc4_regional_review']=dict(base='a46071e',added=len(rows),open=sum(not r['approved'] for r in vehicles.values()),
    target='Intel Mac / Metal',runtime_evidence=None,windows=None,apple_silicon=None)
p.write_text(json.dumps(ledger,ensure_ascii=False,indent=2)+'\n')
print(len(vehicles),'review rows')
