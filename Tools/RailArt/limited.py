"""Private original sleepers and limited express rolling stock.
Lengths are coupling pitches. Unmeasured details remain approximations.
No lettering or brand marks are taken from train photographs.
"""
from math import pi,cos,sin
from mesh import Mesh,setup,save,rounded
from fittings import bogie,coupler,skin,light,plane
from cars import cooler
from sections import follow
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
        # A double-deck saloon is lower than the two bogie bays.
        low=1.016 if base<.6 and abs(x)>=5.87 else base
        half=[(b-.095,low),(b-.041,low+.043),(b,low+.158),(b,roof-corner-drop)]
        for j in range(1,steps+1):
            a=(pi*.5)*j/(steps+1)
            half.append((b*cos(a)**.58,roof-drop-corner*(1-sin(a))))
        pts=half+[(0,roof-drop)]+[(-y,z) for y,z in half[::-1]]
        return [(x-rake*max(z-start,0.)*bend,y,z) for y,z in pts]
    # Keep the full waist width through the door pillars, then wrap the
    # end cheeks continuously into the front gangway.
    rows=[section(-L+.22,.083,.059),section(-L+.315,0)]
    if base<.6:
        rows.extend(section(u,0) for u in (-5.94,-5.46,5.46,5.94))
    # Leave the forward sweep of the observation cab outside the skin.
    if cab and rake>1.:
        rows.extend((section(L-2.66,0),section(L-1.326,.024,.022,.48),
                     section(L-.286,.091,.075,1.)))
    else:
        rows.extend((section(L-(1.641 if cab else .327),0),
                     section(L-.566,.026,.033,.61) if cab else section(L-.294,.031,.015),
                     section(L-.28 if cab else L-.22,.086,.108 if cab else .051,1. if cab else 0.)))
    m.shell(rows,mat,True,True)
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
    # The cream cab extends down to the red toe. Only the upper deck of
    # the passenger cabin is painted wine. See the I1 sides in Beta5Fleet.
    double=role not in ('Solo','Seats')
    sea=s>0
    def band(a,b,z,h,mat,t=.012):
        skin(m,'y',s,((a+b)*.5,s*(w+t),z),b-a,h,mat)
    m.part='upper deck colour break and gold pinstripe'
    end=5.052 if cab else L-.368
    start=-L+.349
    upper=3.774 if double else 3.542
    band(start,end,(2.276+upper)*.5,upper-2.276,'wine')
    band(start,end,2.249,.035,'bronze',.016)
    band(start,end,2.286,.012,'ivory',.017)
    if cab:band(end,L-.562,1.046,.126,'wine')
    def berth(x,z,b,h=.748,light=False):
        glazing(m,s,x,w,z,b,h,.062,light,'trim')
    def row(n,pitch,x,z,width,height=.748):
        for j in range(n):
            berth(x+(j-(n-1)*.5)*pitch,z,width,height,(j+(2 if s>0 else 0))%7==2)
    m.part='berth and corridor openings'
    if double:
        if role=='Suite':
            if sea:
                row(6,1.824,.03,3.164,1.335)
                row(4,2.724,.03,1.385,1.543)
            else:
                row(4,2.53,-.19,2.633,.862,.63)
        else:
            # Four per level to the mountain side, five on the sea side.
            for z in (1.38,3.167):
                row(5 if sea else 4,1.974,-.212,z,1.211)
            if sea:
                berth(-6.547,2.421,.947)
                berth(6.418 if cab else 6.912,2.438,1.163)
            if not cab:
                berth(8.78,2.421,.985)
                if not sea:berth(6.919,2.388,.988)
    elif role=='Solo':
        row(5,2.107,.338,1.682,.892,.531)
        row(5,2.107,.338,3.025,.943,.539)
        berth(-6.316,2.492,1.458,.861)
    else:
        if sea:
            row(7,1.58,0.,1.771,1.209,.53)
            row(7,1.58,0.,2.932,1.209,.546)
        else:
            row(4,2.64,.24,2.457,1.261,.735)
        berth(7.11,2.435,1.018)
    # Access doors have a tall narrow light, separate from the smaller
    # opening in the crew door on the ivory cheek.
    def door(x,crew):
        z=2.016
        b=.574 if crew else .679
        skin(m,'y',s,(x,s*(w+.035),z),b+.041,1.91,'frame',.039)
        skin(m,'y',s,(x,s*(w+.041),z),b,1.874,'ivory',.035)
        if not crew:
            skin(m,'y',s,(x,s*(w+.045),2.607),b,.655,'wine',.005)
            skin(m,'y',s,(x,s*(w+.05),2.249),b,.035,'bronze')
        u=2.477 if crew else 2.336
        h=.637 if crew else .981
        skin(m,'y',s,(x,s*(w+.054),u),.37,h,'frame',.066)
        skin(m,'y',s,(x,s*(w+.059),u),.322,h-.049,'glass',.057)
        if not m.lod:
            m.box(x,s*(w+.028),1.066,b+.05,.095,.029,'trim')
            skin(m,'y',s,(x+.198,s*(w+.058),1.913),.085,.036,'alloy',.013)
    door(-8.019,False)
    if cab:
        door(7.863,True)
        m.part='driving compartment quarter return'
        poly=[(8.443,3.419),(8.793,3.321),(9.187,3.299),
              (9.593,3.733),(9.116,3.811),(8.702,3.801),(8.429,3.68)]
        for a,c in ((1.,'trim'),(.891,'cabglass')):
            pts=[(9.+(x-9.)*a,3.55+(z-3.55)*a) for x,z in poly]
            plane(m,'y',s,(0,s*(w+.017+(1-a)*.075),0),pts,c)
        if not m.lod:
            m.part='ventilation riser'
            for j in range(10):
                skin(m,'y',s,(6.639+j*.143,s*(w+.017),3.658),.074,.167,'grille',.009)

