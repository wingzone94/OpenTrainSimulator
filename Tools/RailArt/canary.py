"""E235-0 of the Chuo-Sobu local line, Mitsu B31 as repainted in 2026.

The pressings are shared with the driven E235-1000. The livery is not:
no waist band, canary doors with a matching panel up to the cantrail, and a
canary face whose dots thin out upwards into the black mask. A passing set
has shut doors, no saloon and opaque glass.
Reference: railfile.jp/east/formation/2026/07/e235-31b.html
"""
from math import cos,sin,pi,sqrt
import cars,faces,sections
from mesh import Mesh,setup,save
from fittings import skin,plane
from kanagawa_faces import word
CODE='E2350'
CANARY=(1.,.655,.022)
STEEL=(.70,.725,.765)
# Display faces belong to another atlas; Glass would show an empty saloon.
OPAQUE={'Glass':'glass'}

def paint(m,t):
    """Repaint what was drawn so far. The tint travels in the vertex colour."""
    out=[]
    for part,pts,mat,tex,ao,smooth in m.data:
        if mat in ('Display','dots','lcd'):continue
        # Clipping interpolates scalar shading only, so colour comes last.
        k=1. if mat in ('azure','canary') else float(mat[4:]) if mat.startswith('tone') else 0.
        if k:mat='white';ao=[tuple(a*c*k for c in t)+(1.,) for a in ao]
        elif mat=='metal' and part in ('side sheets','door portals','pressed cab mask'):
            mat='trim';ao=[tuple(a*c for c in STEEL)+(1.,) for a in ao]
        mat=OPAQUE.get(mat,mat)
        out.append((part,pts,mat,tex,ao,smooth))
    m.data=out

def config(role):return cars.config('E235','Coach' if role=='Coach' else 'Front')

def dots(m,f):
    """Printed screen: solid below, smaller spots towards the windscreen."""
    lo,hi=1.318,1.985
    m.part='printed dots'
    def half(z):
        # Stay inside the rolled lower corners of the mask.
        r=.147;c=1.506
        return 1.303-(0. if z>=c else r-sqrt(max(0.,r*r-(c-z)**2)))
    def bar(a,b,k):
        u,v=half(a),half(b)
        plane(m,'x',1,f.pos(0,0,.0605),[(-u,a),(u,a),(v,b),(-v,b)],'tone%.3f'%k)
    solid=1.452
    for i in range(6):bar(lo+(solid-lo)*i/6,lo+(solid-lo)*(i+1)/6,1.)
    if m.lod:
        rows=8 if m.lod==1 else 4
        for i in range(rows):
            t=(i+.5)/rows
            bar(solid+(hi-solid)*i/rows,solid+(hi-solid)*(i+1)/rows,.03+.90*(1-t)**1.55)
        return
    pitch=.0415;row=0;z=solid
    while z<hi-.012:
        t=(z-solid)/(hi-solid)
        r=pitch*(.735-.60*t)
        w=half(z)-r
        n=int(2*w/pitch);start=-n*pitch/2+(pitch/2 if row%2 else 0.)
        for j in range(n+(0 if row%2 else 1)):
            y=start+j*pitch
            pts=[(y+r*cos(a*pi/4+pi/8),z+r*sin(a*pi/4+pi/8)) for a in range(8)]
            plane(m,'x',1,f.pos(0,0,.0612+.0001*(row%2)),pts,'canary')
        z+=pitch*.62;row+=1

def face(m,d,role):
    faces.nose(m,d)
    f=faces.Face(m,d)
    dots(m,f)
    m.part='route box'
    if not m.lod:
        put=lambda k,dx:lambda y,z,w,h:f.rect(-y,z,w,h,k,dx)  # viewer's right is the train's left
        word('各駅停車',-.40,3.372,.40,.118,put('amber',.104))
        word('千葉' if role=='Front' else '三鷹',.27,3.372,.34,.172,put('lamp',.104))
        word('B31',-1.10,2.235,.17,.066,put('white',.026))
    faces.lamps(m,d,role=='Front')
    if role=='Front':
        for e in (-1,1):f.rect(e*.918,3.368,.158,.145,'lamp',.112,.071)

def doors(m,d):
    """Shut leaves in their portals. The leaf is authored on the right."""
    out=[]
    leaf=Mesh('Leaf',m.lod)
    cars.leaf(leaf,d)
    sections.shape(leaf,d,True)
    y=d['half']-.013
    for x in d['doors']:
        for side in (1,-1):
            for e in (-1,1):
                c=x+e*d['leaf']*.5
                for part,pts,mat,tex,ao,smooth in leaf.data:
                    if mat=='metal':mat='canary'
                    p=[(c+side*u,side*(y+v),w) for u,v,w in pts]
                    # This passing-only model has permanently closed doors.
                    # The two inner edges meet at x. Discard both invisible
                    # caps there without touching the operable player leaves.
                    if all(abs(u-x)<1.e-7 for u,v,w in p):continue
                    out.append(('door leaves %d '%e+part,p,mat,tex,ao,smooth))
    m.data+=out

def panels(m,d):
    m.part='canary door heads'
    line=sections.SECTIONS['E235'];w=d['leaf']*2+.036
    z=[d['floor']+1.985,3.16,3.251,3.316]
    for x in d['doors']:
        for s in (-1,1):
            for a,b in zip(z,z[1:]):
                q=[(x+i*w/2,s*(d['half']-sections.profile(line,h)+.0085),h) for i,h in ((-1,a),(1,a),(1,b),(-1,b))]
                m.face(q if s<0 else q[::-1],'canary')

def details(m,d):
    if m.lod:return
    m.part='side displays'
    xs=d['doors'];x=(xs[1]+xs[2])/2
    for s in (-1,1):
        y=s*(d['half']+.012)
        skin(m,'y',s,(x,y,3.105),.80,.135,'ink',.015)
        def put(cx,cz,w,h):skin(m,'y',s,(x+(cx-x if s<0 else x-cx),y+s*.004,cz),w,h,'lamp')
        word('各駅停車',x,3.105,.42,.09,put)

def body(role,lod):
    d=config(role)
    m=Mesh('Opp'+CODE+'_'+role,lod)
    cars.floor_and_equipment(m,d)
    cars.roof(m,d)
    cars.sides(m,d)
    if d['cab']:
        cars.leading_equipment(m,d)
        face(m,d,role)
    details(m,d)
    sections.shape(m,d)
    doors(m,d)
    panels(m,d)
    paint(m,CANARY)
    return m,d

def generate():
    setup()
    bands=cars.side_colours
    cars.side_colours=lambda series:[]
    try:
        for j,role in enumerate(('Front','Rear','Coach')):
            for lod in range(3):
                m,d=body(role,lod)
                obj=m.build()
                obj.location=(-j*2120,0,0)
                obj['prototype']=CODE
                obj['door_centres_m']=d['doors']
                obj['reference']='https://railfile.jp/east/formation/2026/07/e235-31b.html'
    finally:cars.side_colours=bands
    save('E235Canary')
