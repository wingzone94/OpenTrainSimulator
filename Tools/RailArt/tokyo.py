"""Own low-overhead traffic models for the compressed Yokohama–Tokyo section.
N700 lead and intermediate datums follow Nippon Sharyo. Loft details remain estimates.
See docs/Revision2/Fleet.md. No logos or reference pixels.
"""
from math import cos, sin, pi
from mesh import Mesh, setup, save
from fittings import skin
import traffic

def bullet(m, code, role):
    cab=role!='Coach'
    supreme=code=='N700S'
    top=3.60
    half=13.675 if cab else 12.5
    tail=-half+.17
    # Extend the passenger saloon between the rear door and the cab. Keep
    # window pitch, truck centres, windscreen and individual fittings rigid.
    # Lofted shoulder, flared side ridges, low central beak and raised canopy.
    # Ring coordinates: longitudinal position, half-width, sill and crown.
    sections=[(tail,1.59,.40,3.48),(tail+.16,1.68,.30,top)]
    if cab:
        sections += [(-4.93,1.68,.30,top),(-.285,1.677,.30,3.58),
                     (1.525,1.664,.30,3.40),(2.825,1.64,.30,3.04),
                     (4.295,1.625,.31,2.58),(5.825,1.58,.32,2.13),
                     (7.575,1.545 if supreme else 1.47,.34,1.88),
                     (9.575,1.427 if supreme else 1.31,.37,1.55),
                     (11.075,1.255 if supreme else 1.10,.43,1.29),
                     (12.275,.914 if supreme else .829,.49,1.09),
                     (13.095,.59,.56,.951),(13.435,.318,.63,.857),(13.675,.065,.70,.799)]
    else:
        sections += [(12.17,1.68,.30,top),(12.33,1.59,.40,3.48)]
    def shape(x,w,b,z):
        shoulder=min(1,max(0,(x-2.175)/4))*min(1,max(0,(13.475-x)/3)) if cab else 0
        fin=(.19 if supreme else .065)*shoulder
        side=[(.81,0),(.916,.035),(.986,.211),(1,.488),(.995,.662+fin),
              (.951,.781+fin),(.853,.871+fin*.57),(.689,.942),(.412,.987)]
        if m.lod==2:side=side[::2]
        return [(x,u*w,b+(z-b)*v) for u,v in side+[(0,1)]+[(-a,h) for a,h in reversed(side)]]
    m.part='fluted aerodynamic skin'
    m.shell([shape(*r) for r in sections],'white',smooth=True)
    m.part='coupler cover and glazing'
    if cab:
        # Curved windscreen with black gasket, separate panes and centre mullion.
        for sg in (-1,1):
            for frame in (True,False):
                rows=[]
                for x,z,w,rise in [(-1.28,3.57,.615,.12),(-.68,3.54,.952,.145),(.52,3.37,1.08,.18),
                                   (1.83,3.00,.99,.14),(2.89,2.65,.72,.09),(3.43,2.49,.21,.02)]:
                    f=1 if frame else .918
                    rows.append([(x+1.175,sg*(.023+u*w*f),z+.023+rise*(1-u**2)-.105*u**2+(.012 if not frame else 0))
                                 for u in (0,.32,.64,.89,1.)])
                for a,b in zip(rows,rows[1:]):
                    for j in range(4):
                        q=[a[j],b[j],b[j+1],a[j+1]]
                        m.face(q if sg>0 else q[::-1],'ink' if frame else 'cabglass',smooth=True)
            m.part='recessed light clusters'
            y=sg*(1.485 if supreme else 1.385)
            m.panel('y',(8.835,y,1.065),1.37,.235,.108,.055,'darkglass',.012)
            for j in range(3 if supreme else 2):
                skin(m,'y',sg,(8.585+j*.266,y+sg*.035,1.066),.21,.132,
                     'red' if role=='Rear' else 'lamp',.046)
            if not m.lod:
                m.rod((2.945,sg*.15,3.194),(3.935,sg*.498,2.72),.018,'ink',5)
                m.rod((11.805,sg*1.08,.816),(12.825,sg*.712,.807),.022,'trim',5)
    for sg in (-1,1):
        def plate(x,z,b,h,mat,r=.02,off=0.):
            skin(m,'y',sg,(x,sg*(1.68+off),z),b,h,mat,r if m.lod<2 else 0)
        m.part='parallel blue waistlines'
        end=1.725 if cab else 12.13
        start=tail+.20
        for z,h in ((1.18,.20),(1.37,.042)):
            plate((end+start)/2,z,end-start,h,'azure',0.)
        if cab:
            for (x,w,b,z),(xx,ww,bb,zz) in zip(sections[4:10],sections[5:11]):
                def p(t,u):
                    return (t,sg*((w if t==x else ww)+.009),u-max(0,t-1.525)*.036)
                q=[p(x,1.08),p(xx,1.08),p(xx,1.28),p(x,1.28)]
                m.face(q if sg<0 else q[::-1],'azure')
        m.part='flush doors'
        for x in ([-12.175,-1.525] if cab else [-11.,11.]):
            plate(x,2.054,.875,1.976,'frame',.079,.013)
            plate(x,2.054,.828,1.922,'white',.073,.017)
            plate(x,2.409,.336,.624,'darkglass',.082,.021)
            plate(x,1.18,.821,.20,'azure',.005,.024)
            if supreme:plate(x+.614,1.74,.28,.092,'bronze',.026,.026)
        m.part='passenger windows'
        for i in range(9 if cab else 20):
            x=(-10.855 if cab else -9.68)+1.016*i
            if m.lod==0:plate(x,2.243,.553,.583,'rubber',.096)
            plate(x,2.243,.513,.544,'darkglass',.091,.006)
            if not m.lod:plate(x,2.445,.47,.048,'skyblue',.017,.01)
        m.part='underfloor skirts'
        for j in range(7 if cab else 8):
            x=tail+1.83+3*j
            skin(m,'y',sg,(x,sg*1.624,.665),2.962,.426,'alloy',.048)
            if not m.lod:
                skin(m,'y',sg,(x,sg*1.641,.697),1.262,.17,'grille',.025)
    for x in (-8.75,8.75):
        for e in (-1,1):
            a=x+1.25*e
            m.rod((a,-.893,.431),(a,.893,.431),.124,'undercar',6)
            for sg in (-1,1):
                m.rod((a,.668*sg,.431),(a,.819*sg,.431),.43,'frame',14 if not m.lod else 7)
    for x in ([-13.58] if cab else [-12.405,12.405]):
        m.panel('x',(x,0,1.932),3.108,2.97,.379,.163,'rubber',.041)
    if m.lod<2:
        m.part='door recesses and continuous sill'
        for sg in (-1,1):
            reach=1.14 if cab else 12.012
            m.box(.5*(reach+tail+.35),sg*1.649,.737,reach-tail-.35,.036,.031,'roof')
            for x in ([-12.175,-1.525] if cab else [-11.,11.]):
                for j in (-1,1):
                    m.box(x+j*.454,sg*1.707,2.083,.021,.009,1.971,'roof')
                m.box(x,sg*1.693,1.054,.914,.075,.037,'alloy')
                m.box(x+.514,sg*1.686,2.92,.038,.02,.123,'red')
        if cab:
            m.part='undercarriage fairings and roof seals'
            for sg in (-1,1):
                for j in range(3):
                    m.box(-9.93+j*3.42,sg*1.169,3.399,3.399,.035,.046,'trim')
                for x in [-7.965,-4.589,-1.669]:
                    m.rod((x,sg*1.579,3.084),(x,sg*1.522,3.201),.011,'metal',6)
            m.panel('z',(-4.1,0,3.606),1.69,1.796,.249,.029,'white',.011)
    if not cab:
        for sg in (-1,1):
            m.panel('y',(0,sg*.913,3.619),4.11,.196,.085,.108,'trim',.023)

def commuter(m,code,role):
    from kanagawa import CODES,Regional
    if code in CODES:
        Regional(code,role,m.lod).send(m)
        return
    if code=='E2337000':
        from saikyo import Body
        Body(role,m.lod).send(m)
        return
    d=traffic.spec(code,role)
    rake=traffic.body(m,d)
    for s in (-1,1):traffic.sides(m,d,s)
    if d['cab']:traffic.nose(m,d,rake)
    traffic.running(m,d)

def generate():
    setup()
    from kanagawa import CODES,roles
    for i,code in enumerate(['N700S','N700A','E2337000','E1311000','Keikyu1000',*CODES]):
        for j,role in enumerate(roles(code)):
            for lod in range(3):
                m=Mesh('Opp'+code+'_'+role,lod)
                if i<2:bullet(m,code,role)
                else:commuter(m,code,role)
                obj=m.build()
                obj.location=(-j*2750,-i*488,0)
                obj['prototype']=code
                obj['role']=role
                obj['game_length_m']=(27.35 if role!='Coach' else 25.) if i<2 else 18 if i==4 else 20
                traffic.datums(obj,obj['game_length_m'],code,role)
    save('TokyoTraffic')
