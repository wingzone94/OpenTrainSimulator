"""Render the local 60 Hz audit as a self-contained, offline HTML file."""
import csv
import html
import sys
from pathlib import Path
from collections import defaultdict

def read(folder, name):
    with (folder / (name + '.csv')).open(encoding='utf-8-sig', newline='') as f:
        return list(csv.DictReader(f))

def stock(k, key):
    if k < 16:
        return 'E217系' if 'e217' in key else 'E235系1000番台' if 'e235' in key else '113系'
    if k < 40:
        mode = ('特急', '急行', '通勤急行', '各駅停車')[((k-16) % 12)//3]
        return mode + '　' + ('E233系7000番台', '相鉄12000系', '相鉄20000系')[(k-16) % 3]
    if k < 42:
        return '普通　521系' if k == 40 else '快速1023M　521系'
    if k < 52:
        return '特急　東急' + ('3020系','5050系4000番台','3000系 通常','3000系 リニューアル','5080系')[(k-42) % 5]
    return ('313系3000番台', '211系5000番台', '315系3000番台', '大宮行　E233系1000番台', '南浦和行　E233系1000番台',
            '八王子行　E233系6000番台', '八王子行　205系', '113系 B編成（2023年）', '223系0番台（特別運用）', '227系 Urara L編成（2024年）',
            'E235系1000番台', 'E131系0番台', '115系 D編成（2019年）')[k-52]

def duration(s):
    # Display tenths without carrying a 60.0-second label.
    tenths = round(float(s) * 10)
    minutes, sub = divmod(tenths, 600)
    return f'{minutes//60}:{minutes%60:02d}:{sub//10:02d}.{sub%10}'

def distance(m):
    m = float(m)
    return f'{m/1000:.2f} km' if m >= 1000 else f'{m:.0f} m'

def chart(length, bands, stops, service):
    # A maximum is one point, not a reconstructed trajectory.
    peak = max(max(float(x['設定km/h']),float(x['試走最高km/h'])) for x in bands)
    roof = max(120, 20 * ((int(peak)+19)//20))
    def x(v):
        return 54 + 904*float(v)/length
    def y(v):
        return 237-204*float(v)/roof
    s = [f'<svg viewBox="0 0 988 286" role="img" aria-label="{service}の速度帯と各区間の試走最高速度。下に明細表があります">']
    for v in range(0,roof+1,20):
        s.append(f'<path d="M54 {y(v):.2f}H958" class="grid"/><text x="43" y="{y(v)+5:.2f}" text-anchor="end">{v}</text>')
    for v in range(6):
        pos = length*v/5
        s.append(f'<text x="{x(pos):.2f}" y="266" text-anchor="middle">{pos/1000:.1f}</text>')
    s.append('<text x="8" y="16">km/h</text><text x="984" y="283" text-anchor="end">km</text>')
    for stop in stops:
        p = x(stop['座標m'])
        name = html.escape(stop['駅名'])
        s.append(f'<path class="sta" d="M{p:.2f} 30V238"><title>{name}・{distance(stop["座標m"])}</title></path>')
    segments, points = [], []
    for i, row in enumerate(bands):
        a, b = float(row['始点m']), float(row['終点m'])
        cap = float(row['設定km/h'])
        m, actual = float(row['最高速度の位置m']), float(row['試走最高km/h'])
        assert 0 <= a <= m <= b <= length and cap > 0
        segments.append(('M' + format(x(a),'.2f')+' ' if i==0 else 'V') + f'{y(cap):.2f}H{x(b):.2f}')
        css = 'over' if int(row['設定超過tick']) else 'peak'
        desc = f'{a:,.0f}〜{b:,.0f} m　設定 {cap:g} km/h　試走最高 {actual:.2f} km/h（{m:,.1f} m）'
        points.append(f'<circle class="{css}" cx="{x(m):.2f}" cy="{y(actual):.2f}" r="4.5"><title>{desc}</title></circle>')
    s.append(f'<path class="cap" d="{"".join(segments)}"/>')
    return ''.join(s + points + ['</svg>'])

def table(head, rows):
    header = ''.join(f'<th scope="col">{v}</th>' for v in head)
    body = ''.join('<tr>' + ''.join(f'<td>{html.escape(str(v))}</td>' for v in row) + '</tr>' for row in rows)
    return f'<div class="scroll"><table><thead><tr>{header}</tr></thead><tbody>{body}</tbody></table></div>'

def render(p):
    master = read(p,'ダイヤ別')
    order = list(range(52,59)) + [64] + list(range(59,64)) + [41,40] + list(range(16,40)) + list(range(42,52)) + list(range(16))
    assert len(master) == len(set(order)) == len(order) == 65
    bands,stops = defaultdict(list),defaultdict(list)
    for row in read(p,'速度帯別'):
        bands[row['ダイヤ']].append(row)
    for row in read(p,'停車別'):
        stops[row['ダイヤ']].append(row)
    assert len(bands) == len(stops) == len(master)
    sections,options = [], []
    for k in order:
        r = master[k]
        assert int(r['内部順']) == k
        key, length = r['ダイヤ'], int(r['距離m'])
        b,s = bands[key],stops[key]
        assert len(b)==int(r['速度帯数']) and len(s)+1==int(r['停車駅数'])
        title = html.escape(r['始発']+' → '+r['乗務終了'])
        label = html.escape(stock(k,key))
        route = html.escape(r['路線'])
        options.append(f'<option value="s{k}">{route}　{title}　{label}</option>')
        ending = float(s[-1]['遅れ秒'])
        metrics = [('距離',distance(length)),('始発を含む停車駅',str(len(s)+1)+' 駅'),
                   ('試走最高',f'{float(r["試走最高km/h"]):.2f} km/h'),('設定超過時間',f'{int(r["設定超過tick"])/60:.3f} 秒'),
                   ('終着の時刻差',f'{ending:+.1f} 秒')]
        block = [f'<section id="s{k}"><div class="intro">{route}　{label}</div><h2>{title}</h2>',
                 '<dl>'+''.join(f'<div><dt>{k1}</dt><dd>{v}</dd></div>' for k1,v in metrics)+'</dl>',
                 '<h3>区間の最高速度</h3><p class="legend"><b>━ 設定速度</b><b>● 試走最高</b><b>● 超過あり</b>縦の点線は停車駅</p>',
                 '<div class="scroll">'+chart(length,b,s,title)+'</div>',
                 '<p>横軸は始発からの距離です。点は区間の最高速度に達した場所です。駅間の加速・減速の全過程は示していません。</p>',
                 '<details><summary>速度帯ごとの明細</summary>']
        block.append(table(['開始 m','終了 m','設定 km/h','試走最高 km/h','最高速度の位置 m','超過時間 秒'],
                     [(f'{float(t["始点m"]):,.0f}',f'{float(t["終点m"]):,.0f}',f'{float(t["設定km/h"]):g}',
                       f'{float(t["試走最高km/h"]):.3f}',f'{float(t["最高速度の位置m"]):,.1f}', f'{int(t["設定超過tick"])/60:.3f}') for t in b]))
        block.append('</details><h3>停車位置と到着時刻</h3><p>始発の出発を0とした経過時間です。時刻差のプラスは遅れ、停止位置のプラスは目標の先を表します。</p>')
        block.append(table(['駅名','距離','予定','試走','時刻差 秒','停止位置 m'],
                      [(t['駅名'],distance(t['座標m']),duration(t['目標の経過秒']),duration(t['試走の経過秒']),
                        f'{float(t["遅れ秒"]):+.2f}',f'{float(t["停止誤差m"]):+.3f}') for t in s]))
        block.append('</section>')
        sections.append(''.join(block))
    print(len(master),'services,',sum(map(len,stops.values())),'arrivals')
    return PAGE.replace('<!--options-->',''.join(options)).replace('<!--reports-->',''.join(sections))

PAGE = """<!doctype html><html lang="ja"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1"><title>ダイヤ別の試走記録｜OpenTrain Simulator</title>
<style>
*{box-sizing:border-box}html{font-family:-apple-system,"Hiragino Sans",sans-serif;background:#eef2f2;color:#163341;font-size:16px;line-height:1.6}
body{margin:0;font-variant-numeric:tabular-nums}main,header div,footer {margin:auto;max-width:1110px;padding:24px 30px}
header{background:#0b303d;color:white;border-top:6px solid #33c3a0}header small{color:#7ee7cd;font-weight:bold;letter-spacing:.14em}
h1,h2,h3{line-height:1.36}h1,h2{margin:.28em 0;font-size:clamp(26px,4vw,36px)}h3{font-size:20px;margin:1.8em 0 .46em}
p{margin:.4em 0;font-size:.93rem}label{font-weight:700;display:block}select{display:block;font:inherit;min-height:45px;width:100%;margin:.45em 0 0;padding:7px;background:white;color:#124353;border:1px solid #749193;border-radius:6px}
section{background:white;margin-top:26px;padding:28px;border:1px solid #d0ddde;border-radius:14px}section[hidden]{display:none}
.intro{font-weight:bold;color:#00755f;font-size:1.1rem}
dl{display:grid;grid-template-columns:repeat(auto-fit,minmax(148px,1fr));gap:10px;margin:20px 0}
dl div{padding:14px 16px;background:#eef6f4;border-radius:7px}dt{font-size:13px}dd{font-size:20px;margin:4px 0 0;font-weight:600;white-space:nowrap}
svg{display:block;width:100%;min-width:720px;margin:12px 0}svg text{font-size:14px;fill:#38545e}.grid{stroke:#d4dee1}.sta{stroke:#acbbbe;stroke-dasharray:4 5}
.cap{stroke:#2263a8;stroke-width:2.2;fill:none}.peak,.over{fill:#067355;stroke:white;stroke-width:1}.over{fill:#bc452c}
.legend{display:flex;flex-wrap:wrap;gap:15px;align-items:center;font-size:14px}.legend b:nth-child(1){color:#2263a8}.legend b:nth-child(2){color:#067355}.legend b:nth-child(3){color:#bc452c}
details{margin-block:1em;border-block:1px solid #ccdbdc}summary{cursor:pointer;font-weight:bold;padding:12px 0}
.scroll{overflow-x:auto}table{width:100%;border-collapse:collapse;margin:.75em 0;font-size:15px}th,td{padding:9px 11px;white-space:nowrap;text-align:right;border-bottom:1px solid #d5dfe3}th{background:#f1f5f6}
th:first-child,td:first-child{text-align:left}tr:hover{background:#f0faf5}footer{padding-top:0}footer a{display:inline-block;padding:.5em 1.4em .5em 0;color:#066658}
@media(max-width:620px){main,header div,footer{padding:16px 13px}section{padding:16px 10px}dl{grid-template-columns:repeat(auto-fit,minmax(120px,1fr))}dd{font-size:17px}select{font-size:.9rem}}
@media print{main,header div{padding:0}label,footer{display:none}section{border:0;padding:0}.scroll{overflow:visible}svg{min-width:0}header{background:white;color:black}tr{break-inside:avoid}}
</style></head><body>
<header><div><small>OPENTRAIN SIMULATOR　/　BETA 4</small>
<h1>ダイヤ別の試走記録</h1>
<p>ゲーム内で自動運転を有効にし、1秒を60分割して運行を計算しました。実際の列車の記録や運転用の資料には使えません。描画速度は別に測定します。</p></div></header>
<main><label for="trip">ダイヤを選ぶ<select id="trip"><!--options--></select></label>
<noscript>ダイヤごとの結果を順に表示します。</noscript>
<div aria-live="polite"><!--reports--></div>
</main><footer><p>元データをCSVで確認できます。設定超過時間は、設定速度を上回った運行ステップの合計です。</p>
<a href="ダイヤ別.csv">ダイヤ別</a><a href="速度帯別.csv">速度帯別</a><a href="停車別.csv">停車別</a></footer>
<script>
const pick=document.getElementById('trip'), sheets=Array.from(document.querySelectorAll('section'))
function display(){
  const target=sheets.find(s=>s.id===location.hash.slice(6)) || sheets[0]
  for(const sheet of sheets) sheet.hidden=sheet!==target
  pick.value=target.id
}
pick.addEventListener('change',()=>{location.hash="trip-"+pick.value; display()})
window.addEventListener('hashchange',display)
display()
</script></body></html>"""

if __name__ == '__main__':
    directory = Path(sys.argv[1])
    (directory/'試走記録.html').write_text(render(directory), encoding='utf-8')
