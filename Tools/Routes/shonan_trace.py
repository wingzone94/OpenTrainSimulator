"""Lines of the Shonan Liner and the limited express Shonan, laid together from
tracks surveyed before (NavigationAxis.inl, FujisawaAxis.inl): nothing new is
traced. Usage: shonan_trace.py FOLDER   writes trace-ln, -lt and -lb.json

ln  Shinjuku to Odawara by the freight line, beside the Tokaido Line's
lt  Tokyo to Odawara by the Tokaido Line
lb  Tokyo, underground platforms of the Sobu Line, to Odawara by the freight line
"""
import json,math,re,sys
from pathlib import Path
here=Path(__file__).resolve().parent;D=here.parents[1]/'Source/OTGame/Private/Drive'
sys.path.insert(0,str(here))
from city_tables import stations
axis=(D/'NavigationAxis.inl').read_text()
knots=re.findall(r'^    \{([-\d.]+),([-\d.]+),([-\d.]+)\},$',axis,re.M)
def geo(x,y):
    n=16384*256;return (x/n*360-180,math.degrees(math.atan(math.sinh(math.pi*(1-2*y/n)))))
def track(k):
    a,b=map(int,re.search(r'\{"%s",(\d+),(\d+)\}'%k,axis).groups());return [(float(m),*geo(float(x),float(y))) for m,x,y in knots[a:b]]
def dist(a,b):return 111195*math.hypot((a[0]-b[0])*math.cos(math.radians(a[1])),a[1]-b[1])
fj=[(float(m),*geo(float(x),float(y))) for m,x,y in re.findall(r'\{([\d.]+),([-\d.]+),([-\d.]+)\}',(D/'FujisawaAxis.inl').read_text())]
ta=[p for p in track('ta') if p[0]<=83900]
def join(*parts):
    out=[]
    for shift,part in parts:out+=[(m+shift,x,y) for m,x,y in part if not out or m+shift>out[-1][0]+4]
    return out
ln=join((0,[p for p in fj if p[0]<=55500]),(55500-51100,[p for p in ta if p[0]>51100]))
def under():
    """Tokyo to Nishi-Oi by the Yokosuka Line, in published kilometres from Tokyo."""
    out=[]
    for n,at,span in(('e_10b',0.,1900.),('e_10a',1900.,4900.),('e_09d',6800.,3600.)):
        t=track(n);L=t[-1][0];out+=[(at+(L-m)*span/L,x,y) for m,x,y in t[::-1]]
    return out
lb=join((0,under()),(-1100,[p for p in ln if p[0]>11500]))
if __name__=='__main__':
    B=Path(sys.argv[1])
    if '--edges' in sys.argv:
        for n in re.findall(r'\{"(e_\d+\w?)",',axis):
            t=track(n);print(n,[round(v,4) for v in t[0]],[round(v,4) for v in t[-1]])
        raise SystemExit
    def write(key,pts):
        t=stations(key);km=[p[0]/1000 for p in pts];marks=[]
        for n,_,k,_ in t:marks.append((n,min(range(len(km)),key=lambda i:abs(km[i]-k)),k))
        assert abs(km[-1]-t[-1][2])<.05,(key,km[-1],t[-1])
        gap=max(dist(a[1:],b[1:]) for a,b in zip(pts,pts[1:]));print(key,len(pts),'points',km[-1],'km, widest gap',round(gap))
        (B/f'trace-{key}.json').write_text(json.dumps(dict(line=[p[1:] for p in pts],km=km,stations=marks),ensure_ascii=False))
    write('ln',ln);write('lt',ta);write('lb',lb)
