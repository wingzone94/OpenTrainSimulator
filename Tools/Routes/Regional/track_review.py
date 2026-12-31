"""Group actual station plans and 6.25 m samples without certifying real-world matches."""
from pathlib import Path
from collections import defaultdict,Counter
import csv,sys
root=Path('Reports/RegionalExpansion')
rows=list(csv.DictReader(open(sys.argv[1]),delimiter='\t'))
services={r['列車ID']:r for r in csv.DictReader((root/'ROUTE_COVERAGE.csv').open())}
paths=defaultdict(list)
seen=Counter()
for r in rows:
    assert services[r['service']]['経路ID']==r['path']
    seen[r['service']]+=int(r['stop'])
    flags=[]
    if int(r['roads'])<0:flags.append('線路本数未集計')
    if int(r['valid_face'])<0:flags.append('個別構造要確認')
    if int(r['stop']) and int(r['valid_face'])>=0 and int(r['valid_face'])!=1:flags.append('開扉面要確認')
    if 0<=float(r['min_axis_gap'])<3.4:flags.append('中心間隔要確認')
    if float(r['max_step'])>6.26:flags.append('中心線要確認')
    if float(r['max_lateral_step'])>1.5:flags.append('分岐・対向変化要確認')
    r['flag']='、'.join(flags) or '抽出条件内'
    paths[r['path']].append(r)
assert len(paths)==155 and set(services)==set(seen)
assert all(seen[k]==int(v['停車駅数']) for k,v in services.items())
with (root/'TRACK_COVERAGE.csv').open('w') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow('経路ID 系統 始発 終着 列車数 地点枠 停車枠 サンプル数 最大中心移動m 最大対向移動m 要確認枠 実景判定'.split())
    for key,rs in sorted(paths.items(),key=lambda item:min(int(r['slot']) for r in item[1])):
        first=services[rs[0]['service']]
        w.writerow([key,first['路線'],first['始発'],first['終着'],len(set(r['slot'] for r in rs)),len(rs),
            sum(int(r['stop']) for r in rs),sum(int(r['samples']) for r in rs),
            max(float(r['max_step']) for r in rs),max(float(r['max_lateral_step']) for r in rs),
            sum(r['flag']!='抽出条件内' for r in rs),'実景・動画照合待ち'])
with (root/'TRACK_STATIONS.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n')
    w.writeheader();w.writerows(sorted(rows,key=lambda r:(int(r['slot']),int(r['index']))))
print(len(paths),len(seen),len(rows),sum(seen.values()),sum(int(r['samples']) for r in rows),Counter(r['flag'] for r in rows))
