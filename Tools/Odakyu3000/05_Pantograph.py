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
def build_pan(x=-6.8,height=5.0):
    """Optional single-arm collector. Mirror orientation for positive stations."""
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

    base=mat("Pan base","#505962",.5,.46)
    arm=mat("Pan arms","#737c83",.64,.34)
    shoe=mat("Contact strip","#3a3431",.26,.56)
    cup=mat("HV ceramic","#d1d0ba",.09,.27)
    sign=1 if x<0 else -1
    knee=x+sign*1.146
    pivot=x+sign*.181
    kz=3.94+(height-4.10)*.448
    for s in (-1,1):
        y=s*.43
        box(x+sign*.15,y,3.839,1.846,.094,.09,base)
        for j in (-1,1):
            u=x+sign*.15+j*.771
            box(u,y,3.665,.234,.203,.077,base)
            rod((u,y,3.693),(u,y,3.808),.047,cup,8)
            for z in (3.718,3.758,3.796):
                rod((u,y,z-.009),(u,y,z+.009),.084,cup,10)
        rod((pivot,.26*s,3.94),(knee,.062*s,kz),.033,arm,8)
        rod((pivot-.225*sign,.32*s,3.858),(knee-.16*sign,.087*s,kz-.042),.015,base,6)
        rod((knee,.05*s,kz),(x,.277*s,height-.145),.022,arm,8)
        rod((x,.277*s,height-.145),(x,.277*s,height-.064),.026,base,8)
        rod((x-.203,.277*s,height-.064),(x+.203,.277*s,height-.064),.023,arm,8)
        u=x+s*.169
        box(u,0,height-.045,.056,1.491,.042,arm)
        box(u,0,height-.012,.048,1.365,.024,shoe)
        for t in (-1,1):
            rod((u,t*.72,height-.044),(u,t*.869,height-.091),.022,arm,8)
            rod((u,t*.869,height-.091),(u,t*.976,height-.219),.017,arm,8)
    box(x-sign*.479,0,3.845,.22,.95,.104,base)
    box(pivot,0,3.885,.232,.909,.114,arm)
    rod((pivot,-.447,3.942),(pivot,.447,3.942),.061,base,12)
    rod((knee,-.129,kz),(knee,.129,kz),.06,base,12)
    rod((knee-.222*sign,0,kz-.052),(x-.017*sign,0,height-.202),.013,base,6)
    rod((x,-.328,height-.145),(x,.328,height-.145),.026,arm,8)
    rod((knee,0,kz),(knee-.222*sign,0,kz-.052),.021,arm,8)
    rod((x-.017*sign,0,height-.202),(x,0,height-.145),.018,arm,8)
    return emit("M_Pantograph_"+("A" if x<0 else "B"))


target=collection('05 • Pantograph')
build_pan()
target.hide_viewport=target.hide_render=True
print(len(target.objects))
