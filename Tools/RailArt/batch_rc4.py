"""From the project root, run one or more RC4 batches, in order, each at most once.
Example: python3 Tools/RailArt/batch_rc4.py Saved/Batch1 east green tokyo
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

tools = Path('Tools/RailArt')
sys.path.insert(0, str(Path('Tests/Probe').resolve()))
from mac_guard import guarded

def groups():
    regional = set((tools/'quality_modules.txt').read_text().split())
    progress = json.loads(Path('docs/VEHICLE_MODEL_PROGRESS.json').read_text())
    other = {m for v in progress['vehicles'].values() for m in v['bodies']
             if m not in regional and not m.startswith('Od3000_')}
    for label, prefixes in [('pilot',('RSO_B3P05_', 'RSO_Ebina')),
                            ('east',tuple('RSO_B3'+s+'_' for s in ('P07','P15','P20','T231','W285')))]:
        # Include all companions used at runtime, including the door leaves and boards.
        names = {n for n in json.loads(Path('Art/Regional.json').read_text())['meshes']
                 if n.startswith(prefixes)}
        regional -= names
        yield label, ['regional'], sorted(names)
    yield 'keiyo', ['regional'], ['RSO_B3KE5_'+n for n in ('End','Rear','Mid','Pan','PanSpare','Idle','Leaf','Desk','Katsuura','Naruto','Tokyo')]
    yield 'red', ['regional'], ['RSO_EbinaRed_Cab']
    yield 'm40', ['regional'], ['RSO_B3Y115_'+name for name in ('End','Rear','Mid','Pan','Leaf')]
    yield 'green', ['113','E217','E235','shonan','tokaidogreen'], sorted(n for n in other if n.startswith('R'))
    yield 'tokyo', ['tokyo','canary'], sorted(n for n in other if n.startswith('Opp'))
    assert len(other)==22
    remain=sorted(regional)
    for i in range(0,len(remain),24):
        yield f'fleet{i//24:02}', ['regional'], remain[i:i+24]

def execute(out, label, parts, names):
    print(time.ctime(),label,len(names),flush=True)
    dest=out/label
    dest.mkdir(parents=True,exist_ok=False)
    if shutil.disk_usage('.').free < 30*1024**3:
        raise SystemExit('Low disk space')
    # A name can also select a companion, e.g. SDeckDoor.
    expected={p.stem[:-3] for p in Path('Art/Export').glob('*_L0.fbx')
              if p.name.startswith(tuple(names))}
    if label in ('m40','keiyo'): expected.update(names)
    assert set(names)<=expected
    (dest/'names.txt').write_text(''.join(n+'\n' for n in sorted(expected)))
    env=dict(os.environ,OT_EXPORT_WORKERS='1',OT_SCENE_DIR=str(dest.resolve()),
             OMP_NUM_THREADS='1',OPENBLAS_NUM_THREADS='1',VECLIB_MAXIMUM_THREADS='1')
    def pipeline(step, *args):
        subprocess.run([sys.executable, str(tools/'pipeline_mac.py'),step,str(dest/step),
                       '--utility','--filter',','.join(names),*args],check=True,env=env)
    before = json.loads(Path('Art/Regional.json').read_text())
    start = time.time_ns()
    pipeline('build','--parts',*parts)
    after = json.loads(Path('Art/Regional.json').read_text())
    assert before['meshes'].keys() | (expected if parts==['regional'] else set()) == after['meshes'].keys()
    assert all(before['meshes'][k]==v for k,v in after['meshes'].items() if k not in expected)
    for n in expected:
        for level in range(3):
            f=Path('Art/Export')/f'{n}_L{level}.fbx'
            if f.stat().st_mtime_ns < start: raise RuntimeError(f'Stale {f}')
    check=dest/'check'
    check.mkdir()
    cmd=['/usr/bin/nice','-n','14','/usr/sbin/taskpolicy','-c','utility',
         '/Applications/Blender.app/Contents/MacOS/Blender','-b','-t','1','--factory-startup',
         '--python-exit-code','1','-P',str(tools/'check_lods_mac.py'),'--',
         str(dest.resolve()/'checked.json'),*sorted(expected)]
    (check/'command.json').write_text(json.dumps(cmd))
    if guarded(cmd,env,check,1800,drive=True):
        raise SystemExit('Inspect '+str(check))
    pipeline('import','--mesh-only')
    log=(dest/'import'/'console.log').read_text(errors='replace')
    if f'OTArt imported {len(expected)} meshes' not in log:
        raise RuntimeError('Check UE import count')
    for n in expected:
        f=Path('Content/OT/Fleet')/f'SM_OT_{n}.uasset'
        if f.stat().st_mtime_ns < start: raise RuntimeError(f'Stale {f}')
    (dest/'complete').write_text(time.ctime())

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('out',type=Path)
    p.add_argument('labels',nargs='*')
    args=p.parse_args()
    batches={label:(parts,names) for label,parts,names in groups()}
    for label in args.labels:
        if label not in batches: p.error(label)
    if not args.labels:
        for key,(_,names) in batches.items(): print(key,len(names))
    for label in args.labels:
        execute(args.out,label,*batches[label])
