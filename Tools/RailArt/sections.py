"""Formed carbodies. Millimetre offsets are tunable estimates, not OEM drawings.
Panel splits run through the exterior AND its beading. Exported doors have the
same local cross section as the body so they meet their jambs at every height.
"""
from math import sin,cos,pi,sqrt
from bisect import bisect_right

# z from rail top, half-width reduction from maximum width. Avoid an abrupt
# horizontal crease in the belt line by progressively changing the tangent.
SECTIONS={
    '113':[(0,.057),(1.052,.057),(1.086,.042),(1.167,.031),(1.396,.016),(1.66,.004),
           (1.829,0),(3.038,0),(3.193,.006),(3.26,.018),(3.336,.048),(3.42,.113),(3.68,.113)],
    'E217':[(0,.091),(.974,.091),(1.034,.082),(1.124,.068),(1.267,.051),(1.459,.028),
            (1.643,.012),(1.775,.002),(1.878,0),(2.996,0),(3.121,.003),(3.207,.009),
            (3.293,.024),(3.343,.043),(3.427,.087),(3.531,.091),(3.66,.091)],
    'E235':[(0,.129),(.962,.129),(1.062,.105),(1.176,.079),(1.305,.049),(1.476,.019),
            (1.615,.004),(1.722,0),(3.02,0),(3.16,.003),(3.251,.01),(3.316,.024),
            (3.383,.064),(3.462,.101),(3.62,.101)],
    'Green':[(0,.081),(.242,.071),(.328,.038),(.536,.006),(.688,0),
             (2.559,0),(3.286,.008),(3.47,.022),(3.6,.038),(3.813,.13),(4.1,.13)]
}
def profile(line,v):
    if v<=line[0][0]:return line[0][1]
    if v>=line[-1][0]:return line[-1][1]
    i=bisect_right(line,(v,float('inf')))
    a,q=line[i-1];b,w=line[i]
    return q+(w-q)*(v-a)/(b-a)
def split(poly,axis,edge):
    """Clip a convex panel at the actual frame stations, interpolating UV and baked AO."""
    left=[];right=[]
    p0=poly[-1];d0=p0[0][axis]-edge
    for p in poly:
        d=p[0][axis]-edge
        if (d < -1e-6 and d0 > 1e-6) or (d > 1e-6 and d0 < -1e-6):
            t=d0/(d0-d)
            def interp(a,b):return tuple(x+(y-x)*t for x,y in zip(a,b))
            point=(interp(p0[0],p[0]),interp(p0[1],p[1]),p0[2]+(p[2]-p0[2])*t)
            left.append(point);right.append(point)
        if d<=1e-6:left.append(p)
        if d>=-1e-6:right.append(p)
        d0=d;p0=p
    return [q for q in (left,right) if len(q)>=3]
def follow(m,start,line,width=None):
    """Bend plates laid on an upright wall onto the real slope of the side.

    line holds (height, inset) pairs. Faces are cut at each height first, or
    a door leaf that spans the waist would sink into the body there.
    """
    done=[]
    for part,pts,mat,tex,ao,smooth in m.data[start:]:
        polys=[[(tuple(p),tuple(t),a) for p,t,a in zip(pts,tex,ao)]]
        if max(abs(p[1]) for p in pts)>.65:
            for z,_ in line:
                polys=[piece for poly in polys for piece in split(poly,2,z)]
        for poly in polys:
            out=[]
            for (x,y,z),_,_ in poly:
                share=min(1.,abs(y)/width) if width else ramp(abs(y),.65,1.15)
                out.append((x,y-(1 if y>0 else -1)*profile(line,z)*share,z))
            done.append((part,out,mat,[p[1] for p in poly],[p[2] for p in poly],smooth))
    m.data[start:]=done
def ramp(v,a,b):
    t=max(0,min(1,(v-a)/(b-a)))
    return t*t*(3-2*t)
