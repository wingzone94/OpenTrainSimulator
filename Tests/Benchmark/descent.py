"""Ofuna descent diagnostic. Never infer a displayed frame from a tick or callback."""
import argparse
import csv
import json
import math
from pathlib import Path
from profile_drive import digest, numbers, render_summary

MARKS = (18720,19000,19120,19190)

def presented(report,rows,complete):
    result={'stats':None,'verified_60':False,'reasons':[]}
    problems=result['reasons']
    if not complete:problems.append('incomplete drive')
    if len(rows)!=report['presented_frames']:
        raise ValueError('present count mismatch')
    if len(rows)<2:problems.append('no display intervals')
    if report['present_dropped'] or report['unpresented_drawables']:problems.append('dropped or unpresented drawables')
    if report['present_cb_timestamps'] or report['present_hw_timestamps']!=len(rows) or any(int(r['hw_ts'])!=1 for r in rows):
        problems.append('incomplete hardware timestamps')
    if problems:return result
    parsed=digest(rows)
    if parsed['gap_count']:problems.append('sequence gaps')
    if float(rows[0]['path_m'])>MARKS[0] or float(rows[-1]['path_m'])<MARKS[2]:
        problems.append('does not cover descent')
    if problems:return result
    # Restrict the rate comparison to the actual slope, not the warmup or level track.
    first=next(i for i,r in enumerate(rows) if float(r['path_m'])>=MARKS[0])
    last=next(i for i,r in enumerate(rows) if float(r['path_m'])>=MARKS[2])
    if last<=first:raise ValueError('empty slope')
    result['stats']=digest(rows[first:last+1])
    rate=result['stats']['all_presentations']
    result['verified_60']=rate['avg_fps']>=60 and rate['p95_ms']<=1000/60
    return result

def inspect(folder,cpus):
    if cpus<1:raise ValueError('invalid CPU count')
    read=lambda f:json.loads(f.read_text(encoding='utf-8-sig'))
    paths=list(folder.glob('descent*_report.json'))
    if len(paths)!=1 or read(folder/'exit.json')['code']!=0:raise ValueError('no unique, cleanly exited test')
    report=read(paths[0])
    if report['test_mode']!='descent' or report['build_config']!='Shipping' or report['final_service']!='svc_ofuna_e235':
        raise ValueError('not a packaged Ofuna descent test')
    with (folder/'render_frames.csv').open() as file:frames=list(csv.DictReader(file))
    with (folder/'presents.csv').open() as file:rows=list(csv.DictReader(file))
    markers=[e['targetM'] for e in report['events'] if e['event']=='descentMarker']
    meta,=[e for e in report['events'] if e['event']=='renderFrames']
    if not meta['written'] or meta['rows']!=len(frames) or meta['omitted']:raise ValueError('frame trace missing rows')
    if any(not math.isfinite(float(r['path_m'])) for r in frames) or any(float(b['path_m'])<float(a['path_m']) for a,b in zip(frames,frames[1:])):
        raise ValueError('invalid path')
    complete=(paths[0].name=='descent_report.json' and tuple(markers)==MARKS and
              float(frames[0]['path_m'])<=MARKS[0] and float(frames[-1]['path_m'])>=MARKS[-1])
    health=[r for r in map(json.loads,(folder/'health.jsonl').read_text().splitlines()) if r.get('pgid',0)>0]
    if not health:raise ValueError('no host monitor')
    host={k:numbers(r.get(k) for r in health) for k in
          ('system_gpu_pct','pressure','thermal','cpu_speed_limit','memory_free_pct','group_rss_kib')}
    host['process_group_cpu_pct']=numbers(r['group_cpu_pct_one_core']/cpus for r in health)
    slope=[r for r in frames if MARKS[0]<=float(r['path_m'])<=MARKS[2]]
    return dict(diagnostics_only=True,complete=complete,display=presented(report,rows,complete),
                game_frame_trace=render_summary(frames),slope_game_frames=render_summary(slope) if slope else None,
                host_including_launch=host,logical_cpus=cpus,raw=report)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('folder',type=Path)
    p.add_argument('--cpus',type=int,required=True)
    p.add_argument('--out',type=Path,required=True)
    args=p.parse_args()
    report=inspect(args.folder,args.cpus)
    with args.out.open('x') as out:
        json.dump(report,out,ensure_ascii=False,allow_nan=False,indent=2)
    print('complete',report['complete'],'display',report['display']['verified_60'],report['display']['reasons'])
    print('Engine frame intervals ms',report['game_frame_trace']['stats']['frame_ms'])
