"""Create new 4.27 FBX entries with the project's common import settings."""
import argparse,time
from pathlib import Path
from saikyo_export import ROOT,geom,fbx,glb
from kanagawa import CODES,roles,Regional
from saikyo_geometry import export

def generate(args):
    args.destination.mkdir(parents=True,exist_ok=True)
    if args.glb:args.glb.mkdir(parents=True,exist_ok=True)
    for code in args.codes or CODES:
        make=lambda role,lod:Regional(code,role,lod)
        if args.inspect:
            export(args.destination/code,make)
            if 'Six' in roles(code):
                export(args.destination/(code+'_Six'),lambda role,lod: make('Six',lod))
            time.sleep(args.delay*10)
            continue
        for role in roles(code):
            for lod in range(3):
                stem=f'Opp{code}_{role}_L{lod}'
                src='Coach' if role=='Six' else role
                base=ROOT/'Art/Export'/f'OppE2337000_{src}_L{lod}.fbx'
                shape=geom(make(role,lod),args.delay)
                width=max(abs(v[1]) for v in shape[0])
                assert abs(width-(1.4 if code in ('205Y','2090K') else 1.475))<1.e-6,(stem,width)
                size=fbx(base,args.destination/(stem+'.fbx'),shape,args.delay)
                if args.glb and not lod:glb(stem,args.glb/(stem+'.glb'),shape,args.delay)
                print(stem,*map(len,shape[:2]),shape[2],size,flush=True)
                time.sleep(args.delay*5)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('destination',type=Path)
    p.add_argument('--glb',type=Path)
    p.add_argument('--inspect',action='store_true')
    p.add_argument('--delay',type=float,default=.02)
    p.add_argument('--codes',nargs='+',choices=CODES)
    generate(p.parse_args())
