"""A volcano on the horizon, in units of 100 m, sea level at z=0.

The section follows the published heights of Mt Fuji (GSI elevation tiles read
along the southern and eastern flanks). FOTWorld scales it to the true angular
size from the train; see Drive/Peaks.h. Snow and slope are separate meshes.
"""
from mesh import Mesh,setup,save,pi,sin,cos
import random
SECTION=((0.,35.6),(2.,35.9),(3.4,37.4),(5.,36.2),(10.,32.4),(15.,29.1),(20.,26.2),(30.,21.3),(45.,16.2),(60.,12.8),
         (80.,9.4),(105.,6.0),(135.,3.2),(170.,.9))
N=128
def height(r):
    for (a,p),(b,q) in zip(SECTION,SECTION[1:]):
        if r<=b:return p+(q-p)*(r-a)/(b-a)
    return SECTION[-1][1]
def generate():
    setup();rnd=random.Random(3776)
    waves=[(k,rnd.uniform(0,6.28),rnd.uniform(.5,1.)) for k in (5,9,14,23,31,43)]
    def furrow(a):return sum(w*sin(k*a+p) for k,p,w in waves)/len(waves)
    snow=[24.2+2.6*furrow(2*pi*i/N)+rnd.uniform(-1.1,1.1) for i in range(N)]
    def radius(z):
        lo,hi=5.,170.
        for _ in range(40):
            m=(lo+hi)/2;lo,hi=(m,hi) if height(m)>z else (lo,m)
        return lo
    line=[radius(z) for z in snow]
    def point(i,r):
        a=2*pi*(i%N)/N;deep=.55*furrow(a)*max(0.,min(1.,(r-4.)/14.))*max(.2,1-r/150.)
        rim=.5*sin(3*a+1.1)*(1. if 2.5<r<6. else 0.) # the crater rim is uneven
        return (r*cos(a),r*sin(a),height(r)+deep+rim)
    def rings(name,kind,radii):
        m=Mesh(name)
        for low,high in zip(radii,radii[1:]):
            for i in range(N):
                j=(i+1)%N
                q=[point(i,high[i]),point(j,high[j]),point(j,low[j]),point(i,low[i])]
                if min(high[i]-low[i],high[j]-low[j])<1e-3:continue
                m.face(q,kind,smooth=True)
        m.build()
    rings('LandPeakCap','white',[[t]*N for t in (.4,2.,3.4,5.)]+[[5+(r-5)*t for r in line] for t in (.2,.4,.6,.8,1.)])
    rings('LandPeakFoot','hedge',[line]+[[r+(170-r)*t for r in line] for t in (.05,.12,.2,.3,.42,.56,.72,.86,1.)])
    save('Peaks')
