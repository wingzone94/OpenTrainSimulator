"""Original, metre-space station and tunnel modules for the compressed route.
Station references and dimensions with known uncertainty are in docs/Revision2/Route.md.
x runs towards Chiba, y is right. 12.5 m modules share endpoints and 6.25 m rail chords.
"""
from math import cos,sin,pi,sqrt,exp
from mesh import Mesh,setup,save
from mathutils import Vector

def bake(m,lines,period=4.,power=.69,ambient=.07,bounce=.38):
    """Bake irradiance of a periodic row of practical lights into corner alpha.
    RGB retains the original AO. Nonstation enamel defaults to alpha one.
    Rasterizing a gradient avoids runtime point lights and scene recaptures.
    """
    result=[]
    for part,pts,mat,tex,ao,smooth in m.data:
        v=Vector(pts[0]);normal=(Vector(pts[1])-v).cross(Vector(pts[-1])-v).normalized()
        tint=[]
        for pos,a in zip(pts,ao):
            x,y,z=pos
            factor=ambient
            for ly,lz in lines:
                dx=(x%period)-period/2
                dy=ly-y;dz=lz-z
                d2=dx*dx+dy*dy+dz*dz
                axis=(dx*normal.x+dy*normal.y+dz*normal.z)/sqrt(max(.001,d2))
                term=(bounce+(1-bounce)*max(0.,axis))*power/(1+d2*.102)
                factor+=term*(1 if z<=lz else .56)
            if mat in ('lamp','amber','pilot','led'):factor=0.
            if mat=='ink':factor*=.45
            tint.append((a*.985,a*.996,a,1-min(.955,factor)))
        result.append((part,pts,mat,tex,tint,smooth))
    m.data=result

def track(m):
    m.part='floating track slab, trough and fasteners'
    m.box(3.125,0,-.128,6.28,3.82,.23,'asphalt',.52)
    for s in (-1,1):
        y=.566*s
        m.box(3.125,y,.146,6.279,.071,.164,'rust',.86)
        m.box(3.125,y,.232,6.278,.063,.020,'trim')
        if m.lod<2:m.box(3.125,y,.103,6.27,.137,.031,'frame',.78)
        m.box(3.125,1.635*s,.051,6.27,.211,.191,'concrete',.62)
    if m.lod<2:
        for n in range(10):
            x=(n+.5)*.625
            m.box(x,0,.033,.222,2.172,.106,'concrete',.81)
            if not m.lod:
                for s in (-1,1):
                    m.box(x,.566*s,.087,.235,.263,.042,'undercar')
                    for d in (-1,1):m.box(x,.566*s+.098*d,.106,.097,.044,.061,'frame')
    else:m.box(3.125,0,.026,6.25,2.147,.118,'concrete',.74)
    m.part='rigid overhead conductor'
    m.box(3.125,0,5.249,6.29,.064,.087,'bronze')
    if not m.lod:
        m.box(3.125,0,5.313,6.27,.152,.049,'alloy')
    bake(m,[(-1.99,2.08)],6.25,.31,.11)

def bore(m):
    r=3.23;cy=2.763
    m.part='circular lining'
    n=[36,24,16][m.lod]
    def point(x,j,rad=r):return (x,rad*cos(j*2*pi/n),cy+rad*sin(j*2*pi/n))
    for j in range(n):
        if sin((j+.5)*2*pi/n)<-.88:continue
        for a,b in [(0,6.25),(6.25,12.5)]:
            m.face([point(a,j),point(b,j),point(b,j+1),point(a,j+1)],'concrete',
                   ao=[.67,.78,.79,.69],smooth=True)
        if m.lod==0 or (m.lod==1 and j%2==0):
            for x in ([.11,2.58,5.04,7.54,9.97] if not m.lod else [.11]):
                m.face([point(x,j,r-.018),point(x+.034,j,r-.018),
                        point(x+.034,j+1,r-.018),point(x,j+1,r-.018)],'frame',ao=.46)
    m.part='arc brackets and cable ducts'
    for s in (-1,1):
        m.box(6.25,s*2.128,.396,12.58,.782,.274,'concrete',.68)
        m.box(6.25,s*2.07,.099,12.59,.491,.51,'asphalt')
        m.box(6.25,s*1.771,.526,12.55,.062,.029,'render',.84)
        m.box(6.25,s*2.94,2.16,12.58,.119,.138,'roof')
        if m.lod<2:
            for i in range(3 if m.lod else 5):
                z=1.05+i*.179;y=(sqrt(r*r-(z-cy)**2)-.244)*s
                m.rod((-.02,y,z),(12.52,y,z),.048 if i<3 else .033,'rubber' if i%2 else 'frame',6,caps=False)
            for x in [1.,4.,7.,10.]:
                m.box(x,s*2.642,1.476,.063,.082,1.437,'metal')
                m.box(x,s*2.7,.838,.065,.732,.073,'frame')
        if s==-1:
            m.box(6.25,-3.011,2.405,1.24,.127,.172,'ink')
            m.box(6.25,-2.926,2.399,1.071,.052,.095,'lamp')
        else:m.box(3.08,2.839,2.086,.249,.093,.374,'render')
    for x in [1.65,7.9]:
        m.box(x,0,5.703,.112,.079,.489,'frame')
        m.box(x,0,5.399,.135,.796,.071,'alloy')
        if not m.lod:m.box(x,0,5.513,.203,.152,.133,'cream')
    bake(m,[(-2.90,2.392)],12.5,.43,.055)

