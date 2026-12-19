"""Combine packaged drive timestamps and monitored host samples without inventing
a presentation for a missing frame. Both short and full runs are diagnostic.
The 60 km acceptance run still needs summarize.py and the original gate.
"""
import argparse
import csv
import json
import math
from pathlib import Path
import statistics
from summarize import metrics

def numbers(xs):
    xs=sorted(x for x in xs if x is not None and math.isfinite(x))
    if not xs:return None
    return dict(n=len(xs),min=xs[0],mean=round(statistics.mean(xs),3),
                median=round(statistics.median(xs),3),p95=round(xs[math.ceil(.95*len(xs))-1],3),max=xs[-1])

def digest(rows):
    if len(rows)<2:raise ValueError('not enough presentations')
    result=[];crossings=[];gaps=0
    for a,b in zip(rows,rows[1:]):
        t=int(b['present_ns'])-int(a['present_ns'])
        p=float(a['path_m']);q=float(b['path_m'])
        delta=int(b['present_id'])-int(a['present_id'])
        if delta<1 or t<=0 or p>q or p<0 or not (math.isfinite(p) and math.isfinite(q)):
            raise ValueError('invalid interval')
        gaps+=delta-1
        result.append((p,q,t))
        for edge in range((1+int(p//500))*500,1+int(q),500):
            crossings.append(dict(m=edge,before_m=p,after_m=q,ms=t/1e6))
    for boundary in crossings:
        k=boundary['m']
        boundary['within_15m']=metrics([t for p,q,t in result if q>=k-15 and p<=k+15])
    sampled={k:numbers(float(r[k]) for r in rows) for k in ('gt_ms','rt_ms','gpu_ms')}
    return dict(all_presentations=metrics([t for _,_,t in result]),gap_count=gaps,hardware_samples=sum(int(r['hw_ts']) for r in rows),
                final_m=result[-1][1],timing_ms=sampled,crossings=crossings)

def render_summary(rows):
    if not rows:raise ValueError('empty render trace')
    timing={}
    marks=[]
    previous=None
    for i,r in enumerate(rows):
        stamp=float(r['elapsed_s'])
        load=float(r['last_swap_ms'])
        if (not math.isfinite(stamp) or (previous is not None and stamp<=previous) or
             not math.isfinite(load) or load<0 or float(r['frame_ms'])<0):
            raise ValueError('invalid render trace')
        if load>0:
            # HISM work and GPU execution can follow the submission by several
            # frames. Keep the local window distinct from the synchronous cost.
            window=rows[max(0,i-2):i+8]
            marks.append(dict(cell=int(r['cell']),path_m=float(r['path_m']),submit_ms=load,
                              nearby_max_ms=max(float(t['frame_ms']) for t in window)))
        previous=stamp
    for k in ['frame_ms','gt_ms','rt_ms','gpu_ms','physical_mib','draw_calls','triangles']:
        timing[k]=numbers(float(r[k]) for r in rows)
    return dict(frames=len(rows),stats=timing,submissions=marks)

def analyze(folder,logical_cpus):
    if logical_cpus<1:raise ValueError('specify the test host logical cpu count')
    raw=list(folder.glob('bench*_report.json'))
    if len(raw)!=1:raise ValueError('one report required')
    read=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    rep=read(raw[0])
    if read(folder/'exit.json')['code']!=0:raise ValueError('game did not exit cleanly')
    with (folder/'presents.csv').open() as f:body=digest(list(csv.DictReader(f)))
    if body['all_presentations']['intervals']+1!=rep['presented_frames']:raise ValueError('frame count mismatch')
    health=[r for r in map(json.loads,(folder/'health.jsonl').read_text().splitlines()) if r.get('pgid',0)>0]
    output={k:rep.get(k) for k in ('test_mode','gpu','rhi','build_config','drawable_width','drawable_height','quality_preset',
        'present_hw_timestamps','present_cb_timestamps','present_dropped','unpresented_drawables','draw_calls_last','primitives_last','peak_physical_mib',
        'tile_swaps','max_tile_swap_ms','forward_shading','warmup_s','events')}
    trace=folder/'render_frames.csv'
    if trace.is_file():
        with trace.open() as f:output['render']=render_summary(list(csv.DictReader(f)))
    output['png_captured']=len(list(folder.glob('*.png')))
    output['host_including_launch']={key:numbers(r.get(key) for r in health) for key in (
        'system_gpu_pct','system_gpu_raw','system_gpu_pstate_raw','group_rss_kib','thermal','pressure','cpu_speed_limit','memory_free_pct')}
    output['host_including_launch']['cpu_process_group_pct']=numbers(r['group_cpu_pct_one_core']/logical_cpus for r in health)
    output['host_including_launch']['logical_cpus']=logical_cpus
    output['diagnostics_only']=True
    output.update(body)
    return output

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    cli.add_argument('--cpus',type=int,required=True)
    cli.add_argument('--out',type=Path,required=True)
    a=cli.parse_args()
    data=analyze(a.folder,a.cpus)
    with a.out.open('x') as f:json.dump(data,f,indent=2,ensure_ascii=False,allow_nan=False)
    print(data['all_presentations'],len(data['crossings']),'crossings')

