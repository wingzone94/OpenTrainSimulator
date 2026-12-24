"""Coastal Yokohama kit for the measured buildings beside the Negishi Line.
Each building keeps its real floor count: the placement table picks the model
nearest in height, so windows are never stretched more than about a fifth.
Origins are at grade in the middle of the plan; walls use the toe of the wall.
"""
from mesh import Mesh,setup,save,pi,sin
from fittings import skin

FLOOR=3.
def flats(m,n,wall,rail,L=24.,W=11.,bays=4):
    """Gallery-access flats: balconies on -y, access corridor on +y."""
    h=n*FLOOR;far=m.lod==2
    m.box(0,0,h/2,L-.4,W-2.4,h,wall,.93)
    m.box(0,0,h+.35,L-.3,W-2.3,.7,rail)
    pitch=L/bays
    for s in (-1,1):
        for i in range(n):
            z=i*FLOOR
            if far:
                skin(m,'y',s,(0,s*(W/2-1.18),z+1.95),L-1.,1.45,'darkglass')
                skin(m,'y',s,(0,s*(W/2-.05),z+.62),L,1.24,rail)
                continue
            m.box(0,s*(W/2-.62),z+.09,L,1.24,.18,rail,.72)
            m.box(0,s*(W/2-.06),z+.66,L,.12,1.12,rail)
            for j in range(bays):
                x=-L/2+pitch*(j+.5)
                skin(m,'y',s,(x-.1*pitch,s*(W/2-1.17),z+1.38),pitch*(.52 if s<0 else .2),2.05,'glass' if (i*7+j*3)%5 else 'fabric')
                if s>0:skin(m,'y',s,(x+.25*pitch,s*(W/2-1.17),z+1.25),.86,2.02,'frame')
                if m.lod:continue
                m.box(x-pitch/2+.05,s*(W/2-.62),z+1.6,.1,1.16,2.8,wall)
                if s<0:
                    m.box(x+.32*pitch,s*(W/2-.5),z+.55,.8,.32,.62,'white')
                    m.box(x-.1*pitch,s*(W/2-1.1),z+1.38,.05,.07,2.05,'alloy')
            if not m.lod:m.box(0,s*(W/2-.06),z+1.27,L,.09,.08,'alloy')
    for e in (-1,1):
        for i in range(n):
            if i%1==0:skin(m,'x',e,(e*(L/2-.19),-1.7,i*FLOOR+1.7),.9,1.2,'darkglass')
    if far:return
    m.box(-L*.28,.6,h+1.7,4.2,4.4,2.9,wall)
    m.box(L*.2,-.3,h+1.25,2.4,2.1,1.7,'white')
    if not m.lod:
        for x in (-L/2+.35,0,L/2-.35):m.rod((x,-W/2+1.05,0),(x,-W/2+1.05,h),.055,'alloy',5)
        m.rod((-L*.28,.6,h+3.1),(-L*.28,.6,h+6.3),.04,'frame',5)
def office(m,n,wall,L=20.,W=14.,grid=False):
    fl=3.6;h=n*fl;far=m.lod==2
    m.box(0,0,h/2,L,W,h,wall,.95)
    m.box(0,0,h+.45,L+.1,W+.1,.9,wall)
    for i in range(n):
        z=i*fl+2.05
        for s in (-1,1):
            if grid and not far:
                for j in range(7):skin(m,'y',s,(-L/2+L*(j+.5)/7,s*(W/2+.02),z),L/7*.62,1.7,'glass' if (i+j*3)%6 else 'darkglass')
                for j in range(5):skin(m,'x',s,(s*(L/2+.02),-W/2+W*(j+.5)/5,z),W/5*.62,1.7,'darkglass')
            else:
                skin(m,'y',s,(0,s*(W/2+.02),z),L*.93,1.75,'glass' if i%3 else 'darkglass')
                skin(m,'x',s,(s*(L/2+.02),0,z),W*.9,1.75,'darkglass')
            if not m.lod:
                m.box(0,s*(W/2+.07),z-.95,L,.14,.1,'alloy')
                if not grid:
                    for j in range(9):m.box(-L*.44+L*.11*j,s*(W/2+.05),z,.07,.09,1.75,'alloy')
    if far:return
    m.box(-L*.2,W*.12,h+1.9,L*.34,W*.38,2.8,wall)
    for k in range(3):m.box(L*(.08+.14*k),-W*.18,h+1.4,2.,1.7,1.4,'alloy')
