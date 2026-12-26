"""Sculpted end panels from the three sightlines in reference_views.py.
Distances in metres, +x towards the buffer. The central plates, reveal rings,
lenses, wipers, seals and lamps must not cover the primary driver sightline.
"""
from math import cos,sin,pi,sqrt
from mesh import rounded
import commuter_rim
import fairing
from fittings import skin,plane,ring,pane,light,cable
from sign_layout import mark

# Half width at the start of the corner return, rake above the waist, crown
# spring height, half gangway opening. These are photo-guided approximations.
SHAPES={
    '113':(1.309,-.018,3.278,.469),
    'E217':(1.232,-.137,3.323,.354),
    'E235':(commuter_rim.HALF,-.009,commuter_rim.SPRING,0.)
}
def side_colours(series):
    if series=='113':
        return [(1.931,3.251,'cream')]
    if series=='E235':
        return [(1.518,1.638,'azure'),(1.638,1.775,'ivory'),(3.053,3.14,'ivory'),(3.14,3.254,'azure')]
    return [(1.468,1.589,'blue'),(1.589,1.778,'ivory'),(1.778,1.846,'blue'),
            (3.083,3.141,'ivory'),(3.141,3.233,'blue')]

class Face:
    def __init__(self,m,d):
        self.m=m;self.d=d;self.key=d['series']
        self.old=d['old'];self.flat=d['weld'];self.x=d['bx']-.057
        self.y,self.rake,self.spring,self.passage=SHAPES[self.key]
        self.z=d['roof'];self.start=d['tip'];self.h=d['half']
        self.floor=d['floor']-.17
        self.base='cream' if self.old else 'azure' if self.flat else 'white'
    def X(self,z):
        return self.x+self.rake*max(0.,z-1.96)
    def pos(self,y,z,dx=0.):return self.X(z)+dx,y,z
    def rect(self,y,z,w,h,c,t=.004,r=0.,ao=1.):
        skin(self.m,'x',1,self.pos(y,z,t),w,h,c,r,self.rake if z>1.96 else 0.,ao=ao,n=[7,3,1][self.m.lod])
    def strip(self,a,b,lo,hi,c,t=.001,ao=1.):
        if lo<1.96<hi:
            self.strip(a,b,lo,1.96,c,t,ao);self.strip(a,b,1.96,hi,c,t,ao)
            return
        a,b=sorted((a,b))
        self.rect((a+b)/2,(lo+hi)/2,b-a,hi-lo,c,t,ao=ao)
    def panel(self,y,z,w,h,r,depth,c,dx,bevel=.0):
        self.m.panel('x',self.pos(y,z,dx),w,h,r,depth,c,bevel,
                     skew=self.rake if z>1.96 else 0.,steps=[6,3,1][self.m.lod])
    def rod(self,y1,z1,y2,z2,t,r,mat,n=6):
        self.m.rod(self.pos(y1,z1,t),self.pos(y2,z2,t),r,mat,n)
    def outline(self,y):
        k=abs(y)/self.y
        # The E235 has a broad horizontal top. The 113 is rolled at the
        # crown, the E217 has a continuously curved upper windscreen edge.
        if self.flat:
            f=max(0.,(k-.694)/.306)
            return self.spring+(self.z-self.spring)*sqrt(max(0.,1-f*f))
        return self.spring+(self.z-self.spring)*max(0.,1-k*k)**(.385 if self.old else .608)
    def top_edge(self,a,b,lower,callback,c,t=.001):
        m=self.m
        n=[76,32,16][m.lod]
        # Sample by angle near the vertical tangent of the upper corners.
        # Linear y intervals made the headboard look chamfered.
        def across(i):return (a+b)*.5-(b-a)*.5*cos(pi*i/n)
        for i in range(n):
            u=across(i);v=across(i+1)
            pts=[self.pos(u,lower,t),self.pos(v,lower,t),self.pos(v,callback(v),t),self.pos(u,callback(u),t)]
            if abs(pts[0][2]-pts[-1][2])<.00001:pts.pop()
            if abs(pts[1][2]-pts[2][2])<.00001:pts.pop(2)
            if len(pts)>2:m.face(pts,c,smooth=True)
    def crown(self):
        m=self.m
        m.part='pressed cab mask'
        lip=commuter_rim.moulding(self) if self.flat else None
        n=len(lip)-1 if self.flat else [60,26,12][m.lod]
        cap='navy' if self.old else 'azure' if self.flat else 'alloy'
        # Each intermediate section rolls to a horizontal tangent on top.
        # Both the side return and the roof use the same contact line.
        def profile(j,t):
            a=pi*(j/n-.5)
            if self.flat:
                # Use a broad roof with a smooth tangent at the corner.
                u,v=lip[j]
                h=self.h*(u/self.y)
                z=self.z-.307+.307*sqrt(max(0.,1.-(u/self.y)**2))
            else:
                h=self.h*sin(a);z=self.z-.307+.307*cos(a)
                u=self.y*sin(a);v=self.outline(u)
            blend=sin(t*pi/2)
            y=h+(u-h)*(1-cos(t*pi/2))
            x=self.start+(self.X(v)-self.start)*blend
            return (x,y,z+(v-z)*(1-cos(t*pi/2)))
        loops=[0,.31,.57,.756,.873,.951,1] if not m.lod else [0,.57,.85,1]
        for j in range(n):
            for a,b in zip(loops,loops[1:]):
                m.face([profile(j,a),profile(j,b),profile(j+1,b),profile(j+1,a)],cap,smooth=True)
        if not self.flat:self.top_edge(-self.y,self.y,self.spring,self.outline,cap)
        # Welded rail-to-roof corner returns with real material boundaries.
        limits=([self.floor,1.931,1.96,3.231,self.spring] if self.old else
                [self.floor,1.96,self.spring] if self.flat else
                [self.floor,1.468,1.589,1.778,1.846,1.96,self.spring])
        mats=(['navy','cream','cream','navy'] if self.old else ['azure']*2 if self.flat
              else ['white','blue','ivory','blue','white','white'])
        for sign in (-1,1):
            def arc(t,z):
                a=t*pi*.5
                p=self.start+(self.X(z)-self.start)*sin(a)
                return (p,sign*(self.y+(self.h-self.y)*cos(a)),z)
            count=[24,12,5][m.lod]
            for i in range(count):
                p=i/count;q=(i+1)/count
                for lo,hi,c in zip(limits,limits[1:],mats):
                    pts=[arc(p,lo),arc(q,lo),arc(q,hi),arc(p,hi)]
                    m.face(pts[::-1] if sign>0 else pts,c,smooth=True)
                    if not m.lod:
                        m.face([(x-.021,y-sign*.054,z) for x,y,z in (pts if sign>0 else pts[::-1])],
                               'console' if self.old else 'ink',ao=.61)
            # The eave and frontal spring are slightly different heights.
            j=0 if sign<0 else n
            for p,q in zip(loops,loops[1:]):
                pts=[arc(p,self.spring),arc(q,self.spring),profile(j,q),profile(j,p)]
                if q==1:pts.pop(2)
                m.face(pts[::-1] if sign>0 else pts,cap,smooth=True)
        if not m.lod:
            m.box(self.start-.046,0,3.292,.132,self.y*2-.12,.077,'console' if self.old else 'ink')
    def glass(self,y,lo,hi,width,r,dx=.002,frame='rubber',divider=0):
        cen=(lo+hi)*.5
        pane(self.m,'x',1,self.pos(y,cen,dx),width,hi-lo,r,True,trim=frame,
             skew=self.rake,deep=.044,divider=divider)
    def legend(self,key,y,z,w,h,t):
        if self.m.lod:return
        # The sheets now lie on the PhotoFleet fronts (yokosukaFaces.js).
        seat={('E235','rapid'):((9.7817,0,3.336),1.249,.202,-.042),('E235','run'):((9.7557,1.02,3.055),.431,.108,-.024),
              ('E235','set235'):((9.7624,1.10,2.235),.237,.086,-.018),
              ('E217','ledrun'):((9.589,.85,3.271),.48,.101,-.257),('E217','line217'):((9.589,-.85,3.271),.52,.110,-.257),
              ('E217','unit'):((9.706,1.03,2.588),.194,.099,-.152),
              ('113','route113'):((9.788,0,3.346),.590,.186,-.200),('113','train113'):((9.803,-1.03,2.47),.250,.079,-.033),
              ('113','set113'):((9.803,1.03,2.47),.200,.102,-.033)}.get((self.key,key))
        if seat:
            at,w,h,rake=seat
            # The 113 and E217 sheets are final as placed; sections.shape leaves them.
            bow={'E217':.060,'113':.085 if key=='route113' else .034}.get(self.key)
            mark(self.m,key,at,w,h,rake=rake,bow=bow)
        else:mark(self.m,key,self.pos(y,z,t),w,h,rake=self.rake)
    def wiper(self,root,elbow,blade1,blade2,old=False):
        m=self.m
        if m.lod:return
        m.part='screen wipers'
        for offset in (-.013,.013):
            a=self.pos(root[0]+offset,root[1],.068)
            b=self.pos(elbow[0]+offset,elbow[1],.078)
            m.rod(a,b,.008,'frame' if old else 'ink',7)
        self.rod(*blade1,*blade2,.075,.012,'rubber')
        self.rod(*blade1,*blade2,.085,.004,'frame')
        for pt,r in ((root,.027),(elbow,.017)):
            m.rod(self.pos(*pt,.012),self.pos(*pt,.094),r,'frame',10)
            m.rod(self.pos(*pt,.091),self.pos(*pt,.101),r*.49,'trim',8)
    def handle(self,y,z,width,off,mat):
        m=self.m
        if m.lod:return
        for s in [-1,1]:
            v=y+s*width/2
            m.rod(self.pos(v,z,off-.024),self.pos(v,z,off),.011,mat,6)
        self.rod(y-width/2,z,y+width/2,z,off,.009,mat)


    def jnr(self):
        m=self.m;y=self.y;h=self.passage;lo=2.546;hi=3.199
        m.part='pressed cab mask'
        # Make the colour boundary part of the sheet. Keeping two overlapping
        # deformed sheets here used to punch a cream tab through the left lamp.
        self.strip(-y,y,1.931,lo,'cream')
        self.strip(-.417,.417,self.floor,1.931,'navy')
        self.strip(-y,y,hi,3.232,'cream')
        self.strip(-y,y,3.232,self.spring,'navy')
        for s in (-1,1):
            # The navy sweeps out of the lower door jamb and gently rounds
            # out at the horizontal belt. Do not outline an inverted triangle.
            sweep=[(.417,1.297),(.777,1.714),(.846,1.793),(.898,1.848),
                   (.943,1.884),(.992,1.91),(1.059,1.927),(1.142,1.931),(y,1.931)]
            for (a,za),(b,zb) in zip(sweep,sweep[1:]):
                for col,z1,z2,z3,z4 in (('navy',self.floor,self.floor,zb,za),
                                        ('cream',za,zb,1.931,1.931)):
                    pts=[(s*a,z1),(s*b,z2),(s*b,z3),(s*a,z4)]
                    if z2==z3:pts.pop(2)
                    if z1==z4:pts.pop()
                    if len(pts)>=3:
                        plane(m,'x',1,(self.x+.001,0,0),pts if s>0 else pts[::-1],col)
            self.glass(s*(h+y)*.5,lo,hi,y-h,.063,.011)
            self.rod(s*.614,2.446,s*1.243,2.446,.026,.011,'cream')
            self.panel(s*1.241,2.869,.031,.587,.012,.024,'ink',.029)
            self.panel(s*1.228,2.869,.012,.569,.004,.018,'trim',.04)
            self.panel(s*1.039,2.149,.278,.278,.139,.066,'cream',.024,.012)
            if m.lod<2:
                ring(m,'x',1,self.pos(s*1.039,2.149,.085),.248,.248,.124,.014,.012,'trim',self.rake,n=8)
                ring(m,'x',1,self.pos(s*1.039,2.149,.097),.22,.22,.11,.017,-.016,'rubber',self.rake,n=8)
            light(m,*self.pos(s*1.039,2.149,.056),.113,'metal',.078,skew=self.rake)
            light(m,*self.pos(s*1.05,1.601,.033),.088,'wine',.048)
            ring(m,'x',1,self.pos(s*1.05,1.601,.068),.202,.202,.101,.024,.007,'ink',n=6)
            self.rect(s*1.05,1.601,.151,.151,'darkglass',.071,.074,.44)
            self.rect(s*1.05,1.586,.102,.093,'wine',.073,.046,.19)
            # The pale horn shroud encloses recessed vertical slots.
            light(m,*self.pos(s*.663,1.432,.037),.106,'rubber',.031)
            if not m.lod:
                ring(m,'x',1,self.pos(s*.663,1.432,.061),.236,.235,.1175,.018,.012,'cream',n=5)
                for i in range(-3,4):
                    q=s*.663+.025*i;dz=sqrt(.096**2-(i*.025)**2)
                    self.rod(q,1.432-dz,q,1.432+dz,.076,.007,'cream')
                # Four narrow louvers under each tail lamp, seen on the
                # late running photographed at Shinagawa, February 1999.
                self.panel(s*.905,1.243,.668,.199,.011,.014,'ink',.012)
                for j in range(4):
                    self.panel(s*.905,1.149+j*.059,.665,.014,.005,.069,'navy',.038)
                self.handle(s*.688,1.704,.147,.048,'cream')
                self.handle(s*.91,2.424,.566,.039,'cream')
                self.rod(s*1.269,2.52,s*1.269,3.163,.024,.006,'trim')
            self.wiper((s*.956,2.498),(s*.827,2.688),(s*.955,2.538),(s*.683,2.943),True)
        m.part='pressed cab mask'
        # Outer cab end with a continuous cream reveal and a recessed door.
        self.strip(-h,h,1.184,2.49,'cream',.052)
        self.strip(-h,h,3.174,3.248,'cream',.048)
        self.glass(0,2.49,3.174,.802,.103,.049)
        for s in (-1,1):
            self.strip(s*.401,s*h,2.49,3.174,'cream',.05)
        for width,height,radius,edge,dx,c in (
            (1.048,2.169,.154,.044,.042,'ink'),(1.031,2.162,.143,.063,.057,'cream'),
            (.928,2.047,.112,.019,.073,'rubber'),(.912,2.031,.107,.038,.076,'cream')):
            ring(m,'x',1,self.pos(0,2.218,dx),width,height,radius,edge,.008,c,n=[8,3,1][m.lod])
        if not m.lod:
            # Folded gangway boot, retaining rail and drip edge. Recesses catch
            # light all along the two vertical door edges.
            m.part='gangway bellows'
            for i,(w,h,dx,col) in enumerate(((1.049,2.166,.077,'frame'),(1.027,2.143,.09,'rail'),
                                            (1.005,2.121,.095,'frame'),(.983,2.099,.099,'rail'))):
                ring(m,'x',1,self.pos(0,2.218,dx),w,h,.15-.009*i,.013,.009*(-1 if i%2 else 1),
                     col,skew=-.02,ao=.79 if i%2==0 else .944,n=8)
            for t in (-1,1):
                for k in range(3):
                    self.rod(t*(.421+.018*k),3.267-.019*k,t*(.536+.016*k),3.111-.006*k,
                             .113-.009*k,.015,'rail' if k!=1 else 'frame',7)
                self.rod(t*.197,3.252,t*.197,3.314,.153,.018,'metal',10)
                self.rod(t*.197,3.281,t*.197,3.317,.16,.032,'frame',12)
        self.panel(0,1.365,.635,.312,.057,.036,'cream',.063,.009)
        self.handle(.0,2.072,.238,.089,'cream')
        self.handle(.0,2.419,.584,.089,'cream')
        self.handle(.331,2.285,.093,.101,'metal')
        self.panel(0,1.199,.781,.029,.01,.081,'alloy',.083)
        if not m.lod:
            m.part='outer gangway hardware'
            for s in (-1,1):
                self.rod(s*.455,1.614,s*.455,2.335,.123,.009,'rail',7)
                for z in (1.614,2.335):
                    m.rod(self.pos(s*.455,z,.081),self.pos(s*.455,z,.122),.009,'frame',6)
                for z in [1.32,1.914,2.413,2.991]:
                    self.panel(s*.492,z,.042,.092,.008,.021,'cream',.076)
                    self.rod(s*.487,z-.032,s*.487,z+.032,.092,.006,'trim',7)
                for u in (.093,.171,.251):
                    m.rod(self.pos(s*u,1.397,.078),self.pos(s*u,1.397,.092),.008,'frame',6)
                for z in (1.283,1.507,1.833,2.373,2.631,2.922,3.153):
                    m.rod(self.pos(s*.455,z,.078),self.pos(s*.455,z,.086),.006,'frame',6)
                self.rod(s*.291,3.198,s*.291,3.224,.084,.007,'frame')
            self.handle(0,1.468,.311,.103,'cream')
        m.part='route box'
        self.panel(0,3.447,.868,.377,.071,.199,'navy',.014,.022)
        self.panel(0,3.443,.769,.278,.043,.031,'trim',.117,.008)
        self.panel(0,3.44,.745,.252,.037,.012,'rubber',.133,.005)
        self.rect(0,3.438,.713,.221,'rubber',.141,.02)
        self.legend('route113',0,3.424,.681,.194,.147)
        self.panel(0,3.025,.509,.214,.031,.029,'ink',.007)
        self.panel(0,3.025,.449,.183,.018,.013,'frame',.031)
        self.legend('train113',0,3.023,.426,.167,.044)
        if not m.lod:
            self.panel(.824,3.033,.207,.159,.008,.022,'yellow',.031)
            self.legend('set113',.824,3.033,.194,.142,.047)
            for s in (-1,1):
                self.rod(.824+s*.076,3.1,.824+s*.076,3.162,.033,.003,'metal',5)
                self.rod(s*.593,3.297,s*.593,3.37,.021,.011,'navy',7)
                self.panel(s*.593,3.305,.043,.028,.009,.017,'navy',.027)
                for z in [3.351,3.513]:
                    self.rod(s*.363,z-.003,s*.363,z+.003,.141,.006,'trim',7)
        m.part='pilot'
        # A continuous dark transverse beam. Both upper recesses remain open.
        m.prism('x',self.x-.536,self.x-.184,[(-1.219,.424),(1.219,.424),(1.243,.655),
                (1.16,.69),(-1.16,.69),(-1.243,.655)],'undercar',.74)
        for s in (-1,1):
            poly=[(s*u,z) for u,z in [(1.068,.471),(1.261,.46),(1.309,1.041),(1.037,1.047)]]
            m.prism('x',self.x-.457,self.x-.205,poly,'undercar',.732)
            m.box(self.x-.291,s*.647,.868,.356,.113,.444,'frame',.497)
            if not m.lod:
                for j in range(3):
                    y=s*(.635+.146*j)
                    m.rod((self.x-.433,y,.823),(self.x-.077,y,.823),.057,'rubber',10)
                    m.rod((self.x-.084,y,.823),(self.x-.058,y,.823),.045,'frame',9)
                cable(m,(self.x-.067,s*.708,.827),(self.x+.168,s*.51,.247),(self.x-.13,s*.459,.551),.031,'rubber')
        self.panel(0,.542,2.327,.164,.017,.027,'undercar',-.172)
        self.panel(0,.818,1.972,.508,.022,.044,'ink',-.496)
        if not m.lod:
            for i in range(11):
                self.panel((i-5)*.196,.562,.023,.023,.011,.024,'frame',-.154)
            for s in (-1,1):
                # Brake pipes descend through the open recess, with small
                # ferrules and an isolating handle.
                for j in range(2):
                    u=s*(.611+.187*j)
                    cable(m,(self.x-.18,u,1.02),(self.x-.045,u+.117*s,.354),
                          (self.x+.062,u,.582),.029,'rubber',10,7)
                    m.rod((self.x-.081,u,.748),(self.x-.071,u,.687),.049,'frame',8)
                m.rod((self.x-.103,s*.537,.954),(self.x-.16,s*.738,.883),.019,'bronze',7)


    def e217(self):
        """Y-7. Broad unbroken white lower face, dark recessed gangway,
        rolling side glass shoulders, three warm headlights above the door."""
        m=self.m;y=self.y;g=self.passage
        lo=2.475;hi=3.32;toe=1.962
        m.part='pressed cab mask'
        self.strip(-y,y,self.floor,toe,'white')
        # Cap upper black field just inside the aluminium roof edge.
        def above(u):return max(hi,self.outline(u)-.058)
        self.top_edge(-y+.089,y-.089,hi,above,'ink',.012)
        self.strip(-g,g,toe,2.302,'ink',.016)
        self.strip(-g,g,3.162,hi,'ink',.016)
        for sign in [-1,1]:self.strip(sign*.274,sign*g,2.302,3.162,'ink',.016)
        self.strip(-g+.017,g-.017,1.193,toe,'white',.018)
        for s in (-1,1):
            m.part='pressed cab mask'
            for a,b,c in side_colours('E217')[:3]:
                inner=.446+.074*(1.85-.5*(a+b))
                self.strip(s*inner,s*y,a,b,c,.009)
            self.strip(s*g,s*y,toe,lo,'ink',.012)
            # Restore a white radius at the bottom corner of the mask.
            p=[(y-.235,toe),(y,toe),(y,toe+.222)]
            p.extend([(y-.235+.235*cos(j*pi/24),toe+.222-.222*sin(j*pi/24)) for j in range(1,12)])
            poly=[(s*u,v) for u,v in p]
            plane(m,'x',1,self.pos(0,toe,.024),
                [(u,v-toe) for u,v in (poly if s>0 else poly[::-1])],'white',skew=self.rake)
            self.panel(s*(g-.015),1.577,.012,.789,.004,.016,'rubber',.017)
            self.panel(s*(g-.015),2.605,.019,1.301,.008,.027,'rubber',.028)
            if m.lod<2:
                # Raised lip of the emergency door with a narrow shadow
                # below the screen. Preserve a clear view from the cab.
                self.panel(s*(g-.039),2.646,.012,1.356,.005,.024,'frame',.044)
                self.panel(s*(g-.009),1.585,.012,.744,.005,.017,'alloy',.025)
                self.panel(s*.811,2.433,.806,.026,.009,.015,'rubber',.025)
            self.panel(s*.737,1.203,.754,.018,.005,.021,'metal',.005)
            self.panel(s*1.163,1.221,.089,.079,.021,.024,'white',.009)
            # Dark glazing full-height at the outer edges. The top edge rises
            # towards the centre; separate the driver and emergency-door seals.
            m.part='rising windscreen'
            self.glass(s*(g+y)*.5,lo,hi,y-g,.052,.034)
            m.part='windscreen'
            self.strip(s*(y-.089),s*y,hi,self.spring if self.spring>hi else hi+.014,'alloy',.007)
            self.panel(s*(y-.022),2.889,.041,.925,.014,.016,'ink',.033)
            # Blind housing and visor behind the windshield. Place the lettering
            # close to the outer surface to avoid double attenuation at grazing angles.
            self.panel(s*.795,3.263,.749,.214,.021,.029,'darkglass',-.035)
            self.panel(s*.793,3.085,.718,.173,.011,.027,'glass',-.046)
            self.legend('ledrun' if s>0 else 'line217',s*.798,3.226,.63,.133,.036)
            self.panel(s*.819,2.222,.495,.026,.01,.023,'rubber',.029)
            self.panel(s*.856,2.193,.393,.023,.011,.024,'ink',.021)
            self.wiper((s*.778,2.317),(s*.641,2.53),(s*.791,2.324),(s*.438,2.84))
            if not m.lod:
                # Slender visor cassette and interior stay visible through glass.
                self.panel(s*.798,3.132,.711,.018,.007,.028,'frame',-.022)
                self.rod(s*.487,2.506,s*.487,3.118,-.114,.011,'rubber',7)
                self.rod(s*1.131,2.503,s*1.131,3.144,-.135,.011,'frame',7)
                self.rod(s*1.168,2.504,s*1.168,3.283,.038,.006,'alloy')
                for t in [1.107,.539]:
                    self.rod(s*t,2.204,s*t,2.239,.036,.008,'frame')
        m.part='route box'
        self.panel(0,3.458,.745,.242,.067,.068,'rubber',.059,.012)
        self.panel(0,3.454,.711,.191,.053,.036,'frame',.087,.006)
        for j in [-1,0,1]:
            self.panel(.211*j,3.452,.205,.164,.061,.027,'bronze',.107,.008)
            self.rect(.211*j,3.452,.182,.141,'glass',.124,.054)
            if not m.lod:
                ring(m,'x',1,self.pos(.211*j,3.452,.123),.201,.161,.061,.011,-.01,'alloy',self.rake,n=5)
        self.panel(0,3.289,.688,.04,.013,.031,'rubber',.051)
        m.part='windscreen'
        self.glass(0,2.302,3.162,.548,.087,.056)
        ring(m,'x',1,self.pos(0,2.732,.049),.61,.922,.103,.031,.009,'rubber',self.rake,n=6)
        self.panel(0,2.287,.514,.044,.01,.021,'rubber',.055)
        self.panel(0,2.054,.311,.037,.017,.028,'rubber',.063)
        self.handle(0,2.049,.202,.083,'frame')
        self.panel(-.219,2.106,.036,.134,.009,.038,'ink',.054)
        self.rect(-.221,2.127,.011,.034,'metal',.077)
        self.legend('unit',1.011,2.557,.194,.099,.034)
        self.panel(0,1.195,.647,.024,.01,.017,'frame',.017)
        self.pilot(False)

    def e235(self):
        """J-10. Thin blue perimeter around one wide pane, recessed banner,
        a printed lower mask and a notched lower member in front of the beam."""
        m=self.m;y=self.y;w=y-commuter_rim.RIM;lo=2.139;hi=3.172
        m.part='pressed cab mask'
        commuter_rim.stiles(self)
        self.strip(-w,w,1.239,lo,'azure')
        for s in [-1,1]:
            self.strip(s*.394,s*y,self.floor,1.239,'azure')
            self.strip(s*w,s*y,1.239,1.587,'azure',-.004)
            self.panel(s*.373,1.146,.074,.208,.031,.068,'azure',-.022)
            self.rod(s*.321,1.241,s*.392,1.132,.017,.019,'ink',7)
        self.panel(0,1.248,.711,.05,.018,.096,'ink',-.013)
        self.panel(0,1.105,.728,.236,.023,.104,'rubber',-.234)
        m.part='windscreen'
        self.glass(0,lo,hi,2*w,.052,.013)
        # Rubber gaskets do not bisect the driver's sight line.
        self.strip(-w,w,1.933,lo,'ink',.021)
        for s in (-1,1):
            self.panel(s*(w-.037),2.659,.051,1.054,.021,.017,'rubber',.036)
            self.panel(s*(w-.064),2.625,.018,.941,.008,.012,'frame',.049)
        self.panel(0,2.14,2.591,.037,.016,.029,'rubber',.038)
        self.panel(0,2.001,2.241,.021,.009,.019,'frame',.032)
        self.wiper((-.151,2.078),(.386,2.231),(.057,2.271),(.799,2.271))
        self.wiper((-.728,2.078),(-.226,2.248),(-.524,2.279),(.017,2.279))
        self.wiper((-.94,2.078),(-1.083,2.206),(-1.019,2.166),(-1.253,2.553))
        m.part='route box'
        self.strip(-w,w,hi,self.spring,'rubber',.019)
        self.panel(0,3.367,1.933,.244,.054,.038,'darkglass',.046,.011)
        self.panel(0,3.182,2.646,.061,.026,.054,'rubber',.031)
        self.panel(0,3.215,2.576,.019,.008,.021,'frame',.064)
        for s in [-1,1]:
            self.panel(s*.918,3.368,.193,.174,.036,.035,'rubber',.083,.007)
            self.panel(s*.84,3.364,.017,.167,.006,.019,'alloy',.102)
            if m.lod<2:
                ring(m,'x',1,self.pos(s*.918,3.368,.101),.174,.157,.027,.013,-.008,'frame',self.rake,n=4)
                self.rect(s*.918,3.368,.146,.131,'darkglass',.095,.019)
        self.panel(0,3.371,1.321,.226,.018,.019,'ink',.082)
        self.panel(0,3.371,1.281,.213,.012,.013,'darkglass',.091)
        self.legend('rapid',0,3.373,1.249,.202,.104)
        self.panel(1.021,3.027,.484,.143,.012,.032,'ink',-.035)
        self.legend('run',1.028,3.024,.431,.108,.021)
        self.legend('set235',1.133,2.229,.237,.086,.023)
        m.part='pressed cab mask'
        # Rolled blue border continues to the apron. The pair of lower
        # corners share one tangent with the side stiles.
        self.panel(0,1.628,2.653,.653,.143,.046,'ink',.012,.005)
        # Crisp top edge with only the exposed lower corners rolling inward.
        p=[(-1.312,.3),(-1.312,-.132)]
        for j in range(1,9):
            a=pi*j/16
            p.append((-1.168-.144*cos(a),-.132-.154*sin(a)))
        p+= [(-u,v) for u,v in p[::-1]]
        plane(m,'x',1,self.pos(0,1.649,.059),p,'dots')
        self.panel(0,1.323,2.417,.031,.014,.037,'ink',.049)
        self.pilot(True)

    def pilot(self,modern):
        """The skirt is a folded rim, open at the coupler and hoses."""
        m=self.m; x=self.x
        m.part='pilot'
        for e in (-1,1):
            fairing.apron(m,x,e,modern)
            if modern:
                m.box(x-.431,e*1.073,.842,.169,.296,.342,'ink',.491)
                m.box(x-.214,e*.926,.709,.073,.359,.034,'rubber',.557)
                m.box(x-.199,e*.597,.828,.238,.148,.288,'ink',.478)
                for j in range(3 if not m.lod else 1):
                    p=e*(.775+.147*j)
                    m.rod((x-.314,p,.68),(x-.318,p,.953),.028,'frame' if j!=1 else 'ink',6)
                    m.rod((x-.324,p,.755),(x-.324,p,.808),.042,'rubber',7)
                m.panel('x',(x-.031,e*.556,.863),.095,.159,.041,.057,'undercar')
                self.rod(e*.436,.627,e*.477,.866,-.053,.023,'frame')
            else:
                lip=x-fairing.depth(.862,.589,False)
                self.rod(e*.755,.665,e*.964,.665,lip-x+.006,.005,'rail')
                for v in (.759,.96):
                    self.rod(e*v,.498,e*v,.665,-fairing.depth(v,.581,False)+.006,.004,'rail')
                self.rod(e*.756,.498,e*.964,.498,-fairing.depth(.862,.498,False)+.005,.004,'rail')
                self.rod(e*1.017,.771,e*1.017,1.029,-.035,.012,'alloy')
                m.panel('x',(x-.191,e*.851,.993),.396,.103,.013,.099,'rubber')
                m.panel('x',(x-.11,e*.86,.994),.307,.059,.008,.026,'alloy')
            if not m.lod:
                if not modern:
                    m.panel('x',(x-.077,e*.537,.86),.211,.261,.025,.05,'rubber',.007)
                    m.panel('x',(x-.048,e*.537,.86),.159,.221,.025,.032,'frame',.005)
                    m.panel('x',(x-.031,e*.537,.86),.09,.164,.026,.027,'rust')
                self.rod(e*.22,.687,e*.565,.687,-.014,.026,'frame')
                self.rod(e*.571,.691,e*.612,.951,-.023,.023,'undercar')
                cable(m,(x-.269,e*.885,.914),(x+.017,e*.926,.369),
                      (x-.079,e*.713,.665),.017,'rubber',10,6)
        m.box(x-.499,0,.739,.057,2.163,.492,'rubber',.411)
        m.box(x-.321,0,1.036,.351,1.749,.116,'ink',.459)


