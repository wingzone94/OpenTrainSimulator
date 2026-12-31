"""Headless OBJ fallback for inspection of a disposable saved 3268 scene."""

from pathlib import Path
import bpy, json

source = Path(__file__).with_name("08_Export.py")
exec(source.read_text().split("bpy.ops.wm.obj_export")[0])
Path(destination).with_name("palette.json").write_text(json.dumps(palette))
with open(destination, "w") as out:
    offset = normal = 1
    for obj in scene.objects:
        if obj.name.split("__")[0] not in groups.values() or obj.type not in (
            "FONT",
            "CURVE",
            "MESH",
        ):
            continue
        m = obj.to_mesh()
        mat = obj.matrix_world
        rot = mat.to_3x3().inverted_safe().transposed()
        print("o", obj.name, file=out)
        for v in m.vertices:
            print("v", *(mat @ v.co), file=out)
        m.calc_loop_triangles()
        last = None
        for t in m.loop_triangles:
            key = m.materials[t.material_index].name
            if key != last:
                print("usemtl", key, file=out)
            last = key
            face = []
            for v, n in zip(t.vertices, t.split_normals):
                from mathutils import Vector

                print("vn", *(rot @ Vector(n)).normalized(), file=out)
                face.append(f"{offset+v}//{normal}")
                normal += 1
            print("f", *face, file=out)
        offset += len(m.vertices)
        obj.to_mesh_clear()
