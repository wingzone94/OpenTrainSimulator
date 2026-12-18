"""Parametric Yokosuka stock. The decks, windows, levels and sliding leaves are physical apertures."""
import json
from pathlib import Path
from mesh import Mesh, setup, save, pi, sin, cos
from markings import mark
import sections
from fittings import skin,plane,ring,pane,light,bogie,coupler,cable
STOCK=json.loads(Path(__file__).with_name('stock.json').read_text())

def config(series,role):
    d=STOCK[series].copy()
    cab=role=='Front'
    green=role.startswith('Green')
    if green:d.update(d[role[0].lower()+role[1:]])
    else:d['doors']=d['cabDoors' if cab else 'ordinaryDoors']
    d.update(series=series,role=role,cab=cab,green=green,dd=d.get('levels')==2)
    d['half']=d['width']/2
    d['old']=series=='113'
    d['paint']=d['old'] and not d['dd']
    d['weld']=series=='E235'
    d['ax']=-d['body']*.5
    d['bx']=d['ax']+(d['cabLength'] if cab else d['body'])
    d['tip']=d['bx']-({'113':.378,'E217':.675,'E235':.59}[series] if cab else 0)
    return d

def bands(d,center=False):
    if d['paint']:return [(1.806,3.25,'cream')]
    if d['dd'] and center:
        if d['old']:return [(1.83,2.005,'navy'),(2.005,2.303,'ivory'),(2.303,2.479,'navy')]
        if d['weld']:return [(1.90,2.04,'azure'),(2.04,2.27,'ivory'),(2.27,2.41,'azure')]
        return [(1.85,2.02,'blue'),(2.02,2.31,'ivory'),(2.31,2.49,'blue')]
    if d['old']:return [(1.827,2.005,'navy'),(2.005,2.303,'ivory'),(2.303,2.479,'navy')]
    if d['weld']:return [(1.523,1.661,'azure'),(1.661,1.804,'ivory'),(3.04,3.148,'ivory'),(3.148,3.25,'azure')]
    return [(1.477,1.621,'blue'),(1.621,1.836,'ivory'),(1.836,1.916,'blue'),(3.159,3.207,'blue')]

def lining(d):
    return 'ivory' if d['old'] else ('white' if d['weld'] else 'render')

def wall(m,d,s,a,b,z0,z1,center=False,y=None,slope=0.,basez=0.,door=False):
    if b-a<.0003 or z1-z0<.0003:return
    if y is None:y=d['half']
    def pos(z):return (y+slope*(z-basez))*s
    base='navy' if d['paint'] else ('alloy' if door and d['green'] else 'metal')
    strips=[] if door and not d["paint"] else bands(d,center)
    cuts=sorted({z0,z1,*[z for lo,hi,c in strips for z in (lo,hi) if z0<z<z1]})
    for lo,hi in zip(cuts,cuts[1:]):
        mid=(lo+hi)*.5
        mat=next((ma for l,h,ma in strips if l<=mid<h),base)
        skin(m,'y',s,((a+b)/2,pos(mid),mid),b-a,hi-lo,mat,skew=s*slope)
    if not m.lod:
        mid=(z0+z1)*.5
        skin(m,'y',-s,((a+b)/2,pos(mid)-s*(.032 if door else .056),mid),b-a,z1-z0,
             'metal' if door else lining(d),skew=s*slope,ao=.84)

def fenestration(m,d,s,a,b,z0,z1,xs,lo,hi,r=.075,divider=0,center=False,slope=0.,basez=0.):
    """Full sheet cut to the glazing line, with individual returns at each reveal."""
    half=d['half'];last=a
    def strip(l,u,z,w):
        wall(m,d,s,l,u,z,w,center,slope=slope,basez=basez)
    strip(a,b,z0,lo);strip(a,b,hi,z1)
    for x,width in sorted(xs):
        left=x-width*.5;right=x+width*.5
        assert left>=last-.00001 and right<=b+.00001,(d['role'],a,b,x,width,last)
        strip(last,left,lo,hi)
        z=(lo+hi)*.5
        m.part='apertures'
        pane(m,'y',s,(x,s*(half+slope*(z-basez)),z),width,hi-lo,r,divider=divider,
             trim='ink' if d['weld'] else 'alloy',skew=s*slope)
        m.part='side sheets'
        last=right
    strip(last,b,lo,hi)

def doorwell(m,d,s,x,top,center=False):
    y=d['half'];z=d['floor'];w=d['leaf']*(1 if d['green'] else 2)
    bot=z-.169
    m.part='door portals'
    wall(m,d,s,x-w/2,x+w/2,bot,z)
    wall(m,d,s,x-w/2,x+w/2,z+1.92,top)
    if m.lod<2:
        for e in [-1,1]:
            m.box(x+e*(w/2+.012),s*(y-.028),z+.964,.03,.094,1.966,'rubber')
            if not m.lod:
                m.box(x+e*(w/2+.026),s*(y+.016),z+.964,.021,.023,1.966,'trim')
                m.rod((x+e*(w/2+.074),s*(y-.142),z+.13),(x+e*(w/2+.074),s*(y-.142),z+1.81),.013,'metal',6)
        m.box(x,s*(y-.069),z+.006,w+.063,.167,.021,'trim')
        m.box(x,s*(y-.146),z+.019,w,.05,.008,'yellow')
        m.box(x,s*(y-.02),z+1.922,w+.041,.126,.044,'rubber')
    if not m.lod:
        m.box(x,s*(y+.005),z+1.97,w+.09,.052,.02,'alloy')
        m.panel('y',(x+.237,s*(y+.014),z+2.04),.081,.039,.011,.026,'red',steps=2)
        if d['weld']:
            m.panel('y',(x,s*(y-.142),z+1.991),w+.04,.203,.033,.098,'ink',steps=2)
            for i in [-1,1]:
                skin(m,'y',-s,(x+i*w*.24,s*(y-.193),z+1.99),.44*w,.154,'lcd')
