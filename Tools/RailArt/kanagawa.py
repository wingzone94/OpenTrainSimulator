"""Original meshes for the Keihin-Tohoku and Yokohama passing services.

Units in metres from rail level and the coupler midpoint. Fittings that
lack a confirmed drawing are provisional, as recorded in the fleet CSV.
"""
from math import sqrt,cos,sin,pi
from saikyo import Body,rounded,ring,roof,chassis,TINT,blend,shell,sidewall
from kanagawa_faces import Cab,roof_detail,yokohama_lettering

# Reuse the formed 209 and E233 mouldings only where they match.
# Keep the route, passenger bays, front labels and camera units independent.
VERSIONS={'209500':'209500K','209900':'2090K','2092000':'2090K','E233Boso':'E2331000'}
CODES=('2090K','209500K','E2331000','205Y','E2336000')
TINT.update({
    'soubuYellow': ('white',(.958,.626,.075)), 'bosoSky': ('skystripe',(.857,.93,1.)),
    'bosoGold': ('white',(1.,.824,.15)), 'bosoBlue': ('skyblue',(.498,.652,.919)),
    'keihin':('skystripe',(.323,.839,1.)), 'sea':('skyblue',(.54,.95,1.)),
    'grassBand':('white',(.358,.708,.058)), 'pineBand':('green',(.135,.63,.52)),
    'honey':('led',(1.,.422,.124)), 'steel205':('trim',(.438,.429,.405)),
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
        self.variant=code
        code=VERSIONS.get(code,code)
        assert code in CODES and role in roles(code)
        self.code=code
        self.yokohama=code in ('205Y','E2336000')
        self.route_label='横浜線' if self.yokohama else '京浜東北線'
        self.unit_label=dict(zip(CODES,('10','80','152','H1','H001')))[code]
        if self.variant in VERSIONS:
            self.unit_label={'209500':'50','209900':'90','2092000':'03','E233Boso':'03'}[self.variant]
            if self.variant=='E233Boso':self.route_label='外房線'
        super().__init__(role,lod)
        if self.variant in VERSIONS:self.bands()

    def bands(self):
        """Divide the actual band faces so the band follows the return at every LOD."""
        boso=self.variant=='E233Boso'
        tinted=self.faces
        self.faces=[]
        for label,pts,key,ao,smooth in tinted:
            self.part=label
            if self.variant=='209500' and key=='blue500':key='soubuYellow'
            if self.variant=='2092000' and key=='blue0' or boso and key in ('keihin','sea'):
                base,cap=min(p[2] for p in pts),max(p[2] for p in pts)
                top=base>2.5
                if boso:
                    if label=='continuous tinted glass and headlight visor' or base>3.21:
                        self.q(pts,'red',ao,smooth)
                        continue
                    bottom,upper,level=('bosoGold','bosoSky',3.129) if top else ('bosoSky','bosoGold',1.691)
                else:
                    bottom,upper,level=('yellow','bosoBlue',3.183) if top else ('bosoBlue','yellow',1.64)
                if base<level<cap:
                    # The cut can pass through a bevel vertex. Retain only
                    # polygons with an area and do not duplicate whole bands.
                    for high,k in ((False,bottom),(True,upper)):
                        cut=split(pts,level,high)
                        if len(cut)>=3:self.q(cut,k,ao,smooth)
                    continue
                key=bottom if cap<=level else upper
            self.q(pts,key,ao,smooth)

    def build(self):
        if self.code.startswith('E233'):
            if self.yokohama:
                shell(self)
                for side in (-1,1):sidewall(self,side)
                if self.cab:Cab(self).yokohama233()
                self.rooftop()
                chassis(self)
                yokohama_lettering(self)
            else:super().build()
            faces=self.faces
            self.faces=[]
            for section,pts,key,ao,soft in faces:
                self.part=section.replace('110 formation',self.unit_label+' formation').replace('jade','route')
                if key in ('jade','jadeEdge'):
                    if not self.yokohama:
                        key='keihin' if key=='jade' else 'sea'
                    elif max(p[2] for p in pts)>2.5:
                        key='hamaUpper' if key=='jade' else 'hamaGreen'
                    else:
                        for upper,mat in ((False,'hamaDark'),(True,'hamaLight')):
                            cut=split(pts,1.564,upper)
                            if len(cut)>=3:self.q(cut,mat,ao,soft)
                        continue
                if self.yokohama:
                    if key=='inox':key='shellGrey'
                    if key=='sideGlass':key='coolGlass'
                    if key=='shadeGlass':key='tintedGlass'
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
        if self.cab:
            face=Cab(self)
            if self.old:face.yokohama205()
            else:face.keihin()
        start=len(self.faces)
        self.rooftop()
        if not self.wide:
            for i in range(start,len(self.faces)):
                a,pts,k,o,s=self.faces[i]
                self.faces[i]=a,[(x,y*.946,z) for x,y,z in pts],k,o,s
        chassis(self)

    def rooftop(self):
        start=len(self.faces)
        roof(self)
        # Aerial location and roof top details differ from the Saikyo train.
        self.faces[start:]=[f for f in self.faces[start:] if f[0]!='cab roof marker and radio aerials']
        roof_detail(self)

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
            ring(self,start,end,'steel205' if self.old else 'shellGrey',.988,True)
        self.q(sections[0][::-1],'dull')
        if not self.cab:self.q(sections[-1],'dull')
        else:
            Cab(self).fairing(right+[(0.,3.622)])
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
                plate(x,1.733,w,.253,'hamaLight',.016)
                plate(x,1.548,w,.117,'hamaDark',.016)
            elif self.wide:
                plate(x,1.679,w,.306,'blue500',.016)
            else:plate(x,1.695,w,.302,'blue0',.016)
            if not crew:plate(x,3.153,w,.11 if self.old else .117,
                               'hamaUpper' if self.old else 'blue500' if self.wide else 'blue0',.012)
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
        right=self.edge-.002 if self.cab else self.edge-.084
        self.part='stainless sill and rain deflector'
        for z,h,key in ((1.018,.053,'dull'),(3.254,.033,'polish'),(3.218,.019,'frame')):
            plate((left+right)/2,z,right-left,h,key,.019)
        for j,(a,b) in enumerate(zip([left]+[x+.695 for x in self.doors],
                                      [x-.695 for x in self.doors]+[right])):
            x=(a+b)*.5;w=b-a
            self.part='window bays and waist stripes'
            if j==len(self.doors) and self.cab:
                self.part='short cab door and recessed step'
                stripe(x,w)
                crew=8.808 if self.old else 8.811 if self.wide else 8.839
                plate(crew,2.09,.704,1.929,'seam',.017,.038,True)
                plate(crew,2.09,.668,1.895,'inox',.019,.035,True)
                glass(crew,2.46,.472,.778,'blueShade',True)
                # The 205 and 209 have short cabs. There is no E233-style
                # extra corner window between the door and the moulding.
                if self.near:
                    plate(crew+.467,2.123,.024,1.973,'frame',.022,0.,True)
                    plate(crew+.425,2.108,.017,1.82,'satin',.023,0.,True)
                    if self.old:
                        for level in range(3):
                            plate((a+crew-.394)*.5,1.161+.112*level,crew-.4-a,.023,'ribLight',.012)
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
                self.part='stainless waist ribs and cantrail'
                for k in range(3):
                    plate(x,1.158+.112*k,w,.021,'ribLight',.01)
                    plate(x,1.138+.112*k,w,.018,'ribDark',.011)
                plate(x,3.056,w,.021,'ribLight',.009)
                plate(x,3.082,w,.013,'mullion',.008)
            leftEnd=j==0 or j==len(self.doors)
            count=2 if self.old and not leftEnd and len(self.doors)!=6 else 1
            edge=.14 if self.old else .178
            fixed=(self.variant in ('209900','2090K')) or (
                self.variant=='2092000' and self.cab and j==len(self.doors)-1)
            span=min(w-2*edge,(1.021 if self.old else .796) if leftEnd else .904 if len(self.doors)==6 else
                     2.148 if self.old else (1.717 if self.wide and self.cab and j==len(self.doors)-1 else 2.102))
            for k in range(count):
                cx=x+span*((k+.5)/count-.5)
                width=span/count-(.079 if self.old else .055)
                glass(cx,2.412,width,.953 if self.old else .993,
                      'coolGlass' if k%2==0 else 'tintedGlass')
                if self.old and self.near:
                    plate(cx,2.897,width-.015,.027,'ribLight',.026)
                    if k==0 and count==2:plate(cx+.5*width+.038,2.408,.028,.992,'polish',.026)
                elif self.near and not leftEnd and width>1.141 and not fixed:
                    plate(cx+.143*width,2.412,.042,.984,'mullion',.027)
                    plate(cx+.143*width-.024,2.412,.008,.975,'satin',.028)
                if self.fine:
                    plate(cx,2.563,width-.03,.126,'windowGlimmer',.0245)
                    plate(cx,2.066,width-.035,.109,'tintedGlass',.025)
                if self.fine:
                    plate(cx,2.126,min(.238,width*.5),.101,'notice',.026,.005)
                    plate(cx,2.14,min(.198,width*.46),.016,'etched',.027)
            if self.old and self.near and not leftEnd:
                for t in (-1,1):
                    for level in range(3):
                        plate(x+t*(w/2-.231),2.798+level*.052,.206,.021,'pilotCharcoal',.021)
            if (j==0 if self.old else (j==1 if s<0 else j==len(self.doors)-1)) and self.near:
                plate(x,3.049,.767,.189,'gasket',.021,.015)
                for k in range(4):plate(x+(k-1.5)*.101,3.047,.066,.087,'orangeLED',.023)
            if self.wide and leftEnd:
                plate(left+.053 if j==0 else right-.057,1.669,.091,.308,'blue500',.024)
        for door in self.doors:
            self.part='paired passenger door leaves'
            plate(door,2.096,1.39,1.936,'seam',.007,.041,True)
            plate(door,2.092,1.342,1.907,'gasket',.011,.032,True)
            for t in (-1,1):
                x=door+t*.333
                plate(x,2.093,.643,1.882,'inox' if self.old else 'dull',.015,.022,True)
                glass(x,2.417,.301 if self.old and self.role!='Six' else .401 if self.old else .439,
                      .854,'tintedGlass',True)
                if self.near:
                    plate(x,2.578,.256 if self.old else .392,.106,'windowGlimmer',.024,0.,True)
                    plate(x,2.119,.251 if self.old else .392,.105,'darkCab',.024,0.,True)
                if self.fine:
                    plate(x,2.267,.132,.092,'notice',.025,.007,True)
                    plate(x,2.258,.122,.026,'sea' if not self.old else 'pineBand',.026,0.,True)
                    plate(x,1.18,.614,.039,'polish',.024,0.,True)
                    plate(x-t*.302,2.105,.019,1.818,'satin',.022,0.,True)
            plate(door,1.119,1.38,.038,'polish',.026,0.,True)
            plate(door,3.08,1.403,.037,'satin',.029,0.,True)
            plate(door,3.153,1.39,.11 if self.old else .117,'hamaUpper' if self.old else
                  'blue500' if self.wide else 'blue0',.012)
            if self.near:
                plate(door,3.034,1.32,.021,'frame',.021)
                plate(door+.606,3.025,.075,.049,'wine',.028,.009)