def sleeper_end(m,L,w,role):
    # The covered split doors are below the high cab. Their vertical seam
    # and the uninterrupted dark windscreen are independent of each other.
    m.part='high sleeper cab and flush doors'
    x=L-.181
    def front(z):
        return x-1.29*max(0.,z-3.061)
    def ring(t,b):
        return [(front(z+2.479)-b,y,z+2.479) for y,z in
                rounded(2*w-t*2,2.996-2*t,.356-t*.41,(9,5,3)[m.lod])]
    m.shell([ring(.006,1.105),ring(.025,.529),ring(.066,.198),ring(.157,.037),ring(.295,0.)],
            'ivory',smooth=True)
    for width,h,off,mat in ((1.407,2.119,.013,'trim'),(1.379,2.092,.018,'ivory')):
        skin(m,'x',1,(x+off,0,2.138),width,h,mat,.11,skew=0.)
    skin(m,'x',1,(x+.021,0,2.132),.009,2.094,'trim')
    # Rolling strip between the skirt and the sliding doors.
    skin(m,'x',1,(x+.021,0,1.038),2.39,.12,'wine',.035)
    z=3.563
    def glass(tint,wid,h,d):
        skin(m,'x',1,(front(z)+d,0,z),wid,h,tint,.19,-1.29)
    glass('trim',2.42,.542,.021)
    glass('rubber',2.361,.511,.033)
    glass('cabglass',2.298,.466,.042)
    for s in (-1,1):
        if not m.lod:
            m.rod((front(3.351)+.076,s*.91,3.351),(front(3.474)+.073,s*.144,3.474),.016,'frame',6)
            m.rod((front(3.454)+.079,s*.21,3.454),(front(3.579)+.078,s*.17,3.579),.014,'ink',6)
        m.part='round paired lamps and dark vent'
        for j,y in enumerate((.861,1.177)):
            p=x+.027-j*.043
            m.rod((p-.082,s*y,1.558),(p,s*y,1.558),.141,'frame',20 if not m.lod else 10)
            mat='lamp' if role=='Front' else 'red' if role=='Rear' and j else 'darkglass'
            light(m,p+.009,s*y,1.558,.102,mat)
        skin(m,'x',1,(x+.03,s*1.01,1.323),.516,.079,'ink',.035)
        m.panel('x',(x-.172,s*.919,.703),.915,.552,.121,.35,'wine',.067)
        m.panel('x',(x-.025,s*.867,.419),.941,.081,.039,.289,'wine',.026)
    if role=='Link':
        m.panel('x',(L-.038,0,2.145),1.16,2.219,.105,.074,'rubber',.021)
    if not m.lod:
        m.part='raised cab roof inlet'
        m.panel('z',(L-3.941,0,4.129),1.983,1.651,.188,.147,'roof',.041)

