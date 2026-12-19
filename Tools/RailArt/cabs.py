"""Cab furniture in metres from leading coupler. Gauge centres also specified in FleetView.h."""
from mesh import Mesh,setup,save,pi,sin,cos
from fittings import skin,ring,cable
from cars import config
from markings import mark

def printed(m,axis,center,w,h,x,y,a,b,skew=0.):
    # Premultiplied UV crop in the cab paper swatch. Outward normal
    # towards the driver (-x) or up (+z).
    cx,cy,cz=center
    def point(i,j):
        return (cx+skew*j*h,cy+i*w,cz+j*h) if axis=='x' else (cx+j*h,cy+i*w,cz+.0001)
    q=[(-.5,-.5),(-.5,.5),(.5,.5),(.5,-.5)]
    m.face([point(i,j) for i,j in q],'schedule', [((x+(i+.5)*a)/428.,1-(y+(.5-j)*b)/428.) for i,j in q])

def dial(m,y,z,r,face='speed',x=-.994):
    m.part='meter bezels'
    m.rod((x+.06,y,z),(x-.004,y,z),r*1.22,'rubber',36)
    ring(m,'x',-1,(x-.005,y,z),r*2.275,r*2.275,r*1.13,r*.064,.002,'alloy',n=9)
    ring(m,'x',-1,(x-.007,y,z),r*2.143,r*2.143,r*1.06,r*.077,.003,'ink',n=9)
    skin(m,'x',-1,(x-.011,y,z),2*r,2*r,face,r,n=10)
    if face=='pressure':
        m.rod((x-.013,y,z),(x-.013,y+r*.52,z+r*.51),.0032,'red',5)
        m.rod((x-.013,y,z),(x-.013,y-r*.63,z+r*.244),.0023,'ink',5)
        m.rod((x-.011,y,z),(x-.014,y,z),.006,'bronze',8)
    for j in [1,3,5,7]:
        theta=j*pi/4
        m.rod((x,y+r*1.169*cos(theta),z+r*1.169*sin(theta)),
              (x-.007,y+r*1.169*cos(theta),z+r*1.169*sin(theta)),.0034,'trim',5)
def monitor(m,y,z,w,h,gauge=False,aux=False):
    m.part='displays'
    m.panel('x',(-.953,y,z),w+.051,h+.044,.021,.112,'ink',.011)
    ring(m,'x',-1,(-1.009,y,z),w+.012,h+.013,.008,.007,.004,'frame')
    skin(m,'x',-1,(-1.014,y,z),w,h,'display' if gauge else 'monitor' if aux else 'lcd',.004)
    for i in range(9):
        m.panel('x',(-1.011,y+w*(i-4)*.102,z-h*.5-.014),w*.073,.011,.002,.006,'frame',steps=1)
        skin(m,'x',-1,(-1.015,y+w*(i-4)*.102,z-h*.5-.014),.008,.002,'white')
    for sign in [-1,1]:
        for side in [-1,1]:
            q=y+sign*(w/2+.014)
            r=z+side*(h/2-.009)
            m.rod((-1.008,q,r),(-1.013,q,r),.0045,'alloy',6)
    if gauge:
        skin(m,'x',-1,(-1.016,y-.065,z),.187,.187,'speed',.093,n=10)
        for k in range(3):
            skin(m,'x',-1,(-1.016,y+.116,z+.059-k*.049),.102,.034,'glass',.004)
            for p in range(7):
                skin(m,'x',-1,(-1.018,y+.077+p*.013,z+.058-k*.049),.008,.012,'pilot' if p<4 or k==1 else 'alloy')
        mark(m,'caution',(-1.017,y+.12,z-.081),.074,.017,sg=-1)
def switches(m,y,z,n=5):
    for j in range(n):
        q=y+j*.042
        m.panel('x',(-.985,q,z),.039,.031,.006,.046,'ink',steps=2)
        m.panel('x',(-1.01,q,z),.032,.025,.004,.008,['frame','frame','pilot','amber','frame','frame'][j%6],steps=1)
        skin(m,'x',-1,(-1.016,q,z),.018,.004,'white')
def rotary(m,x,y,z,red=False):
    m.rod((x,y,z-.003),(x,y,z+.013),.037,'frame',16)
    m.rod((x,y,z+.013),(x,y,z+.045),.026,'red' if red else 'rubber',12)
    m.box(x,y,z+.046,.041,.012,.009,'ink')
    m.box(x+.015,y,z+.052,.012,.006,.003,'trim')
