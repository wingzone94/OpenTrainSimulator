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
def build_bogie():
    """クハ3468. TS-1027 family and underframe. Approximate fittings from
    3268F.jpg + https://railfile.jp/odakyu/car/2022/11/3465.html
    Series reference https://rail.hobidas.com/library/7303/ ."""
    import bpy
    from math import sin, cos, tau
    from mathutils import Vector
    paints = []
    def color(name, value, metal=.36, rough=.56):
        paints.append(mat('3468 | '+name, '#'+value, metal, rough))
        return len(paints)-1
    frame=color('Cast steel','697582')
    pale=color('Gear covers','84909A')
    iron=color('Steel shadows','444B55')
    black=color('Underframe','282D32')
    rubber=color('Rubber','171A1F',.02,.77)
    web=color('Wheel web','45484B',.55)
    tire=color('Machined steel','A3A7A9',.83,.29)
    zinc=color('Zinc','959C9E',.57,.37)
    line=color('Conduit','61605E')
    earth=color('Oxide primer','674F43',.23)
    khaki=color('Pressure vessel','54473F',.31)
    boxgrey=color('Switchgear','717B83')
    label=color('Data plates','B3ADA1',.28)
    brass=color('Fittings','896D49',.6)
    drain=color('Drain','8C4438')
    v=[]; faces=[]; ids=[]; smooth=[]
    def face(vs, m, soft=False):
        faces.append(tuple(vs)); ids.append(m); smooth.append(soft)
    def flush(name, bevel=0, origin=(0,0,0)):
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata(v, [], faces)
        used=sorted(set(ids))
        for i in used: mesh.materials.append(paints[i])
        mesh.polygons.foreach_set("material_index",[used.index(i) for i in ids])
        mesh.polygons.foreach_set("use_smooth",smooth)
        mesh.update()
        obj=bpy.data.objects.new(name,mesh)
        put(obj)
        if any(origin):
            from mathutils import Matrix
            mesh.transform(Matrix.Translation(-Vector(origin)))
            obj.location=origin
        if bevel:
            b=obj.modifiers.new('Rolled edges','BEVEL')
            b.width=bevel; b.segments=2; b.limit_method='ANGLE'
            b.angle_limit=.60; b.harden_normals=True
            obj.modifiers.new('Panel normals','WEIGHTED_NORMAL')
        v.clear(); faces.clear(); ids.clear(); smooth.clear()
    def prism(profile,y,d,m):
        # XZ silhouette extruded along Y
        if sum(x*z2-z*x2 for (x,z),(x2,z2) in zip(profile,profile[1:]+profile[:1]))<0:
            profile=profile[::-1]
        a=len(v); n=len(profile)
        for yy in (y-d/2,y+d/2): v.extend((x,yy,z) for x,z in profile)
        face(range(a,a+n),m); face(reversed(range(a+n,a+2*n)),m)
        for i in range(n):
            j=(i+1)%n
            face((a+j,a+i,a+i+n,a+j+n),m)
    def box(x,y,z,l,d,h,m):
        prism([(x+l*p*.5,z+h*q*.5) for p,q in [(-1,-1),(1,-1),(1,1),(-1,1)]],y,d,m)
    X=(1,0,0); Y=(0,1,0); Z=(0,0,1)
    def lathe(o,axis,rings,m,n=24):
        # Profile coordinates are (distance along axis, radius[, outgoing material]).
        w=Vector(axis).normalized()
        u=w.cross(Vector(Z if abs(w.z)<.9 else X)).normalized()
        t=w.cross(u)
        dirs=[u*cos(tau*i/n)+t*sin(tau*i/n) for i in range(n)]
        a=len(v)
        for p,r,*_ in rings:
            c=Vector(o)+w*p
            v.extend(tuple(c+b*r) for b in dirs)
        face(reversed(range(a,a+n)),m)
        for r1,r2 in zip(rings,rings[1:]):
            soft=abs(r1[0]-r2[0])>1e-6 and n>=10
            for i in range(n):
                j=(i+1)%n
                face((a+i,a+j,a+j+n,a+i+n),r1[2] if len(r1)>2 else m,soft)
            a+=n
        face(range(a,a+n),m)
    def cyl(x,y,z,r,d,m,axis=Y,n=16):
        lathe((x,y,z),axis,[(-d/2,r),(d/2,r)],m,n)
    def pipe(points,r,m,n=10):
        for p,q in zip(points,points[1:]):
            a,b=Vector(p),Vector(q)
            cyl(*((a+b)/2),r,(b-a).length+r*.45,m,b-a,n)
    def bolts(x,y,z,rad,count,size=.014):
        for k in range(count):
            a=tau*(k+.5)/count
            cyl(x+cos(a)*rad,y,z+sin(a)*rad,size,.018,zinc,Y,6)

    for center,end in [(6.90,'Cab'),(-6.90,'Rear')]:
        prefix='TS-1027 · '+end+' · '
        for sign in [-1,1]:
            x=center+sign*1.05
            cyl(x,0,.43,.09,1.93,iron,Y,28)
            for s in [-1,1]:
                axis=(0,s,0)
                # Back-to-back 990 mm. Tread radius 430 mm and inner flange.
                lathe((x,0,.43),axis,[
                    (.467,.133),(.477,.147),(.525,.159),(.525,.191),
                    (.55,.328),(.548,.362),(.495,.373),(.495,.445,tire),
                    (.499,.454,tire),(.507,.458,tire),(.517,.456,tire),
                    (.527,.439,tire),(.538,.432,tire),(.562,.430,tire),
                    (.611,.428,tire),(.620,.421,frame),(.620,.363,iron),
                    (.608,.351),(.59,.341),(.568,.201),(.572,.165),
                    (.643,.15),(.65,.141)],web,56)
                # Inner disc rings and hub
                lathe((x,0,.43),axis,[(.194,.123),(.216,.147),(.216,.278,tire),
                    (.229,.287),(.261,.287,tire),(.274,.278),(.274,.16),(.295,.123)],iron,32)
                cyl(x,s*.649,.43,.112,.051,black,Y,24)
            flush(prefix+('Wheelset A' if sign>0 else 'Wheelset B'),origin=(x,0,.43))
        for j in [-1,1]:
            box(center+j*.27,0,.54,.205,1.91,.20,iron)
            for s in [-1,1]:
                box(center+j*.735,.245*s,.546,.19,.25,.265,frame)
                box(center+j*.724,.245*s,.68,.27,.31,.055,iron)
        cyl(center,0,.78,.14,.46,black,Z)
        for s in [-1,1]:
            y=.94*s
            top=[(-1.215,.887),(-.88,.887),(-.49,.816),(-.35,.756),(.35,.756),
                 (.49,.816),(.88,.887),(1.215,.887)]
            bottom=[(1.215,.796),(.864,.775),(.72,.706),(.626,.49),(.59,.39),
                    (.51,.346),(.404,.35),(.335,.408),(-.335,.408),(-.404,.35),
                    (-.51,.346),(-.59,.39),(-.626,.49),(-.72,.706),(-.864,.775),(-1.215,.796)]
            prism([(center+a,z) for a,z in top+bottom],y,.226,frame)
            prism([(center+a,z) for a,z in [(-.39,.49),(-.31,.65),(-.21,.694),
                (.21,.694),(.31,.65),(.39,.49),(.285,.445),(-.285,.445)]],1.062*s,.037,iron)
            box(center,1.094*s,.573,.473,.052,.105,pale)
            for j in [-1,1]:
                x=center+j*1.05
                prism([(x-j*a,z) for a,z in [(-.136,.52),(-.074,.573),(.091,.553),
                    (.23,.47),(.491,.478),(.566,.41),(.538,.364),(.23,.36),
                    (.13,.338),(.075,.284),(-.068,.282),(-.147,.36)]],y,.245,frame)
                box(x,y,.693,.314,.29,.236,frame)
                box(x,y,.569,.36,.316,.037,pale)
                box(x,y,.813,.348,.33,.042,pale)
                box(x-j*.52,1.064*s,.39,.141,.087,.157,pale)
                box(x-j*.52,1.067*s,.312,.189,.125,.038,iron)
                # Lower eye and folded top hanger on the outboard damper
                box(x-j*.52,1.145*s,.355,.113,.171,.057,frame)
                box(x-j*.52,1.139*s,.982,.135,.234,.044,iron)
                for k in [-1,1]:
                    box(x-j*.52,(1.18+k*.065)*s,.946,.082,.024,.088,frame)
                for h in [-1,1]:
                    box(x+.112*h,1.092*s,.687,.015,.016,.202,iron)
                box(x-j*.591,.57*s,.466,.164,.128,.254,iron)
        flush(prefix+'Castings',.007,(center,0,.55))
        for s in [-1,1]:
            y=.94*s
            lathe((center,y,0),Z,[(.713,.269),(.745,.329),(.776,.346,rubber),(.79,.328,rubber),
                    (.824,.356,rubber),(.881,.356,rubber),(.924,.313,rubber),
                    (.937,.275),(.955,.314),(.998,.314)],iron,32)
            for j in [-1,1]:
                x=center+j*1.05
                axis=(0,s,0)
                lathe((x,0,.43),axis,[(.706,.145),(.752,.167),(.997,.167),
                     (1.036,.158),(1.07,.151,iron),(1.076,.136,iron),(1.08,.122),
                     (1.101,.115),(1.108,.105)],pale,32)
                bolts(x,1.11*s,.43,.092,6)
                cyl(x-j*.53,1.113*s,.409,.056,.036,iron,Y)
                cyl(x-j*.53,1.141*s,.409,.031,.024,zinc,Y,6)
                cyl(center+j*.234,1.126*s,.575,.059,.053,frame,Y,22)
                cyl(center+j*.234,1.155*s,.575,.024,.012,zinc,Y,6)
                if j==1:
                    cyl(x,1.135*s,.43,.088,.067,black,Y,24)
                    cyl(x,1.17*s,.43,.064,.01,iron,Y,24)
                    pipe([(x,1.186*s,.43),(x-.09,1.19*s,.597),(x-.157,1.19*s,.815),
                            (x-.206,1.16*s,.922),(x-.51,1.14*s,.986)],.013,rubber)
                dx=center+j*.53
                cyl(dx,1.18*s,.545,.04,.415,iron,Z)
                cyl(dx,1.18*s,.728,.051,.26,frame,Z)
                cyl(dx,1.18*s,.898,.017,.122,zinc,Z)
                cyl(dx,1.18*s,.93,.047,.117,black,Y)
                cyl(dx,1.262*s,.93,.025,.024,zinc,Y,6)
                cyl(dx,1.217*s,.363,.037,.067,iron,Y,14)
                cyl(dx,1.259*s,.363,.018,.022,zinc,Y,6)
                pipe([(center+j*.24,1.10*s,.8),(center+j*.436,1.12*s,.851),
                      (center+j*.55,1.12*s,.948),(center+j*.65,1.15*s,.98)],.013,line)
                pipe([(x-j*.28,.757*s,.56),(x-j*.42,.75*s,.68),
                      (x-j*.56,.62*s,.72),(center+j*.29,.52*s,.667)],.024,rubber)
        flush(prefix+'Air suspension and journals',origin=(center,0,.55))

    # Support rails and shallow transverse crossmembers below floor
    for s in [-1,1]:
        box(-.23,s*.48,.946,18.7,.106,.114,black)
        box(0,s*1.128,.965,10.27,.074,.074,iron)
        box(0,s*.217,.903,10.52,.241,.106,black)
    for a in range(-5,6):
        box(a,0,.949,.091,2.383,.098,iron)
        box(a,0,.898,.113,2.404,.018,iron)
    for s in [-1,1]:
        # Open guard frames
        for x,w in ((-4.79,.347),(3.635,.424)):
            for f in [-1,1]:
                box(x+f*w/2,s*1.154,.61,.03,.046,.693,iron)
                box(x+f*w/2,s*.808,.279,.029,.739,.03,iron)
            for z in [.271,.664]:
                box(x,s*1.154,z,w+.03,.046,.032,iron)
            box(x,s*.643,.418,w+.034,.033,.323,black)
    flush('3468 · Underframe supports',.003)

    def cabinet(s,x0,x1,count,paint,bottom=.243,depth=.668,offset=1.178,vents=(),data=True):
        w=x1-x0; h=.916-bottom; x=(x0+x1)/2; z=bottom+h/2
        back=offset-depth; middle=s*(offset-depth/2)
        # Folded equipment case with eased corners, retained door clearances.
        a,b=w/2,h/2
        r=min(.012,a*.12,b*.12)
        prism([(x+u,z+v) for u,v in [(-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),
                                      (a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r)]],
              middle,depth,paint)
        for side in [-1,1]:
            xx=x+side*(w/2-.076)
            box(xx,middle,.948,.077,depth,.094,iron)
            box(xx,middle,bottom+.012,.058,depth+.05,.036,iron)
            box(xx,s*(back-.024),z,.058,.048,h,iron)
        box(x,s*(offset+.004),.901,w+.016,.052,.027,line)
        box(x,s*(offset+.004),bottom+.017,w,.047,.024,iron)
        for k in range(count):
            wd=(w-.016)/count; cx=x0+.008+wd*(k+.5)
            box(cx,s*(offset+.006),z,wd-.005,.018,h-.055,black)
            box(cx,s*(offset+.019),z,wd-.018,.032,h-.071,paint)
            if data:
                box(cx,s*(offset+.039),z+.028, min(.145,wd*.51),.01,.052,iron)
                box(cx,s*(offset+.046),z+.03,min(.127,wd*.43),.005,.035,label)
                box(cx,s*(offset+.05),z+.034,min(.096,wd*.35),.004,.006,iron)
            for f in [-1,1]:
                tx=cx+f*(wd/2-.047)
                box(tx,s*(offset+.042),.848,.029,.021,.075,iron)
                box(tx,s*(offset+.053),.847,.022,.008,.048,zinc)
                box(tx,s*(offset+.046),bottom+.065,.067,.021,.035,iron)
                box(tx,s*(offset+.063),bottom+.068,.057,.016,.018,zinc)
            if k in vents:
                for i in range(6):
                    vz=bottom+.115+.025*i
                    box(cx,s*(offset+.038),vz,wd*.55,.009,.014,black)
                    # Folded rain lip above the recessed slot, pitched downwards.
                    box(cx,s*(offset+.046),vz+.008,wd*.57,.016,.006,boxgrey)
                    box(cx,s*(offset+.056),vz+.005,wd*.57,.005,.009,zinc)
    # Mountain side (visible in reference), then sea side.
    cabinet(-1,-4.431,-3.897,1,boxgrey)
    cabinet(-1,-3.84,-3.34,1,frame,.283,vents=(0,))
    cabinet(-1,-3.293,-1.583,3,boxgrey,.251)
    cabinet(-1,-1.457,-.863,1,earth,.269)
    cabinet(-1,-.671,-.255,1,khaki,.298,.538,1.137,data=False)
    cabinet(-1,-.077,.935,1,earth,.255)
    cabinet(-1,.951,3.247,3,iron,.264,.415,.738,data=False)
    cabinet(-1,3.976,4.419,1,boxgrey,.294,.394,.986,data=False)
    cabinet(-1,-9.502,-8.84,1,iron,.32,.764,.986,data=False)
    flush('3468 · Mountain side equipment',.003)
    cabinet(1,-4.434,-1.569,5,boxgrey,.26,vents=(0,4))
    cabinet(1,-.94,.157,1,earth,.417,.673,1.155)
    cabinet(1,.549,2.187,2,boxgrey,.26)
    cabinet(1,2.782,3.162,1,earth,.281,.581,1.094)
    cabinet(1,-9.496,-8.821,1,frame,.279,.734,1.081,data=False)
    flush('3468 · Sea side equipment',.003)

    def reservoir(x,y,z,r,length):
        a=length/2
        profile=[(-a,.25*r),(-a+.018,r*.53),(-a+.049,r*.779),(-a+.092,r*.935),(-a+.15,r)]
        lathe((x,y,z),X,profile+[(-p,t) for p,t in profile[::-1]],khaki,28)
        for f in [-1,1]:
            xx=x+f*length*.317
            cyl(xx,y,z,r+.009,.042,iron,X,28)
            cyl(xx,y,z,r+.012,.022,line,X,28)
            for j in [-1,1]:
                box(xx,y+j*r,z+(.98-z)*.5,.066,.027,.985-z,iron)
            cyl(x+f*a,y,z,.044,.081,line,X)
            cyl(x+f*(a+.038),y,z,.031,.056,brass,X,6)
            pipe([(x+f*(a+.048),y,z),(x+f*(a+.092),y,z),
                  (x+f*(a+.123),y,z+.04),(x+f*(a+.123),y,.879),
                  (x+f*(a+.123),y*.5,.88)],.018,line)
        cyl(x,y,z-r-.021,.021,.065,brass,Z,8)
        cyl(x,y,z-r-.056,.035,.014,drain,Z,12)
    reservoir(2.275,-.984,.567,.208,1.258)
    reservoir(4.334,.625,.563,.227,1.117)
    reservoir(-4.455,.042,.574,.208,1.229)
    for s in [-1,1]:
        for j in range(3):
            y=s*(.096+j*.079)
            z=.749-.044*j
            pipe([(-5.31,y,.887),(-5.151,y,z),(-3.887,y,z),(-3.737,y,.545-j*.044),
                  (3.421,y,.545-j*.044),(3.65,y,z),(5.118,y,z),(5.269,y,.887)],.026 if j else .032, line if j==1 else iron)
            pipe([(-5.08,s*(.826+.058*j),.861),(-4.717,s*(.826+.058*j),.861),
                 (-4.52,s*(.765+.058*j),.849)],.014,line)
            pipe([(3.134,s*(.823+.07*j),.818),(3.898,s*(.823+.07*j),.818),
                  (4.155,s*(.782+.07*j),.881),(5.204,s*(.782+.07*j),.881)],.021,iron)
            for x in [-3.441,-1.912,-.717,.712,2.041,3.173]:
                cyl(x,y,.545-j*.044,.035,.044,zinc,X,12)
        for x in [-3.441,-1.912,-.717,.712,2.041,3.173]:
            box(x,.278*s,.657,.035,.039,.546,iron)
            box(x,.146*s,.394,.035,.31,.029,iron)
        # Connection loops between equipment, suspended conduits at each bogie.
        for f in [-1,1]:
            pipe([(f*4.953,s*1.052,.926),(f*4.984,s*1.048,.604),
                  (f*5.052,s*1.047,.478),(f*5.167,s*1.036,.469),(f*5.217,s*1.025,.574),
                  (f*5.237,s*.99,.815),(f*5.406,s*.984,.852)],.019,rubber)
            for j in range(3):
                y=.124+j*.075
                cyl(f*7.129,s*y,.908,.029,4.382,iron,X,10)
        pipe([(-9.627,.397*s,.895),(-9.627,.407*s,.595),(-9.506,.416*s,.464),
              (-9.41,.55*s,.44),(-9.323,.731*s,.53)],.027,rubber)
    flush('3468 · Receivers, pipework and cable looms')
target=collection('03 • TS running gear')
build_bogie()
print(len(target.objects))
