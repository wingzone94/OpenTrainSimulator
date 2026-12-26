"""Passing trains. All measurements except sourced dimensions are editable
estimates. LOD0 uses formed end masks, recessed dark window bezels, separate
door leaves and mechanical running gear. Opaque windows keep the cost bounded.
See docs/AstraTrafficPlan.md for identification and historical limitations.
"""
from mesh import Mesh,setup,save
from fittings import skin,ring,bogie,coupler
from cars import cooler
# Vehicle half width, basic body, cab frame, waist bands (lower to upper).
FAMILIES={
    'E231s':(1.475,'metal','trim',('green','orange')),
    '115':(1.45,'navy','cream',('cream',)),
    '215':(1.45,'sage','white',('wine','trim')),
    'E2310':(1.475,'metal','trim',('yellow',)),
    '209500':(1.475,'metal','white',('yellow',)),
    '209900':(1.4,'alloy','white',('skystripe',)),
    'E231900':(1.475,'metal','alloy',('yellow',)),
    'Metro05':(1.425,'alloy','metal',('blue','white','skystripe')),
    'Metro07':(1.425,'metal','trim',('blue','white','skystripe')),
    'Metro15000':(1.425,'metal','skystripe',('blue','white','turq')),
    'Metro5000':(1.4,'alloy','metal',('skystripe',)),
    '2092000':(1.4,'metal','white',('skyblue','yellow')),
    'E257500':(1.473,'white','white',('blue','yellow')),
    'Keikyu1000':(1.415,'red','red',('white',)),
    'E2337000':(1.475,'metal','white',('green',)),
    'E233Boso':(1.475,'metal','white',('yellow','skystripe')),
    'E1311000':(1.389,'alloy','skystripe',('yellow','skyblue','skystripe')),
    'E1310':(1.475,'metal','skyblue',('yellow','skystripe'))
}
def datums(obj,length,code,role):
    # Authored end positions travel with each body in the source file.
    # A reference empty is never emitted into an FBX mesh or textured.
    import bpy
    xs=[float(v.co.x)*.01 for v in obj.data.vertices]
    if min(xs)<-length*.5-.122 or max(xs)>length*.5+.122:
        raise ValueError((code,role,'car envelope',min(xs),max(xs),length))
    obj['body_datum_m']=float(length)
    obj['coupler_front_m']=float(length/2)
    obj['coupler_rear_m']=float(-length/2)
    obj['reference']='docs/Revision2/Fleet.md'
    if not obj.name.endswith('_L0'):return
    for sign in [-1,1]:
        label=code+'_'+role+('_front' if sign>0 else '_rear')
        marker=bpy.data.objects.new(label,None)
        obj.users_collection[0].objects.link(marker)
        marker.empty_display_type='ARROWS'
        marker.empty_display_size=32.
        marker.parent=obj
        marker.location=(sign*50*length,0,0)
        marker['role']='consist origin' if sign>0 else 'next car'

def spec(code,role):
    w,shell,frame,paint=FAMILIES[code]
    if code=='E231s' and role=='Double':w=1.45
    lead=role in ('Front','Rear')
    length=18. if code=='Keikyu1000' else 20.
    if lead:length={'Metro05':20.27,'Metro07':20.07,'Metro15000':20.52}.get(code,length)
    return dict(length=length,half=length/2,code=code,role=role,w=w,shell=shell,frame=frame,paint=paint,
                cab=role in ('Front','Rear'),dd=code=='215' or role=='Double',
                old=code in ('115','Metro5000'),exp=code=='E257500',
                metro=code.startswith('Metro'),wide=code=='Metro15000')
def door_centres(d):
    if d['code']=='Keikyu1000':return [-5.48,-.034,5.418] if d['cab'] else [-5.54,0.,5.54]
    if d['exp']:return [-8.02,6.09] if d['role']=='Front' else [-8.02]
    if d['dd']:return [-7.77,6.14 if d['cab'] else 7.77]
    if d['code']=='115':return [-7.,-.26,6.48] if d['cab'] else [-7.,0,7.]
    if d['role']=='Six':return [-8,-4.8,-1.6,1.6,4.8,8]
    if not d['cab']:return [-7.305,-2.435,2.435,7.305]
    if d['code'] in ('E231s','E1310','E1311000'):return [-7.41,-2.47,2.47,6.08]
    if d['code']=='Metro05':return [-7.45,-2.58,2.29,7.16]
    if d['code']=='Metro07':return [-7.75,-3.08,1.61,6.22]
    if d['wide']:return [-7.114,-2.591,1.932,6.455]
    return [-7.68,-2.97,1.74,6.45]
