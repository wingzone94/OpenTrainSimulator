"""Blender 4.5. Pass input and output directories after --. Keep per-face glass slots."""
import bpy,sys,re,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from palette import uv
src,dest=map(Path,sys.argv[-2:])
slots=dict(Stone='concrete',Wall='render',Roof='roof',Glass='glass',Trim='bark',Body='facade',
 Bark='bark',LeafDark='leaf3',LeafLight='leaf2',Leaf='leaf',LeafRust='rust',LeafGold='yellow',LeafAutumn='orange',Metal='frame',
 Underframe='undercar',InteriorFloor='carpet',RoofGray='alloy',SatinStainless='metal',SkyBlue='skyblue',LineYellow='yellow',DarkRubber='rubber',
 WindowTrim='frame',DisplayDark='ink',Headlamp='lamp',TailLamp='red',FrontAccentBrown='brown',InteriorWhite='white',DisplayTeal='teal',SeatBlue='cloth',SeatYellow='cream',Glass_Tinted='glass',Glass_Tinted_Distant='glass')
for f in sorted(src.glob('OT*_L?.fbx')):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.ops.import_scene.fbx(filepath=str(f),use_custom_normals=True,colors_type='SRGB')
 objs=[o for o in bpy.context.scene.objects if o.type=='MESH']
 assert objs
 for o in objs:
  m=o.data
  layer=m.uv_layers.active
  assert layer
  for p in m.polygons:
   name=re.sub(r'\.\d+$','',m.materials[p.material_index].name).removeprefix('Body_')
   swatch=slots[name]
   for i in p.loop_indices:
    u,v=layer.data[i].uv
    layer.data[i].uv=uv(swatch,.20+.60*max(0,min(u,1)),.20+.60*max(0,min(v,1)))
 print('mapped',f.name,len(objs),sum(len(o.data.polygons) for o in objs),flush=True)
 bpy.ops.export_scene.fbx(filepath=str(dest/f.name),object_types={'MESH'},use_mesh_modifiers=False,add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE',colors_type='SRGB',use_triangles=True)