def leaf(m,d):
    # One leaf per door family. Its local origin lies at the centreline of the sliding pocket.
    s=1;y=0;z=d['floor'];w=d['leaf'];wh=.85 if d['old'] else 1.01
    width=w-(.35 if d['green'] else .212) if not d['paint'] else w-.187
    lo=z+(.657 if d['dd'] else .926 if d['old'] else .767)
    if d['dd']:wh=1.055
    for a,b,bot,top in [(-w*.5,w*.5,z,lo),(-w*.5,w*.5,lo+wh,z+1.92),
                        (-w*.5,-width*.5,lo,lo+wh),(width*.5,w*.5,lo,lo+wh)]:
        wall(m,d,s,a,b,bot,top,True,y,door=True)
    pane(m,'y',s,(0,y,lo+wh*.5),width,wh,.064 if d['old'] else .101,deep=.032)
    for e in [-1,1]:
        m.box((w*.5-.006)*e,y-.017,z+.962,.012,.039,1.92,'rubber')
    if not m.lod:
        m.box(0,y-.014,z+.037,w,.047,.051,'alloy')
        skin(m,'y',-1,(0,-.035,z+.637),w-.046,.076,'amber' if d['weld'] else 'trim')
        if d['green']:m.panel('y',(-w*.4,.003,z+.83),.04,.15,.013,.013,'frame')

def concertina(m,d,s,x):
    m.part='gangway'
    y=d['half'];f=d['floor'];top=3.322 if d['dd'] else d['roof']-.307
    for e in [-1,1]:
        m.box(x-s*.047,e*(y+.48)/2,(f+top-.17)/2,.094,y-.48,top-f+.17,'navy' if d['paint'] else 'alloy')
    m.box(x-s*.049,0,(f+top+1.84)*.5,.09,.961,max(.01,top-f-1.84),'alloy')
    if m.lod<2:
        m.box(x-s*.065,0,f+.928,.04,.97,1.877,'frame')
        for e in [-1,1]:
            skin(m,'x',e,(x-s*.065+e*.021,0,f+1.21),.645,.804,'darkglass',.055)
        for j in range(5 if m.lod==0 else 1):
            a=x+s*(.024+j*.046);w=.04 if not m.lod else .215
            for side in [-1,1]:
                m.box(a,side*(.489+(j%2)*.026),f+.95,w,.085,2.,'rubber')
            m.box(a,0,f+1.92,w,1.06,.11,'rubber')
        m.box(x+s*.114,0,f-.027,.24,1.12,.055,'frame')
    if not m.lod:
        for side in [-1,1]:
            m.rod((x+s*.02,side*1.294,1.117),(x+s*.02,side*1.294,top-.061),.024,'alloy',7)
            for j in range(5):
                m.box(x+s*.035,side*1.123,1.49+j*.339,.086,.277,.027,'rail')
            m.box(x+s*.033,side*.783,1.162,.114,.356,.19,'frame')
            m.rod((x,side*.751,1.152),(x+s*.129,side*.751,1.152),.064,'ink',8)
    coupler(m, d['pitch']*.5*s,s)

