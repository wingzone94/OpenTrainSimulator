"""Cab furniture in metres from leading coupler. Gauge centres also specified in FleetView.h."""
from mesh import Mesh,setup,save,pi,sin,cos
from fittings import skin,ring,cable
from cars import config

def dial(m,y,z,r,face='speed',x=-.994):
    m.part='meter bezels'
    m.rod((x+.06,y,z),(x-.004,y,z),r*1.22,'rubber',36)
    ring(m,'x',-1,(x-.005,y,z),r*2.275,r*2.275,r*1.13,r*.064,.002,'alloy',n=9)
    ring(m,'x',-1,(x-.007,y,z),r*2.143,r*2.143,r*1.06,r*.077,.003,'ink',n=9)
    skin(m,'x',-1,(x-.011,y,z),2*r,2*r,face,r,n=10)
    if face!='speed':
        m.rod((x-.013,y,z),(x-.013,y+r*.52,z+r*.51),.0032,'red',5)
        m.rod((x-.013,y,z),(x-.013,y-r*.63,z+r*.244),.0023,'ink',5)
        m.rod((x-.011,y,z),(x-.014,y,z),.006,'bronze',8)
    for j in [1,3,5,7]:
        theta=j*pi/4
        m.rod((x,y+r*1.169*cos(theta),z+r*1.169*sin(theta)),
              (x-.007,y+r*1.169*cos(theta),z+r*1.169*sin(theta)),.0034,'trim',5)
def monitor(m,y,z,w,h,gauge=False):
    m.part='displays'
    m.panel('x',(-.953,y,z),w+.051,h+.044,.021,.112,'ink',.011)
    ring(m,'x',-1,(-1.009,y,z),w+.012,h+.013,.008,.007,.004,'frame')
    skin(m,'x',-1,(-1.014,y,z),w,h,'display' if gauge else 'lcd',.004)
    for i in range(9):
        m.panel('x',(-1.011,y+w*(i-4)*.102,z-h*.5-.014),w*.073,.011,.002,.006,'frame',steps=1)
        skin(m,'x',-1,(-1.015,y+w*(i-4)*.102,z-h*.5-.014),.008,.002,'white')
    if gauge:
        skin(m,'x',-1,(-1.016,y-.065,z),.187,.187,'speed',.093,n=10)
        for k in range(3):
            skin(m,'x',-1,(-1.016,y+.109,z+.059-k*.049),.08,.023,'pilot' if k==1 else 'glass',.004)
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
def cab(m,series):
    m.part='fascia'
    d=config(series,'Front')
    old=series=='113';lcd=series=='E235'
    base='console' if old else 'frame'
    desk='console' if old else 'ink'
    # Base, ledge, bevelled brow, writing surface and right-hand auxiliary desk.
    m.prism('y',-1.383,1.402,[(-.259,1.174),(-.964,1.174),(-1.034,1.728),
               (-1.282,1.773),(-1.282,1.821),(-.323,1.922)],base)
    m.panel('z',(-.848,-.422,1.87),1.059,1.897,.063,.112,base,.018)
    m.panel('z',(-.789,.931,1.895),.947,.803,.024,.101,desk,.016)
    m.panel('z',(-.522,-.019,1.972),.254,2.721,.045,.057,desk,.013)
    m.panel('x',(-.833,-.541,2.062),1.628,.391,.068,.266,base,.024)
    m.panel('x',(-.969,-.556,2.083),1.506,.304,.041,.027,desk,.009)
    m.panel('z',(-.851,-.548,2.257),.419,1.681,.046,.045,desk,.011)
    m.panel('z',(-.857,-.548,2.279),.408,1.651,.033,.011,'rubber')
    m.panel('x',(-.757,.675,2.037),.746,.246,.05,.235,base,.014)
    m.panel('x',(-.878,.673,2.052),.672,.182,.022,.033,'ink',.006)
    for j in range(9):
        y=.39+.067*j
        m.panel('x',(-.897,y,2.057),.058,.103,.006,.011,'frame',steps=2)
        for k in range(3):skin(m,'x',-1,(-.905,y,2.092-.036*k),.039,.012,'amber' if j==0 and k==2 else 'glass')
    m.part='instrument fascia'
    if old:
        dial(m,-.795,2.086,.115)
        dial(m,-1.082,2.092,.089,'pressure')
        dial(m,-.511,2.092,.094,'pressure')
        dial(m,-.274,2.092,.082,'pressure')
        for y in (-.076,.087):dial(m,y,2.12,.059,'pressure')
        switches(m,-.15,2.009,9)
    elif lcd:
        monitor(m,-1.114,2.094,.269,.193)
        monitor(m,-.731,2.094,.377,.213,True)
        monitor(m,-.289,2.094,.381,.213)
        switches(m,-.042,2.149,6)
        switches(m,-.042,2.081,6)
        switches(m,-.042,2.013,6)
    else:
        dial(m,-.795,2.086,.113)
        dial(m,-1.082,2.092,.087,'pressure')
        dial(m,-.515,2.089,.093,'pressure')
        monitor(m,-.155,2.083,.385,.21)
        for k in range(5):switches(m,.096,2.189-.046*k,3)
    m.part='switchgear'
    m.panel('z',(-1.169,-.599,1.933),.355,1.393,.031,.044,desk,.013)
    for x,y in [(-1.121,-1.027),(-1.125,-.564),(-1.176,-.215),(-1.123,.015)]:
        rotary(m,x,y,1.958,y==.015)
    for j in range(6):
        for k in range(2):
            x=-1.108-k*.089;y=-.942+j*.055
            m.box(x,y,1.961,.064,.044,.015,'rubber')
            m.panel('z',(x,y,1.978),.051,.036,.004,.024,'frame' if j>0 else 'amber',steps=1)
            skin(m,'z',1,(x,y,1.991),.022,.012,'white')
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
    m.box(-1.088,.281,1.947,.241,.227,.005,'ivory')
    for j in range(14):
        m.box(-1.181+j*.015,.277,1.95,.001,.187,.001,'ink')
    for k in range(4):
        m.box(-1.075,.213+k*.035,1.95,.2,.001,.001,'ink')
    m.panel('z',(-1.096,.738,1.97),.233,.321,.047,.07,'frame')
    for i in [-1,1]:
        m.rod((-1.095,.742+.103*i,2.001),(-1.095,.742+.103*i,2.091),.052,'ink',12)
    m.panel('z',(-1.095,.742,2.091),.071,.267,.031,.045,'rubber',.008)
    cable(m,(-1.095,.857,2.086),(-1.346,.982,1.842),(-1.095,1.216,1.96),.009,'rubber',12)
    # Window posts, anti-glare visor, overhead lamp and cab seat.
    m.part='cab trim'
    for s in [-1,1]:
        m.panel('x',(-.524,s*1.335,2.692),.106,1.138,.038,.129,base,.012,skew=-.158 if not old else -.047)
        m.box(-1.397,s*1.33,3.17,1.711,.083,.157,desk)
    m.rod((-.633,-1.291,3.131),(-.633,-.349,3.131),.044,'rubber')
    m.box(-.635,-.81,3.072,.017,.886,.063,'fabric')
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

