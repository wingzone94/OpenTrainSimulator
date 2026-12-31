"""Merge the independently rebuilt roster and verified import records into the RC4 register.
Usage: python3 Tools/RailArt/register_rc4.py Saved/run (see docs/RC4.md)
"""
import csv
import json
import re
from pathlib import Path
import sys

root=Path(sys.argv[1])
progress=Path('docs/VEHICLE_MODEL_PROGRESS.json')
def read(p):
    return json.loads(p.read_text(encoding='utf8'))
j=read(progress)
rows=j['vehicles']
roster=read(root/'roster4.json')
searches=read(root/'searched.json')
imports=read(root/'imports.json')
otm=read(root/'otm-review.json')
newkey='drive-e233_5000'
active=roster[newkey]
rows.setdefault(newkey,dict(active,initial=0,latest=0,best=0,breakdown=dict.fromkeys('ABCDEFG',0),
    iterations=[],changes=['RC4 京葉線の試作。10両固定編成'],deductions=['独立した実機比較を未実施'],
    renders=[],detail_study=None,validation={},approved=False,status='IMPROVING',next=active['focus'],
    round3={'triangles_L0_before_after':{},'note':'RC4で新設'}))
assert rows.keys()==roster.keys() and len(rows)==250
assert not any(r['approved'] for r in rows.values())
study=root/'study/comparison'
with Path('Reports/RegionalExpansion/SOURCE_COMPARISON.csv').open(encoding='utf8') as f:
    views={row['candidate'] for row in csv.DictReader(f)}