def y7_header(u,z):
    # Photo fit. Lift only the header towards the centreline of the cab.
    # Both faces of the reveal and the glass use the same projected curve.
    t=max(0.,min(1.,(abs(u)-.354)/.878))
    return (.207-.181*(.28*t+.72*t*t))*ramp(z,3.042,3.296)


def shape(m,d,leaf=False):
    series=d['series'];ymax=d['half'];end=d['bx'];cab=d['cab'] and not leaf
    old=series=='113';metro=series=='E235';slope=SECTIONS['Green' if d['dd'] else series]
    R=.018 if old else .052 if not metro else .039
    # The front cheek rolls in both plan and elevation. Retain the seat and
    # driver's table coordinates; do not move the coupler face or wheel centres.
    def form(p):
        x,y,z=p
        if leaf:return (x,y-profile(slope,z),z)
        if part=='rising windscreen':
            rise=y7_header(y,z)
            z+=rise
            x-=.137*rise
        q=abs(y)
        g=1 if y>=0 else -1
        f=ramp(q,.92,1.388)
        inset=profile(slope,z)*f
        dx=0
        if cab and metro and z>3.08:
            # Most of the blue upper return is in Face.outline already.
            # Applying the coach roof roll again pinches the outer corners.
            inset*=1.-ramp(x,end-.623,end-.216)*ramp(z,3.01,3.189)
        if cab and x>end-1.421:
            weight=ramp(x,end-1.412,end-.521)
            waist=max(0,1.788-z)
            roof=ramp(z,3.004,d['roof']+.082)
            if not old:
                # Keep the E217 gangway face planar below the windscreen.
                # The waist transition belongs on the side, not across the door.
                cheek=(q/1.473)**2 if metro else ramp(q,.422,1.478)
                lower=.085*(waist/.83)**2 if metro else (.015+.056*cheek)*min(.845,waist)
                dx-=weight*(R*cheek+roof*(.023 if metro else .047)+lower)
                if not metro:
                    # The shoulder rolls over the upper glass. At the lower
                    # mask the central door stands nearly upright. Apply this
                    # once to the glass, seals, lamps, lettering and skin.
                    dx+=weight*(.044*ramp(z,1.96,2.76)-.117*ramp(z,2.91,3.68))
                    inset+=weight*f*.026*ramp(z,2.664,3.524)
            else:
                dx-=weight*(R*(q/1.457)**2+roof*.061+.05*ramp(waist,.04,.815))
                inset+=weight*f*.043*ramp(z,2.886,3.39)
        return (x+dx,y-g*inset,z)
    original=m.data;m.data=[]
    ignore={'running gear','tightlock','hvac','recliners','box seats','long seats','stairwell and handrails',
            'luggage racks','cab bulkhead','current collector'}
    zcuts=[a for a,_ in slope[1:-1]] if m.lod==0 else ([1.28,1.74,3.16,3.34] if m.lod==1 else [1.67,3.22])
    if cab and not old and not metro and m.lod<2:
        zcuts=sorted(set(zcuts+[1.96,2.368,2.76,2.91,3.346]))
    ycuts=[-1.355,-1.268,-1.168,-1.017,-.828,-.621,-.355,0,.355,.621,.828,1.017,1.168,1.268,1.355]
    if m.lod:ycuts=ycuts[1::2] if m.lod==1 else [-1.,0,1.]
    for part,pts,mat,uv,ao,smooth in original:
        side=max(abs(pt[1]) for pt in pts)
        front=cab and max(pt[0] for pt in pts)>end-.7
        if not leaf and (part in ignore or part=='pilot' or (side<.88 and not front) or (not d['dd'] and max(pt[2] for pt in pts)<.863)):
            m.data.append((part,pts,mat,uv,ao,smooth));continue
        if front and not metro and mat in ('Display','lettering'):
            m.data.append((part,pts,mat,uv,ao,smooth));continue
        polys=[list(zip(pts,uv,ao))]
        # Non-convex profile end caps retain their edge correspondence.
        if (len(pts)<=4 or (front and part in ('pressed cab mask','windscreen','rising windscreen','route box','structure'))) and part not in ('underfloor','pilot'):
            for axis,cuts in ((2,zcuts),(1,ycuts if front else [])):
                low=min(p[axis] for p in pts);high=max(p[axis] for p in pts)
                for val in cuts:
                    if low+.001<val<high-.001:
                        polys=[r for q in polys for r in split(q,axis,val)]
        for q in polys:
            vs=[form(pt) for pt,_,_ in q]
            shade=[]
            for pt,_,a in q:
                z=pt[2]
                if part=='underfloor':a*=.57
                elif not d['dd'] and z<1.62 and part!='pilot':a*=.60+.4*ramp(z,.98,1.625)
                elif part=='side sheets' and z>2.958:a*=.955
                shade.append(a)
            curved=part in ('side sheets','pressed cab mask','windscreen','rising windscreen','roof') and len(pts)<=4
            m.data.append((part,vs,mat,[v for _,v,_ in q],shade,smooth or curved))
