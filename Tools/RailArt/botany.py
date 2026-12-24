"""Three levels of editable rail-side plants. Metres, native local Z up.
Trunks and roots have circumference, young shoots grow out of branch ends.
Wind weight is independent of the pigment and per-vertex ambient occlusion.
"""
from math import pi,sin,cos,sqrt
import random
from mathutils import Vector
from plant_regions import uv,BARK,SHOOTS,TUFTS,CANOPY,BLADES,BLOOM,PLUME,FERN,VINE

def V(x,y,z):return Vector((x,y,z))
def radial(a,r=1.,z=0.):return V(cos(a)*r,sin(a)*r,z)
def pigment(value,flex=0.,warm=0.):
    return (min(1.,value*(1.+warm)),min(1.,value),min(1.,value*(1.-warm)),flex)
def emit(m,rect,rows,soft=True):
    for a,b in zip(rows,rows[1:]):
        for i in range(len(a)-1):
            four=(a[i],a[i+1],b[i+1],b[i])
            m.face([v[0] for v in four],'Leaf',[uv(rect,*v[1]) for v in four],
                   ao=[v[2] for v in four],smooth=soft)

def spray(m,rect,p,az,width,height,out=.0,curl=.0,shade=1.,tilt=.0,detail=1,weight=.78,warm=.0):
    # Fold the shoot around its stem and turn the tip towards the light.
    # p is its rooting point. Vines are anchored to their top edge.
    vine=rect==VINE
    grid=[]
    for t in ((0.,.54,1.) if detail==2 else (0.,1.)):
        row=[]
        origin=p+radial(az,out*t+curl*t*t,height*t)+radial(az+pi*.5,tilt*t*t)
        for u in ((0.,.50,1.) if detail else (0.,1.)):
            d=u-.5
            q=(origin+radial(az+pi*.5,width*d)+
               radial(az,width*abs(d)*(.128+.19*t),-.089*t*abs(d)*height))
            value=shade*(.554+.437*t+.063*d if not vine else .881-.279*t)
            col=pigment(value,weight*t,warm)
            row.append((q,(u,1.-t if vine else t),col))
        grid.append(row)
    emit(m,rect,grid)

def wood(m,spine,radii,n,brightness):
    # A common angular frame prevents a visible seam in a bent limb.
    axis=(spine[-1]-spine[0]).normalized()
    u=axis.cross(V(1,0,0) if abs(axis.x)<.75 else V(0,1,0)).normalized()
    v=axis.cross(u).normalized()
    rows=[]
    for j,(p,r) in enumerate(zip(spine,radii)):
        t=j/(len(spine)-1)
        row=[]
        for k in range(n+1):
            a=2*pi*(k%n)/n
            q=p+(u*cos(a)+v*sin(a))*r*(1.+.079*sin(3.*a+.46))
            row.append((q,(k/n,t),pigment(brightness*(.722+.244*t+.083*cos(a)))))
        rows.append(row)
    emit(m,BARK,rows)

