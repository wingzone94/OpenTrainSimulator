"""Parametric Yokosuka stock. The decks, windows, levels and sliding leaves are physical apertures."""
import json
from pathlib import Path
from mesh import Mesh, setup, save, pi, sin, cos
import sign_layout
import sections
import side_bays
from faces import nose,lamps,side_colours
from fittings import skin,plane,ring,pane,light,bogie,coupler,cable
STOCK=json.loads(Path(__file__).with_name('stock.json').read_text())

# Green cars of the E231-1000 and E233-3000. Window pitch 1.94 m, doors, sills
# and bands were measured from a square side view of SaRo E232-3023 and from an
# oblique view of SaRo E230 solved with the equal window pitch; both agree
# within 3 cm. The skirt depth and everything inside are estimates.
TOKAIDO={
    'E231':{'doors':[-5.86,5.86],'floor':1.165,'waist':(1.467,1.650,1.783),'crown':(3.09,3.26),'banded':False},
    'E233':{'doors':[-5.86,5.86],'floor':1.13,'waist':(1.437,1.688,1.826),'crown':(3.10,3.24),'banded':True},
}
PAINT={'E231':{'bandG':'1a9d59','bandO':'f58b1c','clover':'2fb84a'},
       'E233':{'bandG':'1f9a5c','bandO':'ee7f2a','skirt':'3c4045','clover':'2fa348'}}

def config(series,role,livery=None):
    d=STOCK[series].copy()
    d['shonan']=livery
    cab=role=='Front'
    green=role.startswith('Green')
    if green:d.update(d[role[0].lower()+role[1:]])
    d['tokai']=livery in TOKAIDO
    if d['tokai']:d.update(TOKAIDO[livery])
    elif not green:d['doors']=d['cabDoors' if cab else 'ordinaryDoors']
    d.update(series=series,role=role,cab=cab,green=green,dd=d.get('levels')==2)
    d['half']=d['width']/2
    d['old']=series=='113'
    d['paint']=d['old'] and not d['dd']
    if livery=='steel':d['paint']=False
    d['weld']=series=='E235'
    d['ax']=-d['body']*.5
    d['bx']=d['ax']+(d['cabLength'] if cab else d['body'])
    d['tip']=d['bx']-(side_bays.OFFSETS[series][0] if cab else 0)
    return d