def cut(m):
    m.part='open cutting retaining wall'
    m.box(6.25,-3.76,4.11,12.76,.34,9.63,'concrete',.73)
    m.box(6.25,-3.512,.69,12.66,.513,1.71,'frame',.78)
    m.box(6.25,-3.24,1.58,12.61,.163,.127,'render')
    m.box(6.25,-2.014,-.141,12.62,3.43,.25,'asphalt')
    if m.lod<2:
        for i in range(5):
            m.box(1.25+i*2.5,-3.578,4.23,.036,.039,8.88,'roof',.51)
        for z in (2.08,3.87,5.66,7.45):
            m.box(6.25,-3.583,z,12.63,.044,.042,'roof',.47)
    m.box(6.25,-3.76,8.956,12.72,.467,.211,'render')

def arch(m):
    m.part='portal with clear 6460 mm opening'
    cy=2.763
    start=len(m.data)
    for s in (-1,1):
        for i in range(18):
            a=(i/18-.5)*pi;b=((i+1)/18-.5)*pi
            z1=max(-.295,cy+3.23*sin(a));z2=max(-.295,cy+3.23*sin(b))
            if z2<=z1:continue
            y1=s*3.23*cos(a);y2=s*3.23*cos(b)
            m.prism('x',-.24,.25,[(y1,z1),(5.824*s,z1),(5.824*s,z2),(y2,z2)],'concrete',.84)
            if not m.lod:
                m.prism('x',-.292,.291,[(y1,z1),(y2,z2),(y2*1.06,z2+.04),(y1*1.06,z1+.04)],'trim')
    # Adjacent voussoirs share their complete radial faces. Remove both
    # faces of each join before welding vertices and validating winding.
    def key(face):
        return tuple(sorted(tuple(round(a,6) for a in pos) for pos in face[1]))
    from collections import Counter
    counts=Counter(key(face) for face in m.data[start:])
    m.data[start:]=[f for f in m.data[start:] if counts[key(f)]==1]
    m.box(0,0,7.52,.52,11.63,3.08,'concrete',.74)
    m.box(0,0,8.92,.68,11.69,.21,'render')
    m.box(0,0,6.55,.596,2.341,.493,'frame')
    for y in [-2.384,2.384]:
        m.box(.0,y,5.997,.632,.235,.246,'amber')

def hall(m,wide=False):
    m.part='cut and cover station box'
    span=34.04 if wide else 17.84
    a=-3.12;b=a+span
    mid=(a+b)*.5
    m.box(6.25,mid,-.27,12.62,span+.55,.344,'asphalt',.56)
    m.box(6.25,mid,6.676,12.7,span+.69,.531,'concrete',.69)
    for wall,s in [(a,1),(b,-1)]:
        m.box(6.25,wall,3.174,12.65,.316,6.673,'concrete',.74)
        m.box(6.25,wall+.172*s,2.426,12.65,.066,.392,'navy')
        m.box(6.25,wall+.188*s,2.673,12.65,.063,.096,'skystripe')
        m.box(6.25,wall+.259*s,.855,12.64,.292,.419,'roof',.68)
        if m.lod<2:
            for z in (1.126,1.308,4.47,4.674):
                m.rod((0,wall+s*.311,z),(12.5,wall+s*.311,z),.058,'frame',6,caps=False)
            for j in range(5):
                m.box(1.25+j*2.5,wall+.18*s,3.311,.039,.077,6.23,'tiles',.64)
                m.box(1.25+j*2.5,wall+.274*s,4.608,.091,.343,.51,'alloy')
            m.box(6.25,wall+.176*s,3.414,2.742,.096,.742,'sage')
    for x in [1.25,7.50]:
        m.box(x,mid,6.108,.61,span,.762,'frame',.849)
        m.box(x,mid,5.739,.732,span,.081,'alloy')
    tracks=[0.,11.6,16.2,27.8] if wide else [0.,11.6]
    for y in tracks:
        m.box(6.25,y-1.65,5.826,12.61,.37,.216,'frame')
        if m.lod<2:
            m.box(6.25,y+1.85,5.704,12.6,.203,.225,'roof')
            m.box(6.25,y+1.85,5.58,12.59,.109,.041,'metal')
            for x in (1.25,7.50):
                m.box(x,y,5.51,.114,.123,.367,'metal')
                m.box(x,y,5.402,.159,.517,.067,'frame')
    if wide:
        for x in [1.25,7.5]:
            m.box(x,13.9,2.911,.478,.45,5.985,'frame')
            m.box(x,13.9,1.0,.51,.483,.38,'yellow',.97)
        m.box(6.25,13.9,5.84,12.6,.634,.54,'frame')
    bake(m,[(y,4.631) for y in ([2.6,8.9,18.8,25.1] if wide else [2.6,8.9])],6.25,.54,.105)

