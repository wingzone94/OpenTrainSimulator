"""Parametric right of way and Japanese suburban kit. The track top is 242 mm.
Object origins are in metres at grade. GN sources remain editable in the .blend.
"""
import bpy,random
from mesh import Mesh,setup,save,OUT,pi,sin,cos,sqrt,requested
from fittings import skin,ring,cable,plane
from markings import mark
from lining import dress

def array_node(obj,element,count,pitch,start=0,variation=False):
    """Attach an editable Geometry Nodes array to the export mesh and realize on FBX export."""
    element.hide_render=True
    element.hide_set(True)
    ng=bpy.data.node_groups.new('OT / '+obj.name,'GeometryNodeTree')
    ng.interface.new_socket(name='Geometry',in_out='INPUT',socket_type='NodeSocketGeometry')
    ng.interface.new_socket(name='Geometry',in_out='OUTPUT',socket_type='NodeSocketGeometry')
    def node(kind,x,y):
        n=ng.nodes.new(kind);n.location=(x,y);return n
    link=ng.links.new
    src=node('NodeGroupInput',-880,360);dest=node('NodeGroupOutput',390,220)
    line=node('GeometryNodeMeshLine',-880,90)
    line.inputs['Count'].default_value=count
    line.inputs['Offset'].default_value=(pitch*100,0,0)
    line.inputs['Start Location'].default_value=(start*100,0,0)
    part=node('GeometryNodeObjectInfo',-880,-185)
    part.inputs['Object'].default_value=element
    inst=node('GeometryNodeInstanceOnPoints',-430,80)
    link(line.outputs['Mesh'],inst.inputs['Points'])
    link(part.outputs['Geometry'],inst.inputs['Instance'])
    if variation:
        r=node('FunctionNodeRandomValue',-660,-385);r.data_type='FLOAT_VECTOR'
        r.inputs['Min'].default_value=(.84,.85,.68)
        r.inputs['Max'].default_value=(1.16,1.15,1.28)
        link(r.outputs[0],inst.inputs['Scale'])
    real=node('GeometryNodeRealizeInstances',-175,80)
    link(inst.outputs[0],real.inputs[0])
    join=node('GeometryNodeJoinGeometry',70,220)
    link(src.outputs[0],join.inputs[0]);link(real.outputs[0],join.inputs[0])
    link(join.outputs[0],dest.inputs[0])
    mod=obj.modifiers.new('OT • '+element.name,'NODES');mod.node_group=ng
    obj['count']=count;obj['spacing_m']=pitch
def save_array(m,parts):
    obj=m.build(False)
    obj.hide_viewport=False
    for detail,n,pitch,x,variation in parts:
        part=detail.build(False)
        array_node(obj,part,n,pitch,x,variation)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.object.select_all(action='DESELECT');obj.select_set(True)
    bpy.context.view_layer.update()
    deps=bpy.context.evaluated_depsgraph_get()
    evaluated=obj.evaluated_get(deps).data
    assert len(evaluated.polygons)>len(obj.data.polygons) and len(evaluated.uv_layers)>0
    print('OTNodes',obj.name,len(evaluated.polygons),flush=True)
    if requested(m.name):
        bpy.ops.export_scene.fbx(filepath=str(OUT/(obj.name+'.fbx')),use_selection=True,axis_forward='-Y',
            axis_up='Z',global_scale=1.,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',use_mesh_modifiers=True,
            mesh_smooth_type='FACE',use_triangles=True,colors_type='SRGB',object_types={'MESH'},bake_anim=False,
            use_custom_props=False,path_mode='STRIP',use_metadata=False)
    obj.select_set(False)
    obj.hide_viewport=bool(m.lod);obj.hide_render=bool(m.lod)
    return obj

def track(m):
    far=m.lod==2
    rng=random.Random(234)
    # The shoulder and centre of the ballast are divided into short UV spans.
    steps=2 if far else 8 if m.lod else 12
    for i in range(steps):
        a=25*i/steps;b=25*(i+1)/steps
        for y0,z0,y1,z1 in [(-1.935,-.243,-1.305,.042),(-1.305,.042,1.305,.042),(1.305,.042,1.935,-.243)]:
            m.face([(a,y0,z0),(b,y0,z0),(b,y1,z1),(a,y1,z1)],'gravel',ao=[.86,.93,.90,.83])
    for side in [-1,1]:
        y=side*.566
        if not m.lod:
            m.prism('x',0,25,[(y+q,z) for q,z in [(-.071,.089),(.071,.089),(.071,.104),
                (.015,.126),(.012,.192),(.033,.203),(.033,.233),(.024,.242),(-.024,.242),
                (-.033,.233),(-.033,.203),(-.012,.192),(-.015,.126),(-.071,.104)]],'rust')
            m.box(12.5,y,.239,25,.054,.008,'trim')
        else:
            m.box(12.5,y,.152,25,.073,.17,'rust')
            skin(m,'z',1,(12.5,y,.242),25,.063,'trim')
    if far:return m.build()
    sleeper=Mesh('Prefab_Sleeper',m.lod)
    if m.lod:
        skin(sleeper,'z',1,(0,0,.081),.21,2.17,'concrete',ao=.76)
    else:
        sleeper.prism('x',-.117,.117,[(-1.075,.011),(1.075,.011),(1.041,.085),(.383,.085),
            (.235,.063),(-.235,.063),(-.383,.085),(-1.041,.085)],'concrete',.74)
        for side in [-1,1]:
            y=side*.566
            sleeper.box(0,y,.085,.196,.397,.01,'frame',.8)
            for k in [-1,1]:
                sleeper.box(0,y+.105*k,.112,.062,.085,.045,'rust')
                sleeper.rod((0,y+.125*k,.111),(0,y+.125*k,.146),.023,'rail',5)
    parts=[(sleeper,32,25/32,25/64,False)]
    if not m.lod:
        stone=Mesh('Prefab_Chips')
        for i in range(24):
            x=rng.uniform(-.433,.433);y=rng.uniform(-1.38,1.38);r=rng.uniform(.017,.047)
            z=.039-max(0,abs(y)-1.305)*.46
            a=(x-r,y+r*.317,z);b=(x+r*.118,y-r,z);c=(x+r,y+r*.49,z);d=(x,y,z+r*.691)
            for pts in [[a,b,d],[b,c,d],[c,a,d]]:stone.face(pts,rng.choice(['gravel','asphalt','concrete']),ao=.8)
        parts.append((stone,25,1,.5,False))
    return save_array(m,parts)

