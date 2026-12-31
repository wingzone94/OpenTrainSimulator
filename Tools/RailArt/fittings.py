"""Formed sheets, apertures, frames and hardware shared across vehicle families.
Distances are metres. A +x normal is the cab end, +y is the right-hand bodyside.
"""
from mesh import Mesh, rounded, pi, sin, cos, sqrt, hypot

def plane(m,axis,sign,origin,points,mat,ao=1.,skew=0.,mirror=False):
    x,y,z=origin
    def p(u,v):
        if axis=='x':return (x+skew*v,y+u,z+v)
        if axis=='y':return (x+u,y+skew*v,z+v)
        return (x+u,y+v,z)
    pts=points[:] if (sign>0) != (axis=='y') else points[::-1]
    a=min(u for u,v in pts);b=min(v for u,v in pts)
    w=max(.000001,max(u-a for u,v in pts));h=max(.000001,max(v-b for u,v in pts))
    m.face([p(u,v) for u,v in pts],mat,[((1-(u-a)/w if mirror else (u-a)/w),(v-b)/h) for u,v in pts],ao)

def skin(m,axis,sign,c,w,h,mat,r=0.,skew=0.,ao=1.,n=None,mirror=False):
    if min(w,h)<.0001:return
    plane(m,axis,sign,c,rounded(w,h,r,n or [4,2,1][m.lod]),mat,ao,skew,mirror)

def ring(m,axis,sg,c,w,h,r,edge,depth,mat,skew=0.,ao=1.,n=None,square=False):
    """Draw a frame, never cap the opening. Outer edge can start from a square hole."""
    if min(w,h)<=2*edge:return
    n=n or [4,2,1][m.lod]
    x,y,z=c
    def pt(u,v,d):
        if axis=='x':return (x+sg*d+skew*v,y+u,z+v)
        if axis=='y':return (x+u,y+sg*d+skew*v,z+v)
        return (x+u,y+v,z+sg*d)
    ext=rounded(w,h,.00006 if square else max(r,.00006),n)
    inn=rounded(w-edge*2,h-edge*2,max(r-edge,.00006),n)
    for j in range(len(ext)):
        k=(j+1)%len(ext)
        pts=[pt(*ext[j],0.),pt(*ext[k],0.),pt(*inn[k],depth),pt(*inn[j],depth)]
        m.face(pts if (sg>0)!=(axis=='y') else pts[::-1],mat,ao=ao)

def pane(m,axis,sg,c,w,h,r=.075,arch=False,divider=0,trim='trim',skew=0.,deep=.056):
    """Recessed glass in a real opening. Visibility and opaque proxies vary with LOD."""
    x,y,z=c
    def off(d):return (x+sg*d,y,z) if axis=='x' else (x,y+sg*d,z)
    if m.lod>=2:
        skin(m,axis,sg,c,w,h,'cabglass' if arch else 'glass',skew=skew)
        return
    bead=min(.017,w*.045,h*.045)
    lip=min(.028,w*.052,h*.052)
    if m.lod==0:
        ring(m,axis,sg,c,w,h,r,bead,.009,trim,skew,square=True)
        ring(m,axis,sg,off(.009),w-2*bead,h-2*bead,r-bead,lip,-deep*.58,'rubber',skew)
        ring(m,axis,-sg,off(-deep),w,h,r,bead+lip,.009+deep*.42,'frame',skew,square=True)
    else:
        ring(m,axis,sg,c,w,h,r,bead+lip,.003,'rubber',skew,n=1,square=True)
    inset=bead+lip
    skin(m,axis,sg,off(.009-deep*.58 if not m.lod else .003),w-2*inset,h-2*inset,
         'Glass' if not m.lod else ('cabglass' if arch else 'glass'),max(0.,r-inset),skew)
    if divider and not m.lod:
        q=off(-deep*.22)
        if divider&1:
            m.panel(axis,q,.028,h-.04,0.,.031,'alloy',skew=skew)
        if divider&2:
            m.panel(axis,q,w-.04,.031,0.,.032,'trim',skew=skew)

def light(m,x,y,z,r,material,depth=.027,skew=0.):
    disc=m.lod==0
    if disc:
        m.panel('x',(x,y,z),r*2.29,r*2.29,r*1.13,depth,'ink',.006,skew=skew,steps=5)
        ring(m,'x',1,(x+depth*.51,y,z),r*2.14,r*2.14,r*1.07,r*.19,.009,'trim',skew, n=6)
    skin(m,'x',1,(x+depth*.51+.009,y,z),r*1.82,r*1.82,material,r*.90,skew=skew,n=6 if disc else 2)
    if disc and material!='led':
        skin(m,'x',1,(x+depth*.51+.011,y-r*.26,z+r*.24),r*.42,r*.25,'white',r*.115,skew)

def cable(m,a,b,c,r,mat,count=8,n=6):
    def p(t):return tuple((1-t)**2*i+2*(1-t)*t*j+t*t*k for i,j,k in zip(a,b,c))
    m.tube([p(j/count) for j in range(count+1)],r,mat,n)

