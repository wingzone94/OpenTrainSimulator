"""Small local minimap polylines in metres, from navigation_crossings.py."""
import sys,math,json
from pathlib import Path
from generate_alignment import OUT

def simplify(track,threshold=1.45):
    a,x,y=track[0]
    b,u,v=track[-1]
    error=i=0
    for n,(m,r,s) in enumerate(track[1:-1],1):
        t=(m-a)/(b-a)
        d=math.hypot(r-x-(u-x)*t,s-y-(v-y)*t)
        if d>error:error=d;i=n
    if error<threshold:return [track[0],track[-1]]
    return simplify(track[:i+1])[:-1]+simplify(track[i:])

def main():
    segs=json.loads(Path(sys.argv[1]).read_text())
    out=['// Derived by Tools/Routes/navigation_trace.py from MLIT N02-25 (CC BY 4.0).',
         '// See docs/Navigation.md for the edit history and local scale. Map use only.']
    for name,key in [('FukuiLine','hp'),('SagamiLine','so')]:
        pieces=segs[key][2]
        x,y=pieces[0][2]
        points=[(0.,0.,0.)]
        e=n=0.
        for a,b,p,q in pieces:
            assert abs(points[-1][0]-a)<.01 and b>a
            e+=(q[0]-p[0])*111317*math.cos(math.radians((q[1]+p[1])*.5))
            n+=(q[1]-p[1])*110958
            points.append((b,e,n))
        out.append('inline constexpr TrackMark '+name+'[]={')
        keep=simplify(points)
        for m,e,n in keep:out.append('    {%.1f,%.1f,%.1f},'%(m,e,n))
        out.append('};')
        print(name,len(points),len(keep))
    (OUT/'RegionalMapData.inl').write_text('\n'.join(out)+'\n')
if __name__=='__main__':main()
