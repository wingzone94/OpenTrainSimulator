"""Kawagoe E233-7000, vehicle body and fittings in local metres.

The front and middle shell lengths, width, coupling pitch and nominal floor
height follow J-TREC Technical Review 2. Apertures, radii and paint remain
estimates. Hardware is placed in three dimensions. No sample photographs
are applied to the mesh. X faces the cab and Z is height above rail.
"""
from math import sin,cos,pi,sqrt
from pathlib import Path
from functools import lru_cache
import east_sections
import json

# All surfaces use the shared ORM, normal map and base swatches. Vertex
# colour tints distinguish the cool stainless finish from the jade livery.
TINT={
 'cast':('metal',(.212,.196,.173)),
 'sideGlass':('glass',(.642,.987,.742)), 'shadeGlass':('glass',(.334,.608,.462)),
 'notice':('white',(.76,.862,.781)), 'etched':('metal',(.366,.576,.558)),
 'jade':('turq',(.14,.956,.572)), 'jadeEdge':('turq',(.017,.722,.368)),
 'blueglass':('glass',(.38,.788,1.)), 'skyglass':('cabglass',(.52,.889,1.)),
 'blackglass':('cabglass',(.27,.32,.415)), 'gasket':('ink',(.55,.53,.56)),
 'polish':('trim',(.86,.947,1.)), 'inox':('trim',(.637,.688,.744)),
 'dull':('trim',(.559,.615,.675)), 'matte':('alloy',(.71,.822,.932)),
 'fibreglass':('white',(1.,.998,.987)), 'skirt':('white',(.786,.775,.695)),
 'ledwhite':('lamp',(.87,.99,1.)), 'marker':('pilot',(.796,.965,1.)),
 'reflection':('metal',(.16,.312,.433)), 'seam':('frame',(.612,.69,.76)),
 'hollow':('ink',(.25,.24,.21)), 'umber':('undercar',(.73,.652,.598))
}
def portals(cab):
    return (-7.41,-2.47,2.47,6.08) if cab else (-7.41,-2.47,2.47,7.41)

def blend(samples,z):
    for (a,v),(b,w) in zip(samples,samples[1:]):
        if z<=b:return v+(w-v)*max(0.,(z-a)/(b-a))
    return samples[-1][1]
def rounded(w,h,r=0.,n=3):
    a=w/2;b=h/2;r=min(r,a*.999,b*.999)
    if r<.00001:return [(-a,-b),(a,-b),(a,b),(-a,b)]
    return [(x+r*cos((i+j/n)*pi/2),y+r*sin((i+j/n)*pi/2))
            for i,(x,y) in enumerate(((a-r,b-r),(-a+r,b-r),(-a+r,-b+r),(a-r,-b+r)))
            for j in range(n+1)]
def ring(m,u,v,key,ao=1.,soft=False):
    for j in range(len(u)):
        k=(j+1)%len(u)
        m.q((u[j],u[k],v[k],v[j]),key,ao,soft)
def cross(a,b):
    return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):
    n=sqrt(sum(x*x for x in a))
    return tuple(x/n for x in a)
@lru_cache(maxsize=1)
def lettering():
    return json.loads(Path(__file__).with_name('saikyo_led.json').read_text(encoding='utf-8'))
def coach_uv(points):
    """Continuous UVs across a formed nose. Only the outer edge of each
    palette swatch has contact shadows: it is not a seam between facets."""
    p=points[0]
    n=cross(tuple(q-t for q,t in zip(points[1],p)),tuple(q-t for q,t in zip(points[-1],p)))
    axis=max(range(3),key=lambda i:abs(n[i]))
    a,b=((1,2),(0,2),(0,1))[axis]
    u0=min(v[a] for v in points); v0=min(v[b] for v in points)
    du=max(1.e-5,max(v[a] for v in points)-u0)
    dv=max(1.e-5,max(v[b] for v in points)-v0)
    if min(v[0] for v in points)>9.1:
        # Keep small screws/letters away from mip bleed and avoid collapsed
        # half-float UVs. Larger panels sample one region across the cap.
        if axis==0 and min(du,dv)>.026 and du*dv>.003:
            return [(.5+.218*y,.19+.17*z) for x,y,z in points]
        return [(.27+.46*(v[a]-u0)/du,.27+.46*(v[b]-v0)/dv) for v in points]
    return [((v[a]-u0)/du,(v[b]-v0)/dv) for v in points]

class Body:
    def __init__(self,role,lod):
        self.role=role
        self.cab=role!='Coach'
        self.front=role=='Front'
        self.lod=lod
        self.fine=lod==0
        self.near=lod<2
        self.part='roll formed stainless panels'
        self.faces=[]
        self.tip=9.82 if self.cab else 9.75
        self.b=9.286 if self.cab else 9.75
        self.a=-9.75
        self.doors=portals(self.cab)
        self.build()
    def q(self,P,key,ao=1.,soft=False):
        self.faces.append((self.part,P,key,ao,soft))
    def box(self,x,y,z,w,d,h,mat,ao=1.):
        p=[(x+i*w/2,y+j*d/2,z-h/2) for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))]
        t=[(a,b,c+h) for a,b,c in p]
        self.q(p[::-1],mat,ao*.76)
        self.q(t,mat,ao)
        ring(self,p,t,mat,ao*.926)
    def rod(self,a,b,r,mat,n=6):
        v=unit(tuple(y-x for x,y in zip(a,b)))
        u=unit(cross(v,(0,0,1) if abs(v[2])<.97 else (0,1,0)))
        w=cross(v,u)
        def loop(p):
            return [tuple(p[i]+r*(cos(t*2*pi/n)*u[i]+sin(t*2*pi/n)*w[i]) for i in range(3)) for t in range(n)]
        p,t=loop(a),loop(b)
        ring(self,p,t,mat,1.,True)
        self.q(p[::-1],mat);self.q(t,mat)
    def build(self):
        shell(self)
        for s in (-1,1):sidewall(self,s)
        if self.cab:mask(self)
        roof(self)
        chassis(self)
    def send(self,m):
        for section,poly,mat,ao,soft in self.faces:
            m.part=section
            if mat in TINT:
                mat,t=TINT[mat]
                ao=[tuple(x*ao for x in t)+(1.,)]*len(poly)
            # The inspection mesh has +Y to the viewer's right when looking
            # at +X. Mesh.build handles legacy left-handed stock, so cancel
            # its reflection here for the common right-handed rail shells.
            raw=[(x,-y,z) for x,y,z in reversed(poly)]
            m.face(raw,mat,tex=coach_uv(poly)[::-1],ao=ao,smooth=soft)

