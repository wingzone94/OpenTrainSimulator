"""Kawagoe E233-7000, vehicle body and fittings in local metres.

The front and middle shell lengths, width, coupling pitch and nominal floor
height follow J-TREC Technical Review 2. Apertures, radii and paint remain
estimates. Hardware is placed in three dimensions. No sample photographs
are applied to the mesh. X faces the cab and Z is height above rail.
"""
from math import sin,cos,pi,sqrt
from pathlib import Path
from functools import lru_cache
import json

# All surfaces use the shared ORM, normal map and base swatches. Vertex
# colour tints distinguish the cool stainless finish from the jade livery.
TINT={
 'jade':('turq',(.028,.955,.529)), 'jadeEdge':('turq',(.017,.722,.368)),
 'blueglass':('glass',(.38,.788,1.)), 'skyglass':('cabglass',(.52,.889,1.)),
 'blackglass':('cabglass',(.27,.32,.415)), 'gasket':('ink',(.55,.53,.56)),
 'polish':('trim',(.86,.947,1.)), 'inox':('trim',(.698,.761,.855)),
 'dull':('trim',(.559,.615,.675)), 'matte':('alloy',(.71,.822,.932)),
 'fibreglass':('white',(.998,.999,1.)), 'skirt':('white',(.786,.775,.695)),
 'ledwhite':('lamp',(.87,.99,1.)), 'marker':('pilot',(.796,.965,1.)),
 'reflection':('metal',(.16,.312,.433)), 'seam':('frame',(.612,.69,.76)),
 'hollow':('ink',(.25,.24,.21)), 'umber':('undercar',(.73,.652,.598))
}
def portals(cab):
    return (-7.23,-2.81,1.61,6.03) if cab else (-7.2,-2.4,2.4,7.2)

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
        self.b=9.051 if self.cab else 9.75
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
            m.face(list(poly),mat,ao=ao,smooth=soft)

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
    # Offset from the curved wall in millimetres. The opposing faces have
    # inverted winding, including both strips and the inset door pocket.
    def face(x,z,w,h,key,d=.009,r=0.,ao=1.):
        # Foreground layers occupy fixed depths in the 26 mm fitting recess.
        # Keep straight, planar glazing independent of the lower body flare.
        flat=h>1.4 or (d>.031 and z>1.12) or (z>1.83 and z<2.981 and d>=.015)
        relief=blend(((0.,0.),(.015,.005),(.032,.010),(.055,.016),(.082,.026)),d)
        p=[(x+u,s*((SKIN if flat else half(z+v))+relief),z+v) for u,v in rounded(w,h,r,2 if m.fine else 1)]
        m.q(p[::-1] if s>0 else p,key,ao)
    def band(x,w,lower,upper,key,d):
        levels=[lower]+[z for z,_ in PROFILE if lower<z<upper]+[upper]
        for a,b in zip(levels,levels[1:]):face(x,(a+b)/2,w,b-a,key,d)
    def pane(x,z,w,h,split=False,door=False):
        key='blueglass' if not door else 'skyglass'
        d=.055 if door else .015
        face(x,z,w,h,'gasket',d,.084)
        if m.near:face(x,z,w-.034,h-.036,'polish',d+.003,.07)
        face(x,z,w-.076,h-.071,key,d+.007,.057)
        if m.near:
            face(x,z+.335*h,w-.102,h*.201,'blackglass',d+.01,.031,.94)
            face(x,z-.316*h,w-.119,.023,'reflection',d+.012)
            if split:
                face(x,z,.049,h-.018,'gasket',d+.013)
                face(x,z,.019,h-.01,'inox',d+.015)
            if m.fine:
                face(x,z-.441*h,w-.134,.019,'trim',d+.014)
                if not door:face(x-w*.29,z-.349,.109,.041,'sage',d+.017)
    doors=m.doors
    m.part='jade lintel, roof joint and waist band'
    end=8.987 if m.cab else 9.595
    a=-9.595
    for lower,upper,c in [(3.053,3.217,'jade'),(3.217,3.25,'jadeEdge'),(3.261,3.292,'polish')]:
        band((a+end)*.5,end-a,lower,upper,c,.012)
    if m.near:
        band((a+end)*.5,end-a,1.001,1.047,'seam',.022)
        band((a+end)*.5,end-a,1.076,1.105,'polish',.011)
        for x in ((a,) if m.cab else (a,end)):
            face(x,2.19,.023,1.965,'seam',.019)
    for j,(l,u) in enumerate(zip((a,)+tuple(x+.681 for x in doors),tuple(x-.681 for x in doors)+(end,))):
        x=(l+u)/2;w=u-l
        m.part='satin lower belt'
        band(x,w,1.433,1.466,'jadeEdge',.013)
        band(x,w,1.466,1.749,'jade',.014)
        if m.near:band(x,w,1.749,1.765,'jade',.015)
        if m.cab and j==4:
            m.part='crew door and corner window'
            face(7.559,2.147,.731,1.923,'gasket',.018,.025)
            face(7.559,2.147,.697,1.886,'dull',.023,.023)
            pane(7.565,2.566,.496,.877,door=True)
            pane(8.485,2.619,.828,.844)
            if m.near:
                face(7.557,1.868,.117,.045,'hollow',.04)
                for x0 in [7.132,7.991]:
                    m.rod((x0,1.417*s,1.292),(x0,1.461*s,2.022),.014,'polish',5)
                m.box(7.566,s*1.396,.928,.624,.148,.047,'polish')
            continue
        m.part='twin passenger windows'
        pane(x,2.449,min(w-.164,2.926 if j and j<4 else 1.179),.977,bool(j and j<4))
        if m.near:
            if j in (1,3):
                m.part='side LED housing'
                face(x,3.139,.798,.177,'polish',.019,.021)
                face(x,3.139,.752,.144,'blackglass',.022,.012)
                for k in range(5):
                    face(x+(k-2)*.098,3.142,.065,.053,'display' if k<2 else 'cream',.026)
            if m.fine:
                for xx in (l+.056,u-.056):
                    face(xx,2.375,.012,1.163,'matte',.017)
                band(x,w,1.213,1.226,'polish',.011)
    for j,x in enumerate(doors):
        m.part='passenger door %d'%(j+1)
        face(x,2.082,1.363,1.937,'gasket',.032,.052)
        for e in [-1,1]:
            xc=x+.326*e
            face(xc,2.081,.632,1.884,'inox',.041,.031)
            if m.near:
                face(xc,1.171,.619,.065,'matte',.047)
                face(xc,1.61,.62,.266,'polish',.05,.007,.829)
                face(xc,1.889,.216,.031,'seam',.053,.012)
            pane(xc,2.404,.444,1.019,door=True)
            if m.fine:
                face(xc,2.027,.214,.067,'ivory',.072,.008)
                face(xc,2.049,.19,.014,'wine',.075)
                face(x+.645*e,2.082,.018,1.903,'alloy',.061)
        if m.near:
            m.box(x,s*1.396,1.126,1.354,.143,.035,'trim')
            face(x,2.088,.021,1.902,'rubber',.077)
            face(x,3.012,1.345,.042,'seam',.082,.007)
            face(x+.434,3.111,.113,.033,'wine',.034,.008)
            if m.fine:face(x,3.036,1.419,.027,'polish',.071)
    # On the 7000 series the sliding leaves remain bare stainless steel.