def school(m,L=32.,W=12.,n=3,wall='white'):
    fl=3.5;h=n*fl
    m.box(0,0,h/2,L,W,h,wall,.96)
    m.box(0,0,h+.4,L+.3,W+.3,.8,wall)
    for i in range(n):
        for s in (-1,1):
            z=i*fl+2.
            skin(m,'y',s,(0,s*(W/2+.02),z),L*.92,1.65,'glass')
            if m.lod<2:
                for j in range(9):m.box(-L*.46+L*.115*j,s*(W/2+.05),z,.32 if j%2==0 else .08,.1,1.7,wall if j%2==0 else 'alloy')
            if not m.lod:m.box(0,s*(W/2+.12),z-.9,L*.94,.24,.1,'concrete')
    if m.lod<2:m.box(-L*.36,0,h+2.1,5.,W*.6,3.,wall)
def works(m,L=34.,W=22.,h=13.):
    """Large pale plant with only small punched windows."""
    m.box(0,0,h/2,L,W,h,'facade')
    m.box(0,0,h+.3,L+.2,W+.2,.6,'alloy')
    for s in (-1,1):
        for z in (4.2,8.):
            if m.lod==2:skin(m,'y',s,(0,s*(W/2+.02),z),L*.8,.55,'frame');continue
            for j in range(10):skin(m,'y',s,(-L*.43+L*.0955*j,s*(W/2+.02),z),1.7,1.1,'darkglass')
        if m.lod==0:
            for j in range(12):m.box(-L/2+L/11*j,s*(W/2+.03),h/2,.05,.06,h,'alloy')
            for z in (6.2,10.2):m.box(0,s*(W/2+.03),z,L,.05,.05,'alloy')
        skin(m,'x',s,(s*(L/2+.02),0,2.3),6.,4.2,'lattice')
def home(m,kind):
    """Two storeys, 8.4 x 7.4 m in plan and 7.2 m to the ridge."""
    wall=('white','cream','facade')[kind]
    eave=(5.5,5.4,6.6)[kind];L,W=8.4,7.4
    m.box(0,0,.16,L+.1,W+.1,.44,'concrete',.8)
    m.box(0,0,eave/2+.1,L-.5,W-.5,eave-.2,wall)
    if kind==2:
        m.box(0,0,eave+.12,L-.35,W-.35,.6,wall)
        for s in (-1,1):skin(m,'y',s,(-L*.27,s*(W/2-.23),eave/2+.2),2.2,eave-.3,'brown')
    else:
        a,b=L/2+.1,W/2+.15;c=a if kind==0 else a*.42
        top=7.2
        for e in (-1,1):
            p=[(-a,e*b,eave),(-c,0,top),(c,0,top),(a,e*b,eave)]
            m.face(p if e>0 else p[::-1],('tiles','brown')[kind])
            q=[(e*a,-b,eave),(e*a,b,eave),(e*c,0,top)]
            m.face(q if e>0 else q[::-1],wall if kind==0 else 'brown')
        m.box(0,0,eave-.05,2*a,2*b,.12,'frame',.8)
    for s in (-1,1):
        y=s*(W/2-.23)
        for x,z,w,h in ((1.9,1.5,2.,1.7 if s<0 else 1.),(1.9,4.2,1.9,1.4),(-1.2 if kind==2 else -1.9,4.2,1.5,1.1),(-1.9,1.45,.95 if s<0 else 1.3,2. if s<0 else .8)):
            skin(m,'y',s,(x,y,z),w,h,'brown' if x<0 and z<2 and s<0 else 'darkglass' if m.lod==2 or s>0 else 'glass')
            if not m.lod:m.box(x,y+s*.05,z-h/2-.03,w+.14,.12,.06,'trim')
        if m.lod<2:
            for x,z in ((-1.4,4.2),(1.3,1.6)):skin(m,'x',s,(s*(L/2-.23),x,z),1.1,1.,'darkglass')
    if m.lod:return
    m.box(1.9,-W/2-.3,3.05,3.4,1.1,.12,'concrete')
    m.box(1.9,-W/2-.8,3.55,3.4,.07,.95,'trim')
    m.box(-3.2,-W/2+.0,.55,.8,.34,.62,'white')
    m.rod((L/2-.35,-W/2+.15,.2),(L/2-.35,-W/2+.15,eave),.045,'trim',5)
