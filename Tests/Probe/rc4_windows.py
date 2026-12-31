"""Validate synchronized paused windows. Export camera timing, never a driving FPS estimate."""
from collections import defaultdict
import csv
import json
import math
from pathlib import Path
import statistics
import sys

def require(ok,why):
    if not ok:raise ValueError(why)

def collect(root):
    def load(file):return json.loads((root/file).read_text())
    require(load('exit.json')['code']==0 and not (root/'drive_stop.json').exists(),'guard stopped')
    flags=load('command.json')
    args=dict(a.split('=',1) for a in flags if a.startswith('-') and '=' in a)
    events=load('extension_report.json')['events']
    end,=[e for e in events if e['event']=='extension']
    require(end['valid'] and int(args['-OTRoute'])==end['slot'],'route failed')
    utility=(root/'scheduling.json').exists()
    sample=defaultdict(list)
    groups=defaultdict(list)
    for e in events:
        if e['event']=='window':groups[e['key']].append(e)
        if e['event']=='still_frame':sample[e['key'],e['yaw']].append(e)
    points=[int(x) for x in args.get('-OTFocusList',args.get('-OTFocusM','')).split('+') if x]
    if '-OTWindowViews' in flags:
        require(points and list(groups)==points,'missing or unordered points')
        for key,group in groups.items():
            require([r['yaw'] for r in group]==[0,-82,82] and
                    len({(r['tick'],r['m'],r['slot']) for r in group})==1,'camera mismatch')
            for side in ('Front','Left','Right'):
                p=root/f'Focus_{key:05d}_{side}.png'
                with p.open('rb') as f:require(f.read(8)==b'\x89PNG\r\n\x1a\n' and p.stat().st_size>128,p)
    if '-OTStillStats' in flags:
        for key in points:
            for yaw in ([0,-82,82] if groups else [0]):
                require(len(sample[key,yaw])==40,'expected 40 stationary frames')
    for (key,yaw),rows in sample.items():
        def metric(name,stat=statistics.median):
            values=[r[name] for r in rows]
            if len(values)!=40 or not all(math.isfinite(v) and v>0 for v in values):return ''
            return round(stat(values),4)
        def p95(values):return sorted(values)[math.ceil(.95*len(values))-1]
        yield [root.name,end['slot'],end['id'],args.get('-OTTime','1'),args.get('-OTWeather','0'),
               'utility' if utility else 'default',key,yaw,rows[0]['m'],len(rows),
               metric('ms'),metric('ms',p95),metric('gpu_ms'),metric('gpu_ms',p95),
               metric('draws'),metric('primitives'),metric('rss_mib',max)]
    print(root.name,end['id'],len(groups),'locations',len(sample),'timing groups',file=sys.stderr)

if __name__=='__main__':
    results=[row for s in sys.argv[1:] for row in collect(Path(s))]
    out=csv.writer(sys.stdout,lineterminator='\n')
    out.writerow('run slot id time weather scheduling key yaw metres samples median_ms p95_ms gpu_median_ms gpu_p95_ms median_draws median_primitives peak_rss_mib'.split())
    out.writerows(results)