def body(m,d):
    """A shared open ring joins the cab to the full-width passenger saloon."""
    from passing_cabs import contour,front_end,Cab
    h=d['w'];half=d['half'];cab=d['cab'];profile=contour(d,m.lod)
    m.part='formed body'
    back=-half+.237;tip=front_end(d)
    def cross(x,taper=0):
        return [(x,y*(1-taper),z) for y,z in profile+[(-y,z) for y,z in reversed(profile[:-1])]]
    rings=[cross(back,.038),cross(back+.128),cross(tip-.127),cross(tip,0 if cab else .038)]
    m.shell(rings,d['shell'],caps=False,smooth=True)
    m.face(rings[0][::-1],d['shell'])
    if cab:Cab(m,d)
    else:m.face(rings[-1],d['shell'])
    if d['dd']:
        for sg in [-1,1]:
            m.box(0,sg*(h-.016),2.125,11.25,.053,.113,'frame')
    if not m.lod:
        for sg in [-1,1]:
            base=3.53 if d['dd'] else 3.206
            m.rod((back+.134,sg*h,base),(tip-.09,sg*h,base),.019,'trim',6)
            for i in range(4):
                y=sg*(.136+i*.212)
                z=profile[-1][1]-.081*y*y
                m.rod((back+.128,y,z),(tip-.17,y,z),.017,'alloy',5)

def build(m,d):
    from kanagawa import Regional,VERSIONS
    from passing_cabs import contour
    from sections import follow
    if d['code'] in VERSIONS:
        Regional(d['code'],d['role'],m.lod).send(m)
        return
    body(m,d)
    skirt=len(m.data)
    for s in (-1,1):sides(m,d,s)
    if not d['dd']:
        # The shell runs in below the waist (see contour). Windows, doors and
        # bands follow it instead of standing upright beside it.
        w=d['w']
        follow(m,skirt,[(z,w-y) for y,z in contour(d,2)[:4]])
    if d['exp']:
        # An E257 also leans inwards from the waist to the cantrail.
        follow(m,0,[(1.93,0.),(3.206,.115),(3.63,.15)],d['w'])
    running(m,d)

