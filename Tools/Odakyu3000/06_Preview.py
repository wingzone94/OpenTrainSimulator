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
from mathutils import Vector
target=rig=collection('06 • Studio')
cam=put(bpy.data.objects.new('3268F review',bpy.data.cameras.new('Lens')))
scene.camera=cam
def pose(x,y,z,tx,ty,tz,mm):
 cam.data.lens=mm;cam.location=(x,y,z)
 cam.rotation_euler=(Vector((tx,ty,tz))-cam.location).to_track_quat('-Z','Y').to_euler()
pose(25.8,-7.4,3.7,7.7,0,2.10,78)
for i,(pos,watts,size) in enumerate([((16,-8,10),1700,7),((0,7,7),1800,8),((6,-7,4),700,9)]):
 lamp=bpy.data.lights.new('Softbox','AREA');lamp.energy=watts;lamp.shape='DISK';lamp.size=size
 ob=put(bpy.data.objects.new('Softbox',lamp));ob.location=pos;ob.rotation_euler=(Vector((6,0,2))-ob.location).to_track_quat('-Z','Y').to_euler()
for a in bpy.context.screen.areas:
 if a.type=='VIEW_3D':
  v=a.spaces.active;v.shading.type='SOLID';v.shading.color_type='MATERIAL';v.shading.show_cavity=True;v.overlay.show_overlays=False
  v.region_3d.view_perspective='CAMERA'
bpy.context.view_layer.update()

print(scene.name,len(scene.objects))
