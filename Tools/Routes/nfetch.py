import json,math,os,subprocess,sys
from pathlib import Path
folder=Path(os.environ['B'])/'geo/nav'
os.chdir(folder)
lines=json.loads(Path('../lines.json').read_text())
tileurl=json.loads(Path('planet.json').read_text())['tiles'][0]
def merc(p):
    x,y=p
    return ((x+180)/360*16384,(1-math.asinh(math.tan(math.radians(y)))/math.pi)/2*16384)
def cells():
    r=set()
    for k in lines:
        for m,n,p,q in lines[k][2]:
            a,b=merc(p);c,d=merc(q);N=max(1,math.ceil(24*math.hypot(c-a,d-b)))
            for i in range(N+1):
                u=a+(c-a)*i/N;v=b+(d-b)*i/N
                for x in range(int(u-.374),int(u+.374)+1):
                    for y in range(int(v-.374),int(v+.374)+1):
                        r.add((x,y))
    return sorted(r)
if __name__=='__main__':
    need=cells()
    print('z14',len(need),'z13',len(set((x//2,y//2) for x,y in need)),flush=True)
    Path('cells.json').write_text(json.dumps(need))
    for kind,keys,uri in [('map',sorted(set((x//2,y//2) for x,y in need)),tileurl),('air',need,'https://cyberjapandata.gsi.go.jp/xyz/seamlessphoto/{z}/{x}/{y}.jpg')]:
        Path(kind).mkdir(exist_ok=True)
        config=Path(kind+'.cfg')
        batch=[]
        for x,y in keys:
            dst=Path(kind)/f'{x}_{y}'
            if dst.exists() and dst.stat().st_size>65:continue
            url=uri.format(z=13 if kind=='map' else 14,x=x,y=y)
            batch.extend([f'url = "{url}"',f'output = "{dst}"'])
        config.write_text('\n'.join(batch)+'\n')
        print(kind,len(batch)//2,flush=True)
        if batch:
            p=subprocess.run(['curl','-LSfs','-A','OpenTrainSimulator-private-map-check/0.4','--connect-timeout','6','--max-time','15','--rate',os.environ.get('OT_NAV_FETCH_RATE','1/s'),'-K',str(config)])
            print(p.returncode,flush=True)
        misses=[(x,y) for x,y in keys if not (Path(kind)/f'{x}_{y}').exists()]
        print('missing',len(misses),misses[:6],flush=True)
        if misses:raise SystemExit('Incomplete '+kind+' input')