def crossarm(m):
    # A pair of concrete piers supporting a galvanised open truss.
    for y in [-3.326,7.326]:
        m.rod((0,y,-.31),(0,y,7.739),.137,'concrete',10 if not m.lod else 5)
        if m.lod>=2:continue
        m.rod((0,y,-.25),(0,y,.529),.231,'concrete',7)
        for z in [4.318,5.711,6.746,7.231]:
            m.rod((0,y,z),(0,y,z+.098),.152,'frame',8)
        m.box(0,y,2.025,.294,.262,.351,'white')
        mark(m,'caution',(-.149,y,2.053),.213,.083,sg=-1)
        if m.lod==0:
            for k in range(9):
                m.rod((-.026,y,2.94+.334*k),(-.289,y,2.94+.334*k),.014,'alloy',5)
    if m.lod==2:
        m.box(0,2,6.938,.202,10.878,.216,'frame')
        return
    for x in [-.169,.169]:
        for z in [6.746,7.231]:
            m.box(x,2,z,.049,10.934,.066,'alloy')
        for k in range(20):
            y=-3.29+k*.529
            z0,z1=(6.746,7.231) if k%2==0 else (7.231,6.746)
            if not m.lod or x>0:m.rod((x,y,z0),(x,y+.529,z1),.026,'frame',4)
            if not m.lod and k%2==0 and x>0:m.box(0,y,z1,.343,.043,.051,'alloy')
    for y,sg in [(0,-1),(4,1)]:
        m.rod((0,y,6.756),(0,y,6.104),.043,'frame',5)
        m.rod((0,y+3.32*sg,6.067),(0,y,5.65),.032,'frame',5)
        m.rod((0,y+3.32*sg,5.064),(0,y+1.19*sg,5.782),.035,'alloy',5)
        m.rod((0,y+.59*sg,5.717),(0,y,5.253),.023,'frame',5)
        if not m.lod:
            for k in range(5):
                z=6.24+.092*k
                m.rod((0,y,z),(0,y,z+.044),.124,'white',8)
                q=sg*(2.466+k*.101)
                m.rod((0,q+y,5.965),(0,q+y+.051*sg,5.971),.092,'render',7)
    m.rod((0,7.326,7.19),(0,8.06,7.35),.059,'frame',6)
    m.rod((0,7.929,7.3),(0,7.929,7.574),.073,'ivory',6)
def wire(m):
    for y in [0,4]:
        m.box(25,y,5.266,50,.022,.022,'bronze')
        def z(t):return 6.14-.319*4*t*(1-t)
        if m.lod==2:continue
        n=10 if not m.lod else 5
        for j in range(n):
            a=j/n;b=(j+1)/n
            m.rod((50*a,y,z(a)),(50*b,y,z(b)),.013,'ink',4,caps=False)
            if j:m.box(50*a,y,(5.275+z(a))/2,.015,.017,z(a)-5.275,'frame')
    if not m.lod:
        for off in [-.183,.183]:
            cable(m,(0,7.919+off,7.564),(25,7.919+off,6.153),(50,7.919+off,7.564),.017,'ink',8,4)
def signal(m):
    m.rod((0,0,-.281),(0,0,4.302),.101,'concrete',8)
    m.rod((0,0,-.29),(0,0,.27),.266,'concrete',7)
    m.panel('x',(-.156,0,4.282),.528,1.332,.249,.162,'ink',.019)
    ring(m,'x',-1,(-.241,0,4.282),.529,1.331,.248,.019,.003,'alloy')
    for k in range(3):
        z=4.676-.393*k
        m.rod((-.225,0,z),(-.305,0,z),.163,'rubber',14)
        light='pilot' if k==0 else 'darkglass'
        skin(m,'x',-1,(-.309,0,z),.244,.244,light,.12)
        if not m.lod:
            for i in range(12):
                def hood(a,x):
                    u=pi*(a/12*1.2-.10)
                    return (x,.152*cos(u),z+.152*sin(u))
                a,b,c,d=hood(i,-.274),hood(i+1,-.274),hood(i+1,-.547),hood(i,-.547)
                m.face([a,b,c,d],'frame');m.part='hood lining';m.face([d,c,b,a],'ink');m.part='structure'
    if not m.lod:
        m.box(-.128,0,3.183,.049,.48,.332,'white')
        mark(m,'chalk',(-.156,0,3.188),.38,.206,sg=-1)
        for s in [-1,1]:m.box(.292,s*.217,2.427,.028,.032,4.443,'alloy')
        for j in range(16):m.box(.292,0,.268+j*.273,.025,.487,.024,'alloy')