def cutwall(m):
    """Blackened, battered retaining wall. 12.5 m long and 6 m high."""
    L,H,B=12.5,6.,1.5;rows=1 if m.lod==2 else 5
    for r in range(rows):
        a,b=r/rows,(r+1)/rows;f=lambda t:.55+.36*sin(pi*(t*.8+.1))
        n=1 if m.lod else 4
        for i in range(n):
            x,y=L*i/n,L*(i+1)/n;d=.05*((i*5+r*3)%4)
            m.face([(x,B*a,H*a),(y,B*a,H*a),(y,B*b,H*b),(x,B*b,H*b)],'concrete',ao=[f(a)-d,f(a)-d,f(b)-d,f(b)-d])
    m.box(L/2,B+.2,H+.05,L,.5,.22,'concrete',.85)
    if m.lod==2:return
    for x in (0.,6.25):
        m.box(x+.04,B*.5,H*.5,.06,.1,.1,'rubber')
        m.face([(x+.01,-.02,0),(x+.07,-.02,0),(x+.07,B-.02,H),(x+.01,B-.02,H)],'rubber',ao=.8)
    m.box(L/2,.45,.08,L,.7,.2,'concrete',.7)
    for x in (.1,3.2,6.3,9.4):m.rod((x,B+.2,H),(x,B+.2,H+1.35),.035,'alloy',5)
    for z in (.45,.88,1.3):m.box(L/2,B+.2,H+z,L,.04,.05,'alloy')
    if m.lod:return
    for r in range(3):
        for i in range(5):
            t=(r+.6)/3.4;m.rod((1.2+2.5*i,B*t-.04,H*t),(1.2+2.5*i,B*t+.06,H*t),.05,'rubber',6)
def bluegantry(m):
    """Pale blue lattice portal of the 1964-73 viaducts, spanning two roads."""
    c='skystripe';r=.055
    for y in (-3.326,7.326):
        if m.lod==2:m.box(0,y,3.9,.42,.42,8.4,c,.72);continue
        for a in (-.22,.22):
            for b in (-.22,.22):m.box(a,y+b,3.9,.07,.07,8.4,c)
        n=11 if not m.lod else 6
        for k in range(n):
            z=-.2+8.2*k/n;u=8.2/n;s=1 if k%2 else -1
            for a in (-.22,.22):
                m.rod((a,y-.22*s,z),(a,y+.22*s,z+u),r*.45,c,3)
                if not m.lod:m.rod((-.22*s,y+a,z),(.22*s,y+a,z+u),r*.45,c,3)
        m.box(0,y,.05,.7,.7,.6,'concrete')
    if m.lod==2:m.box(0,2,7.3,.3,10.7,.5,c,.72);return
    for a in (-.2,.2):
        for z in (7.02,7.56):m.box(a,2,z,.07,10.7,.07,c)
        n=20 if not m.lod else 10
        for k in range(n):
            y=-3.3+10.6*k/n;u=10.6/n;z0,z1=(7.02,7.56) if k%2 else (7.56,7.02)
            m.rod((a,y,z0),(a,y+u,z1),r*.42,c,3)
    for y,sg in ((0,-1),(4,1)):
        m.rod((0,y+1.6*sg,7.),(0,y+1.6*sg,5.1),.045,c,5)
        m.rod((0,y+1.6*sg,6.1),(0,y,5.68),.032,'frame',5)
        m.rod((0,y+1.6*sg,5.2),(0,y,5.28),.026,'frame',5)
        if not m.lod:
            for k in range(4):m.rod((0,y+(1.35-.1*k)*sg,6.03-.03*k),(0,y+(1.3-.1*k)*sg,6.015-.03*k),.1,'white',8)
