"""Offline, printable Ofuna and Tokyo working timetable, generated from the same staged calls."""
import argparse
import json
from pathlib import Path
from html import escape

ROOT = Path(__file__).resolve().parents[2]
PACK = ROOT/'Data/Routes/yokosuka_local.json'
PERIODS = ((6,'朝'),(12,'昼'),(17,'夕方'),(20,'夜'))


def render(tokyo=False):
    data = json.loads(PACK.read_text(encoding='utf-8'))
    names = {n['id']:n['name'] for n in data['nodes']}
    service = 'svc_kimitsu_e235_local' if tokyo else 'svc_ofuna_e235'
    calls = next(s['calls'] for s in data['services'] if s['id']==service)
    if tokyo:
        # Same station boundaries and clock origin as TokyoService.h.
        ids = [c['nodeId'] for c in calls]
        calls = calls[ids.index('zushi'):ids.index('tokyo')+1]
        assert len(calls)==14
        notes = {'zushi':'始発','yokohama':'右手に京急','musashi_kosugi':'左手に新幹線','tokyo':'終着'}
        guide = '<b>横浜</b>を出ると右側に京急、鶴見付近で頭上に鶴見線が現れます。<b>武蔵小杉</b>からは左手の東海道新幹線と相鉄・JR直通線が見どころです。'
    else:
        assert len(calls)==9 and calls[-1]['nodeId']=='ofuna'
        notes = {'kurihama':'始発', 'taura':'先頭の一部ドアを閉鎖', 'zushi':'発車時刻まで停車',
                 'kamakura':'江ノ島電鉄線に接続', 'ofuna':'終着'}
        guide = '<b>田浦</b>では先頭車の一部のドアを閉めたままにします。<b>逗子</b>では5分間停車します。<b>大船</b>では東海道線・根岸線・湘南新宿ライン・湘南モノレールに接続します。'
    origin = calls[0]['depS']
    mins,secs = divmod(calls[-1]['arrS']-origin,60)
    def cell(value):
        return f'<time data-t="{value}">{12+value//3600:02}:{value//60%60:02}:{value%60:02}</time>'
    def row(i,c):
        a,d = c['arrS']-origin,c['depS']-origin
        start,end = i==0,i==len(calls)-1
        arrival = '<span>始発</span>' if start else cell(a)
        departure = '<span>終着</span>' if end else cell(d)
        hold = '—' if start or end else f'{(d-a)//60}分{(d-a)%60:02}秒'
        return (f'<tr><th scope="row"><i>JO{i+(6 if tokyo else 1):02}</i>{escape(names[c["nodeId"]])}</th>'
                f'<td>{arrival}</td><td>{departure}</td><td>{hold}</td>'
                f'<td>{notes.get(c["nodeId"],"")}</td></tr>')
    rows = '\n'.join(row(i,c) for i,c in enumerate(calls))
    periods = ''.join(f'<button data-h="{h}" aria-pressed="{str(h==12).lower()}">{label}　{h:02}時</button>'
                      for h,label in PERIODS)
    return (Path(__file__).with_name('timetable.html').read_text(encoding='utf8')
            .replace('{buttons}',periods).replace('{calls}',rows)
            .replace('{start}',escape(names[calls[0]['nodeId']]))
            .replace('{end}',escape(names[calls[-1]['nodeId']]))
            .replace('{cars}','15' if tokyo else '11').replace('{count}',str(len(calls)))
            .replace('{key}','0' if tokyo else '9').replace('{notes}',guide)
            .replace('{duration}',f'{mins}分'+(f'{secs}秒' if secs else '')))


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('output',type=Path)
    parser.add_argument('--tokyo',action='store_true')
    opt=parser.parse_args()
    opt.output.write_text(render(opt.tokyo),encoding='utf8')
