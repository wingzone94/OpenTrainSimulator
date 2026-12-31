"""Export the active 3268F scene from a disposable copy, after saving the .blend.
Change only the export destination before running via MCP for Blender.
Copy the printed JSON next to whole.obj as palette.json.
"""
import bpy
import json

destination = bpy.path.abspath("//whole.obj")
scene = bpy.context.scene
groups = {'01':'NOSE','02':'SIDE','03':'GEAR','04':'MID','05':'PAN'}
for c in scene.collection.children:
    if c.name[:2] not in groups:
        continue
    c.hide_viewport = False
    c.hide_render = False
    tag = groups[c.name[:2]] + '__'
    for obj in list(c.objects):
        if not obj.name.startswith(tag):
            obj.name = tag + obj.name

materials = [m for m in bpy.data.materials if 'rgb' in m]
palette = {}
for i, material in enumerate(materials):
    material.name = 'M' + str(i).zfill(3)
    palette[material.name] = [material['rgb'],material['metal'],material['rough'],material['glow']]
bpy.context.view_layer.update()
bpy.ops.wm.obj_export(filepath=destination,forward_axis='Y',up_axis='Z',apply_modifiers=False,
                      export_uv=False,export_normals=True,export_materials=True,export_triangulated_mesh=True)
print(json.dumps(palette))
