"""Cross-check one isolated -OTTitleSeconds run; never infer presentation from ticks."""
import csv
import json
import math
import statistics
import sys
from pathlib import Path


def analyze(run):
    if (run/'drive_stop.json').exists():
        raise ValueError("guard stopped the game")
    def rows(name):
        with (run/name).open(encoding='utf-8-sig', newline='') as f:
            return list(csv.DictReader(f))
    def check(ok, message):
        if not ok:
            raise ValueError(message)
    info=json.loads((run/'startup_report.json').read_text(encoding='utf-8-sig'))
    status=json.loads((run/'exit.json').read_text(encoding='utf-8-sig'))
    check(status.get('code')==0 and 'stop' not in status, 'incomplete or failed process')
    check(info.get('test_mode')=='startup', 'wrong report')
    check(info.get('present_source') not in (None,'','not_armed'), 'no presentation probe')
    cmd=json.loads((run/'command.json').read_text())
    durations=[s.partition('=')[2] for s in cmd if s.startswith('-OTTitleSeconds=')]
    check(len(durations)==1, 'missing or repeated capture duration')
    duration=int(durations[0])
    check(0 < duration <= 30 and '-OTDriveTest=startup' in cmd, 'wrong test')
    check(not (run/'scheduling.json').exists(), 'background task')
    events=next((v for v in info.values() if isinstance(v,list) and v and isinstance(v[0],dict)
                 and any(x.get('event')=='window' for x in v)),[])
    window=next((x for x in events if x.get('event')=='window'),{})
    check(window.get('observations',0)>0 and not any(window.get(k) for k in ('hidden','inactive','changed')),
          'window hidden, unfocused, changed or unobserved')
    check(not info['present_dropped'], 'lost timing samples')
    ticks=rows('Performance/GameThread.csv')
    check(ticks and all(row['screen']=='title' for row in ticks), 'unexpected state')
    presented=rows('presents.csv')
    check(len(presented)==info['presented_frames'] and len(presented)>=2, 'missing frames')
    check(info['present_hw_timestamps']==len(presented) and not info['present_cb_timestamps'],
          'timestamp counters do not match hardware samples')
    check(all(int(p['hw_ts'])==1 for p in presented),'missing hardware timestamps')
    times=[int(p['present_ns']) for p in presented]
    delta=[(b-a)/1e6 for a,b in zip(times,times[1:])]
    check(min(delta)>0 and sum(delta)>=duration*900,'nonmonotonic or short capture')
    n=len(delta)
    ordered=sorted(delta)
    return dict(source=info['present_source'],size=[info['drawable_width'],info['drawable_height']],
                intervals=n,elapsed=sum(delta)*.001,mean_fps=n*1000/sum(delta),
                median_ms=statistics.median(delta),p95_ms=ordered[math.ceil(.95*n)-1],
                max_ms=max(delta),over50=sum(v>50 for v in delta),over100=sum(v>100 for v in delta),
                unpresented=info['unpresented_drawables'],ticks=sum(int(r['n']) for r in ticks))


if __name__=='__main__':
    print(json.dumps(analyze(Path(sys.argv[1])),indent=2))
