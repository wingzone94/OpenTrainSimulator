import bpy
scene=bpy.context.scene
if '01 • Front 3468' not in scene.collection.children:
    raise ValueError("Activate scene 3268F • 3468 before assembling the car")
def collection(n):
    if bpy.data.collections.get(n) is not None:
        raise ValueError("Collection already exists: "+n)
    c=bpy.data.collections.new(n)
    scene.collection.children.link(c)
    return c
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
def build_mid():
    """Lightweight intermediate body, with bay spacing from the simulator."""
    from math import pi,cos,sin
    import bpy
    from math import pi, cos, sin
    from mathutils import Vector
    V=[]; F=[]; M=[]; slots=[]
    def emit(name,bevel=0):
        me=bpy.data.meshes.new(name)
        me.from_pydata(V,[],F)
        for m in slots: me.materials.append(m)
        me.polygons.foreach_set('material_index',M)
        me.update()
        obj=bpy.data.objects.new(name,me)
        put(obj)
        if bevel:
            b=obj.modifiers.new("Edge break","BEVEL")
            b.width=bevel; b.segments=3; b.limit_method='ANGLE'; b.harden_normals=True
            b.use_clamp_overlap=False
        V.clear(); F.clear(); M.clear(); slots.clear()
        return obj
    def verts(pts):
        i=len(V); V.extend(pts); return list(range(i,len(V)))
    def face(f,m):
        if m not in slots: slots.append(m)
        F.append(f); M.append(slots.index(m))
    def bridge(a,b,m):
        for i in range(len(a)):
            face((a[i-1],a[i],b[i],b[i-1]),m)
    # Local basis XZ -> -Y, YZ -> +X, XY -> +Z.
    def loop(p,d,axis):
        if axis==1: return verts((u,-d,v) for u,v in p)
        if axis==0: return verts((d,u,v) for u,v in p)
        return verts((u,v,d) for u,v in p)
    def solid(p,d,h,m,axis=1,hole=None):
        lo=loop(p,d-h/2,axis); hi=loop(p,d+h/2,axis)
        bridge(lo,hi,m)
        if hole is None:
            face(lo[::-1],m); face(hi,m)
        else:
            il=loop(hole,d-h/2,axis); ih=loop(hole,d+h/2,axis)
            bridge(ih,il,m); bridge(hi,ih,m); bridge(il,lo,m)
    def rect(x,z,w,h,r=0,n=2):
        if not r: return [(x+i*w/2,z+j*h/2) for i,j in ((1,1),(-1,1),(-1,-1),(1,-1))]
        return [(x+i*(w/2-r)+r*cos(t),z+j*(h/2-r)+r*sin(t))
                for k,(i,j) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1)))
                for t in [(k+a/n)*pi/2 for a in range(n+1)]]
    def box(x,y,z,w,d,h,m):
        solid(rect(x,z,w,h),-y,d,m)
    def rod(a,b,r,m,n=10):
        a,b=Vector(a),Vector(b)
        ax=(b-a).normalized(); u=ax.orthogonal().normalized(); v=ax.cross(u)
        offsets=[r*(u*cos(t*2*pi/n)+v*sin(t*2*pi/n)) for t in range(n)]
        p=verts(tuple(a+j) for j in offsets); q=verts(tuple(b+j) for j in offsets)
        bridge(p,q,m); face(p[::-1],m); face(q,m)
    def circle(x,z,r,n=16):
        return [(x+r*cos(i*2*pi/n),z+r*sin(i*2*pi/n)) for i in range(n)]

    steel=mat("SUS satin", "#c2c6cb",.62,.32)
    door=mat("SUS vertical grain","#b2b7bc",.58,.33)
    bright=mat("SUS polish","#e7ebef",.72,.21)
    edge=mat("SUS folded","#8c959f",.65,.4)
    roof=mat("Roof coating","#a1a6ab",.29,.52)
    ac=mat("AC shell","#c6c9ca",.44,.4)
    blue=mat("Odakyu side blue","#278ace",.10,.31)
    seal=mat("EPDM","#22282c",.08,.45)
    dark=mat("Intake","#333c44",.24,.54)
    glass=mat("Side smoked glazing","#223742",.36,.14)
    glass2=mat("Slide glazing","#2d444d",.31,.16)
    ivory=mat("Interior ivory","#dbd9cf",.06,.4)
    red=mat("Indicator lens","#842d2b",.12,.14)
    x0,x1=-9.84,9.84
    mid=(x0+x1)/2; length=x1-x0
    box(mid,0,1.065,length,2.766,.17,edge)
    emit("M_Underframe_and_floor")
    prof=[(1.393,3.44),(1.38,3.49),(1.34,3.535),(1.26,3.57),(1.10,3.595),(.8,3.622),(.4,3.643)]
    solid(prof+[(0,3.65)]+[(-y,z) for y,z in reversed(prof)]+[(-1.35,3.37),(1.35,3.37)],mid,length,roof,0)
    obj=emit("M_Arched_roof")
    for f in obj.data.polygons:
        if f.normal.z>0: f.use_smooth=True
    for side in (-1,1):
        tag="P" if side==1 else "N"
        def panel(x,z,w,h,y,d,m,r=0,cut=None):
            solid(rect(x,z,w,h,r),-side*y,d,m,1,cut)
        def trim(x,z,w,h,r,t,y,d,m):
            panel(x,z,w,h,y,d,m,r,rect(x,z,w-2*t,h-2*t,r-t))
        def stripe(a,b,y=1.394):
            panel((a+b)/2,1.73,b-a,.30,y,.0024,blue)
        panel(mid,3.425,length,.030,1.370,.046,steel)
        panel(mid,3.435,length,.026,1.395,.031,bright)
        panel(mid,3.413,length,.011,1.397,.015,edge)
        panel(mid,1.063,length,.166,1.382,.022,steel)
        panel(mid,.992,length,.018,1.389,.012,edge)
        emit("M_CantRail_"+tag)
        centers=[7.2,2.4,-2.4,-7.2]
        bays=[(b+.682,a-.682) for a,b in zip(centers,centers[1:])]
        bays.extend([(x0,centers[-1]-.682),(centers[0]+.682,x1)])
        for k,(left,right) in enumerate(bays):
            x=(right+left)/2 if k<3 else (9.10 if k==4 else -9.10)
            w=2.045 if k<3 else .978
            z=2.447; h=1.017
            opening=rect(x,z,w,h,.097)
            panel((right+left)/2,2.28,right-left,2.26,1.379,.028,steel,.001,opening)
            stripe(left,right)
            trim(x,z,w+.013,h+.013,.1035,.022,1.381,.034,bright)
            trim(x,z,w-.029,h-.029,.0825,.0345,1.34,.05,seal)
            panel(x,z,w-.09,h-.09,1.339,.009,glass,.052)
            if k<3:
                sx=x+.184
                panel(sx,z,.047,h-.087,1.352,.023,seal)
                panel(sx,z,.024,h-.084,1.377,.012,bright)
                panel((sx+x+w/2-.042)/2,z,x+w/2-.062-sx,h-.1,1.346,.004,glass2,.042)
            panel(x,1.941,w-.168,.015,1.397,.015,bright)
            if k==1:
                panel(x,3.19,1.03,.268,1.397,.014,edge,.025)
                panel(x,3.19,.977,.223,1.406,.009,seal,.017)
            if k in (0,3):
                panel(x,3.145,.126,.124,1.397,.024,edge,.028)
                panel(x,3.149,.083,.089,1.418,.031,red if k else ivory,.022)
        emit("M_WindowBays_"+tag)
        for k,x in enumerate(centers,1):
            panel(x,3.254,1.364,.312,1.377,.032,steel)
            panel(x,3.337,1.364,.147,1.317,.066,ivory)
            panel(x,3.111,1.375,.034,1.357,.068,edge)
            panel(x,3.115,1.387,.023,1.394,.023,bright)
            panel(x,1.16,1.38,.032,1.34,.16,bright)
            for j in (-1,1):
                panel(x+j*.673,2.14,.018,1.926,1.386,.028,bright)
                panel(x+j*.661,2.14,.014,1.926,1.375,.018,seal)
            emit("M_Portal_%s_%02d"%(tag,k))
            for j in (-1,1):
                cx=x+j*.333; wx=x+j*.316
                panel(cx,2.135,.654,1.907,1.351,.022,door,.004,rect(wx,2.476,.397,.925,.07))
                trim(wx,2.476,.42,.948,.0815,.024,1.362,.005,bright)
                trim(wx,2.476,.382,.91,.063,.019,1.351,.022,seal)
                panel(wx,2.476,.351,.879,1.35,.008,glass,.05)
                panel(cx,1.73,.654,.30,1.363,.0025,blue)
                panel(x+j*.008,2.135,.015,1.907,1.35,.029,seal)
                panel(x+j*.026,2.135,.013,1.907,1.363,.003,bright)
                panel(cx,1.22,.647,.069,1.363,.003,bright)
                o=emit("Door_%s_%02d_%s"%(tag,k,"Fwd" if j>0 else "Aft"))
                o["slide_x_m"]=j*.66
        for i in range(1,7):
            y=i*.18
            box(mid,side*y,3.653-.045*y*y,length,.035,.018,ac)
        emit("M_RoofRibs_"+tag)
    # Single rooftop package with intake banks, mesh guards and service panels.
    box(-.25,0,3.696,4.12,1.932,.165,dark)
    solid([(-1.062,3.678),(1.062,3.678),(1.062,3.973),(.975,4.024),(.63,4.07),
           (0,4.084),(-.63,4.07),(-.975,4.024),(-1.062,3.973)],-.25,4.28,ac,0)
    emit("M_HVAC_Case")
    for s in (-1,1):
        for i in (-1.63,-.97,0,.97,1.63):
            x=i-.25; w=.585 if i else .84
            box(x,s*1.065,3.833,w,.012,.216,edge)
            box(x,s*1.074,3.833,w-.034,.01,.179,dark)
            for j in range(5):
                box(x,s*1.084,3.753+j*.039,w-.026,.018,.009,steel)
        for j in range(4):
            box(-.25+s*2.144,0,3.754+j*.065,.016,1.858,.012,bright)
        x=-.25+s*.85
        solid(circle(x,0,.548),4.086,.033,edge,2)
        solid(circle(x,0,.504),4.105,.01,dark,2)
        for j in range(5):
            a=j*pi/5
            # Guard and hub stay inside the published 4.120 m overall height.
            rod((x-.5*cos(a),-.5*sin(a),4.105),(x+.5*cos(a),.5*sin(a),4.105),.007,edge,6)
        solid(circle(x,0,.089),4.107,.025,steel,2)
    emit("M_HVAC_grilles")
    # Matching gangways on both sides.
    for end in (-1,1):
        for s in (-1,1):
            box(end*9.772,s*.931,2.27,.136,.87,2.24,steel)
            for j in range(5):
                box(end*9.846,s*.931,1.36+j*.398,.016,.73,.023,bright)
            box(end*9.848,s*.492,2.137,.084,.083,2.021,seal)
            box(end*9.78,s*.46,2.146,.05,.038,1.985,bright)
        box(end*9.773,0,3.261,.13,1.038,.257,steel)
        box(end*9.848,0,3.135,.084,1.064,.078,seal)
        box(end*9.74,0,2.145,.059,.935,1.99,door)
        solid(rect(0,2.451,.702,.904,.064),end*9.776,.012,seal,0)
        solid(rect(0,2.451,.666,.868,.046),end*9.786,.01,glass,0)
    emit("M_Gangways")


target=collection('04 • Intermediate car')
build_mid()
target.hide_viewport=target.hide_render=True
print(len(target.objects))
