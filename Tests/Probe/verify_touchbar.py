"""Verify the isolated in-game AppKit path. Physical taps remain a manual test."""
import argparse
import csv
import json
from pathlib import Path

ACTIVE = {
    # stage, segmented selection, preset identifier, fps ceiling, viewport
    'standard': (0, 0, 30, 1280, 720),
    'ultra': (1, 2, 60, 1280, 720),
    'prime': (2, 3, 60, 1920, 1080),
    'back': (0, 0, 30, 1280, 720),
    'keyboard': (1, 2, 60, 1280, 720),
    'resumed': (0, 0, 30, 1280, 720),
}
ORDER=['title','standard','ultra','prime','back','keyboard','pause','settings','resumed']

def read(p):
    return json.loads(p.read_text(encoding='utf-8-sig'))

def verify(folder, report=None):
    assert read(folder/'exit.json')['code']==0 and not (folder/'drive_stop.json').exists()
    run=read(folder/'touchbar_report.json')
    assert (run['test_mode'],run['build_config'],run['rhi'])==('touchbar','Shipping','Metal')
    rows=[e for e in run['events'] if e['event']=='bar']
    assert [r['stage'] for r in rows]==ORDER
    if report:
        with report.open('w',encoding='utf-8-sig',newline='') as f:
            writer=csv.DictWriter(f,fieldnames=list(rows[0]))
            writer.writeheader()
            writer.writerows(rows)
    issues=[]
    for row in rows:
        stage=row['stage']
        if stage in ACTIVE:
            if not(row['attached'] and row['key']):
                issues.append((stage,'AppKit attachment/key window'))
            if not row['visible']:
                issues.append((stage,'item not visible'))
            fields=tuple(row[f] for f in ('selected','preset','cap','width','height'))
            if fields!=ACTIVE[stage]:
                issues.append((stage,fields,ACTIVE[stage]))
            if stage in ('standard','ultra','prime') and not row['sent']:
                issues.append((stage,'sendAction'))
        elif row['attached'] or row['visible']:
            issues.append((stage,'item present outside driving'))
    if not run['graphics_save_restore_ok']:
        issues.append(('resumed','settings reload'))
    if not rows[6]['paused'] or rows[8]['paused']:
        issues.append(('pause','state'))
    return issues

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('folder',type=Path)
    p.add_argument('--csv',type=Path)
    args=p.parse_args()
    failures=verify(args.folder,args.csv)
    print('FAIL' if failures else 'PASS','AppKit state',failures)
    print('Physical display and physical tap: NOT TESTED')
    raise SystemExit(1 if failures else 0)