# Reserve the outer 26 mm for the window rubbers, door pockets and trim.
# The visible face of the door header is the widest part (1.475 m).
SKIN=1.449
PROFILE=((.991,1.343),(1.111,1.372),(1.36,1.406),(1.63,1.429),
         (1.82,1.444),(1.953,SKIN),(2.977,SKIN),(3.186,1.441),
         (3.268,1.428),(3.327,1.405),(3.393,1.358))
def half(z):return blend(PROFILE,z)
def shell(m):
    # Front glazing is a separate convex cap. Stop the extrusion behind it.
    heights=[z for z,p in PROFILE] if m.near else [.991,1.36,1.82,2.977,3.268,3.393]
    roofarc=[(y,3.393+.228*sqrt(max(0.,1-(y/1.358)**2))) for y in
             ([1.242,1.07,.86,.56,.26] if m.near else [1.09,.63])]
    arc=[(half(z),z) for z in heights]+roofarc
    arc=arc+[(0,3.621)]+[(-y,z) for y,z in arc[::-1]]
    profile=lambda x,w:[(x,y*w,z) for y,z in arc]
    last=None
    for x,k in [(m.a,.977),(m.a+.084,1.),(m.b-.074,1.),(m.b,1. if m.cab else .977)]:
        row=profile(x,k)
        if last:
            for j in range(len(row)):
                i=(j+1)%len(row)
                z=(row[j][2]+row[i][2])*.5
                mat='matte' if z>3.34 else 'dull' if z<1.367 else 'inox'
                m.q((last[j],last[i],row[i],row[j]),mat,1.,True)
        else:m.q(row[::-1],'matte')
        last=row
    m.q(last,'matte')
    for sign in ((-1,) if m.cab else (-1,1)):
        m.part='gangway and end cables'
        x=sign*9.815
        m.box(x,0,2.141,.132,1.238,2.259,'gasket')
        m.box(sign*9.94,0,2.116,.12,1.108,2.126,'rubber')
        if m.fine:
            for e in (-1,1):
                m.box(x,e*.956,2.468,.08,.549,.906,'glass')
                m.box(x+.08*sign,e*.687,2.055,.071,.059,1.991,'frame')

