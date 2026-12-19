"""Verify only the accelerated Tokyo service check, never score it as a benchmark."""
from pathlib import Path
import argparse
import json
import math
import struct


def verify(folder):
    read = lambda name: json.loads((folder/name).read_text(encoding='utf-8-sig'))
    status = read('exit.json')
    if status['code'] or 'stop' in status:
        raise ValueError('unclean or guarded exit')
    health = [json.loads(line) for line in (folder/'health.jsonl').read_text().splitlines()]
    if not any(row['pgid']>0 for row in health) or any(
            row['cpu_speed_limit']!=100 or row['pressure']!=1 or row['thermal'] not in (0,1)
            for row in health):
        raise ValueError('host check missing or unhealthy')
    report = read('tokyo_report.json')
    if report['build_config']!='Shipping' or report['rhi']!='Metal':
        raise ValueError('expected Metal Shipping')
    if not math.isfinite(report['final_path_m']):
        raise ValueError('missing terminal position')
    if (report['test_mode'] != 'tokyo' or report['final_service'] != 'svc_zushi_tokyo_e235' or
            report['final_phase'] != 4 or report['final_car_count'] != 15 or
            report['final_call_index'] != 13 or abs(report['final_path_m']-26500) > .5):
        raise ValueError('expected the 15-car train at the Tokyo terminus')
    assets, = [e for e in report['events'] if e['event'] == 'assetCheck']
    if assets['wavesMissing'] or assets['meshesMissing']:
        raise ValueError('missing train, sound or scenery')
    samples = [e for e in report['events'] if e['event'] == 'tokyo']
    expected = dict(zushi={},keikyu={'fast':18},tsurumi={'cross':17},shinkawasaki={'local':16},
                    e233={'local':16},n700a={'fast':15,'local':16},n700s={'cross':14},parallel={'local':16},
                    nishioi={},tokyo={})
    if [e['scene'] for e in samples]!=list(expected):
        raise ValueError('unexpected encounter order')
    if any(not a['m']<b['m'] for a,b in zip(samples,samples[1:])):
        raise ValueError('encounters are not moving towards Tokyo')
    for item in samples:
        if item['missing'] or item['page']!=10 or any(item[k]!=v for k,v in expected[item['scene']].items()):
            raise ValueError('traffic or display '+str(item))
    for name in ['selection',*expected]:
        with (folder/(name+'.png')).open('rb') as image:
            header=image.read(24)
        if (not header.startswith(b'\x89PNG\r\n\x1a\n') or
                struct.unpack('>II',header[16:])!=(report['drawable_width'],report['drawable_height'])):
            raise ValueError('invalid capture '+name)
    print('PASS: Tokyo arrival, 15 cars, 14 stations, 5 traffic families, 11 images')


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    verify(parser.parse_args().folder)
