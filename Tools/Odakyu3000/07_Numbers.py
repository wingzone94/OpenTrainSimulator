import bpy,math
from math import pi,sin,cos
scene=bpy.context.scene
old=bpy.data.objects.get('Fr3468.001')
def mesh(n,v,f,m):
    me=bpy.data.meshes.new(n)
    me.from_pydata(v,[],f)
    me.materials.append(m)
    me.update()
    old.data=me
def edit_digits():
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
    C=[(-.94,.48),(-.79,.78),(-.48,.97),(.45,.97),(.79,.77),(.90,.47),(.77,.19),(.52,-.03),(-.69,-.63),(-.94,-.88),(-.94,-.97),(.98,-.97)]
    polyline('Fr3268_2',[(-.972+y*.037,1.729+z*.04) for y,z in C],.019,old.data.materials[0])
if old is not None:
    edit_digits()
    for o in scene.objects:
        if o.type=='FONT' and o.data.body=='3468':
            o.data.body='3268'
            o.name=o.name.replace('3468','3268')
        if o.name.startswith('Fr3468'):
            o.name=o.name.replace('Fr3468','Fr3268')
    scene.collection.children['01 • Front 3468'].name='01 • Front 3268'
    scene.name='3268F • 3268'
    scene['formation_to_fujisawa']='3268 3218 3318 3368 3418 3468'
    bpy.context.view_layer.update()
print(scene.name,[(o.name,o.data.body) for o in scene.objects if o.type=='FONT' and '3268' in o.name])
