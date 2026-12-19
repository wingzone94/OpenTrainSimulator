"""JR railway crossing and neighbourhood on the compressed Kosugi–Nishi-Oi leg.
A rigid single 25 m truss ends at a common bearing plane. Measurements other
than span inventory are approximations. See docs/Revision2/Route.md.
"""
from math import sin,cos,pi
from random import Random
from mesh import Mesh,setup,save

def truss(m):
    # Four panels on each side. The lower chord clears the footways and
    # the sway frames stay above both catenary lines.
    m.part='through girders'
    for s in [-1,1]:
        y=2+s*4.405
        m.box(12.5,y,.18,25,.42,.79,'frame',.84)
        m.box(12.5,y,7.63,25,.40,.49,'lattice')
        if m.lod<2:
            for z in [-.215,.574,7.366,7.886]:
                m.box(12.5,y,z,25,.508,.057,'sage',.78)
            for z in [.631,1.138]:
                m.rod((0,y-s*.565,z),(25,y-s*.565,z),.037,'trim',5)
            for i in range(11):
                m.box(i*2.5,y-s*.565,.562,.065,.065,1.20,'sage',.79)
        m.part='riveted inclined webs'
        for k in range(8):
            x=k*3.125
            z1,z2=(.315,7.517) if k%2==0 else (7.517,.315)
            m.rod((x,y,z1),(x+3.125,y,z2),.23,'lattice',4,.825)
            if not m.lod:
                for j in (-1,1):
                    m.rod((x,y+j*.153,z1),(x+3.125,y+j*.153,z2),.123,'sage',4,.88)
                for u in (.18,.363,.544,.732,.827):
                    m.box(x+3.125*u,y-s*.229,z1+(z2-z1)*u,.275,.032,.155,'trim',.66)
            if k%2==0 and m.lod<2:
                m.box(x+.315,y,.479,.802,.486,.755,'frame',.92)
                m.box(x+3.125,y,7.373,.839,.496,.616,'sage',.937)
        m.part='end posts'
        for end in (0,25):
            m.box(end,y,3.86,.297,.488,7.37,'sage',.86)
            m.rod((end,y,4.96),(end,2+s*2.48,7.352),.128,'lattice',4)
            if m.lod<2:
                m.box(end,y-s*.254,3.941,.308,.025,7.012,'frame',.717)
    m.part='lateral cross bracing'
    for k in range(5):
        x=k*6.25
        m.box(x,2,7.617,.231,8.854,.447,'lattice',.84)
        if k<4:
            for s in (-1,1):
                m.rod((x,2+s*4.31,7.512),(x+6.25,2-s*4.31,7.512),.094,'frame',4)
        if m.lod<2:
            m.box(x,2,7.351,.275,8.692,.056,'sage',.921)
    if m.lod<2:
        for i in range(2):
            x=6.25+12.5*i
            for y in [0,4]:
                m.box(x,y,6.73,.064,.097,1.41,'frame')
                for z in (6.33,6.52,6.71):
                    m.box(x,y,z,.136,.13,.096,'render',.767)

def bed(m):
    m.part='twin open floor'
    for y in [0.,4.]:
        for side in (-1,1):
            m.box(3.125,y+.722*side,-.571,6.252,.421,1.16,'frame',.79)
            m.box(3.125,y+.722*side,-1.162,6.252,.61,.067,'lattice',.76)
            for offset,w in [(.534,.073),(.348,.058)]:
                m.box(3.125,y+side*offset,.186,6.25,w,.119,'rail' if offset>.5 else 'rust',.933)
            if m.lod<2:
                m.box(3.125,y+.534*side,.253,6.25,.071,.035,'trim')
                m.box(3.125,y+1.474*side,.095,6.245,.583,.085,'roof')
        if m.lod<2:
            for j in range(10):
                m.box(.3125+.625*j,y,.052,.255,2.395,.156,'bark',.784)
                if not m.lod:
                    for s in [-1,1]:
                        m.box(.3125+.625*j,y+.548*s,.144,.122,.288,.06,'undercar')
        else:m.box(3.125,y,.06,6.246,2.18,.129,'bark',.754)
    for j in range(2):m.box(1.56+3.125*j,2,-.572,.285,8.83,.749,'roof',.8)

