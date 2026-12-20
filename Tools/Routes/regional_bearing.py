"""Derive visual headings from the existing MLIT N02-25 station-anchored route.
Input is the lines.json used to prepare the local navigation map.
The path length, stops, speed data, gradients and simulation are untouched.
"""
import json, math, re, sys, statistics, csv
from pathlib import Path
from branch_path import sample, smooth, clamp, marks
DRIVE=Path(__file__).resolve().parents[2]/'Source/OTGame/Private/Drive'
# Pre-Beta3 visual turn estimates. Compare differential bearings, avoiding
# sensitivity to the world-space placement and direction of the first tile.
OLD={
'so':[(48,153,-10.5),(154,349,27.5),(394,688,-12),(827,1150,8.5),(1420,1810,-14),(2010,2460,6.5)],
'hp':[(40,410,11),(800,1420,-9),(15900,16600,6),(23200,24000,-8),(27900,28600,8),
      (34400,35100,-12),(38200,39000,-7),(39800,40500,9),(52200,52700,10),(53200,53600,-9)]}
def ramp(t):
    t=clamp(t,0.,1.)
    if t<.2:return 3.125*t*t
    if t>.8:return 1.-3.125*(1.-t)**2
    return 1.25*(t-.1)
def prior(k,x):
    m=x if k=='hp' else 24600-x
    return sum(d*ramp((m-a)/(b-a)) for a,b,d in OLD[k])
def tangent(points,end,half):
    x,y,z=zip(*points)
    lon=x,y
    lat=x,z
    out=[]
    for m in range(0,end+1,25):
        u,v=sample(lon,m-half),sample(lat,m-half)
        s,t=sample(lon,m+half),sample(lat,m+half)
        ang=math.degrees(math.atan2((s-u)*math.cos(math.radians(v)),t-v))
        if out:ang+=round((out[-1]-ang)/360)*360
        out.append(ang)
    return out
def near_bounds(k,end):
    file='Hapi' if k=='hp' else 'Sotetsu'
    stops=[int(x) for x in re.findall(r'\{"'+k+r'_[a-z_]+","[^"]+",(\d+)\}',(DRIVE/(file+'.h')).read_text())]
    assert stops[0]==0 and stops[-1]==end
    # Chord error near 20 m platform segments is capped at 5 cm. The rest
    # runs on 6.25 m track pieces. Ease the rate limit across the throat.
    starts=(-125,30) if k=='hp' else (-215,215)
    for m in range(0,end,25):
        nearest=min(max(starts[0]-(m+12.5-s),m+12.5-s-starts[1],0.) for s in stops)
        yield math.degrees(25*(.001+(1/240-.001)*ramp(nearest/90)))
def constrain(a,bounds):
    # Project adjacent pairs symmetrically so the station end point cannot
    # push a turn into a long straight. Finish with an exact forward pass.
    x=a.copy()
    for _ in range(18):
        for seq in (range(1,len(x)),range(len(x)-1,0,-1)):
            for i in seq:
                bound=bounds[i-1]
                d=x[i]-x[i-1]
                delta=.5*(d-clamp(d,-bound,bound))
                x[i]-=delta
                x[i-1]+=delta
    for i,b in enumerate(bounds):x[i+1]=clamp(x[i+1],x[i]-b,x[i]+b)
    return x
def change(a,i):
    return a[i+4]-a[i-4]
def main(data,output,audit):
    lines=json.loads(data.read_text())
    result=['// Smoothed track directions in 0.001 degrees per value. Spacing 25 m.',
            '// Derived from MLIT N02-25 by Tools/Routes/regional_bearing.py.',
            '// CC BY 4.0. See docs/Navigation.md. Not for operational use.']
    rows=[]
    for key,name,end in [('so','Sagami',24600),('hp','Fukui',84300)]:
        station_a,station_b,parts=lines[key]
        points=marks(parts)
        assert points[-1][0]==end and all(a[0]<b[0] for a,b in zip(points,points[1:]))
        edges=list(near_bounds(key,end))
        raw=tangent(points,end,40)
        sm=constrain(smooth(raw,2),edges)
        new=[round((v-sm[0])*1000)*.001 for v in sm]
        assert all(abs(v-w)<=e+.001001 for v,w,e in zip(new,new[1:],edges))
        old=[prior(key,j*25) for j in range(len(new))]
        reference=tangent(points,end,62.5)
        def err(vals):
            errors=[abs(change(reference,i)-change(vals,i)) for i in range(4,len(vals)-4)]
            return round(statistics.fmean(errors),3),round(sorted(errors)[int(.95*len(errors))],3)
        before,after=err(old),err(new)
        print(key,station_a,station_b,len(new),'200m turn error deg mean/p95',before,after,
              'initial 0..500',new[:21:4],'end',new[-21::4])
        assert before[0]>after[0] and before[1]>after[1]
        for i in range(4,len(new)-4):
            rows.append([key,i*25,round(change(reference,i),3),round(change(old,i),3),round(change(new,i),3)])
        result.append('inline constexpr int '+name+'Angles[]={')
        for i in range(0,len(new),16):
            result.append('    '+','.join(str(round(1000*v)) for v in new[i:i+16])+',')
        result.append('};')
    output.write_text('\n'.join(result)+'\n')
    with audit.open('w',encoding='utf-8-sig',newline='') as f:
        csvw=csv.writer(f)
        csvw.writerow(['路線','中心位置 m','N02参考 200m方向変化 度','旧版 度','今回 度'])
        csvw.writerows(rows)
if __name__=='__main__':main(*map(Path,sys.argv[1:4]))
