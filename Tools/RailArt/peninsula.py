"""Local right-of-way parts for the Kurihama to Zushi cab ride.

Lengths are paired with Alignment.h. Origins are at ballast datum. The same
8x8 swatch sheet is shared with the main procedural library. No video or
photograph is sampled by the exporter.
"""
from mesh import pi,sin,cos,sqrt,Mesh
from fittings import skin,plane,cable
import random

def running(m):
    """Quarter panel for curves. A 20 mm overlap is added at runtime."""
    from scenery import save_array
    n=[5,3,1][m.lod]
    for k in range(n):
        a,b=6.25*k/n,6.25*(k+1)/n
        for y,z,u,t,shade in [(-1.97,-.26,-1.27,.05,.79),(-1.27,.05,-.7,.045,.95),
                (-.7,.045,.7,.043,.7),(.7,.043,1.27,.05,.91),(1.27,.05,1.97,-.26,.83)]:
            m.face([(a,y,z),(b,y,z),(b,u,t),(a,u,t)],'gravel',ao=shade)
    for sg in (-1,1):
        y=sg*.566
        m.part='rolled rail'
        if not m.lod:
            m.prism('x',0,6.25,[(y+u,v) for u,v in [(-.07,.088),(.07,.088),(.07,.1),
                    (.015,.123),(.011,.189),(.033,.205),(.033,.234),(-.033,.234),
                    (-.033,.205),(-.011,.189),(-.015,.123),(-.07,.1)]],'rust')
        else:
            m.box(3.125,y,.158,6.25,.068,.157,'rust',.68)
        m.box(3.125,y,.238,6.25,.063,.008,'trim')
        skin(m,'z',1,(3.125,y,.052),6.25,.373,'rust',ao=.53)
    sleeper=Mesh('Curve_Sleeper',m.lod)
    if m.lod:
        skin(sleeper,'z',1,(0,0,.085),.215,2.13,'concrete',ao=.78)
    else:
        sleeper.prism('x',-.114,.114,[(-1.093,.021),(1.093,.021),(1.037,.089),(.372,.089),
            (.22,.061),(-.22,.061),(-.372,.089),(-1.037,.089)],'concrete',.74)
        for sg in (-1,1):
            for k in (-1,1):
                y=.566*sg+.113*k
                sleeper.box(0,y,.104,.159,.101,.036,'frame')
                sleeper.rod((0,y,.12),(0,y,.152),.023,'rail',5)
    return save_array(m,[(sleeper,8,.78125,.390625,False)])

def wire(m):
    # Mid-span droppers. Endpoints sit exactly on adjacent chord endpoints.
    m.box(6.25,0,5.266,12.5,.025,.022,'bronze')
    if m.lod==2:return
    for j in range(3):
        def z(i):return 5.946-.107*sin(pi*i/3)
        m.rod((j*12.5/3,0,z(j)),((j+1)*12.5/3,0,z(j+1)),.014,'ink',4,caps=False)
        if j or not m.lod:
            m.box(j*12.5/3,0,(z(j)+5.27)/2,.015,.017,z(j)-5.27,'frame')

def mast(m):
    y=3.19
    m.rod((0,y,-.31),(0,y,7.096),.131,'concrete',9 if m.lod==0 else 6)
    m.rod((0,y,6.23),(0,-.48,5.972),.042,'alloy',6)
    m.rod((0,y,5.018),(0,.908,6.045),.038,'alloy',5)
    m.rod((0,1.151,5.918),(0,0,5.266),.024,'frame',4)
    if m.lod==2:return
    m.rod((0,y,-.19),(0,y,.366),.221,'concrete',7)
    for z in (5.004,6.19,6.474):
        m.rod((0,y,z),(0,y,z+.067),.152,'ink',7)
    for z in (5.242,5.943):
        m.box(0,0,z+.03,.122,.091,.062,'rail')
    m.rod((0,y,6.631),(0,3.966,6.631),.043,'frame',5)
    m.rod((0,3.848,6.631),(0,3.848,6.921),.081,'ivory',6)
    m.box(-.132,y,2.174,.051,.222,.316,'white')
    if m.lod:return
    for j in range(6):
        x=1.83+j*.112
        m.rod((0,x,5.972+.07*x),(0,x+.047,5.975+.07*x),.099,'ivory',7)
    for j in range(9):
        z=2.52+.362*j
        m.rod((0,y,z),((1 if j%2 else -1)*.309,y,z),.014,'rail',5)
    for j in range(3):m.box(-.16,y,2.122+j*.06,.006,.14 if j==0 else .087,.016,'ink')