def express(m,s,L,w,cab,t,role):
    tokai=t=='373'
    m.part='window mask and waist bands'
    back=-L+.421
    edge=L-((1.182 if tokai else 2.105) if cab else .421)
    width=edge-back
    mid=(back+edge)*.5
    def band(z,h,mat,depth=.012):
        skin(m,'y',s,(mid,s*(w+depth),z),width,h,mat)
    if tokai:
        band(2.526,1.063,'ink')
        band(1.871,.231,'white')
        band(1.871,.158,'orange',.016)
        if cab:
            skin(m,'y',s,(L-1.187,s*(w+.014),1.875),1.337,.166,'orange')
    else:
        band(2.424,1.37,'ink')
        band(3.302,.366,'red')
        band(1.399,.413,'trim')
        if cab:
            m.part='silver shoulder behind the observation cab'
            left=edge-.089
            pts=[(left-1.011,1.061),(L-.779,1.061),(L-.779,3.552),(left+.055,3.552),
                 (left-.328,3.211),(left-.544,2.201)]
            plane(m,'y',s,(0,s*(w+.02),0),pts,'alloy')
            skin(m,'y',s,(L-1.287,s*(w+.024),3.795),1.646,.129,'red',.024)
    rhythm=1.015 if tokai else 1.067 if role!='Front' else 1.16
    count=(11 if cab else 12) if tokai else 13 if not cab else 11
    centre=(-.691 if tokai else -.809) if cab else 0.
    zc=2.519 if tokai else 2.427
    for j in range(count):
        x=centre+rhythm*(j-(count-1)*.5)
        glazing(m,s,x,w+.003,zc,rhythm-.034,.951 if tokai else 1.054,.035,frame='darkglass')
        if not m.lod:
            skin(m,'y',s,(x,s*(w+.041),zc-.33),rhythm-.092,.073,'cabglass',.018)
            if j and j%2==0:
                skin(m,'y',s,(x-rhythm*.5,s*(w+.042),zc),.054,1.005,'ink')
    if tokai:
        for x in (-7.521,6.137 if cab else 7.521):
            doors(m,s,w,x,1.297,double=True,colour='metal')
            skin(m,'y',s,(x,s*(w+.067),1.871),1.281,.156,'orange')
            skin(m,'y',s,(x,s*(w+.071),1.871),.013,.161,'ink')
        glazing(m,s,-9.067,w+.003,2.46,1.105,.771,.071)
        if not cab:glazing(m,s,9.067,w+.003,2.46,1.105,.771,.071)
    else:
        doors(m,s,w,-8.811,.948,colour='white')
        if not cab or role=='Rear':doors(m,s,w,6.938 if cab else 8.721,.948)
    if cab:
        doors(m,s,w,7.821 if tokai else 8.079,.626,colour='metal' if tokai else 'alloy')
        if tokai:
            glazing(m,s,9.024,w,2.624,1.328,1.094,.065)
            skin(m,'y',s,(7.821,s*(w+.068),1.871),.606,.161,'orange')
        else:
            skin(m,'y',s,(8.078,s*(w+.069),2.427),.476,.945,'alloy',.033)
            skin(m,'y',s,(8.078,s*(w+.075),2.582),.347,.542,'ink',.029)
    if m.lod<2:
        x=-6.318 if tokai else -7.67
        m.panel('y',(x,s*(w+.028),3.128),1.011,.281,.041,.05,'rubber',.011)
        for i in range(8):
            skin(m,'y',s,(x+(i-3.5)*.096,s*(w+.062),3.135),.056,.101 if i%3 else .083,'amber' if tokai else 'lamp')

