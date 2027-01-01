"""Produce an offline, filterable Japanese review index. Do not embed upstream photos."""
from pathlib import Path
import json,csv,sys,shutil,subprocess
dest=Path(sys.argv[1])
dest.mkdir(parents=True,exist_ok=True)
base=Path('Reports/RegionalExpansion')
data=json.loads(Path('docs/VEHICLE_MODEL_PROGRESS.json').read_text())
def read_csv(name):
    return list(csv.reader((base/name).open()))
rows=[]
for k,v in data['vehicles'].items():
    r=v['mac_rc4']
    frames=[]
    for m in dict.fromkeys(v['bodies']+r['desks']):
        fn='views/'+m+'.jpg'
        if (dest/fn).exists():frames.append(fn)
    frames+=[n for n in r['images'] if (dest/n).exists() and n not in frames]
    rows.append([v['name'],k,r['formation'] or '未確定',r['cars'],v['latest'],v['next'],frames])
routes=read_csv('ROUTE_COVERAGE.csv')
east=read_csv('TOZAI_EAST.csv')
films=sorted(p.name for p in dest.glob('*.mp4'))
tracks=read_csv('TRACK_STATIONS.csv')
stations=[]
for t in tracks[1:]:
    stations.append([t[0],routes[1+int(t[0])][3],t[5],t[7],'停車' if t[6]=='1' else '並走駅' if t[9]=='chuo-parallel' else '通過',
                     '未集計' if t[10]=='-1' else t[10],t[11],
                     {'L':'左','R':'右'}.get(t[12],t[12]) if t[6]=='1' else '—',t[19],t[1]])