# Monolithic skirt with far more rounded outer corners than a pair of wedges.
def skirt(m,x,flat):
    m.part='pilot'
    paint='undercar' if flat else 'white'
    # Continuous dark set-back behind the fairing. Leave a recess for the tightlock.
    m.panel('x',(x-.438,0,.761),2.29,.622,.219,.074,'ink',.038,steps=8)
    for s in [-1,1]:
        # Interpolate between inner and outer curves as a loft, including the lip return.
        outside=[(0,.277),(.268,.277),(.586,.284),(.902,.31),(1.038,.332),(1.121,.366),(1.178,.427),
                 (1.225,.537),(1.261,.697),(1.291,.848),(1.298,.979),(1.297,1.046)]
        inner=[(0,.535),(.268,.532),(.55,.535),(.781,.548),(.863,.57),(.922,.603),(.966,.647),
               (.991,.732),(1.012,.816),(1.04,.914),(1.064,.984),(1.096,1.046)]
        if flat:
            inner=[(y*.972,z+(.12 if z<.708 else .0)) for y,z in inner]
        def pos(q,off):
            u,z=q
            return (x-(.117 if flat else .064)-off-.108*(u/1.299)**3-.047*((1.049-z)/.776)**2,u*s,z)
        loops=[]
        for o,i in zip(outside,inner):
            def point(t,dx):
                return pos((o[0]*(1-t)+i[0]*t,o[1]*(1-t)+i[1]*t),dx)
            loops.append([point(0,.43),point(0,.055),point(.012,.025),point(.047,.007),
                           point(.107,0),point(.921,0),point(.98,.008),point(1,.024),point(1,.33)])
        for a,b in zip(loops,loops[1:]):
            for j in range(8):
                p=[a[j],b[j],b[j+1],a[j+1]]
                m.face(p if s>0 else p[::-1],paint,ao=.943 if j<7 else .519,smooth=True)
        m.rod((x-.137,s*.727,.539),(x-.292,s*.835,1.073),.038,'frame',8)
        if not m.lod:
            m.panel('x',(x-.128,s*.789,.92),.302,.117,.018,.117,'frame')
            m.panel('x',(x-.057,s*.789,.919),.247,.084,.018,.031,'ink')
            m.box(x-.107,s*.696,.663,.047,.067,.133,'rubber')
            for u in [.612,.887,1.044]:
                m.rod(pos((u,.407),.022),pos((u,.407),-.003),.012,'frame',6)
    if not m.lod:
        m.box(x-.054,0,.411,.027,.011,.261,'alloy')
        # Retaining line in front of the skirt. A series of disconnected
        # stubs aliased into isolated black pixels at 720p.
        p=[]
        for i in range(17):
            t=i/16
            p.append((x-.098+.057*t,.998-t*.383,.842-.358*t-.139*sin(t*pi)))
        m.tube(p,.0115,'alloy',6)
        for pt in (p[0],p[-1]):
            m.rod((pt[0]-.117,pt[1],pt[2]),pt,.021,'frame',6)