# A rounded black mask narrowing below the windscreen. The white structural
# surround is the outer shell itself, not a row of rectangular face decals.
FACE=((.985,1.284),(1.112,1.385),(1.303,1.426),(1.694,1.452),(2.045,1.459),
      (2.896,1.443),(3.133,1.42),(3.302,1.364),(3.407,1.224),(3.497,.992),
      (3.556,.665),(3.589,.317),(3.597,.03))
BLACK=((1.305,1.110),(1.677,1.147),(1.881,1.163),(2.24,1.192),(2.895,1.248),
       (3.129,1.293),(3.284,1.223),(3.375,1.066),(3.446,.783),(3.505,.408),
       (3.512,.021))
def wind(y,z,depth=0.):
    # Optically continuous windshield and side ramp, with wrap at the corners.
    rake=.146*max(0.,z-1.68)+.203*max(0.,1.68-z)
    crown=.131*(y/1.42)**2+.117*(y/1.42)**8
    return (9.82-rake-crown+depth,y,z)

def mask(m):
    m.part='contoured ivory cab surround'
    across=16 if m.fine else 12 if m.near else 8
    def strip(zs,style,width,depth=0.,ao=1.):
        for a,b in zip(zs,zs[1:]):
            for i in range(across):
                p=2.*i/across-1.;q=p+2./across
                m.q((wind(p*width(a),a,depth),wind(q*width(a),a,depth),
                     wind(q*width(b),b,depth),wind(p*width(b),b,depth)),style,ao,True)
    frame=lambda z:blend(FACE,z)
    rim=lambda z:blend(BLACK,z)
    heights=sorted(set([z for z,v in FACE]+[z for z,v in PROFILE if z<3.4]+[1.23,1.305,3.621]))
    def back(z):
        if z<=3.393:return half(z)
        return 1.358*sqrt(max(.0004,1.-((z-3.393)/.228)**2))
    for a,b in zip(heights,heights[1:]):
        c='dull' if b<=1.23 else 'polish' if b<=1.305 else 'fibreglass'
        strip((a,b),c,frame,-.018)
        for s in [-1,1]:
            def corner(z,k):
                x,y,h=wind(frame(z)*s,z,-.018)
                if k==1:return (x,y,h)
                u=1.-(1.-k)**2
                return (m.b+(x-m.b)*k,s*(back(z)+(frame(z)-back(z))*u+.013*sin(k*pi)),z)
            segments=4 if m.fine else 2
            for j in range(segments):
                p=j/segments;q=(j+1)/segments
                pts=[corner(a,p),corner(a,q),corner(b,q),corner(b,p)]
                m.q(pts[::-1] if s>0 else pts,c,1.,True)
    m.part='tapered jade front panel and polished sill'
    strip([1.305,1.336,1.545,1.679],'jade',rim,.002)
    strip([1.678,1.706],'jadeEdge',rim,.003)
    m.part='continuous tinted glass and headlight visor'
    strip([1.706,1.881,2.24,2.895,3.129,3.284,3.375,3.446,3.505,3.512],'gasket',rim,.002)
    strip([1.929,1.988,2.24,2.873,3.006],'skyglass',lambda z:rim(z)-.036,.009)
    strip([2.464,2.646,2.881,3.001],'blueglass',lambda z:rim(z)-.042,.015,.86)
    strip([1.932,2.026,2.11],'blackglass',lambda z:rim(z)-.043,.016)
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
        for z in [1.12,1.17,1.247]:
            panel(0,z,2.588,.014,'polish' if z!=1.17 else 'matte',.013)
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
            w,rows=lettering()[c]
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
    matrix('各駅',-.394,3.295,.228,.073,'polish',.042)
    matrix('停車',-.394,3.205,.228,.073,'polish',.042)
    matrix('埼京線',.176,3.25,.673,.158,'ledwhite',.041)
    if m.near:
        matrix('110',-1.046,2.014,.154,.061,'polish',.037)
        matrix('ID-110',.942,2.19,.224,.068,'hollow',.051)
    m.part='notched valance, coupler shroud and anti-climber'
    m.box(9.442,0,.826,.348,2.495,.403,'hollow',.711)
    m.box(9.256,0,.434,.377,2.211,.311,'umber',.845)
    m.box(9.377,0,.163,.368,1.746,.166,'undercar')
    for s in (-1,1):
        inset=[(.39,.087),(1.139,.087),(1.247,.229),(1.253,.485),(.777,.535)]
        def lip(dist):
            return [(9.774-dist-.168*(v/1.25)**2,s*v,z) for v,z in inset]
        out=lip(0.);inn=lip(.515)
        if s<0:out.reverse();inn.reverse()
        m.q(out,'skirt');m.q(inn[::-1],'matte')
        ring(m,inn,out,'alloy',.824)
        m.box(9.424,s*1.131,.793,.337,.137,.429,'frame')
        m.box(9.422,s*.568,.941,.221,.117,.197,'alloy')
        if m.near:
            m.box(9.568,s*.917,.943,.111,.679,.022,'seam')
            m.box(9.395,s*1.201,.62,.349,.181,.087,'ink')
            if s>0:
                for z in (.337,.416):m.box(9.683,s*.922,z,.052,.211,.025,'gasket')
            m.rod((9.216,s*.612,1.001),(9.57,s*.488,.617),.039,'rubber',6)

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
    xs=[(-2.401,3.669),(-2.047,3.922),(-1.93,3.968),(1.93,3.968),(2.047,3.922),(2.401,3.669)]
    if not m.near:xs=[xs[0],xs[2],xs[3],xs[-1]]
    def ac(x,z):
        return [(x,y,t) for y,t in ((-.855,3.557),(.855,3.557),(.855,z-.077),(.808,z),(-.808,z),(-.855,z-.077))]
    bands=[ac(x,z) for x,z in xs]
    for a,b in zip(bands,bands[1:]):ring(m,a,b,'dull')
    m.q(bands[0][::-1],'matte');m.q(bands[-1],'matte')
    if m.near:
        for s in (-1,1):
            for j in (-1,1):
                m.box(j*1.187,s*.852,3.746,1.334,.032,.195,'frame')
                if m.fine:
                    for k in range(10):
                        m.box(j*1.187+(k-4.5)*.126,s*.878,3.746,.015,.015,.196,'dull')
            m.rod((s*.862,0,3.966),(s*.862,0,3.98),.602,'seam',14)
            if m.fine:
                for k in range(-7,8):
                    x=k*.078
                    m.box(s*.862+x,0,3.986,.017,2*sqrt(.361-x*x),.011,'alloy')
    if m.cab:
        m.part='cab roof marker and radio aerials'
        for x,y,h in ((8.432,.0,.308),(7.844,-.633,.171),(7.513,.515,.135),(6.978,-.301,.179)):
            m.box(x,y,3.606,.216,.164,.124,'dull')
            m.rod((x,y,3.638),(x,y,3.64+h),.036 if h>.2 else .059,'alloy',7 if m.fine else 4)
            if m.fine:m.box(x,y,3.64+h,.133,.104,.025,'trim')
        if m.near:
            for x in (6.355,8.72):
                m.box(x,0,3.643,.256,.151,.121,'polish')

