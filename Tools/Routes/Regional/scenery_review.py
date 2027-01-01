"""Compare matching CPU scenery runs, separately from UE observations."""
from collections import Counter
import csv
from pathlib import Path
import sys

def load(path):
    with (path/'scenery.tsv').open(encoding='utf-8') as f:
        rows=list(csv.DictReader(f,delimiter='\t'))
    by_service={r['service']:r for r in rows}
    if not rows or len(rows)!=len(by_service):
        raise ValueError('Missing or duplicate service')
    return by_service

def compare(previous,current,folder):
    first=load(previous)
    last=load(current)
    with (folder/'ROUTE_COVERAGE.csv').open(encoding='utf-8-sig') as f:
        roster=list(csv.DictReader(f))
    if first.keys()!=last.keys() or set(last)!={r['列車ID'] for r in roster} or len(last)!=len(roster):
        raise ValueError('Menu does not match both captures')
    numbers=Counter()
    rows=[]
    for item in roster:
        key=item['列車ID']
        a,b=first[key],last[key]
        if a['path']!=b['path'] or b['path']!=item['経路ID'] or a['samples']!=b['samples']:
            raise ValueError('Route or length changed '+key)
        if int(b['samples'])<=0 or not 0<=float(b['new_max_rise_m'])<=.735:
            raise ValueError('Invalid geometry '+key)
        for k in ['samples','branch','water','deck_joins','old_steps']:
            numbers[k]+=int(b[k])
        numbers['old']+=int(a['rim_before'])
        numbers['first']+=int(a['rim_after'])
        numbers['last']+=int(b['rim_after'])
        rows.append([item['番号'],key,b['path'],item['路線'],item['始発'],item['終着'],b['samples'],
                     b['branch'],b['water'],b['rise_m'],b['peak_m'],a['rim_before'],a['rim_after'],b['rim_after'],
                     b['rim_max_m'],b['deck_joins'],b['old_steps'],b['new_max_rise_m'],'未確認'])
    with (folder/'SCENERY_COVERAGE.csv').open('w',encoding='utf-8',newline='') as f:
        writer=csv.writer(f,lineterminator='\n')
        writer.writerow('番号 列車ID 経路ID 路線 始発 終着 高さ検査区間数 共通描画対象区間数 水面区間数 最大レール高低差m 同区間起点m 高架端ずれ旧方式 高架端ずれ初回 高架端ずれ再検査 最大残差m 並行高架接続点 旧方式段差箇所 最大相対高低差m 実機映像'.split())
        writer.writerows(rows)
    print(len(set(r['path'] for r in last.values())),'paths',len(last),'services',dict(numbers))
    print('Comparison',*(p.joinpath('commit.txt').read_text().strip() for p in [previous,current]))
    print('Residuals',[(r[1],r[13],r[14]) for r in rows if int(r[13])])
if __name__=='__main__':
    compare(Path(sys.argv[1]),Path(sys.argv[2]),Path('Reports/RegionalExpansion'))
