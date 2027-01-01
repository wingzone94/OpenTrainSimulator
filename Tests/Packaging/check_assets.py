"""Preflight declared trial materials. Transitive references still require a Cook audit."""
import argparse
import sys
import csv
from datetime import date
import hashlib
import json
from pathlib import Path

PROJECT=Path(__file__).resolve().parents[2]


sys.path.insert(0,str(PROJECT))
from Tools.RailArt.runtime_assets import dependencies

def inspect(engine, strict):
    errors=[]
    with (PROJECT/'docs/asset_ledger.csv').open(encoding='utf8',newline='') as f:
        rows=list(csv.DictReader(f))
    # Only the project ledger may supply required assets.
    known={r['asset_id'] for r in rows}
    if len(known)!=len(rows) or '' in known:
        errors.append('missing or duplicate id')
    sources=set()
    for r in rows:
        name=r['asset_id']
        key=r['source_uri']
        base=engine if key.startswith('Engine/') else PROJECT
        path=(base/key).resolve()
        if not path.is_relative_to(base.resolve()) or not path.is_file() or key in sources:
            errors.append(name+' missing or duplicate path')
            continue
        sources.add(key)
        if hashlib.sha256(path.read_bytes()).hexdigest()!=r['sha256']:
            errors.append(name+' changed')
        for parent in filter(None,r['parent_ids'].split('|')):
            if parent not in known or parent==name:
                errors.append(name+' unknown or circular source')
        if strict:
            required=('creator','rights_holder','license','permission_evidence','reviewer',
                      'reviewed_at','redistribution_scope','modification_scope','pack_id')
            if r['status']!='approved' or r['logo_check']!='passed' or not all(r[k].strip() for k in required):
                errors.append(name+' pending review')
            if r['expires_on'] and date.fromisoformat(r['expires_on'])<=date.today():
                errors.append(name+' expired')
    for directory,base in [(PROJECT/'Content',PROJECT),(engine/'Engine/Content/BasicShapes',engine)]:
        for obj in directory.rglob('*'):
            if obj.suffix in ('.umap','.uasset') and obj.relative_to(base).as_posix() not in sources:
                errors.append('unlisted asset: '+obj.relative_to(base).as_posix())
    for key in ['Engine/Content/Maps/Entry.umap','Engine/Content/Slate/Fonts/DroidSansFallback.ttf',
                'Source/OTGame/Private/Drive/OTWorld.cpp']:
        if key not in sources:
            errors.append('missing '+key)
    try:
        for key in dependencies(PROJECT):
            if key not in sources:
                errors.append('unlisted runtime dependency: '+key)
    except (OSError,ValueError) as exc:
        errors.append('runtime dependencies: '+str(exc))
    aliases={'113':'113','e217':'e217','e235_1000':'e235_1000'}
    for folder,prefix in [('Slice','graybox_'),('Routes','train_')]:
        for file in (PROJECT/'Data'/folder).glob('*.json'):
            for spec in json.loads(file.read_text(encoding='utf8'))['carSpecs']:
                if spec['modelId']!=prefix+aliases[spec['series']] or 'm5_procedural_world' not in known:
                    errors.append('unresolved shared model '+spec['modelId'])
    return errors


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--ue-root',type=Path,required=True)
    cli.add_argument('--inventory-only',action='store_true')
    args=cli.parse_args()
    errors=inspect(args.ue_root.resolve(),not args.inventory_only)
    print('Inventory only' if args.inventory_only else 'Trial asset review', 'issues:',len(errors))
    for error in errors:
        print(error)
    raise SystemExit(int(bool(errors)))
