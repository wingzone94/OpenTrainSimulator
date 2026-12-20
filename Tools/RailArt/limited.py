"""Private original sleepers and limited express rolling stock.
Lengths are coupling pitches. Unmeasured details remain approximations.
No lettering or brand marks are taken from train photographs.
"""
from math import pi,cos,sin
from mesh import Mesh,setup,save,rounded
from fittings import bogie,coupler,skin,light,plane
from cars import cooler
import traffic

lengths={'285':(21.67,21.30,2.935),'373':(21.30,21.30,2.947),'E259':(21.43,20.50,2.946)}
def glazing(m,side,x,y,z,w,h,r=.073,warm=False,frame='rubber',tilt=0.):
    bevel=(.021 if not m.lod else .013)
    mat='glass' if not warm else 'cream'
    def plane_at(d,height,width,level,pigment,radius):
        skin(m,'y',side,(x,side*(y+d+tilt*(level-z)),level),width,height,pigment,radius,tilt*side,n=[4,2,1][m.lod])
    plane_at(.02,h,w,z,frame,r)
    plane_at(.029,h-2*bevel,w-2*bevel,z,mat,r*.8)
    if not m.lod:
        plane_at(.031,.072*h,w-.102,z+.33*h,'trim' if warm else 'cabglass',.011)
        plane_at(.032,.097*h,w-.09,z-.39*h,'varnish' if warm else 'darkglass',.009)

def lower(m,t,L,double=False):
    m.part='bolsters and underfloor equipment'
    for side in [-1,1]:
        bogie(m,side*(7.2 if t!='E259' else 7.075),2.1,.43,True)
        coupler(m,L*side,side)
        if double:
            m.box(.1,side*1.14,.396,11.174,.31,.186,'undercar',.74)
            m.box(side*(L-1.),0,.742,1.481,2.42,.447,'frame',.74)
            continue
        m.box(0,side*.738,1.006,2*L-.71,1.23,.146,'undercar',.69)
        for j in range(5 if not m.lod else 2):
            width=1.879 if not m.lod else 4.73
            x=(j-2)*1.972 if not m.lod else (j-.5)*4.91
            y=(1.068 if side<0 else 1.109)
            mat='roof' if (j%3==0 and side>0) else 'frame' if j%2 else 'undercar'
            m.box(x,.716*side,.704,width,y,.566,mat,.79)
            if not m.lod:
                for k in range(2):
                    xx=x+(k-.5)*.913
                    m.panel('y',(xx,side*1.285,.707),.874,.459,.03,.036,'grille',.01,steps=1)
                    for i in range(3):
                        skin(m,'y',side,(xx,side*1.308,.62+i*.088),.729,.023,'ink')
    if not double:
        if t=='285':
            cooler(m,0.,3.697,4.241,1.79,.304,True)
        elif t=='373':
            cooler(m,2.943,3.588,3.927,1.75,.332,True)
            cooler(m,-2.943,3.588,3.927,1.75,.332,True)
        else:cooler(m,.245,3.63,4.424,1.756,.294,True)
    elif not m.lod:
        for x in (-7.41,7.41):
            m.panel('z',(x,0,4.062),2.878,1.43,.098,.144,'roof',.03)
            for i in range(9):m.box(x-.683+i*.171,0,4.145,.062,1.128,.026,'grille')

