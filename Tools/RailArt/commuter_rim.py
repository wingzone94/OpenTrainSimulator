"""Shared E235-1000 blue fascia profile. Coordinates are design estimates
from the J-10 front three-quarter view. No vehicle-specific input image.
"""
from math import sin,cos,pi

HALF=1.397
SPRING=3.189
RIM=.071
STEPS=(0.,.012,RIM-.013,RIM)
LIP=(.0,.017,.021,.009)
def profiles(top,lod):
    """From the observer's right-hand sill to the left. The stainless roof,
    blue lip, glazing gasket and headboard are lofted through the same points.
    Use matching angles for the outer and inner return on either side.
    """
    n=(24,12,6)[lod]
    r=top-SPRING
    c=HALF-r
    def sample(sign,j,width):
        a=j*pi/(2*n)
        return sign*(c+(r-width)*cos(a)), SPRING+(r-width)*sin(a)
    curves=[]
    for pad in STEPS:
        left=[sample(-1,j,pad) for j in range(n+1)]
        right=[sample(1,j,pad) for j in range(n,-1,-1)]
        curves.append(left+[(c*j/6,top-pad) for j in range(-5,6)]+right)
    return curves

def moulding(f):
    m=f.m
    profiles_yz=profiles(f.z,m.lod)
    offsets=LIP
    # Separate shoulder, highlight and inside return. No overlaid paint plane.
    m.part='blue upper roll'
    for i in range(3):
        a,b=profiles_yz[i:i+2]
        def pt(q,t):return f.pos(q[0],q[1],t)
        for j in range(len(a)-1):
            m.face([pt(b[j],offsets[i+1]),pt(b[j+1],offsets[i+1]),
                    pt(a[j+1],offsets[i]),pt(a[j],offsets[i])],'azure',smooth=True)
    inner=profiles_yz[-1]
    m.part='route box'
    for i,((u,z),(v,w)) in enumerate(zip(inner,inner[1:])):
        pts=[f.pos(u,SPRING,LIP[-1]),f.pos(v,SPRING,LIP[-1]),f.pos(v,w,LIP[-1]),f.pos(u,z,LIP[-1])]
        if i==0:pts.pop()
        if i==len(inner)-2:pts.pop(2)
        m.face(pts,'ink',smooth=True)
    m.part='pressed cab mask'
    return profiles_yz[0]

def stiles(f):
    # Continue all four highlight rails to the lower tangent. Each cross
    # section matches the rolled band at the top. The old full-height flat
    # strip reflected the entire softbox on one side of the screen.
    m=f.m
    m.part='blue upper roll'
    count=(22,12,6)[m.lod]
    centre=1.015
    r=HALF-centre
    bottom=1.205
    for sign in (-1,1):
        runs=[]
        for pad,depth in zip(STEPS,LIP):
            seq=[f.pos(sign*(HALF-pad),h,depth) for h in (SPRING,3.032,2.486,2.062,1.96)]
            seq.append(f.pos(sign*(HALF-pad),bottom+r,depth+.008))
            for j in range(1,count+1):
                a=j*pi/(2*count)
                seq.append(f.pos(sign*(centre+(r-pad)*cos(a)),bottom+r-(r-pad)*sin(a),depth+.008))
            for q in (.84,.52,.466,.407):
                seq.append(f.pos(sign*q,bottom+pad,depth+.008))
            runs.append(seq)
        for a,b in zip(runs,runs[1:]):
            for j in range(len(a)-1):
                pts=[a[j],b[j],b[j+1],a[j+1]]
                m.face(pts if sign==1 else pts[::-1],'azure',smooth=True)
        # The turn around the coupler cut-out has a thin inset return.
        lip=runs[0]
        for a,b in zip(lip[5:],lip[6:]):
            pts=[a,b,(b[0]-.024,b[1],b[2]),(a[0]-.024,a[1],a[2])]
            m.face(pts if sign>0 else pts[::-1],'azure')
    m.part='pressed cab mask'
