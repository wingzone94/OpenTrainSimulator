"""Hand lofted cabs in coupling coordinates. Reference index in Beta5Fleet.
Front and back use the same skin. Only the lamp and blind states change.
"""
from math import cos, sin, pi, sqrt
from east_sections import section
from kanagawa_faces import word

# Side elevation: rail height and longitudinal distance from the coupler
# datum. These are draft ordinates, not surveyed measurements. Separating
# the lower apron from the upper arch keeps the glass from tilting the sill.
# Back of return, plan curvature, corner radius and longitudinal samples.
SECTIONS = {
    'E231s': (.526,.043,.118, [.99,.3,1.22,.234,1.68,.21,2.13,.216,3.23,.262,3.45,.287,3.57,.333,3.625,.45]),
    'E2310': (.504,.039,.122,[.99,.287,1.27,.227,1.72,.221,2.41,.229,3.13,.25,3.424,.273,3.558,.317,3.625,.425]),
    'E231900': (.518,.032,.131,[.99,.312,1.25,.249,1.72,.226,2.21,.232,3.25,.254,3.48,.265,3.561,.315,3.625,.439]),
    '115': (.64,.068,.182,[1.02,.297,1.173,.247,1.758,.225,2.24,.231,2.992,.245,3.211,.263,3.402,.285,3.54,.363,3.625,.528]),
    '215': (.876,.074,.206,[.91,.401,1.276,.299,1.827,.226,2.261,.228,2.761,.275,3.41,.394,3.637,.465,3.833,.61,3.96,.802]),
    'Metro05': (.936,.097,.199,[1.02,.517,1.273,.343,1.656,.23,1.956,.239,2.606,.344,3.166,.505,3.41,.621,3.584,.762,3.625,.865]),
    'Metro07': (1.117,.115,.251,[1.02,.557,1.267,.378,1.632,.255,1.91,.212,2.115,.231,2.984,.498,3.251,.614,3.434,.755,3.625,1.021]),
    'Metro15000': (.861,.091,.163,[1.02,.337,1.202,.243,1.653,.225,1.974,.244,2.341,.298,3.044,.444,3.32,.53,3.501,.649,3.625,.778]),
    'Metro5000': (.479,.021,.133,[1.02,.285,1.151,.246,1.816,.237,2.401,.239,3.23,.25,3.516,.301,3.625,.389]),
    'E257500': (1.002,.085,.193,[1.02,.345,1.326,.274,1.862,.251,2.238,.258,2.948,.393,3.161,.453,3.418,.561,3.57,.674,3.625,.88]),
    'Keikyu1000': (.908,.072,.198,[1.02,.33,1.217,.274,1.8,.233,2.027,.244,2.58,.338,3.13,.446,3.404,.499,3.564,.598,3.625,.784]),
    'E1310': (.515,.042,.16,[1.02,.271,1.169,.223,1.471,.204,2.249,.211,3.296,.234,3.434,.259,3.569,.324,3.625,.431]),
    'E1311000': (.509,.031,.137,[1.02,.248,1.186,.206,1.467,.198,2.449,.206,3.302,.217,3.455,.235,3.571,.287,3.625,.404]),
}

def form(code):
    off,curve,radius,table=SECTIONS[code]
    return off,curve,radius,section(table)

def front_end(d):
    return d['half']-SECTIONS[d['code']][0] if d['cab'] else d['half']-.244

def contour(d,lod):
    code=d['code']
    deck=d['dd']
    h=d['w']
    top=3.96 if deck else 3.625
    base=3.53 if deck else 3.206
    bottom=(.91 if d['cab'] else .32) if deck else 1.02
    straight=code in ('Metro5000','Metro15000','Metro07','Metro05','115','Keikyu1000','E1311000')
    k=.33 if straight else 1.
    side=[(h-.111*k,bottom),(h-.065*k,bottom+.13),(h-.025*k,1.36),(h,1.71),(h,base)]
    steps=(13,7,4)[lod]
    for j in range(1,steps):
        a=j*pi/(2*steps)
        side.append((h*cos(a)**.66,base+(top-base)*sin(a)**.86))
    return side+[(0.,top)]


