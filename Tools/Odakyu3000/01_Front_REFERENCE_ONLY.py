import bpy,math,mathutils
from mathutils import Vector
scene=bpy.data.scenes.new('3268F • 3468')
bpy.context.window.scene=scene
scene.unit_settings.system='METRIC'
scene.render.resolution_x=1280
scene.render.resolution_y=800
scene.render.resolution_percentage=100
scene.render.engine='CYCLES'
scene.cycles.samples=3
scene.render.threads_mode='FIXED';scene.render.threads=1
scene.world=bpy.data.worlds.new('Daylight')
scene.world.color=(.64,.71,.8)
scene.render.image_settings.file_format='PNG'
def collection(n):
 c=bpy.data.collections.new(n);scene.collection.children.link(c);return c
import bpy
scene=bpy.context.scene
mats={m.name:m for m in bpy.data.materials if 'rgb' in m}
def mat(name,hexcolor,metallic=0.,rough=.4,emission=0.):
 if name in mats:return mats[name]
 rgb=int(hexcolor.lstrip('#'),16)
 m=bpy.data.materials.new(name)
 col=tuple(((float((rgb>>i)&255)/255.+.055)/1.055)**2.4 for i in (16,8,0))+(1.,)
 m.diffuse_color=col
 m.use_nodes=True
 bs=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
 bs.inputs['Base Color'].default_value=col;bs.inputs['Metallic'].default_value=metallic
 bs.inputs['Roughness'].default_value=rough
 if emission:
  bs.inputs['Emission Color'].default_value=col;bs.inputs['Emission Strength'].default_value=emission
 m['rgb']=rgb;m['metal']=metallic;m['rough']=rough;m['glow']=emission
 mats[name]=m
 return m
def put(o):
 target.objects.link(o)
 return o