def bands(d,center=False):
    if not d['green']:return side_colours(d['series'])
    if d['tokai']:
        if center:return ([(0.,.887,'skirt')] if d['banded'] else [])+[(2.012,2.449,'bandG'),(2.449,2.643,'bandO')]
        a,b,c=d['waist'];return [(a,b,'bandG'),(b,c,'bandO'),(*d['crown'],'bandG')]
    if d['shonan']=='steel':
        return [(1.412,1.557,'green'),(1.558,1.825,'orange'),(3.109,3.191,'orange'),(3.192,3.225,'green')]
    if d['shonan'] and d['paint']:return [(1.85,3.03,'orange')]
    if d['shonan']:return [(1.827,1.951,'green'),(1.963,2.205,'orange'),(2.217,2.479,'orange')]
    if d['paint']:return [(1.85,3.03,'cream')]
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
    base=('leaf3' if d['shonan'] else 'navy') if d['paint'] else ('alloy' if door and d['green'] else 'metal')
    strips=[] if door and not d["paint"] else bands(d,center)
    if door and d['tokai'] and d['banded']:strips=bands(d)[:2]
    cuts=sorted({z0,z1,*[z for lo,hi,c in strips for z in (lo,hi) if z0<z<z1]})
    for lo,hi in zip(cuts,cuts[1:]):
        mid=(lo+hi)*.5
        mat=next((ma for l,h,ma in strips if l<=mid<h),base)
        # Painted belt ends on the stainless sheet, short of the crew
        # hatch. The blue moulding itself is continuous down the outer edge.
        last = b
        if d['cab'] and d['weld'] and mat!=base:
            last=min(b, max(a, d['bx']-(1.597 if mid>3. else 2.344)))
            if b>last:
                skin(m,'y',s,((last+b)/2,pos(mid),mid),b-last,hi-lo,base,skew=s*slope)
        skin(m,'y',s,((a+last)/2,pos(mid),mid),last-a,hi-lo,mat,skew=s*slope)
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
        pane(m,'y',s,(x,s*(half+slope*(z-basez)),z),width,hi-lo,r,divider=0 if d['tokai'] and width<1. else divider,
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

def tokaido_side(m,d,s,j,l,u,top):
    """Four and a half windows on two decks, and the single-level ends. +x is
    the service end of car 4 and the plain end of car 5; the short window
    stands towards +x in both. Its lower twin is on one side only."""
    f=d['floor'];h=d['half'];plain=-1 if d['role']=='Green4' else 1
    if j==1:
        lo,hi=-4.40,4.26
        full=[(x,1.645) for x in (-3.478,-1.542,.394,2.330)];short=[(3.675,.905)]
        for e,edge,p,q in ((-1,lo,l,lo),(1,hi,hi,u)):
            wall(m,d,s,p,q,f-.17,2.56,True)
            m.prism('y',s*(h-.086),s*h,[(edge,.21),(e*5.14,.26),(e*5.50,f-.17),(edge,f-.17)],'skirt')
        fenestration(m,d,s,lo,hi,.212,2.56,full+(short if s<0 else []),1.035,1.866,.07,1,center=True)
        fenestration(m,d,s,l,u,2.56,3.723,full+short,2.756,3.575,.085,1,center=True,slope=-.159,basez=2.56)
        if not m.lod:
            for e in (-1,1):
                # Clover: four lobes parted by a white cross.
                x=e*4.97;z=2.915
                y=lambda v:s*(h+.012-.159*(v-2.56))
                for a in (-1,1):
                    for b in (-1,1):
                        skin(m,'y',s,(x+a*.079,y(z+b*.079),z+b*.079),.168,.168,'clover',.066,skew=-s*.159)
                    m.rod((x-a*.13,y(z-.13)+s*.002,z-.13),(x+a*.13,y(z+.13)+s*.002,z+.13),.005,'white',4)
        return
    e=-1 if j==0 else 1
    big=[(e*x,w) for x,w in ((7.10,.78),(8.06,.79),(9.02,.77))]
    if e==plain:
        fenestration(m,d,s,l,u,f-.17,top,big,1.97,2.95,.085)
        if not m.lod:
            skin(m,'y',s,(e*7.86,s*(h+.006),3.175),.55,.15,'ink',.012)
    elif d['role']=='Green5':
        fenestration(m,d,s,l,u,f-.17,top,big[:2],1.97,2.95,.085)
    else:
        mid=e*8.76;a,b=sorted((mid,u if e>0 else l));p,q=sorted((mid,l if e>0 else u))
        fenestration(m,d,s,p,q,f-.17,top,big[:2],1.97,2.95,.085)
        fenestration(m,d,s,a,b,f-.17,top,[(e*9.41,.64)],1.995,2.68,.07)
    if not m.lod:
        m.panel('y',(e*6.92,s*(h+.006),3.17),.20,.17,.02,.02,'alloy',steps=2)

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
            if dd and d['tokai']:
                tokaido_side(m,d,s,j,l,u,top)
                continue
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
                bays=side_bays.cab_bays(d['series'],d['bx'],l)
                for x0,x1,xs,lo,hi,rad,t in bays:
                    fenestration(m,d,s,x0,x1,f-.17,top,xs,lo,hi,rad,t)
                center=bays[1][2][0][0]
                if m.lod!=2:
                    # The crew door and quarter light have independent frames.
                    m.part='crew door'
                    ring(m,'y',s,(center,s*(h+.007),f+.969),.683,1.964,.038,.022,.006,'rubber')
                    ring(m,'y',s,(center,s*(h+.014),f+.969),.645,1.925,.031,.018,.004,'cream' if old else 'alloy')
                    for e in (-1,1):
                        m.rod((center+e*.359,s*(h+.04),1.337),(center+e*.359,s*(h+.04),2.037),.012,'trim',6)
                    m.box(center,s*(h-.051),f-.193,.602,.173,.031,'frame')
                    m.box(center-.214,s*(h+.027),2.021,.118,.025,.023,'alloy')
                    if not m.lod:
                        m.panel('y',(center-.214,s*(h+.01),1.997),.127,.093,.014,.013,'frame')
                        for z in (1.33,1.868,2.26,2.941):
                            m.box(center+.325,s*(h+.019),z,.044,.027,.059,'alloy')
                        for k in range(2):
                            m.box(center,s*(h+.026),f-.195+k*.178,.539,.05,.014,'trim')
                        if d['weld']:
                            m.box(u-.005,s*(h+.004),2.123,.009,.008,2.245,'frame')
                    m.part='side sheets'
                continue
            if green:
                xs=[(l+span*(k+.5)/8,span/8-.181) for k in range(8)] if j==1 else ([(mid,.522)] if j==0 and s==1 else [])
                fenestration(m,d,s,l,u,f-.17,top,xs,1.962,2.906,.051,3)
            else:
                bays=side_bays.saloon_bays(d['series'],d['cab'],j,len(doors),l,u)
                lo,hi=(1.962,2.906) if old else (1.941,2.967)
                for k,(xc,w,sash,rails) in enumerate(bays):
                    left=(xc+bays[k-1][0])/2 if k else l
                    right=(xc+bays[k+1][0])/2 if k+1<len(bays) else u
                    fenestration(m,d,s,left,right,f-.17,top,[(xc,w)],lo,hi,
                                 (.046 if sash else .082) if old else .151,sash)
                    if m.lod<2:
                        for dx in rails:
                            m.box(xc+dx,s*(h-.004),(lo+hi)/2,.039,.032,hi-lo-.052,'frame')
                        if old and sash:
                            m.box(xc,s*(h+.012),lo+.027,w-.009,.03,.023,'trim')
            if not m.lod and j==(1 if old or not d['cab'] else 2) and not green:
                key,sw,sh = ('side113',.560,.148) if old else (
                    ('rapid',.814,.136) if d['weld'] else ('side217',.788,.124))
                skin(m,'y',s,(mid,s*(h+.008),3.128),sw+.052,sh+.046,'ink',.015)
                sign_layout.mark(m,key,(mid,s*(h+.036),3.184),sw,sh,axis='y',sg=s)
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
def leading_equipment(m,d):
    # Interpretive detailing of the three driving cars. Share the body atlas.
    if m.lod:return
    z=d['roof']
    m.part='antenna conduit and isolators'
    for side in ([-1,1] if d['weld'] else [0]):
        y=side*.585
        x=d['tip']-1.135
        m.tube([(x-.11,y,z+.071),(x-.30,y,z+.071),(x-.42,y,z+.023),(x-.47,y,z-.07)],.018,'rubber',7)
        for a in [-1,1]:
            for b in [-1,1]:
                pos=(x+a*.103,y+b*.081)
                m.rod((*pos,z+.145),(*pos,z+.167),.014,'bronze' if d['old'] else 'alloy',6)
    mid=(d['ax']+d['tip'])/2-.34
    length=4.95 if d['weld'] else 4.57
    width=1.86 if d['old'] else 1.823
    for side in [-1,1]:
        m.part='roof intake louvres'
        for i in range(4 if d['old'] else 6):
            level=z+.086+i*(.04 if d['old'] else .025)
            m.prism('x',mid-.40*length,mid+.40*length,[(side*(width/2+u),level+v)
                    for u,v in [(0,.012),(.024,0),(.024,.006),(0,.018)]],'alloy',.8)
        m.part='underframe conduit clamps'
        for x,h in [(-3.91,.893),(-.48,.928),(1.821,.827),(3.189,.836)]:
            y=side*(1.21 if x>0 else 1.245)
            m.rod((x-.023,y,h),(x+.023,y,h),.037,'alloy',8)
            m.rod((x,y,h),(x,y,d['floor']-.192),.015,'frame',6)
        m.part='equipment box cooling fins'
        x=-2.734 if d['old'] else 4.165 if d['weld'] else 2.26
        y=side*(1.09 if x==2.26 else 1.16)
        for k in range(8 if d['old'] else 12):
            a=x+.20+k*.024
            m.rod((a,y,d['floor']-.634),(a,y,d['floor']-.346),.009,'rail',4)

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
    roof_arc(m,a,b,h,z-.307,z,'roof' if old and d['shonan']!='steel' else 'alloy',lining(d),12)
    if old and d['green'] and d['shonan']!='steel':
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
            m.box(x,s*(h+.007),z-.313,b-a,.024,.038,('leaf3' if d['shonan'] else 'navy') if d['paint'] or old and not d['shonan'] else 'alloy')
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
        near=5.285 if d['tokai'] else 5.503
        slab(a,-near,f);slab(near,b,f)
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
            if not m.lod:
                m.panel('y',(x,y,z),l,ht,.018,.633,'undercar',.004,steps=1,ao=.88)
            else:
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
    # SaRo E217/E231 have different fabric on the upper and lower decks.
    # E235 has a grey upper back and a deeper plum cushion on both levels.
    upper=z>1.9
    trim='wine' if d['old'] else ('cloth' if upper and not d['weld'] else 'seat')
    m.part='green seats'
    for s in [-1,1]:
        y0=s*.805
        m.box(x,y0,z+.207,.335,.804,.325,'frame')
        for k in [-1,1]:
            y=y0+k*.243
            m.panel('z',(x,y,z+.403),.494,.459,.061,.125,trim,.018,steps=2)
            m.panel('x',(x-forward*.213,y,z+.802),.456,.895,.083,.118,trim,.024,skew=-forward*.157,steps=2)
            rake=-forward*.157
            # Register the cloth to the front plane of the raked backrest.
            # The old patch intersected its padding along the bottom edge.
            if d['weld']:
                m.panel('x',(x-forward*.245,y,z+1.01),.461,.481,.078,.125,
                        'concrete',.012,skew=rake,steps=2)
            m.panel('x',(x-forward*.193,y,z+1.112),.339,.199,.05,.037,
                    'ivory' if d['old'] else 'white',.009,skew=rake,steps=2)
            m.panel('x',(x-forward*.288,y,z+.789),.344,.234,.015,.042,'frame',skew=rake,steps=1)
            m.panel('x',(x-forward*.311,y,z+.789),.312,.204,.012,.009,'trim',skew=rake,steps=1)
            m.box(x-forward*.332,y,z+.878,.015,.062,.021,'ink')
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
            stair=len(m.data)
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
            if d['tokai']:
                # The whole stair moves in with the door.
                m.data[stair:]=[(part,[(x-e*.33,y,z) for x,y,z in pts],mat,tex,ao,sm)
                                for part,pts,mat,tex,ao,sm in m.data[stair:]]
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
        # A two-sided partition, including the transom up to the rolled ceiling.
        # The passenger lights behind it must not be visible above the header.
        tint='console' if d['old'] else 'frame'
        top=d['roof']-.289
        low=f+1.045;high=min(top-.16,f+1.806)
        x=7.206
        m.box(x,0.,(high+top)*.5,.09,2.722,top-high,tint,.77)
        m.box(x,0.,f+.5225,.071,2.741,1.045,lining(d),.63)
        for u,w in ((-.938,.663),(0.,.519),(.938,.663)):
            mid=(low+high)*.5
            pane(m,'x',1,(x+.043,u,mid),w,high-low,.052,True,trim='ink',deep=.075)
            if u:
                # Raised roller blind and a rail. It stays above the eye line.
                m.rod((x+.059,u-w*.5,high-.042),(x+.059,u+w*.5,high-.042),.031,'ink',10)
                m.box(x+.059,u,high-.118,.013,w-.024,.123,'frame',.617)
                m.rod((x+.059,u-w*.5,high-.18),(x+.059,u+w*.5,high-.18),.007,'rubber',6)
        for sg in (-1,1):
            for u,v in ((.2595,.6065),(1.2695,1.37)):
                m.box(x,sg*(u+v)*.5,(low+high)*.5,.082,v-u,high-low,tint,.68)
            m.box(x+.047,sg*.382,(f+high)*.5,.012,.018,high-f,'ink',.82)
            m.box(x-.047,sg*.382,(f+high)*.5,.019,.018,high-f,'frame')
        m.rod((x+.05,.316,low-.185),(x+.05,.316,low+.022),.018,'rail',7)
        m.rod((x-.057,.316,low-.185),(x-.057,.316,low+.022),.018,'rail',7)
        m.box(x+.045,0,f+.50,.012,.714,.99,tint,.665)
        m.box(x-.044,0,f+.50,.012,.714,.99,'alloy',.74)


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
            if d['cab']:
                leading_equipment(m,d)
                nose(m,d)
            sections.shape(m,d)
            if not lod and not d['green']:
                # One extra instanced draw per coach type; no display text in
                # the 2K body swatches or in the old static lower-detail faces.
                boards=Mesh('R'+series+('_Signs' if d['cab'] else '_Side'))
                boards.data=[f for f in m.data if f[2]=='Display']
                m.data=[f for f in m.data if f[2]!='Display']
                assert boards.data
                board=boards.build()
                board.location.y=-i*470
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


def enamel(m):
    """Deep green of the Shonan livery. The atlas has no such paint, and its dark
    green is a foliage swatch, so the plain green is tinted per vertex."""
    def tint(v):return (v*.163,v*.073,v*.38,1)
    m.data=[(part,pts,'green',tex,[tint(v) for v in ao],smooth) if mat in ('leaf3','navy')
            else (part,pts,mat,tex,ao,smooth) for part,pts,mat,tex,ao,smooth in m.data]


def generate_shonan():
    """Green cars of the Tokaido sets. Bands and windows follow photographs of
    the TOMIX models of the SaRo 124, 110-1200 and 210, not a drawing."""
    setup()
    for i,(name,role,livery) in enumerate((('SDeck','Green4','deck'),('SFlat','Green5','paint'),('MFlat','Green5','steel'))):
        d=config('113',role,livery)
        for lod in range(3):
            m=Mesh('R113_'+name,lod)
            floor_and_equipment(m,d)
            roof(m,d)
            sides(m,d)
            interior(m,d)
            sections.shape(m,d)
            if livery=='paint':enamel(m)
            m.build().location.y=-i*470
            m=Mesh('R113_'+name+'Door',lod)
            leaf(m,d)
            sections.shape(m,d,True)
            if livery=='paint':enamel(m)
            m.build().location=(-670+i*110,430,0)
    save('Shonan')



def livery_paint(m,name):
    """Exact band colours, tinted over the white swatch per vertex."""
    def srgb(k):return [int(PAINT[name][k][i:i+2],16)/255 for i in (0,2,4)]
    white=[int('d4d5d2'[i:i+2],16)/255 for i in (0,2,4)]
    # The exporter writes the colours sRGB encoded and the game reads the bytes
    # as plain factors, so the wanted factor is raised once more here.
    tone={k:[min(1.,(c/w)**4.84) for c,w in zip(srgb(k),white)] for k in PAINT[name]}
    if name=='E231':m.data=[(part,pts,'metal' if mat=='skirt' else mat,*rest) for part,pts,mat,*rest in m.data]
    m.data=[(part,pts,'white',tex,[(tone[mat][0]*v,tone[mat][1]*v,tone[mat][2]*v,1) for v in ao],smooth) if mat in tone
            else (part,pts,mat,tex,ao,smooth) for part,pts,mat,tex,ao,smooth in m.data]

def generate_tokaido():
    """Cars 4 and 5 of the ten-car E231-1000 and E233-3000 sets."""
    setup()
    for i,livery in enumerate(('E231','E233')):
        for k,role in enumerate(('Green4','Green5','GreenDoor')):
            d=config('E217','Green4' if role=='GreenDoor' else role,livery)
            for lod in range(3):
                m=Mesh('R113_K'+livery[1:]+role,lod)
                if role=='GreenDoor':leaf(m,d)
                else:
                    floor_and_equipment(m,d)
                    roof(m,d)
                    sides(m,d)
                    interior(m,d)
                sections.shape(m,d,role=='GreenDoor')
                livery_paint(m,livery)
                m.build().location=(k*2300,-i*470,0)
    save('TokaidoGreen')
