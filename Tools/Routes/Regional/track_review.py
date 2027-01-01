"""Group actual station plans and 6.25 m samples without certifying real-world matches."""
from pathlib import Path
from collections import defaultdict,Counter
import csv,sys,math,re
root=Path('Reports/RegionalExpansion')
rows=list(csv.DictReader(open(sys.argv[1]),delimiter='\t'))
services={r['列車ID']:r for r in csv.DictReader((root/'ROUTE_COVERAGE.csv').open())}
paths=defaultdict(list)
seen=Counter()
# Some dedicated UE builders do not go through BranchTrack. Preserve the
# original gaps in the raw capture, and record supplemental data separately.
drive=Path('Source/OTGame/Private/Drive')
def axes(name,expr):
    text=(drive/name).read_text(encoding='utf-8')
    match=re.search(expr,text)
    if not match:
        raise ValueError('Check track builder offsets in '+name)
    return [float(v.strip().rstrip('f')) for v in match[1].split(',')]

subway=axes('BuildUnderground.inl',r'for\(double Y:\{([^}]+)\}\)\s*\{\s*if\(Y>11.6')
yard=axes('BuildShinagawa.inl',r'for\(float Y:\{([^}]+)\}\)\s*\{\s*Chord\(TC_Track')
near,far=re.search(r'if\s*\(Parallel\)\s*\{\s*Tracks\(([0-9.]+)f\);Tracks\(([0-9.]+)f\);',(drive/'BuildLandscape.inl').read_text()).groups()
extra=[]
for r in rows:
    assert services[r['service']]['経路ID']==r['path']
    seen[r['service']]+=int(r['stop'])
    flags=[]
    if int(r['roads'])<0:flags.append('線路本数未集計')
    if int(r['valid_face'])<0:flags.append('個別構造要確認')
    if int(r['stop']) and int(r['valid_face'])>=0 and int(r['valid_face'])!=1:flags.append('開扉面要確認')
    gap=float(r['min_axis_gap'])
    roads=int(r['roads'])
    if not math.isfinite(gap):raise ValueError(r['station'])
    if gap<0 and roads>1:
        other=float(r['opposite_m'])
        values=[]
        if r['geometry']=='metro' and roads in (2,4):
            values=subway[:roads]
            source='地下ホーム固定軸'
        elif r['geometry']=='surface' and roads==2:
            values=[0.,other]
            source='本線対向位置'
        elif r['station_id']=='shinagawa' and roads==9:
            values=[0.,other,float(near),float(far),*yard]
            source='品川構内の基準軸'
            flags.append('並行線の実描画位置要確認')
        if values:
            if (len(values)!=roads or 0. not in values or other not in values
                    or not all(map(math.isfinite,values))):raise ValueError(r['station'])
            values.sort()
            gap=min(b-a for a,b in zip(values,values[1:]))
            extra.append([r['slot'],r['service'],r['station'],source,roads,' '.join(map(str,values)),round(gap,4)])
        else:flags.append('線路中心間隔未集計')
    if 0<=gap<3.4:flags.append('中心間隔要確認')
    if float(r['max_step'])>6.26:flags.append('中心線要確認')
    if float(r['max_lateral_step'])>1.5:flags.append('分岐・対向変化要確認')
    r['flag']='、'.join(flags) or '抽出条件内'
    paths[r['path']].append(r)
assert len(paths)==155 and set(services)==set(seen)
assert all(seen[k]==int(v['停車駅数']) for k,v in services.items())
with (root/'TRACK_GAPS.csv').open('w') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow('番号 列車ID 駅 計算根拠 線路数 基準軸m 基準最小間隔m'.split())
    w.writerows(sorted(extra,key=lambda row:(int(row[0]),row[2])))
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
