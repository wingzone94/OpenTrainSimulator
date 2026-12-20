"""Recheck the E217 rain departure that previously failed after a minute on the menu.

Use the isolated interactive mode, leave the title or board up for at
least 70 s after preparation, select the Chiba E217 and rain, then depart,
enable automatic driving, pause, open and close F1, resume, and quit.
"""
import json
from pathlib import Path
import sys


def verify(folder):
    root = Path(folder)

    def read(name):
        return json.loads((root / name).read_text(encoding='utf-8-sig'))

    def require(ok, detail):
        if not ok:
            raise ValueError('interactive: ' + detail)

    args = read('command.json')
    require('-OTGuardPlay' in args and not any(x.startswith('-OTDriveTest=') for x in args)
            and '-UserDir=' + str(root / 'Isolated') in args, 'ordinary controls and isolated profile')
    require(read('exit.json')['code'] == 0 and not any(root.glob('*stop.json')), 'exit')
    last = read('last_frame.json')
    require(last['ready'] and last['finishing'] and last['watch'], 'EndPlay')
    frames = [json.loads(line) for line in (root/'play_frames.jsonl').read_text().splitlines()]
    require(frames and all(f['watch'] and f['thermal'] <= 1 for f in frames), 'liveness')
    prepared = [f for f in frames if f['ready'] and f['home']]
    require(prepared and any(f['list'] for f in prepared), 'departure board')
    waiting = prepared[-1]['elapsed_s'] - prepared[0]['elapsed_s']
    require(waiting >= 65, 'departure must follow the first periodic collection')
    drive = [f for f in frames if f['ready'] and not f['home']]
    require(drive and all(f['slot'] == 11 and f['sky'] == 2 for f in drive), 'E217 rain')
    require(any(f['automatic'] and f['m'] > 0 for f in drive), 'movement')
    table = [f for f in drive if f['timetable'] >= 0 and f['paused']]
    require(table and all(f['tick'] == table[0]['tick'] and f['m'] == table[0]['m']
                          for f in table), 'frozen timetable')
    require(any(not f['paused'] and f['m'] > table[-1]['m'] and f['tick'] > table[-1]['tick']
                and f['elapsed_s'] > table[-1]['elapsed_s'] for f in drive), 'resume')
    result = dict(menuSeconds=round(waiting, 2), menuClicks=last['menuClicks'],
                  slot=11, weather='rain', pausedAt=table[0]['m'],
                  distance=round(max(f['m'] for f in drive), 2))
    print('PASS interactive', result)
    return result


if __name__ == '__main__':
    verify(sys.argv[1])
