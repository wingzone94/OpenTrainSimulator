"""Run the pure C++ contract in isolated builds, retaining raw logs and per-suite counts."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys

project=Path(__file__).resolve().parents[1]
base='e5b3a0f72ed6e2dacccbaf30b9463a163c559524'
original={'N02_DataContract':61,'N03_SimDeterminismAndEvents':54,'N03_HudContract':58,
          'M4_RouteNetwork':18,'N08_BveImporter':30}
extra={'M5_ThroughRunsAndReplay':7,'M5_RunSession':24,'M5_BveLimits':22,'M8_KisarazuDetach':13,'M5_CabControls':33,'M6_FleetAndHud':84,'M6_AutoDrive':135,'M6_OpposingTraffic':38,'M6_CabRideAlignment':36,'M6_TractionAudio':18,'M6_DepartureBoard':27,'Tokyo_Local':16}


def parse(log,enabled,reference=False):
    required={**original,**({} if reference else extra)}
    if not enabled:
        required.pop('N08_BveImporter')
        required.pop('M5_BveLimits',None)
    suites={}
    for name,chunk in re.findall(r'Start\s+\d+: (\w+)\s*\n(.*?)(?=\n\s*\d+/\d+ Test\s+#)',log,re.S):
        count=re.findall(r'(\d+) passed, (\d+) failed',chunk)
        if len(count)!=1 or name in suites or int(count[0][1]):
            raise ValueError('missing, failing or duplicate result for '+name)
        suites[name]=int(count[0][0])
    if suites!=required or '100% tests passed' not in log or re.search(r'Test\s+#.*\b(skipped|not run)\b',log,re.I):
        raise ValueError(f'expected {required}, received {suites}')
    return suites


def run(directory,src,std,enabled,reference=False,cache=None):
    directory.mkdir()
    build=directory
    if cache:
        build=cache/directory.name
        conf=(build/'CMakeCache.txt').read_text()
        for item in ['CMAKE_HOME_DIRECTORY:INTERNAL='+str(src),'CMAKE_CXX_STANDARD:STRING='+str(std),
                     'OT_ENABLE_BVE_PLUGIN:BOOL='+('ON' if enabled else 'OFF')]:
            if item not in conf.splitlines():
                raise ValueError('wrong build directory '+str(build)+' expected '+item)
    opts=['-DOT_ENABLE_GODOT_EXT=OFF'] if reference else []
    config=['cmake','-S',str(src),'-B',str(build),'-G','Ninja','-DCMAKE_BUILD_TYPE=Release',
            '-DCMAKE_CXX_STANDARD='+str(std),'-DOT_ENABLE_BVE_PLUGIN='+('ON' if enabled else 'OFF'),*opts]
    log=directory/'raw.log'
    with log.open('x',encoding='utf8') as stream:
        for cmd in [config,['cmake','--build',str(build),'--parallel','1'],
                    ['ctest','--test-dir',str(build),'--no-tests=error','-V']]:
            print(json.dumps(cmd),file=stream,flush=True)
            result=subprocess.run(cmd,stdout=stream,stderr=subprocess.STDOUT)
            print(cmd[0]+'_exit='+str(result.returncode),file=stream,flush=True)
            result.check_returncode()
    counts=parse(log.read_text(encoding='utf8'),enabled,reference)
    report=dict(id=directory.name,suites=counts,original=sum(n for k,n in counts.items() if k in original),
                extra=sum(n for k,n in counts.items() if k in extra),ctest_exit=0)
    (directory/'summary.json').write_text(json.dumps(report,indent=2))
    print(report,flush=True)


def main():
    cli=argparse.ArgumentParser()
    cli.add_argument('out',type=Path)
    cli.add_argument('--reference',action='store_true')
    cli.add_argument('--standards',type=int,nargs='+',default=[17,20],choices=[17,20])
    cli.add_argument('--bve',choices=['both','on','off'],default='both')
    cli.add_argument('--build-cache',type=Path,help='Reconfigure and rebuild an existing matching CMake tree. Logs always go to a new directory.')
    args=cli.parse_args()
    if args.reference and args.build_cache:cli.error('reference builds must be clean')
    out=args.out.resolve()
    out.mkdir(exist_ok=False,parents=True)
    src=project
    if args.reference:
        src=out/'baseline'
        src.mkdir()
        with (out/'baseline.tar').open('xb') as stream:
            subprocess.run(['git','archive',base],cwd=project,stdout=stream,check=True)
        subprocess.run(['tar','-xf',str(out/'baseline.tar'),'-C',str(src)],check=True)
    elif 'godot' in (src/'CMakeLists.txt').read_text().lower():
        sys.exit('Unexpected Godot reference in migration CMakeLists')
    sha=base if args.reference else subprocess.check_output(['git','rev-parse','HEAD'],cwd=src,text=True).strip()
    (out/'source.txt').write_text(sha+'\n')
    failures=[]
    for std in args.standards:
        for mode in (['on','off'] if args.bve=='both' else [args.bve]):
            dest=out/f'cpp{std}-{mode}'
            try:
                run(dest,src,std,mode=='on',args.reference,args.build_cache.resolve() if args.build_cache else None)
            except (ValueError,subprocess.CalledProcessError) as exc:
                failures.append(str(exc))
    if failures:
        sys.exit('\n'.join(failures))


if __name__=='__main__':
    main()