def marker(m):
    m.box(0,0,.921,.074,.074,2.363,'frame')
    m.panel('x',(-.063,0,1.884),.319,.522,.026,.063,'white')
    plane(m,'x',-1,(-.097,0,1.889),[(-.129,0),(0,-.225),(.129,0),(0,.225)],'orange')
    plane(m,'x',-1,(-.099,0,1.889),[(-.068,0),(0,-.117),(.068,0),(0,.117)],'white')
def fence(m):
    m.box(0,0,-.059,12.5,.336,.372,'concrete')
    m.box(0,0,.894,12.5,.039,.044,'frame')
    m.box(0,0,1.275,12.5,.062,.058,'alloy')
    if m.lod==2:return m.build()
    p=Mesh('Prefab_Fence',m.lod)
    p.box(0,0,.675,.053,.069,1.348,'frame')
    if not m.lod:
        for j in range(1,10):
            p.box(j*.25,0,.682,.009,.009,1.123,'alloy')
        for z in [.197,.476]:p.box(1.25,0,z,2.504,.018,.013,'alloy')
    return save_array(m,[(p,5,2.5,-6.25,False)])

# Architecture. Each prototype has a cheap third silhouette LOD.
def window(m,x,y,z,w,h,sg=-1,roof=False,shade=False,mat='glass'):
    skin(m,'y',sg,(x,y+sg*.023,z),w,h,mat)
    if m.lod==2:return
    m.box(x,y+.073*sg,z-h/2-.026,w+.157,.173,.061,'trim',.78)
    m.box(x,y+.044*sg,z,.057,.066,h,'alloy')
    if not m.lod:
        for sign in [-1,1]:
            m.box(x+sign*(w/2+.022),y+.041*sg,z,.064,.104,h+.044,'frame')
        m.box(x,y+.042*sg,z+h/2,w+.067,.107,.057,'frame')
        # Head shadow and recessed sliding sash. Adjacent glass catches
        # different amounts of sky without an extra transparent draw.
        skin(m,'y',sg,(x,y+sg*.029,z+h*.445),w-.065,h*.10,mat,ao=.51)
        m.box(x,y+.062*sg,z-h*.24,w,.047,.035,'alloy')
        if shade:
            skin(m,'y',sg,(x,y+sg*.032,z+.222*h),w-.063,h*.551,'fabric')
        if roof:
            m.box(x,y+.251*sg,z+h/2+.119,w+.461,.571,.069,'roof')
            for sign in [-1,1]:m.rod((x+w*.41*sign,y,z+h/2-.14),(x+w*.41*sign,y+.459*sg,z+h/2+.102),.022,'frame',4)
def hipped(m,x,y,z,l,w,height,mat,end=.28):
    a=l/2;b=w/2;c=a*end
    m.box(x,y,z-.066,l,w,.127,'frame',.74)
    for e in [-1,1]:
        pts=[(x-a,y+e*b,z),(x-c,y,z+height),(x+c,y,z+height),(x+a,y+e*b,z)]
        m.face(pts if e>0 else pts[::-1],mat)
        if end<1:
            pts=[(x+e*a,y-b,z),(x+e*a,y+b,z),(x+e*c,y,z+height)]
            m.face(pts if e>0 else pts[::-1],mat)
        if m.lod==0:
            for s in [-1,1]:
                m.rod((x+e*a,y+s*b,z),(x+e*c,y,z+height),.067,'frame',6)
            m.rod((x-a,y+e*b,z-.122),(x+a,y+e*b,z-.122),.069,'undercar',6)
    if not m.lod:m.rod((x-c,y,z+height),(x+c,y,z+height),.114,'roof',7)
