"""RC5 pre-Cook checks. Pass --source-only before running OTGenerateAssets."""
import argparse
import csv
from hashlib import sha256
import json
from pathlib import Path
import re
import sys

ROOT=Path(__file__).resolve().parents[2]
REPORT=ROOT/'Reports/RegionalExpansion'
def require(condition,reason):
    if not condition:
        raise ValueError(reason)

def verify_import(directory,names):
    status=json.loads((directory/'exit.json').read_text())
    require(status['code']==0 and 'stop' not in status,'Importer failed')
    command=json.loads((directory/'command.json').read_text())
    require('-run=OTGenerateAssets' in command and '-OTArt' in command,'Wrong commandlet')
    log=(directory/'editor.log').read_text(errors='replace')
    matches=re.findall(r'OTArt built (\S+) min=[^\n]+? lods=(\d+) ',log)
    require(len(matches)==len(names) and {key for key,_ in matches}==names,'Wrong import batch')
    require(all(count=='3' for _,count in matches),'Expected 3 LODs per mesh')
    require(re.findall(r'OTArt imported (\d+) meshes',log)==[str(len(names))],'Incomplete import log')
    print('Import log covers',len(matches),'meshes with three LODs')

def verify_batch_files(directory,names,root=ROOT):
    # A previous successful log could coexist with a reverted Content tree.
    args=json.loads((directory/'command.json').read_text())
    project,=[Path(arg) for arg in args if arg.endswith('.uproject')]
    require(project.resolve()==(root/'OpenTrainSimulator.uproject').resolve(),'Different project')
    started=(directory/'command.json').stat().st_mtime_ns
    finished=int(json.loads((directory/'exit.json').read_text())['time']*1e9)
    for name in sorted(names):
        package=root/'Content/OT/Fleet'/('SM_OT_'+name+'.uasset')
        require(started<=package.stat().st_mtime_ns<=finished,'Package not written during import: '+name)
        for lod in range(3):
            source=root/'Art/Export'/f'{name}_L{lod}.fbx'
            require(source.stat().st_mtime_ns<=started,'Source changed since import: '+name)
    print('Matched worktree and import window for',len(names),'UE packages')

def check(source_only,directory=None):
    for path,needle in (
        ('Config/DefaultGame.ini','ProjectVersion=0.9.0-RC5'),
        ('Source/OTGame/Private/Drive/DepartureScene.inl','TEXT("RC5")'),
        ('Tools/MacUpdate/App.swift','static let current = "v0.9.0-rc.5"'),
        ('Tools/MacUpdate/package.sh',"OTRelease='RC5',OTReleaseTag='v0.9.0-rc.5'"),
        ('Tools/MacUpdate/package.sh',"CFBundleVersion='0.9.9'")):
        require(needle in (ROOT/path).read_text(),path)
    index=json.loads((ROOT/'Art/Regional.json').read_text())['meshes']
    with (REPORT/'RC5_LODS.csv').open() as f:
        rows=list(csv.DictReader(f))
    names={row['mesh'] for row in rows}
    require(len(names)==94 and {'RSO_B3W285_Deluxe','RSO_B3W285_Nobi','RSO_B3W321_EndPan','RSO_B3W321_RearPan','RSO_B3KE5_PanSpare','RSO_B3KE5_Idle'}<=names,'missing family')
    require(len(rows)==len(names)*3 and {(r['mesh'],int(r['LOD'])) for r in rows}==
            {(k,i) for k in names for i in range(3)},'duplicate or missing LOD')
    for row in rows:
        name=row['mesh']
        require(re.fullmatch(r'RSO_B3[A-Za-z0-9_]+',name),name)
        i=int(row['LOD'])
        data=(ROOT/'Art/Export'/f'{name}_L{i}.fbx').read_bytes()
        require(len(data)==int(row['bytes']) and sha256(data).hexdigest()==row['sha256'],name)
        record=index[name][i]
        require(record['vertices']==int(row['vertices'])>0 and record['exported']==int(row['export_triangles'])>0,name)
    sys.path.insert(0,str(ROOT/'Tools/Odakyu3000'))
    from check_otm import inspect
    expected=json.loads((REPORT/'RC5_ODAKYU.json').read_text())
    require(set(expected)=={'End','Rear','Mid','Pan','Leaf'},'OTM roster')
    for part,entry in expected.items():
        geometry=inspect(ROOT/'Data/Od3000'/(part+'.otm'))
        require(geometry==entry['after'],part)
        if part in ('End','Rear','Mid'):
            require(geometry['high'][2]<=4120,part)
    print('RC5 version markers, 282 FBX levels and 5 OTM streams verified')
    missing=[]
    for name in sorted(names):
        mesh=ROOT/'Content/OT/Fleet'/('SM_OT_'+name+'.uasset')
        if not mesh.is_file() or mesh.stat().st_size<1024:
            missing.append(name)
    print('UE package files missing or too small:',len(missing),*missing)
    if not source_only:
        require(not missing,'Import the complete candidate in UE 4.27.2 before Cook')
        require(directory is not None,'Pass --import-dir with the guarded RC5 import results')
        verify_import(directory,names)
        verify_batch_files(directory,names)
    print('Package presence does not verify import freshness, dependencies or gameplay.')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--source-only',action='store_true')
    mode.add_argument('--import-dir',type=Path)
    try:
        args=parser.parse_args()
        check(args.source_only,args.import_dir)
    except (ValueError,OSError,KeyError) as exc:
        sys.exit('STOP '+str(exc))
