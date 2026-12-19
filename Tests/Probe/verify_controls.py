"""Check the packaged 'controls' scenario. Scripted edges, not keyboard or speaker evidence."""
import argparse
import json
from pathlib import Path


def verify(report):
    if report['test_mode']!='controls' or not report['join_prompt_observed'] or not report['join_succeeded']:
        raise ValueError('scripted coupling did not complete')
    if report['final_phase'] != 4 or report['final_car_count']!=15:
        raise ValueError('unexpected consist or end state')
    assets,=[r for r in report['events'] if r['event']=='assetCheck']
    if assets['wavesMissing'] or assets['meshesMissing']:
        raise ValueError('missing assets')
    events=[r for r in report['events'] if r['event']=='control']
    if [r['step'] for r in events[:12]] != [0,1,1,2,2,1,1,0,-1,-1,0,0]:
        raise ValueError('unexpected notch sequence')
    if any(r['join'] or r['retry'] or r['horn'] for r in events[:12]):
        raise ValueError('unexpected actuation during driving')
    coupling=[(r['key'],r['step'],r['join'],r['retry'],r['horn']) for r in events[12:]]
    expected=[('SpaceBar',0,0,0,1),('Right',0,0,0,0),('Enter',0,0,0,0),
              ('Gamepad_FaceButton_Bottom',0,0,0,0),('Up',1,0,0,0),('Down',0,0,0,0)]
    hit,=[r for r in report['events'] if r['event']=='contact']
    if not (0<hit['ticks']<=900 and hit['gap']==0 and 0<hit['kmh']<=4 and 1<=hit['score']<=100):
        raise ValueError('invalid coupling '+repr(hit))
    if coupling!=expected:
        raise ValueError('incorrect coupling controls '+repr(coupling))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    folder=cli.parse_args().folder
    status=json.loads((folder/'exit.json').read_text())
    if status['code'] or 'stop' in status:
        raise SystemExit('unclean exit')
    verify(json.loads((folder/'controls_report.json').read_text(encoding='utf-8-sig')))
    for shot in ('coupling.png','approach.png'):
        if not (folder/shot).is_file():raise SystemExit('missing '+shot)
    print('PASS: notches, horn request, arrow-only coupling, 11 to 15 cars')
