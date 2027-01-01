"""Check the RC4 station audit against independent Keiyo expectations.

Run after regenerating TRACK_STATIONS and ROUTE_COVERAGE. The stops for
the revivals describe the game. See REVIEW_KEIYO.md for real-world limits.
"""
import argparse
import csv
from pathlib import Path
from collections import defaultdict, Counter

base = Path(__file__).resolve().parents[2] / 'Reports/RegionalExpansion'
main = '東京 八丁堀 越中島 潮見 新木場 葛西臨海公園 舞浜 新浦安 市川塩浜 二俣新町 南船橋 新習志野 幕張豊砂 海浜幕張 検見川浜 稲毛海岸 千葉みなと 蘇我'.split()
sizes = '24 12 12 12 12 14 12 24 22 12 24 34 22 24 22 22 23 36'.split()
# Only check doors when independent of arrival platform. The 7 other
# locations need an actual working timetable and track assignment.
door = dict(zip(main, '?RRRRRR?LR??R?LL??'))
rapid = set('越中島 潮見 葛西臨海公園 市川塩浜 二俣新町 新習志野 幕張豊砂'.split())
boso = '鎌取 誉田 土気 大網'.split()
sotobo = '永田 本納 新茂原 茂原 八積 上総一ノ宮 東浪見 太東 長者町 三門 大原 浪花 御宿 勝浦'.split()
togane = '福俵 東金 求名 成東'.split()
pairs = [(323,324),(325,326),(327,331),(328,332),(329,333),(330,334),(339,340),(345,346),(405,406),(407,408),(409,410)]


def read(file):
    with (base/file).open(encoding='utf-8-sig', newline='') as f:
        yield from csv.DictReader(f)


def check(ok, slot, detail):
    if not ok:
        raise ValueError(f'{slot}: {detail}')


def audit(run=None, strict=False):
    if run:
        with (run/'new.tsv').open(encoding='utf-8-sig',newline='') as f:
            fields = '番号 経路ID 列車ID 路線 始発 終着 編成ID 両数 種別 停車駅数 乗換'.split()
            routes = {int(r['番号']): r for r in csv.DictReader(f,fieldnames=fields,delimiter='\t')}
        with (run/'track.tsv').open(encoding='utf-8-sig',newline='') as f:
            track = list(csv.DictReader(f,delimiter='\t'))
    else:
        routes = {int(r['番号']): r for r in read('ROUTE_COVERAGE.csv')}
        track = read('TRACK_STATIONS.csv')
    stations = defaultdict(list)
    for row in track:
        stations[int(row['slot'])].append(row)
    total = Counter()
    for a, b in pairs:
        expected = main
        skip = set()
        if a == 323:
            expected = main + boso + sotobo
            skip = rapid.union('永田 本納 新茂原 八積'.split())
        elif a == 325:
            expected = main + boso + togane
            skip = rapid
        elif a == 409:
            expected = main[:9] + ['西船橋']
        elif a == 339:
            expected = main[:9] + ['西船橋']
            skip = set('八丁堀 越中島 潮見'.split())
        elif a == 345:
            expected = ['西船橋'] + main[10:14]
        for slot in (a, b):
            rows = stations[slot]
            info = routes[slot]
            check(rows and rows[0]['station'] == info['始発'] and rows[-1]['station'] == info['終着'], slot, 'ends')
            check(all(r['service'] == info['列車ID'] and r['path'] == info['経路ID'] for r in rows), slot, 'service')
            check(all(float(x['metres']) < float(y['metres']) for x,y in zip(rows,rows[1:])), slot, 'chainage')
            check(sum(r['stop']=='1' for r in rows)==int(info['停車駅数']), slot, 'calls')
            ordered = rows if slot == a else rows[::-1]
            segment = [r for r in ordered if a < 339 or r['station'] in main + ['西船橋']]
            check([r['station'] for r in segment] == expected, slot, 'stations')
            for r in segment:
                name = r['station']
                stop = r['stop'] == '1'
                check(stop == (name not in skip), slot, name + ' stop')
                check(not stop or r['valid_face']=='1', slot, name + ' edge')
                if name not in main:
                    continue
                total['locations'] += 1
                check(r['platforms']+r['roads'] == sizes[main.index(name)], slot, name + ' layout')
                if name == '葛西臨海公園':
                    check(stop == (r['valid_face']=='1'), slot, name + ' bypass')
                if stop:
                    total['calls'] += 1
                    if door[name] != '?':
                        check(r['opening'] == door[name], slot, name + ' side')
                        total['fixed_side'] += 1
                    else:
                        total['track_dependent'] += 1
        left, right = stations[a], stations[b]
        check(len(left) == len(right), a, 'length')
        for x,y in zip(left,reversed(right)):
            check((x['station'],x['stop'])==(y['station'],y['stop']), a, 'reverse '+x['station'])
            # generate.marks rounds both ends independently to a 25 m grid.
            # Preserve nonzero offsets in the audit, even inside one cell.
            delta = float(x['metres']) + float(y['metres']) - float(right[-1]['metres'])
            check(delta in (-25, 0, 25), a, 'distance '+x['station'])
            if delta:
                total['offsets'] += 1
                if x['station'] in main:
                    total['main_offsets'] += 1
                print(a, b, x['station'], f'{delta:+g} m')
    print(len(pairs)*2, 'services',dict(total))
    check(not strict or not total['offsets'], 'all', 'nonzero station offsets')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--run', type=Path, help='directory with live new.tsv and track.tsv')
    parser.add_argument('--strict', action='store_true', help='fail even for a single 25 m cell offset')
    args = parser.parse_args()
    audit(args.run, args.strict)