def girder(m):
    """Rusty through plate girder with a curved top flange, one side, 25 m."""
    n=5 if m.lod==2 else 14;L=25.
    top=lambda x:.25+1.65*sin(pi*x/L)**.55 if 0<x<L else .25
    for i in range(n):
        x,y=L*i/n,L*(i+1)/n
        for s in (-.03,.03):
            p=[(x,s,-1.1),(y,s,-1.1),(y,s,top(y)),(x,s,top(x))]
            m.face(p if s<0 else p[::-1],'rust')
        m.face([(x,-.24,top(x)),(y,-.24,top(y)),(y,.24,top(y)),(x,.24,top(x))],'rust',ao=1.)
        m.face([(x,-.24,top(x)-.05),(x,.24,top(x)-.05),(y,.24,top(y)-.05),(y,-.24,top(y)-.05)],'rust',ao=.6)
        if m.lod<2 and i:m.box(x,0,(top(x)-1.1)/2,.05,.42,top(x)+1.05,'rust',.85)
    m.box(L/2,0,-1.12,L,.5,.08,'rust',.8)
def highway(m):
    """Elevated expressway beside the line: 25 m bay, 18 m wide."""
    L,W,z=25.,18.,9.6
    m.box(L/2,0,z,L,W,.5,'concrete',.8)
    for y in (-6.4,-2.1,2.1,6.4):m.box(L/2,y,z-1.,L,.7,1.6,'facade',.78)
    for s in (-1,1):
        m.box(L/2,s*W/2,z+.6,L,.3,1.5,'concrete')
        m.box(L/2,s*W/2,z+2.7,L,.12,2.8,'ivory')
        if m.lod<2:
            for k in range(7):m.box(k*L/7+.1,s*(W/2+.08),z+2.6,.16,.16,3.,'facade')
        if m.lod==0:
            for k in (1.9,2.7,3.5):m.box(L/2,s*(W/2+.07),z+k,L,.04,.05,'alloy')
    m.box(2.,0,z-2.6,2.2,W*.82,1.7,'concrete',.9)
    m.box(2.,0,(z-3.4)/2,2.1,4.4,z-3.4,'concrete',.95)
def items():
    return [('Flat3',lambda m:flats(m,3,'render','ivory',18.,9.6,3)),('Flat5',lambda m:flats(m,5,'white','facade')),
            ('Flat5B',lambda m:flats(m,5,'brown','render',18.,10.,3)),('Flat8',lambda m:flats(m,8,'facade','white')),
            ('Flat8B',lambda m:flats(m,8,'brown','render')),('Flat11',lambda m:flats(m,11,'render','white')),
            ('Flat15',lambda m:flats(m,15,'white','facade',26.,13.,5)),('Flat28',lambda m:flats(m,28,'facade','white',28.,22.,5)),
            ('Office3',lambda m:office(m,3,'white',14.,11.)),('Office6',lambda m:office(m,6,'alloy',grid=True)),
            ('Office10',lambda m:office(m,10,'render',grid=True)),('Office22',lambda m:office(m,22,'brown',30.,26.,True)),
            ('School',school),('Works',works),('HomeW',lambda m:home(m,0)),('HomeC',lambda m:home(m,1)),('HomeF',lambda m:home(m,2)),
            ('Wall',cutwall),('BlueGantry',bluegantry),('Girder',girder),('Highway',highway)]
def generate():
    setup()
    for i,(name,fn) in enumerate(items()):
        for lod in range(3):
            m=Mesh('LandTown'+name,lod);fn(m);obj=m.build()
            obj.location=(i%7*4200,-(i//7)*4200,0)
            n=sum(len(p[1])-2 for p in m.data);print('Town',name,lod,'tris',n,flush=True)
    save('NegishiTown')
