"""Kanagawa cab geometry for the local Beta1 build.

Stations have no route or station numbers. The small windscreen cards represent
train operations, not station identifiers. All meshes are hand-built in metres.
The four photographic views are visual references, not orthographic drawings.
The same loft is used at all distances with fewer crown and fillet segments.
"""
from math import pi, sin, cos, sqrt
from saikyo import TINT, blend, rounded, ring, lettering, PROFILE, wind
import east_sections

TINT.update({
    'frost': ('white',(.94,.986,1.)), 'snow': ('white',(.78,.84,.93)),
    'softGrey': ('trim',(.737,.80,.93)), 'casting': ('alloy',(.47,.52,.62)),
    'silverFace': ('trim',(.84,.866,.93)), 'silverLip': ('trim',(.986,.991,1.)),
    'flatRoof': ('alloy',(.622,.661,.709)), 'blackBand': ('ink',(.65,.595,.54)),
    'blackBrow': ('cabglass',(.42,.305,.332)), 'windowHead': ('glass',(.533,.435,.412)),
    'screenLow': ('glass',(.374,.322,.327)), 'screenUpper': ('glass',(.741,.616,.569)),
    'screenMid': ('glass',(.608,.49,.466)), 'greyScreen': ('white',(.168,.196,.217)),
    'greyLight': ('white',(.244,.27,.291)), 'greyEdge': ('metal',(.088,.109,.149)),
    'darkCab': ('darkglass',(.377,.318,.38)), 'fogSilver': ('trim',(.481,.547,.66)),
    'lightSmoke': ('alloy',(.148,.187,.232)), 'chalk': ('white',(.677,.75,.818)),
    'hamaLight': ('white',(.486,.907,.109)), 'hamaDark': ('turq',(.026,.738,.442)),
    'hamaCab': ('white',(.365,.686,.052)), 'hamaGreen': ('turq',(.035,.436,.265)),
    'hamaUpper': ('white',(.389,.692,.09)), 'shellGrey': ('trim',(.408,.438,.496)),
    'blue0': ('skystripe',(.158,.566,.864)), 'blue500': ('skystripe',(.521,.772,.907)),
    'labelGlass': ('glass',(.611,.664,.755)), 'pinkLabel': ('white',(.53,.082,.24)),
    'greenLabel': ('white',(.152,.477,.132)), 'orangeLED': ('amber',(.995,.464,.167)),
    'tungsten': ('led',(.691,.397,.164)), 'headlight': ('lamp',(1.,.802,.502)),
    'reflector': ('trim',(.791,.749,.623)), 'smokeBezel': ('metal',(.245,.257,.297)),
    'hamaGlass': ('glass',(.568,.587,.634)),
    'redLens': ('wine',(.447,.713,.84)), 'violet': ('navy',(.743,.593,.96)),
    'dirtySilver': ('metal',(.389,.44,.524)), 'pilotCharcoal': ('frame',(.312,.386,.492)),
    'ribLight':('trim',(.925,.967,1.)), 'ribDark':('alloy',(.44,.48,.55)),
    'coolGlass':('glass',(.436,.549,.626)), 'tintedGlass':('darkglass',(.91,.848,.933)),
    'windowGlimmer':('metal',(.137,.189,.202)), 'reflectionLow':('frame',(.142,.188,.241)),
    'signWhite':('lamp',(.742,.805,.948)), 'smokedRose':('glass',(.901,.506,.513)),
})
# Bitmap characters are used only for the near LOD. These are original 3x5
# letters for the small Roman subline and 11x11 Japanese sign additions.
ALPHABET={
    'A':'25755','B':'65656','C':'34443','D':'65556','E':'74647','F':'74644',
    'G':'34553','H':'55755','I':'72227','J':'11152','K':'55655','L':'44447',
    'M':'57755','N':'57775','O':'25552','P':'65644','R':'65655','S':'34216',
    'T':'72222','U':'55552','Y':'55222','Z':'71247',' ':'00000',
}
KANA={
    # Small original LED patterns, independent of the station signage.
    '千':('00000000110','00001111000','01111000000','00000100000','00000100000','11111111111','00000100000','00000100000','00000100000','00000100000','00000100000'),
    '葉':('00010001000','11111111111','00110001000','11111111111','00101001000','00101111000','00111111110','00000100000','11111111111','00110101100','11000100011'),
    '外':('00100001000','00100001000','01111001000','01001001100','10101001010','00101001001','00010001000','00010001000','00100001000','01000001000','10000001000'),
    '房':('00001100000','01111111110','01000000010','01111111110','01000100000','01111111111','01001000000','01001111100','01001000100','10010000100','10100001100'),
    '普':('00100000100','01111111110','00001010000','00101010100','00001010000','11111111111','00111111100','00100000100','00111111100','00100000100','00111111100'),
    '通':('10001111110','01000001000','00000110000','00011111110','11010010010','01011111110','01010010010','01011111110','01010010010','01010010110','10111111111'),
    '三':('00000000000','01111111110','00000000000','00000000000','00000000000','00111111100','00000000000','00000000000','00000000000','11111111111','00000000000'),
    '鷹':('00000100000','01111111111','01010010010','01110111111','01011100100','01010111111','01010010000','01001111110','01001111111','10000000001','10101010101'),
    '桜':('00100010001','00101010101','00100100010','11111001000','00100010000','01101111111',
          '01111010010','10100100100','10100011000','00100100100','00111000011'),
    '木':('00000100000','00000100000','00000100000','11111111111','00001110000','00010101000',
          '00100100100','01000100010','10000100001','00000100000','00000100000'),
    '町':('00000000000','11111011111','10101000100','10101000100','10101000100','11111000100',
          '10101000100','10101000100','11111000100','10000000100','00000001100'),
}
def glyph(c):
    if c in KANA:return 11,[int(row[::-1],2) for row in KANA[c]]
    if c in ALPHABET:return 3,[int(f'{int(row):03b}'[::-1],2) for row in ALPHABET[c]]
    return lettering()[c]

