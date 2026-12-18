"""Report the per-lap timing gate separately from the full hardware acceptance decision."""
import argparse
import csv
import json
from pathlib import Path
from summarize import summarize


def compare(traces):
    if len(traces)!=3:
        raise ValueError('three complete runs are required')
    laps=[]
    for trace in traces:
        report=summarize(trace)
        metrics=report['overall']
        report['timing_ok']=metrics['avg_fps']>=30 and metrics['p95_ms']<=33.3
        report['budget_ok']={'p99':metrics['p99_ms']<=50,'no_over_100':metrics['over_100ms']==0}
        report['missing_boundaries']=[m for m,window in report['boundaries'].items() if window is None]
        laps.append(report)
    return {'laps':laps,'all_timing_ok':all(r['timing_ok'] for r in laps),
            'boundary_coverage':not any(r['missing_boundaries'] for r in laps),
            'requires_external_evidence':['present source','build and settings','stop events',
                'monitor continuity','tile readiness','game/render/GPU timing','memory']}


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('trace',nargs=3,type=Path)
    args=parser.parse_args()
    if len({p.resolve() for p in args.trace})!=3:
        parser.error('distinct lap files required')
    def records(path):
        with path.open(encoding='utf-8-sig',newline='') as f:
            yield from csv.DictReader(f)
    result=compare([records(p) for p in args.trace])
    print(json.dumps(result,indent=2))
    if not result['all_timing_ok'] or not result['boundary_coverage']:
        raise SystemExit(1)