def sides(m,d):
    old=d['old'];dd=d['dd'];green=d['green'];f=d['floor'];h=d['half']
    a=d['ax'];b=d['tip'];doors=d['doors'];r=d['leaf']*(.5 if green else 1)
    top=d['roof']-.307 if not dd else 3.321
    for s in [-1,1]:
        m.part='side sheets'
        for j,x in enumerate(doors):doorwell(m,d,s,x,top)
        intervals=list(zip([a]+[x+r for x in doors],[x-r for x in doors]+[b]))
        for j,(l,u) in enumerate(intervals):
            span=u-l;mid=(l+u)*.5
            if dd and j==1:
                # Five modules span the two-storey saloon, with a short end bay.
                lo=-4.67;hi=4.67
                if old:lo,hi=-4.49,4.49
                pitch=(hi-lo)/4.5
                def bays(flip):
                    widths=[.5,1.,1.,1.,1.]
                    if flip:widths.reverse()
                    return [(lo+(sum(widths[:i])+k/2)*pitch,pitch*k-(.127 if old else .122)) for i,k in enumerate(widths)]
                for edge in [-1,1]:
                    p,q=(l,lo) if edge<0 else (hi,u)
                    wall(m,d,s,p,q,f-.17,2.56,True)
                    m.prism('y',s*(h-.086),s*h,[(edge*hi,.21),(edge*5.14,.26),(edge*5.57,f-.17),
                          (edge*hi,f-.17)],'alloy')
                fenestration(m,d,s,lo,hi,.212,2.56,bays(False),.739,1.701,.087,center=True)
                fenestration(m,d,s,l,u,2.56,3.723,bays(not old),2.611,3.559,.131,center=True,slope=-.159,basez=2.56)
                if not m.lod:
                    for e in [-1,1]:
                        m.panel('y',(e*5.418,s*(h-.041),2.899),.247,.247,.047,.019,'green',skew=-s*.159)
                        # Original class indicator, no operator's logo.
                        for j in [0,1,2,3]:
                            yc=(h-.03)*s
                            angle=j*pi/2
                            u=.042*sin(angle);v=.042*cos(angle)
                            skin(m,'y',s,(e*5.418+u,yc-s*.159*v,2.899+v),.073,.073,'sage',.029,skew=-s*.159)
                        skin(m,'y',s,(e*5.418,s*(h-.029),2.899),.027,.027,'white',.008,skew=-s*.159)
                    m.box(0,s*(h+.004),.577,9.33,.018,.024,'trim')
                continue
            if dd and old:
                # Saro 124 end bays: two paired windows plus a shorter outer service light.
                e=-1 if j==0 else 1
                q=u if e<0 else l
                edge=q+e*2.041
                x1=[(q+e*.565,.846),(q+e*1.49,.846)]
                x2=[(edge+e*.492,.605)]
                fenestration(m,d,s,min(q,edge),max(q,edge),f-.17,top,x1,1.795,2.781,.119)
                out=l if e<0 else u
                fenestration(m,d,s,min(out,edge),max(out,edge),f-.17,top,x2,1.895,2.679,.09)
                if not m.lod:
                    for i in range(4):m.box(mid,s*(h+.006),1.183+.136*i,span-.021,.023,.026,'trim')
                    m.box(mid,s*(h+.006),2.807,span-.021,.023,.026,'trim')
                    m.box(mid,s*(h+.006),2.821,span-.021,.017,.011,'frame')
                continue
            if dd:
                e=-1 if j==0 else 1
                serviceEnd=(e==1 and d['role']=='Green4') or (e==-1 and d['role']=='Green5')
                xs=[]
                if serviceEnd and d['role']=='Green5':
                    if s>0:xs=[(mid+.853,.36)]
                else:
                    for k in range(3):
                        if k==2 and serviceEnd and s<0:continue
                        w=.586 if serviceEnd and k==2 else .792
                        xs.append(((u if e<0 else l)+e*(.615+.948*k),w))
                fenestration(m,d,s,l,u,f-.17,top,xs,1.954,2.915,.088)
                if old and not m.lod:
                    for i in range(4):
                        m.box(mid,s*(h+.006),1.183+.136*i,span-.021,.023,.026,'trim')
                if not m.lod and serviceEnd:
                    skin(m,'y',s,(mid,s*(h+.004),1.34),.418,.067,'grille')
                continue
            if d['cab'] and j==len(doors):
                # Narrow driver's door and separate corner light.
                center=b-1.297
                xs=[(center,.41),(b-.465,.728 if not old else .64)]
                if center-.298-l>.44:xs.insert(0,((l+center-.347)*.5,min(.815,center-.446-l)))
                fenestration(m,d,s,l,u,f-.17,top,xs,2.131,3.035,.133 if not old else .068,0 if not old else 2)
                if m.lod!=2:
                    ring(m,'y',s,(center,s*(h+.012),f+.955),.629,1.906,.047,.023,0,'frame')
                    for e in [-1,1]:
                        m.rod((center+e*.357,s*(h+.04),1.336),(center+e*.357,s*(h+.04),2.033),.013,'trim',6)
                    m.box(center,s*(h-.117),f-.223,.541,.164,.032,'frame')
                    m.box(center-.214,s*(h+.019),2.021,.122,.033,.025,'alloy')
                continue
            if green:
                xs=[(l+span*(k+.5)/8,span/8-.181) for k in range(8)] if j==1 else ([(mid,.522)] if j==0 and s==1 else [])
            elif old:
                n=3 if j and j<len(doors) else 1
                xs=[(l+(k+.5)*span/n,min(1.583,span/n-.147)) for k in range(n)]
            elif j==0 or j==len(doors):
                xs=[(mid,min(1.23,span-.26))]
            else:
                xs=[(mid,min(3.06,span-.287))]
            fenestration(m,d,s,l,u,f-.17,top,xs,1.962 if old else 1.989,2.906 if old else 2.977,
                          .051 if old else .093,3 if old else (1 if span>2.4 else 0))
            if not m.lod and j==1:
                skin(m,'y',s,(mid,s*(h+.008),3.128),.867,.181,'ink',.015)
                skin(m,'y',s,(mid,s*(h+.010),3.123),.696,.093,'lcd',.009)
            if not m.lod and old:
                m.box(mid,s*(h+.008),1.91,span-.022,.021,.029,'trim')
    if not d['cab']:concertina(m,d,1,d['bx'])
    concertina(m,d,-1,a)


def roof_arc(m,a,b,h,z,top,mat,lining,steps=8):
    """Segmented rolled roof, from eave through the curved shoulder to the crown."""
    n=steps*3 if not m.lod else (12 if m.lod==1 else 6)
    shape=[(h*sin(pi*(i/n-.5)),z+(top-z)*cos(pi*(i/n-.5))) for i in range(n+1)]
    shape.extend([(h,-.022+z),(-h,-.022+z)])
    m.face([(a,y,t) for y,t in shape],mat)
    m.face([(b,y,t) for y,t in reversed(shape)],mat)
    for i in range(n):
        y0,z0=shape[i];y1,z1=shape[i+1]
        m.face([(a,y0,z0),(b,y0,z0),(b,y1,z1),(a,y1,z1)],mat,smooth=True)
    m.box((a+b)*.5,0,z-.011,b-a,h*2,.022,mat)
    if not m.lod:
        skin(m,'z',-1,((a+b)*.5,0,z-.025),b-a,2*h-.04,lining,ao=.82)
def cooler(m,x,z,length,width,ht,modern):
    m.part='hvac'
    if m.lod==2:
        m.box(x,0,z+.083,length,width,ht,'alloy')
        return
    m.panel('z',(x,0,z-.011),length+.061,width+.051,.063,.149,'frame',steps=2)
    m.panel('z',(x,0,z+ht*.52),length,width,.085,ht,'alloy',.041,steps=3)
    for e in [-1,1]:
        skin(m,'y',e,(x,(width*.5+.002)*e,z+ht*.52),length*.81,ht*.51,'grille')
        if not m.lod:
            for j in range(5):
                m.box(x+length*(j-2)*.139,(width*.5+.005)*e,z+ht*.52,.019,.014,ht*.72,'trim')
    for j in range(2 if length>1.85 else 1):
        a=x+(.233*length*(j*2-1) if length>1.85 else 0)
        dia=min(width*.684,length*.339,.771)
        skin(m,'z',1,(a,0,z+ht*1.023),dia,dia,'grille',dia/2,n=5)
        if not m.lod:
            ring(m,'z',1,(a,0,z+ht*1.034),dia+.056,dia+.056,dia/2+.025,.035,.013,'trim')
            m.rod((a,0,z+ht),(a,0,z+ht+.03),.082,'frame')
            for i in range(5):
                t=pi*2*i/5
                m.rod((a,0,z+ht+.019),(a+.495*dia*cos(t),.495*dia*sin(t),z+ht+.019),.008,'frame',4)