def sidewall(m,s):
    # Longitudinal coordinates are common to both sides. The cab car has one
    # short bay before the cab, unlike the 3 large bays of the intermediate.
    def face(x,z,w,h,key,d=.009,r=0.,ao=1.,fixed=False):
        relief=blend(((0.,0.),(.015,.005),(.032,.010),(.055,.016),(.082,.026)),d)
        poly=[(x+u,s*((SKIN if fixed else half(z+v))+relief),z+v)
              for u,v in rounded(w,h,r,3 if m.fine else 1)]
        m.q(poly[::-1] if s>0 else poly,key,ao)
    def flat(x,z,w,h,key,d,r=0.,ao=1.):
        face(x,z,w,h,key,d,r,ao,True)
    def band(x,w,lower,upper,key,d):
        levels=[lower]+[z for z,_ in PROFILE if lower<z<upper]+[upper]
        for a,b in zip(levels,levels[1:]):face(x,(a+b)/2,w,b-a,key,d)
    def waist(x,w,d,door=False):
        # The same paint line crosses the two moving leaves and crew door.
        if door:
            if getattr(m,'variant','')=='E233Boso':return
            flat(x,1.628,w,.363,'jade',d)
            if m.near:flat(x,1.454,w,.018,'jadeEdge',d+.004)
        else:
            band(x,w,1.446,1.464,'jadeEdge',d)
            band(x,w,1.464,1.809,'jade',d)
    def pane(x,z,w,h,kind):
        leaf=kind in ('crew','leaf')
        wide=kind=='pair'
        rad=.034 if leaf else .089 if kind=='cab' else .153
        d=.051 if leaf else .012
        flat(x,z,w,h,'gasket',d,rad)
        if m.near:flat(x,z,w-.017,h-.018,'polish',d+.004,rad-.009)
        flat(x,z,w-.043,h-.044,'sideGlass' if kind!='cab' else 'cabglass',d+.009,rad-.019)
        if not m.near:return
        if not leaf:
            flat(x,z+h*.328,w-.108,h*.174,'shadeGlass',d+.014,min(.069,rad*.54))
        if wide:
            # Two types of sash within one rounded aperture. The dividing
            # post is off-centre. The top bar is interrupted by the post.
            offset=.237 if x<0 else -.237
            flat(x+offset,z,.055,h-.037,'gasket',d+.023)
            flat(x+offset+.011,z,.010,h-.068,'dull',d+.028)
            flat(x,z+.299,w-.062,.028,'blackglass',d+.017)
            flat(x-.55,z-.078,.018,h-.278,'shadeGlass',d+.014)
            if m.fine:
                # Narrow reflections of interior posts, lower sill and sash catches.
                flat(x+.673,z-.066,.027,h-.281,'shadeGlass',d+.015)
                flat(x,z-.389,w-.195,.043,'shadeGlass',d+.012,.014)
                for v in (-.754,.754):
                    flat(x+v,z+.305,.103,.031,'seam',d+.018,.007)
                flat(x-.428,z+.386,.252,.014,'reflection',d+.019)
        elif kind=='leaf':
            if m.fine:
                flat(x,z-h*.334,.13,.092,'notice',.072,.007)
                flat(x,z-h*.357,.091,.01,'frame',.076)
                flat(x,z+h*.284,.115,.13,'etched',.069,.01)
        elif kind=='crew':
            flat(x,z+.245,w-.048,.034,'trim',.071)
            flat(x,z+.283,w-.068,.015,'gasket',.075)
        elif kind=='cab':
            flat(x+.014,z,.028,h-.058,'gasket',d+.019)
        elif m.fine:
            flat(x,z-.385,w-.17,.017,'shadeGlass',d+.018)
        if m.fine and not leaf:flat(x,z-h*.49,w-.212,.012,'polish',d+.031)
    m.part='jade lintel, roof joint and waist band'
    doors=m.doors
    start=-9.672
    end=9.277 if m.cab else 9.672
    x=(start+end)/2;w=end-start
    band(x,w,3.052,3.205,'jade',.012)
    if m.near:
        band(x,w,3.208,3.232,'polish',.018)
        band(x,w,3.247,3.282,'seam',.017)
        band(x,w,.999,1.036,'seam',.022)
        band(x,w,1.054,1.086,'polish',.011)
        for j in (1,3):
            xx=(doors[j-1]+doors[j])/2
            face(xx,3.125,.276,.159,'dull',.03)
            if m.fine:
                for i in range(8):face(xx+(i-3.5)*.027,3.125,.008,.108,'frame',.045)
        for xx in ((start,) if m.cab else (start,end)):
            face(xx,2.12,.013,1.86,'seam',.028)
    m.part='one central side destination display'
    flat(0.,3.132,.662,.189,'dull',.019,.009)
    flat(0.,3.132,.573,.14,'blackglass',.027,.012)
    if m.fine:
        # Compact lit dots; never insert station identifiers on destination boards.
        for i in range(13):
            flat((i-6)*.039,3.128,.019,.031 if i%3 else .046,'display' if i<4 else 'cream',.035)
        for xx in (-.704,.678):
            flat(xx,3.135,.026,.045,'wine',.028,.009)
    for j,(a,b) in enumerate(zip((start,)+tuple(x+.694 for x in doors),tuple(x-.694 for x in doors)+(end,))):
        x=(a+b)*.5;w=b-a
        m.part='satin lower belt'
        waist(x,w,.014)
        if m.cab and j==4:
            m.part='crew door and corner window'
            x0=8.012
            flat(x0,2.084,.665,1.884,'seam',.017,.023)
            flat(x0,2.084,.631,1.844,'inox',.024,.015)
            waist(x0,.608,.046,True)
            pane(x0,2.514,.452,.838,'crew')
            pane(8.856,2.719,.697,.564,'cab')
            if m.near:
                flat(8.139,1.987,.108,.039,'hollow',.056,.009)
                flat(8.132,1.994,.084,.02,'trim',.067,.005)
                for xx in [7.629,8.397]:
                    m.rod((xx,1.43*s,1.268),(xx,1.464*s,2.204),.01,'polish',5)
                for e in (-1,1):
                    xx=x0+.33*e
                    jamb=[(xx,s*half(1.16),1.16),(xx,s*1.454,1.16),
                          (xx,s*1.454,1.966),(xx,s*SKIN,1.966)]
                    m.q(jamb if e==s else jamb[::-1],'seam')
                m.box(x0,s*1.382,1.081,.674,.149,.035,'trim')
                m.box(x0,s*1.353,.912,.538,.158,.045,'frame')
                for k in range(4):flat(x0,1.208+k*.022,.392,.01,'frame',.056)
            continue
        if j==0 or j==4:
            m.part='end single sash'
            pane(-9.183 if j==0 else 9.183,2.408,.731,.978,'single')
        elif j==3 and m.cab:
            m.part='short cab-end single sash'
            pane(x,2.408,.741,.978,'single')
        else:
            m.part='asymmetric double sash'
            pane(x,2.408,2.079,.978,'pair')
        if m.fine:
            for xx in (a+.036,b-.036):face(xx,2.348,.008,1.232,'matte',.021)
            face(x,1.348,.147,.119,'dull',.019,.008)
            face(x,1.358,.086,.018,'seam',.023)
    for j,x in enumerate(doors):
        m.part='passenger door %d'%(j+1)
        # Recess returns at the sill and jambs fill the interval between
        # the curved lower shell and the plane of the sliding leaves.
        if m.near:
            for e in (-1,1):
                xx=x+.695*e
                for za,zb in ((1.154,1.361),(1.361,1.63),(1.63,1.82),(1.82,2.971)):
                    jamb=[(xx,s*half(za),za),(xx,s*1.457,za),
                          (xx,s*1.457,zb),(xx,s*half(zb),zb)]
                    m.q(jamb if e==s else jamb[::-1],'dull',.819)
        flat(x,2.071,1.393,1.902,'seam',.025,.082)
        flat(x,2.071,1.347,1.878,'gasket',.029,.071)
        for e in (-1,1):
            xc=x+.334*e
            flat(xc,2.066,.647,1.861,'inox',.037,.036)
            waist(xc,.643,.045,True)
            if m.near:
                flat(xc,1.164,.633,.058,'matte',.048)
                flat(xc,1.879,.219,.014,'dull',.05,.003)
                flat(x+.668*e,2.054,.012,1.754,'alloy',.061)
            pane(xc,2.426,.396,.931,'leaf')
        if m.near:
            m.box(x,s*1.396,1.128,1.377,.144,.035,'trim')
            flat(x,2.063,.023,1.888,'rubber',.077)
        flat(x,3.019,1.242,.016,'polish',.082)
    if m.near:
        # A small service plate and equipment labels on the waist rail.
        m.part='stainless stamped car plate'
        for xx in (-9.32,9.32) if not m.cab else (-9.32,):
            for k in range(3):face(xx,1.232+k*.042,.163 if k else .104,.013,'frame',.022)
        flat(-8.243 if m.cab or s<0 else 8.243,2.866,.157,.156,'frame',.033,.01)
        if m.cab and not getattr(m,'variable_order',False):
            xx=-8.243
            # Car number on the end pillar, separate from route information.
            for k in ([0] if not m.front else [1,0]):
                dx=xx+(.034 if k==0 else -.036) if m.front else xx
                flat(dx,2.866,.018,.089,'white',.045)
                if m.front and not k:
                    flat(dx+.036,2.866,.018,.089,'white',.045)
                    for h in (2.827,2.904):flat(dx+.017,h,.044,.014,'white',.045)
        if m.fine:
            for v in [-1,1]:
                flat(-8.264+v*.093 if m.cab or s<0 else 8.264+v*.093,2.703,.146,.138,'azure',.061,.011)

