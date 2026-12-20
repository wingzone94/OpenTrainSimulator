"""Monitored UE 4.27.2 Mac driver. Requires a new, isolated save/capture directory."""
from pathlib import Path
import argparse,json,os,time,sys
from mac_guard import guarded
root=Path(__file__).resolve().parents[2]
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
    p.add_argument('--audible',action='store_true',help='explicit opt-in to audible manual audio checks')
    p.add_argument('--utility',action='store_true',
                   help='Reduce game scheduling priority for functional probes only. Never use for timing.')
    p.add_argument('--arg',action='append',default=[])
    opt=p.parse_args()
    src=opt.archive.resolve()
    if src.is_dir():
        choices=[v for v in src.rglob('*.app/Contents/MacOS/OpenTrainSimulator*') if v.is_file() and '.dylib' not in v.name]
        if len(choices)!=1:raise RuntimeError('Expected a single app executable, found '+str(choices))
        src=choices[0]
    if not src.is_file():raise RuntimeError(str(src)+' missing')
    dest=opt.out.resolve()
    dest.mkdir(parents=True,exist_ok=False)
    if opt.previous_startup:
        if opt.mode!='startup':p.error('--previous-startup requires startup mode')
        import shutil
        (dest/'Performance').mkdir()
        shutil.copyfile(opt.previous_startup/'Performance/Startup.csv',dest/'Performance/Startup.csv')
    env=dict(os.environ,DEVELOPER_DIR='/Applications/Xcode.app/Contents/Developer')
    args=[str(src)]
    if 'UE4Editor' in src.name:args.extend([str(root/'OpenTrainSimulator.uproject'),'-game'])
    args.extend(['-metal','-windowed','-ResX='+str(opt.width),'-ResY='+str(opt.height),
            '-NoSplash','-unattended','-NoPause','-NoCrashDialog','-stdout','-FullStdOutLogOutput',
            '-OTDriveTest='+opt.mode,'-OTDriveOut='+str(dest),'-ABSLog='+str(dest/'engine.log')])
    # Do not change the user's system volume. Repeated automated launches are silent.
    if not opt.audible:args.append('-nosound')
    if opt.bve:args+=['-OTBveTestDir='+str(opt.bve.resolve())]
    args+=opt.arg
    (dest/'command.json').write_text(json.dumps(args))
    # No new session for the child. CPU, GPU worker and memory supervision
    # by mac_guard therefore continue to cover the whole application.
    if opt.utility:
        if opt.mode not in ('chiba','regional','maptest','handles','controls','traffic','gates','landmarks',
                            'tokyo','weather12','runall','sequence','startup','touchbar','rate'):
            p.error('--utility is not a performance measurement mode')
        args=['/usr/bin/nice','-n','10','/usr/sbin/taskpolicy','-c','utility',*args]
        (dest/'scheduling.json').write_text(json.dumps(dict(nice=10,policy='utility',scored=False)))
    watched=[sys.executable,str(root/'Tests/Probe/drive_watch.py'),str(dest),*args]
    code=guarded(watched,env,dest,opt.timeout,drive=True)
    reports=sorted(dest.glob('*report.json'))
    for file in reports:
        t=json.loads(file.read_text(encoding='utf-8-sig'))
        print(file.name,{k:v for k,v in t.items() if not isinstance(v,(list,dict)) and len(str(v))<50})
    print('exit',code,'images',len(list(dest.glob('*.png'))))
    return code if code else 0 if reports else 2
if __name__=='__main__':sys.exit(main())