def tightlock(m,x,old):
    """Pivot, hose jacket, mating recess and air contacts on the end beam."""
    m.part='tightlock'
    m.box(x-.484,0,.867,.695,.288,.184,'ink',.71)
    m.rod((x-.539,0,.984),(x-.539,0,.626),.118,'undercar',8)
    m.panel('x',(x-.17,0,.88),.336,.248,.033,.177,'undercar',.014)
    m.panel('x',(x-.069,0,.887),.339,.281,.037,.083,'frame',.012)
    ring(m,'x',1,(x-.018,0,.884),.306,.233,.047,.042,-.018,'rust' if old else 'rail',n=5)
    m.panel('x',(x-.041,.042,.893),.149,.154,.066,.031,'rubber')
    light(m,x-.031,-.079,.912,.042,'ink',.038)
    m.prism('x',x-.039,x+.011,[(-.156,.982),(-.038,.991),(.083,.854),(.044,.821),(-.044,.866)],'metal',.581)
    m.box(x-.154,0,.742,.216,.295,.067,'rubber')
    if not old:
        m.panel('x',(x-.109,0,.627),.411,.151,.03,.214,'undercar',.015)
        m.panel('x',(x-.017,0,.566),.337,.05,.018,.062,'frame',.009)
    if m.lod:return
    for sg in (-1,1):
        m.rod((x-.094,.073*sg,1.002),(x-.094,.073*sg,1.052),.023,'bronze',6)
        m.rod((x-.045,.118*sg,.788),(x+.004,.118*sg,.788),.019,'rubber',8)
        cable(m,(x-.407,.388*sg,1.023),(x-.243,.361*sg,.171),(x-.194,.178*sg,.626),.022,'rubber',10,6)
        if old:continue
        m.rod((x-.028,.106*sg,.827),(x-.002,.106*sg,.827),.022,'ink',7)
        light(m,x-.023,.124*sg,.965,.019,'bronze',.018)
        m.rod((x-.278,.204*sg,.829),(x-.19,.21*sg,.573),.018,'frame',5)
        m.rod((x-.189,.209*sg,.573),(x-.052,.21*sg,.573),.017,'alloy',6)
    for j in range(4):
        u=(j-1.5)*.076
        m.rod((x-.089,u,.981),(x-.055,u,.981),.016,'rust',6)
    if not old:
        for i in range(8):
            u=(i-3.5)*.042
            m.rod((x-.005,u,.641),(x+.005,u,.641),.012,'ink',6)