def masonry(m,stone=False):
    # An actual aperture. Radius of the clear opening is 2.62 m. Width
    # remains below the minimum centre distance of the two separate bores.
    wall='concrete' if stone else 'rust'
    band='frame' if stone else 'varnish'
    n=(28,16,10)[m.lod]
    def pt(j,d):
        a=(j/n-.5)*pi
        return ((2.62+d)*sin(a),3.248+(2.9+d)*cos(a))
    for i in range(n):
        m.part='voussoir %02d'%i
        a,b=pt(i,0),pt(i+1,0)
        c,d=pt(i+1,.41),pt(i,.41)
        m.prism('x',-.245,.42,[a,b,(b[0],7.31),(a[0],7.31)],wall,.836)
        m.prism('x',-.342,.10,[a,b,c,d],band if i%3 else wall,.891)
        if m.lod<2:
            m.rod((-.362,*a),(-.362,*d),.016,'render',4,ao=.801)
            m.rod((-.399,*d),(-.399,*c),.056,'concrete',5)
    m.part='wing walls'
    for e in [-1,1]:
        m.box(.055,3.37*e,3.51,.663,1.5,7.6,wall,.867)
        m.box(-.259,2.822*e,1.459,.214,.403,3.582,'concrete',.62)
        m.box(-.294,2.931*e,3.249,.322,.636,.171,'asphalt')
        m.box(-.198,3.856*e,3.603,.44,.386,7.289,band,.87)
        m.box(-.219,3.86*e,.303,.749,.493,1.211,'concrete',.604)
        if m.lod<2:
            for j in range(1,41,2 if stone else 1):
                m.box(-.279,3.335*e,j*.181,.024,.687,.016,'concrete' if not stone else 'asphalt',.72)
            m.box(-.429,3.07*e,4.533,.188,.047,.927,'frame')
            m.box(-.478,3.07*e,4.556,.229,.16,.19,'ink')
    m.box(-.246,0,7.247,.711,8.29,.169,'concrete',.721)
    m.box(-.158,0,7.485,1.024,8.431,.227,band)
    m.box(-.522,0,6.916,.291,1.164,.606,'frame')
    if m.lod<2:
        for j in range(4):m.box(-.68,-.314+j*.207,6.919,.014,.043,.247,'bronze')
        m.box(-.392,0,6.478,.12,.467,.365,'concrete')
        m.rod((-.424,-2.484,4.372),(-.424,-2.694,3.093),.034,'ink',5)
        m.rod((-.437,-2.694,3.093),(-.437,-3.16,.17),.035,'rubber',5)

def brick(m):masonry(m,False)
def ashlar(m):masonry(m,True)

def shaft(m):
    """12.5 m single-line tunnel. Sparsely lit right wall and rail glints."""
    n=[20,14,10][m.lod]
    arc=[(-2.62,-.31)]+[(2.62*sin(pi*(j/n-.5)),3.248+2.9*cos(pi*(j/n-.5))) for j in range(n+1)]+[(2.62,-.31)]
    for i,((y,z),(u,v)) in enumerate(zip(arc,arc[1:])):
        # Inward facing lining. There is no separate light per segment.
        mat='ink' if i==0 or i==n+1 else 'undercar'
        m.face([(0,u,v),(12.5,u,v),(12.5,y,z),(0,y,z)],mat,ao=.142,smooth=i not in (0,n+1))
        if not m.lod:
            m.rod((.36,y*.987,z*.991),(.36,u*.987,v*.991),.033,'asphalt',4,ao=.273)
    for e in [-1,1]:
        m.box(6.25,e*2.287,.19,12.5,.657,.61,'frame',.23)
        m.box(6.25,e*2.493,1.602,12.5,.123,.123,'rubber',.72)
        if m.lod<2:
            for j in range(4):
                m.box(6.248,e*2.526,1.116+.124*j,12.52,.073,.061,'rubber',.64)
            for j in range(2):m.box(3.125+j*6.25,e*2.46,1.36,.049,.183,.864,'frame',.67)
    m.box(5.96,2.48,3.715,1.195,.196,.174,'frame',.4)
    m.box(5.967,2.364,3.698,1.056,.089,.064,'lamp')
    if m.lod<2:
        skin(m,'y',-1,(5.713,2.614,2.955),2.187,1.289,'asphalt',.29,ao=.33)
        m.box(11.714,2.494,2.154,.088,.126,.397,'lamp')
        m.box(11.714,2.494,2.03,.099,.133,.098,'green')

