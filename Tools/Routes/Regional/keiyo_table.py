"""Standalone operating matrix for the RC4 Keiyo audit."""
import csv
import sys
from html import escape
from pathlib import Path

base = Path('Reports/RegionalExpansion')
out = Path(sys.argv[1])
pairs = [(323,324),(325,326),(327,331),(328,332),(329,333),(330,334),(339,340),(345,346)]
slots = sum((list(pair) for pair in pairs),[])
routes = {int(r['番号']):r for r in csv.DictReader((base/'ROUTE_COVERAGE.csv').open())}
rows = {n:{} for n in slots}
for r in csv.DictReader((base/'TRACK_STATIONS.csv').open()):
    n = int(r['slot'])
    if n in rows:
        rows[n][r['station']] = r
names = list(rows[327])
varying = set('東京 新浦安 南船橋 新習志野 海浜幕張 千葉みなと 蘇我'.split())
def cell(n,name):
    r = rows[n].get(name)
    if not r:
        return '<td class="off">—</td>'
    a,b = pairs[slots.index(n)//2]
    end = list(rows[a].values())[-1]['metres']
    delta = float(rows[a][name]['metres']) + float(rows[b][name]['metres']) - float(end)
    side = '右' if r['opening']=='R' else '左'
    status = '通過' if r['stop']=='0' else side
    style = 'pass' if status=='通過' else 'hold' if name in varying else 'match'
    title = escape(f"{n}　{name}　起点から{float(r['metres'])/1000:.3f} km　上下の距離差 {delta:+g} m")
    return f'<td class="{style}" title="{title}">{status}{"<sup>●</sup>" if delta else ""}</td>'

page = """<!doctype html><html lang="ja"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>京葉線の停車と扉 ｜ RC4</title>
<style>
body{margin:0;color:#17293b;background:#f5f6f8;font:15px/1.65 system-ui,sans-serif}
main{max-width:1280px;margin:auto;padding:2em 3vw}h1{margin:0;font-size:clamp(23px,4vw,34px)}
label,a{color:#006461}header{border-top:5px solid #bd2848;padding:1em;background:white}
section{overflow:auto;max-height:75vh;border-radius:5px;margin:12px 0}table{border-spacing:2px;width:100%;white-space:nowrap}
td,th{padding:4px 6px;text-align:center;background:#fff;min-width:40px}
th{background:#243b50;color:white}thead{position:sticky;top:0;z-index:2}
th:first-child{position:sticky;left:0;z-index:1;text-align:left}
.match{background:#d3efe6;color:#005b41}.hold{background:#fff0ca;color:#804e00}.pass{background:#e5e7ed}.off{color:#889195}
sup{color:#c42a47;font-size:8px}small{font-size:12px}#hide:checked~section .same{display:none}
</style><main><header>OPEN TRAIN SIMULATOR　/　RC4　　京葉線・武蔵野線直通
<h1>どこに停まり、どちらの扉が開くか</h1>
16列車のゲーム内設定。東京から蘇我の順に掲載。左右は各列車の進行方向基準です。</header>
<p><strong class="match"> 緑　固定側を資料と照合 </strong>　<strong class="hold"> 黄　番線の裏付け待ち </strong>　— 経由せず　<sup>●</sup> 上下の駅基準点に25 mの差。停止精度の実測値ではありません。</p>
<input type="checkbox" id="hide"><label for="hide">駅基準点に差のある駅だけを見る</label>
<section><table><thead><tr><th>ゲーム内番号</th><th>面／線</th>"""
for n in slots:
    page += f'<th>{n}<br><small>{escape(routes[n]["終着"])}行</small></th>'
page += '</tr></thead><tbody>'
for name in names:
    r = rows[327][name]
    cells = ''.join(cell(n,name) for n in slots)
    cls = 'diff' if '<sup>' in cells else 'same'
    page += f'<tr class="{cls}"><th>{escape(name)}</th><td>{r["platforms"]}／{r["roads"]}</td>{cells}</tr>'
page += """</tbody></table></section>
<p>323〜326は旧土休日を参考にした架空快速。誉田での分割・併合はなく、勝浦と成東へ別々の10両で走ります。329・333は鶴見線の103系3両、339・340は横浜線の205系を仮使用。実際の番線、車窓と車両の完全再現は未確認です。</p>
<a href="Reports/REVIEW_KEIYO.md">根拠と未解決箇所</a>　<a href="index.html">広域試走の検査記録</a></main></html>"""
(out/'京葉線.html').write_text(page,encoding='utf-8')