def girder(m):
    m.part='plate and hand rail'
    for y in [-2.049,6.049]:
        m.box(3.125,y,.671,6.25,.065,.073,'sage')
        m.box(3.125,y,1.16,6.25,.084,.072,'lattice')
        m.box(3.125,y,.037,6.25,.371,.142,'frame')
        for j in range(5):m.box(j*1.25+.624,y,.549,.052,.069,1.185,'frame')
    for y in [-1.235,1.235,2.765,5.235]:
        m.box(3.125,y,-.703,6.25,.244,1.33,'sage',.721)
        m.box(3.125,y,-1.39,6.25,.344,.071,'lattice',.802)
        if m.lod<2:
            for i in range(5):m.box(.625+i*1.25,y,-.703,.066,.335,1.31,'frame',.92)

def pier(m):
    m.part='bridge seat'
    m.box(0,2,-1.576,1.998,9.822,.534,'concrete',.8)
    m.box(0,2,-1.87,2.129,9.921,.094,'render',.721)
    m.box(0,2,-2.04,1.862,9.251,.361,'concrete',.574)
    def section(a,b,z):
        return [(a*cos(i*pi/5),2+(b if i<=5 else -b)+a*sin(i*pi/5),z) for i in range(1,11)]
    m.shell([section(1.14,3.787,-10.93),section(.867,3.691,-2.211)],'concrete',ao=.781)
    if m.lod<2:
        for x in (-.741,.741):
            for y in (-.62,.62,3.38,4.62):m.box(x,y,-1.223,.44,.517,.161,'undercar')

def water(m):
    # Single continuous channel, longitudinal dimension across the river.
    m.part='ripple field'
    m.face([(-26,-460,0),(26,-460,0),(26,460,0),(-26,460,0)],'glass',[(0,0),(1,0),(1,1),(0,1)])

def shore(m):
    """One metre axis at bridge centre, from wet gravel up to the outer embankment."""
    m.part='two level levee'
    samples=[(24,-9.81,'gravel'),(28,-8.14,'gravel'),(32,-7.82,'grass'),
             (40,-6.36,'grass'),(51,-6.32,'concrete'),(53.2,-6.32,'grass'),
             (64.8,-6.29,'grass'),(75.1,-1.71,'asphalt'),(79.1,-1.71,'grass'),
             (83.86,-.248,'concrete'),(146,-.249,'render')]
    for (x,z,mat),(x1,z1,_) in zip(samples,samples[1:]):
        for y,y1 in zip((-460,-87,-13,-6,6,13,87),(-87,-13,-6,6,13,87,460)):
            def shade(at):
                return (.68 if abs(at)<=6 else .83 if abs(at)<=13 else .95)*(.84 if z<-7 else 1)
            m.face([(x,y,z),(x1,y,z1),(x1,y1,z1),(x,y1,z)],mat,ao=[shade(y),shade(y),shade(y1),shade(y1)])
    # Low maintenance track and grass ribbons. Triangles taper off before the water.
    if m.lod==2:return
    m.part='running track'
    for x in (75.39,78.89):m.box(x,0,-1.687,.116,640,.025,'render',.86)
    r=Random(118)
    for _ in range(51 if m.lod==1 else 102):
        x=r.uniform(40.495,50.02)
        y=r.uniform(-182,182)
        m.box(x,y,-6.344,r.uniform(.255,.854),r.uniform(.937,6.18),r.uniform(.173,.665),r.choice(['leaf2','leaf','hedge']),.878)
    m.part='river edge'
    for i in range(-7,8):
        m.box(27.609,i*4.38,-8.45,1.11,4.367,.421,'concrete',.63)