def bogie(m,x,axle=2.1,rad=.43,modern=False,gauge=1.067):
    offset=.5*(gauge-1.067)
    start=len(m.data)
    m.part='running gear'
    if m.lod==2:
        m.box(x,0,.59,3.02,2.04,.84,'undercar',.64)
        return
    for e in [-1,1]:
        a=x+e*axle*.5
        m.rod((a,-.78,rad),(a,.78,rad),.092,'undercar',8)
        for sg in [-1,1]:
            # Gauge to inner face 533.5 mm. Conical tread bands are centred on each railhead.
            m.rod((a,sg*.503,rad),(a,sg*.638,rad),rad,'frame',24 if not m.lod else 10,.83)
            if not m.lod:
                m.rod((a,sg*.504,rad),(a,sg*.525,rad),rad+.024,'undercar',22,.87)
                m.rod((a,sg*.638,rad),(a,sg*.657,rad),rad-.053,'undercar',20,.67)
                m.rod((a,sg*.65,rad),(a,sg*.814,rad),.148,'alloy',12,.45)
                m.rod((a,sg*.946,rad),(a,sg*.991,rad),.138,'frame',12,.72)
                m.rod((a,sg*.991,rad),(a,sg*1.002,rad),.102,'alloy',16,.62)
                m.rod((a,sg*1.002,rad),(a,sg*1.009,rad),.058,'undercar',14,.74)
                m.rod((a,sg*1.009,rad),(a,sg*1.014,rad),.045,'frame',14,.89)
                for j in range(5):
                    theta=pi*2*j/5
                    m.rod((a+.081*cos(theta),sg*1.002,rad+.081*sin(theta)),
                          (a+.081*cos(theta),sg*1.019,rad+.081*sin(theta)),.014,'frame',5)
                m.tube([(a+e*.08,sg*.71,.67),(a+e*.35,sg*.72,.62),
                        (a+e*.455,sg*.71,.40),(a+e*.38,sg*.72,.23)],.059,'frame',6)
                for j in range(4):
                    m.rod((a-e*.18,sg*.819,.616+j*.05),(a-e*.18,sg*.819,.644+j*.05),
                          .131,'frame',8,.62)
    for s in [-1,1]:
        m.prism('y',s*.752,s*.936,[(x+u,v) for u,v in [
            (-1.23,.33),(-.93,.33),(-.73,.446),(-.44,.403),(.44,.403),(.73,.446),
            (.94,.33),(1.23,.33),(1.23,.56),(1.08,.65),(.65,.68),(.46,.73),(-.46,.73),
            (-.65,.68),(-1.08,.65),(-1.23,.56)]],'undercar',.89)
        m.rod((x,s*.823,.68),(x,s*.823,.92),.284,'rubber',10,.65)
        if not m.lod:
            for zz in [.68,.77,.86,.92]:
                m.rod((x,s*.823,zz),(x,s*.823,zz+.028),.29,'frame',12,.8)
            m.box(x,s*.926,.55,.71,.165,.19,'frame',.83)
            m.tube([(x-.74,s*.954,.595),(x-.52,s*1.006,.694),(x+.31,s*1.04,.694),(x+.58,s*.953,.60)],.031,'alloy',6)
            for e in [-1,1]:
                m.rod((x+e*.54,s*.99,.40),(x+e*.86,s*.928,.758),.047,'rubber',8)
                m.rod((x+e*.54,s*.99,.40),(x+e*.67,s*.965,.544),.068,'frame',8)
            if not modern:
                for j in [-1,1]:
                    m.rod((x+j*.222,s*.96,.355),(x+j*.222,s*.96,.64),.126,'undercar',8)
                    for i in range(5):
                        m.rod((x+j*.222,s*.96,.38+i*.053),(x+j*.222,s*.96,.404+i*.053),.143,'frame',8)

    if offset:
        # Translate each sideframe and wheel outward. Keep disc diameter,
        # bearing width and thickness unchanged. Extend only the axle.
        def remap(points):
            return [(lx,ly+(offset if ly>0 else -offset if ly<0 else 0),lz) for lx,ly,lz in points]
        m.data[start:]=[(part,remap(pts),mat,u,a,sm) for part,pts,mat,u,a,sm in m.data[start:]]

def coupler(m,x,sg=1,front=False):
    m.part='tightlock'
    m.box(x-sg*.40,0,.87,.565,.305,.23,'ink')
    m.box(x-sg*.114,0,.885,.22,.364,.232,'undercar')
    if m.lod:return
    m.panel('x',(x-sg*.046,0,.897),.435,.277,.04,.073,'frame',.012)
    m.panel('x',(x-sg*.019,sg*.085,.897),.137,.160,.02,.035,'undercar',.005)
    skin(m,'x',sg,(x-sg*.008,-sg*.083,.897),.130,.120,'ink',.023)
    m.box(x-sg*.158,0,.665,.241,.42,.142,'rubber')
    m.panel('x',(x-sg*.039,0,.668),.391,.121,.014,.017,'grille')
    if front:
        for side in [-1,1]:
            cable(m,(x-sg*.535,side*.409,1.126),(x-sg*.238,side*.418,.21),
                  (x-sg*.15,side*.179,.677),.023,'rubber')
            m.box(x-sg*.431,side*.344,.64,.213,.114,.15,'frame')

