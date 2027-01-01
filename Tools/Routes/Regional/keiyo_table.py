"""Standalone operating matrix for the RC4 Keiyo audit."""
import csv
import sys
from html import escape
from pathlib import Path

base = Path('Reports/RegionalExpansion')
out = Path(sys.argv[1])
pairs = [(323,324),(325,326),(327,331),(328,332),(329,333),(330,334),(339,340),(345,346),(405,406),(407,408),(409,410)]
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
22列車のゲーム内設定。東京から蘇我の順に掲載。左右は各列車の進行方向基準です。</header>
<p><strong class="match"> 緑　固定側を資料と照合 </strong>　<strong class="hold"> 黄　番線の裏付け待ち </strong>　— 経由せず　STATION_DIFFERENCES
<section><table><thead><tr><th>ゲーム内番号</th><th>面／線</th>"""
for n in slots:
    page += f'<th>{n}<br><small>{escape(routes[n]["終着"])}行</small></th>'
page += '</tr></thead><tbody>'
for name in names:
    r = rows[327][name]
    cells = ''.join(cell(n,name) for n in slots)
    cls = 'diff' if '<sup>' in cells else 'same'
    page += f'<tr class="{cls}"><th>{escape(name)}</th><td>{r["platforms"]}／{r["roads"]}</td>{cells}</tr>'
differences = ('<sup>●</sup> 上下の駅基準点に差があります。</p>'
               '<input type="checkbox" id="hide"><label for="hide">駅基準点に差のある駅だけを見る</label>'
               if '<tr class="diff">' in page else
               '掲載した区間の駅基準点の距離差は上下全組で0 mです。実際の列車の停止精度は未計測です。</p>')
page = page.replace('STATION_DIFFERENCES', differences)
page += """</tbody></table></section>
<p>323〜326は旧土休日を参考にした架空快速。下りは誉田2番線で10両から、成東行きの前4両と勝浦行きの後6両に分割。上りは勝浦発6両の後ろに成東発4両を併合し、10両で東京へ走ります。329・333は京葉線103系10両、339・340は武蔵野線205系8両。409・410はE231系8両の各駅停車です。実際の番線、車窓と車両の完全再現は未確認です。</p>
<a href="Reports/REVIEW_KEIYO.md">根拠と未解決箇所</a>　<a href="index.html">広域路線の検査記録</a>"""
# The simulator does not assign the exact real train or track. A comparison
# here describes a particular use of the platform, not a general pass/fail.
sides = {'R':'右', 'L':'左'}
diffs = 0
ref_rows = []
with (base/'KEIYO_PLATFORMS.csv').open(encoding='utf-8-sig', newline='') as f:
    for ref in csv.DictReader(f):
        n, name = int(ref['番号']), ref['駅']
        row = rows[n][name]
        if row['stop'] != '1' or name not in varying:
            raise ValueError((n, name, 'unexpected platform reference'))
        observed, expected = sides[row['opening']], sides[ref['参考開扉側']]
        diff = observed != expected
        diffs += int(diff)
        url = 'https://timetables.jreast.co.jp/2701/train/' + escape(ref['時刻表']) + '.html'
        ref_rows.append(f'<tr><th>{n}　{escape(name)}</th><td><a href="{url}">{escape(ref["参考列車"])}</a></td>'
                        f'<td>{escape(ref["番線"])}番線</td><td>{expected}</td><td>{observed}</td>'
                        f'<td class="{"hold" if diff else "match"}">{"相違" if diff else "一致"}</td></tr>')
page += f"""<h2>番線で扉が変わる駅を、実際の列車と比較</h2>
<p>参考例{len(ref_rows)}件のうち{diffs}件で開扉側が異なります。ゲームの列車と同一区間を走る列車を選び、JR東日本の時刻表と
<a href="https://origuchi.webtool-japan.com/stations/keiyo/list">番線別の開扉側</a>を照合しました。
同一のダイヤや使用番線を前提にした判定ではありません。始発時や資料だけで側を特定できない例は除外しました。</p>
<section><table><thead><tr><th>番号と駅</th><th>参考列車</th><th>着発番線</th><th>参考の扉</th><th>ゲームの扉</th><th>比較</th></tr></thead>
<tbody>{''.join(ref_rows)}</tbody></table></section></main></html>"""
(out/'京葉線.html').write_text(page,encoding='utf-8')
