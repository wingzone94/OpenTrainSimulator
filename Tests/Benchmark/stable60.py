"""Metal presentation budget and graph. Never substitute engine frames for displays."""
import argparse
import csv
import json
from pathlib import Path
from profile_drive import digest, render_summary, numbers


def assess(rep, rows, frames, health, captured):
    events={e['event']:e for e in rep['events']}
    settings=events['presentationSettings']
    stats=render_summary(frames)
    result=dict(settings=settings,render=stats,
                host={k:numbers(s.get(k) for s in health) for k in
                      ('cpu_speed_limit','thermal','pressure','memory_free_pct','group_rss_kib','system_gpu_pct')})
    valid=(len(rows)>1 and rep['present_source']=='MTLDrawable.presentedTime' and
           rep['present_hw_timestamps']==rep['presented_frames']==len(rows) and
           all(r['hw_ts']=='1' and int(r['present_ns'])>0 for r in rows))
    if not valid:
        return dict(result,status='NOT TESTED',reason='missing or mixed hardware timestamps'),[]
    report=digest(rows)
    intervals=[int(b['present_ns'])-int(a['present_ns']) for a,b in zip(rows,rows[1:])]
    m=report['all_presentations']
    m['over_33_3ms']=sum(t>33300000 for t in intervals)
    target={'bench12':(12000,'zushi'),'bench6':(60000,'chiba')}.get(rep['test_mode'])
    asset=events.get('assetCheck',{})
    trace=events.get('renderFrames',{})
    ok=dict(uncapped=settings['ceiling']==settings['vsync']==0,
            native_setting=settings['scale']==trace.get('scale')==100 and
                           (rep['drawable_width'],rep['drawable_height'])==(1280,720),
            shipping=rep['build_config'].lower()=='shipping' and 'metal' in rep['rhi'].lower(),
            stock=asset.get('meshesMissing')==asset.get('wavesMissing')==0,
            route=bool(target and float(rows[0]['path_m'])==0 and
                       abs(target[0]-report['final_m'])<=2 and
                       events.get('stop',{}).get('nodeId')==target[1] and rep['final_phase']!=5),
            coverage=report['gap_count']==rep['present_dropped']==rep['present_cb_timestamps']==0 and
                     rep['unpresented_drawables']==0 and trace.get('written') and
                     trace.get('omitted')==0 and trace.get('rows')==len(frames),
            guard=bool(health) and all(s.get('cpu_speed_limit')==100 and s.get('thermal') in (0,1)
                  and s.get('pressure')==1 and s['memory_free_pct']>=12 for s in health),
            uninterrupted=not captured and 'timing_fault_resume' not in events)
    budget=dict(average=m['avg_fps']>=60,p95=m['p95_ms']<=16.67,p99=m['p99_ms']<=18.5,
                low=m['low_1pct_fps']>=55,stutters=m['over_100ms']==0)
    result.update(report,eligibility=ok,budget=budget,
                  status=('PASS' if all(budget.values()) else 'FAIL') if all(ok.values()) else 'DIAGNOSTIC',
                  unpresented=rep['unpresented_drawables'])
    return result,intervals


def graph(times, label, path):
    # Preserve maxima, even when a long trace exceeds the graph width.
    stride=max(1,(len(times)+999)//1000)
    samples=[max(times[i:i+stride])/1e6 for i in range(0,len(times),stride)]
    ceiling=max(40.,max(samples)*1.08)
    y=lambda ms: 320-250*ms/ceiling
    lines=['<svg xmlns="http://www.w3.org/2000/svg" width="1120" height="385" viewBox="0 0 1120 385">',
           '<rect width="1120" height="385" fill="#0b1826"/><g font-family="sans-serif" fill="#f1f6ff">',
           f'<text x="65" y="36" font-size="20">{label}   ·   {len(times)} intervals   ·   peak per {stride}</text>']
    for level in (0,16.67,33.3,ceiling):
        lines.append(f'<path stroke="#496277" d="M65 {y(level)}h1000"/><text x="6" y="{y(level)+4}">{level:.2f}</text>')
    for i,v in enumerate(samples):
        color='#ffac78' if v>16.67 else '#4ad5c8'
        lines.append(f'<path d="M{65+1000*i/len(samples):.1f} 320V{y(v):.2f}" stroke="{color}" stroke-width="1.2"/>')
    lines.append('<text x="65" y="359">ms   ·   ordered intervals   ·   orange above 16.67 ms</text></g></svg>')
    path.write_text(''.join(lines))


def run(folder):
    read=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    status=read(folder/'exit.json')
    if 'stop' in status: raise ValueError('guard stopped the run: '+str(status['stop']))
    if status['code']!=0: raise ValueError('unclean exit')
    rep,=folder.glob('bench*_report.json')
    def records(name):
        with (folder/name).open(encoding='utf-8-sig') as stream:return list(csv.DictReader(stream))
    health=[json.loads(s) for s in (folder/'health.jsonl').read_text().splitlines()]
    frames=records('render_frames.csv')
    result,intervals=assess(read(rep),records('presents.csv'),frames,health,any(folder.glob('*.png')))
    (folder/'budget.json').write_text(json.dumps(result,indent=2))
    if intervals:graph(intervals,'Metal presentedTime',folder/'present.svg')
    graph([float(f['frame_ms'])*1e6 for f in frames],'Engine frame time (diagnostic only)',folder/'engine.svg')
    print(result['status'],result.get('all_presentations'),result.get('eligibility'))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    run(parser.parse_args().folder)
