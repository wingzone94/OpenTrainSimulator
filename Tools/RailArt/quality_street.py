"""Controlled roadside material review. Run in a scratch copy with Blender."""

import sys
from pathlib import Path
import bpy
from mathutils import Vector

sys.path.insert(0, "Tools/RailArt")
import mesh, scenery as kit

mesh.setup()
# Alpha holds an independent mask, not colour coverage.
nt = bpy.data.materials["Body"].node_tree
for node in nt.nodes:
    if node.type == "TEX_IMAGE":
        node.image.alpha_mode = "CHANNEL_PACKED"
ao = nt.nodes.new("ShaderNodeVertexColor")
ao.layer_name = "AO"
mix = nt.nodes.new("ShaderNodeMixRGB")
mix.blend_type = "MULTIPLY"
mix.inputs[0].default_value = 1
socket = nt.nodes.get("Principled BSDF").inputs["Base Color"]
nt.links.new(socket.links[0].from_socket, mix.inputs[1])
nt.links.new(ao.outputs[0], mix.inputs[2])
nt.links.new(mix.outputs[0], socket)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 10
scene.cycles.use_denoising = False
scene.render.resolution_x = 960
scene.render.resolution_y = 480
scene.render.resolution_percentage = 100
scene.world = bpy.data.worlds.new("Day")
scene.world.color = (0.58, 0.73, 0.94)
for key, x, y, fn, args in [
    ("HomeA", 0, 0, kit.house, [0]),
    ("HomeB", 11, 0, kit.house, [1]),
    ("HomeC", -11, 0, kit.house, [2]),
    ("Office", 19, -45, kit.city, [1]),
    ("Apart", -8, -29, kit.city, [0]),
    ("Hill", 0, -108, kit.wood, []),
    ("Elm", -5.3, 3, kit.tree, [1]),
    ("Oak", 6, -2, kit.tree, [0]),
    ("Shrub", 2, 6, kit.bushes, []),
]:
    m = mesh.Mesh("Land" + key, 0)
    fn(m, *args)
    ob = m.build(export=False)
    ob.location = (100 * x, 100 * y, 0)
m = mesh.Mesh("Street")
m.box(0, 0, -0.15, 220, 220, 0.3, "asphalt")
m.build(export=False)
bpy.ops.object.light_add(type="SUN")
sun = bpy.context.object
sun.data.energy = 3.2
sun.rotation_euler = Vector((0.53, -0.68, -1)).to_track_quat("-Z", "Y").to_euler()
bpy.ops.object.camera_add()
cam = scene.camera = bpy.context.object
cam.data.clip_end = 80000
cam.data.clip_start = 2
for i, (pos, look, lens) in enumerate(
    [((4, 17, 2.7), (0, 0, 4.5), 30), ((7, 20, 3), (-5, -30, 12), 51)]
):
    cam.location = Vector(pos) * 100
    cam.rotation_euler = (
        (Vector(look) * 100 - cam.location).to_track_quat("-Z", "Y").to_euler()
    )
    cam.data.lens = lens
    scene.render.filepath = str(Path.cwd() / f"street{i}.png")
    bpy.ops.render.render(write_still=True)
