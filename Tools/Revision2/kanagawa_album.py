"""Assemble a local, keyboard-accessible reference gallery. No network calls."""
import csv,sys
from pathlib import Path
dst=Path(sys.argv[1])
def rows(name):
    with (dst/name).open(encoding='utf-8-sig') as stream:return list(csv.DictReader(stream))
models=rows('モデル検査.csv')
cues=rows('すれ違い.csv')
cars=[
('2090K','京浜東北線 209系0番台','直線的な側板と低い位置にある前照灯。6号車は扉が片側に6つあります。'),
('209500K','京浜東北線 209系500番台','幅の広い車体で、裾に向かって側板が内側に入ります。総武線の黄色い帯の編成とは別に登録しています。'),
('E2331000','京浜東北線 E233系1000番台','窓の上にある前照灯と水色の帯が目印です。5号車には予備のパンタグラフを置きました。'),
('205Y','横浜線 205系','正面の3枚窓、側面の二段窓とステンレスの凹凸。2号車は片側に6つの扉があります。'),
('E2336000','横浜線 E233系6000番台','丸みのある白い前面カバーと、裾まで続く濃淡2色の緑の帯。4号車には予備のパンタグラフを置きました。')]
page="""<!doctype html><html lang="ja"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>神奈川のすれ違い車両 ｜ OpenTrain Simulator</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#ecf0f1;color:#142d3f;font:16px/1.62 -apple-system,BlinkMacSystemFont,'Hiragino Sans',sans-serif}header{background:#0c2538;color:#f5fafc;padding:28px max(5%,calc((100% - 1120px)/2)) 23px}
small{font-size:12px;letter-spacing:.14em;font-weight:700;color:#91d5e7}h1{font-size:clamp(24px,4vw,36px);line-height:1.3;margin:.36em 0 .2em;letter-spacing:.02em}header p{color:#d0e2ec;font-size:14px;margin:8px 0}
main{max-width:1120px;width:90%;margin:auto;padding:20px 0 40px}
nav{display:flex;gap:7px;flex-wrap:wrap;margin:2px 0 20px}
a{color:#085579;text-underline-offset:.19em}a:focus-visible,button:focus-visible{outline:3px solid #e2942b;outline-offset:4px}
nav a{background:#fff;border-radius:7px;border-top:4px solid var(--stripe);color:#153348;flex:1 1 167px;text-align:left;padding:8px 12px 11px;text-decoration:none;line-height:1.32;font-weight:650;white-space:nowrap}
nav a span{font-size:.77rem;display:block;margin-bottom:4px;font-weight:500}nav a[aria-current=true]{background:#16344b;color:#fff}
article{background:white;border-radius:12px;overflow:hidden;margin-bottom:20px}
.grid{display:grid;grid-template-columns:.94fr 1.25fr;align-items:center}.grid>div{padding:18px 25px}
img{display:block;width:100%;height:auto;background:#c3d2da}.nose img{aspect-ratio:8/7;object-fit:contain}
.tiny{font-size:13px;color:#476377}h2{font-size:clamp(19px,2.4vw,25px);margin:0 0 .38em}p{margin:.5em 0}strong{font-weight:650}
.models{display:flex;gap:6px;flex-wrap:wrap}.models a,.models button{font:inherit;font-size:13px;padding:.32em .63em;background:#edf5f7;border:0;border-radius:5px}
details{padding:12px 18px;border-top:1px solid #e1e9ec}summary{cursor:pointer;color:#164966;font-size:15px}
aside{background:#fff;padding:18px 22px;border-radius:12px}.row{display:flex;gap:10px;flex-wrap:wrap;align-items:baseline;justify-content:space-between}.row h2{margin:0}
ol{list-style:none;margin:10px 0 0;padding:0}li a{color:#142d3f;display:grid;grid-template-columns:115px 1fr 1.55fr;gap:12px;text-decoration:none;border-top:1px solid #e5ecef;align-items:center;padding:9px 12px 9px 16px;border-left:4px solid var(--stripe);font-size:14px}
li a span{color:#416176}li a b{font-variant-numeric:tabular-nums;font-size:16px}li a:hover,li a[aria-current=true]{background:#eff8fc}
button{font:inherit;color:white;background:#154561;border:0;border-radius:6px;cursor:pointer;padding:7px 14px}
footer{font-size:13px;color:#526d7e;margin-top:17px}footer a{display:inline-block;margin-right:18px}
@media(max-width:750px){.grid{grid-template-columns:1fr}.grid>div{padding:16px}.nose img{max-height:420px}nav a{flex-basis:135px;font-size:14px}li a{grid-template-columns:90px 1fr;gap:2px 6px;padding:8px}li a strong{grid-column:1/-1}aside{padding:15px}}
</style>
<header><small>OPEN TRAIN SIMULATOR　 /　車両資料</small><h1>神奈川のすれ違い車両</h1>
<p>京浜東北線の10両編成と、横浜線の8両編成。画像を開くと原寸で確認できます。</p></header><main>
<nav aria-label="車両を選ぶ">"""
def stripe(code):return '#279fcc' if code not in ('205Y','E2336000') else '#80b733'
ids={name:code for code,name,note in cars}
for code,name,note in cars:
    line,kind=name.split(' ',1)
    page+=f'<a href="#{code}" style="--stripe:{stripe(code)}"><span>{line}</span>{kind}</a>'
