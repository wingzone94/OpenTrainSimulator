"""Prepare continuous model headings and terrain from N02-25 and GSI DEM.
Output is visual. Commercial station distances remain in BranchLines.h.
"""
import json, csv, math, sys, bisect
from pathlib import Path
from statistics import median
from branch_survey import marks

def clamp(u,a,b):return min(b,max(a,u))
def sample(coords,m):
    x,y=coords
    i=clamp(bisect.bisect_right(x,m)-1,0,len(x)-2)
    f=clamp((m-x[i])/(x[i+1]-x[i]),0,1)
    return y[i]*(1-f)+y[i+1]*f

def smooth(v,k=4):
    w=[math.exp(-i*i/(2*k*k)) for i in range(-k*3,k*3+1)]
    n=sum(w)
    points=[v[0]]*(k*3)+v+[v[-1]]*(k*3)
    return [sum(c*p for c,p in zip(w,points[i:i+len(w)]))/n for i in range(len(v))]
def limit(v,bound):
    u=v[:]
    for r in range(3):
        for k in (range(1,len(v)),range(len(v)-1,0,-1)):
            for i in k:
                d=u[i]-u[i-1]
                ratio=d-clamp(d,-bound,bound)
                u[i]-=ratio*.5
                u[i-1]+=ratio*.5
    for i in range(1,len(v)):
        u[i]=clamp(u[i],u[i-1]-bound,u[i-1]+bound)
    return u
def bearing(parts):
    p=marks(parts)
    x,y=zip(*[(v[0],v[1:]) for v in p])
    lon=(x,[t[0] for t in y])
    lat=(x,[t[1] for t in y])
    stop=round(x[-1])
    assert stop%25==0
    angles=[]
    for m in range(0,stop+1,25):
        ax,ay=sample(lon,m-48),sample(lat,m-48)
        bx,by=sample(lon,m+48),sample(lat,m+48)
        angle=math.degrees(math.atan2((bx-ax)*math.cos(math.radians(ay)),by-ay))
        if angles:angle+=round((angles[-1]-angle)/360)*360
        angles.append(angle)
    sm=limit(smooth(angles,2),math.degrees(25/240))
    return [v-sm[0] for v in sm]
def elevation(key,rows,intervals):
    # The DEM is bare-earth terrain and does not provide rail head heights.
    # Suppress tunnel hills, sea pixels and isolated voids before smoothing.
    terrain=[[float(v) if v else None for v in r] for r in rows]
    centre=[]
    for m,left2,left1,left,mid,right,right1,right2 in terrain:
        side=[z for z in (mid,left,right) if z!=None]
        if side and not any(a-50<=m<=b+50 for a,b in intervals):
            centre.append((m,median(side)))
    assert len(centre)>2
    mm=list(range(0,round(terrain[-1][0])+1,25))
    xs,ys=zip(*centre)
    raw=[sample((xs,ys),m) for m in mm]
    med=[median(raw[max(0,i-5):i+6]) for i in range(len(raw))]
    # A soft vertical envelope, no changes to train forces or saved positions.
    slope=dict(gt=.025,ng=.028,un=.016,ab=.016,na=.017)[key]
    grade=smooth(limit(smooth(med,11),25*slope),4)
    levels=[]
    for col in [1,5]:
        rel=[]
        for i,row in enumerate(terrain):
            h=[v for v in row[col:col+3] if v!=None]
            rel.append(max(0,max(h)-grade[i*4]) if h else 0)
        levels.append(smooth(rel,2))
    return [v-grade[0] for v in grade],levels

def main(geo,dest):
    lines=json.loads((geo/'corridors.json').read_text())
    with (geo/'relief.csv').open() as f:
        data=list(csv.reader(f))[1:]
    bores=json.loads(Path(__file__).with_name('branch_tunnels.json').read_text())
    names=dict(gt='Gotemba',ng='Negishi',un='Uno',ab='Abiko',na='Airport')
    items=['// GSI RailCL ranges projected onto N02. Airport hall uses the existing module.',
           'struct TunnelSpan {BranchRoute route;int start,end;const char* name;};',
           'inline constexpr TunnelSpan BranchTunnels[]={']
    for key,intervals in bores.items():
        previous=0
        for a,b,name in intervals:
            assert previous<=a<b<=lines[key][2][-1][1] and name
            items.append('    {BranchRoute::%s,%d,%d,"%s"},'%(names[key],a,b,name))
            previous=b
    (dest/'BranchTunnels.inl').write_text('\n'.join(items+['#include "SotokyuTunnels.inl"','#include "ShinetsuTunnels.inl"','};'])+'\n')
    out=['// N02-25 alignment and GSI relief. See Tools/Routes/branch_path.py.']
    for k,(a,b,parts) in lines.items():
        az=bearing(parts)
        rows=[r[1:] for r in data if r[0]==k]
        heights,slopes=elevation(k,rows,[s[:2] for s in bores[k]])
        assert len(az)==len(heights)==4*(len(rows)-1)+1
        print(k,'m',len(rows),'min/max',round(min(heights)),round(max(heights)),'heading',round(min(az)),round(max(az)))
        out.append('inline constexpr SectionMark path_'+k+'[]={')
        for j in range(0,len(az),5):
            chunk=[]
            for i in range(j,min(j+5,len(az))):
                chunk.append('{%d,%d,%d,%d}'%(round(az[i]*1000),round(heights[i]*1000),round(slopes[0][i//4]*10),round(slopes[1][i//4]*10)))
            out.append('    '+','.join(chunk)+',')
        out.append('};')
    out.append('inline constexpr TrackProfile Profiles[]={')
    for key in lines:
        out.append('    {"%s",path_%s,int(std::size(path_%s))},'%(key,key,key))
    out.append('};')
    (dest/'BranchGeography.inl').write_text('\n'.join(out)+'\n')
if __name__=='__main__':main(Path(sys.argv[1]),Path(sys.argv[2]))