def endmask(m,t,L,w,role):
    if t=='285':
        sleeper_end(m,L,w,role)
        return
    tokai=t=='373'
    nex=t=='E259'
    x=L-.166
    top=3.645 if tokai else 4.049
    baseline=1.015
    rake=.264 if nex else .061
    sill=2.784 if nex else 1.919
    width=2*w-.06
    pigment='white' if tokai else 'alloy'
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
    if tokai:
        mask(0,2.678,2.712,1.123,'rubber',.021,.112)
        mask(0,1.875,2.626,.158,'orange',.023,.011)
        mask(0,1.759,2.635,.055,'trim',.025,.008)
        for s in (-1,1):
            mask(s*.898,2.673,.793,1.051,'cabglass',.032,.067)
            mask(s*.644,3.327,.343,.177,'frame',.028,.033)
            on='lamp' if role=='Front' else 'darkglass'
            mask(s*.644,3.327,.274,.124,on,.042,.02)
        z=2.653
    else:
        # The silver folding closure sits entirely below the high cab.
        # The driver has a panoramic screen without a lower door window.
        mask(0,3.384,2.624,.972,'ink',.021,.198)
        mask(0,3.417,2.406,.691,'cabglass',.037,.173)
        mask(0,3.853,2.255,.108,'red',.052,.051)
        mask(0,1.942,1.438,1.829,'frame',.037,.048,0.)
        mask(0,1.94,1.398,1.797,'alloy',.043,.04,0.)
        mask(0,1.94,.015,1.768,'trim',.051,.005,0.)
        for s in (-1,1):
            m.panel('y',(L-1.339,s*(w-.04),3.428),1.639,.792,.14,.112,'ink',.021,steps=2)
            skin(m,'y',s,(L-1.272,s*(w+.027),3.429),1.299,.553,'cabglass',.117)
            mask(s*.982,2.753,.508,.095,'frame',.047,.028)
            mask(s*.982,2.753,.437,.046,'lamp' if role=='Front' else 'glass',.056,.018)
        z=3.401
    if m.lod<2:
        m.part='wiper arms'
        for s in (-1,1):
            dz=.27 if nex else .404
            m.rod((xx(z-dz,.074),s*1.08,z-dz),(xx(z+.052,.074),s*.678,z+.052),.015,'frame',5)
            m.rod((xx(z-.147,.078),s*.851,z-.147),(xx(z+dz*.71,.078),s*.533,z+dz*.71),.014,'ink',5)
    if tokai:
        m.part='Tokai gangway surround and door'
        # Keep each vertical jamb and its glass parallel, with the silver
        # sill and the name plate proud of the bottom of the front window.
        for d,b,h,colour,r in ((.043,.979,2.339,'ink',.133),(.079,.884,2.239,'frame',.096),
                              (.093,.774,2.117,'alloy',.075)):
            skin(m,'x',1,(x+d,0,2.238),b,h,colour,r)
        skin(m,'x',1,(x+.105,0,2.719),.756,1.188,'rubber',.065)
        skin(m,'x',1,(x+.116,0,2.715),.568,1.034,'cabglass',.051)
        skin(m,'x',1,(x+.113,0,1.902),.645,.284,'display',.016)
        if not m.lod and role!='Link':
            strokes=[['0001000','1111111','0111110','0101010','0111110','0001000','1111111','0011100','1101011'],
                     ['0010000','1011111','0100000','1111110','0010110','1111111','0011010','0101010','1000111']]
            for i,letter in enumerate(strokes):
                for j,line in enumerate(letter):
                    for k,ch in enumerate(line):
                        if ch=='1':skin(m,'x',1,(x+.124,-(i-.5)*.199-(k-3)*.023,1.907+(4-j)*.022),.021,.02,'led')
    if role=='Link':
        m.panel('x',(L-.067,0,2.278),1.04,2.311,.117,.11,'rubber',.016)
        for j in range(3):m.panel('x',(L-.027-j*.038,0,2.285),1.114,2.324,.10,.019,'ink')
    m.part='marker lamps'
    for s in (-1,1):
        z=1.484 if nex else 1.441
        y=.995 if nex else .888
        mask(s*y,z,.549,.192 if nex else .181,'ink',.037,.039,0.)
        for j in range(2):
            bulb='lamp' if role=='Front' and j==0 else 'red' if role=='Rear' and j==1 else 'darkglass'
            light(m,xx(z,.062),s*(y+(j-.5)*.234),z,.073 if nex else .069,bulb)
        m.part='pilot and skirt'
        m.panel('x',(L-.468,.871*s,.677),.937,.717,.138,.383,'trim' if nex else 'alloy',.077)
        if m.lod<2:
            for j in range(3):skin(m,'x',1,(L-.261,.982*s,.527+j*.083),.502,.029,'ink')
            m.box(L-.791,s*1.275,.716,1.035,.107,.73,'frame')
    if not m.lod:
        m.box(x+.022,0,1.101,.115,2.29,.06,'trim')
        m.panel('z',(L-1.75,0,top+.092),.952,.681,.126,.182,'roof',.047)

