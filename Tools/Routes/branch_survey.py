"""Offline, local-only cross-sections for the five added corridors.
Geospatial Information Authority of Japan DEM tiles. See docs/Navigation.md.
Supply geo/corridors.json produced by corridor_geometry.py and --fetch once.
"""
import csv, hashlib, json, math, os, statistics, subprocess, sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Revision2'))
from ground_sections import coordinates, tile, URL

def marks(parts):
    return [[m,*p] for m,n,p,q in parts]+[[parts[-1][1],*parts[-1][-1]]]
def survey(dir,fetch=False):
    raw=json.loads((dir/'corridors.json').read_text())
    meta=json.loads((Path(__file__).with_name('corridors.json')).read_text())
    grid=defaultdict(list)
    station=defaultdict(dict)
    widths=(-330,-165,-55,0,55,165,330)
    for k,(a,b,parts) in raw.items():
        pos=coordinates(marks(parts))
        indices=set(range(0,round(parts[-1][1]),100))|{i[2] for i in meta[k]['stops']}
        for m in sorted(indices):
            for w in widths:
                cell,(x,y)=tile(*pos(m,w))
                grid[cell].append((k,m,w,x,y))
    cache=dir/'gsi'
    cache.mkdir(exist_ok=True)
    todo=[]
    for x,y in sorted(grid):
        p=cache/f'{x}_{y}.txt'
        if not p.exists():todo.extend([f'url = "{URL.format(x,y)}"',f'output = "{p}"'])
    print('cross sections',sum(map(len,grid.values()))//len(widths),'source tiles',len(grid),'needed',len(todo)//2,flush=True)
    if todo and fetch:
        file=cache/'dem.cfg'
        file.write_text('\n'.join(todo)+'\n')
        subprocess.run(['curl','-fsSL','--remove-on-error','--rate','30/m','--connect-timeout','9','--max-time','25',
                        '-A','OpenTrainSimulator-private-offline-survey/0.4','-K',str(file)],check=True)
    manifest=[]
    for (x,y),points in grid.items():
        p=cache/f'{x}_{y}.txt'
        blob=p.read_bytes()
        rows=blob.decode('ascii').splitlines()
        assert len(rows)==256,p
        mapping={}
        for k,m,w,u,v in points:
            if v not in mapping:mapping[v]=rows[v].split(',')
            row=mapping[v]
            assert len(row)==256,(p,v)
            z=None if row[u]=='e' else float(row[u])
            if z is not None:assert -100<z<4000 and math.isfinite(z)
            station[k,m][w]=z
        manifest.append(dict(url=URL.format(x,y),sha256=hashlib.sha256(blob).hexdigest(),samples=len(points)))
    (dir/'dem_sources.json').write_text(json.dumps(manifest,indent=1)+'\n')
    with (dir/'relief.csv').open('w',newline='') as f:
        w=csv.writer(f)
        w.writerow(['route','metres',*widths])
        for (k,m),z in sorted(station.items()):w.writerow([k,m,*[z[d] for d in widths]])
    for key in raw:
        z=[v[0] for (k,m),v in station.items() if k==key and v[0] is not None]
        print(key,len(z),'samples',min(z),max(z))
if __name__=='__main__':survey(Path(sys.argv[1]),'--fetch' in sys.argv)
