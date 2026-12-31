"""Decode original OTD3 slots to Blender study meshes. Never replace game data."""

import sys, struct, bpy
from pathlib import Path
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from quality_bake import contact


def convert(path, out):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    with path.open("rb") as stream:
        magic, count = struct.unpack("<II", stream.read(8))
        assert magic == 0x3344544F
        blocks = []
        for _ in range(count):
            color, metal, rough, glow, size = struct.unpack("<IfffI", stream.read(20))
            a = (
                np.frombuffer(stream.read(36 * size), "<i2")
                .reshape(-1, 3, 6)[:, ::-1]
                .reshape(-1, 6)
            )
            rgb = np.array([color >> 16, (color >> 8) & 255, color & 255], "f")
            blocks.append((a, np.tile(rgb, (3 * size, 1)), np.full(size, glow > 0)))
        assert not stream.read()
    a, rgb, protected = map(np.concatenate, zip(*blocks))
    p = a[:, :3].astype("f") / 1000
    n = a[:, 3:].astype("f") / 32760
    p[:, 1] *= -1
    n[:, 1] *= -1
    name = "Od3000_" + path.stem
    m = bpy.data.meshes.new(name)
    m.from_pydata(p.tolist(), [], np.arange(len(p)).reshape(-1, 3).tolist())
    m.update()
    m.normals_split_custom_set_from_vertices(n.tolist())
    obj = bpy.data.objects.new(name, m)
    bpy.context.scene.collection.objects.link(obj)
    f = np.array([1 - 0.24 * contact(p, n, 0.045), 1 - 0.18 * contact(p, n, 0.014)])
    f[:, protected.repeat(3)] = 1
    ao = np.ones((len(p), 4), "f")
    final = ao.copy()
    final[:, :3] *= f.prod(0)[:, None]
    color = final.copy()
    color[:, :3] *= (rgb / 255) ** 2.2
    m.color_attributes.new(
        name="Tint", type="FLOAT_COLOR", domain="CORNER"
    ).data.foreach_set("color", color.ravel())
    np.savez(
        out / (name + ".npz"),
        p=p,
        n=n,
        ao=ao,
        final=final,
        f=f,
        rgb=rgb,
        glass=protected,
        uv=np.zeros((len(p), 2)),
    )
    bpy.ops.wm.save_as_mainfile(filepath=str(out / (name + ".blend")), compress=True)


out = Path(sys.argv[-1]).resolve()
for path in Path("Data/Od3000").glob("*.otm"):
    convert(path, out)