def buffer(m):
    for e in [-1,1]:
        m.rod((0,.56*e,.234),(1.13,.56*e,1.091),.071,'rust',6)
        m.rod((1.441,.56*e,.211),(1.13,.56*e,1.112),.071,'rail',6)
    m.box(1.09,0,1.161,.233,2.219,.247,'brown')
    m.box(1.202,0,1.163,.057,2.11,.21,'yellow')
    for i in range(6):
        m.part='reflector %02d'%i
        m.box(1.24,-.941+i*.341,1.161,.021,.161,.209,'ink')
    m.rod((.931,0,.194),(.931,0,2.09),.059,'rail',6)
    m.box(.987,0,1.91,.069,.41,.381,'white')
    for s in (-1,1):m.rod((1.048,-.186,1.91-.167*s),(1.048,.186,1.91+.167*s),.027,'ink',5)
    m.rod((1.08,0,2.33),(1.142,0,2.33),.084,'red',9)

def embankment(m):
    # Terrain lip follows the toe at y=0, top at y=7.5. Roughness repeats
    # at a much smaller wavelength than the 25 m span. No floating lot bases.
    from scenery import crown
    r=random.Random(525)
    n=[24,13,8][m.lod];rows=[]
    for j,(y,z) in enumerate([(0,-.292),(.57,-.093),(1.7,.075),(4.9,3.86),(7.5,5.518),(13,5.74),(18,-.53)]):
        row=[]
        for i in range(n+1):
            x=26.75*(i/n-.5)
            s=sin(i*pi/n)
            q=y+r.uniform(-.416,.416)*s
            row.append((x,q,z+r.uniform(-.283,.471)*s))
        rows.append(row)
    for j,(a,b) in enumerate(zip(rows,rows[1:])):
        for i in range(n):
            mat=['grass','grass','hedge','leaf','grass','leaf3'][j]
            v=r.uniform(.59,.75)
            m.face([a[i],a[i+1],b[i+1],b[i]],mat,ao=[v-.1,v-.05,v+.116,v+.213],smooth=True)
    if m.lod==2:return
    for j in range(14 if not m.lod else 7):
        x=r.uniform(-12.,12.);y=r.uniform(1.88,7.4)
        z=min(5.46,(y-1.7)*1.06)
        crown(m,r,x,y,z,r.uniform(1.38,2.03),1.239,r.uniform(.77,1.571),
              r.choice(['leaf','leaf3','hedge','leaf2']),5,3)

def grit(m):
    # A strip of trackside grass and weeds. Far LOD keeps the drainage strip.
    from scenery import save_array
    r=random.Random(673)
    for j in range(6):
        x=-5.277+j*2.116
        skin(m,'z',1,(x,0,-.229),2.133,2.136,'grass',ao=r.uniform(.61,.978))
    if m.lod==2:return m.build()
    g=Mesh('Prefab_FieldGrass',m.lod)
    for j in range(4 if m.lod else 15):
        x=r.uniform(-.265,.265);y=r.uniform(-.84,.84)
        h=r.uniform(.197,.733)
        e=.038 if not m.lod else .085
        v=[(x-e,y,-.251),(x+e,y-.086,-.248),(x+.124,y+.134,h-.168)]
        g.face(v,r.choice(['leaf2','grass','hedge']),ao=[.42,.54,1.])
        g.part='other';g.face(v[::-1],'grass',ao=[1.,.44,.48]);g.part='structure'
    return save_array(m,[(g,26,12.5/26,-6.01,True)])