def house(m,kind=0):
    material=['render','concrete','sage'][kind]
    h=[6.223,5.891,6.71][kind];x=[-.898,.791,0][kind]
    m.part='foundation'
    m.box(0,0,.204,8.16,7.12,.888,'concrete',.744)
    m.box(0,0,1.803,8,7,2.971,material)
    m.box(x,.412,(h+3.276)/2,6.248,6.392,h-3.276,material,.93)
    m.part='roof'
    hipped(m,x,.412,h,7.221,7.419,1.607 if kind!=1 else 2.267,['tiles','rust','roof'][kind],.295 if kind!=1 else .953)
    hipped(m,0,-.114,3.29,8.813,7.704,1.019,'roof')
    m.part='apertures'
    for s in [-1,1]:
        for i in [-1,1]:
            window(m,x+1.517*i,s*3.196+.412,h-1.444,1.921,1.497,s,True,i*kind==1,'glass' if s<0 else 'darkglass')
            if s>0 or i<0:window(m,2.071*i,s*3.5,1.914,2.24,1.695,s,True,kind==2)
        if m.lod<2:
            for j in [-1,1]:
                for zz,l in [(1.927,s*4.025),(h-1.375,x+s*3.139)]:
                    skin(m,'x',s,(l,1.57*j,zz),1.164,1.203,'glass')
                    m.box(l+s*.02,1.57*j,zz-.646,.152,1.282,.064,'alloy')
                    m.box(l+s*.032,1.57*j,zz,.041,.051,1.211,'trim')
    skin(m,'y',-1,(1.664,-3.523,1.446),1.424,2.141,'brown')
    if m.lod==2:return
    m.part='porch'
    m.box(1.657,-3.959,2.72,2.308,1.386,.159,'roof')
    for k in [-1,1]:m.box(1.671+k*.956,-4.457,1.434,.082,.088,2.682,'frame')
    for j in range(3):m.box(1.666,-4.691+j*.283,-.051+j*.165,2.208,.329,.307+j*.125,'concrete')
    for i in range(5):skin(m,'y',-1,(1.214+.224*i,-3.534,1.682),.063,1.416,'ivory')
    m.part='balcony'
    if kind!=1:
        m.box(x,-3.5,3.74,5.537,1.513,.157,'concrete')
        m.box(x,-4.133,4.181,5.547,.122,.831,'render')
        m.box(x,-4.133,4.647,5.605,.119,.079,'frame')
        for i in [-1,1]:
            m.box(x+2.707*i,-3.492,4.181,.116,1.453,.824,'render')
        if not m.lod:
            for j in range(9):m.box(x-2.624+j*.656,-4.209,4.19,.041,.049,.939,'alloy')
    if m.lod:return
    m.part='eave shadows'
    for sign in (-1,1):
        for cx,cy,top,span in [(0,3.5*sign,3.27,8),(x,.412+3.196*sign,h,6.248)]:
            # Fade the contact band down the wall below the overhang.
            skin(m,'y',sign,(cx,cy+sign*.006,top-.17),span,.34,material,
                 ao=[.99,.99,.49,.49] if sign<0 else [.49,.49,.99,.99])
    m.part='gutters and television antenna'
    for j in [-1,1]:
        m.tube([(x+3.404*j,-3.222,h-.115),(x+3.078*j,-2.861,h-.545),
            (x+3.078*j,-2.861,3.434),(3.94*j,-3.674,3.066),(3.94*j,-3.572,.131)],.049,'roof',5)
    m.rod((x,.418,h+1.276),(x,.428,h+3.28),.025,'rail',5)
    m.box(x,.418,h+3.207,1.431,.031,.029,'frame')
    for i in range(7):m.box(x-.627+i*.209,.418,h+3.223,.012,.909-i*.079,.021,'frame')
    # Air-conditioning condenser and exterior gas connection.
    m.box(-3.411,-3.904,.755,.908,.526,.647,'white')
    m.rod((-3.501,-4.191,.751),(-3.501,-4.213,.751),.252,'grille',12)
    m.rod((-3.501,-4.213,.751),(-3.501,-4.23,.751),.056,'metal',8)
    m.tube([(-3.41,-3.846,.447),(-3.91,-3.849,.397),(-3.92,-3.788,1.97)],.029,'alloy',5)
    m.box(3.484,-3.621,1.548,.387,.236,.521,'white')
    m.rod((3.48,-3.604,1.319),(3.48,-3.604,.102),.037,'alloy',5)
    m.box(0,0,.017,8.447,7.521,.151,'asphalt')

def city(m,kind=0):
    h=22.4 if kind==0 else 38.4
    n=7 if kind==0 else 12
    mat='concrete' if not kind else 'alloy'
    m.part='building core'
    m.box(0,0,h*.5-.199,18.173,14.413,h+.301,'facade' if m.lod==2 else mat)
    m.box(0,0,h+.071,18.565,14.846,.404,mat)
    m.box(-5,4,h+1.495,6.724,5.432,2.93,'render')
    if m.lod==2:return
    for i in [-1,1]:
        for j in [-1,1]:
            m.box(8.983*i,7.014*j,h*.5,.53,.606,h,'render')
    m.part='windows'
    for i in range(n):
        z=2.051+i*3.2
        for s in [-1,1]:
            if kind:
                skin(m,'y',s,(0,s*7.229,z),17.614,2.381,'glass' if i%4 else 'darkglass')
                skin(m,'x',s,(s*9.112,0,z),13.821,2.381,'glass')
                m.box(0,s*7.32,z-1.232,18.315,.275,.187,'alloy')
            else:
                for j in range(6):
                    skin(m,'y',s,(-7.237+j*2.891,s*7.228,z-.251),2.262,2.273,
                         'glass' if (j*17+i*3)%10 else 'ivory')
                m.box(0,s*7.885,z-1.462,18.402,1.526,.185,'render',.85)
                m.box(0,s*8.601,z-.939,18.241,.162,.863,'concrete')
                m.box(0,s*8.614,z-.436,18.396,.091,.078,'frame')
                skin(m,'x',s,(9.112*s,0,z),11.702,1.539,'darkglass')
            if not m.lod:m.box(s*9.229,0,z-1.338,.34,14.483,.081,'trim')
    if m.lod:return
    for s in [-1,1]:
        for j in range(13):
            x=-8.673+j*1.447
            if kind:m.box(x,s*7.28,h/2,.084,.154,h,'alloy')
            elif j%2==0:m.box(x,s*7.855,h/2,.135,1.581,h,'render')
        for j in range(9):
            m.box(s*9.158,-6.875+j*1.717,h/2,.139,.072,h,'alloy')
    m.part='occupied bays'
    for s in [-1,1]:
        for i in range(n):
            z=2.051+i*3.2
            for j in range(6):
                x=-7.237+j*2.891
                pattern=(i*13+j*7+s*3)%11
                if not kind and pattern<4:
                    m.box(x,s*7.59,z-1.081,.819,.50,.605,'render')
                    skin(m,'y',s,(x,s*7.848,z-1.081),.474,.474,'grille',.231,n=3)
                # Keep blinds within each pane. Office mullions use twice
                # the bay frequency of the apartments.
                top=z+(1.16 if kind else .86)
                if pattern in (0,2,3,6,8):
                    drop=.39+.155*pattern
                    blind='fabric' if pattern==2 else 'sage' if pattern==6 else 'ivory'
                    skin(m,'y',s,(x,s*7.244,top-drop/2),2.248,drop,blind,ao=.78)
                    skin(m,'y',s,(x,s*7.248,top-drop),2.248,.053,'frame')
                if not kind:
                    skin(m,'y',s,(x,s*7.251,z-.25),.067,2.25,'alloy')
                    # A shaded soffit and a bright outer edge give the
                    # balcony depth from a moving train below the slab.
                    skin(m,'z',-1,(x,s*7.91,z-1.56),2.88,1.47,'concrete',ao=.54)
                elif pattern in (1,5,9):
                    skin(m,'y',s,(x,s*7.241,z),2.248,2.31,'darkglass',ao=.86)
    m.part='plant'
    for k in range(6):
        x=k*2.537-6.041
        m.box(x,-4.021,h+.872,1.929,1.791,1.32,'alloy')
        skin(m,'y',-1,(x,-4.937,h+.992),1.731,.796,'grille')
    for i in range(3):m.rod((-6.1+i,5.128,h+2.769),(-6.1+i,5.128,h+4.31+i),.038,'frame',5)