def chassis(m):
    m.part='side members and underframe'
    m.box(-.102,0,.959,19.214,2.495,.132,'undercar',.66)
    for s in (-1,1):
        m.box(-.109,s*1.269,.966,19.222,.113,.162,'umber',.8)
        if m.near:m.box(-.132,s*1.315,.985,19.206,.038,.042,'seam')
    m.part='bolsterless trucks and wheelsets'
    for centre in (-6.9,6.9):
        m.box(centre,0,.578,2.796,1.213,.319,'hollow')
        for e in (-1,1):
            x=centre+e*1.05
            if m.fine:m.rod((x,-.849,.43),(x,.849,.43),.099,'undercar',7)
            for s in (-1,1):
                def axle(r,a,b,c,n):
                    m.rod((x,s*a,.43),(x,s*b,.43),r,c,n)
                axle(.43,.472,.624,'umber',16 if m.fine else 10 if m.near else 6)
                if m.near:
                    axle(.408,.62,.653,'frame',12)
                    axle(.327,.652,.682,'hollow',12)
                    axle(.116,.676,1.038,'undercar',8)
                    m.box(x,s*.906,.447,.389,.272,.298,'umber')
                    axle(.104,1.027,1.071,'seam',9)
                    if m.fine:
                        for j in range(4):
                            m.box(x,s*.96,.627+j*.043,.288,.194,.028,'frame')
                m.box(x,s*.924,.611,.317,.241,.33,'undercar')
        for s in (-1,1):
            m.box(centre,s*.937,.678,2.639,.181,.199,'seam',.704)
            m.box(centre,s*.96,.557,1.452,.228,.135,'undercar')
            if m.near:
                m.rod((centre,s*.829,.763),(centre,s*.829,.992),.278,'rubber',9)
                for e in (-1,1):
                    m.rod((centre+e*.317,s*1.087,.386),(centre+e*.712,s*1.088,.721),.051,'frame',6)
            if m.fine:
                for j in range(3):
                    m.box(centre+(j-1)*.279,s*1.062,.681,.039,.029,.044,'alloy')
    m.part='electrical cabinets, reservoirs and pipe runs'
    if m.cab:units=[(-4.185,1.377,.512),(-2.487,1.73,.636),(-.814,1.253,.481),(.637,1.295,.513),(3.727,1.783,.589)]
    else:units=[(-3.99,1.875,.687),(-1.435,2.57,.629),(.961,1.923,.561),(3.827,1.634,.676)]
    for s in (-1,1):
        for j,(x,l,h) in enumerate(units):
            m.box(x,s*.711,.941-h*.5,l,.982,h,'frame' if j%3 else 'umber',.734)
            if not m.near:continue
            panels=max(1,round(l/.676))
            for k in range(panels):
                xx=x-l*.5+l*(k+.5)/panels
                m.box(xx,s*1.21,.948-h*.5,l/panels-.036,.042,h-.042,'seam' if j%2 else 'matte',.741)
                if m.fine:
                    if j%3:
                        for t in range(7):m.box(xx,s*1.241,.786-.042*t,l/panels-.127,.013,.019,'gasket')
                    else:m.box(xx,s*1.242,.576,.088,.019,.029,'polish')
        m.rod((2.096,s*.866,.629),(2.722,s*.866,.629),.246,'umber',10 if m.near else 5)
        if m.near:
            m.rod((-5.156,s*1.256,.885),(5.2,s*1.256,.885),.022,'rubber',5)
            for x in (2.19,2.626):m.rod((x,s*.866,.622),(x+.042,s*.866,.622),.266,'frame',9)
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