def word(text,y,z,w,h,put):
    step=w/len(text)
    for j,c in enumerate(text):
        cols,rows=glyph(c)
        dx=step*(.806 if cols<=3 else .86)/cols
        for n,bits in enumerate(rows):
            k=0
            while k<cols:
                if not bits & (1<<k):
                    k+=1
                    continue
                first=k
                k+=1
                while k<cols and bits & (1<<k):k+=1
                cy=y-w*.5+step*(j+.5)+(k+first-cols)*dx*.5
                put(cy,z+h*(.5-(n+.5)/len(rows)),dx*(k-first)*.968,h/len(rows)*.969)

class Cab:
    def __init__(self,m):
        self.m=m
        self.old=m.code=='205Y'
        self.wide=m.code=='209500K'
        self.e=m.code=='E2336000'
        self.n=[16,10,6][m.lod]
        self.segs=[6,3,2][m.lod]
        self.diameter=[20,12,8][m.lod]

    def p(self,y,z,d=0.):
        if self.e:
            return wind(y,z,d)
        if self.old:
            x=east_sections.y205(z)+east_sections.y205_delta-.041*(y/1.4)**2
        else:
            shape=east_sections.k500 if self.wide else east_sections.k209
            x=shape(z)-.029*(abs(y)/1.3)**2-.026*(abs(y)/1.3)**8
        return (x+d,y,z)

    def strip(self,a,b,l1,r1,l2,r2,k,d=.0,ao=1.,n=None):
        if n is None:n=max(1,round(max(r1-l1,r2-l2)/2.6*self.n))
        for j in range(n):
            i=j/n
            q=(j+1)/n
            pts=[self.p(l1+(r1-l1)*i,a,d),self.p(l1+(r1-l1)*q,a,d),
                 self.p(l2+(r2-l2)*q,b,d),self.p(l2+(r2-l2)*i,b,d)]
            self.m.q(pts,k,ao,True)

    def panel(self,y,z,w,h,k,d=.012,r=0.,ao=1.):
        # Bands are split across the curved shell, including the lower corners.
        if w<.43 and h<.41:
            self.m.q([self.p(y+a,z+b,d) for a,b in rounded(w,h,r,self.segs)],k,ao)
            return
        rr=min(r,.49*w,.49*h)
        half=w*.5
        z0=z-h*.5
        z1=z+h*.5
        levels={z0,z1}
        if rr>0:
            for j in range(1,self.segs+1):
                ds=rr*(1-cos(.5*pi*j/self.segs))
                levels.update([z0+ds,z1-ds])
        for j in range(1,max(1,round(h/.24))):
            levels.add(z0+h*j/round(h/.24))
        def span(v):
            t=max(0.,rr-min(v-z0,z1-v))
            return half-rr+sqrt(max(0,rr*rr-t*t))
        levels=sorted(levels)
        for a,b in zip(levels,levels[1:]):
            l,u=span(a),span(b)
            self.strip(a,b,y-l,y+l,y-u,y+u,k,d,ao)

    def text(self,msg,y,z,w,h,k,d):
        if self.m.fine:
            word(msg,y,z,w,h,lambda cy,cz,ww,hh:self.panel(cy,cz,ww,hh,k,d))

    def rod(self,a,b,r,k,d=.046):
        self.m.rod(self.p(*a,d),self.p(*b,d),r,k,6 if self.m.fine else 4)

    def lens(self,y,z,r,d,on,mat='tungsten',housing='silverLip',tail=False):
        n=self.diameter
        def loop(radius,depth):
            return [self.p(y+radius*cos(i*2*pi/n),z+radius*sin(i*2*pi/n),depth) for i in range(n)]
        front=loop(.81*r,d+.019)
        if self.m.near:
            parts=[(r*1.076,d-.016,'gasket'),(r*1.034,d+.008,'dirtySilver'),
                   (.951*r,d+.021,housing),(.831*r,d+.02,'polish'),(.806*r,d+.016,'darkCab')]
            a=loop(r*1.11,d-.027)
            for radius,depth,k in parts:
                b=loop(radius,depth)
                ring(self.m,a,b,k,.926,True)
                a=b
        self.m.q(front,mat if on else 'redLens' if tail else 'windowHead')
        if self.m.fine:
            if on:self.m.q(loop((.496 if not tail else .607)*r,d+.022),'red' if tail else 'headlight')
            self.panel(y-r*.197,z+r*.385,r*.692,r*.132,'signWhite' if on and not tail else 'fogSilver',d+.024,r*.056)
            if not on:self.panel(y+r*.191,z-r*.323,r*.673,r*.106,'darkCab',d+.025,r*.046)

    def fairing(self,side):
        # Match each section of the stainless bodyside exactly, then sweep
        # the shoulder round the corner to the face with a smooth tangent.
        m=self.m
        back=tuple((z,w) for w,z in side)
        bottom,top=back[0][0],back[-1][0]
        rear_x=m.b if self.e else m.edge
        if self.e:
            main=((.991,1.075),(1.441,1.111),(1.807,1.139),(2.273,1.192),
                  (2.981,1.282),(3.236,1.303),(3.309,1.272),(3.344,1.213),
                  (3.394,1.056),(3.461,.805),(3.496,.545),(3.52,.179),(3.527,.001),(3.621,.001))
            extra=(1.055,1.117,1.141,1.251,1.273,1.425,1.441,1.574,1.807,1.85,2.052,2.327,
                   2.644,2.864,3.017,3.085,3.206,3.321,3.411)
        else:
            landing=1.373 if self.wide else (1.315 if self.old else 1.282)
            main=((.988,landing-.079),(1.12,landing-.013),(1.42,landing),(2.944,landing),
                  (3.176,landing-.006),(3.291,landing-.018),(3.368,landing-.044),
                  (3.438,landing-.103),(3.51,landing-.23),(3.561,landing-.494),(3.608,.324),(3.622,.001))
            extra=(1.049,1.098,1.162,1.253,1.325,1.445,1.526,1.554,1.596,1.723,1.832,1.874,1.969,
                   2.063,2.319,2.683,2.902,3.137,3.224,3.31,3.403,3.478)
        heights=sorted(set([z for z,_ in back+main]+list(extra)))
        heights=[z for z in heights if bottom<=z<=top]
        def rim(z):
            return min(blend(main,z),max(.0005,blend(back,z)-.004))
        def edge(z,t,s):
            rear=blend(back,z)
            bound=rim(z)
            delta=rear-bound
            front_x=self.p(bound,z)[0]
            b=1-t
            return (rear_x*b*b*b+3*b*b*t*(rear_x+.697*(front_x-rear_x))+
                    3*b*t*t*(front_x-.074*delta)+front_x*t*t*t,
                    s*(rear*b*b*b+3*rear*b*b*t+3*(bound+.581*delta)*b*t*t+bound*t*t*t),z)
        for a,b in zip(heights,heights[1:]):
            mid=(a+b)/2
            if self.e:
                if mid<1.441:
                    key=('pilotCharcoal' if mid<1.055 else 'dirtySilver' if mid<1.117 else 'silverLip' if mid<1.141
                         else 'casting' if mid<1.251 else 'polish' if mid<1.273 else 'mullion' if mid<1.425 else 'seam')
                    center=key
                else:
                    key='frost' if mid<3.394 else 'flatRoof'
                    center='hamaGreen' if mid<1.574 else 'hamaCab' if mid<1.807 else 'blackBand' if mid<3.527 else 'flatRoof'
            else:
                key='silverFace' if self.old else 'front209' if not self.wide else 'frost'
                if mid<1.049:key='dirtySilver' if self.old else 'snow'
                if self.wide and 1.526<=mid<1.832:key='blue500'
                if self.old and 1.098<=mid<1.162:key='shellGrey'
                center=key
            m.part='formed cab face and sill'
            self.strip(a,b,-rim(a),rim(a),-rim(b),rim(b),center,n=self.n)
            for s in (-1,1):
                m.part='moulded side return' if not self.old else 'brushed corner posts'
                count=self.segs+1
                for j in range(count):
                    t=j/count
                    u=(j+1)/count
                    pts=[edge(a,t,s),edge(a,u,s),edge(b,u,s),edge(b,t,s)]
                    m.q(pts[::-1] if s>0 else pts,key,1.,True)
                if m.near and b<3.393:
                    line=[(rear_x+dx,s*(blend(back,z)+.002),z) for dx,z in ((-.006,a),(.004,a),(.004,b),(-.006,b))]
                    m.q(line[::-1] if s>0 else line,'seam',.771)
        m.part='lower cab return'
        m.q([(rear_x,side[0][0],bottom),self.p(rim(bottom),bottom),self.p(-rim(bottom),bottom),(rear_x,-side[0][0],bottom)],'pilotCharcoal')

    def arch(self,z0,z1,w,corner,crown,key,d,ao=1.,left=0.):
        top=z1-crown
        n=self.segs
        r=min(corner,.24*(top-z0))
        levels=[]
        for j in range(n+1):
            u=j*pi/(2*n)
            levels.append((z0+r*(1-cos(u)),w-r+r*sin(u)))
        for j in range(1,4):levels.append((z0+r+(top-z0-2*r)*j/4,w))
        for j in range(n+1):
            u=j*pi/(2*n)
            levels.append((top-r+r*sin(u),w-r*(1-cos(u))))
        if crown>0:
            for j in range(1,n+2):
                t=j/(n+1)
                levels.append((top+crown*(2*t-t*t),(w-r)*(1-t)+.001*t))
        for (a,wa),(b,wb) in zip(levels,levels[1:]):
            self.strip(a,b,left-wa,left+wa,left-wb,left+wb,key,d,ao)

    def blade(self,points,depth=.072):
        if not self.m.near:return
        self.m.part='windscreen wiper spindle and linkage'
        for i,(a,b) in enumerate(zip(points,points[1:])):
            self.rod(a,b,.012 if i==0 else .009,'gasket',depth)
        y,z=points[0]
        self.m.rod(self.p(y,z,depth-.023),self.p(y,z,depth+.013),.022,'casting',7)
        self.m.rod(self.p(y,z,depth+.012),self.p(y,z,depth+.02),.012,'gasket',6)

    def keihin(self):
        m=self.m
        wide=self.wide
        width=1.259 if wide else 1.228
        m.part='209 convex framed windscreen'
        self.arch(1.936 if wide else 1.254,3.528 if wide else 3.513,width,.192 if wide else .215,
                  .069 if wide else .082,'blackBand',.011)
        self.arch(1.98 if wide else 1.92,3.489,width-.032,.147,.078,'darkCab',.017)
        # The broad dark area beneath the glass is not painted blue.
        self.arch(2.127 if wide else 2.161,3.437,width-.056,.088,.093,'screenUpper',.023)
        self.panel(0,2.532,width*2-.119,.74,'screenMid',.029,.041)
        self.panel(0,2.271,width*2-.128,.209,'screenLow',.033)
        self.panel(0,2.141,width*2-.09,.111,'darkCab',.036)
        self.panel(0,3.029,width*2-.118,.218,'windowHead',.031,.017)
        self.panel(0,3.12,width*2-.111,.033,'darkCab',.037)
        if m.near:
            m.part='recessed instrument top and front blinds'
            self.panel(.509,2.291,1.235,.208,'reflectionLow',.039,.019)
            self.panel(.509,2.355,1.22,.018,'lightSmoke',.041)
            self.panel(.80,2.985,.62,.170,'windowHead',.042,.013)
            if not wide:
                self.panel(.80,3.030,.58,.060,'darkCab',.044,.012)
            self.panel(.80,2.898,.62,.010,'blackBand',.046)
            if not wide:
                self.panel(-.921,3.006,.214,.121,'violet',.041,.008)
                self.text(m.unit_label,-.918,3.009,.148,.084,'white',.047)
            self.panel(-.792,2.582,.042,.729,'windowHead',.041)
            self.panel(-.921,2.419,.24,.486,'windowHead',.038,.012,.596)
            self.panel(-1.09,2.547,.015,.701,'windowHead',.044)
            for y in (-.48,.941):
                self.panel(y,2.14,.352,.01,'lightSmoke',.045)
            for i in range(2):
                y=.246+i*.732
                self.blade([(y,2.00),(y-.106,2.075),(y-.326,2.132)],.059)
                self.rod((y-.644,2.163),(y+.092,2.122),.012,'gasket',.071)
            self.panel(0,1.992 if not wide else 2.014,1.92,.012,'windowHead',.029)
        m.part='209 route blind and run display'
        # Sizes read from head-on photographs: the blind is .61 m wide, of which
        # the two characters of the destination take .33 m.
        led=wide or m.variant=='2092000'
        if led:
            self.panel(0,3.282,.80 if wide else .70,.215,'blackBrow',.042,.02)
            for i,c in enumerate('三鷹' if m.variant=='209500' else '大宮' if wide else '千葉'):
                self.text(c,(i-.5)*.33,3.288 if wide else 3.315,.178,.138 if wide else .122,'orangeLED',.053)
            if not wide:self.text('CHIBA',0,3.208,.25,.036,'orangeLED',.053)
            self.text('38B' if wide else '03M',-.86,3.274,.27,.088,'orangeLED',.058)
            if wide:
                self.panel(-.896,3.048,.241,.138,'violet',.048,.009)
                self.text(m.unit_label,-.893,3.045,.15,.078,'notice',.053)
        else:
            self.panel(-.200,3.279,.212,.250,'blue0',.042,.012)
            self.panel(.108,3.279,.396,.250,'blackBrow',.042,.012)
            self.text('各停',-.200,3.285,.178,.082,'signWhite',.05)
            self.text('大船',.108,3.311,.335,.124,'signWhite',.05)
            self.text('OFUNA',.108,3.203,.22,.036,'signWhite',.05)
            self.panel(.84,3.262,.46,.156,'blackBrow',.043,.012)
            self.text('京浜東北線',.84,3.268,.41,.076,'signWhite',.056)
        if not m.fine:
            for s in (-1,1):
                self.panel(s*.165 if led else .108+s*.08,3.306,.12,.075,'orangeLED' if led else 'fogSilver',.052)
        if wide:
            m.part='500 full return blue belt and trapezoidal lamp well'
            self.panel(0,1.901,2.483,.042,'frost',.014)
            self.strip(1.192,1.232,-1.173,1.173,-1.219,1.219,'gasket',.018)
            self.strip(1.232,1.476,-1.219,1.219,-1.269,1.269,'blackBand',.018)
            self.panel(0,1.505,2.528,.023,'silverLip',.019)
            if m.near:self.text('JR',.93,1.70,.21,.10,'signWhite',.05)
            self.panel(0,1.181,2.292,.018,'fogSilver',.026)
        else:
            m.part='0 inset sky blue band and six door card'
            self.panel(0,1.704,2.358,.309,'blue0',.029,.024)
            self.panel(0,1.871,2.338,.016,'blackBrow',.031)
            self.panel(0,1.546,2.294,.01,'windowHead',.033)
            if m.near:self.text('JR',.98,1.704,.21,.10,'signWhite',.05)
            if m.near and m.variant=='2090K':
                # An original, small six-door notice. No operating-company mark.
                self.m.q([self.p(y,z,.038) for y,z in ((-1.002,1.597),(-.599,1.597),(-.533,1.808),(-.936,1.808))],'frost')
                self.text('6',-.866,1.702,.111,.144,'wine',.049)
                for j in range(2):self.panel(-.711+j*.018,1.676+j*.064,.158,.041,'blue0',.048)
        m.part='low beam units in separate lamp recesses'
        for s in (-1,1):
            y=s*(.759 if wide else .647 if m.variant=='209900' else .668)
            z=1.35 if wide else 1.404
            self.panel(y+s*.073,z,.414,.183,'blackBrow',.032,.034)
            self.panel(y+s*.073,z,.394,.166,'darkCab',.038,.026)
            self.panel(y,z,.186,.151,'smokeBezel' if m.front else 'windowHead',.046,.037)
            self.lens(y,z,.078,.054,m.front,'tungsten','reflector')
            self.lens(y+s*.191,z,.059,.053,not m.front,'red','blackBand',True)
            if m.fine:
                for i in (-1.,1.):self.panel(y+i*.095,z,.009,.153,'casting',.063)
        m.part='anti-climber and white nose sill'
        for s in (-1,1):
            self.panel(s*.735,1.055,1.12,.119,'front209',.051,.019)
            self.panel(s*.735,1.117,1.133,.013,'polish',.056)
            if m.near:
                self.panel(s*.695,1.105,.638,.011,'mullion',.063)
                self.panel(.988*s,1.024,.379,.032,'snow',.072)
        self.lower('snow' if wide else 'pilotCharcoal')

    def yokohama205(self):
        m=self.m
        m.part='205 rolled stainless windsill and black spandrel'
        self.arch(2.006,3.56,1.292,.098,.119,'silverLip',.01)
        self.arch(2.027,3.529,1.268,.076,.116,'blackBand',.018)
        self.panel(0,2.087,2.531,.113,'blackBand',.021)
        # Broad driving pane and narrow assistant pane, separated by a solid post.
        def windshield(lo,hi,base,material,d,edge):
            n=[20,11,6][m.lod]
            for j in range(n):
                a=lo+(hi-lo)*j/n
                b=lo+(hi-lo)*(j+1)/n
                def ends(v):
                    r=.071
                    corner=max(0,r-min(v-lo,hi-v))
                    dy=r-sqrt(max(0.,r*r-corner*corner))
                    return (base+dy,3.424-edge-.112*(v/1.21)**2-dy)
                bot,top=ends(a)
                bot2,top2=ends(b)
                for z1,z2,z3,z4,k in (
                    (bot,bot2,2.53,2.53,material),
                    (2.53,2.53,2.987,2.987,'greyLight' if material=='greyScreen' else material),
                    (2.987,2.987,top,top2,'lightSmoke' if material=='greyScreen' else material)):
                    m.q([self.p(a,z1,d),self.p(b,z2,d),self.p(b,z4,d),self.p(a,z3,d)],k,1.,True)
        for left,right in ((-1.207,-.491),(-.366,1.196)):
            windshield(left-.022,right+.022,2.382,'darkCab',.026,.0)
            windshield(left,right,2.409,'greyScreen',.032,.021)
        if m.near:
            m.part='205 cab blinds and glazing rubbers'
            self.panel(-.614,2.686,.191,.452,'greyLight',.038,.031)
            self.panel(-.704,2.632,.015,.378,'greyEdge',.041)
            self.panel(-.981,2.535,.128,.196,'fogSilver',.046,.013)
            self.panel(-.961,2.531,.095,.152,'casting',.048,.008)
            self.panel(.411,2.635,1.429,.373,'greyScreen',.036,.04)
            self.panel(.117,2.626,.021,.335,'windowHead',.04)
            self.panel(.554,2.64,.018,.322,'windowHead',.04)
            self.panel(.419,2.943,1.513,.026,'greyEdge',.039)
            self.panel(.361,2.912,1.401,.009,'dirtySilver',.041)
            self.panel(-.901,2.861,.34,.16,'hamaGreen',.042,.007)
            self.text(m.unit_label,-.922,2.859,.237,.089,'notice',.052)
            for s in (-1,1):
                y=.467+s*.384
                self.blade([(y,2.38),(y-s*.083,2.455),(y-s*.134,2.546)],.059)
                self.rod((y-s*.187,2.654),(y-s*.187,2.43),.009,'blackBand',.067)
                self.rod((y-s*.175,2.638),(y+s*.043,2.39),.01,'gasket',.07)
        m.part='205 orange indication behind cab glass'
        self.panel(-.862,3.139,.511,.218,'greyEdge',.047,.022)
        self.panel(.008,3.172,.625,.246,'greyEdge',.047,.021)
        self.text('48K',-.861,3.141,.429,.123,'orangeLED',.052)
        self.text('横浜線',.004,3.185,.546,.128,'orangeLED',.052)
        if not m.fine:
            for y in (-.86,.008):self.panel(y,3.157,.317,.065,'smokedRose',.053)
        m.part='205 stainless plaque and double green band'
        self.panel(0,1.964,2.514,.118,'silverFace',.02)
        self.panel(0,1.945,1.036,.041,'mullion',.037,.012)
        self.panel(0,1.961,1.067,.021,'polish',.049,.007)
        self.panel(0,1.75,2.521,.274,'hamaLight',.027)
        self.panel(0,1.551,2.521,.124,'hamaDark',.027)
        self.panel(0,1.478,2.52,.018,'casting',.032)
        self.panel(0,1.313,2.514,.306,'silverFace',.027)
        self.panel(0,1.155,2.506,.021,'dirtySilver',.034)
        if m.near:
            self.panel(0,2.032,2.516,.012,'silverLip',.037)
            self.panel(0,1.898,2.512,.012,'mullion',.041)
            for y in (-.468,.468):
                self.rod((y,1.962),(y,1.923),.016,'dirtySilver',.065)
        for s in (-1,1):
            m.part='205 circular top lamp and independent round marker'
            self.lens(s*.946,1.674,.113,.083,m.front,'tungsten','polish')
            self.lens(s*.946,1.343,.075,.064,not m.front,'red','silverLip',True)
            self.panel(s*.761,1.101,.967,.111,'silverFace',.041)
            self.panel(s*.777,1.165,.935,.025,'hollow',.044)
            if m.near:self.panel(s*.766,1.133,.927,.021,'polish',.051)
        self.lower('snow')

    def lower(self,paint):
        m=self.m
        m.part='exposed traction beam and equipment recess'
        m.box(9.394,0,.705,.424,2.347,.587,'hollow',.64)
        m.box(9.415,0,.437,.348,2.156,.286,'umber',.673)
        for s in (-1,1):
            m.box(9.503,s*.996,.74,.279,.179,.473,'pilotCharcoal',.721)
            m.box(9.534,s*.663,.623,.235,.314,.174,'gasket')
            if m.near:
                m.box(9.611,s*.858,.897,.119,.659,.04,'dirtySilver',.637)
                m.box(9.652,s*.871,.941,.201,.728,.031,'casting',.704)
                m.rod((9.649,s*.749,.449),(9.655,s*.749,.941),.038,'casting',6)
                m.rod((9.584,s*.578,.872),(9.713,s*.49,.573),.039,'gasket',6)
                m.box(9.646,s*.665,.473,.099,.248,.093,'frame',.71)
                m.box(9.664,s*.921,.653,.064,.055,.376,'gasket')
        m.part='single lower pilot with bevelled outer corners'
        # The 0 series has a narrow dark continuous blade. The 500 series
        # has a broad light-coloured lip. The 205 opening steps up inboard.
        base=.203 if self.old else .182 if self.wide else .168
        ztop=.464 if self.old else .521 if self.wide else .371
        edge=1.247 if self.old else 1.274 if self.wide else 1.215
        def bar(y,z,d=0.):return (9.741+d-.083*(abs(y)/edge)**4,y,z)
        columns=[(0.,base,ztop+(.079 if self.old else 0)),(.34,base,ztop+(.079 if self.old else 0)),
                 (.472,base,ztop),(.714,base,ztop),(edge-.214,base,ztop),
                 (edge-.05,base+.149,ztop),(edge,base+.22,ztop if self.wide or self.old else ztop+.038)]
        for s in (-1,1):
            for (y1,b1,t1),(y2,b2,t2) in zip(columns,columns[1:]):
                a,b=s*y1,s*y2
                plane=[bar(a,b1),bar(b,b2),bar(b,t2),bar(a,t1)]
                if s<0:plane.reverse()
                m.q(plane,paint,1.,True)
                m.q([bar(a,b1),bar(b,b2),bar(b,b2,-.141),bar(a,b1,-.141)][::s],'casting',.742)
                m.q([bar(a,t1,-.176),bar(b,t2,-.176),bar(b,t2),bar(a,t1)][::s],'dirtySilver')
            m.box(9.326,s*(edge-.051),.634,.574,.104,.483,'casting' if self.old else 'pilotCharcoal')
            if self.old:
                m.box(9.62,s*1.127,.66,.154,.214,.481,'snow',.969)
                m.box(9.659,s*.935,.482,.112,.282,.061,'snow')
            elif self.wide:
                m.box(9.586,s*1.192,.743,.132,.095,.452,'casting')
            if m.near:
                m.box(9.62,s*1.07,.829,.106,.125,.061,'dirtySilver')
                for z in (base+.066,ztop-.043):
                    m.rod(bar(s*.871,z),bar(s*.871,z,.017),.012,'casting',5)
        if m.near and self.old:
            m.part='205 flexible jumper and socket'
            # One hanging hose inside the right recess, seen on the photographed end.
            if m.front:
                pts=[(9.822,1.008,1.112),(9.862,1.011,.913),(9.852,1.017,.573),
                     (9.851,.993,.337),(9.841,.946,.253),(9.826,.88,.239),(9.813,.812,.311),
                     (9.807,.773,.508),(9.803,.738,.736)]
                for a,b in zip(pts,pts[1:]):m.rod(a,b,.027,'gasket',7)
                m.rod((9.751,1.007,1.067),(9.876,1.007,1.067),.079,'mullion',10)
                m.rod((9.859,1.007,1.067),(9.89,1.007,1.067),.056,'dirtySilver',10)
                m.rod((9.91,1.,1.054),(9.898,1.,1.054),.031,'seam',6)

    def yokohama233(self):
        m=self.m
        ys=[1.242,1.07,.86,.56,.26] if m.near else [1.09,.63]
        arch=[(w,z) for z,w in PROFILE]+[(y,3.393+.228*sqrt(1-(y/1.358)**2)) for y in ys]+[(0.,3.621)]
        self.fairing(arch)
        m.part='H series panoramic driver glazing'
        # Keep the single swept windshield continuous around the central rake.
        # Darken towards the instrument coaming and the overhead sun shade.
        width=lambda z:1.126+.109*(z-2.)
        self.strip(1.936,2.071,-width(1.936),width(1.936),-width(2.071),width(2.071),'blackBrow',.014)
        steps=[17,9,5][m.lod]
        for i in range(steps):
            a=2.071+1.02*i/steps
            b=2.071+1.02*(i+1)/steps
            t=(i+.5)/steps
            value=.41+.59*sin(pi*t*.883)**1.61
            self.strip(a,b,-width(a),width(a),-width(b),width(b),'hamaGlass',.017,value)
        if m.near:
            m.part='H series dashboard and laminated windscreen'
            self.panel(.023,2.187,2.196,.129,'screenLow',.033,.019,.83)
            self.panel(.456,2.264,1.127,.014,'greyEdge',.038,.006)
            self.panel(.461,2.278,.921,.007,'windowHead',.039)
            self.panel(-.846,2.286,.396,.016,'windowHead',.036)
            self.panel(0,2.995,2.392,.016,'greyEdge',.034)
            self.panel(-.781,2.796,.015,.341,'windowHead',.031,.007,.84)
            self.panel(.928,2.949,.337,.013,'windowHead',.032)
            self.panel(-.941,2.403,.312,.097,'blackBrow',.037,.011)
            self.text(m.unit_label,-.927,2.401,.222,.055,'dirtySilver',.049)
            self.panel(-.812,2.192,.437,.119,'darkCab',.041,.01)
            self.text('4116K',-.813,2.195,.322,.081,'fogSilver',.056)
            for s in (-1,1):
                self.blade([(s*.862,2.065),(s*.594,2.133),(-s*.045,2.237)],.056)
                self.rod((s*.087,2.205),(-s*.914,2.271),.01,'gasket',.073)
            self.panel(-.751,2.552,.124,.093,'greyScreen',.034,.006)
            self.panel(-.736,2.548,.099,.036,'lightSmoke',.037)
            for j in range(4):self.panel(.028,2.084+.017*j,.591,.008,'gasket',.047)
        m.part='Yokohama service display under dark visor'
        self.panel(0,3.253,1.482,.246,'windowHead',.029,.02)
        self.panel(-.341,3.304,.417,.085,'greenLabel',.039,.005,.83)
        self.panel(-.341,3.206,.417,.093,'pinkLabel',.041,.006,.849)
        self.text('横浜線',-.34,3.302,.283,.065,'signWhite',.057)
        self.text('各停',-.341,3.205,.176,.071,'signWhite',.057)
        self.text('桜木町',.138,3.293,.454,.132,'signWhite',.053)
        self.text('SAKURAGICHO',.141,3.191,.408,.034,'signWhite',.054)
        if not m.fine:
            for y in [-.014,.145,.304]:self.panel(y,3.289,.102,.074,'fogSilver',.054)
        m.part='high beam and inset marker clusters'
        for s in (-1,1):
            y=s*.922
            self.panel(y,3.265,.323,.163,'blackBrow',.023,.063)
            self.lens(y,3.262,.074,.047,m.front,'tungsten','smokeBezel')
            self.lens(s*1.054,3.253,.036,.044,not m.front,'red','blackBand',True)
            if m.fine:self.panel(s*.814,3.24,.024,.023,'signWhite' if m.front else 'windowHead',.062,.011)
        m.part='route lettering above two-colour green sill'
        self.text('YOKOHAMA LINE',-.662,1.899,.719,.057,'silverLip',.034)
        if m.near:
            self.panel(.739,1.879,.481,.009,'dirtySilver',.031)
            self.panel(0,1.439,2.198,.011,'silverLip',.018)
        # An exposed central shank, a continuous dark recess, and two tapered
        # snow-white pilot wings. Only the right one has two horizontal vents.
        m.part='coupler pocket and folded stainless lip'
        m.box(9.47,0,.732,.342,2.531,.633,'hollow',.721)
        m.box(9.432,0,.33,.329,1.924,.426,'gasket',.746)
        for s in (-1,1):
            m.box(9.597,s*.847,.927,.133,.714,.177,'gasket')
            m.box(9.605,s*.848,1.037,.246,.825,.056,'casting')
            m.box(9.641,s*.96,1.078,.16,.51,.066,'mullion')
            if m.near:
                for k in range(4):
                    m.box(9.661,s*(.591+.15*k),.942,.093,.132,.03,'umber')
                m.rod((9.621,.417*s,.927),(9.766,.331*s,.698),.034,'gasket')
                m.box(9.612,s*1.177,.797,.156,.074,.391,'pilotCharcoal')
            m.part='white raised wedge with cut back inside edge'
            contour=[(.376,.157),(1.109,.157),(1.245,.303),(1.245,.62),
                     (.731,.62),(.376,.296)]
            def plate(depth):
                result=[(9.79-depth-.143*(v/1.25)**2,s*v,z) for v,z in contour]
                return result if s>0 else result[::-1]
            lip,back=plate(0.),plate(.426)
            m.q(lip,'frost')
            m.q(back[::-1],'flatRoof')
            ring(m,back,lip,'snow',.937)
            m.box(9.437,s*1.148,.643,.351,.149,.263,'pilotCharcoal')
            outer=[(8.89,1.219,.826),(9.399,1.266,.904),(9.648,1.245,.607),
                   (9.645,1.245,.302),(9.448,1.159,.155),(9.056,1.172,.159)]
            outer=[(x,s*y,z) for x,y,z in outer][::s]
            inner=[(x,y-s*.052,z) for x,y,z in outer]
            m.q(outer,'snow',.938)
            m.q(inner[::-1],'casting')
            ring(m,inner,outer,'mullion',.87)
            if m.near:
                m.box(9.084,s*1.22,.853,.392,.109,.065,'gasket')
                m.rod((8.943,s*1.134,.709),(9.098,s*1.253,.433),.03,'gasket')
                m.rod((9.015,s*1.233,.753),(9.368,s*1.276,.781),.017,'mullion',6)
        for z in (.465,.532):
            y0,y1=.791,1.034
            vent=[(9.804-.143*(y/1.25)**2,y,z+dz) for y,dz in
                  ((y0,-.015),(y1,-.015),(y1,.015),(y0,.015))]
            m.q(vent,'hollow')
        m.box(9.693,-.95,.605,.061,.132,.059,'gasket')