# Horizontal sections of the front fairing. The inner opening widens at
# the lamps. The rear boundary follows the stainless extruded side, while
# the convex face has a separate continuously raked longitudinal profile.
FRP_BOTTOM=1.446
FRP_BROW=3.426
FACE=((.991,1.298),(1.112,1.352),(1.303,1.406),(1.446,1.435),
      (1.694,1.452),(2.045,1.455),(2.896,1.443),(3.133,1.429),
      (3.268,1.408),(3.356,1.361),(3.426,1.267),(3.481,1.106),
      (3.528,.901),(3.579,.619),(3.613,.286),(3.62,.058))
BLACK=((.991,1.085),(1.446,1.106),(1.817,1.141),(2.148,1.174),
       (2.654,1.229),(3.044,1.277),(3.145,1.286),(3.218,1.278),
       (3.262,1.258),(3.304,1.217),(3.342,1.156),(3.381,1.049),
       (3.426,.883),(3.465,.632),(3.498,.333),(3.507,.039),
       (3.62,.011))
def wind(y,z,depth=0.):
    # Recessed glazing between FRP shoulders. No kink at the belt line.
    crown=.074*(y/1.475)**2+.022*(y/1.475)**6
    return (east_sections.e233(z)-crown+depth,y,z)

def mask(m):
    across=18 if m.fine else 12 if m.near else 8
    def strip(zs,style,width,depth=0.,ao=1.):
        for a,b in zip(zs,zs[1:]):
            for i in range(across):
                p=2.*i/across-1.;q=p+2./across
                m.q((wind(p*width(a),a,depth),wind(q*width(a),a,depth),
                     wind(q*width(b),b,depth),wind(p*width(b),b,depth)),style,ao,True)
    frame=lambda z:blend(FACE,z)
    rim=lambda z:blend(BLACK,z)
    # Use the same crown vertices as the side extrusion at the joint.
    roof_y=[1.242,1.07,.86,.56,.26] if m.near else [1.09,.63]
    crown=[(3.393+.228*sqrt(max(0.,1-(y/1.358)**2)),y) for y in roof_y]
    rear=list(PROFILE)+crown+[(3.621,0.)]
    def back(z):return blend(rear,z)
    heights=sorted(set([z for z,_ in FACE+BLACK]+[z for z,_ in rear if z<3.62]+
                       [1.069,1.118,1.174,1.226,1.25,1.357,1.428,1.438,1.59,1.795,1.945,2.334,2.787]))
    def surface(z):
        if z<1.069:return 'seam'
        if z<1.118:return 'matte'
        if z<1.174:return 'dull'
        if z<1.226:return 'inox'
        if z<1.25:return 'polish'
        if z<1.357:return 'dull'
        if z<1.428:return 'inox'
        if z<1.438:return 'polish'
        if z<FRP_BOTTOM:return 'seam'
        if z<FRP_BROW:return 'fibreglass'
        if z<3.481:return 'dull'
        return 'matte'
    def join(z,t,side):
        # A cubic cross-section with tangent continuity from the cab side
        # into the raised edge of the glass, also below the green panel.
        y0=back(z)
        y3=rim(z)
        relief=.014 if FRP_BOTTOM<=z<=FRP_BROW else .004
        x3=wind(y3,z,relief)[0]
        width=max(0.,min(y0,frame(z))-y3)
        rear_x=m.b
        x1=rear_x+(x3-rear_x)*(.69 if z<3.304 else .57)
        x2=x3-.051*width
        y1=y0
        y2=y3+width*.58
        p=1.-t
        def bez(a,b,c,d):return p*p*p*a+3*p*p*t*b+3*p*t*t*c+t*t*t*d
        return (bez(rear_x,x1,x2,x3),side*bez(y0,y1,y2,y3),z)
    for a,b in zip(heights,heights[1:]):
        key=surface((a+b)*.5)
        m.part='contoured ivory cab surround' if key=='fibreglass' else 'rolled cab sill and roof brow'
        if a<FRP_BOTTOM or a>=3.507:
            strip([a,b],key,rim,.004)
        elif a<1.817:
            m.part='tapered jade front panel and polished sill'
            strip([a,b],'jade' if a<1.795 else 'jadeEdge',rim,.004)
        else:
            m.part='continuous tinted glass and headlight visor'
            strip([a,b],'gasket',rim,.002)
        for s in (-1,1):
            m.part='contoured ivory cab surround' if key=='fibreglass' else 'rolled cab sill and roof brow'
            steps=9 if m.fine else 5 if m.near else 3
            for j in range(steps):
                p=j/steps;q=(j+1)/steps
                points=[join(a,p,s),join(a,q,s),join(b,q,s),join(b,p,s)]
                m.q(points[::-1] if s>0 else points,key,1.,True)
            if a>=FRP_BOTTOM and a<3.507:
                m.part='recessed seal on inner edge of FRP'
                inside=[join(a,1.,s),wind(s*(rim(a)-.009),a,.003),
                        wind(s*(rim(b)-.009),b,.003),join(b,1.,s)]
                m.q(inside[::-1] if s>0 else inside,'gasket' if a>=1.817 else 'jadeEdge',.768)
            if m.near and FRP_BOTTOM<=a and b<=3.393:
                m.part='cab side joint at the edge of stainless'
                points=[(m.b+xx,s*(back(z)+.0018),z) for xx,z in
                        ((-.006,a),(.005,a),(.005,b),(-.006,b))]
                m.q(points[::-1] if s>0 else points,'dull',.825)
    m.part='continuous tinted glass and headlight visor'
    strip([1.982,2.118,2.517,2.873,3.037],'skyglass',lambda z:rim(z)-.031,.009)
    strip([2.477,2.687,2.881,3.033],'blueglass',lambda z:rim(z)-.036,.015,.86)
    strip([1.98,2.026,2.11],'blackglass',lambda z:rim(z)-.043,.016)
    def panel(y,z,w,h,mat,d,r=0.,ao=1.):
        # Split at the centre to keep a wide plate on the convex datum.
        if w>.457 and not r:
            n=max(2,round(w/.191))
            for k in range(n):panel(y-w/2+w*(k+.5)/n,z,w/n,h,mat,d,0,ao)
            return
        m.q([wind(y+a,z+b,d) for a,b in rounded(w,h,r,3 if m.fine else 1)],mat,ao)
    def stripe(points,key,depth):
        m.q([wind(y,z,depth) for y,z in points],key)
    # A darkened sunshade and the lower console seen through the glass.
    if m.near:
        panel(0,2.933,2.413,.119,'blackglass',.022)
        panel(0,2.223,2.258,.219,'reflection',.021,0,.49)
        if m.fine:
            panel(0,2.862,2.318,.019,'reflection',.024,0,.42)
            panel(0,2.589,.051,.479,'blueglass',.027,0,.69)
        panel(0,2.181,2.252,.062,'blackglass',.024)
        for s in [-1,1]:
            panel(s*.931,2.19,.289,.137,'dull',.034,.005)
        panel(-.913,2.183,.182,.083,'blackglass',.044)
        panel(.972,2.219,.214,.05,'console',.039)
        if m.fine:
            for j in range(3):panel(-.985+.047*j,2.188,.028,.041,'reflection',.047)
        for s in [-1,1]:
            for j in range(5):
                panel(.284*s,1.947+.019*j,.507,.009,'frame',.024)
            # Independent articulated arms seated in the lower dark band.
            p=[(s*.74,1.855),(s*.282,2.012),(-s*.013,2.056)]
            for a,b in zip(p,p[1:]):m.rod(wind(*a,.047),wind(*b,.048),.012,'rubber',5)
            m.rod(wind(-s*.023,2.062,.058),wind(s*.809,2.125,.058),.015,'ink',5)
            m.rod(wind(s*.74,1.855,.038),wind(s*.74,1.855,.071),.032,'frame',7)
    m.part='paired high-mounted lights and 110 formation display'
    for s in (-1,1):
        y=s*.919
        panel(y,3.241,.409,.172,'blackglass',.025,.054)
        if m.near:
            m.rod(wind(y,3.241,.017),wind(y,3.241,.041),.077,'alloy',12)
            m.rod(wind(y,3.241,.037),wind(y,3.241,.048),.061,'ink',12)
        panel(y,3.241,.097,.097,'ledwhite' if m.front else 'glass',.056,.048)
        panel(y+s*.132,3.232,.065,.066,'wine' if m.front else 'red',.044,.033)
        if m.fine:panel(y-s*.086,3.218,.023,.023,'marker' if m.front else 'ink',.054,.011)
    panel(0,3.237,1.413,.288,'blackglass',.024)
    panel(-.394,3.251,.381,.198,'jadeEdge',.029,0,.549)
    def matrix(word,cy,cz,width,height,key,depth):
        if not m.fine:
            for i in range(len(word)):
                panel(cy+width*((i+.5)/len(word)-.5),cz,width*.54/len(word),height*.46,'display',depth)
            return
        stride=width/len(word)
        for j,c in enumerate(word):
            if c in lettering():w,rows=lettering()[c]
            else:
                from kanagawa_faces import glyph
                w,rows=glyph(c)
            dx=stride*.87/w
            for r,maskrow in enumerate(rows):
                z=cz+height*(.5-(r+.5)/len(rows))
                k=0
                while k<w:
                    if not (maskrow>>k)&1:k+=1;continue
                    l=k;k+=1
                    while k<w and (maskrow>>k)&1:k+=1
                    y=cy-width*.5+stride*(j+.5)+((l+k-w)*.5)*dx
                    panel(y,z,dx*(k-l)*.94,height/len(rows)*.92,key,depth)
    if getattr(m,'variant','')=='E233Boso':
        matrix('普通',-.394,3.25,.317,.133,'polish',.042)
    else:
        matrix('各駅',-.394,3.295,.228,.073,'polish',.042)
        matrix('停車',-.394,3.205,.228,.073,'polish',.042)
    route=getattr(m,'route_label','埼京線')
    matrix(route,.192 if len(route)>3 else .176,3.25,.783 if len(route)>3 else .673,.158,'ledwhite',.041)
    if m.near:
        number=getattr(m,'unit_label','110')
        matrix(number,-1.046,2.014,.154,.061,'polish',.037)
        matrix('ID-'+number,.942,2.19,.224,.068,'hollow',.051)
    m.part='notched valance, coupler shroud and anti-climber'
    # A recessed centre opening in the anti-climber, with side steps
    # under the brushed sill. The raised corners continue the white cheek.
    m.box(9.442,0,.826,.348,2.495,.403,'hollow',.711)
    for s in (-1,1):
        def cradle(y,z,d):
            return (9.693-.126*(y/1.33)**2+d,s*y,z)
        contour=[(.319,1.031),(.415,.862),(1.138,.862),(1.219,.892),(1.258,1.03)]
        for j in range(len(contour)-1):
            (u,v),(a,b)=contour[j:j+2]
            plate=[cradle(u,v,0),cradle(a,b,0),cradle(a,b,-.155),cradle(u,v,-.155)]
            m.q(plate if s==1 else plate[::-1],'undercar')
            if j<3:
                patch=[cradle(u,v,0),cradle(a,b,0),cradle(a,1.055,0),cradle(u,1.055,0)]
                m.q(patch if s==1 else patch[::-1],'dull' if j!=2 else 'matte')
        if m.near:
            m.box(9.565,s*.896,.804,.217,.64,.035,'seam')
            m.box(9.556,s*.873,.741,.143,.646,.098,'umber')
            for x in (.474,1.188):m.box(9.532,s*x,.754,.175,.07,.309,'undercar')
            if m.fine:
                for j in range(4):m.box(9.647,s*(.599+.158*j),.755,.051,.113,.028,'frame')
                m.rod((9.544,s*.477,.839),(9.715,s*.336,.61),.036,'gasket',7)
                m.rod((9.715,s*.336,.61),(9.794,s*.302,.652),.041,'cast',7)
    m.box(9.256,0,.434,.377,2.211,.311,'umber',.845)
    m.box(9.377,0,.163,.368,1.746,.166,'undercar')
    for s in (-1,1):
        inset=[(.39,.087),(1.139,.087),(1.247,.229),(1.253,.485),(.777,.535)]
        def lip(dist):
            return [(9.774-dist-.168*(v/1.25)**2,s*v,z) for v,z in inset]
        out=lip(0.);inn=lip(.515)
        if s<0:out.reverse();inn.reverse()
        m.q(out,'skirt');m.q(inn[::-1],'matte')
        ring(m,inn,out,'skirt',.941)
        m.box(9.424,s*1.131,.793,.337,.137,.429,'frame')
        m.box(9.422,s*.568,.941,.221,.117,.197,'alloy')
        if m.near:
            m.box(9.568,s*.917,.943,.111,.679,.022,'seam')
            m.box(9.395,s*1.201,.62,.349,.181,.087,'ink')
            if s>0:
                for z in (.337,.416):m.box(9.683,s*.922,z,.052,.211,.025,'gasket')
            m.rod((9.216,s*.612,1.001),(9.57,s*.488,.617),.039,'rubber',6)
        # The skirt wraps around the lower corners. In broadside it sweeps
        # backwards to the equipment below the small cab window.
        outer=[(8.885,1.224,.876),(9.425,1.274,.919),(9.604,1.253,.485),
               (9.598,1.247,.229),(9.426,1.166,.087),(9.103,1.161,.089)]
        rim=[(x,s*y,z) for x,y,z in outer]
        inset=[(x,s*(y-.059),z) for x,y,z in outer]
        if s<0:rim.reverse();inset.reverse()
        m.q(rim,'skirt',.945)
        m.q(inset[::-1],'umber')
        ring(m,inset,rim,'dull',.86)
        m.box(9.123,s*1.189,.88,.358,.143,.11,'undercar')
        if m.near:
            m.box(8.799,s*1.084,.57,.231,.144,.325,'umber')
            m.box(8.856,s*1.143,.417,.204,.229,.04,'cast')
            m.rod((8.777,s*1.161,.799),(8.996,s*1.168,.373),.033,'rubber',6)
            m.rod((9.015,s*1.221,.774),(9.448,s*1.27,.795),.019,'seam',5)
            for v in (9.198,9.291):
                m.rod((v,s*1.21,.246),(v,s*1.276,.246),.016,'matte',6)