payload=json.dumps([rows,routes[1:],east[1:],films,stations],ensure_ascii=False).replace('<','\\u003c')
template='''<!doctype html><html lang="ja"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>OpenTrain Simulator　RC4 検査記録</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f4f6f7;color:#182c40;font:15px/1.6 -apple-system,BlinkMacSystemFont,"Hiragino Sans",sans-serif}
header{background:#12273b;color:white;padding:35px max(5vw,18px) 25px;border-bottom:5px solid #07b3a5}header p{margin:0;color:#80dbd1;letter-spacing:.14em}h1{font-size:clamp(24px,4.6vw,44px);margin:3px 0 12px}
main{max-width:1450px;padding:16px 4vw 70px;margin:auto}
nav{margin-top:12px;display:flex;gap:6px;flex-wrap:wrap}button, input{padding:10px 15px;border:1px solid #adbcc5;font:inherit;border-radius:7px;background:white;cursor:pointer}
button.on{color:white;background:#06675e;border-color:#06675e}input{flex:1;min-width:175px;cursor:text}
#count{margin:12px 0}#pane{overflow:auto;background:white;border-radius:9px}
table{width:100%;border-collapse:collapse}th,td{text-align:left;padding:10px 11px;border-bottom:1px solid #dfe6e9;vertical-align:top;white-space:nowrap}
td:last-child,td.wrap{min-width:220px;white-space:normal}th{color:#42627a;background:#e7edef}a{color:#00665f;margin-right:10px}
small{color:#556674}video{display:block;width:100%;background:#0b1a27}section{margin:24px 0}article{padding:18px}
</style><header><p>OPEN TRAIN SIMULATOR　/　RC4</p><h1>広域路線の検査記録</h1>運行・車体候補 1830c1b　·　
COUNTS</header>
<main>FILM_LINK<nav><button>運行一覧</button><button>車両と比較画像</button><button>東西線</button><button>車窓動画</button><button>全駅の配線</button><input placeholder="駅名・車両形式・列車IDで絞り込み" type="search" aria-label="絞り込み"></nav>
<p id="about"></p><div id="count"></div><div id="pane"></div>
<section><a href="Reports/RC4_INTEGRATION.md">6路線の変更内容</a><a href="Reports/REGIONAL_VIEWS.csv">車体の比較結果</a><a href="京葉線.html">京葉線の停車と扉</a><a href="Reports/IMPLEMENTATION_STATUS.md">実装状況</a><a href="Reports/TEST_RESULTS.md">試験</a><a href="Reports/PERFORMANCE_REPORT.md">容量・性能</a><a href="Reports/REMAINING_TASKS.md">残作業</a><a href="Reports/REVIEW_KANSAI.md">関西本線と急行かすが</a><a href="Reports/REVIEW_FREIGHT.md">茅ケ崎・浜川崎</a><a href="Reports/REVIEW_NETWORK.md">上下の比較</a><a href="Reports/TRACK_LAYOUT.md">配線調査</a><a href="Reports/SOTETSU.md">相鉄・直通先</a><a href="Reports/TRACK_COVERAGE.csv">経路別集計</a><a href="Reports/REQUESTED_FLEET.csv">指定形式</a></section>
<small>国土交通省 国土数値情報（鉄道データ N02-25）と国土地理院 地理院タイル（標高）を加工。線形・勾配・ダイヤ・車両はゲーム用の推定を含みます。</small></main>
<script>
const [fleet,services,east,films,stations]=PAYLOAD;
let mode=0;
const $=s=>document.querySelector(s),buttons=[...document.querySelectorAll('button')];
const add=(parent,tag,value='')=>{const n=document.createElement(tag);n.textContent=value;parent.append(n);return n};
const headers=[['番号','路線','始発 → 終着','種別','編成','両','停車駅','要確認'],['形式','運用ID','編成資料','両','下限点','比較','次の確認'],['番号','列車','種別','駅名','距離 m','開扉','停止差 m','線路間隔 m'],[],['番号','路線','駅・経由点','距離 m','扱い','線','面','開扉','検査メモ','経路ID']];
function paint(){
buttons.forEach((b,i)=>b.className=i===mode?'on':'');
const desc=['従来の323列車と、番号323から始まる追加運用を含みます。実機の全区間合格は未認定です。','初期・最新・最高とA〜Gは車両台帳で管理しています。点数は確認済みの下限です。画像はCPUによる形状比較です。HK100形は前案と一般車の再修正案を扉付きで比較します。他の広域車両は0ae1a08とca84ef6の比較で、別部品の扉を省いています。全車実機審査待ちです。','東陽町から西船橋までのCPU自動運転記録です。停車位置や開扉側の実景との一致は別途確認が必要です。','この候補で撮影済みの動画だけを表示します。0件のときはすべて実機検証待ちです。','列車ごとのゲーム内の設定値です。中央線の並走駅は緩行線のホームだけを数えます。別途描画する側線や他社線は集計対象外です。実景と一致するかは確認中です。'];
$('#about').textContent=desc[mode];const area=$('#pane');area.replaceChildren();
const query=$('input').value.normalize('NFKC').replace(/茅[ヶケ]崎/g,'茅ケ崎').toLowerCase();
const filtered=[services,fleet,east,films,stations][mode].filter(r=>String(r).normalize('NFKC').replace(/茅[ヶケ]崎/g,'茅ケ崎').toLowerCase().includes(query));
$('#count').textContent=filtered.length+' 件';
if(mode===3){for(const f of filtered){const a=add(area,'article');add(a,'h3',(/c[.]mp4$/.test(f)?'樹木の高さ修正後　':/b[.]mp4$/.test(f)?'景観追加・樹木の浮きあり　':'車窓修正前　')+f);const v=add(a,'video');v.controls=true;v.preload='none';v.src=f;const link=add(a,'a','時刻と距離');link.href=f.slice(0,-4)+'.csv'}return}
const table=add(area,'table'),h=add(table,'tr');headers[mode].forEach(t=>add(h,'th',t));
let cursor=0;
function more(){
for(const row of filtered.slice(cursor,cursor+(mode===4?250:filtered.length))){
cursor++;
const values=mode===0?[row[0],row[3],row[4]+' → '+row[5],row[8],row[6],row[7],row[9],row[14]]:mode===1?[...row.slice(0,5),row[6],row[5]]:row;
const tr=add(table,'tr');
for(const v of values){const td=add(tr,'td');if(Array.isArray(v)){td.className='wrap';if(!v.length)td.textContent='未収録';for(const f of v){const a=add(td,'a',f.split('/').pop().replace(/^RSO_B3/,'').split('.')[0]);a.href=f;a.target='_blank';a.rel='noopener'}}else td.textContent=v}
}
if(cursor<filtered.length){
const b=add(area,'button','さらに表示');b.onclick=()=>{b.remove();more()}
}
}
more()}
buttons.forEach((b,i)=>b.onclick=()=>{mode=i;$('input').value='';paint()});$('input').oninput=paint;paint();
</script></html>'''
link=''
models=[]
families={v['mac_rc4']['formation']:v['name'] for k,v in data['vehicles'].items() if k.startswith('drive-')}
roles={'End':'先頭車','Mid':'客車','Pan':'パンタ付き中間車','EndPan':'パンタ付き先頭車'}
for name,_,*counts in read_csv('REGIONAL_VIEWS.csv')[1:]:
    if not (dest/'regional'/(name+'.jpg')).is_file():continue
    key,role=name.split('_')
    models.append([name,families[key]+'　'+roles[role],*map(int,counts)])
if models:
    html=Path(__file__).with_name('vehicle_pairs.html').read_text(encoding='utf-8')
    (dest/'車両比較.html').write_text(html.replace('MODEL_DATA',json.dumps(models)),encoding='utf-8')
    link='<a href="車両比較.html">広域車両を12視点で比較</a>'
if (dest/'clip323.csv').exists():
    subprocess.run([sys.executable, str(Path(__file__).with_name('keiyo_video.py')), str(dest)],check=True)
    link+='<a href="京葉線車窓.html">京葉線の車窓比較</a>'
counts=f'{len(set(r[1] for r in routes[1:]))}経路　·　{len(routes)-1}列車　·　車両{len(rows)}枠　·　車両の最終合格 {sum(bool(v["approved"]) for v in data["vehicles"].values())}件'
template=template.replace('FILM_LINK',link).replace('COUNTS',counts)
(dest/'index.html').write_text(template.replace('PAYLOAD',payload))
shutil.copytree(base,dest/'Reports',dirs_exist_ok=True)
subprocess.run([sys.executable, str(Path(__file__).with_name('keiyo_table.py')), str(dest)], check=True)
