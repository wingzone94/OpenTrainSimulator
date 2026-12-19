"""Offline, printable Ofuna working timetable, generated from the same staged calls."""
import argparse
import json
from pathlib import Path
from html import escape

ROOT = Path(__file__).resolve().parents[2]
PACK = ROOT/'Data/Routes/yokosuka_local.json'
PERIODS = ((6,'朝'),(12,'昼'),(17,'夕方'),(20,'夜'))


def render():
    data = json.loads(PACK.read_text(encoding='utf-8'))
    names = {n['id']:n['name'] for n in data['nodes']}
    calls = next(s['calls'] for s in data['services'] if s['id']=='svc_ofuna_e235')
    assert len(calls)==9 and calls[-1]['nodeId']=='ofuna'
    notes = {'kurihama':'始発', 'taura':'先頭の一部ドアを閉鎖', 'zushi':'発車時刻まで停車',
             'kamakura':'江ノ島電鉄線に接続', 'ofuna':'終着'}
    def cell(value):
        return f'<time data-t="{value}">{12+value//3600:02}:{value//60%60:02}:{value%60:02}</time>'
    def row(i,c):
        a,d = c['arrS'],c['depS']
        start,end = i==0,i==len(calls)-1
        arrival = '<span>始発</span>' if start else cell(a)
        departure = '<span>終着</span>' if end else cell(d)
        hold = '—' if start or end else f'{(d-a)//60}分{(d-a)%60:02}秒'
        return (f'<tr><th scope="row"><i>JO{i+1:02}</i>{escape(names[c["nodeId"]])}</th>'
                f'<td>{arrival}</td><td>{departure}</td><td>{hold}</td>'
                f'<td>{notes.get(c["nodeId"],"")}</td></tr>')
    rows = '\n'.join(row(i,c) for i,c in enumerate(calls))
    periods = ''.join(f'<button data-h="{h}" aria-pressed="{str(h==12).lower()}">{label}　{h:02}時</button>'
                      for h,label in PERIODS)
    return (Path(__file__).with_name('timetable.html').read_text(encoding='utf8')
            .replace('{buttons}',periods).replace('{calls}',rows)
            .replace('{mins}',str(calls[-1]['arrS']//60)))


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('output',type=Path)
    opt=parser.parse_args()
    opt.output.write_text(render(),encoding='utf8')
