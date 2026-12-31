"""285-series nose study. Run Blender on quality_bake's End blend with -- OUTDIR."""

import bpy
import math
import sys
from pathlib import Path
from mathutils import Vector

scene = bpy.context.scene
source = Path(bpy.data.filepath)
if source.name != "RSO_B3W285_End_L0.blend":
    raise ValueError("Use the W285 lead car from quality_bake.py")
out = Path(sys.argv[-1]).resolve()
out.mkdir(parents=True, exist_ok=True)
if source.parent == out:
    raise ValueError("Keep studies separate from the source cache")

(body,) = scene.objects
paint = bpy.data.materials.new("Regional study")
paint.use_nodes = True
nodes = paint.node_tree.nodes
tint = nodes.new("ShaderNodeVertexColor")
tint.layer_name = "AO"
paint.node_tree.links.new(
    tint.outputs["Color"], nodes["Principled BSDF"].inputs["Base Color"]
)
for slot in body.material_slots:
    slot.material = paint


def material(name, rgb, metallic, roughness):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (*rgb, 1)
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness
    return mat


seal = material("Rubber", (0.009, 0.008, 0.009), 0.02, 0.59)
rim = material("Lip", (0.22, 0.20, 0.18), 0.85, 0.25)
black = material("Recess", (0.012, 0.009, 0.007), 0.38, 0.24)
mirror = material("Reflector", (0.67, 0.60, 0.49), 0.89, 0.14)
amber = material("Amber lens", (0.9, 0.24, 0.018), 0.32, 0.17)
ivory = material("Ivory lens", (0.94, 0.79, 0.60), 0.36, 0.15)
slot = material("Smoked cover", (0.013, 0.009, 0.012), 0.11, 0.19)


# Hand-fitted X section of the existing nose (metres), at Z=1.339.
def surface(y, z):
    section = [
        (0.72, 9.801),
        (0.841, 9.784),
        (0.981, 9.759),
        (1.108, 9.734),
        (1.165, 9.719),
        (1.218, 9.696),
        (1.267, 9.667),
        (1.31, 9.633),
    ]
    for (a, x), (b, w) in zip(section, section[1:]):
        if a <= y <= b:
            return x + (w - x) * (y - a) / (b - a) + 0.15 * (z - 1.339)
    raise ValueError(y)


def housing(name, sign, y, z, radius, extension, layers):
    verts, faces, mats = [], [], []
    steps = 32
    for k, (ratio, depth, mat) in enumerate(layers):
        for i in range(steps):
            angle = 2 * math.pi * i / steps
            c = math.cos(angle)
            u = y + radius * ratio * c + math.copysign(extension, c)
            h = z + radius * ratio * math.sin(angle)
            verts.append((surface(u, h) + depth, sign * u, h))
            if k:
                a = (k - 1) * steps + i
                b = (k - 1) * steps + (i + 1) % steps
                faces.append([a, b, b + steps, a + steps][::sign])
                mats.append(mat)
    faces.append(list(range(len(verts) - steps, len(verts)))[::sign])
    mats.append(layers[-1][2])
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    for mat in dict.fromkeys(mats):
        mesh.materials.append(mat)
    for poly, mat in zip(mesh.polygons, mats):
        poly.material_index = mesh.materials.find(mat.name)
    scene.collection.objects.link(bpy.data.objects.new(name, mesh))


scene.render.engine = "CYCLES"
scene.cycles.samples = 5
scene.cycles.use_denoising = False
scene.render.resolution_x = 840
scene.render.resolution_y = 400
scene.render.resolution_percentage = 100
scene.world = bpy.data.worlds.new("Diffuse sky")
scene.world.color = (0.54, 0.56, 0.61)
target = Vector((9.76, 1.055, 1.22))
bpy.ops.object.camera_add(location=(12.75, 2.15, 1.48))
scene.camera = bpy.context.object
scene.camera.rotation_euler = (
    (target - scene.camera.location).to_track_quat("-Z", "Y").to_euler()
)
scene.camera.data.type = "ORTHO"
scene.camera.data.ortho_scale = 0.87
bpy.ops.object.light_add(type="AREA", location=(11, 1.55, 3.10))
key = bpy.context.object
key.data.energy = 95
key.data.size = 1.5
key.rotation_euler = (target - key.location).to_track_quat("-Z", "Y").to_euler()


def render(stage):
    scene.render.filepath = str(out / ("W285_" + stage + ".png"))
    bpy.ops.render.render(write_still=True)


render("original")
for sign in (-1, 1):
    for y, z, lens in [(0.95, 1.235, amber), (1.165, 1.255, ivory)]:
        housing(
            "Optical cup",
            sign,
            y,
            z,
            0.101,
            0,
            [
                (1, -0.005, seal),
                (0.99, 0.043, seal),
                (0.953, 0.048, rim),
                (0.906, 0.048, seal),
                (0.851, 0.035, black),
                (0.686, 0.034, black),
                (0.606, 0.043, mirror),
                (0.505, 0.041, mirror),
                (0.431, 0.052, lens),
                (0.217, 0.058, lens),
            ],
        )
render("cups")
for sign in (-1, 1):
    housing(
        "Lower insert",
        sign,
        1.05,
        1.110,
        0.016,
        0.145,
        [
            (1, -0.005, seal),
            (0.99, 0.026, seal),
            (0.89, 0.029, rim),
            (0.72, 0.026, black),
            (0.62, 0.024, slot),
        ],
    )
render("inserts")
bpy.ops.wm.save_as_mainfile(filepath=str(out / "W285_study.blend"), compress=True)