def roof_detail(m):
    """Radio, ventilator and roof colour differences. Keep the common fan height."""
    def aerial(x,y,h,width=.038):
        m.box(x,y,3.635,.183,.122,.049,'casting')
        m.rod((x,y,3.655),(x,y,3.655+h),width,'pilotCharcoal',8 if m.near else 4)
        if m.fine:m.box(x,y,3.664+h,.129,.063,.023,'polish')
    if m.cab:
        if m.code=='205Y':
            aerial(8.185,.325,.166)
            aerial(6.152,-.108,.177)
        elif m.code=='2090K':
            aerial(8.139,.012,.195)
            aerial(5.92,-.27,.153)
        elif m.code=='209500K':
            aerial(8.449,-.477,.249,.044)
            aerial(6.97,.227,.16)
        else:
            aerial(8.757,-.685,.267,.037)
            aerial(8.774,.146,.268,.043)
            aerial(4.351,-.184,.185)
    if not m.near:return
    if m.code=='205Y':
        for x in ((-8.231,-5.387,3.751,7.23) if m.cab else (-7.991,-4.52,4.52,7.991)):
            m.part='205 roof ventilator and slotted cover'
            m.box(x,0,3.656,.654,.711,.147,'fogSilver')
            m.box(x,0,3.734,.719,.771,.039,'silverFace')
            if m.fine:
                for s in (-1,1):
                    for k in range(6):m.box(x+(k-2.5)*.082,s*.364,3.688,.028,.018,.076,'casting')
    else:
        m.part='roof joints and low conduit supports'
        for j in range(7):
            x=-8.52+j*2.711
            if abs(x)<2.65:continue
            m.box(x,0.,3.623,.028,.947,.009,'casting')
            if m.fine:
                for s in (-1,1):m.box(x,s*.633,3.606,.033,.361,.015,'mullion')

def yokohama_lettering(m):
    """Neutral route text on the lower stripe, no operator emblem."""
    if not m.fine:return
    from saikyo import half
    m.part='lower waist route name'
    x=-.003 if not m.cab else -.118
    for s in (-1,1):
        def put(x0,z,w,h):
            pts=[(x-s*(x0+u),s*(half(z+v)+.021),z+v) for u,v in rounded(w,h)]
            # The visible run direction reverses on the other side of the car.
            m.q(pts,'silverLip')
        word('YOKOHAMA LINE',0,1.672,1.565,.103,put)
