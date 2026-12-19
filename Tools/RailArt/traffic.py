"""Passing trains. All measurements except sourced dimensions are editable
estimates. LOD0 uses formed end masks, recessed dark window bezels, separate
door leaves and mechanical running gear. Opaque windows keep the cost bounded.
See docs/AstraTrafficPlan.md for identification and historical limitations.
"""
from math import pi,cos,sin
from mesh import Mesh,setup,save
from fittings import skin,light,ring,bogie,coupler,plane
from cars import cooler
# Vehicle half width, basic body, cab frame, waist bands (lower to upper).
FAMILIES={
    'E231s':(1.475,'metal','trim',('orange','green')),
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
    lead=role in ('Front','Rear')
    length=18. if code=='Keikyu1000' else 20.
    if lead:length={'Metro05':20.27,'Metro07':20.07,'Metro15000':20.52}.get(code,length)
    return dict(length=length,half=length/2,code=code,role=role,w=w,shell=shell,frame=frame,paint=paint,
                cab=role in ('Front','Rear'),dd=code=='215' or role=='Double',
                old=code in ('115','Metro5000'),exp=code=='E257500',
                metro=code.startswith('Metro'),wide=code=='Metro15000')
def door_centres(d):
    if d['code']=='Keikyu1000':return [-6.47,-.43,5.51] if d['cab'] else [-6.36,0.,6.36]
    if d['exp']:return [-8.02,6.09] if d['role']=='Front' else [-8.02]
    if d['dd']:return [-7.77,6.14 if d['cab'] else 7.77]
    if d['code']=='115':return [-7.,-.26,6.48] if d['cab'] else [-7.,0,7.]
    if d['role']=='Six':return [-8,-4.8,-1.6,1.6,4.8,8]
    if not d['cab']:return [-7.305,-2.435,2.435,7.305]
    if d['code']=='Metro07':return [-7.75,-3.08,1.61,6.22]
    if d['wide']:return [-7.74,-3.08,1.58,6.24]
    return [-7.68,-2.97,1.74,6.45]
def body(m,d):
    h=d['w'];double=d['dd'];cab=d['cab'];code=d['code'];extra=d['half']-10
    m.part='formed body'
    base=3.53 if double else 3.23
    roof=3.96 if double else 3.625
    bottom=.32 if double else 1.02
    def cross(x,cut=0):
        side=[(h-.111,bottom),(h-.065,bottom+.13),(h-.025,1.36),(h,1.71),(h,base)]
        for k in range(1,8 if not m.lod else 4):
            a=k*pi/16*(1 if not m.lod else 2)
            y=h*(cos(a)**.64)
            side.append((y,base+(roof-base)*sin(a)**.94))
        pts=side+[(0,roof)]+[(-y,z) for y,z in side[::-1]]
        return [(x-rake*max(0,z-1.79) if x>9.39+extra else x,y*(1-cut),z) for y,z in pts]
    rake=(.24 if d['exp'] else .145 if code in ('Metro05','Metro07','215') else .018 if d['old'] else .066) if cab else 0
    m.shell([cross(-9.77-extra,.038),cross(-9.645-extra),cross((9.365 if cab else 9.645)+extra),
             cross(9.64+extra,.015),cross(9.756+extra,.056 if cab else .038)],d['shell'],smooth=True)
    if double:
        for sg in [-1,1]:
            m.box(0,sg*(h-.016),2.125,11.25,.053,.113,'frame')
    if not m.lod:
        for sg in [-1,1]:
            m.rod((-9.62-extra,sg*h,base),(9.39+extra,sg*h,base),.026,'trim',6)
            for i in range(4):
                y=sg*(.136+i*.212)
                m.rod((-9.55-extra,y,roof-.075*y*y),(9.32+extra,y,roof-.075*y*y),.023,'alloy',5)
    return rake


def sides(m,d,sg):
    w=d['w'];code=d['code'];low=m.lod==2;cab=d['cab'];old=d['old']
    extra=d['half']-10
    end=(9.35 if cab else 9.61)+extra
    def plate(x,z,b,h,mat,t=.012,r=.0):
        skin(m,'y',sg,(x,sg*(w+t),z),b,h,mat,0 if low else r)
    m.part='colour breaks'
    if code=='Keikyu1000':
        plate(-.083,2.401,17.05,1.155,'white',.005,.06)
    elif code=='115':
        plate(-.083,2.424,19.05,1.31,'cream',.005,.06)
    elif d['dd']:
        plate(-.081,2.093,19.06,.156,d['paint'][0],.014)
        if code=='215':plate(-.123,3.062,18.94,1.032,'frame',.011)
        else:plate(-.081,2.247,19.06,.125,d['paint'][1],.012)
    elif d['exp']:
        plate(-.105,2.227,19.01,1.081,'ink',.008,.121)
        plate(-.105,1.337,19.01,.514,'blue',.008)
        plate(-.105,1.632,19.01,.084,'yellow',.009)
    else:
        colors=d['paint'];n=len(colors);same=code=='Metro5000'
        if same and not m.lod:
            for i in range(13):plate(-.105,1.09+i*.034,18.98,.015,'frame',.004)
        z=1.482
        for j,color in enumerate(colors):
            height=[.23] if n==1 else [.094,.133] if n==2 else [.043,.037,.17]
            plate(-.107,z+height[j]/2,18.99+2*extra,height[j],color,.011)
            z+=height[j]
        if not same:plate(-.107,3.14,19.01+2*extra,.081,colors[-1],.008)
    m.part='windows'
    def window(x,z,b,h,split=False,across=False):
        if b<.2:return
        if not low:
            plate(x,z,b+.071,h+.069,'ink',.021,.094)
            if not m.lod:ring(m,'y',sg,(x,sg*(w+.021),z),b+.083,h+.081,.099,.017,.018,'trim',n=2)
        plate(x,z,b,h,'cabglass' if d['exp'] else 'glass',.025,.064)
        if not low:
            if split:plate(x,z,.044,h,'alloy',.04)
            if across:plate(x,z+.066,b,.038,'trim',.041)
        if not m.lod:
            plate(x,z+h*.395,b*.95,.022,'skyblue',.039)
            if b>1.2 and not d['exp']:
                plate(x,z-h*.418,b*.89,.076,'cloth' if code=='2092000' and cab else 'frame',.041)
    centers=door_centres(d)
    dw=1.8 if d['wide'] else .843 if d['exp'] else 1.006 if d['dd'] else 1.3
    start=-9.62-extra
    for i,door in enumerate(centers+[(7.472 if cab else 9.62)+extra+dw/2]):
        a=start;b=door-dw*.5;mid=(a+b)*.5
        m.part='windows'
        if d['dd'] and i==1:
            a=max(-6.51,a+.08);b=min(b-.08,6.51)
            count=7 if code=='215' else 8
            pitch=(b-a)/count
            for j in range(count):
                x=a+(j+.5)*pitch
                window(x,2.997,pitch-.152,.77)
                if not (cab and code=='215'):window(x,1.148,pitch-.159,.826)
                else:
                    plate(x,1.122,pitch-.174,.658,'grille',.022,.041)
                    if not m.lod:
                        for k in range(7):plate(x,.891+k*.079,pitch-.22,.023,'trim',.027)
        elif d['exp'] and b-a>3:
            cnt=round((b-a)/1.08);pitch=(b-a)/cnt
            for j in range(cnt):window(a+(j+.5)*pitch,2.284,pitch-.073,.885)
        elif b-a>.55:
            if code=='115' and b-a>3:
                pitch=(b-a-.46)/3
                for k in range(3):window(a+.23+(k+.5)*pitch,2.41,pitch-.1,.981,False,True)
            else:
                space=.31 if code=='209900' else .41 if d['wide'] else .55
                bw=min(3.07,b-a-space)
                window(mid,2.391,bw,.962 if not old else .84,bw>1.85 and code!='209900',old)
        if i==len(centers):break
        start=door+dw*.5
        m.part='sliding doors'
        plate(door,2.112,dw+.098,2.023,'rubber',.038,.056)
        count=1 if d['exp'] or d['dd'] else 2
        face='wine' if code=='215' else 'white' if d['exp'] else 'cream' if code=='115' else 'trim'
        for j in range(count):
            tx=door+dw*((j+.5)/count-.5)
            plate(tx,2.114,dw/count-.015,1.967,face,.043,.022)
            if code=='Keikyu1000':
                plate(tx,1.433,dw/count-.018,.747,'red',.045)
                plate(tx,2.392,dw/count-.018,1.148,'white',.045)
            if code=='115':plate(tx,1.45,dw/count-.018,.64,'navy',.045)
            if d['exp']:plate(tx,1.394,dw/count-.018,.486,'blue',.045)
            if code in ('Metro07','Metro05','Metro15000','E1310'):
                plate(tx,1.613,dw/count-.021,.175,d['paint'][-1],.045)
            wh=.632 if code=='Metro5000' else .9
            ww=min(.603,dw/count-.193)
            if not low:plate(tx,2.411,ww+.061,wh+.065,'rubber',.046,.089)
            plate(tx,2.411,ww,wh,'glass',.05,.067)
        if not m.lod:
            m.box(door,sg*(w+.045),3.148,dw+.145,.091,.034,'trim')
            m.box(door,sg*w,1.098,dw+.142,.125,.048,'frame')
            if i==1:plate(door+.72,3.215,.048,.106,'red',.045,.01)
    if cab:
        m.part='crew'
        x=(8.09 if code!='Metro07' else 7.935)+extra
        plate(x,2.122,.674,1.969,'ink',.013,.035)
        plate(x,2.122,.63,1.922,'cream' if code=='115' else d['shell'],.017,.018)
        window(x,2.49,.454,.802)
        window((8.954 if code!='Metro07' else 8.837)+extra,2.522,.688 if code!='Metro07' else .849,.927)
        if not m.lod:
            m.rod((x-.371,sg*(w+.056),1.39),(x-.371,sg*(w+.056),2.228),.019,'trim',6)
            plate(x-.203,1.831,.139,.042,'ink',.048)
    if sg==-1:return
    m.part='end bellows'
    if not cab:skin(m,'x',1,(9.814+extra,0,2.129),1.228,2.324,'rubber',.097)
    skin(m,'x',-1,(-9.815-extra,0,2.129),1.23,2.327,'rubber',.097)


def nose(m,d,rake):
    code=d['code'];width=d['w']*2-.044;end=d['half']-(.331 if d['exp'] else .163)
    old=d['old'];modern=code in ('E1310','Metro15000','E1311000')
    portal=code=='Keikyu1000' or old or modern or d['metro'] or d['exp'] or code=='215'
    def xx(z,off=0):return end+off-rake*max(0,z-1.79)
    def face(y,z,b,h,mat,t=.01,r=.01,slant=True):
        skin(m,'x',1,(xx(z,t),y,z),b,h,mat,r,-rake if slant else 0,n=[5,3,1][m.lod])
    m.part='formed cab'
    z=2.278;H=2.594 if not d['dd'] else 2.879
    # A hand loft provides a continuous nose with a rounded roof crown and
    # an upright foot. Shape the border independently from the inner glass.
    from mesh import rounded
    corner=.226 if old else .422 if code=='Metro07' else .264
    rows=[]
    for t,e in [(-.512,.01),(-.171,0),(-.084,.014),(-.026,.045),(0,.106)]:
        p=rounded(width-e*2,H-e*2,corner-e*.5,6 if not m.lod else 3)
        rows.append([(xx(z+v,t),u,z+v) for u,v in p])
    if d['exp']:
        # The strongly raked end mask folds at the sill. Project the caps
        # across the whole YZ plane, independently of the edge tangents.
        for cap in (rows[0][::-1],rows[-1]):
            m.face(cap,d['frame'],[(.5+y/width,.5+(h-z)/H) for _,y,h in cap])
        for a,b in zip(rows,rows[1:]):
            for j in range(len(a)):
                k=(j+1)%len(a)
                m.face([a[j],a[k],b[k],b[j]],d['frame'],[(0,0),(1,0),(1,1),(0,1)],smooth=True)
    else:m.shell(rows,d['frame'],True,True)
    if old:
        if code=='115':
            face(0,1.433,width-.089,.707,'navy',.021,.036)
            face(0,3.222,2.271,.188,'navy',.024,.088)
        else:face(0,1.642,width-.141,.294,'skystripe',.024)
    else:
        face(0,2.565,width-.274,1.737 if not d['dd'] else 1.897,'ink',.063,.284 if code=='Metro07' else .164)
        if code=='215':face(0,1.438,width-.226,.598,'sage',.069,.044)
        elif d['exp']:face(0,1.502,width-.155,.819,'blue',.049,.183)
        else:
            acc=1.342
            for i,band in enumerate(d['paint']):
                dz=.307 if len(d['paint'])==1 else .099 if len(d['paint'])==3 else .151
                face(0,acc+dz/2,width-.229,dz,band,.076,.016)
                acc+=dz
    if code in ('E1310','E1311000'):
        for s in (-1,1):
            for j in range(9):
                for k in range(3):
                    if m.lod==0 or k==1:
                        face(s*(.518+j*.078),1.388+k*.086,.052,.052,['blue','skyblue','white'][(j+k*2)%3],.085,.026)
    if portal:
        center=-.376 if d['metro'] and not old else 0.
        ydoor=.693 if code!='215' else .747
        face(center,2.182,ydoor+.09,2.192,'rubber',.136,.045)
        face(center,2.18,ydoor,2.141,d['frame'] if old else 'frame' if code=='215' else 'ink',.153,.038)
        face(center,2.502,ydoor-.132,.937,'cabglass',.18,.065)
        face(center,1.541,ydoor-.041,.758,d['shell'] if code!='E1310' else 'skystripe',.163,.016)
        if not m.lod:
            face(center,1.159,.488,.028,'trim',.189)
            face(center-.207,1.854,.114,.039,'trim',.189)
        windows=[(-width*.43,center-ydoor*.5-.07),(center+ydoor*.5+.07,width*.43)]
    else:windows=[(-width*.421,width*.421)]
    for a,b in windows:
        mid=(a+b)*.5
        face(mid,2.56,b-a,1.012,'rubber',.092,.087)
        face(mid,2.577,b-a-.078,.924,'glass',.103,.064)
        if not m.lod:
            face(mid,2.189,b-a-.119,.098,'darkglass',.111,.009)
    if code=='115':
        face(0,3.279,.68,.211,'rubber',.173,.043)
        face(0,3.28,.578,.141,'cream',.181,.019)
    else:
        face(.697,3.178,.833,.163,'display',.131,.012)
        if m.lod!=2:
            for k in range(12):
                face(.413+.052*k,3.179,.027,.056+.024*(k%3),'amber' if k<4 else 'lamp',.135,.003)
    for s in [-1,1]:
        m.part='wipers'
        if not m.lod:
            y=.821*s
            m.rod((xx(1.977,.143),y,1.977),(xx(2.504,.151),y*.794,2.504),.016,'rubber',6)
            m.rod((xx(2.183,.152),y*.906,2.183),(xx(2.847,.155),y*.68,2.847),.014,'ink',6)
        m.part='lamps'
        lightmat='red' if d['role']=='Rear' else 'led'
        if old:
            z=2.031 if code=='Metro5000' else 2.073
            light(m,xx(z,.129),s*1.031,z,.132,lightmat,skew=-rake)
            light(m,xx(1.361,.103),s*1.01,1.361,.081,'red' if d['role']=='Rear' else 'wine')
        elif d['exp'] or code=='215':
            y=.627 if code=='215' else 1.067
            face(s*y,1.927,.278,.821,'ink',.158,.127)
            for k in range(3):
                z=1.712+k*.21
                light(m,xx(z,.196),s*y,z,.082,lightmat if k else 'wine',skew=-rake)
        else:
            z=3.21 if code in ('E231s','E2337000','Keikyu1000') else 1.897 if not modern else 2.032
            y=.968 if not modern else 1.041
            face(s*y,z,.452 if not modern else .287,.193 if not modern else .393,'ink',.153,.072)
            if modern:
                face(s*y,z,.139,.279,lightmat,.174,.069)
            else:
                face(s*(y-.032),z,.264,.113,lightmat,.173,.037)
                face(s*(y+.147),z,.057,.106,'wine',.173,.027)
        m.part='fairing'
        m.panel('x',(d['half']-.463,.891*s,.729),.864,.641,.168,.427,'frame' if old else 'alloy',.079)
    coupler(m,d['half'],front=True)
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
            m.box(-.158,side*(w+.027),3.184,2*L-1.147,.034,.032,'alloy',.89)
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
    if d['role']=='Coach' and not d['dd']:
        m.part='current collector'
        for s in [-1,1]:
            y=s*.214
            m.rod((-5.77,y,3.622),(-4.475,y,4.122),.034,'frame',5)
            m.rod((-4.475,y,4.122),(-5.953,y,5.103),.025,'undercar',5)
            if d['old']:
                m.rod((-5.77,y,3.622),(-7.144,y,4.122),.034,'frame',5)
                m.rod((-7.144,y,4.122),(-5.953,y,5.103),.025,'undercar',5)
        m.box(-5.953,0,5.103,.205,1.641,.048,'ink')
def generate():
    setup()
    for i,code in enumerate(FAMILIES):
        if code in ('E1311000','E2337000','Keikyu1000'):continue
        roles=['Front','Rear']
        if code!='E1310':roles+=['Coach']
        if code in ('E2310','E231900'):roles+=['Six']
        if code=='E231s':roles+=['Double']
        for j,role in enumerate(roles):
            d=spec(code,role)
            for lod in range(3):
                m=Mesh('Opp'+code+'_'+role,lod)
                rake=body(m,d)
                for s in [-1,1]:sides(m,d,s)
                if d['cab']:nose(m,d,rake)
                running(m,d)
                obj=m.build()
                obj.location=(-j*2120,-i*445,0)
                obj['prototype']=code
                obj['door_centres_m']=door_centres(d)
                obj['door_width_m']=1.8 if d['wide'] else .843 if d['exp'] else 1.006 if d['dd'] else 1.3
                datums(obj,d['length'],code,role)
    save('Traffic')