page+='</nav>'
def photo(src,label,cls=''):
    assert (dst/src).is_file(),src
    return f'<a class="{cls}" href="{src}" aria-label="{label}を拡大"><img src="{src}" alt="{label}" decoding="async"></a>'
for code,name,note in cars:
    cue=next(x for x in cues if x['対向車']==name)
    page+=f'<article id="{code}"><div class="grid">'+photo(code+'_前頭部拡大.png',name+'の前面','nose')+f'<div><h2>{name}</h2>'
    page+=f'<strong>{cue["参照編成"]}　{cue["両数"]}両</strong><p>{note}</p>'
    page+=photo(code+'_側面.png',name+'の先頭車側面')
    page+='<p class="tiny">3Dモデルを開く　／　GLB</p><div class="models">'
    for role,title in [('Front','先頭車'),('Coach','中間車'),('Six','6扉車'),('Rear','後尾車')]:
        stem=f'Opp{code}_{role}_L0'
        row=next((r for r in models if r['file']==stem+'.fbx'),None)
        if not row:continue
        assert row['GLB_faces']=='PASS' and (dst/'3D'/(stem+'.glb')).is_file()
        page+=f'<a href="3D/{stem}.glb">{title}</a>'
    page+='</div></div></div>'
    if cue['6扉車の号車']!='なし':
        page+='<details open><summary>'+cue['6扉車の号車']+'号車　6扉車の側面</summary>'+photo(code+'_Six_側面.png',name+'の6扉車')+'</details>'
    page+='</article>'
page+='<aside><div class="row"><h2>すれ違う順番</h2><button id="flip" type="button">方向を切替</button></div>'
for d in (0,8):
    page+=f'<section><p>{cues[d]["自列車"]}　<span class="tiny">距離は自列車の始発駅から</span></p><ol>'
    for c in cues[d:d+8]:
        name=c['対向車'];code=ids[name]
        page+=f'<li><a style="--stripe:{stripe(code)}" href="#{code}"><b>{int(c["自列車の始発駅からの交差位置m"]):,} m</b><span>{c["区間"]}</span><strong>{name}</strong></a></li>'
    page+='</ol></section>'
page+='''<p class="tiny">ゲーム内の距離に合わせた架空の混在ダイヤです。新子安は通過位置で、停車駅は増えません。</p></aside>
<footer><p>画像はモデル原稿からの確認用描画です。屋根の集電装置はゲーム内で号車ごとに取り付ける別部品です。実車寸法の完全照合とUE上の表示は未確認です。</p>
<a href="すれ違い.csv">出現位置</a><a href="モデル検査.csv">モデル検査</a><a href="../照合台帳/05_資料と権利.csv">出典</a><a href="../埼京線/側面比較.html">埼京線の側面比較</a></footer></main>
<script>
const all=s=>Array.from(document.querySelectorAll(s)),cars=all('article'),routes=all('section');
function select(code){const selected=cars.find(x=>x.id===code)||cars[0];
for(const x of cars)x.hidden=x!==selected;
for(const a of all('a[href^="#"]'))a.setAttribute('aria-current',String(a.hash==='#'+selected.id))}
for(const a of all('a[href^="#"]'))a.onclick=e=>{e.preventDefault();select(a.hash.slice(1));try{history.replaceState(null,'',a.hash)}catch(e){location.hash=a.hash};if(a.closest('li'))document.querySelector('nav').scrollIntoView()};
routes[1].hidden=true;
document.getElementById('flip').onclick=()=>{for(let i of routes)i.hidden=!i.hidden};
select(location.hash.slice(1));window.onhashchange=()=>select(location.hash.slice(1));
</script></html>'''
(dst/'車両とすれ違い位置.html').write_text(page)
print('PASS',len(cars),'vehicle pages,',len(cues),'crossings')
