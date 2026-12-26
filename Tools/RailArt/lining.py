"""Cast concrete tunnel lining: form seams, tie holes, soot, damp and repairs.

The shade repeats with the length of the tile, so neighbouring tiles meet
without a step. Shade is carried by the vertices; only seams, holes and marks
are geometry, and they are left out of the far levels of detail.
"""
from math import cos,hypot,pi,sin

def noise(x,length,seed):
    """Smooth, periodic along the tile, about -1 to 1."""
    t=2*pi*x/length
    return (.5*sin(t+seed*1.7)+.3*sin(3*t+seed*4.1)+.2*sin(7*t+seed*2.3))

def shade(x,y,z,length,top,base,span):
    """Light for one point. Low walls catch the lamps, soot gathers above the
    wire."""
    h=max(0.,min(1.,z/top))
    v=base+span*(.55-.75*h*h)+span*.28*noise(x,length,1 if y<0 else 2)+span*.16*noise(x+z*1.9,length,5)
    return max(.10,min(.95,v))

def trails(m,arc,inward,lit,length,streaks,mat):
    """Water marks: each runs down from a joint, dark in the middle and gone at
    its edges, where it takes the shade of the wall behind it."""
    m.part='water marks'
    for at,side,reach,depth,wide in streaks:
        run=[p for p in arc if (p[0]<0)==(side<0) and p[1]<=reach]
        run.sort(key=lambda p:-p[1])
        for k,(p,q) in enumerate(zip(run,run[1:])):
            def row(c,t):
                w=wide*(.35+.65*t)*(1+.3*sin(t*9+at)); o=inward(c,.007)
                xs=[max(0.,min(length,at+f*w)) for f in (-1,-.35,.35,1)]
                dark=1-depth*min(1.,t*3.5+.15)*(1-.35*t)
                return [((x,*o),lit(x,c)*(dark if 0<f<3 else 1.)) for f,x in enumerate(xs)]
            a,b=row(p,k/(len(run)-1)),row(q,(k+1)/(len(run)-1))
            for i in range(3):
                quad=[b[i],b[i+1],a[i+1],a[i]]
                if arc.index(q)<arc.index(p):quad=quad[::-1]
                if abs(b[i][0][0]-b[i+1][0][0])>1e-4:
                    # Same winding as the lining: (a,q),(b,q),(b,p),(a,p) along the arc.
                    m.face([v for v,_ in quad],mat,ao=[c for _,c in quad],smooth=True)

def dress(m,arc,length,mat,base,span,streaks,cast,holes=True,repairs=(),damp=()):
    """arc: points (y,z) of the lining in order, faces toward the track.
    cast: positions of the ring joints along x."""
    top=max(z for y,z in arc)
    steps=[20,6,1][m.lod]
    xs=[length*i/steps for i in range(steps+1)]
    lit=lambda x,p:shade(x,p[0],p[1],length,top,base,span)
    m.part='cast lining'
    for p,q in zip(arc,arc[1:]):
        for a,b in zip(xs,xs[1:]):
            m.face([(a,*q),(b,*q),(b,*p),(a,*p)],mat,ao=[lit(a,q),lit(b,q),lit(b,p),lit(a,p)],smooth=True)
    if m.lod==2:return
    cy=sum(y for y,z in arc)/len(arc);cz=top*.45
    def inward(p,d):
        u,v=cy-p[0],cz-p[1];r=hypot(u,v) or 1.
        return p[0]+u/r*d,p[1]+v/r*d
    m.part='joints between casts'
    for x in cast:
        for p,q in zip(arc,arc[1:]):
            a,b=inward(p,.012),inward(q,.012)
            m.face([(x-.022,*b),(x+.022,*b),(x+.022,*a),(x-.022,*a)],mat,ao=base*.42)
    if m.lod:return
    trails(m,arc,inward,lit,length,streaks,mat)
    m.part='form board seams'
    board=[(p,q) for i,(p,q) in enumerate(zip(arc,arc[1:])) if i%3==1]
    for p,q in board:
        a,b=inward(p,.009),inward((p[0]+(q[0]-p[0])*.05,p[1]+(q[1]-p[1])*.05),.009)
        for i in range(steps):
            m.face([(xs[i],*b),(xs[i+1],*b),(xs[i+1],*a),(xs[i],*a)],mat,ao=base*.62)
    if holes:
        m.part='tie holes'
        for k,(p,q) in enumerate(board):
            c=((p[0]+q[0])/2,(p[1]+q[1])/2)
            if c[1]>top*.86 or c[1]<.9:continue
            u,v=q[0]-p[0],q[1]-p[1];r=hypot(u,v);u/=r;v/=r
            o=inward(c,.011)
            for i in range(int(length/1.25)):
                x=.625+i*1.25
                ring=[(x+.036*cos(j*pi/3),o[0]+u*.036*sin(j*pi/3),o[1]+v*.036*sin(j*pi/3)) for j in range(6)]
                m.face(ring[::-1],mat,ao=base*.34)
    m.part='repairs and lime'
    def patch(x,i,w,share,kind,light):
        p,q=arc[i],arc[i+1]
        a=inward((p[0]+(q[0]-p[0])*share[0],p[1]+(q[1]-p[1])*share[0]),.010)
        b=inward((p[0]+(q[0]-p[0])*share[1],p[1]+(q[1]-p[1])*share[1]),.010)
        m.face([(x-w/2,*b),(x+w/2,*b),(x+w/2,*a),(x-w/2,*a)],kind,ao=light)
    for x,i,w in repairs:patch(x,i,w,(.12,.9),mat,base+span*.42)
    for x,i,w in damp:patch(x,i,w,(0.,1.),'render',base*.72)