def curved_body(m,L,w,cab,base,roof,mat,rake=.05,start=2.3):
    m.part='cant rails roof sheets and shoulder'
    steps=9 if not m.lod else 5
    corner=.55 if roof>=4 else .384
    def section(x,drop,shrink=0.,bend=0.):
        b=w-shrink
        half=[(b-.095,base),(b-.041,base+.043),(b,base+.158),(b,roof-corner-drop)]
        for j in range(1,steps+1):
            a=(pi*.5)*j/(steps+1)
            half.append((b*cos(a)**.58,roof-drop-corner*(1-sin(a))))
        pts=half+[(0,roof-drop)]+[(-y,z) for y,z in half[::-1]]
        return [(x-rake*max(z-start,0.)*bend,y,z) for y,z in pts]
    # Keep the full waist width through the door pillars, then wrap the
    # end cheeks continuously into the front gangway.
    m.shell([section(-L+.22,.083,.059),section(-L+.315,0),
             section(L-(1.416 if cab else .327),0),
             section(L-.529,.026,.033,.58) if cab else section(L-.294,.031,.015),
             section(L-.28 if cab else L-.22,.086,.108 if cab else .051,1. if cab else 0.)],mat,True,True)
    if not m.lod:
        m.part='rain channels and roof seams'
        for side in (-1,1):
            m.box(-.55,side*(w-.012),roof-corner-.026,2*L-1.9,.064,.038,'trim')
            for j in range(3):
                y=side*(.131+.157*j)
                m.box(-.65,y,roof-.03*y*y-.004,2*L-2.37,.034,.031,'alloy')
    for s in ([-1] if cab else [-1,1]):
        m.part='inter-car diaphragm'
        m.panel('x',(s*(L-.137),0.,2.224),1.266,2.337,.122,.211,'rubber',.026)
        if not m.lod:
            for j in range(4):
                m.panel('x',(s*(L-.049-j*.048),0.,2.224),1.293,2.386,.122,.021,'ink',.004)

def doors(m,s,w,x,b,z=2.276,double=False,colour='white',pane='glass',height=2.037):
    m.part='door gasket and recessed jambs'
    def put(inc,offset,az,wd,ht,mat,r=.014):
        skin(m,'y',s,(x+offset,s*(w+inc),az),wd,ht,mat,r,n=2)
    put(.046,0,z,b+.061,height+.064,'rubber',.036)
    for j in (-1,1) if double else [0]:
        centre=j*b*.25
        span=b*.5 if double else b
        put(.052,centre,z,span-.017,height-.008,colour,.026)
        put(.056,centre,z+.172,span-.182,.76,'ink',.058)
        put(.060,centre,z+.17,span-.238,.702,pane,.049)
        if not m.lod:put(.062,centre,z+.47,span-.269,.041,'cabglass')
    if not m.lod:
        m.box(x,s*(w+.037),z-height*.5,b+.039,.094,.03,'trim')
        m.box(x,s*(w+.024),z+height*.5+.068,b+.173,.059,.061,'alloy')

def sunshine(m,s,L,w,cab,role):
    # Deep red below a warm cream waist and very fine gold separator.
    double=role not in ('Solo','Seats')
    def band(x,z,b,h,mat,t=.012):skin(m,'y',s,(x,s*(w+t),z),b,h,mat)
    m.part='sunrise waistband'
    band(-.375,1.215 if double else 1.505,2*L-1.56,1.358 if double else .778,'wine')
    band(-.375,1.923,2*L-1.56,.054,'bronze',.017)
    band(-.375,1.972,2*L-1.56,.026,'trim',.017)
    # Each class has its own rhythm and aperture aspect instead of a
    # continuous two-storey window ribbon.
    if double:
        n=7 if role=='Suite' else 9
        pitch=1.962 if role=='Suite' else 1.533
        for j in range(n):
            x=(j-(n-1)/2)*pitch-.21
            closed=(j*3+(1 if s==1 else 0))%7
            if role!='Suite' or j%2==0:
                glazing(m,s,x, w,1.247,1.014 if n==9 else 1.294,.567,.099,closed==2)
            if role!='Suite' or s>0 or j%2==0:
                glazing(m,s,x,w,3.021,1.016 if n==9 else 1.315,.637,.115,closed==5)
                if m.lod<2:
                    glazing(m,s,x,w-.038,3.446,.956 if n==9 else 1.226,.198,.048,closed==5,tilt=-.182)
        if not cab:glazing(m,s,8.263,w,2.474,.827,.584)
    elif role=='Solo':
        for j in range(10):
            x=-4.854+j*1.105
            if s>0:
                glazing(m,s,x,w,1.625,.699,.449,.079,j==4)
                glazing(m,s,x-.053,w,2.806,.738,.547,.086,j==8)
            elif j%2==0:glazing(m,s,x,w,2.352,1.061,.635)
        glazing(m,s,-6.513,w,2.341,1.452,.817)
    else:
        for j in range(7):
            x=(j-3)*1.832
            glazing(m,s,x,w,1.767,1.482,.52)
            glazing(m,s,x,w,2.858,1.482,.569)
    doors(m,s,w,-8.519,.824,colour='ivory')
    band(-8.519,1.576,.813,.616,'wine',.067)
    if cab:
        doors(m,s,w,7.61,.664,colour='ivory')
        band(7.61,1.576,.653,.616,'wine',.067)
        glazing(m,s,8.91,w,2.551,1.141,.708,.122)
        if not m.lod:
            # Geometric rising sun on the cream cheek.
            x=8.638
            pts=[(.28*cos(j*pi/18),.28*sin(j*pi/18)) for j in range(19)]
            plane(m,'y',s,(x,s*(w+.051),2.023),pts,'bronze')

