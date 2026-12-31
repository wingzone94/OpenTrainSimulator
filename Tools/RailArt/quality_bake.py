"""Blender headless L0 study. Keep original normals, topology, UV and alpha."""

import bpy
import numpy as np
import sys
from pathlib import Path


def read(seq, field, width, dtype=np.float32):
    buf = np.empty((len(seq), width), dtype)
    seq.foreach_get(field, buf.ravel())
    return buf


def contact(p, n, radius):
    # Sample the hemisphere above each corner against occupied vertex cells.
    origin = p.min(0) - 4 * radius
    q = (p - origin) / radius
    grid = np.zeros(tuple(q.max(0).astype(int) + 6), bool)
    grid[tuple(q.astype(int).T)] = True
    hits = np.zeros(len(p), np.float32)
    for axis in np.vstack((np.eye(3), -np.eye(3))).astype("f"):
        probe = q + n * 1.8 + axis * 0.88
        hits += grid[tuple(probe.astype(int).T)]
    return hits / 6


def bake(path, out):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    (obj,) = bpy.context.scene.objects
    m = obj.data
    m.calc_loop_triangles()
    idx = read(m.loop_triangles, "loops", 3, np.int32).ravel()
    v = read(m.vertices, "co", 3)
    mat = np.array(obj.matrix_world, dtype="f")
    p = (v @ mat[:3, :3].T + mat[:3, 3])[
        read(m.loops, "vertex_index", 1, np.int32).ravel()
    ]
    n = read(m.corner_normals, "vector", 3) @ np.linalg.inv(mat[:3, :3])
    n /= np.maximum(1e-8, np.linalg.norm(n, axis=1, keepdims=True))
    uv = read(m.uv_layers.active.data, "uv", 2)
    attr = m.color_attributes["AO"]
    col = read(attr.data, "color", 4)
    assert attr.domain == "CORNER" and np.isfinite([p, n]).all()
    glass = read(m.loop_triangles, "material_index", 1, np.int32).ravel() != 0
    original = col.copy()
    factors = []
    for radius, strength in ((0.045, 0.24), (0.014, 0.18)):
        f = 1 - strength * contact(p, n, radius)
        f[idx[np.repeat(glass, 3)]] = 1
        factors.append(f)
        col[:, :3] *= f[:, None]
        attr.data.foreach_set("color", col.ravel())
    np.savez(
        out / (path.stem + ".npz"),
        p=p[idx],
        n=n[idx],
        uv=uv[idx],
        ao=original[idx],
        final=read(attr.data, "color", 4)[idx],
        f=np.array(factors)[:, idx],
        glass=glass,
        loops=idx,
    )
    bpy.ops.wm.save_as_mainfile(
        filepath=str(out / (path.stem + ".blend")), compress=True
    )


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1 :]
    out = Path(args[0]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    for arg in args[1:]:
        path = Path(arg).resolve()
        if not (out / (path.stem + ".blend")).exists():
            bake(path, out)
