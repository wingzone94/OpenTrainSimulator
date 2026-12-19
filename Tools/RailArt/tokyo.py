"""Own low-overhead traffic models for the compressed Yokohama–Tokyo section.
Lengths and profiles are gameplay approximations. No logos or reference pixels.
"""
from math import cos, sin, pi
from mesh import Mesh, setup, save
from fittings import skin
import traffic

def bullet(m, code, role):
    cab=role!='Coach'
    supreme=code=='N700S'
    top=3.59
    # Lofted shoulder, flared side ridges, low central beak and raised canopy.
    # Ring coordinates: longitudinal position, half-width, sill and crown.
    sections=[(-12.33,1.59,.40,3.48),(-12.17,1.675,.30,top)]
    if cab:
        sections += [(-3.5,1.675,.30,top),(-1.4,1.672,.30,3.57),
                     (.35,1.661,.30,3.40),(1.65,1.64,.30,3.04),
                     (3.12,1.625,.31,2.58),(4.65,1.58,.32,2.13),
                     (6.4,1.545 if supreme else 1.47,.34,1.88),
                     (8.4,1.427 if supreme else 1.31,.37,1.55),
                     (9.9,1.255 if supreme else 1.10,.43,1.29),
                     (11.1,.914 if supreme else .829,.49,1.09),
                     (11.92,.59,.56,.951),(12.26,.318,.63,.857),(12.38,.065,.70,.799)]
    else:
        sections += [(12.17,1.675,.30,top),(12.33,1.59,.40,3.48)]
    def shape(x,w,b,z):
        shoulder=min(1,max(0,(x-1)/4))*min(1,max(0,(12.3-x)/3)) if cab else 0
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
                    rows.append([(x,sg*(.023+u*w*f),z+.023+rise*(1-u**2)-.105*u**2+(.012 if not frame else 0))
                                 for u in (0,.32,.64,.89,1.)])
                for a,b in zip(rows,rows[1:]):
                    for j in range(4):
                        q=[a[j],b[j],b[j+1],a[j+1]]
                        m.face(q if sg>0 else q[::-1],'ink' if frame else 'cabglass',smooth=True)
            m.part='recessed light clusters'
            y=sg*(1.485 if supreme else 1.385)
            m.panel('y',(7.66,y,1.065),1.37,.235,.108,.055,'darkglass',.012)
            for j in range(3 if supreme else 2):
                skin(m,'y',sg,(7.41+j*.266,y+sg*.035,1.066),.21,.132,
                     'red' if role=='Rear' else 'lamp',.046)
            if not m.lod:
                m.rod((1.77,sg*.15,3.194),(2.76,sg*.498,2.72),.018,'ink',5)
                m.rod((10.63,sg*1.08,.816),(11.65,sg*.712,.807),.022,'trim',5)
    for sg in (-1,1):
        def plate(x,z,b,h,mat,r=.02,off=0.):
            skin(m,'y',sg,(x,sg*(1.68+off),z),b,h,mat,r if m.lod<2 else 0)
        m.part='parallel blue waistlines'
        end=.55 if cab else 12.13
        for z,h in ((1.18,.20),(1.37,.042)):
            plate((end-12.13)/2,z,end+12.13,h,'azure',.01)
        if cab:
            for (x,w,b,z),(xx,ww,bb,zz) in zip(sections[4:10],sections[5:11]):
                def p(t,u):
                    return (t,sg*((w if t==x else ww)+.009),u-max(0,t-.35)*.036)
                q=[p(x,1.08),p(xx,1.08),p(xx,1.28),p(x,1.28)]
                m.face(q if sg<0 else q[::-1],'azure')
        m.part='flush doors'
        for x in ([-11.,-2.7] if cab else [-11.,11.]):
            plate(x,2.054,.875,1.976,'frame',.079,.013)
            plate(x,2.054,.828,1.922,'white',.073,.017)
            plate(x,2.409,.336,.624,'darkglass',.082,.021)
            plate(x,1.18,.821,.20,'azure',.005,.024)
            if supreme:plate(x+.614,1.74,.28,.092,'bronze',.026,.026)
        m.part='passenger windows'
        for i in range(7 if cab else 20):
            x=-9.68+1.016*i
            if m.lod==0:plate(x,2.243,.553,.583,'rubber',.096)
            plate(x,2.243,.513,.544,'darkglass',.091,.006)
            if not m.lod:plate(x,2.445,.47,.048,'skyblue',.017,.01)
        m.part='underfloor skirts'
        for j in range(6 if cab else 8):
            x=-10.5+3*j
            skin(m,'y',sg,(x,sg*1.624,.665),2.962,.426,'alloy',.048)
            if not m.lod:
                skin(m,'y',sg,(x,sg*1.641,.697),1.262,.17,'grille',.025)
    for x in (-8.75,8.75):
        for e in (-1,1):
            a=x+1.25*e
            m.rod((a,-.893,.431),(a,.893,.431),.124,'undercar',6)
            for sg in (-1,1):
                m.rod((a,.668*sg,.431),(a,.819*sg,.431),.43,'frame',14 if not m.lod else 7)
    for x in ([-12.405] if cab else [-12.405,12.405]):
        m.panel('x',(x,0,1.932),3.108,2.97,.379,.163,'rubber',.041)
    if not cab:
        for sg in (-1,1):
            m.panel('y',(0,sg*.913,3.619),4.11,.196,.085,.108,'trim',.023)

def commuter(m,code,role):
    d=traffic.spec(code,role)
    rake=traffic.body(m,d)
    for s in (-1,1):traffic.sides(m,d,s)
    if d['cab']:traffic.nose(m,d,rake)
    traffic.running(m,d)
    if code=='Keikyu1000':
        # Shorter 18 m car on standard gauge, with three pairs of doors.
        m.data=[(part,[(x*.9,y*(1.29 if part=='running gear' and abs(y)<.85 else 1),z)
                         for x,y,z in pts],mat,uv,ao,sm) for part,pts,mat,uv,ao,sm in m.data]

def generate():
    setup()
    for i,code in enumerate(['N700S','N700A','E2337000','E1311000','Keikyu1000']):
        for j,role in enumerate(['Front','Rear','Coach']):
            for lod in range(3):
                m=Mesh('Opp'+code+'_'+role,lod)
                if i<2:bullet(m,code,role)
                else:commuter(m,code,role)
                obj=m.build()
                obj.location=(-j*2750,-i*488,0)
                obj['prototype']=code
                obj['role']=role
                obj['game_length_m']=25 if i<2 else 18 if i==4 else 20
    save('TokyoTraffic')