def express(m,s,L,w,cab,t,role):
    tokai=t=='373'
    m.part='window mask and waist bands'
    width=2*L-(2.061 if cab else .831)
    mid=-.69 if cab else 0.
    def band(z,h,mat,depth=.012):
        skin(m,'y',s,(mid,s*(w+depth),z),width,h,mat)
    if tokai:
        band(2.439,1.104,'ink')
        band(1.653,.288,'white')
        band(1.653,.195,'orange',.016)
    else:
        band(2.424,1.37,'ink')
        band(3.205,.22,'red')
        band(1.399,.413,'trim')
    rhythm=1.009 if tokai else 1.104 if role!='Front' else 1.181
    count=11 if tokai and cab else 12 if tokai else 13 if not cab else 11
    for j in range(count):
        x=mid+rhythm*(j-(count-1)*.5)
        glazing(m,s,x,w+.003,2.427,rhythm-.066,.838 if tokai else .967,.061,frame='darkglass')
        if not m.lod and j%3!=0:
            skin(m,'y',s,(x, s*(w+.044),2.137),rhythm-.108,.173,'cabglass',.033)
    if tokai:
        for x in (-7.521,6.137 if cab else 7.521):
            doors(m,s,w,x,1.297,double=True,colour='metal')
            skin(m,'y',s,(x,s*(w+.067),1.655),1.281,.196,'orange')
            skin(m,'y',s,(x,s*(w+.071),1.653),.013,.201,'ink')
        glazing(m,s,-9.067,w+.003,2.46,1.105,.771,.071)
        if not cab:glazing(m,s,9.067,w+.003,2.46,1.105,.771,.071)
    else:
        doors(m,s,w,-8.811,.948,colour='white')
        if not cab or role=='Rear':doors(m,s,w,7.389 if cab else 8.721,.948)
    if cab:
        doors(m,s,w,7.83 if tokai else 8.13,.666,colour='white' if tokai else 'trim')
        glazing(m,s,9.062,w,2.593 if tokai else 2.891,1.121,.861,.102)
    if m.lod<2:
        x=-6.318 if tokai else -7.67
        m.panel('y',(x,s*(w+.028),3.128),1.011,.281,.041,.05,'rubber',.011)
        for i in range(8):
            skin(m,'y',s,(x+(i-3.5)*.096,s*(w+.062),3.135),.056,.101 if i%3 else .083,'amber' if tokai else 'lamp')

