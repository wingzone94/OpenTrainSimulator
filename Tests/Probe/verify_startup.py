"""Validate two independent launches using the same isolated startup history."""
import csv, json, math, sys
from pathlib import Path
def verify(folder, count):
    assert json.loads((folder/'exit.json').read_text())['code']==0
    assert not (folder/'drive_stop.json').exists()
    report=json.loads((folder/'startup_report.json').read_text(encoding='utf-8-sig'))
    assert report['build_config']=='Shipping' and report['final_service']=='svc_chiba_e235'
    assert report['final_path_m']==0.
    assert len(list(folder.glob('*_ready.png')))==4 and (folder/'05_title.png').exists()
    with (folder/'Performance/Startup.csv').open(encoding='utf-8-sig',newline='') as f:
        rows=list(csv.DictReader(f))
    assert len(rows)==count
    item=rows[-1]
    assert item['session']==('first' if count==1 else 'restart')
    assert item['requires_cooked']=='1' and item['partial']=='0' and item['completed_draws']=='4'
    assert int(item['pso_peak'])>=max(int(item['pso_initial']),int(item['pso_pending']))
    assert int(item['pso_background'])==bool(int(item['pso_pending']))
    durations=[float(item[k+'_ms']) for k in ('fleet','route','rain','title')]
    assert min(durations)>0 and all(map(math.isfinite,durations))
    assert sum(durations)+float(item['cache_wait_ms'])<=float(item['preparation_ms'])+.01
    assert float(item['begin_play_ms'])+float(item['preparation_ms'])<=float(item['engine_to_title_ms'])+.01
    return rows

if __name__=='__main__':
    first=verify(Path(sys.argv[1]),1)
    both=verify(Path(sys.argv[2]),2)
    assert first==both[:1]
    print('PASS Cook, four observed draws, first / restart history, PSO queue and frozen vehicle')
    for row in both:print(row['session'],row['engine_to_title_ms'],row['preparation_ms'],row['pso_peak'])
