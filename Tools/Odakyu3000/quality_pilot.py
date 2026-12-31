"""Run after 01 in an empty Blender session, passing -- output-directory."""

import bpy, sys
from pathlib import Path
from mathutils import Vector

scene = bpy.context.scene
scene.cycles.samples = 16
scene.cycles.use_denoising = False
scene.render.threads = 2
scene.cycles.device = "CPU"
scene.render.resolution_x = 780
scene.render.resolution_y = 410
scene.render.resolution_percentage = 100
scene.world.color = (0.32, 0.34, 0.40)
scene.render.image_settings.file_format = "PNG"


def aim(obj, point):
    obj.rotation_euler = (
        (Vector(point) - obj.location).to_track_quat("-Z", "Y").to_euler()
    )


bpy.ops.object.camera_add(location=(12.6, -0.94, 1.18))
scene.camera = bpy.context.object
aim(scene.camera, (9.742, -0.63, 0.565))
scene.camera.data.lens = 130
bpy.ops.object.light_add(type="AREA", location=(11.9, -2.5, 3))
light = bpy.context.object
light.data.energy = 180
light.data.shape = "DISK"
light.data.size = 2.4
aim(light, (9.74, 0, 0.48))
parts = [o for o in scene.objects if o.name.startswith("FrPilotFillet")]
assert len(parts) == 2
for original in [True, False]:
    for o in parts:
        o.hide_render = original
    scene.render.filepath = str(
        Path(sys.argv[-1]).resolve() / ("before.png" if original else "after.png")
    )
    bpy.ops.render.render(write_still=True)
