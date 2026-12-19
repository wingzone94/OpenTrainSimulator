"""Prove that the driver survived an isolated, scripted menu test unchanged."""
from pathlib import Path
import json, csv, sys
def load(p):
    return json.loads(p.read_text(encoding='utf-8-sig'))
def verify(folder,expect_bad_stamps=False):
    assert load(folder/'exit.json')['code']==0
    assert not (folder/'drive_stop.json').exists()
    report=load(folder/'menu_bench_report.json')
    assert report['graphics_save_restore_ok'] and report['final_service']=='svc_chiba_e217'
    assert report['build_config']=='Shipping' and report['test_mode']=='menubench'
    settings=next(a for a in report['events'] if a.get('event')=='presentationSettings')
    assert settings['ceiling']==9 and settings['scale']==100 and settings['vsync']==0
    event=next(a for a in report['events'] if a.get('event')=='bench_return')
    assert event['identical'] and not event['protected'] and not event['score_available']
    assert not list(folder.rglob('OTGraphicsSettings.txt')) and not list(folder.rglob('results.csv'))
    assert all((folder/name).exists() for name in ['01_settings.png','02_offer.png','04_returned.png'])
    logs=list(folder.rglob('measurement.csv'))
    if event['case']<0:
        assert not expect_bad_stamps
        assert not logs and not event['reason'] and (folder/'03_course.png').exists()
        print('PASS cancellation via real settings, original viewport, tape and settings preserved')
        return
    assert len(logs)==1
    rows=list(csv.DictReader(logs[0].open(encoding='utf-8-sig')))
    assert len(rows)==1
    result=rows[0]
    for key in ['prepared','uncapped','assets_ready']:
        assert result[key]=='1',key
    for key in ['photo','guard_stop','resized','interrupted','hidden','inactive','callback']:
        assert result[key]=='0',key
    if expect_bad_stamps:
        invalid=[row for row in csv.DictReader((logs[0].parent/'callbacks.csv').open(encoding='utf-8-sig'))
                 if row['disposition'] in ('2','3','4')]
        assert len(invalid)==int(result['dropped'])>0
        assert event['reason'] and result['valid']=='0'
        print('EXPECTED INVALID — actual presentation stream rejected',len(invalid),'bad stamps')
    else:
        assert result['dropped']=='0'
    assert int(result['hardware'])>0
    assert abs(float(result['start_m'])-18460)<.05
    if event['reason']:
        assert event['reason'].startswith('短時間') and result['complete']=='0' and result['valid']=='0'
    else:
        assert result['complete']=='1' and result['valid']=='1' and abs(float(result['end_m'])-20050)<.5
    print('PASS return after isolated measurement, correct start and no score or writeback',event['case'])
if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--expect-bad-stamps',action='store_true',help='assert invalid evidence and restoration together')
    p.add_argument('paths',type=Path,nargs='+')
    a=p.parse_args()
    for name in a.paths: verify(name,a.expect_bad_stamps)