def roof(m,d):
    m.part='roof'
    old=d['old'];h=d['half'];f=d['floor'];a=d['ax'];b=d['tip'];z=d['roof'];x=(a+b)/2
    if d['dd']:
        end=d['doors'][-1]-d['leaf']*.5
        h1=h-(3.723-2.56)*.159
        roof_arc(m,-end,end,h1,3.723,z,'metal',lining(d),12)
        for e in [-1,1]:
            lo,hi=sorted([e*end,e*d['bx']])
            roof_arc(m,lo,hi,h,3.321,3.597,'alloy',lining(d))
            cooler(m,(lo+hi)/2,3.58,2.52,1.72,.364,d['weld'])
            prof=[(-h,3.296),(h,3.296),(h1,3.723),(.76,3.945),(0,z),(-.76,3.945),(-h1,3.723)]
            m.prism('x',e*end,e*(end+.097),prof,'alloy')
            for side in [-1,1]:
                m.prism('x',e*end,e*(end+.012),[(side*h,2.56),(side*h,3.324),(side*h1,3.723)],'metal')
        return
    roof_arc(m,a,b,h,z-.307,z,'roof' if old else 'alloy',lining(d),12)
    if old and d['green']:
        for i in range(6):cooler(m,(i-2.5)*2.78,z-.029,1.295,1.33,.347,False)
    else:
        cooler(m,x-.34,z-.035,4.95 if d['weld'] else 4.57,1.86 if old else 1.823,.366,d['weld'])
        if old and m.lod!=2:
            for i in [-8.33,-6.76,-5.22,-3.64,2.98,4.586,6.168]:
                m.rod((i,0,z-.01),(i,0,z+.133),.166,'roof',10)
                m.rod((i,0,z+.122),(i,0,z+.174),.241,'alloy',10)
    if d['cab']:
        for side in ([-1,1] if d['weld'] else [0]):
            m.panel('z',(b-1.135,side*.585,z+.076),.27,.22,.029,.152,'frame',steps=1)
            m.rod((b-1.151,side*.585,z+.111),(b-1.151,side*.585,z+.397),.041,'alloy',6)
            m.panel('z',(b-1.151,side*.585,z+.397),.176,.103,.024,.06,'frame',steps=1)
    if m.lod<2:
        for s in [-1,1]:
            m.box(x,s*(h+.007),z-.313,b-a,.024,.038,'navy' if old else 'alloy')
            if not m.lod:
                m.box(x,s*1.02,z-.094,b-a,.08,.021,'grille')
                for i in range(11):
                    m.rod((-8.6+i*1.69,s*.46,z-.019),(-8.6+i*1.69,s*1.26,z-.16),.014,'frame',5)

def panto(m,d):
    m.part='current collector'
    base=d['roof']+.106
    m.box(0,0,base-.067,1.96,1.262,.127,'roof')
    for s in [-1,1]:
        m.box(0,s*.477,base+.148,1.83,.088,.089,'frame')
        for e in [-1,1]:
            m.rod((e*.72,s*.477,base),(e*.72,s*.477,base+.168),.059,'ivory',6)
            if not m.lod:
                for k in range(4):m.rod((e*.72,s*.477,base+k*.036),(e*.72,s*.477,base+k*.036+.015),.096,'white',7)
        if d['weld']:
            m.tube([(-.828,s*.232,base+.18),(.509,s*.184,4.396),(-.40,s*.278,4.985)],.041,'frame',6)
            m.tube([(-.598,s*.256,base+.147),(.626,s*.215,4.369),(-.224,s*.289,4.977)],.02,'alloy',5)
        else:
            for e in [-1,1]:
                m.tube([(e*.157,s*.395,base+.14),(e*1.082,s*.361,4.388),(e*.122,s*.285,4.975)],.031,'frame',6)
    for e in [-1,1]:
        x=(-.3 if d['weld'] else 0)+e*.115
        m.tube([(x,-1.018,4.819),(x,-.834,4.979),(x,.834,4.979),(x,1.018,4.819)],.028,'frame',6)
        m.box(x,0,5.012,.082,1.445,.018,'bronze')
    m.box(-.30 if d['weld'] else 0,0,4.928,.447,.662,.069,'frame')

def floor_and_equipment(m,d):
    m.part='frame'
    a,b=d['ax'],d['bx'];h=d['half'];f=d['floor']
    def slab(l,r,z,mat='fabric',thick=.149):
        m.box((l+r)/2,0,z-thick*.5-.003,r-l,2*h-.106,thick,'frame',.76)
        if not m.lod:skin(m,'z',1,((l+r)*.5,0,z),r-l,2*h-.106,mat)
    for e in [-1,1]:
        bogie(m,e*d['bogies']*.5,d['axle'],d['tyre'],not d['old'])
    m.part='floor'
    if d['dd']:
        slab(-4.794,4.794,.332,'carpet',.12)
        for e in [-1,1]:
            m.prism('x',e*4.69,e*4.82,[(-1.343,.23),(1.343,.23),(1.344,1.074),(-1.344,1.074)],'undercar',.579)
            m.prism('y',-1.344,1.344,[(e*4.694,.204),(e*4.896,.251),(e*5.562,1.086),(e*4.694,1.079)],'undercar',.467)
        slab(-5.285,5.285,2.179,'carpet',.138)
        slab(a,-5.503,f);slab(5.503,b,f)
        if not m.lod:
            for s in (-1,1):
                m.box(0,s*(h-.092),.451,9.66,.088,.247,'frame')
                m.box(0,s*(h-.088),2.245,9.71,.073,.125,'frame')
                for z in (2.003,3.636):m.box(0,s*.714,z,9.03,.073,.032,'lamp')
        return
    slab(a,b-.09 if d['cab'] else b,f,'carpet' if d['green'] else 'fabric')
    m.part='underfloor'
    for s in [-1,1]:
        b2=b-(.341 if d["cab"] else .003)
        m.box((a+b2)/2,s*(h-.196),f-.192,b2-a,.182,.095,'undercar')
    if m.lod==2:
        m.box(.012,0,.721,9.44,1.968,.564,'undercar')
        return
    for s in [-1,1]:
        for i,(x,l,ht) in enumerate([(-4.536,1.49,.461),(-2.734,1.747,.639),(-.937,1.492,.528),(.725,1.441,.457),(2.26,1.239,.594),(4.165,2.185,.617)]):
            if i==3 and not d['cab']:
                for j in range(2):
                    y=s*(.648+.359*j)
                    m.rod((x-.669,y,.812),(x+.669,y,.812),.171,'frame',10)
                continue
            y=s*(.831 if i%2 else .761);z=f-.183-ht*.5
            m.box(x,y,z,l,.633,ht,'undercar',.88)
            if not m.lod:
                for k in [-1,1]:
                    skin(m,'y',s,(x+k*l*.237,y+s*.321,z),l*.451,ht-.074,
                         'grille' if (i+s)%3==0 else 'frame',.045,ao=.77,n=2)
                    m.box(x+k*.104,y+s*.339,z+.072,.075,.024,.053,'alloy',.72)
                    m.box(x+k*(l*.493-.016),y+s*.32,z,.038,.051,ht+.017,'frame')
        if not m.lod:
            m.tube([(-5.31,s*1.257,.985),(-3.91,s*1.245,.893),(-.48,s*1.25,.928),
                    (1.821,s*1.23,.827),(3.189,s*1.209,.836),(5.216,s*1.158,.898)],.024,'rubber',6)
            for x in [-8.988,-5.35,5.25,8.88]:
                m.box(x,s*.65,.866,.44,.43,.314,'frame',.67)


