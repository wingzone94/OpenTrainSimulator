"""Original meshes for the Keihin-Tohoku and Yokohama passing services.

Units in metres from rail level and the coupler midpoint. Fittings that
lack a confirmed drawing are provisional, as recorded in the fleet CSV.
"""
from math import sqrt,cos,sin,pi
from saikyo import Body,rounded,ring,roof,chassis,TINT,lettering,blend

CODES=('2090K','209500K','E2331000','205Y','E2336000')
TINT.update({
    'keihin':('skystripe',(.323,.839,1.)), 'sea':('skyblue',(.54,.95,1.)),
    'grassBand':('white',(.358,.708,.058)), 'pineBand':('green',(.135,.63,.52)),
    'honey':('led',(1.,.422,.124)), 'steel205':('trim',(.592,.583,.544)),
    'front209':('white',(.893,.896,.891)), 'blueShade':('glass',(.346,.674,.921)),
    'mullion':('alloy',(.484,.545,.559)), 'satin':('trim',(.81,.842,.833)),
})
def roles(code):
    return ('Front','Rear','Coach')+(('Six',) if code in ('205Y','2090K') else ())

def split(poly,z,upper):
    """Clip in model coordinates so the second stripe follows the nose."""
    out=[]
    a=poly[-1]
    for b in poly:
        if (a[2]-z)*(b[2]-z)<0:
            t=(z-a[2])/(b[2]-a[2])
            out.append((a[0]+t*(b[0]-a[0]),a[1]+t*(b[1]-a[1]),z))
        if (b[2]>=z if upper else b[2]<=z):out.append(b)
        a=b
    return out