def endmask(m,t,L,w,role):
    sleeper=t=='285'
    tokai=t=='373'
    nex=t=='E259'
    x=L-.166
    top=3.645 if tokai else 4.049 if nex else 4.001
    baseline=1.015
    rake=.21 if sleeper else .174 if nex else .095
    sill=2.33 if nex else 1.875
    width=2*w-.06
    pigment='ivory' if sleeper else 'white' if tokai else 'trim'
    def xx(z,d=0.):return x+d-rake*max(0,z-sill)
    def mask(y,z,b,h,mat,d=.02,r=.026,skew=None):
        skin(m,'x',1,(xx(z,d),y,z),b,h,mat,r,
             (-rake if z>=sill else 0.) if skew is None else skew,n=[6,3,1][m.lod])
    m.part='curved cab cheek, roof and raised cab'
    def ring(shrink,back):
        h=top-baseline
        pts=rounded(width-2*shrink,h-2*shrink,.343-shrink*.42,7 if not m.lod else 4)
        return [(xx(z+h*.5+baseline,-back),y,z+h*.5+baseline) for y,z in pts]
    # The centre line is longitudinal, one continuous rolled shoulder
    # joins the two cheeks. Shape the high cab independently from the car.
    rows=[ring(.01,1.68 if nex else .81),ring(0.,.575),ring(.023,.202),ring(.084,.061),ring(.16,.01)]
    m.shell(rows,pigment,True,True)
    m.part='windscreen and weather strips'
    if sleeper:
        mask(0,1.427,2.674,.821,'wine',.024,.182,0.)
        mask(0,1.896,2.681,.046,'bronze',.025,.009,0.)
        mask(0,2.72,2.573,1.217,'ink',.053,.221)
    elif tokai:
        mask(0,2.69,2.571,1.314,'rubber',.052,.146)
        mask(0,1.653,2.692,.195,'orange',.03,.031)
        mask(0,1.837,2.573,.038,'trim',.038,.013)
    else:
        mask(0,3.185,2.681,1.255,'ink',.046,.2)
        mask(0,3.806,2.057,.125,'red',.079,.062)
        mask(0,1.59,2.61,.885,'white',.025,.108)
        for s in (-1,1):
            m.panel('y',(L-1.303,s*(w-.04),3.446),1.678,.756,.167,.113,'ink',.021,steps=2)
            skin(m,'y',s,(L-1.281,s*(w+.027),3.444),1.37,.507,'cabglass',.096)
    z=3.173 if nex else 2.688
    for s in (-1,1):
        mask(s*.832,z,.798,.866 if nex else .924,'cabglass',.066,.128)
        if m.lod<2:
            mask(s*.836,z-.307,.683,.121,'glass',.077,.033)
            mask(s*.821,z+.386,.671,.032,'trim',.075,.006)
            m.part='wiper arms'
            m.rod((xx(z-.404,.119),s*1.08,z-.404),(xx(z+.12,.119),s*.684,z+.12),.017,'frame',5)
            m.rod((xx(z-.266,.121),s*.829,z-.266),(xx(z+.318,.121),s*.591,z+.318),.016,'ink',5)
    m.part='weatherproof gangway'
    frame='frame' if tokai else 'rubber'
    h=2.062 if tokai else 2.207
    doorTop=1.154+h
    # Fit a vertical door under a raked roof. The recessed hall remains
    # behind the coupling plane even on a pair of joined cab cars.
    mask(0,1.154+h*.5,.902,h+.145,frame,.082,.081,0.)
    mask(0,1.154+h*.5,.793,h,pigment,.094,.061,0.)
    mask(0,doorTop-.562,.566,.796 if not nex else .445,'ink',.1,.062,0.)
    mask(0,doorTop-.562,.475,.691 if not nex else .336,'glass',.106,.047,0.)
    if sleeper:mask(0,1.529,.786,.679,'wine',.107,.008,0.)
    if tokai:
        mask(0,1.653,.789,.193,'orange',.114,.011,0.)
        mask(0,1.946,.621,.299,'display',.125,.017,0.)
        # Hand-built destination strokes for the former Tokai service.
        if not m.lod and role!='Link':
            strokes=[['0001000','1111111','0111110','0101010','0111110','0001000','1111111','0011100','1101011'],
                     ['0010000','1011111','0100000','1011110','0010110','1111111','0011010','0111111','0000010']]
            for i,letter in enumerate(strokes):
                for j,line in enumerate(letter):
                    for k,ch in enumerate(line):
                        if ch=='1':mask((i-.5)*.199+(k-3)*.023,1.946+(4-j)*.022,.022,.021,'led',.133,0.,0.)
    if role=='Link':
        m.panel('x',(L-.067,0,2.278),1.04,2.311,.117,.11,'rubber',.016)
        for j in range(3):m.panel('x',(L-.027-j*.038,0,2.285),1.114,2.324,.10,.019,'ink')
    m.part='marker lamps'
    for s in (-1,1):
        z=2.424 if nex else 1.573 if sleeper else 1.415
        y=.936 if nex else .961
        mask(s*y,z,.557,.31 if nex else .246,'ink',.042,.08,0.)
        for j in range(2):
            bulb='led' if role=='Front' else 'red' if role=='Rear' and j==1 else 'darkglass'
            light(m,xx(z,.083),s*(y+(j-.5)*.234),z,.094 if nex or sleeper else .076,bulb)
        m.part='pilot and skirt'
        m.panel('x',(L-.468,.871*s,.677),.937,.717,.138,.383,'frame' if sleeper else 'alloy',.077)
        if m.lod<2:
            for j in range(3):skin(m,'x',1,(L-.261,.982*s,.527+j*.083),.502,.029,'ink')
            m.box(L-.791,s*1.275,.716,1.035,.107,.73,'frame')
    if not m.lod:
        m.box(x+.022,0,1.101,.115,2.29,.06,'trim')
        m.panel('z',(L-1.75,0,top+.092),.952,.681,.126,.182,'roof',.047)