def sides(m,d,sg):
    """Draw the livery, window order and crew section from each side elevation."""
    from passing_cabs import front_end
    w=d['w'];code=d['code'];low=m.lod==2;cab=d['cab'];old=d['old']
    h=d['half'];end=front_end(d)
    rear=-h+.385
    east=code.startswith('E231')
    tsurumi=code=='E1311000'
    local=tsurumi or code=='E1310'
    kk=code=='Keikyu1000'
    front05=code=='Metro05'
    front07=code=='Metro07'
    wide=d['wide']
    jnr=code=='115'
    dd=d['dd']
    long=code=='E231s' or local
    def plate(x,z,b,height,mat,t=.012,r=.0):
        skin(m,'y',sg,(x,sg*(w+t),z),b,height,mat,0 if low else r)
    def span(x0,x1,z0,z1,key,t=.014):
        if x1-x0>.003:plate((x0+x1)/2,(z0+z1)/2,x1-x0,z1-z0,key,t)
    def waist(x0,x1,atdoor=False):
        if x1<=x0:return
        if kk:
            if not cab or x0<h-1.721:span(x0,min(x1,h-1.721) if cab else x1,1.793,3.033,'white',.051 if atdoor else .011)
        elif jnr:
            span(x0,x1,1.901,3.296,'cream',.052 if atdoor else .012)
        elif dd:
            if code=='215':
                span(x0,x1,2.271,3.564,'frame',.011)
                span(x0,x1,1.055,2.217,'alloy',.008)
                if m.lod==0:
                    for z in (1.317,1.647,1.974,2.466,3.334):
                        span(x0,x1,z,z+.009,'trim',.015)
            else:
                span(x0,x1,2.042,2.237,'green')
                span(x0,x1,2.237,2.351,'orange')
        elif d['exp']:
            span(x0,x1,1.031,1.758,'blue',.052 if atdoor else .013)
            span(x0,x1,1.758,1.804,'yellow',.054 if atdoor else .014)
            if not atdoor:span(x0,x1,1.804,2.954,'ink',.009)
        elif front05 or front07:
            t=.055 if atdoor else .019
            span(x0,x1,1.574,1.756,'skystripe',t)
            span(x0,x1,1.756,1.794,'white',t)
            span(x0,x1,1.794,1.859,'blue',t)
        elif wide:
            t=.055 if atdoor else .017
            if atdoor:span(x0,x1,1.787,1.923,'blue',t)
            else:
                span(x0,x1,1.787,1.923,'skystripe',t)
                for b,step in ((x0,1),(x1,-1)):
                    for i in range(4):
                        x=b+(.054+.091*i)*step
                        if x0+.043<x<x1-.043:
                            plate(x,1.855,.076,.136,'skyblue' if i<2 else 'trim',t+.003)
        elif code=='Metro5000':
            span(x0,x1,1.551,1.798,'skystripe',.018)
            if not m.lod:
                for i in range(12):
                    span(x0,x1,1.105+i*.035,1.117+i*.035,'frame',.012)
        elif code=='E231s':
            span(x0,x1,1.461,1.732,'green')
            span(x0,x1,1.732,1.846,'orange')
        elif local:
            span(x0,x1,1.463,1.716,'yellow' if tsurumi else 'skystripe')
            span(x0,x1,1.716,1.827,'blue' if tsurumi else 'yellow')
        else:span(x0,x1,1.451,1.831,'yellow')
    m.part='roof seam and cantrail'
    if not dd:
        if east:
            span(rear,end,3.092,3.262,'green' if long else 'yellow')
        elif local:
            span(rear,end,3.108,3.181,'blue' if tsurumi else 'yellow')
            span(rear,end,3.181,3.257,'yellow' if tsurumi else 'skystripe')
        elif wide:
            span(rear,end,3.126,3.178,'blue')
            span(rear,end,3.178,3.263,'skystripe')
        elif jnr:span(rear,end,3.11,3.273,'cream',.012)

    def window(x,z,b,height,split=False,across=False,curve=.082):
        if b<.194:return
        if not low:
            plate(x,z,b+.065,height+.061,'rubber',.026,curve+.024)
            if not m.lod:
                ring(m,'y',sg,(x,sg*(w+.026),z),b+.085,height+.081,curve+.03,.017,.014,'trim',n=3)
        plate(x,z,b,height,'cabglass' if d['exp'] or kk else 'glass',.033,curve)
        if not low:
            if split:plate(x+(.137*b if east or local else 0),z,.043,height,'frame',.043)
            if across:plate(x,z+.046,b,.036,'trim',.044)
        if not m.lod:
            if b>.43:
                plate(x,z+height*.401,b-.104,.022,'frame',.04)
                plate(x,z-height*.448,b-.105,.035,'darkglass',.039)
            if b>1.16 and not d['exp']:
                plate(x,z-height*.362,b*.86,.048,'cloth' if local else 'frame',.041)
    centers=door_centres(d)
    dw=1.8 if wide else .843 if d['exp'] else 1.006 if dd else 1.3
    crew=h-({'E231s':1.975,'E2310':1.241,'E231900':1.251,'Keikyu1000':1.19,
             'Metro05':1.389,'Metro07':1.494,'Metro15000':1.436,'Metro5000':1.146,
             'E1310':1.938,'E1311000':1.93,'215':1.747,'115':1.637,'E257500':1.971}.get(code,1.72))
    last=crew-.428 if cab else h-.385
    start=rear
    for i,door in enumerate(centers+[last+dw/2]):
        a=start;b=door-dw*.5;mid=(a+b)*.5;length=b-a
        assert length>.05,(code,d['role'],i,length)
        m.part='bodyside bands'
        waist(a,b)
        m.part='window bays'
        lead=cab and i==len(centers)
        side=i==0 or i==len(centers)
        if dd and i==1:
            a=max(-6.51,a+.08);b=min(b-.08,6.51)
            count=8 if code=='215' else 9
            pitch=(b-a)/count
            for j in range(count):
                x=a+(j+.5)*pitch
                window(x,2.969,pitch-.126,.769,curve=.062)
                if not (cab and code=='215'):
                    window(x,1.194,pitch-.149,.807,curve=.063)
                else:
                    plate(x,1.539,pitch-.186,.586,'grille',.029,.041)
                    if not m.lod:
                        for k in range(7):plate(x,1.311+k*.077,pitch-.224,.021,'trim',.036)
        elif d['exp'] and length>3:
            cnt=round((b-a)/1.09);pitch=(b-a)/cnt
            for j in range(cnt):window(a+(j+.5)*pitch,2.382,pitch-.083,.917,curve=.041)
        elif d['exp'] or dd:
            if not lead and length>.81:window(mid,2.462,min(.777,length-.23),.788)
        elif jnr:
            if side:
                window(mid,2.426,min(length-.193,.754),.918,curve=.062)
            else:
                for offset,bw in ((-1.839,.728),(-.648,1.149),(.648,1.149),(1.839,.728)):
                    window(mid+offset,2.426,bw,.918,False,bw>1,curve=.053)
        elif wide:
            if not lead:
                edge=max(.0,length*.5-.274)
                central=length-.905 if length>1.67 else length
                window(mid,2.477,min(.997,central-.191),.987,curve=.063)
                if length>1.67:
                    for s in (-1,1):window(mid+s*edge,2.476,.299,.987,curve=.062)
        elif kk:
            if lead:window(mid,2.447,.316,.916,curve=.038)
            else:window(mid,2.447,min(1.524 if side else 2.407,length-.362),.916,curve=.036)
        elif not lead:
            short=cab and i==len(centers)-1
            if code=='Metro5000':
                if side:window(mid,2.402,min(length-.239,.946),.943,False,True)
                else:
                    for k in (-1,1):window(mid+k*.629,2.402,1.131,.943,False,True)
            else:
                spanmax=.706 if side or (short and long) else .896 if d['role']=='Six' else (
                    (1.51 if short else 1.974) if front07 else 1.81 if front05 else 1.586 if short else 2.041)
                bw=min(spanmax,length-.352)
                window(mid,2.433,bw,.947 if not d['metro'] else .986,bw>1.45 and not front07,curve=.117 if east or local else .049)
        if i==len(centers):break
        start=door+dw*.5
        m.part='sliding doors'
        plate(door,2.112,dw+.086,2.021,'rubber',.039,.052)
        count=1 if d['exp'] or dd else 2
        face='wine' if code=='215' else 'white' if d['exp'] else 'navy' if jnr else 'red' if kk else 'trim'
        for j in range(count):
            tx=door+dw*((j+.5)/count-.5)
            plate(tx,2.114,dw/count-.017,1.957,face,.046,.022)
            if kk or jnr or d['exp'] or (d['metro'] and not old):
                waist(tx-dw/count*.5+.011,tx+dw/count*.5-.011,True)
            if d['exp']:plate(tx,2.929,dw-.07,.08,'yellow',.054)
            wh=.632 if code=='Metro5000' else .816 if jnr else .948
            ww=min(.463 if not wide else .504, dw/count-(.296 if kk else .225))
            if not low:plate(tx,2.421,ww+.059,wh+.069,'rubber',.058,.089)
            plate(tx,2.421,ww,wh,'glass',.062,.067)
            if not m.lod:plate(tx,2.193,ww*.56,.041,'trim',.067,.009)
        if not m.lod:
            m.box(door,sg*(w+.025),3.139,dw+.102,.059,.027,'trim')
            m.box(door,sg*w,1.098,dw+.142,.125,.048,'frame')
            if i==1:plate(door+.72,3.215,.048,.106,'red',.045,.01)

    if cab:
        m.part='driver door and quarter glass'
        x=crew
        plate(x,2.111,.674,1.967,'rubber',.024,.034)
        plate(x,2.116,.628,1.922,'navy' if jnr else d['shell'],.027,.018)
        if jnr:plate(x,2.494,.617,1.177,'cream',.032)
        if east:plate(x,2.154,.561,1.805,'green' if long else 'yellow',.029)
        window(x,2.519,.407,.791,curve=.049)
        if long or jnr or d['exp']:
            a=x+.418;b=end-.043
            if jnr:waist(x+.359,end)
            if b-a>.264:
                window((a+b)/2,2.668 if not jnr else 2.733,min(b-a,.794),.598 if not jnr else .552,curve=.076)
        if not low:
            m.box(x,sg*(w-.047),1.127,.677,.144,.027,'frame')
            if not m.lod:
                m.rod((x-.371,sg*(w+.039),1.39),(x-.371,sg*(w+.039),2.228),.013,'trim',6)
                plate(x-.202,1.941,.132,.042,'ink',.047)
    if not low and not dd:
        x=(centers[1]+centers[2])/2 if len(centers)>2 else -1.306
        plate(x,3.103,.644,.137,'rubber',.038,.017)
        if not m.lod:
            for j in range(9):
                plate(x+(j-4)*.059,3.103,.029,.051,'lamp' if j>2 else 'orange',.043)
    if sg==1:
        m.part='end bellows'
        if not cab:skin(m,'x',1,(h-.199,0,2.129),1.228,2.324,'rubber',.097)
        skin(m,'x',-1,(-h+.199,0,2.129),1.23,2.327,'rubber',.097)