def radio(m,y,z):
    m.panel('x',(-.991,y,z),.14,.291,.014,.067,'frame',.004)
    m.panel('x',(-1.027,y,z+.062),.116,.115,.004,.008,'ink')
    m.rod((-1.03,y,z+.061),(-1.045,y,z+.061),.048,'red',24)
    m.rod((-1.045,y,z+.061),(-1.053,y,z+.061),.032,'frame',16)
    m.rod((-1.053,y,z+.061),(-1.06,y,z+.061),.018,'rubber',10)
    for j in range(12):
        a=j*pi/6
        skin(m,'x',-1,(-1.047,y+.039*sin(a),z+.061+.039*cos(a)),.004,.005,'trim')
    for i in range(3):
        for j in range(4):
            m.box(-1.03,y-.037+j*.026,z-.019-.022*i,.018,.021,.017,'rubber')
            skin(m,'x',-1,(-1.04,y-.037+j*.026,z-.019-.022*i),.006,.006,'white')
    mark(m,'caution',(-1.027,y,z-.106),.084,.022,sg=-1)

def cab(m,series):
    m.part='fascia'
    d=config(series,'Front')
    old=series=='113';lcd=series=='E235'
    base='console' if old else 'trim' if lcd else 'alloy'
    desk='console' if old else 'ink'
    # Base, ledge, bevelled brow, writing surface and right-hand auxiliary desk.
    m.prism('y',-1.315,1.31,[(-.504,1.254),(-.964,1.254),(-1.034,1.728),
               (-1.282,1.773),(-1.282,1.821),(-.521,1.922)],base)
    m.panel('z',(-.913,-.422,1.87),.936,1.897,.063,.112,base,.018)
    m.panel('z',(-.847,.931,1.895),.829,.803,.024,.101,desk,.016)
    m.panel('z',(-.584,-.019,1.972),.189,2.66,.045,.057,desk,.013)
    m.panel('x',(-.827,-.531,2.066),1.635,.398,.049,.277,'console' if old else 'frame',.019)
    m.panel('x',(-.969,-.54,2.083),1.535,.331,.031,.027,desk,.008)
    m.panel('z',(-.891,-.541,2.257),.325,1.644,.033,.026,desk,.009)
    m.panel('z',(-.894,-.541,2.272),.305,1.614,.031,.008,'rubber')
    m.panel('x',(-.757,.675,2.037),.746,.246,.05,.235,base,.014)
    m.panel('x',(-.878,.673,2.052),.672,.182,.022,.033,'ink',.006)
    for j in range(9):
        y=.39+.067*j
        m.panel('x',(-.897,y,2.057),.058,.103,.006,.011,'frame',steps=2)
        for k in range(3):skin(m,'x',-1,(-.905,y,2.092-.036*k),.039,.012,'amber' if j==0 and k==2 else 'glass')
    m.part='instrument hood'
    depth=.067 if old else .092 if lcd else .081
    m.prism('y',-1.335,.258,[(-1.03,2.255),(-1.03-depth,2.241),
                             (-1.03-depth,2.254),(-1.03,2.271),(-.99,2.271),(-.99,2.255)],desk)
    m.rod((-1.03-depth,-1.335,2.248),(-1.03-depth,.258,2.248),.009,'rubber',8)
    for y in [-1.274,-.891,-.482,.162]:
        m.rod((-.969,y,2.276),(-.969,y,2.281),.008,'alloy',8)
        m.box(-.969,y,2.281,.003,.011,.0015,'ink')
    m.part='instrument fascia'
    if old:
        dial(m,-.795,2.086,.109,'analogue')
        dial(m,-1.194,2.104,.074,'pressure')
        dial(m,-1.006,2.104,.074,'pressure')
        dial(m,-.498,2.104,.078,'pressure')
        dial(m,-.302,2.104,.078,'pressure')
        dial(m,-.11,2.104,.073,'pressure')
        # Pocket watch socket and split groups of indicator lenses.
        dial(m,-.629,2.082,.043,'pressure')
        switches(m,-1.071,1.973,4);switches(m,-.458,1.973,4)
        mark(m,'caution',(-.991,-.995,2.001),.119,.019,sg=-1)
        for y in [-1.224,-.175,.065]:
            m.rod((-.966,y,1.988),(-1.021,y,1.988),.034,'trim',14)
            m.rod((-1.021,y,1.988),(-1.051,y,1.988),.023,'rubber',10)
            m.box(-1.054,y,1.997,.006,.005,.018,'trim')
        m.part='timetable clip'
        m.panel('x',(-.591,-.291,2.43),.208,.328,.013,.041,'frame',.006,skew=.061)
        printed(m,'x',(-.614,-.291,2.431),.183,.294,0,0,428,250,.061)
        m.box(-.618,-.291,2.573,.021,.092,.016,'trim')
        m.rod((-.591,-.29,2.17),(-.591,-.29,2.371),.022,'frame',8)
    elif lcd:
        monitor(m,-1.118,2.094,.267,.211,aux=True)
        monitor(m,-.731,2.094,.377,.213,True)
        # Separate narrow radio column and train monitor, flanked by speaker grilles.
        monitor(m,-.117,2.094,.369,.213)
        radio(m,-.405,2.094)
        for Y in [-.889,-.322,.114]:
            for i in range(3):
                for j in range(11):
                    skin(m,'x',-1,(-1.0145,Y+i*.005,2.059+.007*j),.003,.004,'rubber')
        switches(m,.138,2.149,2);switches(m,.138,2.079,2);switches(m,.138,2.009,2)
    else:
        # E217: pale analog faces below an annunciator strip on a charcoal panel.
        for y,r,face in [(-.795,.104,'analogue'),(-1.058,.081,'pressure'),(-.541,.081,'pressure')]:
            dial(m,y,2.086,r,face)
        y0=-1.179
        for j in range(13):
            y=y0+.057*j
            m.panel('x',(-.989,y,2.221),.056,.04,.003,.025,'rubber',steps=1)
            printed(m,'x',(-1.004,y,2.221),.049,.030,j%5*85+4,262+j//5*55+3,77,49)
        mark(m,'plate',(-.994,-1.058,1.968),.101,.025,sg=-1)
        mark(m,'plate',(-.994,-.541,1.968),.101,.025,sg=-1)
        mark(m,'caution',(-1.005,-.795,1.947),.115,.019,sg=-1)
        monitor(m,-.149,2.083,.345,.202)
        radio(m,.146,2.086)
        for j in range(2):
            y=-.383
            m.rod((-.972,y,2.161-.124*j),(-1.01,y,2.161-.124*j),.027,'trim',12)
            m.rod((-1.01,y,2.161-.124*j),(-1.031,y,2.161-.124*j),.021,'red' if j==0 else 'ink',10)
        for i in range(5):
            for j in range(9):
                skin(m,'x',-1,(-.986,-1.279+i*.011,2.072+j*.009),.005,.005,'grille')
    # Darkened recesses with a face plate, screws and folded metal edging.
    m.part='fascia hardware'
    for y in [-1.287,-.93,-.673,-.343,.221]:
        for h in [1.934,2.237]:
            m.rod((-.98,y,h),(-.991,y,h),.0053,'trim',7)
            skin(m,'x',-1,(-.992,y,h),.0067,.0019,'ink')
    m.box(-1.027,-.539,2.255,.053,1.611,.01,'rubber')
    for y in [-1.308,.236]:
        m.prism('y',y-.009,y+.009,[(-.912,1.928),(-1.038,1.928),(-1.02,2.247),(-.912,2.25)],desk)
    # Folded glare hood and short demister louvers along the glass.
    for j in range(27):
        m.box(-.641,-1.19+j*.044,2.023,.071,.007,.016,'rubber')
    m.part='switchgear'
    m.panel('z',(-1.169,-.599,1.933),.355,1.393,.031,.044,base,.013)
    for x,y in [(-1.121,-1.027),(-1.125,-.564),(-1.176,-.215),(-1.123,.015)]:
        rotary(m,x,y,1.958,y==.015)
    for j in range(6):
        for k in range(2):
            x=-1.108-k*.089;y=-.943+j*.054
            m.box(x,y,1.961,.064,.044,.015,'rubber')
            m.panel('z',(x,y,1.978),.051,.036,.004,.024,'frame' if j>0 else 'amber',steps=1)
            skin(m,'z',1,(x,y,1.991),.023,.012,'ivory')
            for i in [-1,1]:skin(m,'z',1,(x,y+i*.003,1.992),.012,.002,'ink')
    m.part='master controller'
    for q in ([-1.149,-.392] if old else [-1.149]):
        m.panel('z',(-1.248,q,1.976),.266,.198,.047,.115,'frame',.014)
        if old:
            m.rod((-1.248,q,2.028),(-1.248,q,2.075),.092,'rubber',24)
            m.rod((-1.248,q,2.074),(-1.248,q,2.087),.082,'bronze',24)
        else:
            m.panel('z',(-1.241,q,2.039),.232,.059,.024,.022,'ink')
            for j in range(12):
                m.box(-1.333+.016*j,q+.061,2.034,.005,.026,.009,'red' if j<3 else 'white')
    # Trains' right-hand service brake and controller are separate objects in the cab view.
    m.part='notepad and radio'
    m.panel('z',(-1.082,.28,1.937),.265,.261,.017,.016,'brown')
    printed(m,'z',(-1.088,.281,1.947),.24,.225,0,0,428,250)
    m.box(-.982,.281,1.952,.014,.095,.018,'trim')
    m.part='line radio'
    m.panel('z',(-1.189,.064,1.97),.311,.071,.029,.053,'frame',.009)
    m.panel('z',(-1.189,.064,2.015),.286,.06,.027,.052,'rubber',.009)
    for i in [-1,1]:
        m.panel('z',(-1.189+i*.115,.064,2.03),.08,.08,.029,.078,'ink',.011)
    pts=[(-1.312-.049*t+.013*cos(t*23*pi),.064+.014*sin(t*23*pi),2.02-.256*t) for t in [i/102 for i in range(103)]]
    m.tube(pts,.0045,'rubber',5)
    cable(m,pts[-1],(-1.381,.071,1.486),(-1.328,.14,1.87),.005,'rubber',13)
    m.panel('z',(-1.096,.738,1.97),.233,.321,.047,.07,'frame')
    for i in [-1,1]:
        m.rod((-1.095,.742+.103*i,2.001),(-1.095,.742+.103*i,2.091),.052,'ink',12)
    m.panel('z',(-1.095,.742,2.091),.071,.267,.031,.045,'rubber',.008)
    cable(m,(-1.095,.857,2.086),(-1.346,.982,1.842),(-1.095,1.216,1.96),.009,'rubber',12)
    # Window posts, anti-glare visor, overhead lamp and cab seat.
    m.part='cab trim'
    for s in [-1,1]:
        m.panel('x',(-.904 if series=='E217' else -.673,s*1.314,2.692),.078,1.082,.029,.078,base,.012,skew=-.158 if not old else -.047)
        m.box(-1.571,s*1.295,3.144,1.396,.073,.112,desk)
    m.rod((-.633,-1.291,3.131),(-.633,-.349,3.131),.044,'rubber')
    m.box(-.635,-.81,3.104,.017,.886,.031,'rubber')
    for y in [-1.304,-.356]:
        m.box(-.659,y,3.122,.069,.029,.096,base)
    m.box(-.654,-.823,3.084,.015,.957,.015,'alloy')
    m.box(-.666,-.823,3.078,.017,.119,.021,'frame')
    m.panel('z',(-1.68,-.566,3.232),.47,.741,.024,.059,'white',.012)
    m.panel('z',(-1.68,-.566,3.201),.288,.56,.025,.014,'lamp')
    m.rod((-2.315,-.807,1.193),(-2.315,-.807,1.734),.109,'frame',8)
    m.panel('z',(-2.279,-.807,1.737),.541,.546,.098,.118,'cloth',.023)
    m.panel('x',(-2.548,-.807,2.061),.563,.736,.09,.114,'cloth',.017,skew=-.12)

def generate():
    setup()
    for i,series in enumerate(['113','E217','E235']):
        m=Mesh('Cab'+series)
        cab(m,series)
        o=m.build();o.location.y=-i*380
    m=Mesh('CabNeedle')
    m.prism('x',-.002,.002,[(-.004,-.021),(.004,-.021),(.001,.101),(-.001,.101)],'amber')
    m.rod((-.005,0,0),(.006,0,0),.009,'trim',12)
    m.build()
    m=Mesh('CabMain')
    m.rod((0,0,0),(0,0,.144),.018,'metal',10)
    m.rod((0,-.038,.141),(0,.141,.141),.032,'rubber',16)
    m.rod((0,.138,.141),(0,.148,.141),.032,'metal',16)
    m.box(.003,.068,.171,.029,.071,.01,'amber')
    m.build()
    for name,sg,col in [('CabPower',1,'rubber'),('CabBrake',-1,'varnish')]:
        m=Mesh(name)
        m.rod((0,0,0),(0,0,.049),.026,'trim',12)
        m.rod((0,0,.049),(0,sg*.173,.049),.018,'bronze',12)
        m.rod((0,sg*.059,.049),(0,sg*.175,.049),.027,col,14)
        m.rod((0,sg*.174,.049),(0,sg*.188,.049),.026,'trim',14)
        o=m.build();o.location.y=sg*40
    save('Cabs')
