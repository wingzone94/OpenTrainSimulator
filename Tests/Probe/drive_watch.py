"""Additional live frame check inside the same guarded process group on Mac.

The original mac_guard supervises the whole group. This child never re-launches
the game. It can stop earlier on a frame stall, a thermal event, or a new
system GPU reset report. It only terminates the test process it created.
"""
import json, sys, subprocess, time
from pathlib import Path

def resets():
    try:
        return {p.name for p in Path('/Library/Logs/DiagnosticReports').glob('*.gpuRestart')}
    except OSError:
        return set()

def last_frame(path):
    try:
        v=json.loads(path.read_text(encoding='utf-8-sig'))
        if int(v['frame'])>0:return v
    except (OSError,KeyError,TypeError,ValueError):
        pass
    return None

def watch(folder,args,clock=time.monotonic,stall=1.9,reset_reader=resets):
    seen=reset_reader()
    marker=folder/'drive_frame.json'
    before=updated=clock()
    changed=before
    latest=None
    reason=None
    process=subprocess.Popen(args)
    try:
        while process.poll() is None:
            now=clock()
            frame=last_frame(marker)
            if frame and (not latest or frame['frame']>latest['frame']):
                latest=frame
                updated=now
            if not latest and now-before>45:
                reason='Startup emitted no game frame'
            if latest and not latest.get('finishing') and now-updated>stall:
                reason='No new game frame for %.2f s'%(now-updated)
            if latest and latest.get('thermal',-1)>1:
                reason='Thermal state at game tick'
            if now-changed>=.5:
                changed=now
                if reset_reader()-seen:reason='GPU reset reported'
            if reason:
                break
            time.sleep(.1)
        if reset_reader()-seen:reason='GPU reset reported'
    finally:
        if process.poll() is None:
            process.terminate()
            try:process.wait(1.5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait(4)
        last=last_frame(marker) or latest
        if last:
            (folder/'last_frame.json').write_text(json.dumps(last,indent=2))
        if reason or process.returncode:
            failure={'stop':reason or 'Game process exited unsuccessfully','child':process.returncode,
                     'last_observed':last,'elapsed_s':round(clock()-before,3)}
            (folder/'drive_stop.json').write_text(json.dumps(failure,indent=2))
            print(json.dumps(failure),flush=True)
    if reason:return 83
    return process.returncode if process.returncode>=0 else 128-process.returncode

if __name__=='__main__':
    sys.exit(watch(Path(sys.argv[1]),sys.argv[2:]))