def segments(m,point,n,length,joints,keep):
    """Shield tunnel: rings of bolted segments, each ring turned against the
    last. point(x,j,inset) gives the lining, j running round the circle."""
    steps=[10,4,1][m.lod]
    top=point(0,n/4)[2]
    def lit(x,j):
        _,y,z=point(x,j)
        return .80*shade(x,y,z,length,top,.86,.30)
    m.part='circular lining'
    for j in range(n):
        if not keep(j+.5):continue
        for i in range(steps):
            a,b=length*i/steps,length*(i+1)/steps
            m.face([point(a,j),point(b,j),point(b,j+1),point(a,j+1)],'concrete',ao=[lit(a,j),lit(b,j),lit(b,j+1),lit(a,j+1)],smooth=True)
    if m.lod==2:return
    for x in joints if not m.lod else joints[:1]:
        for j in range(n):
            if keep(j+.5):
                m.face([point(x,j,.018),point(x+.034,j,.018),point(x+.034,j+1,.018),point(x,j+1,.018)],'concrete',ao=.24)
    if m.lod:return
    arc=[point(0,j)[1:] for j in range(n-n//4,-n//4,-1) if keep(j)] # from the left foot over the top
    low=[p for p in arc if p[1]>.9]
    trails(m,low,lambda p,d:(p[0]*(1-d/3.23),point(0,n/2)[2]+(p[1]-point(0,n/2)[2])*(1-d/3.23)),
        lambda x,p:.80*shade(x,p[0],p[1],length,top,.86,.30),length,
        [(joints[1],-1,4.4,.62,.28),(joints[3],1,5.1,.7,.34),(joints[0]+.3,1,3.3,.45,.2),(joints[4],-1,3.6,.5,.22)],'concrete')
    for k,(a,b) in enumerate(zip(joints,joints[1:]+[joints[0]+length])):
        for q in range(6):
            j=q*n/6+(n/12 if k%2 else 0)+1.1
            if not keep(j):continue
            w=.012*n/6.2832 # about 4 cm on the circle
            for c,d in ([(a+.034,b)] if b<=length else [(a+.034,length),(0,b-length)]):
                m.part='joint in the ring'
                m.face([point(c,j,.014),point(d,j,.014),point(d,j+w,.014),point(c,j+w,.014)],'concrete',ao=.26)
            m.part='bolt pockets'
            for side in (-1,1):
                for f in (.28,.72):
                    x=(a+(b-a)*f)%length;h=j+side*w*5
                    if x<.2 or x>length-.2 or not keep(h):continue
                    m.face([point(x-.09,h,.013),point(x+.09,h,.013),point(x+.09,h+w*2,.013),point(x-.09,h+w*2,.013)],'concrete',ao=.2)
