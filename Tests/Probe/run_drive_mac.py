"""Monitored UE 4.27.2 Mac driver. Requires a new, isolated save/capture directory."""
from pathlib import Path
import argparse,json,os,re,sys
from mac_guard import guarded
root=Path(__file__).resolve().parents[2]
HEADLESS_MODES=('weathermenu','soundmix')

def headless_flags(mode,extra):
    """These two data probes must never allocate a Metal back buffer."""
    if mode not in HEADLESS_MODES:
        raise ValueError('Not a headless probe')
    allowed=set()
    if mode=='soundmix':
        allowed={'OTRoute','OTVoice','OTLinkPair','OTListenGroup','OTRadioKind'}
    for option in extra:
        match=re.fullmatch(r'-(OTRoute|OTVoice|OTLinkPair|OTListenGroup|OTRadioKind)=([0-9]{1,3})',option)
        if not match or match[1] not in allowed:
            raise ValueError('Unexpected or repeated argument for '+mode)
        if match[1]=='OTLinkPair' and not 0<=int(match[2])<11:
            raise ValueError('Unknown coupling combination')
        if match[1]=='OTListenGroup' and not 0<=int(match[2])<5:
            raise ValueError('Unknown sound preview group')
        allowed.remove(match[1])
    if mode=='soundmix' and not allowed.intersection({'OTListenGroup','OTLinkPair'}):
        raise ValueError('Choose either a fleet preview or a coupling exercise')
    audio='-DeterministicAudio' if mode=='soundmix' else '-NoSound'
    return ['-nullrhi',audio,'-NoLoadingScreen','-NoSplash','-NoScreenMessages',
            '-NoStartupMovies','-NoMoviePlayer','-unattended','-NoPause',
            '-NoCrashDialog','-stdout','-FullStdOutLogOutput']

def verified_headless_result(dest,mode):
    # A report can be written before an exception during shutdown. Only
    # evaluate it after the independent watcher has observed the process exit.
    try:
        result_path=dest/(mode+'_report.json')
        if sorted(dest.glob('*report.json'))!=[result_path]:return False
        cleanup=json.loads((dest/'headless_release.json').read_text(encoding='utf-8-sig'))
        if (not isinstance(cleanup,dict) or cleanup.get('nullrhi')!=1 or
                type(cleanup.get('released')) is not int or cleanup['released']<=0 or
                cleanup.get('remaining')!=0):
            return False
        row=json.loads(result_path.read_text(encoding='utf-8-sig'))
        if not isinstance(row,dict):return False
        if mode=='weathermenu':
            return (row.get('nullrhi')==1 and row.get('render')==0 and
                    row.get('pass')==1 and row.get('checked',0)>0 and
                    len(row['selections'])==row['checked'] and
                    sum(int(x['started']) for x in row['selections'])==row['sessions']>0)
        mixes=[event for event in row['events'] if event['event']=='soundmix']
        return (row['test_mode']=='soundmix' and row['presented_frames']==0 and
                len(mixes)==1 and mixes[0]['valid']==1 and mixes[0]['nullrhi']==1 and
                mixes[0]['render']==0 and (dest/'master.f32').stat().st_size==
                4*mixes[0]['samples']>0)
    except (OSError,KeyError,TypeError,ValueError):
        return False