def green_row(m,d,x,z,forward=1):
    m.part='recliners'
    trim='wine' if d['old'] else ('cloth' if d['weld'] else 'seat')
    for s in [-1,1]:
        y0=s*.805
        m.box(x,y0,z+.207,.335,.804,.325,'frame')
        for k in [-1,1]:
            y=y0+k*.243
            m.panel('z',(x,y,z+.403),.494,.459,.061,.125,trim,.018,steps=2)
            m.panel('x',(x-forward*.213,y,z+.802),.456,.895,.083,.118,trim,.024,skew=-forward*.157,steps=2)
            m.panel('x',(x-forward*.215,y,z+1.112),.339,.199,.05,.037,
                    'ivory' if d['old'] else 'white',.009,skew=-forward*.157,steps=2)
            m.box(x-forward*.306,y,z+.789,.042,.344,.234,'frame')
            if d['weld']:
                m.box(x-forward*.332,y,z+.689,.014,.054,.041,'lamp')
        for k in [-1,0,1]:
            m.panel('z',(x-.01,y0+k*.48,z+.585),.451,.052,.022,.051,'varnish' if d['old'] else 'ink',steps=1)

def interior(m,d):
    if m.lod:return
    f=d['floor'];h=d['half'];a=d['ax'];b=7.192 if d['cab'] else d['bx']
    if d['dd']:
        for i in range(9):
            for z in (.332,2.179):green_row(m,d,(i-4)*.977,z)
        for e in [-1,1]:
            for i in range(2 if (d['role']=='Green4')==(e==1) else 3):
                green_row(m,d,e*(7.281+i*.929),f)
            m.part='stairwell and handrails'
            for k,z in [(-1,.332),(1,2.179)]:
                for j in range(6):
                    level=f+(z-f)*(j+1)/6
                    x=e*(5.53-j*.185)
                    m.box(x,k*.579,level-.063,.192,.921,.125,'carpet')
                    m.box(x-e*.088,k*.579,level+.006,.016,.921,.014,'trim')
                m.tube([(e*5.536,k*.11,f+.881),(e*4.477,k*.11,z+.828)],.027,'trim')
                for x,level in [(e*5.533,f),(e*4.492,z)]:
                    m.rod((x,k*.11,level),(x,k*.11,level+.834),.022,'metal',6)
                # A short landing beside the longitudinal end bulkhead.
                m.box(e*5.714,k*.575,f-.043,.327,1.043,.071,'frame')
                m.box(e*5.694,k*1.107,f+.486,.246,.212,.953,lining(d))
                m.box(e*4.46,k*1.147,z+.36,.18,.285,.722,lining(d))
            m.box(e*5.10,0,1.463,1.1,.066,1.89,'render')
            m.panel('x',(e*5.55,0,3.124),1.451,.26,.052,.06,'ink')
            skin(m,'x',-e,(e*5.517,0,3.124),.928,.181,'lcd' if d['weld'] else 'display')
        return
    if d['green']:
        for i in range(15):green_row(m,d,(i-7)*.996,f)
    else:
        for s in [-1,1]:
            m.part='luggage racks'
            cen=(a+b)*.5
            m.box(cen,s*1.197,f+1.74,b-a-.204,.372,.044,'lattice')
            m.rod((a+.114,s*.793,f+1.737),(b-.101,s*.793,f+1.737),.021,'trim',6)
            for i in range(3):
                m.box(cen,s*(.389+i*.151),d['roof']-.369,b-a-.37,.083,.043,'lamp' if i==1 else 'render')
            for j,(l,u) in enumerate(zip([a]+[x+d['leaf'] for x in d['doors']],[x-d['leaf'] for x in d['doors']]+[b])):
                mid=(l+u)/2;span=u-l-.232
                if span<.501:continue
                if d['old'] and j in (1,2):
                    m.part='box seats'
                    for k in [-1,1]:
                        for direction in [-1,1]:
                            xx=mid+k*span*.231+direction*.556
                            m.box(xx,s*.864,f+.243,.412,.927,.33,'frame')
                            m.panel('z',(xx,s*.864,f+.431),.491,.941,.065,.141,'cloth',.019,steps=2)
                            m.panel('x',(xx+direction*.212,s*.864,f+.762),.956,.789,.084,.117,'cloth',.017,skew=direction*.12,steps=2)
                            m.rod((xx+direction*.221,s*.37,f+.379),(xx+direction*.264,s*.37,f+1.142),.021,'trim',6)
                    continue
                m.part='long seats'
                material='wine' if not d['weld'] else 'cloth'
                n=max(1,int(span/.435+.3))
                m.box(mid,s*(h-.329),f+.217,span,.463,.344,'frame')
                for j2 in range(n):
                    x=mid-span*.5+span*(j2+.5)/n
                    m.panel('z',(x,s*(h-.345),f+.418),span/n-.006,.483,.045,.121,material,.016,steps=1)
                    m.panel('y',(x,s*(h-.139),f+.746),span/n-.008,.659,.038,.111,material,.022,skew=s*.132,steps=1)
                    if d['weld']:
                        skin(m,'y',-s,(x,s*(h-.223),f+.617),span/n-.049,.034,'skystripe',skew=s*.132)
                    if j2%2==0:
                        m.rod((x,s*.793,f+1.513),(x,s*.793,f+1.728),.013,'fabric',5)
                        m.tube([(x,s*.793,f+1.536),(x-.066,s*.793,f+1.417),
                               (x+.066,s*.793,f+1.417),(x,s*.793,f+1.536)],.012,'white' if not d['weld'] else 'yellow',5)
                for e in [-1,1]:
                    x=mid+e*span*.5
                    m.panel('x',(x,s*1.136,f+.742),.562,.834,.094,.029,lining(d),steps=2)
                    m.tube([(x,s*.87,f+.37),(x,s*.84,f+1.541),(x,s*1.169,f+1.811)],.018,'trim',6)
    if d['cab']:
        m.part='cab bulkhead'
        for e in [-1,1]:
            m.box(7.206,e*.90,f+.97,.072,.969,1.955,lining(d))
            skin(m,'x',-1,(7.168,e*.867,f+1.426),.712,.747,'cabglass',.056)
        m.box(7.21,0,f+1.,.064,.831,2.,'alloy')
        skin(m,'x',-1,(7.174,0,f+1.42),.553,.777,'darkglass',.06)