def nose(m,d):
    cab=Face(m,d)
    cab.crown()
    if cab.old:cab.jnr()
    elif cab.flat:cab.e235()
    else:cab.e217()
    tightlock(m,d['pitch']/2-.017,cab.old)

def lamps(m,d,head):
    f=Face(m,d)
    m.part='lamp optics'
    if f.old:
        for e in [-1,1]:
            if head:
                f.rect(e*1.039,2.149,.175,.175,'amber',.113,.087)
                f.rect(e*1.039,2.156,.123,.121,'led',.119,.06)
                f.rect(e*1.039,2.171,.11,.036,'lamp',.124,.016)
                for i in (-3,-2,-1,0,1,2,3):
                    v=i*.022
                    a=sqrt(.085**2-v*v)
                    f.rod(e*1.039+v,2.149-a,e*1.039+v,2.149+a,.125,.002,'amber',4)
            else:
                f.rect(e*1.05,1.601,.138,.137,'red',.072,.068)
    elif f.flat:
        for e in [-1,1]:
            if head:
                for i in range(3):
                    for j in range(3):
                        f.rect(.918*e+.042*(i-1),3.368+.037*(j-1),.037,.031,'led',.106,.009)
            else:f.rect(.918*e,3.368,.151,.106,'red',.107,.024)
    elif head:
        for j in [-1,0,1]:
            f.rect(.211*j,3.452,.181,.137,'amber',.126,.051)
            f.rect(.211*j,3.457,.109,.084,'led',.129,.039)
            f.rect(.211*j,3.466,.083,.04,'lamp',.132,.017)
            for k in (-2,-1,1,2):
                f.rod(.211*j+.029*k,3.4,.211*j+.029*k,3.5,.134,.002,'amber',4)
    else:
        for e in [-1,1]:f.rect(e*.83,2.209,.249,.048,'red',.051,.014)
