"""Read GSI elevation for relative scenery; no raster data in the game."""
import math,subprocess,sys,time
from pathlib import Path
from functools import lru_cache
from geometry import load,chain,sections
def merc(p):
    a,b=p
    return (a+180)/360*1024,(1-math.asinh(math.tan(math.radians(b)))/math.pi)*512

@lru_cache(12)
def terrain(folder,x,y):
    rows=(folder/f'{x}_{y}.txt').read_text().splitlines()
    return [[None if s=='e' else float(s) for s in row.split(',')] for row in rows]

def height(folder,p):
    x,y=merc(p)
    try:return terrain(folder,int(x),int(y))[int(256*y)%256][int(256*x)%256]
    except FileNotFoundError:return None

if __name__=='__main__':
    load(Path(sys.argv[1]))
    folder=Path(sys.argv[2])
    folder.mkdir(exist_ok=True)
    tiles=set()
    for k,line,a,b in sections:
        for point in chain(line,a,b)[0]:
            x,y=merc(point)
            tiles.update((int(x+u),int(y+v)) for u in [-.012,.012] for v in [-.012,.012])
    print(len(tiles),'GSI z10 tiles',flush=True)
    for x,y in sorted(tiles):
        target=folder/f'{x}_{y}.txt'
        if target.exists():continue
        url=f'https://cyberjapandata.gsi.go.jp/xyz/dem/10/{x}/{y}.txt'
        raw=subprocess.check_output(['curl','-fsS','--max-time','30','--retry','2',url])
        assert len(raw.splitlines())==256 and all(len(row.split(b','))==256 for row in raw.splitlines())
        target.write_bytes(raw)
        time.sleep(.35)

def profile(folder,coords,angles,bores,trenches):
    # The elevation grid describes ground, not track. Ignore hills above known bores.
    base=[]
    sides=[]
    for p,theta in zip(coords,angles):
        mid=height(folder,p)
        base.append(mid if mid!=None else (base[-1] if base else 0.))
        theta=math.radians(theta/1000)
        dx=math.cos(theta)*215/(111320*math.cos(math.radians(p[1])))
        dy=-math.sin(theta)*215/110960
        sides.append([height(folder,(p[0]+sign*dx,p[1]+sign*dy)) for sign in [-1,1]])
    for a,b,_ in bores:
        i=max(0,int(a/25))
        j=min(len(base)-1,int(b/25))
        for k in range(i+1,j):
            base[k]=base[i]+(base[j]-base[i])*(k-i)/(j-i)
    for a,b in trenches:
        for k in range(max(a//25,0),min(b//25+1,len(base))):
            base[k]-=max(0,min(10,(25*k-a)*.018,(b-25*k)*.018))
    def mean(points,n):
        result=[]
        total=sum(points[:n])
        for i in range(len(points)):
            if i+n<len(points):total+=points[i+n]
            if i>n:total-=points[i-n-1]
            result.append(total/(min(len(points),i+n+1)-max(0,i-n)))
        return result
    def clamp(points,delta):
        for direction in [1,-1]:
            points.reverse()
            for i in range(1,len(points)):
                x=points[i-1]
                points[i]=max(x-delta,min(x+delta,points[i]))
        return points
    track=mean(clamp(mean(mean(base,9),9),.625),5)
    heading=mean(clamp(mean(angles,2),5500),1)
    relief=[mean([min(95,max(-30,(z if z!=None else y)-y)) for z,y in zip(values,track)],5) for values in zip(*sides)]
    return [(round(a),round(1000*h),round(l*10),round(r*10)) for a,h,l,r in zip(heading,track,*relief)]
