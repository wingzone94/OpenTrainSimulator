"""Render isolated, straight bridge studies from test_tozai_east --profile.
Usage: blender -b -P Tools/RailArt/quality_tozai.py -- /path/to/profile.txt
"""

import sys, bpy, math
from pathlib import Path
from mathutils import Vector

sys.path.insert(0, "Tools/RailArt")
import mesh, scenery, tama

profile = Path(sys.argv[-1]).resolve()
rows = {
    float(m): (int(w), int(a), int(wet), float(h))
    for m, w, a, wet, h in (r.split() for r in profile.read_text().splitlines())
}
mesh.setup()
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 6
scene.cycles.use_denoising = False
scene.render.resolution_x = 960
scene.render.resolution_y = 460
scene.render.resolution_percentage = 100
scene.world = bpy.data.worlds.new("Sky")
scene.world.color = (0.58, 0.76, 1)
for image in bpy.data.images:
    if image.name.startswith("Fleet_"):
        image.alpha_mode = "CHANNEL_PACKED"
bpy.ops.object.light_add(type="SUN")
sun = bpy.context.object
sun.data.energy = 3.4
sun.rotation_euler = Vector((0.37, -0.55, -1)).to_track_quat("-Z", "Y").to_euler()
bpy.ops.object.camera_add()
cam = scene.camera = bpy.context.object
cam.data.clip_end = 120000
cam.data.clip_start = 3
cam.data.lens = 30


def build(key, fn):
    m = mesh.Mesh(key, 1)
    fn(m)
    ob = m.build(export=False)
    ob.hide_render = True
    return ob


truss = build("LandTamaTruss", tama.truss)


def rail(m):
    for i in range(32):
        m.box((i + 0.5) * 25 / 32, 0, 0.06, 0.18, 2.17, 0.12, "concrete")
    for s in [-1, 1]:
        m.box(12.5, s * 0.566, 0.178, 25, 0.069, 0.133, "rail")
    m.box(12.5, 0, -0.05, 25, 3.74, 0.18, "gravel")
    for h in (5.7, 6.12):
        m.rod((0, 0, h), (25, 0, h), 0.014, "ink", 5)


railbed = build("Rails", rail)
town = build("LandApart", scenery.city)
for center, label, eye, aim in [
    (31637.5, "KyuEdogawa", (-101, 0, 2.8), (-26, -2, 6)),
    (37175, "Edogawa", (-225, 0, 2.8), (-150, -3, 4)),
    (28100, "Arakawa", (-150, 0, 2.8), (-75, -25, 4)),
]:
    for new in [False, True]:
        obs = []

        def instance(source, x, y, z):
            obj = source.copy()
            obj.hide_render = False
            scene.collection.objects.link(obj)
            obj.location = (100 * x, -100 * y, 100 * z)
            obs.append(obj)

        m = mesh.Mesh("Review", 0)
        for x in range(-300, 326, 25):
            u = center + x
            m.part = f"segment {x}"
            w, a, wet, h = rows[u]
            if not new:
                w = 27525 <= u < 28200 or 31525 <= u < 31750
                a = False
                wet = 27525 <= u < 28250 or 31575 <= u < 31700 or 37000 <= u < 37350
            if w:
                instance(truss, x, 0, 0)
            for y in (0, 4):
                instance(railbed, x, y, 0)
            m.box(x + 12.5, 2, -0.72, 25, 10, 1.28, "concrete")
            for s in (-1, 1):
                m.box(x + 12.5, 2 + s * 4.88, 0.32, 25, 0.25, 0.905, "concrete")
            if a:
                for at in (u, u + 12.5):
                    m.part = f"arch {at}"
                    z = rows[at][3]
                    z1 = rows[at + 12.5][3]
                    t = at - center
                    for y in (-2.55, 6.55):
                        mid = rows[at + 6.25][3]
                        m.rod((t, y, z), (t + 6.25, y, mid), 0.54, "skyblue", 4)
                        m.rod((t + 6.25, y, mid), (t + 12.5, y, z1), 0.54, "skyblue", 4)
                        edge = y + (0.32 if y < 2 else -0.32)
                        for height in (0.91, 1.29):
                            m.box(t + 6.25, edge, height, 12.6, 0.062, 0.062, "rail")
                        for post in range(5):
                            m.box(
                                t + 1.25 + post * 2.5,
                                edge,
                                0.95,
                                0.065,
                                0.065,
                                0.71,
                                "rail",
                            )
                        m.box(t + 6.25, y, 0.25, 12.5, 0.68, 1.02, "skyblue")
                        m.box(t + 6.25, y, mid * 0.5, 0.24, 0.26, mid, "skyblue")
                    if z > 8:
                        m.box(t, 2, z, 0.38, 9.1, 0.47, "skyblue")
            m.box(
                x + 12.5,
                2,
                -7.1 if wet else -7.8,
                25,
                400,
                0.4,
                "glass" if wet else "grass",
            )
            if new and label == "Arakawa":
                m.box(x + 12.5, 37, -2.1, 25, 21, 0.62, "asphalt")
                if u == 28000:
                    m.box(-87.5, 2, 10.6, 19, 300, 1.52, "concrete")
            if x > 240:
                for y in [-55, 44]:
                    instance(town, x, y, -7.6)
        obs.append(m.build(export=False))
        obs[-1].hide_render = False
        cam.location = Vector(eye) * 100
        cam.rotation_euler = (
            (Vector(aim) * 100 - cam.location).to_track_quat("-Z", "Y").to_euler()
        )
        scene.render.filepath = str(profile.parent / f"{label}-{int(new)}.png")
        bpy.ops.render.render(write_still=True)
        for obj in obs:
            bpy.data.objects.remove(obj, do_unlink=True)