def main():
    p=argparse.ArgumentParser()
    p.add_argument('archive',type=Path)
    p.add_argument('mode')
    p.add_argument('out',type=Path)
    p.add_argument('--timeout',type=int,default=360)
    p.add_argument('--width',type=int,default=1280)
    p.add_argument('--height',type=int,default=720)
    p.add_argument('--bve',type=Path)
    p.add_argument('--previous-startup',type=Path,help='copy the previous isolated Startup.csv into a restart test')
    p.add_argument('--previous-wheel',type=Path,help='resume wheel controls from a completed isolated wheel run')
    p.add_argument('--audible',action='store_true',help='explicit opt-in to audible manual audio checks')
    p.add_argument('--utility',action='store_true',
                   help='Reduce game scheduling priority for functional probes only. Never use for timing.')
    p.add_argument('--arg',action='append',default=[])
    p.add_argument('--rc5-identity', type=Path, help='Verify the previously hashed RC5 app before launch')
    opt=p.parse_args()
    src=opt.archive.resolve()
    if src.is_dir():
        pattern='Contents/MacOS/OpenTrainSimulator*' if src.suffix=='.app' else '*.app/Contents/MacOS/OpenTrainSimulator*'
        choices=[v for v in src.rglob(pattern) if v.is_file() and '.dylib' not in v.name]
        if len(choices)!=1:raise RuntimeError('Expected a single app executable, found '+str(choices))
        src=choices[0]
    if not src.is_file():raise RuntimeError(str(src)+' missing')
    dest=opt.out.resolve()
    if opt.previous_wheel:
        if opt.mode!='wheel' or opt.arg:
            p.error('--previous-wheel requires wheel mode and no extra arguments')
        old=opt.previous_wheel.resolve()
        source=old/'OTGraphicsSettings.txt'
        if (not (old/'wheel_report.json').is_file() or (old/'drive_stop.json').exists() or
                not (old/'exit.json').is_file() or json.loads((old/'exit.json').read_text())['code']!=0 or
                source.is_symlink() or not source.is_file() or not 0<source.stat().st_size<=16384):
            p.error('missing or incomplete wheel settings from previous run')
    if opt.rc5_identity:
        from rc5_identity import verify
        identity=verify(src,opt.rc5_identity)
    dest.mkdir(parents=True,exist_ok=False)
    if opt.rc5_identity:
        (dest/'rc5-build.json').write_text(json.dumps(identity,sort_keys=True))
    if opt.previous_wheel:
        (dest/'OTGraphicsSettings.txt').write_bytes(source.read_bytes())
        opt.arg.append('-OTWheelRestart')
    if opt.previous_startup:
        if opt.mode!='startup':p.error('--previous-startup requires startup mode')
        import shutil
        (dest/'Performance').mkdir()
        shutil.copyfile(opt.previous_startup/'Performance/Startup.csv',dest/'Performance/Startup.csv')
    env=dict(os.environ,DEVELOPER_DIR='/Applications/Xcode.app/Contents/Developer')
    args=[str(src)]
    if 'UE4Editor' in src.name:args.extend([str(root/'OpenTrainSimulator.uproject'),'-game'])
    if opt.mode=='interactive':
        if opt.arg or opt.bve or opt.utility or 'UE4Editor' in src.name:
            p.error('interactive requires a packaged Mac game and an isolated profile')
        # Keep the real menu, keyboard and mouse input, foreground handling
        # and player graphics defaults. No scripted drive test is selected.
        args.extend(['-OTGuardPlay','-OTDriveOut='+str(dest),'-UserDir='+str(dest/'Isolated'),
                     '-ABSLog='+str(dest/'engine.log')])
    elif opt.mode in HEADLESS_MODES:
        if opt.audible or opt.bve or 'UE4Editor' in src.name:
            p.error(opt.mode+' requires the packaged, isolated headless runner')
        try:args.extend(headless_flags(opt.mode,opt.arg))
        except ValueError as error:p.error(str(error))
        args.extend(['-OTDriveTest='+opt.mode,'-OTDriveOut='+str(dest),'-ABSLog='+str(dest/'engine.log'),
                     '-UserDir='+str(dest/'Isolated')])
    else:
        args.extend(['-metal','-windowed','-ResX='+str(opt.width),'-ResY='+str(opt.height),
            '-NoSplash','-unattended','-NoPause','-NoCrashDialog','-stdout','-FullStdOutLogOutput',
            '-OTDriveTest='+opt.mode,'-OTDriveOut='+str(dest),'-ABSLog='+str(dest/'engine.log')])
        if not any(arg.lower().startswith('-userdir=') for arg in opt.arg):
            args.append('-UserDir='+str(dest/'Isolated'))
    # Do not change the user's system volume. Repeated automated launches are silent.
    if not opt.audible and opt.mode not in HEADLESS_MODES:args.append('-nosound')
    if opt.bve:args+=['-OTBveTestDir='+str(opt.bve.resolve())]
    args+=opt.arg
    (dest/'command.json').write_text(json.dumps(args))
    # No new session for the child. CPU, GPU worker and memory supervision
    # by mac_guard therefore continue to cover the whole application.
    if opt.mode in HEADLESS_MODES:
        # Keep the lowest CPU priority. Use utility QoS for reads of the
        # packaged data. Background I/O starved startup before BeginPlay.
        # The external frame, resource and OS response guards are unchanged.
        args=['/usr/bin/nice','-n','19','/usr/sbin/taskpolicy','-c','utility',*args]
        (dest/'scheduling.json').write_text(json.dumps(dict(nice=19,policy='utility',scored=False)))
    elif opt.utility:
        if opt.mode not in ('chiba','regional','maptest','handles','controls','traffic','gates','landmarks',
                            'tokyo','weather12','weather20','runall','sequence','startup','touchbar','rate','navlook','extension','playcheck','unolink','wheel','chooser'):
            p.error('--utility is not a performance measurement mode')
        args=['/usr/bin/nice','-n','10','/usr/sbin/taskpolicy','-c','utility',*args]
        (dest/'scheduling.json').write_text(json.dumps(dict(nice=10,policy='utility',scored=False)))
    watched=[sys.executable,str(root/'Tests/Probe/drive_watch.py'),str(dest),*args]
    code=guarded(watched,env,dest,opt.timeout,drive=True)
    if opt.mode=='interactive':
        if code:return code
        last=json.loads((dest/'last_frame.json').read_text())
        if (dest/'drive_stop.json').exists() or not (last.get('watch') and last.get('ready') and last.get('finishing')):
            print('Interactive session did not complete startup or EndPlay')
            return 2
        print('Interactive session closed normally',last)
        return 0
    if opt.mode in HEADLESS_MODES:
        if code:return code
        if (dest/'drive_stop.json').exists() or not verified_headless_result(dest,opt.mode):
            print('Invalid or incomplete headless report:',opt.mode)
            return 2
    if opt.mode=='playcheck':
        if code:return code
        from verify_play import verify
        verify(dest)
    reports=sorted(dest.glob('*report.json'))
    for file in reports:
        t=json.loads(file.read_text(encoding='utf-8-sig'))
        print(file.name,{k:v for k,v in t.items() if not isinstance(v,(list,dict)) and len(str(v))<50})
    print('exit',code,'images',len(list(dest.glob('*.png'))))
    return code if code else 0 if reports else 2
if __name__=='__main__':sys.exit(main())