refs={
 'meet-115':('https://ameblo.jp/kuniroku3/entry-11937314660.html','2010-11-27 豊田M40。6両、横須賀色。前面塗分けを水平化。撮影日の快速ヘッドマーク・時期別機器は未再現。'),
 'meet-285':('https://railfile.jp/west/formation/2020/06/285_i1_i3a.html','2020-06-02 I1＋I3。各7両の3・5両目の電動車位置を照合。機器メーカーの違いと個室の配置は保留。'),
 'yard-EbinaBlue':('https://raillab.jp/photo/514980','2026-02-01 4051Fの4551は参照例。4000形生成器を共有するが留置編成の同定資料はない。'),
 'yard-EbinaRed':('https://railfile.jp/odakyu/car/2019/10/70051.html','70051の展望部は参考。留置用の架空車を実車と同定しない。'),
 'meet-Metro05':('https://railfile.jp/tokyometro/formation/2025/07/05-143f.html','2025-07-13 05-143F。13次車と共用形状の正面・窓割り差を要照合。'),
 'meet-Metro07':('https://railfile.jp/tokyometro/formation/2025/07/07-106f.html','2025-07-13 07-106F。扉中心を生成器と同期。実寸と可動範囲は保留。'),
 'meet-Metro15000':('https://railfile.jp/tokyometro/formation/2025/07/15113f.html','2025-07-28 15113F。中間車の扉位置を同期。開口と戸袋は実測未確認。'),
}
for k,r in rows.items():
    active=roster[k]
    if r['bodies']!=active['bodies']:
        assert k in ['meet-115','drive-285','branch-285']
        r['round3']['bodies_before_rc4']=r['bodies']
        r['bodies']=active['bodies']
    variant=active['variant']
    period=re.search(r'(?:19|20)\d\d-\d\d',variant)
    formation=variant.split(' ')[0] if variant and '未確定' not in variant else None
    subtype=re.search(r'[0-9]+番台',r['name'])
    reference=refs.get(k)
    issue=r['focus'] or '編成固有の外装・内装・床下寸法の根拠を確認'
    if k==newkey:
        reference=(active['sources'][0],'ケヨ501の組成参考。ゲームは10両固定の架空運用。車体や屋根の個体差・時期は未確認。')
    if k.endswith('-285'):
        reference=refs['meet-285']
        issue='7両単位で個室・ノビノビ座席と床下機器を号車別に照合。14両との連結面も確認'
    if k.startswith('yokosuka-E235'):
        reference=('https://railfile.jp/east/car/2020/06/ts_e234-1001.html','サロE234-1001。F-01の4号車、5号車側の乗務員室。編成の記録時期と資料月は異なる。')
        issue+='。4・5号車の乗務員室と階段、2階席を比較'
    if k.endswith('-odakyu3000'):
        formation='3268F'
        issue='床下通風部、扉動作、共有運転台を確認。OTD3専用の遠景切替は未検証'
        reference=('https://odapedia.org/archives/2053204.html','3268編成の参考資料。OTM 5点を再生成し法線と外形を検査。')
    if k=='meet-115':
        issue='M40の時期別表示、前面タイフォン、パンタグラフ、両端のジャンパ栓と客室を照合'
        r['deductions']=[x for x in r['deductions'] if 'Y113代用' not in x]
    if k=='yard-EbinaBlue': issue='消灯・番号省略の留置姿勢を現地位置から確認。両端の形状分離は保留'
    if k=='yard-EbinaRed': issue='架空留置車。前面と屋根の接合部、連結面の隙間を近遠で確認'
    models=list(dict.fromkeys(r['bodies']+[n for n in r['round3']['triangles_L0_before_after'] if 'Desk' in n or n=='Cab521']))
    if k.endswith('-odakyu3000'):models+=['Od3000_Leaf']
    if k==newkey:models+=['RSO_B3KE5_Desk']
    measured=[n for n in models if all(n+'_L'+str(i) in imports for i in range(3))]
    controls=[n for n in models if 'Desk' in n or n=='Cab521']
    if k.startswith('yard-'): controls=[]
    images=['comparison/'+n+'.png' for n in models if (study/(n+'.png')).exists()]
    images.extend('views/'+n+'.jpg' for n in models if n in views)
    r['mac_rc4']=dict(series=r['name'],subseries=subtype[0] if subtype else None,formation=formation,
        reference_month=period[0] if period else None,cars=len(r['bodies']),role=k.rsplit('-',1)[0] if k.startswith('so-') else k.split('-')[0],
        reference=reference,search=searches.get(k),bodies_and_desks=measured,desks=controls,images=images,
        issue=issue,conditions='intel_rc4',verified_in_motion=False,individual_review_complete=False)
    r['next']=issue+'。同条件の12視点と実機LODを照合'
    assert sum(r['breakdown'].values())==r['latest']
j['intel_rc4']=dict(tag='v0.9.0-rc.4',pr='e645dd570fd76b1a0f8286149c6ce891b39ca7e9',comparison='6ba0a3d',
    cpu='Intel Core i7-1068NG7',gpu='Intel Iris Plus Graphics / Metal 3',ram_gib=16,macOS='26.7.5',
    ue='4.27.2',blender='4.5.17 LTS',apple_silicon=None,windows=None,approved=0,open=len(rows),
    images='RC4検査/index.html を起点とする補助比較。renders と round3 は旧資料。search.urls は未同定の検索候補。',
    scoring='既存A〜G確認下限。技術検査と画像の変化だけで加点しない。実機条件と測定結果は RC4.md 参照。',
    otm=otm,import_levels=len(imports))
for key,rec in imports.items():
    if not key.endswith('_L0'):continue
    mod=j['modules'].setdefault(key,{})
    mod['rc4']=dict(triangles=[imports[key[:-1]+str(i)]['triangles'] for i in range(3)],
        bounds_mm=rec['bounds_mm'],fbx_sha256=rec['sha256'],ue_mm=rec['ue_mm'],
        basis_bad=[imports[key[:-1]+str(i)]['basis_latest'] for i in range(3)])
progress.write_text(json.dumps(j,ensure_ascii=False,indent=2)+'\n')
print(len(rows),'rows,',len(imports)//3,'imported meshes')