class Cab:
    def __init__(self,m,d):
        self.m=m
        self.key=d['code']
        self.half=d['half']
        self.w=d['w']
        self.lead=d['role']=='Front'
        self.lod=m.lod
        self.fine=not self.lod
        self.near=self.lod<2
        self.back,self.curve,self.radius,self.inset=form(self.key)
        self.cs=contour(d,self.lod)
        first=len(m.data)
        self.skin(d)
        if self.key.startswith('E231'):self.e231(d)
        elif self.key=='115':self.jnr()
        elif self.key=='215':self.dd()
        elif self.key=='E257500':self.boso()
        elif self.key.startswith('Metro'):self.metro()
        elif self.key=='Keikyu1000':self.rapid()
        else:self.local()
        self.apron()
        self.reflect(first)

    def reflect(self,first):
        # The faces above are laid out as they are seen from the track, with y
        # to the viewer's right. The mesh frame has y to the viewer's left.
        for i in range(first,len(self.m.data)):
            part,pts,mat,tex,ao,smooth=self.m.data[i]
            self.m.data[i]=(part,[(x,-y,z) for x,y,z in pts][::-1],mat,tex[::-1],ao[::-1],smooth)

    def point(self,y,z,depth=0.):
        t=abs(y)/self.w
        return (self.half-self.inset(z)-self.curve*t*t-.038*t**8+depth,y,z)

    def skin(self,d):
        self.m.part='corner return and crown'
        # The back row meets the exact end ring of the body. The inside of
        # that join is left open, avoiding a flat cap showing through glass.
        mat={'115':'cream','215':'white','E257500':'yellow','Metro05':'trim',
            'E1310':'white','E1311000':'skystripe','E231s':'metal','E2310':'trim',
            'E231900':'white','Metro15000':'skystripe'}.get(self.key,d['frame'])
        def breadth(z):
            for (y0,z0),(y1,z1) in zip(self.cs,self.cs[1:]):
                if z<=z1:return y0+(y1-y0)*(z-z0)/(z1-z0)
            return 0.
        def fore(z):
            w=breadth(z)
            return max(0.,w-min(self.radius,w*.18))
        def arc(z,t,s):
            h=breadth(z);w=fore(z)
            x0=self.half-self.back
            x1=self.point(w,z)[0]
            return (x0+(x1-x0)*sin(pi*t*.5),s*(w+(h-w)*cos(pi*t*.5)),z)
        heights=set(z for y,z in self.cs)
        heights.update(z for z in SECTIONS[self.key][3][::2] if self.cs[0][1]<z<self.cs[-1][1])
        for z in [1.12,1.335,1.462,1.752,1.847,1.901,2.114,2.476,2.839,3.19,3.321,3.46]:
            if min(abs(z-t) for t in heights)>.006:heights.add(z)
        heights=sorted(heights)
        steps=(10,6,3)[self.lod]
        for bot,top in zip(heights,heights[1:]):
            mid=(bot+top)/2
            color=mat
            if self.key=='115':color='navy' if mid<1.901 or mid>3.321 else 'cream'
            if self.key=='215' and mid<1.12:color='trim'
            if self.key.startswith('E131') and mid<=1.12:color='undercar'
            # A continuous wide visor on the refurbished 07 wraps well
            # around both corners. Keep the circular shoulder below it.
            for s in (-1,1):
                for i in range(steps):
                    a=i/steps;b=(i+1)/steps
                    pts=[arc(bot,a,s),arc(bot,b,s),arc(top,b,s),arc(top,a,s)]
                    key=color
                    if self.key=='Metro07' and 1.901<mid<3.321 and i>=steps//3:key='cabglass'
                    self.m.face(pts if s<0 else pts[::-1],key,smooth=True)
            self.strip(-fore(bot),fore(bot),bot,-fore(top),fore(top),top,color,0.)
        bot=self.cs[0][1]
        deck=[arc(bot,i/steps,-1) for i in range(steps+1)]
        deck.extend([arc(bot,i/steps,1) for i in range(steps,-1,-1)])
        self.m.face(deck[::-1],'undercar')

    def strip(self,l0,r0,z0,l1,r1,z1,mat,d):
        # Increase tessellation on wide bands. Arbitrary skewed ends survive
        # all LODs, especially the diagonal lamp pockets.
        count=max(1,round(max(r0-l0,r1-l1)*(6,3,1.7)[self.lod]))
        for i in range(count):
            a=i/count;b=(i+1)/count
            p=[self.point(l0+(r0-l0)*a,z0,d),self.point(l0+(r0-l0)*b,z0,d),
               self.point(l1+(r1-l1)*b,z1,d),self.point(l1+(r1-l1)*a,z1,d)]
            if abs(l1-r1)<1e-6:p.pop()
            if abs(l0-r0)<1e-6:p.pop(0)
            if len(p)>=3:self.m.face(p,mat,smooth=True)

    def panel(self,y,z,width,height,mat,depth=.02,r=.018):
        radius=min(r,width*.48,height*.48)
        h=height/2;w=width/2
        edges={-h,h}
        if radius>=.002:
            n=(6,3,1)[self.lod]
            edges.update(s*(h-radius*(1-cos(pi*i/(2*n)))) for i in range(1,n+1) for s in (-1,1))
        if height>.16:
            edges.update(t-z for t in SECTIONS[self.key][3][::2] if -h+.005<t-z<h-.005)
            n=max(1,round(height*(6,3.5,2.)[self.lod]))
            edges.update(-h+height*i/n for i in range(1,n))
        lo=-h;left=w-radius
        for hi in sorted(edges)[1:]:
            if hi-lo<.0001: continue
            v=max(0.,radius-h+abs(hi))
            right=w-radius+sqrt(max(0.,radius*radius-v*v))
            self.strip(y-left,y+left,z+lo,y-right,y+right,z+hi,mat,depth)
            lo=hi;left=right

    def rod(self,a,b,d,rad,mat):
        self.m.rod(self.point(*a,d),self.point(*b,d),rad,mat,7 if self.fine else 5)

    def pane(self,left,right,lo,hi,depth=.055,rad=.069):
        y=(left+right)/2;z=(lo+hi)/2;w=right-left;h=hi-lo
        if w<.13:return
        p=self.panel
        p(y,z,w,h,'rubber',depth,rad)
        p(y,z,w-.063,h-.065,'cabglass',depth+.008,max(.009,rad-.022))
        if self.near:
            p(y,lo+.131,w-.079,.111,'darkglass',depth+.016,.011)
            p(y,hi-.126,w-.092,.109,'glass',depth+.019,.013)
        if self.fine:
            p(y,lo+.054,w-.123,.019,'frame',depth+.022,.0)
            if w>.81:
                p(y+w*.155,hi-.229,.59*w,.023,'frame',depth+.023,.003)
                p(y-.229*w,(lo+hi)/2,.021,h-.079,'darkglass',depth+.024,.006)

    def wiper(self,y,z,d=.114):
        if not self.near:return
        s=1 if y>0 else -1
        self.rod((y,z),(y-s*.194,z+.272),d,.013,'frame')
        self.rod((y+s*.053,z+.051),(y-s*.382,z+.551),d+.011,.012,'ink')
        if self.fine:
            self.rod((y-s*.033,z),(y-s*.216,z+.278),d+.004,.006,'rubber')
            self.rod((y-s*.227,z+.278),(y-s*.187,z+.297),d+.014,.012,'metal')

    def lens(self,y,z,r,tail=False,d=.097):
        on=tail!=self.lead
        # Nested cups, not luminous red headlights on the trailing cab.
        for i,(k,mat) in enumerate(((1.28,'ink'),(1.135,'trim'),(.99,'frame'),(.842,
                ('red' if tail else 'led') if on else ('wine' if tail else 'darkglass')))):
            if self.lod==2 and i in (1,2):continue
            self.panel(y,z,r*k*2,r*k*2,mat,d+i*.006,r*k)
        if self.fine and on:
            self.panel(y,z+r*.155,1.03*r,.444*r,'red' if tail else 'lamp',d+.022,r*.23)
            for t in (-1,1):
                self.rod((y+t*.306*r,z-.612*r),(y+t*.306*r,z+.601*r),d+.024,.002,'frame' if tail else 'amber')

    def sign(self,title,y,z,w,h,d=.11):
        self.panel(y,z,w,h,'display',d,.023)
        if self.fine:
            word(title,y,z,w-.054,h-.052,lambda a,b,u,v:self.panel(a,b,u,v,'lamp',d+.006,0.))
        elif self.near:
            n=len(title)
            for i in range(n):
                self.panel(y+w*((i+.5)/n-.5),z,.61*w/n,h*.41,'trim',d+.004,.005)

    def gate(self,center,width,base,high,mat,lowglass,topglass,depth=.132):
        p=self.panel
        height=high-base;z=.5*(base+high)
        self.m.part='emergency door and glass'
        p(center,z,width+.079,height+.043,'rubber',depth,.072)
        p(center,z,width,height,mat,depth+.011,.055)
        self.pane(center-.5*width+.049,center+.5*width-.049,lowglass,topglass,depth+.024,.059)
        if self.near:
            p(center-.3*width,lowglass-.121,.106,.032,'alloy',depth+.039,.009)
            p(center,base+.069,.807*width,.026,'trim',depth+.032)
            for s in (-1,1):
                p(center+s*(width*.5-.019),z,.016,height-.062,'frame',depth+.019,.004)
                if self.fine:
                    for t in (.136,.763):
                        p(center+s*.5*width,base+t*height,.033,.082,'alloy',depth+.029,.004)

    def e231(self,d):
        suburban=self.key=='E231s'
        proto=self.key=='E231900'
        p=self.panel
        self.m.part='suburban high beam brow' if suburban else 'commuter windscreen and lamp tray'
        w=2.554 if not proto else 2.516
        p(0,2.544,w,1.841,'ink',.031,.196)
        self.pane(-w*.486,w*.486,1.954,3.457,.039,.144)
        p(0,3.193,w-.092,.363,'darkglass',.078,.073)
        p(0,2.989,w-.127,.021,'frame',.083)
        p(0,1.911,w-.091,.158,'ink',.078,.024)
        if suburban:
            p(0,1.527,2.525,.273,'green',.072,.021)
            p(0,1.722,2.525,.121,'orange',.073,.016)
            p(0,1.323,2.408,.076,'frame',.045,.014)
            self.sign('普通',-.432,3.22,.381,.178,.102)
            self.sign('東京',.192,3.22,.653,.19,.102)
        else:
            p(0,1.684,2.502,.295,'yellow',.079,.019)
            p(0,1.368,2.406,.247,'ink',.064,.048)
            p(0,1.511,2.483,.034,'trim',.071,.009)
            self.sign('三鷹',.285,3.219,.902,.189,.103)
            self.sign('07',-.811,3.215,.381,.139,.104)
        for s in (-1,1):
            if suburban:
                p(s*.968,3.212,.472,.23,'frame',.089,.076)
                self.lens(s*.901,3.219,.087)
                self.lens(s*1.082,3.219,.061,True)
            else:
                self.lens(s*(.706 if proto else .739),1.364,.077)
                self.lens(s*(.921 if proto else .948),1.364,.051,True)
            self.wiper(s*.787,1.954)
            if self.near:
                p(s*1.228,2.621,.017,1.156,'frame',.088,.006)
                p(s*.894,2.103,.529,.074,'darkglass',.082)
        if self.fine:
            p(-.917,2.784,.265,.127,'navy',.089)
            self.sign('21' if suburban else '42',-.917,2.784,.245,.112,.095)

    def jnr(self):
        p=self.panel
        self.m.part='115 formed passenger end'
        for s in (-1,1):
            left=.432;right=1.291
            self.pane(*sorted((s*left,s*right)),2.429,3.122,.041,.062)
            for i in range(9):
                u=i/9;v=(i+1)/9
                def edge(f):return .435+.578*(1-(1-f)**1.65)
                l,r=sorted((s*edge(u),s*.427))
                a,b=sorted((s*edge(v),s*.427))
                self.strip(l,r,1.313+u*.588,a,b,1.313+v*.588,'cream',.024)
            self.wiper(s*.951,2.408)
            self.lens(s*1.051,2.119,.116,False,.087)
            self.lens(s*1.037,1.614,.073,True,.084)
            # Vented shroud beside the tail lamp, unlit in both directions.
            p(s*.666,1.41,.229,.229,'cream',.095,.114)
            p(s*.666,1.41,.185,.185,'rubber',.099,.091)
            if self.near:
                for j in range(-3,4):
                    h=sqrt(.091**2-(j*.024)**2)
                    p(s*.666+j*.024,1.41,.014,2*h,'cream',.108,.004)
                self.rod((s*.61,2.343),(s*1.213,2.343),.063,.011,'cream')
                for j in range(3):p(s*.924,1.121+j*.055,.644,.025,'frame',.055,.004)
        self.gate(0.,.797,1.178,3.158,'cream',2.392,3.106,.106)
        p(0,3.317,.727,.251,'cream',.104,.067)
        self.sign('普通',0,3.316,.649,.184,.113)

    def dd(self):
        p=self.panel
        self.m.part='high liner brow'
        p(0,3.161,2.486,1.187,'ink',.035,.214)
        for s in (-1,1):
            self.pane(*sorted((s*.366,s*1.207)),2.59,3.673,.057,.126)
            p(s*.862,2.529,.529,.018,'metal',.048)
            self.wiper(s*.883,2.606)
            if self.near:
                p(s*.816,1.96,.417,.024,'frame',.045,.008)
                p(s*.812,1.14,.718,.018,'alloy',.047)
        p(0,2.024,.681,1.739,'rubber',.079,.079)
        p(0,2.024,.646,1.713,'wine',.091,.069)
        p(0,3.025,.682,.258,'darkglass',.056,.02)
        self.sign('東京',0,3.055,.596,.197,.105)
        p(0,3.399,.721,.262,'rubber',.061,.052)
        for i in (-1,0,1):
            self.lens(i*.216,3.413,.081,False,.095)
        if not self.lead:
            for s in (-1,1):self.lens(s*.511,3.386,.061,True,.114)
        if self.fine:
            p(0.,1.715,.013,.915,'frame',.109,.003)
            p(.131,2.639,.221,.015,'trim',.108,.004)

    def boso(self):
        p=self.panel
        self.m.part='express swept lamp triangles'
        p(0,2.201,2.47,1.931,'white',.044,.183)
        p(0,2.947,2.521,.852,'ink',.053,.17)
        p(0,3.457,.331,.111,'ink',.041,.053)
        for s in (-1,1):
            self.pane(*sorted((s*.477,s*1.22)),2.564,3.322,.077,.087)
            self.wiper(s*.961,2.536)
            a,b=sorted((s*.515,s*1.217))
            l,r=sorted((s*1.161,s*1.217))
            self.strip(a,b,1.264,l,r,1.979,'ink',.082)
            self.lens(s*1.049,1.613,.086)
            self.lens(s*.887,1.437,.064)
            self.lens(s*.632,1.457,.058,True)
            p(s*.826,2.131,.385,.029,'frame',.075)
        self.gate(0,.771,1.092,3.349,'alloy',1.991,3.208,.119)
        self.sign('千葉',0,1.667,.504,.297,.173)
        p(0,1.394,.425,.187,'glass',.17,.011)
        for s in (-1,1):
            p(.476*s,2.205,.107,1.86,'darkglass',.145,.023)
            p(.475*s,2.221,.055,1.873,'trim',.164,.021)
            if self.near:
                for i in range(7):
                    p(.475*s,1.477+.238*i,.082,.018,'frame',.176,.004)

    def metro(self):
        p=self.panel
        old=self.key=='Metro5000'
        front07=self.key=='Metro07'
        wide=self.key=='Metro15000'
        self.m.part='transit window surround'
        if old:
            p(0,1.644,2.498,.277,'skystripe',.034)
            self.gate(0.,.648,1.111,3.187,'alloy',2.029,2.97,.088)
            self.sign('各駅',0,3.285,.638,.17,.107)
            for s in (-1,1):
                self.pane(*sorted((s*.436,s*1.216)),2.187,3.053,.058,.048)
                self.wiper(s*.957,2.189)
                self.lens(s*1.036,1.938,.106)
                self.lens(s*1.05,1.422,.061,True)
            return
        # A narrow non-driver window, offset evacuation door, and large
        # driver pane. The 05-143 lamp housings are diagonal, unlike 07.
        mid=-.364 if not wide else -.413
        out=1.236 if wide else 1.259
        base=1.503 if wide else 1.954 if front07 else 1.883
        height=3.418-base
        p(0,base+height/2,2*out+.02,height,'ink',.039,.161)
        self.pane(-out+.029,mid-.346,base+.082 if not wide else 1.971,3.354,.074,.067)
        self.pane(mid+.335,out-.022,base+.052 if not wide else 1.922,3.377,.063,.093)
        self.gate(mid,.59,1.128,3.401,'ink' if wide else 'alloy',1.918 if wide else 1.971,3.335,.086)
        self.sign('三鷹',.533,3.155,.853,.176,.135)
        self.sign('97',-.971,3.15,.291,.159,.133)
        self.wiper(.771,2.031,.138)
        self.wiper(-.946,2.058,.143)
        if wide:
            p(0,1.569,2.436,.294,'ink',.144,.037)
            p(0,1.382,2.349,.071,'skystripe',.151,.006)
            p(0,1.453,2.361,.046,'blue',.152,.006)
            for s in (-1,1):
                p(s*.918,1.644,.472,.246,'metal',.153,.118)
                self.lens(s*.836,1.643,.075,False,.162)
                self.lens(s*1.023,1.646,.066,True,.164)
        elif front07:
            p(0,1.697,2.462,.21,'skystripe',.137,.021)
            p(0,1.554,2.445,.068,'blue',.139)
            for s in (-1,1):
                self.lens(s*.862,1.614,.091,False,.161)
                self.lens(s*1.096,1.614,.083,True,.161)
        else:
            p(0,1.631,1.299,.224,'skystripe',.144)
            p(0,1.781,1.281,.025,'white',.146)
            p(0,1.828,1.275,.063,'blue',.147)
            for s in (-1,1):
                for j in range(6):
                    a=.621+.105*j;b=a+.105
                    l,r=sorted((s*a,s*b))
                    lo=1.503+.55*(a-.621)
                    self.strip(l,r,lo,l,r,lo+.418,'frame',.131)
                    # A continuous aluminium diagonal over the dark recess.
                    self.rod((s*a,lo+.376),(s*b,lo+.434),.146,.025,'trim')
                self.lens(s*.854,1.788,.089,False,.153)
                self.lens(s*1.132,1.957,.069,True,.155)

    def rapid(self):
        # Keikyu 1000, aluminium batch: one black glass over a white waist, the
        # passage door marked only by its seams, lamps in the top corners and
        # flat marker lamps in the red below the waist.
        p=self.panel
        self.m.part='Keikyu white cheek and red sill'
        p(0,2.763,2.473,1.386,'ink',.028,.182)
        p(0,1.875,2.473,.352,'white',.034,.012)
        self.pane(-1.196,-.424,2.121,3.062,.073,.057)
        self.pane(-.366,1.196,2.121,3.062,.067,.057)
        for y in (-1.204,-.395):p(y,2.219,.017,2.153,'frame',.082,.004)
        p(-.80,1.142,.826,.017,'frame',.082,.004)
        self.sign('普通',-.219,3.241,.341,.167,.095)
        self.sign('横浜',.398,3.241,.604,.167,.098)
        self.sign('97',-.733,3.241,.281,.147,.095)
        self.wiper(.918,2.152,.126)
        self.wiper(-.731,2.152,.126)
        if self.fine:
            word('1000',.765,1.877,.70,.205,lambda a,b,u,v:p(a,b,u,v,'ink',.043,0.))
            word('469',-.745,1.862,.29,.111,lambda a,b,u,v:p(a,b,u,v,'ink',.043,0.))
        for s in (-1,1):
            self.lens(s*1.045,3.243,.086,False,.098)
            p(s*.846,1.474,.386,.158,'ink',.045,.077)
            self.lens(s*.917,1.474,.049,True,.058)
            self.lens(s*.775,1.474,.045,False,.058)

    def local(self):
        # E131: one black face down to the sill, the passage in the middle with
        # the destination over it, lamps behind the head of the glass and a
        # slanted field of dots on each side below the waist.
        p=self.panel
        boso=self.key=='E1310'
        rim='white' if boso else 'skystripe'
        self.m.part='local service curved frame'
        w=1.262
        p(0,2.372,w*2,2.236,'ink',.041,.129)
        for s in (-1,1):
            self.pane(*sorted((s*.392,s*(w-.035))),2.032,3.424,.062,.085)
            p(s*.812,1.141,.905,.226,rim,.052,.021)
        self.gate(0,.612,1.052,3.196,'ink',2.093,3.026,.103)
        p(0,3.336,.742,.243,'ink',.108,.031)
        self.sign('普通' if boso else '各駅停車',0,3.336,.584,.186,.121)
        for s in (-1,1):
            self.wiper(s*.905,2.043,.124)
            p(s*.918,3.243,.372,.196,'ink',.079,.045)
            self.lens(s*.842,3.256,.046,False,.089)
            self.lens(s*.946,3.256,.046,False,.089)
            self.lens(s*1.043,3.219,.041,True,.089)
            if not self.near:
                p(s*.812,1.692,.62,.147,'skyblue' if boso else 'yellow',.055)
                p(s*.758,1.528,.60,.147,'yellow' if boso else 'orange',.055)
                continue
            rows=((1.17,'yyyy'),(1.11,'bbbby'),(1.18,'bbbby'),(1.12,'bbbby')) if boso else \
                 ((1.15,'yyyyy'),(1.08,'yyyyy'),(1.01,'rryyy'),(.94,'rryy'))
            for j,(outer,row) in enumerate(rows):
                for i,c in enumerate(row):
                    p(s*(outer-.139*i if boso else outer-.128*i),1.768-.092*j,.078,.078,
                      {'y':'yellow','b':'skyblue','r':'wine'}[c],.057,.0375)
        if boso and self.near:
            for s in (-1,1):p(s*.372,2.12,.062,2.13,'trim',.128,.02)
            p(0,3.203,.806,.062,'trim',.128,.02)

    def apron(self):
        from fittings import coupler
        self.m.part='open pilot and draft pocket'
        express=self.key=='E257500'
        slab=self.key in ('115','Metro5000','Keikyu1000')
        skirt='yellow' if express else 'frame' if slab else 'white' if self.key in ('215','Metro15000') else 'undercar' if self.key.startswith('E131') else 'alloy'
        deep=self.key in ('215','Metro05','Metro15000','E1310','E1311000')
        base=.283 if deep else .372
        inner=.382 if express else .479
        breadth=self.w-.197
        x=self.half-self.inset(1.204)-.107
        def point(y,z,sg,dx=0):
            return (x+dx-.118*(y/breadth)**3-(.146 if deep else .082)*(1.05-z),sg*y,z)
        if not slab:
            self.m.box(x-.119,0,base+.095,.343,2*inner+.192,.19,skirt if not express else 'ink',.827)
        else:
            self.m.box(x-.143,0,base+.082,.296,2*inner+.19,.166,skirt,.758)
        for s in (-1,1):
            run=[(inner-.052,base),(breadth-.066,base),(breadth,base+.053),
                 (breadth+.026,1.043),(breadth-.17,1.043),
                 (inner+(.188 if deep else .076),1.041),(inner,.551),(inner-.052,.503)]
            edge=[point(y,z,s) for y,z in run]
            outline=edge if s>0 else edge[::-1]
            # Triangulate the lip so the coupler aperture stays fully open.
            for a,b,c in ((0,1,7),(7,1,6),(1,2,6),(6,2,5),(5,2,4),(4,2,3)):
                self.m.face([edge[i] for i in ((a,b,c) if s>0 else (c,b,a))],skirt)
            backing=[(u-.437,v,z) for u,v,z in outline]
            for j in range(len(outline)):
                self.m.face([backing[j-1],backing[j],outline[j],outline[j-1]],skirt,ao=.76)
            if self.near:
                self.m.rod((x-.544,s*.716,1.09),(x-.125,s*.661,.496),.036,'undercar',6)
                if s==-1 and self.key in ('215','Metro15000','E1310','E1311000'):
                    for j in range(4 if self.key=='215' else 2):
                        z=.788-.056*j
                        self.rod_at_skirt(point,s,z)
        coupler(self.m,self.half,front=True)

    def rod_at_skirt(self,point,s,z):
        self.m.rod(point(.806,z,s,.032),point(1.051,z,s,.032),.014,'rubber',6)