def roof(m):
    m.part='pressed roof, gutter and cable tray'
    n=1 if m.lod else 3
    for s in [-1,1]:
        if m.near:m.box(-.345 if m.cab else 0,s*1.424,3.282,18.59 if m.cab else 19.174,.046,.028,'polish')
        for j in range(n):
            y=s*(.788+.143*j)
            z=3.401+.228*sqrt(1-(y/1.358)**2)
            m.box(-.34,y,z,18.708,.071,.04,'dull')
            if m.fine:
                for i in (-8.451,-7.027,-5.61,-4.12,-2.65,2.65,4.12,5.61,7.027,8.451):
                    m.box(i,y,z+.02,.063,.11,.023,'polish')
    m.part='rooftop climate unit'
    # The cab car's single climate unit sits aft of the longitudinal centre.
    # Only the intake half has a deep vertical grille.
    centre=-.804 if m.cab else 0.
    heights=[(-2.038,3.927),(-1.967,3.989),(1.971,3.989),(2.045,3.927)]
    if not m.near:heights=[(-2.038,3.96),(2.045,3.96)]
    def ac(x,z):
        return [(x+centre,y,t) for y,t in ((-.853,3.557),(.853,3.557),(.853,z-.047),(.805,z),(-.805,z),(-.853,z-.047))]
    bands=[ac(x,z) for x,z in heights]
    for a,b in zip(bands,bands[1:]):ring(m,a,b,'dull')
    m.q(bands[0][::-1],'matte');m.q(bands[-1],'matte')
    if m.near:
        for s in (-1,1):
            m.box(centre,s*.857,3.752,4.043,.021,.056,'trim')
            m.box(centre-.975,s*.871,3.863,1.941,.017,.147,'grille')
            m.box(centre+.985,s*.863,3.841,1.943,.018,.128,'matte')
            m.box(centre-.985,s*.844,3.677,1.89,.082,.064,'frame')
            if m.fine:
                for k in range(27):
                    xf=centre-1.918+k*.072
                    m.box(xf,s*.888,3.863,.021,.018,.156,'alloy')
                    m.box(xf,s*.899,3.676,.033,.012,.065,'dull')
            if m.fine:
                m.rod((centre+s*.862,0,3.979),(centre+s*.862,0,4.),.602,'seam',14)
                for k in range(-7,8):
                    x=k*.078
                    m.box(centre+s*.862+x,0,4.006,.017,2*sqrt(.361-x*x),.011,'alloy')
    if not m.fine:
        # A shallow cap keeps the top of the fan guards at the same
        # altitude in all three distance meshes.
        for direction in (-1,1):
            m.rod((centre+direction*.862,0,3.951),(centre+direction*.862,0,4.0115),.598,'matte',8 if m.near else 6)
    if m.cab:
        m.part='cab roof marker and radio aerials'
        aerials=[(3.57,.0,.266),(4.943,-.054,.288),(5.565,.015,.266),(8.68,.0,.291),(8.915,-.218,.22)]
        for x,y,h in aerials:
            m.box(x,y,3.641,.307,.177,.063,'frame')
            m.rod((x,y,3.668),(x,y,3.665+h),.051 if x<8.9 else .028,'alloy',7 if m.fine else 4)
            if m.fine:m.box(x,y,3.668+h,.129,.119,.022,'trim')
        if m.near:
            for x in (-6.315,-4.752):m.box(x,0,3.633,.264,.148,.042,'dull')