def nose(m,d):
    old=d['old'];flat=d['weld'];h=d['half'];end=d['bx']
    a=d['tip'];f=d['floor'];z=d['roof'];width=1.243 if old else 1.337 if flat else 1.264
    # Screen rake and corner roll differ between each generation.
    rake=-.045 if old else (-.029 if flat else -.174)
    x=end-.057
    def xx(zz):return x+rake*max(0.,zz-1.96)
    y=width
    lo,hi=(2.236,3.012) if old else ((2.068,3.172) if flat else (2.278,3.12))
    bandTop=3.238 if old else 3.296
    m.part='pressed cab mask'
    def rect(yc,zz,w,ht,mat,off=.001,r=.0,slant=None):
        slope=rake if slant is None and zz>1.96 else (slant or 0.)
        skin(m,'x',1,(xx(zz)+off,yc,zz),w,ht,mat,r,slope)
    for s in [-1,1]:
        for low,high,col in ([(f-.17,1.806,'navy'),(1.806,1.96,'cream'),(1.96,bandTop,'cream')] if old else
            [(f-.17,1.96,'azure'),(1.96,bandTop,'azure')] if flat else
            [(f-.17,1.477,'white'),(1.477,1.621,'blue'),(1.621,1.836,'ivory'),(1.836,1.916,'blue'),
             (1.916,1.96,'white'),(1.96,bandTop,'white')]):
            def edge(t,zz):
                return (a+(xx(zz)-a)*sin(t*pi*.5),s*(y+(h-y)*cos(t*pi*.5)),zz)
            count=[22,9,4][m.lod]
            for i in range(count):
                p=i/count;q=(i+1)/count
                pts=[edge(p,low),edge(q,low),edge(q,high),edge(p,high)]
                m.face(pts[::-1] if s>0 else pts,col,smooth=True)
                if not m.lod:
                    m.face([(u-.014,v-s*.042,t) for u,v,t in (pts if s>0 else pts[::-1])],
                            'console' if old else 'ink',ao=.67)
    # The crown joins the arch behind to a shallower, rounded end profile.
    n=[56,24,10][m.lod]
    for j in range(n):
        def c(j,k):
            u=pi*(j/n-.5)
            return ((a,h*sin(u),z-.307+.307*cos(u)) if k==0 else
                    (xx(bandTop),y*sin(u),bandTop+(z-bandTop)*cos(u)**(.57 if flat else .85 if old else .98)))
        m.face([c(j,0),c(j,1),c(j+1,1),c(j+1,0)],'navy' if old else ('azure' if flat else 'white'),smooth=True)
    for s in [-1,1]:
        p=(a,s*h,z-.307);q=(xx(bandTop),s*y,bandTop)
        r=(a,s*h,bandTop)
        m.face([p,q,r] if s>0 else [p,r,q],'navy' if old else ('azure' if flat else 'white'))
    arch=[c(j,1) for j in range(n+1)]
    m.face(arch[::-1],'navy' if old else ('azure' if flat else 'white'))
    if not m.lod:
        m.box(a-.073,0,3.275,.151,y*2-.106,.087,'console' if old else 'ink')
    # Flat ends leave a real hole for the lower and upper cab glass.
    bottom=f-.172
    if old:
        rect(0,(bottom+1.96)/2,2*y,1.96-bottom,'cream')
        rect(0,(1.96+lo)/2,2*y,lo-1.96,'cream')
        for e in [-1,1]:
            pts=[(e*.411,bottom),(e*y,bottom),(e*y,1.806),(e*1.037,1.806),
                 (e*.962,1.789),(e*.896,1.727),(e*.484,1.14)]
            plane(m,'x',1,(x+.004,0,0),pts if e>0 else pts[::-1],'navy')
            m.panel('x',(x+.009,e*.895,2.161),.716,.029,.014,.049,'cream',.009)
            m.panel('x',(x+.006,e*.945,1.543),.168,.169,.079,.053,'navy',.012)
            light(m,x+.012,e*.931,1.98,.116,'white',.093)
            light(m,x+.012,e*.935,1.461,.082,'ink',.06)
            light(m,x+.012,e*.578,1.294,.105,'grille')
            if not m.lod:
                for k in range(-3,4):
                    zz=(.081**2-(k*.021)**2)**.5
                    m.box(x+.051,e*.578+.021*k,1.294,.014,.008,2*zz,'trim')
                m.box(x+.017,e*.867,1.235,.026,.562,.024,'navy')
                for i in [-1,1]:
                    m.rod((x+.029,e*.895+i*.315,2.162),(x+.046,e*.895+i*.315,2.162),.009,'frame',6)
            if m.lod==0:
                for j in range(4):
                    m.box(x+.018,e*.991,1.097+j*.037,.013,.476,.016,'ink')
        rect(0,(hi+bandTop)/2,y*2,bandTop-hi,'cream')
    elif flat:
        rect(0,(bottom+lo)/2,2*y,lo-bottom,'azure')
        # Curved lower corners are inset under the surrounding blue frame.
        m.panel('x',(x+.009,0,1.645),2.582,.711,.153,.084,'azure',.022)
        skin(m,'x',1,(x+.052,0,1.668),2.575,.652,'dots',.139,n=10)
        rect(0,2.009,2.593,.16,'ink',.055)
        rect(0,2.071,2.57,.016,'frame',.057)
        rect(0,(hi+bandTop)/2,2*y,bandTop-hi,'ink')
        for s in [-1,1]:
            rect(s*(y-.024),(hi+lo)/2,.048,hi-lo,'azure')
    else:
        rect(0,(bottom+1.96)*.5,y*2,1.96-bottom,'white')
        for s in [-1,1]:
            for l,u,mat in bands(d)[:3]:
                rect(s*(.438+y)*.5,(l+u)*.5,y-.438,u-l,mat,.005)
        rect(0,(lo+1.96)*.5,2*y,lo-1.96,'white')
        # Flush lower frit follows the exact lower corner and windscreen rake.
        rect(0,2.227,2*y-.004,.514,'ink',.024,.202)
        rect(0,2.336,2*y-.003,.192,'ink',.025)
        rect(0,2.424,2*y-.012,.034,'rubber',.019)
        for e in (-1,1):
            rect(e*.813,2.251,.787,.032,'rubber',.032)
            rect(e*.943,2.138,.33,.034,'darkglass',.035,.012)
        rect(0,(hi+bandTop)*.5,2*y,bandTop-hi,'ink')
        # Arch-shaped black surround is flush rather than sitting on the glazing.
        for k in range(-16,16):
            yl=k*y/16;yr=(k+1)*y/16
            def top(q):return 3.277+.253*(1-(q/y)**2)**.734
            def surround(q,t):return (xx(min(t,bandTop))+.018,q,t)
            m.face([surround(yl,3.085),surround(yr,3.085),surround(yr,top(yr)),surround(yl,top(yl))],'ink',smooth=True)
    m.part='windscreen'
    if flat:
        pane(m,'x',1,(xx((lo+hi)/2)+.002,0,(lo+hi)/2),2*y-.096,hi-lo,.046,True,trim='ink',skew=rake)
        for s in [-1,1]:
            m.panel('x',(xx(2.581)+.009,s*(y-.048),2.581),.055,1.273,.022,.026,'ink',skew=rake)
    else:
        passage=.393 if old else .358
        for s in [-1,1]:
            yc=s*(passage+y)/2
            pane(m,'x',1,(xx((lo+hi)/2)+.001,yc,(lo+hi)/2),y-passage,hi-lo,
                 .108 if old else .075,True,trim='rubber',skew=rake)
        base='cream' if old else 'ink'
        # Centre gangway door and folded seal.
        rect(0,(1.96+lo)*.5,passage*2,lo-1.96,base,.032)
        if not old:
            rect(0,2.035,passage*2,.124,'ink',.036)
            rect(0,2.144,.553,.119,'darkglass',.036,.021)
        elif not m.lod:
            rect(0,1.346,.482,.367,'cream',.021,.039)
            ring(m,'x',1,(x+.03,0,1.333),.488,.322,.049,.009,.004,'bronze')
            for v in [1.138,1.517,1.834,2.109]:
                for e in [-1,1]:
                    m.rod((x+.011,e*.351,v),(x+.036,e*.351,v),.01,'alloy',6)
        rect(0,(hi+bandTop)*.5,passage*2,bandTop-hi,base,.012)
        for s in [-1,1]:
            w=.083 if old else .119
            rect(s*(passage-w*.5),(lo+hi)/2,w,hi-lo,base,.013)
            m.panel('x',(x+.014,s*passage,1.547),.041 if old else .019,.866,.009,.039,'cream' if old else 'alloy',steps=3)
            m.panel('x',(xx(2.58)+.021,s*passage,2.58),.051 if old else .036,1.261,.016,.044,'cream' if old else 'ink',skew=rake,steps=4)
        pane(m,'x',1,(xx((lo+hi)*.5)+.017,0,(lo+hi)/2),2*(passage-w),hi-lo,.086,True,trim='ink',skew=rake)
        m.panel('x',(xx(hi+.031)+.019,0,hi+.031),passage*2+.04,.049,.019,.034,'cream' if old else 'ink',skew=rake)
        m.panel('x',(x+.012,0,1.129),passage*2,.033,.013,.063,'alloy',steps=3)
        if not m.lod:
            for zz in ((1.271,1.971) if old else (1.219,)):
                m.box(xx(zz)+.038,.114,zz,.044,.209,.015,'alloy')
            for s in [-1,1]:
                m.box(x+.039,s*.292,1.187,.062,.042,.112,'frame')
    # Recessed indicator, not a painted-on headlight. Live leading and trailing lamps are separate.
    m.part='route box'
    if old:
        m.panel('x',(xx(3.326)+.017,0,3.354),.862,.3,.064,.204,'navy',.016)
        m.panel('x',(xx(3.326)+.12,0,3.354),.72,.223,.029,.024,'alloy')
        skin(m,'x',1,(xx(3.326)+.135,0,3.354),.679,.171,'ivory',.017)
        if m.lod<2:
            mark(m,'curtain',(xx(3.326)+.138,0,3.354),.648,.159)
            m.panel('x',(xx(2.913)-.041,0,2.912),.511,.134,.021,.042,'ink')
            mark(m,'chalk',(xx(2.913)-.017,0,2.912),.397,.11)
    elif flat:
        m.panel('x',(xx(3.346)+.033,0,3.328),2.55,.303,.147,.089,'ink',skew=rake,steps=8)
        m.panel('x',(xx(3.393)+.029,0,3.476),2.247,.155,.077,.084,'ink',skew=rake,steps=6)
        for s in [-1,1]:
            m.panel('x',(xx(3.378)+.087,s*.908,3.378),.2,.177,.045,.033,'darkglass',skew=rake)
            m.panel('x',(xx(3.378)+.087,s*.597,3.378),.131,.242,.027,.033,'frame',skew=rake)
        if m.lod<2:
            mark(m,'rapid',(xx(3.378)+.092,0,3.378),1.001,.201,rake=rake)
            m.panel('x',(xx(3.011)-.054,.941,3.011),.508,.154,.014,.05,'ink')
            mark(m,'run',(xx(3.011)-.021,.941,3.011),.429,.129)
    else:
        for s in [-1,1]:
            rect(s*.786,3.233,.703,.165,'ink',.033,.031)
        if m.lod<2:
            mark(m,'rapid',(xx(3.233)+.051,-.789,3.233),.636,.123,rake=rake)
            mark(m,'ledrun',(xx(3.233)+.051,.789,3.233),.462,.126,rake=rake)
            mark(m,'unit',(xx(2.333)+.019,1.089,2.333),.18,.056,rake=rake)
        rect(0,3.357,.667,.192,'rubber',.068,.063)
        for j in [-1,0,1]:
            rect(j*.191,3.357,.173,.132,'glass',.074,.047)
    if not m.lod:
        m.part='screen wipers'
        for s in [-1,1]:
            if flat:
                ya=.223 if s<0 else .793;za=1.998;yb=ya-.396;zb=2.116
                p,q=yb-.416, yb+.444;bot,top=2.143,2.093
            elif old:
                ya=s*.959;za=lo-.034;yb=s*1.026;zb=lo+.34
                p,q=yb-.026*s,yb+.034*s;bot,top=lo+.022,hi-.026
            else:
                ya=s*.862;za=lo-.182;yb=s*.609;zb=lo+.146
                p,q=s*.709,s*.461;bot,top=lo-.067,hi-.196
            def point(v,t,dx):return (xx(t)+dx,v,t)
            for off in [-.014,.014]:
                m.rod(point(ya+off,za,.064),point(yb+off,zb,.073),.007,'rubber',6)
            m.rod(point(p,bot,.061),point(q,top,.061),.012,'ink',6)
            m.rod(point(ya,za,.007),point(ya,za,.083),.027,'frame',8)
            m.rod(point(yb,zb,.061),point(yb,zb,.079),.021,'rubber',6)
    m.part='pilot'
    if old:
        for s in [-1,1]:
            # Cut-away centre for the coupler, rolled lower edge and return plates.
            poly=[(s*u,z) for u,z in [(.197,.381),(1.014,.412),(1.098,.441),(1.157,.531),
                  (1.24,.965),(1.065,1.016),(1.032,.741),(.506,.699),(.44,.549),(.197,.548)]]
            m.prism('x',x-.385,x-.211,poly,'undercar',.685)
            m.box(x-.403,s*.813,.878,.305,.173,.393,'ink')
            if not m.lod:
                m.box(x-.196,s*.919,.567,.04,.237,.179,'frame',.503)
                for j in range(3):
                    m.rod((x-.157,s*(.503+.154*j),.831),(x-.038,s*(.503+.154*j),.831),.047,'rubber',10)
                cable(m,(x-.1,s*.523,.891),(x+.045,s*.584,.293),(x-.263,s*.367,.626),.034,'ink')
    else:
        sections.skirt(m,x,flat)
    coupler(m,d['pitch']/2,1,True)