def shed(m):
    m.box(0,0,2.15,17.342,11.08,4.785,'concrete')
    hipped(m,0,0,4.56,18.075,11.741,1.612,'roof',.981)
    for s in [-1,1]:
        for i in range(4):window(m,-6+i*4,s*5.54,3.141,3.22,.928,s,False,False)
        skin(m,'x',s,(8.691*s,0,1.993),6.886,3.904,'grille')
        if not m.lod:
            for k in range(9):m.box(-8+k*2,s*5.618,2.17,.088,.143,4.753,'trim')
            m.box(9.3*s,0,4.102,1.276,8.526,.092,'metal')
    for i in [-1,1]:m.box(4.654*i,0,6.207,2.482,2.427,.537,'alloy')

def crown(m,r,x,y,z,a,b,h,mat,n=8,layers=5):
    phase=r.random()
    points=[]
    for row in range(layers+1):
        t=-1.32+row*2.72/layers
        ringpts=[]
        for j in range(n):
            u=j*2*pi/n+.36*sin(phase+row)
            R=cos(t)*r.uniform(.78,1.175)
            # Offset foliage tips in clusters. Keep the original vertex
            # budget and random sequence, including the LOD switch points.
            tip=0.
            if m.lod==0 and m.name in ('LandOak','LandElm'):
                tip=sin(3*u+phase+.6*row)*cos(2*u-.73*row)
                R*=.95+.21*tip
            ringpts.append((x+R*a*cos(u),y+R*b*sin(u),z+h*(sin(t)+r.uniform(-.105,.109)+.14*tip)))
        points.append(ringpts)
    for j in range(n):
        k=(j+1)%n
        for i in range(layers):
            v=.38+.55*(i+.5)/layers
            col=mat if r.random()>.17 else 'leaf' if i>layers/2 else 'leaf3'
            m.face([points[i][j],points[i][k],points[i+1][k],points[i+1][j]],col,
                   ao=[v*.89,v*.95,v+.109,v+.062],smooth=True)
    m.face(points[0][::-1],mat,ao=.4,smooth=True)
    m.face(points[-1],mat,smooth=True)
def tree(m,kind=0):
    r=random.Random(6492+kind*1034)
    m.part='bark'
    height=[7.273,10.183,4.89][kind]
    m.rod((0,0,-.334),(.232,-.103,height*.63),.133 if kind!=1 else .193,'bark',7)
    mat=['leaf','leaf3','leaf2'][kind]
    if m.lod==2:
        crown(m,r,.041,0,height*.658,2.452,2.489,height*.373,mat,6,3)
        return
    m.part='crown'
    crown(m,r,.14,-.13,height*.721,2.23,2.186,height*.316,mat,9 if m.lod else 14,5 if m.lod else 8)
    N=6 if m.lod else 14
    for i in range(N):
        t=i*2.3999;scale=r.uniform(.816,1.297)
        x,y=cos(t)*1.85*scale,sin(t)*1.74*scale
        z=height*(.467+.386*((i%7)/7))+.5
        if not m.lod:
            m.rod((.143,0,height*.301),(x,y,z),.069,'bark',4)
            m.rod((x*.512,y*.512,z*.779),(x+.45,y-.54,z-.539),.041,'bark',4)
        crown(m,r,x,y,z,1.46*scale,1.226*scale,1.391*scale,r.choice([mat,'leaf',mat]),6 if m.lod else 9,3 if m.lod else 5)
        if not m.lod:
            for _ in range(8):
                dx=x+r.uniform(-1.462,1.434);dy=y+r.uniform(-1.182,1.116);dz=z+r.uniform(-.884,1.093)
                size=r.uniform(.173,.412)
                for k in [0,1]:
                    a=t+k*pi/2
                    pts=[(dx-size*cos(a),dy-size*sin(a),dz),(dx+size*cos(a),dy+size*sin(a),dz+.114),
                        (dx+.127,dy+.093,dz+.528)]
                    m.face(pts,mat,ao=.74);m.part='underside';m.face(pts[::-1],'leaf',ao=.832);m.part='crown'