def road(m):
    for j in range(6):
        x=(j-2.5)*4.28
        skin(m,'z',1,(x,0,-.134),4.326,6.983,'asphalt',ao=.74)
        if j%2:skin(m,'z',1,(x,0,-.121),3.74,.117,'render')
    for s in (-1,1):
        m.box(0,3.351*s,-.13,25.56,.174,.17,'concrete')
        skin(m,'z',1,(0,s*3.087,-.122),25.56,.105,'white')
        m.box(0,s*4.052,-.126,25.56,1.146,.237,'render',.671)
    if not m.lod:
        m.box(0,-3.842,.719,25.341,.092,.182,'white')
        for i in range(10):m.box(-11.25+i*2.5,-3.842,.371,.067,.061,.764,'concrete')

def viaduct(m):
    # Skewed road over the railway. Origin on track centre.
    m.box(0,0,8.994,11.012,47,.567,'concrete')
    for j in range(6):m.box(-4.739+j*1.9,0,8.182,.414,47,1.316,'sage',.71)
    for side in (-1,1):
        m.box(side*5.317,0,9.544,.373,47,.71,'render')
        for i in range(2):m.box(side*5.317,0,10.087+i*.351,.074,47,.06,'metal')
        if m.lod<2:
            for j in range(24):m.box(side*5.317,-23+j*2,10.164,.071,.092,.654,'metal')
            for j in range(19):m.box(side*4.946,-22.5+j*2.49,8.18,.12,.127,1.357,'sage')
    for y in (-10.01,11.79):
        m.box(0,y,3.269,3.446,1.8,7.14,'concrete')
        m.box(0,y,7.064,10.332,1.945,.951,'concrete')
        for s in (-1,1):
            m.prism('y',y-.85,y+.85,[(s*1.651,4.918),(s*4.484,6.674),(s*1.566,6.892)],'concrete')

def crossing(m):
    # One deck panel per road. Rail heads remain above the rubber surround.
    m.box(0,0,.179,6.373,1.006,.112,'undercar')
    for s in (-1,1):
        m.box(0,s*1.313,.143,6.373,1.361,.177,'asphalt')
        for x in (-2.74,2.74):
            skin(m,'z',1,(x,1.33*s,.234),.135,1.315,'render')
        m.box(0,s*.812,.226,6.374,.067,.018,'rubber')

def gate(m):
    # Faces the rail from the positive y side. Separate approach slabs keep
    # the road length independent of the number of tracks.
    m.box(0,6.718,-.068,6.361,13.491,.584,'asphalt')
    for x in (-2.741,2.741):
        skin(m,'z',1,(x,6.718,.231),.131,13.491,'white')
    m.box(3.542,1.197,.672,.611,.513,.958,'yellow')
    m.rod((3.513,1.202,.256),(3.513,1.202,4.814),.074,'ink',8)
    for j in range(8):
        z=.459+j*.511
        m.rod((3.513,1.202,z),(3.513,1.202,z+.244),.081,'yellow',7)
    for s in (-1,1):
        m.rod((2.899,1.202,4.129+s*.593),(4.117,1.202,4.129-s*.593),.092,'yellow',5)
        m.rod((3.511+s*.24,1.064,3.184),(3.511+s*.24,1.393,3.184),.193,'ink',10)
        m.rod((3.511+s*.24,1.049,3.184),(3.511+s*.24,1.066,3.184),.121,'red' if s==1 else 'wine',10)
        m.rod((3.511+s*.24,1.396,3.184),(3.511+s*.24,1.412,3.184),.119,'red' if s==1 else 'wine',10)
    for i in range(18):
        m.part='barrier %02d'%i
        m.box(3.375-i*.351,1.321,1.056,.351,.078,.079,'yellow' if i%2 else 'ink')
    if m.lod<2:
        m.box(-3.653,1.242,.699,.637,.7,.991,'concrete')
        m.box(-3.655,1.22,1.211,.714,.84,.072,'metal')
        for i in range(4):
            m.box(3.518,1.221,4.147+i*.209,.158,.196,.116,'ink')
        for s in (-1,1):m.box(-3.8*s,2.091,.627,.132,3.873,.197,'white')