def assemble(selected=None):
    """Build whole families. Subsets keep deterministic row and column positions."""
    for i,t in enumerate(['285','373','E259','E233Boso']):
        if selected is not None and t not in selected:continue
        if t=='285':roles=['Front','Rear','Coach','Solo','Suite','Seats','Link']
        elif t=='373':roles=['Front','Rear','Coach','Link']
        else:roles=['Front','Rear','Coach']
        for j,role in enumerate(roles):
            for lod in range(3):
                m=Mesh('Opp'+t+'_'+role,lod)
                if t=='E233Boso':
                    from kanagawa import Regional
                    unit=Regional(t,role,lod)
                    unit.send(m)
                    for s in [-1,1]:
                        if not lod:
                            for x in [-9.322,7.756 if unit.cab else 9.322]:
                                m.part='platform observation camera'
                                m.panel('y',(x,s*1.5,3.057),.181,.184,.036,.129,'white',.016)
                                skin(m,'y',s,(x,s*1.57,3.065),.094,.102,'ink',.042)
                    L=10.
                else:
                    cab=role in ('Front','Rear','Link')
                    h,mid,b=lengths[t];w=b*.5
                    L=(h if cab else mid)*.5
                    sleeper=t=='285'
                    double=sleeper and role not in ('Solo','Seats')
                    roof=4.09 if double else 3.736 if sleeper else 3.655 if t=='E259' else 3.617
                    base=.398 if double else 1.022
                    body='ivory' if sleeper else 'white' if t=='E259' else 'metal'
                    curved_body(m,L,w,cab,base,roof,body,1.29 if sleeper else .264 if t=='E259' else .061,
                                3.061 if sleeper else 2.784 if t=='E259' else 1.919)
                    for s in (-1,1):
                        if sleeper:sunshine(m,s,L,w,cab,role)
                        else:express(m,s,L,w,cab,t,role)
                    if cab:endmask(m,t,L,w,role)
                    # Waist, solebar and cantrail as seen head-on in photographs.
                    low,top={'285':(.04,.095),'373':(.06,.07),'E259':(.065,.07)}[t]
                    follow(m,0,[(1.02,low),(1.885,0.),(roof-.42,top)],w)
                    lower(m,t,L,double)
                obj=m.build()
                obj.location=(-j*2225,-i*456,0)
                obj['prototype']=t
                obj['role']=role
                traffic.datums(obj,2*L,t,role)


def generate():
    setup()
    assemble()
    save('LimitedExpress')