def quarter(m,kind):
    """Mixed street block, a complete distant group rendered by a single section."""
    from fittings import skin
    r=Random(723+kind*638)
    high=kind==0
    buildings=([(-18,-7,22,18,7),(10,-6,24,16,4),(-13,13,35,14,5),(19,12,18,14,9)],
               [(-24,-9,11,13,2),(-7,-6,15,14,3),(16,-8,19,13,4),(-22,11,16,15,3),
                (1,10,23,12,2),(22,9,13,14,3)])[kind]
    m.part='road and kerb'
    m.box(0,0,-.228,64,43,.136,'asphalt')
    for idx,(x,y,w,d,n) in enumerate(buildings):
        h=n*3.14+.9
        mat=r.choice(['facade','render','concrete','white','sage','gravel'])
        m.part='mixed frontage '+str(idx)
        m.box(x,y,.5*h-.19,w,d,h+.34,mat,.875)
        m.box(x,y,h+.062,w+.55,d+.55,.217,'roof',.91)
        m.box(x+w*.174,y-d*.22,h+1.159,w*.34,d*.31,2.17,r.choice(['concrete','facade','frame']))
        if m.lod==2:
            for s in (-1,1):
                skin(m,'y',s,(x,y+s*(d*.5+.035),h*.518),w*.813,h*.651,'alloy',ao=.797)
            continue
        for level in range(n):
            z=2.265+3.14*level
            for side in (-1,1):
                yf=y+side*(d*.5+.014)
                front=side==(-1 if y<0 else 1)
                skin(m,'x',side,(x+side*(w*.5+.023),y,z),d*.663,1.423,'frame' if idx%2 else 'glass',ao=.873)
                if not front or m.lod:
                    skin(m,'y',side,(x,yf,z),w*.843,1.71,'glass' if not idx%3 else 'roof',ao=.88)
                    continue
                bays=int(w/4.)
                for i in range(bays):
                    shade='darkglass' if (level*11+i*5+idx)%13<4 else 'glass'
                    if (i+idx*55+level*17)%23==5:shade='lamp'
                    skin(m,'y',side,(x+w*((i+.5)/bays-.5),yf,z),.84*w/bays,2.01,shade,ao=.787)
                if level>0 and idx%2:
                    m.box(x,yf+side*.53,z-1.25,w+.218,1.34,.157,'concrete',.721)
                    m.box(x,yf+side*1.138,z-.84,w+.169,.162,.966,'sage' if idx==1 else 'render',.88)
                elif level==0:
                    m.box(x,yf+side*.568,z+1.031,w*.878,1.208,.28,'roof' if idx%2 else 'wine',.934)
        if not m.lod:
            m.part='roof plant'
            for a in range(3):
                x0=x-w*.35+1.562*a
                m.box(x0,y+d*.29,h+.68,1.268,1.16,.952,'metal')
                m.box(x0,y+d*.29,h+1.19,1.055,.843,.077,'grille')
            m.box(x+w*.31,y-d*.29,h+2.86,.072,.072,5.471,'frame')

def tower(m):
    from fittings import skin
    m.part='terraced core'
    m.box(0,0,65.374,29.678,25.701,131.114,'facade')
    m.box(0,0,133.215,24.197,18.899,4.867,'roof')
    m.box(-4,-4,136.674,12.16,8.14,2.341,'white')
    m.box(3.41,6.193,138.411,.151,.151,6.643,'alloy')
    m.box(3.41,6.193,141.817,.41,.41,.27,'red')
    for side in (-1,1):
        skin(m,'y',side,(0,side*12.93,65.97),27.3,129.,'glass',ao=.87)
        skin(m,'x',side,(side*14.92,0,65.97),23.76,129.,'glass',ao=.81)
        for j in (-1,1):
            m.box(side*14.122,12.1*j,66.2,2.91,2.82,132.769,'render')
        for y in (-4.811,4.811):m.box(side*15.027,y,66.,1.675,.91,132.71,'concrete')
    m.part='deep decks'
    for j in range(0,40,4 if m.lod==2 else 1):
        z=1.39+j*3.288
        m.box(0,0,z,31.981,28.21,1.017 if m.lod==2 else .781,'white' if j%4!=1 else 'sage',.847)
        if m.lod==0:
            for side in (-1,1):
                m.box(0,14.03*side,z+.594,31.193,.128,.881,'alloy',.79)
                for k in range(-3,4):
                    if (k+11*j)%17==1:skin(m,'y',side,(k*3.449,13.01*side,z+1.581),2.775,1.974,'lamp',ao=.731)
    m.box(0,0,3.165,34.22,31.755,6.579,'concrete')
    m.box(0,0,6.742,34.774,32.297,.772,'metal')

def generate():
    setup()
    modules=[('Truss',truss),('Bed',bed),('Girder',girder),('Pier',pier),('Water',water),
             ('Shore',shore),('Tower',tower),('Block',lambda m:quarter(m,0)),('Row',lambda m:quarter(m,1))]
    for i,(name,fn) in enumerate(modules):
        for lod in range(1 if name=='Water' else 3):
            mesh=Mesh('LandTama'+name,lod)
            fn(mesh)
            obj=mesh.build()
            obj.location=(0,-5600*i,0)
    save('Tama')