def wood(m):
    # A common silhouette for every LOD. Keep the grain of the ridgeline
    # small relative to its footprint. Do not scale scattered tree crowns
    # vertically with the mountain.
    r=random.Random(330)
    n=[36,22,12][m.lod];rows=[]
    for j,z in enumerate((-2.2,3.1,8.7,12.9,15.3,14.4,8.4,2.1,-2.7)):
        line=[]
        for i in range(n+1):
            t=i/n
            env=.707+.191*sin(t*6.66+.21*j)+.062*sin(t*15.86+j*.72)
            h=z*env+.411*sin(38.46*t+.4*j)+.202*sin(91.15*t+1.32*j)
            line.append((-74+t*148,(j-4.1)*10.04,h))
        rows.append(line)
    for j,(a,b) in enumerate(zip(rows,rows[1:])):
        for i in range(n):
            v=.64+.271*sin((j+.5)*pi/8)+.041*sin(.4*i)
            m.face([a[i],a[i+1],b[i+1],b[i]],'hedge' if j in (0,7) else 'leaf3',
                   ao=[v-.043,v-.079,v+.074,v+.038],smooth=True)
    if m.lod==2:return
    for j in (2,3,4,5,6):
        for i in range(n):
            x,y,z=rows[j][i];q=r.uniform(3.72,5.134)
            crown(m,r,x,y,z-.74,q*1.15,q*.914,q*r.uniform(.221,.493),
                  r.choice(['hedge','leaf3','leaf3']),5,3)
def bushes(m):
    r=random.Random(834)
    for i in range(6 if m.lod else 12):
        a=1.246+r.uniform(-.28,.46)
        crown(m,r,i*(2 if m.lod else 1)-5.47,r.uniform(-.472,.436),.287,a,.938,
              r.uniform(.751,1.404),r.choice(['leaf','leaf3','hedge','leaf2']),6 if m.lod else 9,3 if m.lod else 5)
    if m.lod:return m.build()
    # Editable low grass along the foreground.
    g=Mesh('Prefab_Tuft')
    for j in range(11):
        x=r.uniform(-.122,.127);y=r.uniform(-.497,.56)
        a=[(x-.041,y,.001),(x+.039,y-.008,.001),(x+r.uniform(-.149,.102),y+r.uniform(-.221,.18),r.uniform(.204,.583))]
        g.face(a,'grass');g.part='underside';g.face(a[::-1],'leaf2');g.part='structure'
    return save_array(m,[(g,37,.329,-5.97,True)])
def service(m):
    m.rod((0,0,-.351),(0,0,8.174),.123,'concrete',8)
    for h in [5.2,6.323,7.803]:
        m.box(0,0,h,.091,2.46,.083,'frame')
        for y in [-1.071,.968]:
            if not m.lod:m.rod((0,y,h),(0,y,h+.162),.078,'render',5)
            if m.lod<2:cable(m,(0,y,h+.155),(12.5,y,h-.967),(25,y,h+.155),.018 if h>5.22 else .049,'ink',6,4)
    if m.lod<2:
        m.rod((0,.438,5.51),(0,.438,6.232),.263,'alloy',9)
        m.rod((0,.438,6.23),(0,.438,6.313),.318,'frame',9)
        for j in range(7):
            m.rod((0,0,j*.283+.298),(0,0,j*.283+.435),.129,'yellow' if j%2 else 'rubber',6)
def margin(m):
    # A 25 m drainage strip, retaining wall and access path. No lot-sized green squares.
    for i in range(5):
        x=i*5-10
        skin(m,'z',1,(x,0,-.207),5,3.49,'gravel',ao=.795)
        skin(m,'z',1,(x,4.194,-.176),5,5.076,'asphalt')
        skin(m,'z',1,(x,7.116,-.201),5,1.264,'grass')
        if m.lod<2:skin(m,'z',1,(x,4.191,-.17),2.403,.088,'render')
    m.box(0,1.476,-.1,25,.228,.331,'concrete')
    m.box(0,6.48,-.096,25,.306,.316,'concrete')
    if not m.lod:
        for j in range(10):
            x=-11.25+2.5*j
            m.box(x,.165,-.129,2.488,.531,.147,'concrete')
            m.box(x,6.121,-.176,2.479,.311,.024,'grille')

def platform(m):
    # Island platform slab, tactile paving and refuge space. Centre at y=-4.85.
    for s in [-1,1]:
        m.box(0,2.544*s,.464,20,.277,1.208,'concrete',.7)
        m.box(0,3.033*s,1.239,20,.253,.217,'concrete')
        m.box(0,s*2.441,1.381,20,.362,.031,'yellow',.838)
        m.box(0,s*3.029,1.382,20,.08,.032,'white')
        if m.lod<2:
            for j in range(10):
                m.box(-9+j*2,s*2.908,1.36,1.977,.47,.038,'render')
                if not m.lod:
                    for k in range(5):
                        m.box(-9.792+j*2+k*.402,s*2.451,1.401,.382,.326,.006,'ivory',.731)
                        for n in [-1,1]:
                            skin(m,'z',1,(-9.8+j*2+k*.402,s*2.45+n*.086,1.405),.346,.031,'yellow')
    m.box(0,0,1.205,20,6.308,.301,'concrete')
    skin(m,'z',1,(0,0,1.363),20,5.997,'asphalt')
    if not m.lod:
        for i in range(5):
            x=-8+i*4
            m.box(x,0,.479,.346,5.671,1.219,'concrete',.7)
            for s in [-1,1]:
                m.box(x,s*1.972,1.369,.617,.322,.009,'blue')
                skin(m,'z',1,(x,1.972*s,1.376),.513,.118,'white')
