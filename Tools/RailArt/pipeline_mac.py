"""Host-guarded Blender and UE4 import steps. No source art in cooked packages."""
import argparse,os,sys,json,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'Tests/Probe'))
from mac_guard import guarded

def main():
    p=argparse.ArgumentParser()
    p.add_argument('step',choices=['maps','build','import','audio','bake','flora','signs','panels'])
    p.add_argument('out',type=Path)
    p.add_argument('--parts',nargs='+')
    p.add_argument('--leaf',action='store_true')
    p.add_argument('--numbers',action='store_true')
    p.add_argument('--boards',action='store_true')
    p.add_argument('--surfaces',action='store_true')
    p.add_argument('--sounds',action='store_true')
    p.add_argument('--coat',action='store_true')
    p.add_argument('--filter')
    p.add_argument('--letters',type=Path)
    p.add_argument('--font',type=Path)
    p.add_argument('--engine',type=Path,default=Path('/Users/Shared/Epic Games/UE_4.27'))
    p.add_argument('--blender',type=Path,default=Path('/Applications/Blender.app'))
    args=p.parse_args()
    directory=args.out.resolve()
    if args.step in ('signs','maps','panels'):
        if not args.letters or not args.font or not args.letters.is_file() or not args.font.is_file():
            p.error('maps, signs and panels require --letters SIGN_LETTERS_EXE --font BIZ_UDGOTHIC_BOLD_TTF')
        inputs=[str(args.letters.resolve()),str(args.font.resolve())]
    os.chdir(root)
    env=dict(os.environ,DEVELOPER_DIR='/Applications/Xcode.app/Contents/Developer',
             OMP_NUM_THREADS='1',OPENBLAS_NUM_THREADS='1',VECLIB_MAXIMUM_THREADS='1')
    if args.step=='build' and args.filter:env['OT_EXPORT_ONLY']=args.filter
    if args.step in ('maps','audio','flora','signs','panels'):
        cmd=[str(args.blender/'Contents/Resources/4.5/python/bin/python3.11'),
             'Tools/RailArt/'+{'maps':'surfaces','audio':'synth','flora':'flora','signs':'headboards','panels':'platform_panels'}[args.step]+'.py']
        if args.step in ('signs','maps','panels'):cmd+=inputs
        if args.step=='panels':cmd+=[str(directory/'proof')]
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
        if args.numbers:cmd+=['-OTNumbers']
        if args.boards:cmd+=['-OTBoards']
        if args.coat:cmd+=['-OTCoat']
        if args.surfaces:cmd+=['-OTSurfaces']
        if args.filter:cmd+=['-OTFilter='+args.filter]
    directory.mkdir(parents=True,exist_ok=False)
    (directory/'command.json').write_text(json.dumps(cmd))
    code=guarded(cmd,env,directory,1800, drive=True)
    if code==0 and args.numbers:
        from station_art import record_inventory
        record_inventory()
    print((directory/'console.log').read_text(errors='replace')[-1200:])
    return code
if __name__=='__main__':sys.exit(main())
