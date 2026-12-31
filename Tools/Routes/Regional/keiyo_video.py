"""Compare verified triplet captures by simulation tick, entirely offline."""
import csv
import hashlib
import json
import sys
from pathlib import Path

root = Path(sys.argv[1])
pairs = []
manifest = []
for slot, title, mode in [(327,'幕張豊砂　蘇我方面','運転台を非表示'),(331,'幕張豊砂　東京方面','運転台を非表示'),(323,'葛西臨海公園　勝浦行き','運転台あり')]:
    shots = []
    for version in ('', 'b', 'c'):
        mp4 = root / f'clip{slot}{version}.mp4'
        timings = mp4.with_suffix('.csv')
        if not mp4.exists() or not timings.exists():
            continue
        rows = list(csv.DictReader(timings.open()))
        if len(rows)<2 or not all(int(r['slot'])==slot and int(r['frame'])==i for i,r in enumerate(rows)):
            raise ValueError(timings)
        meta = [(r['service'], int(r['tick']),float(r['metres']),float(r['seconds'])) for r in rows]
        manifest.append([slot, {'':'修正前','b':'景観追加・樹木の浮きあり','c':'樹木の高さ修正後'}[version],mp4.name,rows[0]['service'],len(rows),rows[0]['metres'],rows[-1]['metres'],
                         rows[0]['sim_seconds_per_second'],hashlib.sha256(mp4.read_bytes()).hexdigest()])
        shots.append((mp4.name,meta,version))
    if any(s[1]!=shots[0][1] for s in shots[1:]):
        raise ValueError(f'{slot}: incompatible capture points, do not compare by frame')
    if shots:
        pairs.append({'title':title,'mode':mode,'files':[[s[0],s[2]] for s in shots],
                      'ticks':[r[1] for r in shots[0][1]],'metres':[r[2] for r in shots[0][1]],'slot':slot})
with (root/'京葉線動画一覧.csv').open('w',encoding='utf-8-sig',newline='') as f:
    writer=csv.writer(f,lineterminator='\n')
    writer.writerow('番号 候補 動画 列車ID 三方向組数 開始m 終了m 動画倍率 SHA256'.split())
    writer.writerows(manifest)
page="""<!doctype html><html lang="ja"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>京葉線の車窓を比較 ｜ RC4</title><style>
body{margin:0 auto;max-width:1200px;padding:24px;color:#ebf2f9;background:#112438;font:15px/1.65 system-ui,sans-serif}
h1{font-size:clamp(24px,4vw,37px);margin:4px 0}h2{font-size:16px;margin:0 0 8px}section{padding:14px 0;border-top:1px solid #455a71}
video{width:100%;display:block;background:black}a,output{color:#8de8de}a{margin-right:12px}
p{margin:6px 0 16px;color:#c0d3e3}button{cursor:pointer;padding:.55em .9em;font:inherit;border:0;border-radius:6px;background:#d6e7ed;color:#17293a;margin:3px}
button[aria-pressed=true]{background:#8de8de}input{width:100%;accent-color:#7fdbce}output{font-variant-numeric:tabular-nums}
</style><main>OPEN TRAIN SIMULATOR　／　RC4　・　INTEL MAC
<h1>京葉線の車窓を比較</h1>
<p>左窓・前方・右窓の順です。各映像は昼・晴れ。左右の矢印で1コマずつ移動できます。シミュレーション時刻と位置が一致したものだけを上下に表示します。</p>
<nav></nav><p id="desc"></p><div><button id="toggle">再生</button> <output></output></div>
<input type="range" aria-label="撮影フレーム" min="0" step="1"><div id="videos"></div>
<p>修正前は568bb3f、景観追加後は96ba994、樹木の高さの修正は04df931のコードを使用。3画面を別々に撮影して結合した検査用動画です。再生速度は実機性能を表しません。</p>
<a href="京葉線.html">16列車の停車と扉</a><a href="京葉線動画一覧.csv">撮影範囲・SHA-256</a><a href="Reports/REVIEW_KEIYO.md">実景との違い</a>
</main><script>
const pairs=DATA,$=q=>document.querySelector(q),bar=$('input'),toggle=$('#toggle');
let clips=[],current,playing=false,raf;
function stop(){playing=false;cancelAnimationFrame(raf);clips.forEach(v=>v.pause());toggle.textContent='再生'}
function label(i){bar.value=i;$('output').textContent='　'+(current.metres[i]/1000).toFixed(3)+' km　・　'+(i+1)+' / '+current.ticks.length+'　・　tick '+current.ticks[i]}
function seek(i){stop();i=Math.min(Math.max(i,0),current.ticks.length-1);clips.forEach(v=>v.currentTime=(i+.1)/12);label(i)}
function show(p){
 stop();current=p;bar.max=p.ticks.length-1;$('#videos').replaceChildren();clips=[];
 document.querySelectorAll('nav button').forEach(b=>b.setAttribute('aria-pressed',b.textContent===p.title));
 $('#desc').textContent='列車 '+p.slot+'　・　'+p.mode+'　・　'+(p.ticks[1]-p.ticks[0])/5+'倍速'+(p.files.length<2?'　・　片方のみ。比較は保留。':'');
 for(const [name,after] of p.files){
 const s=document.createElement('section'),h=document.createElement('h2'),v=document.createElement('video');
 h.textContent=after==='c'?'樹木の高さ修正後　04df931':after?'景観追加後　96ba994　／　樹木の浮きあり':'修正前　568bb3f';v.src=name;v.playsInline=true;v.muted=true;v.preload='auto';
 v.addEventListener('ended',stop);s.append(h,v);$('#videos').append(s);clips.push(v)}
 label(0);
}
function progress(){if(!playing)return;const t=clips[0].currentTime;
 for(const v of clips.slice(1))if(Math.abs(v.currentTime-t)>.08)v.currentTime=t;
 label(Math.min(current.ticks.length-1,Math.floor(t*12)));raf=requestAnimationFrame(progress)}
bar.oninput=()=>seek(Number(bar.value));
toggle.onclick=async()=>{if(playing)return stop();if(bar.value===bar.max)seek(0);
 playing=true;toggle.textContent='停止';try{await Promise.all(clips.map(v=>v.play()));progress()}catch(e){stop()}};
document.addEventListener('keydown',e=>{if(['ArrowLeft','ArrowRight'].includes(e.key)){e.preventDefault();seek(Number(bar.value)+(e.key==='ArrowLeft'?-1:1))}});
for(const p of pairs){const b=document.createElement('button');b.textContent=p.title;b.onclick=()=>show(p);$('nav').append(b)}
if(pairs.length)show(pairs[0]);
</script></html>"""
(root/'京葉線車窓.html').write_text(page.replace('DATA',json.dumps(pairs,ensure_ascii=False)),encoding='utf-8')
print('clips',len(manifest),'matched',sum(len(p['files'])>=2 for p in pairs))