def generate():
    setup()
    for i,t in enumerate(['285','373','E259','E233Boso']):
        if t=='285':roles=['Front','Rear','Coach','Solo','Suite','Seats','Link']
        elif t=='373':roles=['Front','Rear','Coach','Link']
        else:roles=['Front','Rear','Coach']
        for j,role in enumerate(roles):
            for lod in range(3):
                m=Mesh('Opp'+t+'_'+role,lod)
                if t=='E233Boso':
                    d=traffic.spec(t,role);rake=traffic.body(m,d)
                    for s in [-1,1]:
                        traffic.sides(m,d,s)
                        if not lod:
                            for x in [-8.131,6.744 if d['cab'] else 8.131]:
                                m.part='platform observation camera'
                                m.panel('y',(x,s*1.5,3.057),.181,.184,.036,.129,'white',.016)
                                skin(m,'y',s,(x,s*1.57,3.065),.094,.102,'ink',.042)
                    if d['cab']:traffic.nose(m,d,rake)
                    traffic.running(m,d)
                    L=d['half']
                else:
                    cab=role in ('Front','Rear','Link')
                    h,mid,b=lengths[t];w=b*.5
                    L=(h if cab else mid)*.5
                    sleeper=t=='285'
                    double=sleeper and role not in ('Solo','Seats')
                    roof=4.09 if double else 3.736 if sleeper else 3.655 if t=='E259' else 3.617
                    base=.398 if double else 1.022
                    body='ivory' if sleeper else 'white' if t=='E259' else 'metal'
                    curved_body(m,L,w,cab,base,roof,body,.21 if sleeper else .174 if t=='E259' else .095,
                                2.33 if t=='E259' else 1.875)
                    lower(m,t,L,double)
                    for s in (-1,1):
                        if sleeper:sunshine(m,s,L,w,cab,role)
                        else:express(m,s,L,w,cab,t,role)
                    if cab:endmask(m,t,L,w,role)
                obj=m.build()
                obj.location=(-j*2225,-i*456,0)
                obj['prototype']=t
                obj['role']=role
                traffic.datums(obj,2*L,t,role)
    save('LimitedExpress')
