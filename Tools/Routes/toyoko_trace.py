"""The Toyoko Line until 30 January 2004: Shibuya to Sakuragicho.

No survey of today holds the closed section. As far as Tammachi the old ground
line is laid over the tunnel that took its place; from Yokohama it stood on a
viaduct along the west side of the Negishi Line, whose surveyed track is moved
aside here. Shibuya's old platforms stood some 100 m from the tunnel's end.
All of this is an estimate; the old Takashimacho station checks the offset.
Usage: toyoko_trace.py FOLDER   (needs trace-tq.json) writes trace-qs.json
"""
import json,math,sys
from pathlib import Path
import shonan_trace as N
from city_tables import stations
SIDE=11. # metres right of the Negishi Line's track, going south
def main(B):
    q=json.loads((B/'trace-tq.json').read_text());here=[(k,*p) for k,p in zip(q['km'],q['line']) if k<=23.35]
    kt=N.track('kt');table={n:k for n,_,k,_ in stations('kt')}
    side=[]
    for (m,x,y),(n,u,v) in zip(kt,kt[1:]):
        k=math.cos(math.radians(y));dx,dy=(u-x)*k,v-y;l=math.hypot(dx,dy)
        if l:side.append((m/1000,x+dy/l*SIDE/111195/k,y-dx/l*SIDE/111195))
    a,b=table['横浜'],table['桜木町'];old=[p for p in side if a-.36<=p[0]<=b+.02]
    f=lambda m:24.2+(m-a)*(26.3-24.2)/(b-a)
    line=here+[(f(m),x,y) for m,x,y in old ]
    # Down from Tammachi in one easy curve to the side of the Negishi Line.
    p,q=here[-1],line[len(here)];n=16;w=q[0]-p[0]
    s0=[(here[-1][i]-here[-6][i])/(here[-1][0]-here[-6][0])*w for i in(1,2)];i1=[r for r in line[len(here):]][:4]
    s1=[(i1[-1][i]-i1[0][i])/(i1[-1][0]-i1[0][0])*w for i in(1,2)]
    ease=[]
    for j in range(1,n):
        t=j/n;h=(2*t**3-3*t*t+1,t**3-2*t*t+t,-2*t**3+3*t*t,t**3-t*t)
        ease.append((p[0]+w*t,*(h[0]*p[i+1]+h[1]*s0[i]+h[2]*q[i+1]+h[3]*s1[i] for i in(0,1))))
    line=here+ease+line[len(here):]
    out=[line[0]]
    for r in line[1:]:
        if r[0]>out[-1][0]+.004:out.append(r)
    out[-1]=(26.3,*out[-1][1:]);at=(139.622917,35.46056)
    d,m=min((N.dist(p[1:],at),p[0]) for p in out);print('Takashimacho',round(d),'m off at km',round(m,2))
    print('from Tammachi to Yokohama',round(sum(N.dist(u[1:],v[1:]) for u,v in zip(out,out[1:]) if 23.3<=u[0]<=24.2)),'m')
    rows=stations('qs')
    (B/'trace-qs.json').write_text(json.dumps(dict(stations=[(n,min(range(len(out)),key=lambda i:abs(out[i][0]-k)),k) for n,_,k,_ in rows],km=[p[0] for p in out],line=[list(p[1:]) for p in out])))
    print('qs',len(rows),'stations',len(out),'points')
if __name__=='__main__':main(Path(sys.argv[1]))