def island(m):
    # width 8.26 m. Top surface is 1.12 m above the rail.
    m.part='island slab, refuge and tactile warning'
    m.box(6.25,0,.729,12.54,6.79,1.268,'concrete',.76)
    m.box(6.25,0,1.189,12.54,8.258,.31,'concrete',.83)
    for j in range(10 if not m.lod else 4):
        w=12.5/(10 if not m.lod else 4);x=(j+.5)*w
        for pos,width in ((0,3.84),(2.586,1.32),(-2.586,1.32)):
            m.box(x,pos,1.351,w-.003,width,.027,'tiles',.87 if j%2 else .924)
    for s in [-1,1]:
        m.box(6.25,3.891*s,1.349,12.53,.471,.041,'render')
        m.box(6.25,3.459*s,1.36,12.52,.344,.032,'yellow')
        m.box(6.25,4.028*s,1.377,12.51,.085,.018,'white')
        m.box(6.25,4.112*s,1.162,12.54,.057,.176,'roof',.671)
        m.box(6.25,3.996*s,4.96,12.525,.396,.287,'frame')
        m.box(6.25,3.665*s,4.92,12.53,.184,.094,'white')
        m.box(6.25,2.912*s,4.815,12.64,.411,.141,'alloy')
        m.box(6.25,1.091*s,5.069,12.63,.711,.351,'alloy')
        if m.lod<2:
            for j in range(5):
                x=1.25+2.5*j
                m.box(x,s*2.912,4.717,2.34,.281,.082,'lamp')
                m.box(x,s*1.594,4.763,1.915,.142,.058,'led')
                for y in (1.667,3.116):
                    m.box(x,y*s,5.31,.063,.046,.955,'metal')
                if not m.lod:
                    m.box(x,s*2.912,4.666,2.35,.038,.031,'frame')
                    m.box(x,s*3.462,1.382,.026,.36,.016,'brown')
                    for u in [-1,1]:
                        m.box(x+u*.618,s*3.89,1.378,.019,.478,.022,'roof')
                        m.box(x,s*(3.46+u*.088),1.376,2.371,.026,.014,'ivory')
            for y,z,r in [(2.316,5.22,.064),(2.492,5.207,.048),(3.36,5.36,.077),(1.921,5.271,.086)]:
                m.rod((0,s*y,z),(12.51,s*y,z),r,'frame',6,caps=False)
        else:m.box(6.25,s*2.912,4.718,12.46,.26,.079,'lamp')
    m.part='column and tiled skirt'
    for x in (1.25,7.5):
        m.box(x,0,3.694,.825,.844,4.765,'render')
        m.box(x,0,1.71,.893,.923,.712,'roof',.895)
        for z,col,h in [(3.201,'navy',.323),(3.413,'skystripe',.079),(2.092,'metal',.056)]:
            m.box(x,0,z,.874,.891,h,col)
        m.box(x,0,5.417,1.141,1.286,.59,'concrete')
        if not m.lod:
            for s in [-1,1]:
                m.box(x+.391,s*.428,3.45,.085,.064,3.46,'alloy')
                m.box(x-.39,s*.428,3.45,.085,.064,3.46,'alloy')
                m.box(x,s*.45,2.468,.55,.058,.42,'sage')
    m.box(6.25,0,5.181,12.59,1.654,.307,'facade')
    bake(m,[(-2.91,4.71),(-1.61,4.76),(1.61,4.76),(2.91,4.71)],2.5,.517,.145)