def detail(m,d):
    if m.lod==2:return
    # Fine, dark reveals avoid flat window and end transitions. Shared
    # mechanical fasteners are independent of the door and body datums.
    L=d['half'];w=d['w']
    m.part='drip rail and end cap'
    for side in (-1,1):
        offsets=(-1,1) if not d['cab'] else (-1,)
        for e in offsets:
            m.box(e*(L-.59),side*(w+.018),2.16,.046,.021,1.937,'roof',.83)
            if not m.lod:
                m.box(e*(L-.58),side*(w+.035),2.16,.015,.019,1.951,'alloy',.96)
        if not d['dd']:
            m.box(-.238,side*(w+.027),3.291,2*L-1.794,.031,.021,'alloy',.89)
            m.box(-.178,side*(w-.084),1.073,2*L-1.037,.038,.041,'frame',.69)
        else:
            m.box(0.,side*(w+.009),2.084,10.835,.026,.047,'frame',.794)
        if not m.lod:
            m.part='door telltales and thresholds'
            for k,x in enumerate(door_centres(d)):
                half=.9 if d['wide'] else .428 if d['exp'] else .508 if d['dd'] else .65
                if not d['dd'] and not d['exp']:
                    m.box(x,side*(w+.056),2.072,.016,.017,1.917,'rubber',.666)
                for j in (-1,1):
                    m.box(x+half*j,side*(w+.05),2.112,.013,.011,1.912,'roof',.85)
                m.box(x,side*(w+.032),1.108,half*2,.086,.021,'frame',.79)
                m.box(x-.071+half,side*(w+.048),3.11,.127,.017,.046,'ink')
                m.box(x-.071+half,side*(w+.06),3.111,.086,.01,.018,'wine')
            m.part='end hoses and insulation'
            for j in (-1,1):
                m.rod((-L+.165,side*.644,1.201),(-L+.085,side*.692,1.251+.064*j),.012,'rubber',5)
    if not d['dd'] and not m.lod:
        m.part='roof harness'
        for s in (-1,1):
            for k in (-1,1):
                m.rod((s*1.684,k*.779,3.573),(s*(L-1.133),k*.779,3.597),.031,'frame',6)
                for x in (2.82,4.32,5.88,7.449):
                    m.box(s*x,k*.779,3.594,.072,.191,.05,'alloy')
    if not d['cab']:
        coupler(m,L)
    coupler(m,-L,-1)