def lamps(m,d,head):
    x=d['bx']-.057
    if d['old']:
        for s in [-1,1]:
            skin(m,'x',1,(x+.072 if head else x+.055,s*(.931 if head else .935),1.98 if head else 1.461),
                 .184 if head else .129,.184 if head else .129,'led' if head else 'red',.111,n=6)
    elif d['weld']:
        for s in [-1,1]:
            if head:
                for i in range(3):
                    for j in range(3):
                        skin(m,'x',1,(x+.083,s*.908+(i-1)*.046,3.378+(j-1)*.039),.036,.029,'led',.011,skew=-.029)
            else:skin(m,'x',1,(x+.086,s*.597,3.378),.108,.207,'red',.016,skew=-.029)
    elif head:
        for j in [-1,0,1]:skin(m,'x',1,(x-.174*1.397+.082,j*.191,3.357),.156,.115,'led',.047,-.174)
    else:
        for s in [-1,1]:skin(m,'x',1,(x+.011,s*.943,2.138),.239,.053,'red',.024,-.174)

def generate(series):
    setup()
    for i,role in enumerate(['Front','Coach','Green4','Green5']):
        d=config(series,role)
        for lod in range(3):
            m=Mesh('R'+series+'_'+role,lod)
            floor_and_equipment(m,d)
            roof(m,d)
            sides(m,d)
            interior(m,d)
            if d['cab']:nose(m,d)
            sections.shape(m,d)
            obj=m.build()
            obj.location.y=-i*470
            obj['series']=series
            obj['vehicle']=d.get('id',role)
            obj['pitch_m']=d['pitch']
            obj['doors_m']=d['doors']
            obj['reference']=d['reference']
            obj['livery']=d.get('livery','横須賀色')
    d=config(series,'Front')
    for role in ['Head','Tail','Pan','Door','Door4','Door5']:
        if role=='Door5' and series!='113':continue
        for lod in range(1 if role in ('Head','Tail') else 3):
            m=Mesh('R'+series+'_'+role,lod)
            if role in ('Head','Tail'):lamps(m,d,role=='Head')
            elif role=='Pan':panto(m,d)
            else:
                variant=d if role=='Door' else config(series,'Green'+role[-1])
                leaf(m,variant)
                sections.shape(m,variant,True)
            if role in ('Head','Tail'):sections.shape(m,d)
            obj=m.build()
            if role=='Pan':obj.location=(-620,-470,0)
            elif role=='Tail':obj.hide_viewport=True;obj.hide_render=True
            elif role.startswith('Door'):obj.location=(-670+(int(role[-1]) if role[-1].isdigit() else 0)*110,430,0)
    save(series)

