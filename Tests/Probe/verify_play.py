"""Post-exit assertions for the packaged, scripted Mac UI journey.

Liveness and functionality only. A throttled run cannot certify performance.
"""
import csv
import json
from pathlib import Path
import struct
import sys


def verify(directory):
    root = Path(directory)

    def read(name):
        return json.loads((root / name).read_text(encoding='utf-8-sig'))

    def require(ok, what):
        if not ok:
            raise ValueError('playcheck: ' + what)

    exit_info = read('exit.json')
    require(exit_info.get('code') == 0 and not exit_info.get('stop'), 'unclean exit')
    require(not (root/'drive_stop.json').exists(), 'watchdog stop')
    require([p.name for p in root.glob('*report.json')] == ['playcheck_report.json'], 'report')
    flags = read('command.json')
    require('-metal' in flags and '-nullrhi' not in flags, 'production GPU path')
    options = dict(item[1:].split('=', 1) for item in flags if item.startswith('-') and '=' in item)
    slot = int(options.get('OTRoute', 52))
    sky = int(options.get('OTWeather', 3))
    distance = int(options.get('OTLastM', 530))
    report = read('playcheck_report.json')
    require(report['build_config'] == 'Shipping' and report['rhi'] == 'Metal' and
            report['test_mode'] == 'playcheck', 'build or renderer')
    events = report['events']

    def event(kind):
        items = [e for e in events if e['event'] == kind]
        require(len(items) == 1, kind)
        return items[0]

    limits = event('metalSubmission')
    if '-OTMenuGC' in flags:
        gc = event('menuGC')
        require(gc['controlCollected'] == 1 and gc['materialsRetained'] == 44,
                'unused control must be collected and all weather / board materials retained')
    require(not limits['nullrhi'], 'renderer disabled')
    if 'Intel' in report['gpu'] and 'Iris' in report['gpu']:
        require(limits['iris'] and limits['threadLag'] == 0 and
                0 < limits['drawBatch'] <= 128 and 0 < limits['outstandingBytes'] <= 32*1024**2,
                'Iris Metal submission limits')
        require(not event('aaSettings')['shadows'], 'unexpected CSM')
    require(event('assetCheck')['meshesMissing'] == event('assetCheck')['wavesMissing'] ==
            event('announcements')['missing'] == 0, 'missing assets')
    require(report['presented_frames'] > 0 and report['present_hw_timestamps'] > 0, 'no drawable presented')
    nav=event('navigator')
    require(nav['visible'] and nav['configured']==0, 'default navigation style')
    if slot in (41,52):
        require(nav['raster'] and nav['drawn']==0, 'street map not shown')
    with (root/'presents.csv').open(encoding='utf-8-sig') as stream:
        presented=list(csv.DictReader(stream))
    require(len(presented)==report['presented_frames'] and
            any(float(r['path_m'])>0 and int(r['hw_ts'])==1 for r in presented), 'moving presentations')
    width, height = int(options['ResX']), int(options['ResY'])
    require((report['drawable_width'], report['drawable_height']) == (width, height), 'window size')
    # This journey follows the production boot path, which writes to the
    # isolated ProjectSavedDir. Only the separate startup test redirects it.
    require(Path(options['UserDir']).resolve() == (root/'Isolated').resolve(), 'isolated user directory')
    with (root/'Isolated/Saved/Performance/Startup.csv').open(encoding='utf-8-sig') as stream:
        prep = list(csv.DictReader(stream))[-1]
    require(prep['partial'] == '0' and prep['completed_draws'] == '4', 'boot')
    path = [e for e in events if e['event'] == 'play']
    names = ['01_title','02_list','03_selection','04_cab','05_running','pause_request','06_paused',
             '07_timetable','08_resumed','09_exit']
    manual = '-OTManualFrame' in flags
    if manual:
        names[5:5] = ['power','brake']
        shots = [e for e in events if e['event'] == 'manual_cab']
        require(len(shots) == 2 and [s['notch'] for s in shots] == [2, -2] and
                all(s['metres'] > 0 and s['kmh'] > 0 and s['wheel'] == 1 and s['auto'] == 0
                    and not s['paused'] and s['map'] == 0 for s in shots)
                and shots[0]['metres'] < shots[1]['metres'], 'manual wheel run')
    # The list of the game (TrainWeather.h) and the saved number of each one.
    keys = ['clear', 'cloudy', 'fog', 'gale', 'thunderstorm', 'rain', 'downpour', 'typhoon', 'snow', 'blizzard']
    order = [0, 1, 5, 9, 3, 2, 6, 7, 4, 8]
    start = order.index(sky)
    indices = [(start+i) % len(order) for i in range(len(order)+1)]
    require([s['state'] for s in path] == names[:4] + [keys[k] for k in indices] + names[4:],
            'screen sequence')
    require([s['sky'] for s in path[4:5+len(order)]] == [order[k] for k in indices], 'weather transitions')
    require(all(s['slot'] == slot for s in path[3:]) and path[3]['sky'] == sky, 'selected service and sky')
    after = 5+len(order)
    running = path[after]
    if manual:
        require([p['state'] for p in path[after+1:after+3]] == ['power','brake']
                and all(p['stage'] == 14 and not p['paused'] and p['m'] == s['metres']
                        for p,s in zip(path[after+1:after+3],shots)), 'manual screenshots')
    request, paused, table, resumed, quit_row = path[-5:]
    require(not running['paused'] and not request['paused'] and running['frame'] < request['frame']
            and running['m'] <= request['m'] and paused['paused'] and table['tab'] >= 0 and table['paused']
            and request['m'] == paused['m'] == table['m']
            and request['tick'] == paused['tick'] == table['tick'], 'pause')
    require(not resumed['paused'] and resumed['tick'] > paused['tick'] and
            resumed['m'] >= distance and resumed['m'] > paused['m'] and quit_row['paused'] and
            quit_row['stage'] == 13 and quit_row['presented'] > running['presented'], 'resume or quit')
    require(read('last_frame.json')['finishing'] == 1, 'missing final marker')
    if '-OTPlayPhotos' in flags:
        for name in ('01_title','02_list','03_selection','05_running','06_paused','07_timetable','09_exit',*keys,*(['power','brake'] if manual else [])):
            with (root/(name+'.png')).open('rb') as picture:
                header = picture.read(24)
            require(header[:8] == b'\x89PNG\r\n\x1a\n' and
                    struct.unpack('>II', header[16:24]) == (width, height), name)
    print('PASS playcheck', report['final_service'], resumed['m'], 'm', width, height,
          'ten skies / pause / timetable / resume / exit', exit_info['code'],
          'manual P2 / B2 stills, not scored' if manual else 'real time')


if __name__ == '__main__':
    verify(sys.argv[1])