def running(m,d):
    detail(m,d)
    m.part='equipment'
    m.box(0,0,1.008,d['length']-.586,2.536,.179,'undercar',.669)
    for s in [-1,1]:
        short=d['code']=='Keikyu1000'
        bogie(m,(6. if short else 6.9)*s,2.1,.43,not d['old'],1.435 if short else 1.067)
        if not d['dd']:
            for j in range(5 if not m.lod else 2):
                x=(-4.232+j*2.07) if not m.lod else (-2.44+j*4.82)
                length=1.798 if not m.lod else 4.53
                m.part='traction'
                m.box(x,.659*s,.698,length,1.001,.58,'frame' if j%2 else 'undercar',.751)
                if not m.lod:
                    m.panel('y',(x,1.172*s,.685),1.661,.461,.039,.05,'grille',steps=1)
                    for v in range(4):
                        skin(m,'y',s,(x,1.202*s,.564+v*.079),1.452,.021,'ink')
    if d['dd']:
        for x in (-7.56,7.51):cooler(m,x,3.932,2.079,1.338,.178,True)
    else:cooler(m,.45,3.58,4.311 if not d['old'] else 2.843,1.592,.316,not d['old'])
    # Collectors are instanced per car by the formation, including powered end cars.

def generate():
    setup()
    for i,code in enumerate(FAMILIES):
        if code in ('E1311000','E2337000','E233Boso','Keikyu1000'):continue
        roles=['Front','Rear']
        if code!='E1310':roles+=['Coach']
        if code in ('E2310','E231900'):roles+=['Six']
        if code=='E231s':roles+=['Double']
        for j,role in enumerate(roles):
            d=spec(code,role)
            for lod in range(3):
                m=Mesh('Opp'+code+'_'+role,lod)
                build(m,d)
                obj=m.build()
                obj.location=(-j*2120,-i*445,0)
                obj['prototype']=code
                obj['door_centres_m']=door_centres(d)
                obj['door_width_m']=1.8 if d['wide'] else .843 if d['exp'] else 1.006 if d['dd'] else 1.3
                datums(obj,d['length'],code,role)
    save('Traffic')