def tree(m,kind):
    # Oak-like low spreading crown versus a taller vase-shaped silhouette.
    r=random.Random(214161+923*kind);R=r.uniform
    lod=m.lod
    H,Rc=[(9.26,3.927),(11.13,3.372)][kind]
    m.part='bole'
    p=V(0,0,-.484);spine=[p]
    direction=r.uniform(-pi,pi)
    for f in (.06,.214,.363,.53,.66,.794):
        p=radial(direction+1.6*f,.63*f,H*f)
        spine.append(p)
    radii=[.402,.288,.224,.167,.139,.091,.041]
    if lod==2:
        wood(m,[spine[0],spine[2],spine[4]],[.332,.203,.086],4,.81)
    else:wood(m,spine,radii,7 if not lod else 5,.94)
    if not lod:
        for j in range(6):
            a=j*2*pi/6+.23
            foot=spine[1]
            wood(m,[foot,radial(a,.32,-.04),radial(a,.746,-.31)],[.103,.113,.031],4,.632)
    # Share primary geometry between LODs. Mid and far shoots condense
    # several forked sprays into a single pre-lit foliage aggregate.
    for j in range(15):
        m.part='scaffold_%02d'%j
        band=j//5
        a=2.399963*j+R(-.236,.226)
        root=spine[2+band]
        rad=Rc*R(.573,.845)*(1.-band*.14)
        z=H*(.387+band*.154+R(-.041,.094)+kind*.04)
        elbow=root.lerp(radial(a,rad,z),.489)+radial(a+.93,.247,.309)
        end=radial(a,rad,z)
        if lod<2:
            size=R(.051,.093)
            wood(m,[root,elbow,end],[size,size*.668,size*.197],5 if not lod else 3,.792)
        else:r.random()
        shade=R(.86,1.)*(.803+.093*band)
        if lod==2:
            if j%5 in (1,3):continue
            spray(m,CANOPY[kind],end-radial(a,.815,.973),a,4.221,3.594,.724,.391,shade,detail=0,weight=.1)
        elif lod==1:
            spray(m,CANOPY[kind],elbow-radial(a,.0,.359),a,4.241,3.264,.983,.294,shade,detail=1,weight=.36)
            spray(m,CANOPY[kind],end-radial(a,.494,.343),a+1.171,3.217,2.721,.412,.404,shade,detail=0,weight=.365)
        else:
            tw=random.Random(j+kind*1954)
            for sign in (-1,1):
                child=end+radial(a+sign*.95,tw.uniform(.49,1.17),tw.uniform(.456,1.126))
                wood(m,[elbow,end.lerp(child,.24),child],[.043,.036,.009],4,.934)
                for side in (-1,1):
                    wing=a+side*.711+sign*.904
                    # The fine canopy cells keep a leaf at hand size. A single
                    # shoot cell stretched over a metre read as a cabbage.
                    spray(m,CANOPY[kind if tw.random()<.71 else 1-kind],
                          child-V(0,0,.31),wing,tw.uniform(1.93,2.67),tw.uniform(1.09,1.93),
                          .616,tw.uniform(-.24,.41),shade*tw.uniform(.87,1.11),.226*side,2,.714)
            spray(m,CANOPY[kind],elbow-V(0,0,.306),a,3.967,3.114,.649,.788,shade*.761,.1,2,.407)
            spray(m,CANOPY[kind],end-V(0,0,.313),a,2.837,1.564,1.312,.123,shade,.011,2,.764)
    m.part='leader'
    for j in range([7,4,3][lod]):
        a=2.399*j+.918
        spray(m,CANOPY[kind],spine[-1]-V(0,0,.844),a,3.779,H*.267,.64,.338,.974,
              .123,0 if lod==2 else 1,.45)


def bush(m):
    r=random.Random(920);R=r.uniform
    for i in range(7):
        m.part='stool_%02d'%i
        x=(i-3)*.786+R(-.21,.21)
        y=R(-.284,.274)
        p=V(x,y,-.287);a=R(-pi,pi)
        h=R(1.066,2.192)
        foot=radial(a,.213,.8*h)+p
        if m.lod==2:
            if i%2:continue
            spray(m,CANOPY[i%2],p,pi*.5+.81*cos(a),3.183,h,.31,-.06,.858,detail=0)
        else:
            wood(m,[p,foot],[.046,.009],4 if m.lod==0 else 3,.723)
            for j in range(4 if m.lod==0 else 2):
                tw=random.Random(i*107+j)
                b=a+j*2.399
                spray(m,CANOPY[(i+j)%2],
                      p+radial(b,.116,h*.125),b,tw.uniform(1.472,2.13) if not m.lod else 2.34,
                      h*tw.uniform(.791,1.),.567,.14,tw.uniform(.794,.989),.16,
                      2 if not m.lod else 0,.67,tw.uniform(-.13,.09))
            if not m.lod:
                spray(m,FERN,p,a+.137,1.197,.871,.43,-.07,.971,.021,2,.812)

def blade(m,p,a,h,w,rect,arch,shade,warm,wide=False):
    # A shallow V in cross-section and a second-order bend downwind. Bend
    # follows height across the two halves, preventing tip separation.
    rows=[]
    for t in ((0.,.36,.71,1.) if wide else (0.,.594,1.)):
        row=[]
        stem=p+radial(a,h*(.076*t+arch*t*t),h*(t-arch*.456*t**3))
        for u in ((0.,.5,1.) if wide else (0.,1.)):
            d=(u-.5)
            q=stem+radial(a+pi*.5,d*w*(1.115-t**1.65),-abs(d)*w*.274*(1.-t))
            col=pigment(shade*(.38+.597*t+.071*d),t*.863,warm)
            row.append((q,(u,t),col))
        rows.append(row)
    emit(m,rect,rows,False)

