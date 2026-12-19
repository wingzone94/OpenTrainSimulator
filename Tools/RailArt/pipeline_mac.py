"""Host-guarded Blender and UE4 import steps. No source art in cooked packages."""
import argparse,os,sys,json,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'Tests/Probe'))
from mac_guard import guarded

def main():
    p=argparse.ArgumentParser()
    p.add_argument('step',choices=['maps','build','import','audio','bake','flora'])
    p.add_argument('out',type=Path)
    p.add_argument('--parts',nargs='+')
    p.add_argument('--leaf',action='store_true')
    p.add_argument('--surfaces',action='store_true')
    p.add_argument('--sounds',action='store_true')
    p.add_argument('--filter')
    p.add_argument('--engine',type=Path,default=Path('/Users/Shared/Epic Games/UE_4.27'))
    p.add_argument('--blender',type=Path,default=Path('/Applications/Blender.app'))
    args=p.parse_args()
    directory=args.out.resolve()
    os.chdir(root)
    env=dict(os.environ,DEVELOPER_DIR='/Applications/Xcode.app/Contents/Developer',
             OMP_NUM_THREADS='1',OPENBLAS_NUM_THREADS='1',VECLIB_MAXIMUM_THREADS='1')
    if args.step=='build' and args.filter:env['OT_EXPORT_ONLY']=args.filter
    if args.step in ('maps','audio','flora'):
        cmd=[str(args.blender/'Contents/Resources/4.5/python/bin/python3.11'),
             'Tools/RailArt/'+{'maps':'surfaces','audio':'synth','flora':'flora'}[args.step]+'.py']
    elif args.step=='build':
        cmd=[str(args.blender/'Contents/MacOS/Blender'),'-b','-t','1','--factory-startup',
             '--python-exit-code','1','--python','Tools/RailArt/make.py','--',*(args.parts or ['base'])]
    else:
        engine=args.engine/'Engine'
        ver=json.loads((engine/'Build/Build.version').read_text())
        if tuple(ver[x+'Version'] for x in ['Major','Minor','Patch'])!=(4,27,2):
            raise SystemExit('UE 4.27.2 required')
        cmd=[str(engine/'Binaries/Mac/UE4Editor-Cmd'),str(root/'OpenTrainSimulator.uproject'),
             '-run=OTGenerateAssets','-OTArt' if args.step=='import' else '-OTBake',
             '-unattended','-nop4','-nosound','-stdout','-FullStdOutLogOutput',
             '-ABSLog='+str(directory/'editor.log')]
        if args.sounds:cmd+=['-OTAudio']
        if args.leaf:cmd+=['-OTLeaf']
        if args.surfaces:cmd+=['-OTSurfaces']
        if args.filter:cmd+=['-OTFilter='+args.filter]
    directory.mkdir(parents=True,exist_ok=False)
    (directory/'command.json').write_text(json.dumps(cmd))
    code=guarded(cmd,env,directory,1800)
    print((directory/'console.log').read_text(errors='replace')[-1200:])
    return code
if __name__=='__main__':sys.exit(main())

