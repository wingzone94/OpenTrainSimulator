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

def prelaunch_stub(line):
    """A cold macOS launch may still be in the kernel's pre-exec check."""
    try:
        rss, command = line.strip().split(None, 1)
        return (0 < int(rss) <= 16 and
                command.endswith('.app/Contents/MacOS/OpenTrainSimulator-Mac-Shipping'))
    except (TypeError,ValueError):
        return False

def prelaunch(pid):
    if sys.platform!='darwin':return False
    try:
        line=subprocess.check_output(['/bin/ps','-p',str(pid),'-o','rss=,comm='],
                                     text=True,timeout=.4,stderr=subprocess.DEVNULL)
        return prelaunch_stub(line)
    except (OSError,subprocess.SubprocessError):
        return False

def watch(folder,args,clock=time.monotonic,stall=1.9,reset_reader=resets,exit_timeout=8.0):
    seen=reset_reader()
    marker=folder/'drive_frame.json'
    before=updated=clock()
    changed=before
    latest=None
    reason=None
    # A command-only selection run never submits a game frame. Never treat
    # its output file as a frame, a successful exit, or a reason to retry.
    data_only='-nullrhi' in args and '-OTDriveTest=weathermenu' in args
    manual='-OTGuardPlay' in args
    # Only the non-rendering selection probe can account separately for
    # macOS holding a new executable at 16 KiB before the game can start.
    # Count only observed consecutive pre-launch samples, at most 20 s.
    # Never pause the host watchdog, frame, GPU-reset or shutdown checks.
    checking=data_only and sys.platform=='darwin'
    observed=None
    prelaunch_s=0.
    inspect_at=before+.6
    shutdown_at=None
    process=subprocess.Popen(args)
    try:
        while process.poll() is None:
            now=clock()
            frame=last_frame(marker)
            # FinishTestAndExit marks the *current* tick after the render
            # flush. Accept just that one transition without requiring a
            # new frame. Other same-tick writes cannot postpone a stall.
            ended=bool(frame and latest and frame['frame']==latest['frame'] and
                       frame.get('finishing')==1 and not latest.get('finishing'))
            if frame and (not latest or frame['frame']>latest['frame'] or ended):
                latest=frame
                updated=now
                if manual:
                    with (folder/'play_frames.jsonl').open('a',encoding='utf-8') as stream:
                        print(json.dumps(dict(frame,elapsed_s=round(now-before,3))),file=stream)
            if shutdown_at is None and ((latest and latest.get('finishing')) or
                    (data_only and ((folder/'weathermenu_report.json').is_file() or
                                    (folder/'weathermenu_failed_report.json').is_file()))):
                shutdown_at=now
            if checking and now>=inspect_at:
                if latest or shutdown_at is not None or not prelaunch(process.pid):
                    checking=False
                else:
                    if observed is not None:
                        prelaunch_s=min(20.,prelaunch_s+min(1.,now-observed))
                    observed=now
                    inspect_at=now+1.
                    checking=prelaunch_s<20.
            if not latest and now-before-prelaunch_s>45:
                reason='Headless selection did not exit in 45 s' if data_only else 'Startup emitted no game frame'
            if shutdown_at is not None and now-shutdown_at>exit_timeout:
                reason='Shutdown did not finish within %.2f s'%exit_timeout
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
        if prelaunch_s>0:
            (folder/'prelaunch.json').write_text(json.dumps(
                dict(observed_stub_s=round(prelaunch_s,3),elapsed_s=round(clock()-before,3))))
        if reason or process.returncode:
            failure={'stop':reason or 'Game process exited unsuccessfully','child':process.returncode,
                     'last_observed':last,'elapsed_s':round(clock()-before,3)}
            (folder/'drive_stop.json').write_text(json.dumps(failure,indent=2))
            print(json.dumps(failure),flush=True)
    if reason:return 83
    return process.returncode if process.returncode>=0 else 128-process.returncode

if __name__=='__main__':
    sys.exit(watch(Path(sys.argv[1]),sys.argv[2:]))