def build_nose():
    import bpy, math
    from mathutils import Vector
    pi=math.pi
    from math import cos,sin
    steel=mat('Nose Satin silver','#c1c8ce',.59,.32)
    bright=mat('Nose Roll edge','#e7eef5',.58,.22)
    lip=mat('Nose Bead','#a8b2bd',.69,.31)
    seam=mat('Nose joints','#444f5a',.45,.45)
    dark=mat('Nose mask','#121926',.21,.24)
    rubber=mat('Nose rubber','#0c1118',.04,.48)
    black=mat('Nose lampwell','#080d14',.09,.33)
    ink=mat('Nose wiper arms','#252e3b',.58,.31)
    glass=mat('FrWindshieldGlass','#1e323d',.28,.135)
    blue=mat('Nose sky blue','#278ace',.23,.29,.12)
    white=mat('Nose pearl white','#f9fafb',.13,.36,.22)
    led=mat('Nose LED white','#eeeaff',0,.38,1.95)
    sign=mat('Nose LED blue','#143eb4',.08,.37,.51)
    lamp=mat('Nose projector','#fff9da',.08,.12,6)
    lens=mat('Nose lens','#bac7cc',.52,.145)
    marker=mat('Nose marker','#758697',.31,.16)
    skirt=mat('Nose skirt','#a8b4be',.38,.47)
    iron=mat('Nose coupler steel','#626972',.64,.43)
    def mesh(n,v,f,m,s=False):
        me=bpy.data.meshes.new(n)
        me.from_pydata(v,[],f)
        me.materials.append(m)
        if s:
            for p in me.polygons: p.use_smooth=True
        me.update()
        ob=bpy.data.objects.new(n,me)
        put(ob)
        return ob
    def plate(n,x,d,P,m):
        N=len(P)
        if sum(a[0]*b[1]-a[1]*b[0] for a,b in zip(P,P[1:]+P[:1]))<0: P=P[::-1]
        v=[(i,y,z) for i in (x-d,x) for y,z in P]
        f=[tuple(range(N-1,-1,-1)),tuple(range(N,2*N))]
        f.extend((j,(j+1)%N,(j+1)%N+N,j+N) for j in range(N))
        return mesh(n,v,f,m)
    def rect(n,x,d,y,z,w,h,m,r=0):
        P=[]
        r=min(r,h*.49,w*.49)
        if r:
            for j,(a,b) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
                for k in range(5):
                    t=(j+k/4)*pi/2
                    P.append((y+a*(w/2-r)+r*cos(t),z+b*(h/2-r)+r*sin(t)))
        else: P=[(y+w*a/2,z+h*b/2) for a,b in ((1,1),(-1,1),(-1,-1),(1,-1))]
        return plate(n,x,d,P,m)
    def rod(n,A,B,r,m,K=8):
        A,B=Vector(A),Vector(B)
        t=(B-A).normalized()
        u=t.orthogonal().normalized()
        v=t.cross(u)
        p=[tuple(c+r*(cos(2*pi*i/K)*u+sin(2*pi*i/K)*v)) for c in (A,B) for i in range(K)]
        f=[tuple(range(K-1,-1,-1)),tuple(range(K,2*K))]+[(i,(i+1)%K,K+(i+1)%K,K+i) for i in range(K)]
        return mesh(n,p,f,m)
    def disc(n,x,y,z,r,d,m,K=20):
        rod(n,(x-d,y,z),(x,y,z),r,m,K)
    # CCW profile, continuous rolled edges with a genuine opening.
    def contour(x,w,b,t,r,drop=.21,rb=.04):
        H=[(x,0,b),(x,w-rb,b)]
        for i in range(1,6):
            a=pi*.1*i
            H.append((x,w-rb+rb*sin(a),b+rb*(1-cos(a))))
        H.append((x,w,t-drop))
        for i in range(1,9):
            a=pi*i/16
            H.append((x,w-r+r*cos(a),t-drop+(drop-.064)*sin(a)))
        for j in (.75,.5,.25,0): H.append((x,(w-r)*j,t-.064*j*j))
        return H+[(x,-y,z) for x,y,z in H[-2:0:-1]]
    rings=[
        (9.47,1.393,1.125,3.65,.218,.21,.004),
        (9.655,1.393,1.125,3.65,.218,.21,.004),
        (9.723,1.384,1.124,3.645,.215,.21,.006),
        (9.779,1.362,1.123,3.628,.205,.21,.009),
        (9.820,1.334,1.122,3.601,.196,.21,.016),
        (9.844,1.305,1.125,3.57,.185,.21,.025),
        (9.850,1.280,1.147,3.545,.181,.21,.037),
        (9.85,1.248,1.407,3.523,.176,.21,.051),
        (9.848,1.235,1.421,3.512,.174,.21,.051),
        (9.838,1.225,1.431,3.502,.171,.21,.046),
        (9.826,1.221,1.435,3.498,.169,.21,.044),
        (9.828,1.210,1.447,3.486,.166,.21,.042)]
    # Match the roof extrusion at its aft seam.
    L=[contour(*q) for q in rings]
    for ring in L[:2]:
        roof=[(1.393,3.44),(1.3865,3.465),(1.38,3.49),(1.36,3.5125),(1.34,3.535),(1.30,3.5525),(1.26,3.57),(1.18,3.5825),(1.10,3.595),(.8,3.622),(.4,3.643),(.2,3.6465),(0,3.65)]
        for j,(y,z) in enumerate(roof,7):
            x=ring[0][0]
            ring[j]=(x,y,z)
            ring[-j]=(x,-y,z)
    N=len(L[0])
    shell=mesh('FrRolledStainless',sum(L,[]),[(i*N+j,i*N+(j+1)%N,(i+1)*N+(j+1)%N,(i+1)*N+j) for i in range(len(L)-1) for j in range(N)],steel,True)
    for m in [bright,lip,rubber]: shell.data.materials.append(m)
    for p in shell.data.polygons:
        i=p.index//N
        p.material_index=3 if i==10 else 2 if i==9 else 1 if i in (5,7) else 0
    # Black mask has a domed top, and a split opening.
    P=[(y,z) for x,y,z in L[-1]]
    plate('FrHeader',9.828,.049,P[7:-6]+[(-1.21,2.98),(1.21,2.98)],dark)
    plate('FrApron',9.828,.05,P[-6:]+P[:7]+[(1.21,2.104),(-1.21,2.104)],dark)
    for y,w in [(-1.182,.056),(-.414,.055),(1.182,.056)]:
        rect('FrPost',9.832,.075,y,2.543,w,.914,dark,.006)
    for y,w in [(-.798,.718),(.384,1.544)]:
        rect('FrWindshieldGlass',9.820,.007,y,2.542,w,.883,glass,.014)
        for e in [-1,1]:
            rect('FrPaneSeal',9.827,.015,y+e*(w/2-.006),2.542,.012,.883,rubber)
        rect('FrPaneSeal',9.827,.014,y,2.111,w,.014,rubber)
        rect('FrPaneSeal',9.827,.014,y,2.974,w,.014,rubber)
    rect('FrTransom',9.838,.019,0,2.984,2.36,.031,ink,.006)
    rect('FrTransomLip',9.839,.007,0,2.996,2.344,.005,seam)
    rect('FrBlueBand',9.831,.005,0,1.813,2.39,.047,blue,.013)
    # Independent, recessed head and tail lights.
    for S in (-1,1):
        y=S*.851
        rect('FrLightLip',9.832,.015,y,3.168,.478,.216,ink,.028)
        rect('FrLightCell',9.835,.012,y,3.168,.457,.199,black,.019)
        rect('FrTailRim',9.84,.01,S*.975,3.166,.143,.117,seam,.014)
        rect('FrTailLens',9.842,.005,S*.975,3.166,.124,.1,marker,.012)
        for i in range(5):
            rect('FrTailFlute',9.844,.004,S*.975,3.13+i*.018,.111,.003,lens)
        for j in range(2):
            a=S*(.686+j*.086)
            for k,(r,m) in enumerate(((.044,iron),(.038,rubber),(.032,lens if j==0 else seam),(.025,lamp if j==0 else black))):
                disc('FrProjector',9.838+k*.003,a,3.166,r,.006,m)
            disc('FrGlint',9.85,a-.01,3.18,.008,.004,white)
    for y in (-.808,0,.808):
        rod('FrGrab',(9.862,y-.092,1.907),(9.862,y+.092,1.907),.008,ink)
        for s in (-1,1): disc('FrGrabPost',9.865,y+s*.092,1.907,.011,.043,ink)
    for i,(a,b,c) in enumerate([((-.825,2.),(-.615,2.38),(-.472,2.614)),((.466,1.946),(.04,2.231),(-.304,2.305)),((.966,1.946),(.566,2.223),(.145,2.316))]):
        disc('FrPivot',9.88,*a,.025,.06,rubber)
        disc('FrPivotCap',9.886,*a,.014,.009,seam)
        for l in (0,-.03 if not i else -.012):
            rod('FrWiperArm',(9.879,a[0]+l,a[1]),(9.863,b[0]+l,b[1]),.008,ink)
        D=(b[0]*1.8-c[0]*.8,b[1]*1.8-c[1]*.8)
        for x,m,r in ((9.844,rubber,.010),(9.856,ink,.007)):
            rod('FrBlade',(x,*D),(x,*c),r,m)
        disc('FrBladeJoint',9.876,*b,.011,.032,seam)
    # Train type and destination, individually drawn LED cells on one mesh.
    rect('FrSignCasing',9.834,.04,0,3.188,.797,.309,black,.017)
    rect('FrType',9.837,.007,-.240,3.188,.284,.29,sign,.009)
    def bits(rows): return {(i,j) for j,b in enumerate(rows) for i in range(5) if b&(16>>i)}
    font={
        'L':[16,16,16,16,16,16,31],'o':[0,0,14,17,17,17,14],
        'c':[0,0,15,16,16,16,15],'a':[0,0,14,1,15,17,15],
        'l':[12,4,4,4,4,4,14],'S':[15,16,16,14,1,1,30],
        'h':[16,16,22,25,17,17,17],'i':[4,0,12,4,4,4,14],
        'n':[0,0,22,25,17,17,17],'j':[2,0,6,2,2,18,12],
        'u':[0,0,17,17,17,19,13],'k':[16,16,18,20,24,20,18]}
    strokes={
        '各':[[5,0,1,4],[4,2,12,2,9,5,5,7,0,8],[4,3,7,5,11,7,14,8],[3,14,3,9,11,9,11,14],[3,13,11,13]],
        '停':[[3,0,2,3,0,6],[2,4,2,14],[9,0,9,1],[5,2,14,2],[6,4,12,4,12,6,6,6,6,4],[4,10,4,8,14,8,14,10],[6,10,12,10],[9,10,9,14,7,14]],
        '車':[[1,2,13,2],[2,4,12,4,12,10,2,10,2,4],[2,7,12,7],[0,12,14,12],[7,0,7,14]],
        '新':[[4,0,4,2],[0,2,8,2],[2,3,3,5],[6,3,5,5],[0,6,8,6],[0,8,7,8],[4,6,4,14],[3,9,0,12],[5,9,7,11],[14,0,9,2,9,10,7,14],[9,6,14,6],[12,6,12,14]],
        '宿':[[7,0,7,1],[0,4,0,2,14,2,14,4],[4,4,0,9],[2,7,2,14],[5,5,14,5],[10,5,9,7],[6,14,6,7,13,7,13,14],[6,10,13,10],[6,13,13,13]]}
    def glyph(ch):
        if ch in font: return bits(font[ch])
        dots=set()
        for path in strokes[ch]:
            for i in range(0,len(path)-2,2):
                x,y,a,b=path[i:i+4]
                N=max(abs(a-x),abs(b-y))
                for j in range(N+1): dots.add((round(x+(a-x)*j/N),round(y+(b-y)*j/N)))
        return dots
    V,F=[],[]
    def message(msg,y,z,p,q,step):
        for h,ch in enumerate(msg):
            for a,b in sorted(glyph(ch)):
                cy=y+(h*step+a)*p
                cz=z-b*q
                L=len(V)
                V.extend((9.841,cy+p*u*.435,cz+q*v*.435) for u,v in ((-1,-1),(1,-1),(1,1),(-1,1)))
                F.append((L,L+1,L+2,L+3))
    message('各',-.369,3.318,.00825,.006,17)
    strokes['駅']=[[6,0,1,0,1,8,6,8,5,14,4,14],[1,3,5,3],[1,5,5,5],[4,0,4,8],[0,10,0,13],[2,10,2,12],[4,10,4,11],[7,14,8,10,8,1,13,1,13,7,8,7],[10,7,11,10,14,14]]
    message('駅',-.22875,3.318,.00825,.006,17)
    message('停車',-.369,3.218,.00825,.006,17)
    message('Local',-.363,3.109,.0088,.008,6)
    message('新宿',-.055,3.288,.0105,.0094,21)
    message('Shinjuku',-.062,3.105,.0091,.0087,6)
    mesh('FrShinjukuLocal',V,F,led)
    # Front fleet number and soft-edged wordmark
    def polyline(n,C,W,M,x=9.836,closed=False):
        verts=[]; tri=[]
        for a,b in zip(C,C[1:]+(C[:1] if closed else [])):
            dy,dz=b[0]-a[0],b[1]-a[1]
            mag=math.hypot(dy,dz)
            if mag<.00001: continue
            yy,zz=dz/mag*W/2,-dy/mag*W/2
            L=len(verts)
            verts.extend((x,y+yy*s,z+zz*s) for (y,z),s in ((a,1),(b,1),(b,-1),(a,-1)))
            tri.append(tuple(range(L,L+4)))
        for y,z in C:
            L=len(verts)
            verts.extend((x,y+W*.5*cos(t*pi/5),z+W*.5*sin(t*pi/5)) for t in range(10))
            tri.append(tuple(range(L,L+10)))
        mesh(n,verts,tri,M)
    def oval(y,z,w,h):
        return [(y+w*cos(pi*i/10),z+h*sin(pi*i/10)) for i in range(20)]
    number=mat('Nose aluminum digits','#c5c6c6',.35,.39,.1)
    def num(i,coords,closed=False): polyline('Fr3468',[(-1.074+.102*i+y*.037,1.729+z*.04) for y,z in coords],.019,number,closed=closed)
    num(0,[(-.91,.65),(-.54,.96),(.44,.96),(.78,.77),(.8,.38),(.36,.06),(-.08,.03),(.44,.03),(.9,-.32),(.83,-.75),(.38,-.96),(-.52,-.94),(-.96,-.61)])
    num(1,[(.52,-1),(.52,.99),(.23,.99),(-1,-.23),(-1,-.37),(.96,-.37)])
    num(2,[(.75,.75),(.36,.98),(-.32,.98),(-.73,.73),(-.89,.29),(-.89,-.34)])
    num(2,oval(0,-.4,.87,.57),True)
    num(3,oval(0,.47,.76,.48),True)
    num(3,oval(0,-.47,.87,.51),True)
    # Split delta emblem.
    outside=[(.513,1.69),(.522,1.716),(.549,1.722),(.596,1.714),(.664,1.687),(.668,1.67),(.641,1.606),(.625,1.58),(.608,1.582),(.565,1.616),(.53,1.655)]
    inside=[(.581,1.685),(.583,1.691),(.59,1.691),(.61,1.686),(.647,1.672),(.649,1.664),(.632,1.633),(.625,1.618),(.62,1.617),(.608,1.625),(.592,1.656)]
    mesh('FrEmblem',[(9.837,y,z) for y,z in outside+inside],[(i,i+11,11+(i+1)%11,(i+1)%11) for i in range(11)],white)
    for i,ch in enumerate('odakyu'):
        c=.721+i*.069
        def mark(C,closed=False): polyline('FrLetter',[(c+y*.024,1.641+z*.018) for y,z in C],.012,white,closed=closed)
        if ch in 'oda': mark(oval(0,0,.96,.92),True)
        if ch in 'da': mark([(1,-.96),(1,2.19 if ch=='d' else 1)])
        if ch=='k': mark([(-.94,2.1),(-.94,-.98)]); mark([(.85,1),(-.87,-.21)]); mark([(-.03,.33),(.91,-.97)])
        if ch=='y': mark([(-1,.98),(0,-.93)]); mark([(1,.98),(-.37,-1.59),(-.92,-1.62)])
        if ch=='u': mark([(-.97,1),(-.97,-.53),(-.56,-.92),(.53,-.92),(.97,-.56),(.97,1)])
    # Sill wraps around both cheeks and steps up over the coupler.
    rect('FrSillBridge',9.866,.39,0,1.111,.75,.046,steel)
    rect('FrSillTag',9.868,.007,0,1.11,.098,.042,blue)
    for s in (-1,1):
        P=[(9.47,1.393),(9.658,1.393),(9.739,1.381),(9.802,1.355),(9.846,1.32),(9.866,1.27),(9.866,.373),(9.47,.373)]
        v=[(x,s*y,z) for z in (.98,1.134) for x,y in P]
        if s<0: v=v[:8][::-1]+v[8:][::-1]
        faces=[tuple(range(8)),tuple(range(15,7,-1))]+[(i,i+8,8+(i+1)%8,(i+1)%8) for i in range(8)]
        mesh('FrSillWrap',v,faces,steel)
        rect('FrSillBright',9.867,.015,.819*s,1.133,.891,.009,bright)
        rect('FrSillLower',9.86,.08,.814*s,.978,.882,.015,seam)
    rect('FrRecess',9.255,.03,0,.75,1.486,.68,rubber)
    # Splayed pilot lower corners; two curved wing plates, continuous bottom bridge.
    def skin(n,A,B,m,flip=False):
        k=len(A)
        f=[(i,i+1,i+1+k,i+k) for i in range(k-1)]
        return mesh(n,A+B,[tuple(reversed(face)) if flip else face for face in f],m)
    for s in (-1,1):
        T=[(9.742,.682,.974),(9.742,1.20,.974),(9.735,1.248,.974),(9.713,1.281,.974),(9.671,1.304,.974),(9.614,1.314,.974),(9.4,1.314,.974)]
        U=[(x,y,.522) for x,y,z in T]
        B=[(9.742,.682,.247),(9.739,.983,.247),(9.729,1.033,.247),(9.70,1.065,.247),(9.664,1.086,.247),(9.61,1.10,.247),(9.4,1.10,.247)]
        T,U,B=[[(x,s*y,z) for x,y,z in arr] for arr in (T,U,B)]
        skin('FrSkirtTop',U,T,skirt,s<0)
        skin('FrSkirtTaper',B,U,skirt,s<0)
        skin('FrSkirtReturn',[(9.39,s*.682,.247),(9.742,s*.682,.247)],[(9.39,s*.682,.974),(9.742,s*.682,.974)],iron,s<0)
        skin('FrSkirtUnder',[(x,s*.682,z) for x,y,z in B[1:]],B[1:],seam,s<0)
        # 3468, post-renewal: eased lower corners inside the coupler aperture.
        # Radius estimated from the 2023/24 3268F photographs, not a drawing.
        r=.040
        corner=[(s*.682,.522)]
        for j in range(7):
            angle=j*pi/12
            corner.append((s*(.682-r+r*cos(angle)),.522+r-r*sin(angle)))
        plate('FrPilotFillet',9.742,.300,corner,skirt)
        rect('FrPanelSeam',9.744,.004,s*.506,.384,.005,.274,seam)
        rect('FrPanelSeam',9.744,.004,s*.556,.384,.003,.274,lip)
        rect('FrPanelSeam',9.745,.005,s*1.154,.446,.004,.136,lip)
        rod('FrPilotCorner',(9.745,s*1.154,.378),(9.745,s*1.022,.257),.002,lip)
        rect('FrSkirtBoltTab',9.751,.054,s*1.233,.951,.054,.052,iron)
        disc('FrSkirtNut',9.759,s*1.233,.95,.013,.016,bright,6)
        for z in (.638,.822):
            rect('FrSkirtSideVent',9.567,.129,s*1.315,z,.009,.101,seam)
            for j in range(4):
                rect('FrSkirtSideRib',9.567,.129,s*1.321,z-.037+j*.024,.012,.008,lip)
        plate('FrCouplerBeam',9.684,.315,[(s*y,z) for y,z in ((.385,.98),(.575,.98),(.518,.768),(.424,.768))],iron)
        plate('FrCouplerBrace',9.697,.046,[(s*y,z) for y,z in ((.405,.967),(.54,.967),(.508,.787),(.448,.787))],skirt)
        rect('FrDamperFoot',9.708,.105,s*.48,.768,.117,.021,lip)
        disc('FrCrossBolt',9.806,s*.517,.697,.017,.033,bright,6)
        disc('FrCrossBolt',9.806,s*.439,.697,.012,.033,iron,6)
    rect('FrPilotBridge',9.742,.30,0,.3845,1.364,.275,skirt)
    rect('FrServicePanel',9.743,.006,-1.003,.77,.24,.31,lip,.009)
    rect('FrServiceLid',9.745,.004,-1.003,.77,.233,.305,skirt,.009)
    for y in (-1.069,-.938):
        rod('FrHinge',(9.755,y-.021,.613),(9.755,y+.021,.613),.008,lip)
    # Coupler shaft, collar, lock head, reliefs, and receiver.
    plate('FrFloatingBeam',9.79,.141,[(-.546,.733),(-.143,.756),(.143,.756),(.546,.733),(.546,.656),(.139,.676),(-.139,.676),(-.546,.656)],lip)
    rect('FrCouplerSeat',9.911,.327,0,.74,.333,.067,iron,.013)
    rect('FrCouplerSlide',9.94,.298,0,.766,.391,.017,lip,.004)
    disc('FrShaft',9.935,0,.872,.093,.725,iron)
    disc('FrFlange',9.795,0,.872,.133,.045,seam)
    disc('FrCouplerRing',9.943,0,.872,.122,.062,iron)
    rect('FrHead',10.015,.131,0,.878,.312,.233,iron,.016)
    rect('FrLockBody',10.037,.061,.014,.873,.266,.196,seam,.023)
    rect('FrReceiver',10.042,.024,.079,.863,.116,.134,black,.019)
    rect('FrReceiverEdge',10.054,.025,.143,.863,.023,.152,lip,.009)
    rect('FrUpperJaw',10.054,.053,.018,.969,.285,.062,iron,.008)
    rect('FrBottomJaw',10.058,.096,.006,.774,.322,.035,lip,.008)
    plate('FrLock',10.111,.097,[(-.161,.921),(-.081,.921),(-.028,.879),(-.057,.811),(-.129,.811),(-.166,.852)],iron)
    disc('FrLockCollar',10.12,-.092,.869,.048,.016,seam)
    disc('FrLockPin',10.127,-.092,.869,.023,.016,lip,8)
    for z in (.816,.921): disc('FrBolt',10.119,-.035,z,.014,.102,bright,6)
    disc('FrTopLatch',10.051,.007,.984,.032,.131,iron,14)
    for s in (-1,1):
        rod('FrBrakeHose',(9.288,s*.271,.966),(9.527,s*.308,.619),.026,rubber)
        rod('FrBrakeHose',(9.527,s*.308,.619),(9.406,s*.484,.519),.026,rubber)
target=nose=collection('01 • Front 3468')
build_nose()
print(len(nose.objects))