def verge(m,kind=0):
    # Two different growing conditions: gravel-side dry clumps and denser
    # damp grass below the cutting. Tie positions to the same seed at all LODs.
    r=random.Random(9202+kind*727);R=r.uniform
    count=(24,15,9)[m.lod]
    for i in range(count):
        m.part='grass_%02d'%i
        x=12.5*((i+.5)/count-.5)+R(-.073,.079)
        p=V(x+R(-.105,.123),R(-.371,.388),-.293)
        h=R(.484,.816)*(.81+.18*cos(x*2.439)+.123*sin(x*3.71))*(1.+kind*.21)
        a=(pi+.641 if i%2 else -.739)+R(-.331,.348)
        typ=r.choice([0,0,1,2,1,0] if not kind else [0,1,0,1,0])
        w=R(.681,.987)*(1.,1.364,1.789)[m.lod]
        spray(m,TUFTS[typ],p,a,w,h,.07,.087,R(.57,.817),.12,
              (2,1,0)[m.lod],.94,R(-.067,.092))
        if m.lod<2:
            sp=V(x,R(-.392,.383),-.306)
            spray(m,TUFTS[r.choice([0,0,1,2])],sp,a+1.45,.986,h*.936,-.04,.277,R(.68,.907),
                  -.1,1 if not m.lod else 0,.895)
            if i%3==1:
                spray(m,r.choice([FERN,PLUME,PLUME,FERN]),p,a-.73,h*.792,h*1.476,.012,.159,
                      .984,.072,2 if not m.lod else 0,1.)
    # Along a well-drained shoulder occasional flowers are centimetre-scale
    # accents. Keep any broad leaflets below the narrow-bladed seed heads.
    if not m.lod:
        for j in range(3 if kind else 1):
            p=V(R(-5.93,5.93),R(-.227,.237),-.267)
            spray(m,BLOOM,p,R(0.,pi),R(.093,.186),R(.274,.391),.09,.05,.724,.02,1,.75)
    # Individual sharp silhouettes nearest to the ballast.
    for j in range((39,7,0)[m.lod]):
        m.part='basal_blades_%02d'%j
        p=V(12.5*(r.random()-.5),R(-.628,.578),-.259)
        h=R(.233,.81)*(1.+kind*.182)
        for k in range(7 if not m.lod else 3):
            a=k*2.399+R(-.121,.128)
            sel=r.choice([0,1,1,2,3,0])
            blade(m,p+radial(a,R(.018,.093)),a,h*R(.451,1.257),R(.009,.029),
                  BLADES[sel],R(.214,1.12),R(.761,.99),R(-.107,.099),not m.lod and k<2)

def bank(m):
    # Coordinates and grade follow peninsula.embankment. Where the surface
    # varies the stems start below it to avoid suspended plants.
    r=random.Random(877);R=r.uniform
    for j in range((89,46,18)[m.lod]):
        m.part='scarp_%02d'%j
        x=R(-12.67,12.67);y=R(1.94,7.81)
        z=.081+max(0.,min(3.2,y-1.7))*1.183+max(0.,min(2.6,y-4.9))*.638
        a=-pi*.5+R(-1.471,1.422)
        w=R(1.531,2.709)*(1.,1.43,2.061)[m.lod]
        h=R(.941,1.628)*(1.,1.238,1.469)[m.lod]
        p=V(x,y,z-.382)
        spray(m,CANOPY[j%2],p,a,w,h,.138,.357,R(.62,.894),R(-.47,.44),(1,1,0)[m.lod],.561)
        if m.lod<2:
            # Project ground-hugging tangles *along* the slope. Roots are
            # below the grade. Cross shoots keep the silhouette broken.
            spray(m,SHOOTS[r.choice([0,0,2,1,2])],p+V(0,-.35,.371),R(1.161,1.991),
                  R(1.162,2.638),R(.951,1.718),.716,-.14,R(.57,.844),.27,1,.367)
        if not m.lod:
            spray(m,SHOOTS[j%4],p+V(0,-.08,.12),a-.316,w*.634,h,.432,.117,.789,.059,2,.713)
    if m.lod<2:
        for j in range((38,14)[m.lod]):
            p=V(R(-12.34,12.34),R(.96,2.91),-.343)
            spray(m,FERN if j%3 else TUFTS[1],p,-pi*.5+R(-.55,.813),
                  R(1.01,1.935),R(.87,1.511),.61,.235,.937,.19,(2,0)[m.lod],.989)

def ivy(m):
    # Root datum lies at the top of the retaining wall. Face runs along Y.
    r=random.Random(1291);R=r.uniform
    for j in range((10,7,4)[m.lod]):
        m.part='creeper_%02d'%j
        p=V(-.021,(j+.5)*4.382/(10,7,4)[m.lod]-2.191,R(-.025,.044))
        spray(m,VINE,p,pi+R(-.25,.25),R(.641,1.335)*(1.+m.lod*.237),
              -R(.571,1.75),.141,.03,R(.78,1.),.023,(2,1,0)[m.lod],.835)
        if m.lod<2:
            spray(m,SHOOTS[j%4],p+V(.23,0,-.241),pi+R(-.69,.69),1.191,.871,.522,.066,
                  .943,.103,1,.616)

def parts():
    return [('LeafOak',lambda m:tree(m,0)),('LeafElm',lambda m:tree(m,1)),
            ('LeafBush',bush),('LeafGrass',verge),('LeafSedge',lambda m:verge(m,1)),
            ('LeafBank',bank),('LeafVine',ivy)]
