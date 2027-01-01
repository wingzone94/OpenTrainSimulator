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
def build_side():
    """Tc 3468. Body stations are approximate, read from the 2023 photograph."""
    import bpy, math
    from math import pi, cos, sin
    from mathutils import Vector
    steel=mat("SUS satin", "#c2c6cb",.62,.32)
    door=mat("SUS vertical grain","#b2b7bc",.58,.33)
    bright=mat("SUS polish","#e7ebef",.72,.21)
    edge=mat("SUS folded","#8c959f",.65,.4)
    roof=mat("Roof coating","#a1a6ab",.29,.52)
    ac=mat("AC shell","#c6c9ca",.44,.4)
    blue=mat("Odakyu side blue","#278ace",.10,.31)
    ink=mat("Badge blue","#1475bb",.22,.35)
    seal=mat("EPDM","#22282c",.08,.45)
    dark=mat("Intake","#333c44",.24,.54)
    glass=mat("Side smoked glazing","#223742",.36,.14)
    glass2=mat("Slide glazing","#2d444d",.31,.16)
    ivory=mat("Interior ivory","#dbd9cf",.06,.4)
    white=mat("White brand","#ffffff",.05,.37)
    cushion=mat("Moquette","#7e3046",0,.75)
    fabric=mat("Priority seat","#3b607d",0,.72)
    light=mat("Saloon lamp","#fffee9",0,.33,1.4)
    lcd=mat("Side LED","#cbd3ff",0,.3,1.9)
    red=mat("Indicator lens","#842d2b",.12,.14)
    # Mesh batches keep all moving parts (including their own glazing) distinct.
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
    def rect(x,z,w,h,r=0,n=5):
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
    def circle(x,z,r,n=32):
        return [(x+r*cos(i*2*pi/n),z+r*sin(i*2*pi/n)) for i in range(n)]
    jp=None
    def label(text,x,y,z,size,m,scale=1):
        c=bpy.data.curves.new("Side legend","FONT"); c.body=text
        if jp: c.font=jp
        c.align_x='CENTER'; c.align_y='CENTER'; c.size=size; c.resolution_u=3
        c.extrude=.0006; c.materials.append(m)
        o=bpy.data.objects.new("Legend_"+text,c); put(o)
        o.rotation_euler=(pi/2,0,pi if y>0 else 0); o.location=(x,y,z); o.scale.x=scale
    x0,x1=-9.84,9.47
    mid=(x0+x1)/2; length=x1-x0
    box(mid,0,1.065,length,2.766,.17,edge)
    box(mid,0,1.15,length-.04,2.65,.007,roof)
    emit("Tc_Underframe_and_floor",.003)
    prof=[(1.393,3.44),(1.38,3.49),(1.34,3.535),(1.26,3.57),(1.10,3.595),(.8,3.622),(.4,3.643)]
    solid(prof+[(0,3.65)]+[(-y,z) for y,z in reversed(prof)]+[(-1.35,3.37),(1.35,3.37)],mid,length,roof,0)
    obj=emit("Tc_Arched_roof")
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
        def wall(a,b):
            panel((a+b)/2,2.28,b-a,2.26,1.383,.020,steel)
            panel((a+b)/2,2.28,b-a,2.26,1.306,.035,ivory)
            stripe(a,b)
        panel(mid,3.425,length,.030,1.370,.046,steel)
        panel(mid,3.435,length,.026,1.395,.031,bright)
        panel(mid,3.413,length,.011,1.397,.015,edge)
        panel(mid,1.063,length,.166,1.382,.022,steel)
        panel(mid,.992,length,.018,1.389,.012,edge)
        panel(mid,1.115,length,.005,1.394,.003,edge)
        emit("Tc_CantRail_"+tag,.0018)
        centers=[6.85,2.05,-2.75,-7.55]
        # Window bays have two thin skins and a clear space for the sliding doors.
        for k,a in enumerate(centers):
            right=a-.682
            left=centers[k+1]+.682 if k<3 else x0
            x=(right+left)/2 if k<3 else -9.265
            w=2.045 if k<3 else .70
            z=2.447; h=1.017
            opening=rect(x,z,w,h,.097)
            panel((right+left)/2,2.28,right-left,2.26,1.383,.020,steel,.001,opening)
            panel((right+left)/2,2.28,right-left,2.26,1.306,.035,ivory,.001,opening)
            stripe(left,right)
            trim(x,z,w+.013,h+.013,.1035,.022,1.381,.034,bright)
            trim(x,z,w-.031,h-.031,.0815,.020,1.36,.052,edge)
            trim(x,z,w-.064,h-.064,.065,.017,1.346,.052,seal)
            trim(x,z,w,h,.097,.031,1.313,.05,ivory)
            panel(x,z,w-.09,h-.09,1.342,.009,glass,.052)
            if k<3:
                sx=x+.184
                panel(sx,z,.047,h-.087,1.36,.03,seal)
                panel(sx,z,.024,h-.084,1.377,.012,bright)
                panel((sx+x+w/2-.042)/2,z,x+w/2-.062-sx,h-.1,1.351,.006,glass2,.042)
                panel(sx+.073,2.055,.092,.018,1.371,.018,bright)
            panel(x,1.941,w-.168,.015,1.397,.015,bright)
            for b in (left+.02,right-.02):
                panel(b,2.28,.004,2.252,1.394,.002,edge)
            if k==1:
                panel(x,3.19,1.03,.268,1.397,.014,edge,.025)
                panel(x,3.19,.977,.223,1.406,.009,seal,.017)
                label("Local",x,side*1.413,3.225,.097,lcd,1.04)
                label("Fujisawa",x,side*1.413,3.129,.056,lcd,1.3)
                label("3468",x,side*1.398,1.394,.149,ink,1.24)
                label("odakyu",x-.077*side,side*1.399,1.731,.117,white,1.26)
            if k in (0,3):
                panel(x,3.145,.126,.124,1.397,.024,edge,.028)
                panel(x,3.149,.083,.089,1.418,.031,red if k else ivory,.022)
                rod((x,side*1.39,3.027),(x,side*1.42,3.027),.026,bright)
            emit("Tc_WindowBay_%s_%d"%(tag,k+1))
        wall(7.532,8.708); wall(9.402,x1)
        panel(9.055,3.24,.694,.34,1.37,.046,steel)
        # Cab door, shallow inset, inset latch, tubular grab rails and hinges.
        trim(9.055,2.11,.709,1.942,.035,.018,1.391,.022,edge)
        panel(9.055,2.11,.684,1.915,1.354,.065,door,.021,rect(9.055,2.547,.514,.935,.045))
        trim(9.055,2.547,.529,.95,.0525,.024,1.377,.025,seal)
        panel(9.055,2.547,.495,.921,1.355,.012,glass,.036)
        stripe(8.727,9.383,1.388)
        for x in (8.666,9.433):
            rod((x,side*1.44,1.29),(x,side*1.44,2.427),.013,bright)
            for z in (1.29,2.427):
                rod((x,side*1.388,z),(x,side*1.44,z),.014,bright)
                rod((x,side*1.39,z),(x,side*1.404,z),.031,edge)
        for z in (1.302,2.1,2.91): panel(8.726,z,.046,.098,1.402,.021,bright)
        panel(9.31,1.98,.089,.14,1.392,.015,seal,.015)
        panel(9.29,1.986,.12,.026,1.41,.028,bright,.009)
        panel(9.055,1.154,.711,.032,1.385,.094,bright)
        label("乗務員室" if jp else "CREW",9.052,side*1.391,1.985,.064,dark)
        label("odakyu",8.206,side*1.398,2.422,.092,ink)
        for z in (2.987,2.785):
            panel(7.74,z,.176,.18,1.397,.006,ink,.015)
        rod((7.74,side*1.401,3.032),(7.74,side*1.403,3.032),.018,white)
        panel(7.74,2.986,.023,.069,1.402,.003,white)
        panel(7.74,2.955,.095,.014,1.402,.003,white)
        panel(7.74,2.78,.113,.067,1.402,.003,white,.021)
        for x in (7.695,7.785):
            rod((x,side*1.401,2.725),(x,side*1.404,2.725),.014,white)
        emit("Tc_CrewAccess_"+tag)
        for k,x in enumerate(centers,1):
            panel(x,3.254,1.364,.312,1.377,.032,steel)
            panel(x,3.337,1.364,.147,1.317,.066,ivory)
            panel(x,3.111,1.375,.034,1.357,.068,edge)
            panel(x,3.115,1.387,.023,1.394,.023,bright)
            panel(x,1.16,1.38,.032,1.34,.16,bright)
            for y in (1.321,1.344,1.372,1.397):
                panel(x,1.177,1.35,.006,y,.006,dark)
            for j in (-1,1):
                panel(x+j*.673,2.14,.018,1.926,1.386,.028,bright)
                panel(x+j*.661,2.14,.014,1.926,1.375,.018,seal)
                panel(x+j*.674,2.152,.018,1.95,1.308,.035,edge)
                for z in (1.21,3.07):
                    rod((x+j*.674,side*1.4,z),(x+j*.674,side*1.404,z),.006,edge)
            emit("Tc_Portal_%s_%02d"%(tag,k))
            for j in (-1,1):
                cx=x+j*.333; wx=x+j*.316
                panel(cx,2.135,.654,1.907,1.349,.034,door,.004,rect(wx,2.476,.397,.925,.07))
                trim(wx,2.476,.42,.948,.0815,.024,1.365,.01,bright)
                trim(wx,2.476,.382,.91,.063,.019,1.351,.022,seal)
                panel(wx,2.476,.351,.879,1.35,.008,glass,.05)
                panel(cx,1.73,.654,.30,1.367,.0025,blue)
                panel(x+j*.008,2.135,.015,1.907,1.349,.043,seal)
                panel(x+j*.026,2.135,.013,1.907,1.368,.005,bright)
                panel(cx,1.22,.647,.069,1.367,.003,bright)
                panel(cx,1.255,.649,.008,1.368,.004,edge)
                rod((wx,side*1.355,2.363),(wx,side*1.357,2.363),.074,ivory,20)
                rod((wx,side*1.357,2.363),(wx,side*1.359,2.363),.049,ink,20)
                o=emit("Door_%s_%02d_%s"%(tag,k,"Fwd" if j>0 else "Aft"))
                o["slide_x_m"]=j*.66
        # Brand strokes in the two side positions.
        for x,z,r,m in ((8.206,2.691,.158,blue),(-.35+side*.295,1.731,.076,white)):
            p=[(x-side*r*(.92*cos(t)+.25*sin(2*t)),z+r*(sin(t)-.22*cos(2*t))) for t in (i*pi/16 for i in range(32))]
            if side>0: p.reverse()
            q=[(x+(u-x)*.55+side*r*.12,z+(v-z)*.57-r*.12) for u,v in p]
            solid(p,-side*1.398,.003,m,1,q)
        emit("Tc_SideInsignia_"+tag)
        for k,x in enumerate((4.45,-.35,-5.15,-9.05)):
            n=7 if k<3 else 3
            w=n*.45
            box(x,side*1.063,1.34,w,.426,.354,edge)
            for i in range(n):
                u=x+(i-(n-1)/2)*.45
                m=cushion if k<3 else fabric
                box(u,side*1.026,1.543,.444,.49,.105,m)
                box(u,side*1.234,1.772,.444,.098,.414,m)
            for j in (-1,1):
                u=x+j*(w/2+.019)
                box(u,side*1.058,1.704,.035,.468,.619,ivory)
                rod((u,side*.833,1.791),(u,side*.833,2.912),.016,bright)
            emit("Tc_Seats_%s_%d"%(tag,k),.012)
            rod((x-w/2,side*.833,2.908),(x+w/2,side*.833,2.908),.015,bright)
            for i in range(n):
                u=x+(i-(n-1)/2)*.45
                box(u,side*.833,2.819,.024,.014,.187,ivory)
                solid(circle(u,2.659,.075,12),-side*.833,.018,ivory,1,circle(u,2.659,.059,12))
            emit("Tc_Handrails_%s_%d"%(tag,k))
        for i in range(9):
            box(-8.68+i*1.93,.654*side,3.326,1.81,.161,.054,light)
        for i in range(1,7):
            y=i*.18
            box(mid,side*y,3.653-.045*y*y,length,.035,.018,ac)
        emit("Tc_Lighting_and_roof_ribs_"+tag,.004)
    # Single rooftop package with intake banks, mesh guards and service panels.
    box(-.25,0,3.696,4.12,1.932,.165,dark)
    solid([(-1.062,3.678),(1.062,3.678),(1.062,3.973),(.975,4.024),(.63,4.07),
           (0,4.084),(-.63,4.07),(-.975,4.024),(-1.062,3.973)],-.25,4.28,ac,0)
    emit("Tc_HVAC_Case",.016)
    for s in (-1,1):
        for i in (-1.63,-.97,0,.97,1.63):
            x=i-.25; w=.585 if i else .84
            box(x,s*1.065,3.833,w,.012,.216,edge)
            box(x,s*1.074,3.833,w-.034,.01,.179,dark)
            for j in range(7):
                box(x,s*1.084,3.753+j*.026,w-.026,.018,.009,steel)
            for j in (-1,0,1):
                box(x+j*w*.296,s*1.093,3.833,.012,.006,.19,edge)
        for j in range(4):
            box(-.25+s*2.144,0,3.754+j*.065,.016,1.858,.012,bright)
        x=-.25+s*.85
        solid(circle(x,0,.548),4.086,.033,edge,2)
        solid(circle(x,0,.504),4.105,.01,dark,2)
        for r in (.1,.2,.3,.4,.49):
            solid(circle(x,0,r),4.116,.01,steel,2,circle(x,0,r-.011))
        for j in range(8):
            a=j*pi/8
            # Guard and hub stay inside the published 4.120 m overall height.
            rod((x-.5*cos(a),-.5*sin(a),4.105),(x+.5*cos(a),.5*sin(a),4.105),.007,edge,6)
        solid(circle(x,0,.089),4.107,.025,steel,2)
    emit("Tc_HVAC_grilles")
    # Inter-car end and gangway.
    for s in (-1,1):
        box(-9.772,s*.931,2.27,.136,.87,2.24,steel)
        for j in range(5):
            box(-9.846,s*.931,1.36+j*.398,.016,.73,.023,bright)
        box(-9.848,s*.492,2.137,.084,.083,2.021,seal)
        box(-9.78,s*.46,2.146,.05,.038,1.985,bright)
    box(-9.773,0,3.261,.13,1.038,.257,steel)
    box(-9.848,0,3.135,.084,1.064,.078,seal)
    box(-9.74,0,2.145,.059,.935,1.99,door)
    solid(rect(0,2.451,.702,.904,.064),-9.776,.012,seal,0)
    solid(rect(0,2.451,.666,.868,.046),-9.786,.01,glass,0)
    emit("Tc_Gangway")
    for i in (-1,0,1):
        y=i*.865
        solid(rect(y,2.249,.865,2.2,.005),7.917,.06,ivory,0,rect(y,2.464,.727,.831,.06))
        solid(rect(y,2.464,.735,.84,.066),7.917,.012,glass,0)
        box(7.958,y+.401,2.25,.03,.026,2.2,edge)
    box(9.29,.408,1.609,.35,1.653,.935,dark)
    box(9.229,.437,2.046,.464,1.673,.094,seal)
    box(9.313,.62,2.189,.294,1.134,.263,dark)
    for j in range(3):
        y=.273+j*.324
        box(9.161,y,2.193,.025,.288,.185,seal)
        box(9.146,y,2.193,.01,.255,.16,glass2)
    box(8.619,.624,1.41,.241,.24,.5,dark)
    solid(rect(8.619,1.683,.482,.099,.036,4),-.624,.487,fabric)
    solid(rect(8.398,1.989,.093,.689,.033,4),-.624,.485,fabric)
    emit("Tc_Cab_partition_and_desk")
target=collection('02 • Steel shell and sliding doors')
build_side()
print(len(target.objects))