def motor(m):
    # Original compact car with inset lamps and window pillars.
    m.panel('z',(0,0,.537),3.713,1.548,.233,.695,'white',.061)
    m.box(0,0,.291,3.399,1.473,.151,'ink')
    m.prism('y',-.717,.717,[(-1.513,.839),(-1.124,1.431),(.672,1.431),(1.314,.839)],'cabglass')
    m.panel('z',(-.223,0,1.443),1.943,1.45,.181,.089,'alloy')
    for e in (-1,1):
        for x in [-1.159,1.159]:
            m.rod((x,e*.607,.316),(x,e*.81,.316),.318,'rubber',12 if not m.lod else 7)
            m.rod((x,e*.817,.316),(x,e*.826,.316),.186,'metal',8)
        m.box(-.341,e*.726,1.112,.086,.051,.572,'white')
        m.rod((-1.496,e*.704,.824),(-1.107,e*.704,1.448),.041,'white',5)
        m.rod((1.301,e*.704,.824),(.67,e*.704,1.443),.044,'white',5)
        m.box(1.863,e*.554,.673,.026,.304,.137,'lamp')
        m.box(-1.864,e*.519,.666,.026,.344,.136,'red')
        if not m.lod:
            m.box(.697,e*.817,1.003,.233,.179,.12,'metal')
            m.box(-.169,e*.778,.821,.206,.033,.044,'frame')
            m.box(e*1.861,0,.482,.027,.421,.148,'yellow')
    skin(m,'z',1,(0,0,.006),3.318,1.55,'rubber',.244,ao=.316)

def items():
    return [('Way'+name,fn) for name,fn in [
        ('Track',running),('Wire',wire),('Mast',mast),('Brick',brick),('Stone',ashlar),
        ('Shaft',shaft),('Stop',buffer),('Bank',embankment),('Grass',grit),
        ('Road',road),('Flyover',viaduct),('Deck',crossing),('Gate',gate),('Motor',motor)]]

def leaf_quad(m,x,y,z,w,h,angle,rect,bright=1.,bend=.0):
    # UVs deliberately bypass the 64-colour opaque atlas.
    l,t,a,b=rect
    u0,u1=(l+2)/2048,(l+a-2)/2048
    v0,v1=1-(t+b-2)/2048,1-(t+2)/2048
    dx,dy=w*.5*cos(angle),w*.5*sin(angle)
    ox,oy=-bend*sin(angle),bend*cos(angle)
    m.face([(x-dx,y-dy,z),(x+dx,y+dy,z),(x+dx+ox,y+dy+oy,z+h),(x-dx+ox,y-dy+oy,z+h)],
           'Leaf',[(u0,v0),(u1,v0),(u1,v1),(u0,v1)],ao=[.41*bright,.47*bright,.98*bright,bright])

def leafy(m,typ):
    species=[(0,0,1024,1024),(1024,0,1024,1024),(0,1024,512,512),(512,1024,512,512)]
    n=[4,3,2][m.lod]
    w,h=[(9.713,9.96),(8.311,11.18)][typ]
    for i in range(n):
        leaf_quad(m,0,0,-.321,w*(1-.056*(i%2)),h,pi*i/n,species[(typ+i*2)%4],.956 if i else .84)
    if not m.lod:
        # Offset secondary shoots to break up the intersection of the cards.
        for j in range(3):
            a=j*2.399
            leaf_quad(m,1.254*cos(a),1.312*sin(a),2.692,4.736,2.941,a,(1024,1024,1024,512),.76,.931)

def hedge(m):
    n=[5,3,2][m.lod]
    for j in range(n):
        leaf_quad(m,0,.18*(-1)**j,-.233,6.543 if j<2 else 3.88,2.324,.333+j*pi/n,
                  (1024,1024+512*(j%2),1024,512),1.-.071*j,.24)

