"""3112 renewal lamp study. From project root run Blender -b on the
quality_bake MeetT3000R_End_L0.blend with -P this_script -- OUTPUT_DIR.
Geometry is a visual estimate from the 3812 photograph, not a survey.
"""

from pathlib import Path
import sys
import bpy
from mathutils import Vector

source = Path(bpy.data.filepath)
out = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
if source.name != "MeetT3000R_End_L0.blend" or source.parent == out:
    raise ValueError(
        "Select the renewed 3112 End cache and a separate study directory."
    )
out.mkdir(parents=True, exist_ok=True)
scene = bpy.context.scene
(body,) = scene.objects


def material(name, rgb, metal, rough):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    shader = mat.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = (*rgb, 1)
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = rough
    return mat


paint = material("Regional study", (0.1, 0.1, 0.1), 0.15, 0.32)
tree = paint.node_tree
texture = tree.nodes.new("ShaderNodeTexImage")
texture.image = bpy.data.images.load(
    str(Path("Art/Textures/Regional_BC.png").resolve())
)
texture.image.pack()
tree.links.new(
    texture.outputs["Color"], tree.nodes["Principled BSDF"].inputs["Base Color"]
)
body.material_slots[0].material = paint
seal = material("Housing seal", (0.005, 0.006, 0.008), 0.02, 0.53)
metal = material("Brushed surround", (0.37, 0.34, 0.30), 0.74, 0.34)
mirror = material("Reflector", (0.81, 0.76, 0.68), 0.87, 0.19)
dark = material("Graphite lip", (0.044, 0.04, 0.037), 0.53, 0.28)
tail = material("Unlit marker", (0.036, 0.006, 0.009), 0.16, 0.14)
beam = material("Horizontal beam", (0.98, 0.9, 0.76), 0.06, 0.19)
bsdf = beam.node_tree.nodes["Principled BSDF"]
bsdf.inputs["Emission Color"].default_value = (1, 0.88, 0.69, 1)
bsdf.inputs["Emission Strength"].default_value = 3.5


def optic(name, side, center, height, sections):
    # Each section gives half extents, corner chamfer, setback from the
    # original face datum, and material of the surface leading into it.
    verts, faces, finishes = [], [], []
    for w, h, c, d, mat in sections:
        start = len(verts)
        for u, v in [
            (w, h - c),
            (w - c, h),
            (c - w, h),
            (-w, h - c),
            (-w, c - h),
            (c - w, -h),
            (w - c, -h),
            (w, c - h),
        ]:
            y = center + u
            # Local fit to the three profile in PhotoFleet/nose.js.
            x = 9.791 - 0.136 * (y / 1.394) ** 2 + d
            verts.append((x, side * y, height + v))
        if start:
            for i in range(8):
                a, b = start + i, start + (i + 1) % 8
                faces.append([a - 8, b - 8, b, a][::side])
                finishes.append(mat)
    faces.append(list(range(start, start + 8))[::side])
    finishes.append(mat)
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    for finish in dict.fromkeys(finishes):
        mesh.materials.append(finish)
    for face, finish in zip(mesh.polygons, finishes):
        face.material_index = mesh.materials.find(finish.name)
    scene.collection.objects.link(bpy.data.objects.new(name, mesh))


scene.render.engine = "CYCLES"
scene.cycles.samples = 8
scene.cycles.use_denoising = False
scene.render.resolution_x, scene.render.resolution_y = 800, 480
scene.render.resolution_percentage = 100
scene.world = bpy.data.worlds.new("Clouds")
scene.world.color = (0.48, 0.54, 0.63)
target = Vector((9.8, 1.079, 1.595))
bpy.ops.object.camera_add(location=(12.8, 2.13, 1.85))
scene.camera = bpy.context.object
scene.camera.rotation_euler = (
    (target - scene.camera.location).to_track_quat("-Z", "Y").to_euler()
)
scene.camera.data.type = "ORTHO"
scene.camera.data.ortho_scale = 0.666
bpy.ops.object.light_add(type="AREA", location=(11.8, 0.75, 3.3))
key = bpy.context.object
key.data.energy = 100
key.data.size = 1.1
key.rotation_euler = (target - key.location).to_track_quat("-Z", "Y").to_euler()


def render(stage):
    scene.render.filepath = str(out / ("3112_" + stage + ".png"))
    bpy.ops.render.render(write_still=True)


render("original")
for side in (-1, 1):
    optic(
        "Stepped bezel",
        side,
        1.079,
        1.595,
        [
            (0.205, 0.119, 0.013, 0.045, seal),
            (0.202, 0.117, 0.012, 0.112, seal),
            (0.198, 0.114, 0.011, 0.117, dark),
            (0.193, 0.110, 0.010, 0.117, seal),
            (0.190, 0.107, 0.010, 0.103, metal),
            (0.185, 0.102, 0.008, 0.102, metal),
        ],
    )
    optic(
        "Recessed tail lens",
        side,
        1.198,
        1.595,
        [
            (0.047, 0.081, 0.006, 0.098, dark),
            (0.045, 0.079, 0.006, 0.116, metal),
            (0.039, 0.072, 0.005, 0.116, dark),
            (0.036, 0.069, 0.004, 0.107, tail),
        ],
    )
render("surround")
for side in (-1, 1):
    optic(
        "Headlamp bowl",
        side,
        1.012,
        1.595,
        [
            (0.118, 0.098, 0.008, 0.098, dark),
            (0.115, 0.096, 0.008, 0.117, dark),
            (0.109, 0.09, 0.008, 0.119, metal),
            (0.101, 0.084, 0.009, 0.118, mirror),
            (0.084, 0.061, 0.017, 0.108, mirror),
            (0.078, 0.052, 0.020, 0.107, dark),
        ],
    )
    optic(
        "Diffuser",
        side,
        1.012,
        1.608,
        [
            (0.081, 0.037, 0.018, 0.107, mirror),
            (0.078, 0.033, 0.017, 0.115, mirror),
            (0.072, 0.029, 0.015, 0.119, beam),
            (0.057, 0.027, 0.011, 0.122, beam),
        ],
    )
render("optics")
bpy.ops.wm.save_as_mainfile(filepath=str(out / "3112_study.blend"), compress=True)