class Regional(Body):
    variable_order=True
    def __init__(self,code,role,lod):
        assert code in CODES and role in roles(code)
        self.code=code
        self.yokohama=code in ('205Y','E2336000')
        self.route_label='横浜線' if self.yokohama else '京浜東北線'
        self.unit_label=dict(zip(CODES,('10','80','152','H1','H001')))[code]
        super().__init__(role,lod)

    def build(self):
        if self.code.startswith('E233'):
            super().build()
            faces=self.faces
            self.faces=[]
            for section,pts,key,ao,soft in faces:
                self.part=section.replace('110 formation',self.unit_label+' formation').replace('jade','route')
                if key in ('jade','jadeEdge'):
                    if not self.yokohama:
                        key='keihin' if key=='jade' else 'sea'
                    elif max(p[2] for p in pts)>2.5:
                        key='grassBand' if key=='jade' else 'pineBand'
                    else:
                        for upper,mat in ((False,'pineBand'),(True,'grassBand')):
                            cut=split(pts,1.542,upper)
                            if len(cut)>=3:self.q(cut,mat,ao,soft)
                        continue
                self.q(pts,key,ao,soft)
            return

        self.cab=self.role in ('Front','Rear')
        self.old=self.code=='205Y'
        self.wide=self.code=='209500K'
        self.width=1.475 if self.wide else 1.40
        self.half=self.width-.029
        self.doors=((-8.,-4.8,-1.6,1.6,4.8,8.) if self.role=='Six' else
                    (-7.68,-2.97,1.74,6.45) if self.cab else (-7.305,-2.435,2.435,7.305))
        self.edge=9.382 if self.cab else 9.75
        self.sideshell()
        for side in (-1,1):self.side(side)
        if self.cab:self.nose()
        start=len(self.faces)
        roof(self)
        if not self.wide:
            for i in range(start,len(self.faces)):
                a,pts,k,o,s=self.faces[i]
                self.faces[i]=a,[(x,y*.946,z) for x,y,z in pts],k,o,s
        chassis(self)

    def lateral(self,z):
        r=self.half
        return blend(((.988,r-(.091 if self.wide else .028)),(1.16,r-(.071 if self.wide else 0)),
                      (1.91,r),(3.207,r),(3.304,r-.018),(3.392,r-.084)),z)

    def sideshell(self):
        self.part='209 wide rolled body' if self.wide else 'straight stainless flanks'
        heights=(.988,1.16,1.91,3.207,3.304,3.392)
        right=[(self.lateral(z),z) for z in heights]
        r=right[-1][0]
        arc=[(r*cos(j*pi/16),3.392+.23*sin(j*pi/16)) for j in range(1,8)]
        right+=arc
        shape=right+[(0.,3.622)]+[(-y,z) for y,z in reversed(right)]
        a=self.a;b=self.edge
        sections=[]
        for x,w in [(a,.983),(a+.065,1.),(b-.069,1.),(b,1. if self.cab else .983)]:
            sections.append([(x,w*y,z) for y,z in shape])
        for start,end in zip(sections,sections[1:]):
            ring(self,start,end,'steel205' if self.old else 'inox',.988,True)
        self.q(sections[0][::-1],'dull')
        if not self.cab:self.q(sections[-1],'dull')
        else:
            self.part='stainless brow' if self.old else '209 moulded fairing and radiused return'
            last=sections[-1]
            for x,w,h in [(9.548,.994,.994),(9.616,.974,.983),(9.651,.93,.96),(9.666,.877,.945)]:
                nxt=[(x,y*w,2.258+(z-2.258)*h) for y,z in shape]
                ring(self,last,nxt,'satin' if self.old else 'front209',.985,True)
                last=nxt
            self.q(last,'satin' if self.old else 'front209')
        self.part='inter-car bellows and recessed end glazing'
        for end in ((-1,) if self.cab else (-1,1)):
            self.box(9.825*end,0.,2.096,.155,1.266,2.09,'gasket')
            self.box(9.918*end,0.,2.142,.044,1.005,1.856,'dull')
            self.box(9.95*end,0.,2.423,.015,.804,.929,'glass')
            if self.near:
                for s in (-1,1):
                    for dx in (9.79,9.84,9.89):
                        self.box(dx*end,s*.639,2.142,.018,.034,2.207,'rubber')
                    self.box(9.759*end,s*.971,2.404,.029,.372,.83,'shadeGlass')

    def side(self,s):
        def plate(x,z,w,h,key,d=.014,r=0.,flat=False):
            pts=[(x+dx,s*((self.half if flat else self.lateral(z+dz))+d),z+dz)
                 for dx,dz in rounded(w,h,r if self.near else 0,3 if self.fine else 1)]
            self.q(pts if s<0 else pts[::-1],key)
        def stripe(x,w,crew=False):
            if self.old:
                plate(x,1.619,w,.259,'grassBand',.016)
                plate(x,1.43,w,.115,'pineBand',.016)
            else:plate(x,1.614,w,.296,'keihin',.016)
            if not self.old and not crew:plate(x,3.153,w,.131,'keihin',.012)
        def glass(x,z,w,h,kind,door=False):
            r=.056 if door else .049
            if self.near:
                plate(x,z,w+.074,h+.074,'satin',.017,r+.038,True)
                plate(x,z,w+.042,h+.045,'gasket',.021,r+.02,True)
            plate(x,z,w,h,kind,.023,r,True)
            if self.fine:
                plate(x,z+.5*h-.043,w-.067,.043,'shadeGlass',.024,0.,True)
                plate(x,z-.5*h-.033,w+.071,.016,'polish',.025,0.,True)
        left=-9.666
        right=self.edge-.084
        self.part='stainless sill and rain deflector'
        for z,h,key in ((1.018,.053,'dull'),(3.254,.033,'polish'),(3.218,.019,'frame')):
            plate((left+right)/2,z,right-left,h,key,.019)
        for j,(a,b) in enumerate(zip([left]+[x+.695 for x in self.doors],
                                      [x-.695 for x in self.doors]+[right])):
            x=(a+b)*.5;w=b-a
            self.part='window bays and waist stripes'
            if j==len(self.doors) and self.cab:
                self.part='recessed cab door, step and quarter light'
                stripe(x,w)
                crew=7.921
                plate(crew,2.09,.704,1.929,'seam',.017,.038,True)
                plate(crew,2.09,.668,1.895,'inox',.019,.035,True)
                glass(crew,2.46,.472,.778,'blueShade',True)
                glass(8.85,2.483,.745,.929,'skyglass')
                if self.near:
                    plate(crew+.239,1.907,.042,.163,'frame',.026,0.,True)
                    plate(crew+.214,1.957,.124,.024,'polish',.028,0.,True)
                    plate(crew,1.118,.837,.051,'polish',.025,0.,True)
                    for t in (-1,1):
                        self.rod((crew+t*.409,s*(self.half+.014),1.42),
                                 (crew+t*.409,s*(self.half+.014),2.176),.012,'polish',6)
                continue
            stripe(x,w)
            if self.old and self.near:
                self.part='corrugated waist and stainless window posts'
                for k in range(4):
                    plate(x,1.116+.059*k,w,.026,'satin',.009)
                    plate(x,1.096+.059*k,w,.012,'mullion',.011)
                for k in range(3):plate(x,2.993+.065*k,w,.025,'satin',.008)
            leftEnd=j==0 or j==len(self.doors)
            count=1 if leftEnd or len(self.doors)==6 else (3 if self.old else 2)
            edge=.14 if self.old else .178
            span=min(w-2*edge,1.23 if leftEnd else 2.926 if self.wide else 3.055)
            for k in range(count):
                cx=x+span*((k+.5)/count-.5)
                width=span/count-(.079 if self.old else .055)
                glass(cx,2.39,width,.947 if self.old else 1.004,'sideGlass' if k%2==0 else 'blueShade')
                if self.old:
                    plate(cx,2.422,width,.039,'inox',.026)
                    if self.fine:plate(cx,2.439,width,.011,'satin',.027)
                elif self.near and not leftEnd:
                    plate(cx,2.585,width,.021,'mullion',.025)
                if self.fine:
                    plate(cx,2.126,min(.238,width*.5),.101,'notice',.026,.005)
                    plate(cx,2.14,min(.198,width*.46),.016,'etched',.027)
            if (j==1 if s<0 else j==len(self.doors)-1) and self.near:
                plate(x,3.049,.767,.189,'gasket',.021,.015)
                for k in range(4):plate(x+(k-1.5)*.101,3.047,.066,.087,'honey',.023)
        for door in self.doors:
            self.part='paired passenger door leaves'
            plate(door,2.096,1.39,1.936,'seam',.007,.041,True)
            plate(door,2.092,1.342,1.907,'gasket',.011,.032,True)
            for t in (-1,1):
                x=door+t*.333
                plate(x,2.093,.643,1.882,'inox' if self.old else 'dull',.015,.022,True)
                glass(x,2.426,.377 if self.old else .439,.842,'shadeGlass',True)
                if self.fine:
                    plate(x,2.267,.132,.092,'notice',.025,.007,True)
                    plate(x,2.258,.122,.026,'sea' if not self.old else 'pineBand',.026,0.,True)
                    plate(x,1.18,.614,.039,'polish',.024,0.,True)
                    plate(x-t*.302,2.105,.019,1.818,'satin',.022,0.,True)
            plate(door,1.119,1.38,.038,'polish',.026,0.,True)
            plate(door,3.08,1.403,.037,'satin',.029,0.,True)
            if not self.old:plate(door,3.16,1.39,.116,'keihin',.012)
            if self.near:
                plate(door,3.034,1.32,.021,'frame',.021)
                plate(door+.606,3.025,.075,.049,'wine',.028,.009)

    def nose(self):
        self.part='three pane 205 windscreen' if self.old else '209 wraparound windshield and black reveal'
        def loc(y,z,d):
            return (9.684+d-.046*(abs(y)/1.4)**2-.022*(z-2.277),y,z)
        def panel(y,z,w,h,mat,d,r=0.):
            pts=[loc(y+a,z+b,d) for a,b in rounded(w,h,r,3 if self.near else 1)]
            self.q(pts,mat)
        def letters(text,y,z,w,h,mat):
            if not self.fine:return
            for j,c in enumerate(text):
                cols,rows=lettering()[c]
                pitch=w/len(text)
                for row,bits in enumerate(rows):
                    k=0
                    while k<cols:
                        if not bits&(1<<k):k+=1;continue
                        a=k;k+=1
                        while k<cols and bits&(1<<k):k+=1
                        dx=pitch*.884/cols
                        cy=y-w*.5+pitch*(j+.5)+(k+a-cols)*dx*.5
                        panel(cy,z+h*(.5-(row+.5)/len(rows)),(k-a)*dx*.93,h/len(rows)*.884,mat,.112)
        wide=2.58 if self.wide else 2.494
        if self.old:
            panel(0,2.506,wide+ .113,1.892,'satin',.044,.13)
            panel(0,2.51,wide,1.815,'gasket',.055,.114)
            for y,w in [(-.846,.674),(.0,.926),(.846,.674)]:
                panel(y,2.568,w+.047,1.067,'mullion',.071,.04)
                panel(y,2.568,w,1.02,'blueShade',.077,.034)
                panel(y,2.155,w-.042,.132,'skyglass',.088,.005)
            panel(0,1.531,2.571,.233,'grassBand',.068,.022)
            panel(0,1.353,2.571,.114,'pineBand',.063,.012)
            panel(0,1.221,2.568,.093,'inox',.07,.019)
        else:
            panel(0,2.39,wide+.045,2.175,'gasket',.05,.161)
            panel(0,2.628,wide-.056,1.405,'blackglass',.063,.091)
            panel(0,2.576,wide-.118,1.065,'blueShade',.073,.043)
            panel(0,2.055,wide-.108,.182,'skyglass',.078,.026)
            panel(0,3.018,wide-.134,.165,'blackglass',.078,.025)
            panel(0,1.661,wide+.026,.302,'keihin',.082,.011)
            panel(0,1.345,wide-.022,.254,'hollow',.077,.053)
            panel(0,1.167,wide-.076,.099,'inox',.064,.029)
        panel(0,3.231,1.042,.235,'hollow',.088,.013)
        letters(self.route_label,0,3.233,.869,.172,'ledwhite' if self.old else 'honey')
        letters(self.unit_label,-.92,2.192,.176,.089,'notice')
        for s in (-1,1):
            self.part='wiper spindle and blade'
            if self.near:
                for a,b,r in [((s*.807,1.931),(s*.253,2.088),.012),((s*.253,2.088),(s*.779,2.774),.016)]:
                    self.rod(loc(*a,.121),loc(*b,.12),r,'ink',5)
                self.rod(loc(s*.807,1.931,.102),loc(s*.807,1.931,.132),.026,'frame')
            self.part='paired low headlights and tail lamps'
            t=1.837 if self.old else 1.364
            y=.963*s
            panel(y,t,.463,.203,'mullion',.095,.032)
            panel(y,t,.413,.178,'gasket',.101,.021)
            panel(y+.094*s,t,.164,.132,'ledwhite' if self.front else 'blueShade',.106,.025)
            panel(y-.108*s,t,.114,.103,'wine' if self.front else 'red',.109,.033)
            if self.fine:
                for k in range(3):
                    panel(y+(.041+.047*k)*s,t,.01,.115,'ivory' if self.front else 'metal',.11)
                panel(s*.842,3.222,.395,.152,'hollow',.085,.012)
                for k in range(3):panel(s*.842+(k-1)*.081,3.224,.044,.077,'display',.091)
            self.part='notched front skirt and step'
            self.box(9.456,s*.874,.697,.286,.946,.461,'frame',.83)
            contour=[(.384,1.048),(1.313,1.048),(1.258,.443),(.689,.39),(.465,.68)]
            lip=[(9.705-.146*(y-1.)**2-.117*(1.-z),s*y,z) for y,z in contour]
            back=[(x-.109,y,z) for x,y,z in lip]
            if s>0:lip.reverse();back.reverse()
            self.q(lip,'dull' if self.old else 'skirt')
            ring(self,back,lip,'mullion')
            if self.near:
                self.box(9.71,1.042*s,.838,.096,.284,.044,'gasket')
                self.box(9.723,1.042*s,.86,.096,.284,.02,'alloy')
                self.box(9.663,.922*s,.51,.045,.447,.023,'mullion')
        if self.near:
            self.box(9.551,0,.976,.259,2.487,.102,'alloy')
            self.box(9.613,0,1.047,.092,2.534,.047,'satin')