def canopy(m):
    for s in [-1,1]:
        m.prism('x',-10,10,[(s*.006,4.89),(s*3.177,5.41),(s*3.177,5.519),(s*.006,5.029)],'roof')
        m.box(0,s*3.139,5.387,20,.119,.259,'alloy')
        if m.lod<2:
            m.box(0,s*2.027,5.156,20,.11,.172,'metal')
            m.box(0,s*.374,4.749,20,.198,.094,'frame')
    m.box(0,0,4.823,20,.352,.237,'frame')
    if not m.lod:
        for j in range(5):
            for s in [-1,1]:
                m.box(-8+j*4,s*1.909,4.788,2.42,.204,.087,'metal')
                m.box(-8+j*4,s*1.909,4.736,2.276,.161,.034,'lamp')
                for e in [-1,1]:
                    m.box(-8+j*4+e*.882,s*1.909,4.989,.032,.043,.332,'frame')
                m.rod((-8+j*4,.054*s,4.874),(-8+j*4,3.188*s,5.343),.052,'metal',4)
    if not m.lod:
        m.part='canopy service conduit'
        for side in (-1,1):
            m.rod((-10,side*.64,4.86),(10,side*.64,4.86),.029,'frame',6)
            for j in range(5):
                x=-8+j*4
                m.tube([(x,side*.64,4.86),(x,side*1.91,5.04),(x,side*1.91,4.79)],.016,'trim',5)
    column=Mesh('Prefab_Pillar',m.lod)
    if not m.lod:
        column.part='drain and stainless collars'
        column.tube([(.28,0,1.36),(.28,0,1.69),(.18,0,1.89),(.18,0,4.87)],.054,'roof',8)
        for z in [2.16,3.04,4.22]:
            column.rod((.18,0,z-.024),(.18,0,z+.024),.066,'trim',8)
        for s in (-1,1):
            column.box(0,s*.197,1.84,.393,.013,.194,'yellow')
            for j in range(3):
                column.rod((-.179+j*.128,s*.205,1.75),(-.078+j*.128,s*.205,1.93),.023,'ink',4)
    column.box(0,0,3.075,.215,.259,3.547,'trim')
    if m.lod<2:
        column.box(0,0,1.68,.396,.385,.636,'concrete')
        for s in [-1,1]:
            column.rod((0,0,4.143),(0,s*2.938,5.279),.091,'alloy',4)
            column.box(0,s*.157,3.827,.291,.069,.76,'blue')
            skin(column,'y',s,(0,s*.198,3.837),.034,.407,'white')
    return save_array(m,[(column,2,10,-5,False)])
def furniture(m):
    for s in [-1,1]:
        for j in range(4):
            x=-1.062+j*.691
            m.panel('z',(x,s*.517,1.829),.648,.521,.077,.106,'cloth',.027,steps=2)
            m.panel('y',(x,s*.301,2.109),.643,.541,.113,.093,'cloth',.024,skew=-s*.22,steps=2)
        m.box(0,s*.495,1.701,2.793,.278,.106,'metal')
        for x in [-.951,.951]:
            m.box(x,s*.495,1.538,.114,.284,.363,'alloy')
    m.box(3.579,0,2.342,1.364,1.017,1.984,'white')
    for s in [-1,1]:
        m.box(3.579,s*.519,2.818,1.211,.076,.792,'glass')
        m.box(3.579,s*.511,1.663,.944,.078,.252,'rubber')
        m.box(3.906,s*.53,2.15,.262,.079,.241,'frame')
        if not m.lod:
            for j in range(9):
                for k in range(3):
                    m.box(3.105+j*.116,s*.562,2.601+k*.231,.074,.04,.114,['blue','ivory','green','red','orange'][(j*3+k)%5])
            m.box(3.579,s*.566,3.176,1.144,.023,.021,'lamp')
def board(m):
    for s in [-1,1]:
        m.box(s*1.381,0,2.623,.063,.077,2.61,'frame')
    m.panel('y',(0,0,3.319),2.757,.889,.042,.121,'trim')
    m.box(0,0,3.147,2.733,.135,.142,'blue')
    m.box(0,0,3.115,2.733,.144,.038,'ivory')
    m.box(0,0,3.823,2.987,.419,.132,'frame')
    m.box(0,.132,3.751,2.659,.12,.023,'lamp')
def bridge(m):
    # Enclosed walkway, folded metal hips, stair truss and support bents.
    m.box(0,0,6.785,5.154,23.424,.693,'frame')
    m.box(0,0,8.27,4.672,23.189,2.794,'render')
    m.prism('y',-11.995,11.995,[(-2.782,9.593),(0,10.233),(2.782,9.593),
             (2.782,9.82),(0,10.479),(-2.782,9.82)],'roof')
    for e in [-1,1]:
        m.box(2.383*e,0,7.387,.076,23.148,.167,'blue')
        m.box(2.762*e,0,9.59,.121,24.019,.144,'frame')
        for i in range(8):
            y=-10.106+2.883*i
            skin(m,'x',e,(2.349*e,y,8.413),2.449,1.033,'glass')
            if m.lod<2:
                m.box(2.394*e,y,8.415,.064,.071,1.029,'alloy')
                m.box(2.394*e,y,7.858,.147,2.56,.081,'white')
                m.box(2.391*e,y+1.401,8.214,.199,.139,2.798,'alloy')
        for x in [-1.8,1.8]:
            m.box(x,9.228*e,3.17,.426,.469,6.72,'concrete')
            m.box(x,9.228*e,6.074,.637,.643,.756,'alloy')
        m.box(0,e*9.228,6.347,5.415,.631,.394,'frame')
    # One flight aligned with the near-side platform.
    m.prism('y',-7.821,-5.874,[(-13.22,1.37),(-2.1,1.37),(-2.1,7.122)],'alloy')
    for y in [-7.841,-5.86]:
        m.rod((-13.136,y,2.412),(-2.019,y,8.154),.058,'frame',6)
        if not m.lod:
            for j in range(10):
                m.box(-12.84+j*1.176,y,2.017+j*.603,.042,.042,1.115,'frame')
    if m.lod<2:
        for j in range(33):
            m.box(-13.108+j*.333,-6.81,1.396+j*.172,.36,1.943,.194,'concrete')