def chassis(m):
    m.part='side members and underframe'
    m.box(-.102,0,.959,19.214,2.495,.132,'undercar',.66)
    for s in (-1,1):
        m.box(-.109,s*1.269,.966,19.222,.113,.162,'umber',.8)
        if m.near:m.box(-.132,s*1.315,.985,19.206,.038,.042,'seam')
    m.part='bolsterless trucks and wheelsets'
    # Wheel centres are separate from the axlebox and spring. Neither the
    # brake pack nor the side beam spans the open space below the bolster.
    for centre in (-6.9,6.9):
        m.box(centre,0,.613,2.688,1.213,.355,'hollow')
        for e in (-1,1):
            x=centre+e*1.05
            if m.fine:m.rod((x,-.849,.43),(x,.849,.43),.099,'undercar',7)
            for s in (-1,1):
                def axle(r,a,b,c,n):
                    m.rod((x,s*a,.43),(x,s*b,.43),r,c,n)
                axle(.43,.467,.623,'umber',20 if m.fine else 12 if m.near else 7)
                if m.near:
                    axle(.414,.615,.64,'cast',16 if m.fine else 10)
                    axle(.352,.639,.677,'hollow',12)
                    axle(.306,.673,.706,'umber',12)
                    axle(.126,.699,.985,'undercar',8)
                    m.box(x,s*.834,.454,.4,.209,.304,'umber')
                    axle(.156,.912,1.038,'cast',10)
                    axle(.103,1.033,1.052,'undercar',9)
                    if m.fine:
                        # Caps, brake shoe holders, primary suspension and leads.
                        axle(.054,1.05,1.064,'seam',8)
                        for k in range(4):
                            a=(k+.5)*pi/2
                            m.box(x+.122*cos(a),s*1.039,.43+.122*sin(a),.024,.024,.024,'matte')
                        m.box(x+e*.33,s*.791,.472,.126,.207,.4,'umber')
                        m.rod((x+e*.31,s*.898,.293),(x+e*.231,s*.94,.648),.036,'cast',5)
                        m.rod((x-e*.046,s*1.088,.478),(x-e*.332,s*1.118,.746),.017,'rubber',5)
                        for j in range(4):
                            m.box(x,s*.96,.618+j*.05,.264,.22,.03,'cast')
                m.box(x,s*.847,.714,.391,.266,.239,'undercar')
        for s in (-1,1):
            m.box(centre,s*.88,.59,1.86,.222,.241,'umber',.791)
            m.box(centre,s*.964,.491,1.782,.172,.069,'cast',.93)
            if not m.near:continue
            m.rod((centre,s*.91,.676),(centre,s*.91,.911),.279,'rubber',10)
            for e in (-1,1):
                m.rod((centre+e*.529,s*.927,.609),(centre+e*.886,s*.924,.748),.108,'undercar',7)
                m.box(centre+e*.502,s*.996,.574,.204,.134,.248,'undercar')
                if m.fine:
                    m.rod((centre+e*.482,s*1.028,.593),(centre+e*.482,s*1.095,.593),.077,'cast',8)
                    m.rod((centre+e*.306,s*1.036,.773),(centre+e*.707,s*1.026,.445),.028,'umber',5)
                    m.rod((centre+e*.716,s*1.063,.383),(centre+e*.817,s*1.077,.437),.031,'cast',6)
            if m.fine:
                m.box(centre,s*1.127,.589,.409,.128,.234,'umber')
                m.box(centre,s*1.194,.582,.302,.025,.176,'cast')
                for j in range(3):
                    m.rod((centre,s*.924,.733+j*.061),(centre,s*.924,.754+j*.061),.282,'undercar',10)
                    m.box(centre+(j-1)*.085,s*1.212,.616,.027,.014,.027,'frame')
    m.part='electrical cabinets, reservoirs and pipe runs'
    # Layout inferred independently for each side. Values are not a claim
    # to have identified individual components from a general arrangement.
    for s in (-1,1):
        sea=(s<0)==m.front
        if m.cab and sea:
            units=[(-4.717,.448,.418,0),(-3.62,.778,.594,1),(-2.456,.947,.664,1),
                   (-1.076,1.424,.692,2),(.554,1.041,.551,0),(1.398,.607,.529,0),
                   (3.331,.922,.647,3),(4.742,.338,.449,1)]
        elif m.cab:
            units=[(-4.422,.884,.543,1),(-3.345,.951,.643,0),(-1.568,1.736,.673,3),
                   (.187,1.381,.633,1),(1.513,.546,.441,0),(3.492,.812,.56,2),(4.56,.656,.51,1)]
        elif s<0:
            units=[(-4.525,.949,.489,0),(-3.247,1.177,.626,1),(-1.119,2.353,.674,2),
                   (.897,1.277,.54,1),(3.873,1.769,.626,3)]
        else:
            units=[(-4.099,1.737,.606,2),(-2.074,1.755,.641,1),(-.764,.623,.534,0),
                   (.879,1.566,.639,2),(3.532,.946,.581,0),(4.513,.679,.538,1)]
        for j,(x,l,h,kind) in enumerate(units):
            y=1.167 if kind!=3 else 1.114
            m.box(x,s*(y-.483),.927-h*.5,l,.966,h,'umber' if kind in (0,3) else 'cast',.853)
            if not m.near:continue
            panels=max(1,round(l/.744))
            for k in range(panels):
                xx=x-l*.5+l*(k+.5)/panels
                m.box(xx,s*(y+.019),.929-h*.5,l/panels-.042,.042,h-.071,'cast' if kind<=1 else 'seam',.824)
                if m.fine:
                    if kind==2:
                        for t in range(8):m.box(xx,s*(y+.041),.794-.044*t,l/panels-.116,.019,.02,'gasket')
                    if kind==3:
                        for t in range(6):m.box(xx+(t-2.5)*l/panels/6,s*(y+.059),.9-h*.5,.035,.073,h-.028,'umber')
                    if kind<2:
                        for e in [-1,1]:
                            m.box(xx+e*(l/panels*.5-.073),s*(y+.044),.776,.042,.018,.064,'umber')
                        m.box(xx,s*(y+.041),.986-h,.086,.019,.022,'frame')
            if m.fine:
                m.box(x,s*(y+.036),.936-h,l-.053,.051,.029,'umber')
                for e in [-1,1]:
                    m.box(x+e*(l*.5-.079),s*(y+.03),.861,.036,.045,.135,'cast')
        x=2.424
        m.rod((x-.333,s*.905,.603),(x+.332,s*.905,.603),.239,'umber',12 if m.near else 6)
        if m.near:
            m.rod((-5.156,s*1.23,.882),(5.2,s*1.23,.882),.025,'rubber',5)
            for v in (-.212,.212):
                m.rod((x+v,s*.905,.603),(x+v+.042,s*.905,.603),.256,'cast',10)
                if m.fine:m.box(x+v,s*.987,.815,.061,.117,.292,'undercar')
            if m.cab:
                m.box(8.765,s*.872,.762,.513,.391,.359,'umber')
                m.box(-9.283,s*.942,.718,.56,.398,.354,'undercar')
            if m.fine:
                m.rod((-5.,s*1.212,.816),(4.99,s*1.212,.816),.018,'umber',6)
                m.rod((x-.31,s*1.089,.569),(x-.554,s*1.111,.815),.034,'rubber',6)
                for i in range(3):
                    m.rod((-9.702,s*(.776+i*.071),.427),(-9.088,s*(.778+i*.071),.817),.039,'rubber',5)
    for e in (-1,1):
        m.part='coupler mounting and locking head'
        z=.831
        m.box(e*9.676,0,z,.541,.248,.221,'gasket')
        m.box(e*9.822,0,z,.184,.442,.282,'hollow')
        m.box(e*9.928,0,z,.042,.351,.199,'seam')
        m.box(e*9.949,0,z,.032,.302,.159,'gasket')
        if not m.near:m.box(e*9.98,0,z,.04,.251,.155,'dull')
        if m.near:
            for v in (-1,1):
                m.rod((e*9.964,v*.135,z+.063),(e*9.98,v*.027,z-.07),.017,'polish',6)
                m.rod((e*9.966,v*.139,z+.062),(e*9.974,0,z+.064),.016,'matte',6)
                m.box(e*9.973,v*.157,z-.033,.029,.018,.099,'matte')
            m.rod((e*9.944,0,z),(e*9.999,0,z),.043,'polish',8)
            m.rod((e*9.981,0,z),(e*10.,0,z),.03,'gasket',8)
            m.box(e*9.888,0,z-.184,.187,.364,.097,'gasket')
            m.box(e*9.961,0,z-.168,.043,.289,.036,'frame')
        if m.fine:
            for s in (-1,1):
                m.rod((e*9.542,s*.344,.745),(e*9.661,s*.326,.519),.024,'gasket',6)
                m.rod((e*9.661,s*.326,.519),(e*9.887,s*.161,.612),.023,'rubber',6)