def weeds(m):
    r=random.Random(217)
    n=[9,6,4][m.lod]
    for i in range(n):
        x=12.5*((i+.5)/n-.5)
        leaf_quad(m,x,r.uniform(-.393,.36),-.297,3.171 if m.lod else 2.544,r.uniform(.625,1.242),
                  (-1 if i%2 else 1)*.607,(0,1536,1024,512),1.,r.uniform(-.29,.23))
    if m.lod<2:
        for i in range(5):
            leaf_quad(m,i*2.5-4.84,r.uniform(-.48,.47),-.266,1.958,.735,r.uniform(-.39,.37)+pi*.5,
                      (0,1536,1024,512),.751)

def crest(m):
    """Solid cut, toe wings and scrub cap, sitting above a single portal."""
    from scenery import crown
    r=random.Random(1117)
    n=(19,14,9)[m.lod]
    rows=[]
    for j,(x,z) in enumerate([(-.32,7.346),(.95,8.433),(3.53,10.41),(7.95,13.331),
                              (11.61,14.888),(17.,13.149),(23.04,12.21),(32.,7.311)]):
        row=[]
        for i in range(n+1):
            y=(i/n-.5)*19.77
            d=r.uniform(-.617,.689)*min(1,j*.56)
            row.append((x+r.uniform(-.62,.614)*min(1,j),y,z+d+.672*sin(x*.69+y*.458)*min(1,j)))
        rows.append(row)
    for a,b in zip(rows,rows[1:]):
        for i in range(n):
            m.face([a[i],b[i],b[i+1],a[i+1]],'hedge' if i%3 else 'leaf3',ao=r.uniform(.58,.867),smooth=True)
    # Outer top has a return above the cap coarse enough to hide seams.
    m.box(11.5,0,6.994,23.042,15.986,1.357,'hedge',.45)
    if m.lod==2:return
    for i in range(n):
        x,y,z=rows[2+i%4][i]
        crown(m,r,x,y,z-.365,2.823,1.925,r.uniform(.71,1.747),
              r.choice(['hedge','leaf3','leaf']),5,3)

def wing(m):
    # One outside buttress. The adjoining bore starts outside its footprint.
    m.prism('x',.045,17.41,[(-.15,-.592),(8.9,-.592),(8.9,9.533),(1.051,8.117),(-.15,7.305)],'hedge',.693)
    m.prism('y',.013,4.911,[(.052,-.57),(-4.391,-.57),(-4.39,2.14),(.052,7.348)],'concrete',.581)
    for y in [.073,2.287,4.908]:
        m.rod((-4.391,y,2.083),(.039,y,7.285),.145,'asphalt',5)
    for i in range(4):
        m.box(-4.394,.59+i*1.053,1.018,.075,.161,2.163,'frame',.751)
    m.box(-4.433,2.462,2.173,.304,5.143,.159,'concrete')

def strip(m):
    # Mixed rough verge, drainage and sandy maintenance path. Placed
    # between the ballast shoulder and the local road or property boundary.
    r=random.Random(98)
    for k in range(8):
        x=(k-3.5)*3.236
        for y,w,z,mat in [(0,1.163,-.218,'gravel'),(1.202,1.26,-.21,'grass'),(2.816,2.116,-.213,'grass')]:
            skin(m,'z',1,(x,y,z),3.239,w,mat,ao=r.uniform(.55,.824))
    m.box(0,.634,-.159,25.904,.21,.116,'asphalt',.74)
    m.box(0,.762,-.164,25.915,.094,.164,'concrete',.81)
    if not m.lod:
        for i in range(12):
            m.box(i*2.142-11.75,.564,-.071,2.116,.327,.056,'concrete',.681)

def lawn(m):
    r=random.Random(1166)
    n=[10,7,4][m.lod]
    for i in range(n):
        for j in range(n):
            x,y=25.*(i/n-.5),25.*(j/n-.5)
            span=25/n
            shade=.73+.081*cos(x*.52+y*.31)+r.uniform(-.091,.092)
            m.face([(x,y,0),(x+span,y,0),(x+span,y+span,0),(x,y+span,0)],'grass',
                   ao=[shade*.75,shade*.83,shade,shade*.89])

def relief_items():
    return [('LeafOak',lambda m:leafy(m,0)),('LeafElm',lambda m:leafy(m,1)),
            ('LeafBush',hedge),('LeafGrass',weeds),('WayCrest',crest),
            ('WayWing',wing),('WayVerge',strip),('WayLawn',lawn)]