def tunnel(m):
    # Inner double bore, rings designed to align on the 25 m tile seam.
    n=18 if m.lod==0 else 10
    arc=[(-5.19,-.33)]+[(5.19*sin((j/n-.5)*pi),2.304+4.815*cos((j/n-.5)*pi)) for j in range(n+1)]+[(5.19,-.33)]
    # Casts of 12.5 m. Three damp joints and two repairs keep a tile from
    # looking like a clean pipe; everything repeats exactly at 25 m.
    dress(m,arc,25.,'concrete',.34,.22,[(.72,-1,5.8,.78,.5),(12.9,1,6.4,.8,.62),(12.7,-1,4.3,.7,.42),(7.3,1,4.4,.55,.3),(18.1,1,3.4,.6,.36),(19.6,-1,4.9,.62,.4)],[.4,12.9],
          repairs=[(5.4,3,1.5),(17.2,n-4,2.1)],damp=[(.47,4,.05),(12.97,n-3,.07),(12.83,n-4,.05)])
    for s in [-1,1]:
        m.box(12.5,s*4.544,.196,25,1.16,.687,'concrete',.592)
        m.box(12.5,s*4.897,2.013,25,.185,.187,'frame',.579)
        m.box(12.5,s*4.402,4.379,2.641,.291,.185,'ink')
        m.box(12.5,s*4.261,4.359,2.43,.112,.116,'led')
        if not m.lod:
            for j in range(5):
                m.box(12.5,s*4.932,1.227+j*.119,25,.081,.068,'rubber')
                m.box(2.5+j*5,s*4.962,1.74,.081,.289,1.272,'alloy')
            m.box(14.679,s*4.91,2.702,.789,.086,.464,'green')
            m.box(14.679,s*4.843,2.702,.594,.048,.058,'pilot')
def portal(m):
    # Brick voussoirs, stone retaining wings and raised cap.
    n=22 if not m.lod else 11
    for i in range(n):
        m.part='outer voussoir '+str(i)
        def p(j,r=0):
            a=pi*(j/n-.5)
            return ((5.19+r)*sin(a),2.304+(4.815+r)*cos(a))
        y,z=p(i);u,v=p(i+1)
        if max(abs(y-u),abs(z-v))<.0001:continue
        m.prism('x',-.368,.101,[(y,z),(u,v),(u,8.375),(y,8.375)],'rust')
        m.prism('x',-.473,.113,[(y,z),(u,v),p(i+1,.416),p(i,.416)],'brown' if i%2 else 'asphalt')
        if not m.lod:
            yy,zz=p(i,.394)
            m.rod((-.485,y,z),(-.485,yy,zz),.02,'concrete',4)
    for e in [-1,1]:
        m.box(-.127,7.6*e,4.051,.581,4.831,8.672,'rust')
        m.box(-.311,5.514*e,1.102,.431,.65,2.514,'asphalt')
        if m.lod<2:
            for j in range(36):
                m.box(-.427,7.743*e,.039+j*.228,.021,4.408,.013,'concrete',.582)
    m.box(-.15,0,8.493,1.093,20.212,.34,'asphalt')
    m.box(-.588,0,7.936,.299,1.545,.741,'frame')
    m.box(-.746,0,7.963,.031,.728,.029,'ivory')
    for s in [-1,1]:
        m.box(-.599,s*4.674,5.841,.413,1.269,.137,'alloy')
        m.box(-.802,s*4.674,5.834,.144,.218,.117,'lamp')
def generate():
    setup()
    items=[('Track',track),('Gantry',crossarm),('Line',wire),('Signal',signal),('Target',marker),
           ('Fence',fence),('Margin',margin),('Pole',service),('HomeA',house),('HomeB',lambda m:house(m,1)),
           ('HomeC',lambda m:house(m,2)),('Apart',city),('Office',lambda m:city(m,1)),('Shed',shed),
           ('Oak',tree),('Elm',lambda m:tree(m,1)),('Shrub',bushes),('Hill',wood),('Platform',platform),
           ('Shelter',canopy),('Bench',furniture),('Board',board),('Bridge',bridge),('Bore',tunnel),('Portal',portal)]
    import peninsula
    items.extend(peninsula.items())
    items.extend(peninsula.relief_items())
    for j,(name,fn) in enumerate(items):
        for lod in range(1 if name in ('Target','Board') else 3):
            m=Mesh('Land'+name,lod)
            obj=fn(m) or m.build()
            obj.location=(-j//4*3939,j%4*2638,0)
            obj['family']='OT route kit'
    save('RightOfWay')