def steps(m):
    m.part='stair flight to mezzanine'
    for j in range(17):
        h=(j+1)*.176
        m.box(-2.324+j*.29,0,1.36+h*.5,.294,1.994,h,'concrete')
        if m.lod<2:m.box(-2.44+j*.29,0,1.363+h,.056,2.01,.01,'ivory')
    for s in (-1,1):
        m.prism('y',s*1.09-.065,s*1.09+.065,[(-2.536,1.34),(-2.536,2.17),(2.61,5.21),(2.61,1.34)],'facade')
        m.rod((-2.58,s*1.015,2.219),(2.61,s*1.015,5.314),.047,'alloy',7)
        m.box(-2.512,s*1.095,1.91,.086,.171,.566,'yellow')
    bake(m,[(-1.67,4.74),(1.61,4.71)],2.5,.65,.12)

def end(m):
    m.part='station box end and back wall'
    m.box(0,.658,3.27,.377,12.34,6.854,'concrete',.76)
    m.box(0,.651,2.17,.412,12.25,.41,'navy')
    for s in (-1,1):
        for j in range(4):
            y=-4.281+j*3.28
            m.box(.23*s,y,3.306,.151,.231,6.22,'frame')
            m.box(.317*s,y,3.78,.092,.161,.791,'lamp')
    bake(m,[(0,3.1)],5,.23,.12)

def panel(m):
    # Front faces -X. The far side deliberately has a second, readable legend.
    m.part='bilingual enamel fascia'
    for side in (-1,1):
        u=.0 if side==-1 else 1.
        # The rear samples independent readable artwork in the second UV span.
        height=2.536*240/992
        pts=[(side*.052,-1.268,0),(side*.052,-1.268,height),(side*.052,1.268,height),(side*.052,1.268,0)]
        tex=[(u,0),(u,1),(1-u,1),(1-u,0)]
        if side==1:
            pts.reverse()
            tex=[(2+x,y) for x,y in reversed(tex)]
        m.face(pts,'Display',tex)

def frame(m,kind='canopy'):
    m.part='extruded enamel station sign and recessed face'
    m.box(0,0,.331,.098,2.607,.721,'ink')
    for s in [-1,1]:
        m.box(0,s*1.294,.326,.126,.042,.711,'frame')
        m.box(0,0,.312+s*.33,.119,2.607,.025,'trim')
        if m.lod==0:
            for z in (.031,.602):
                m.rod((-.065,1.292*s,z),(.065,1.292*s,z),.009,'alloy',6)
    if m.lod==0:m.box(0,0,.689,.135,2.66,.016,'roof')
    if kind=='outdoor':
        m.part='freestanding platform posts and anchor plates'
        for side in (-1.,1.):
            y=side*1.347
            m.box(0,y,-.221,.089,.091,1.747,'alloy')
            m.box(0,y,.676,.102,.113,.061,'trim')
            m.box(0,y,-1.044,.253,.179,.044,'frame')
            for h in (.051,.591):
                m.box(0,side*1.313,h,.103,.144,.045,'trim')
            if m.lod==0:
                for x in (-.094,.094):
                    m.rod((x,y,-1.028),(x,y,-.995),.019,'alloy',6)
    else:
        m.part='paired ceiling anchors and electrical conduit'
        top=2.985 if kind=='concourse' else 1.766
        for side in [-1,1]:
            y=side*.895
            m.box(0,y,(top+.665)*.5,.052,.061,top-.665,'frame')
            m.box(0,y,top-.039,.194,.186,.08,'alloy')
            m.box(0,y,.702,.117,.161,.065,'trim')
        if m.lod<2:
            m.rod((0,.832,.678),(0,.832,top),.016,'ink',6,caps=False)
        if kind=='concourse':m.box(0,0,1.969,.079,1.932,.088,'trim')
    bake(m,[(0,1.08)],1.,.245,.125)

def generate():
    setup()
    modules=[('Tube',bore),('Slab',track),('Hall',hall),('Tokyo',lambda m:hall(m,True)),
              ('Island',island),('Stair',steps),('Cut',cut),('Gate',arch),('End',end),('Bracket',frame),('StationName',panel),
              ('Standing',lambda m:frame(m,'outdoor')),('Ceiling',lambda m:frame(m,'concourse'))]
    for i,(name,make) in enumerate(modules):
        for lod in range(1 if name=='StationName' else 3):
            mesh=Mesh('Land'+('' if name=='StationName' else 'Sub')+name,lod)
            make(mesh)
            obj=mesh.build()
            obj.location=(0,-4000*i,0)
    save('SobuUnderground')
