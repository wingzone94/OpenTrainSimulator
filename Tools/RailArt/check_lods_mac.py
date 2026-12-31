"""Read exported FBX through Blender. Record all LODs before importing into UE."""
from pathlib import Path
import sys, json, hashlib
import bpy
import numpy as np

def floats(seq, name, dims, dtype=np.float32):
    a = np.empty((len(seq), dims), dtype)
    seq.foreach_get(name, a.ravel())
    return a

def inspect(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj, = bpy.context.scene.objects
    m = obj.data
    mat = np.asarray(obj.matrix_world)
    xyz = floats(m.vertices, 'co', 3) @ mat[:3,:3].T + mat[:3,3]
    normals = floats(m.corner_normals, 'vector', 3)
    uv = floats(m.uv_layers.active.data, 'uv', 2)
    ao = floats(m.color_attributes['AO'].data,'color',4)
    m.calc_loop_triangles()
    idx = floats(m.loop_triangles,'vertices',3,np.int32)
    if not len(idx) or not all(np.isfinite(a).all() for a in (xyz, normals, uv, ao)):
        raise ValueError(path)
    errors = int((np.abs(np.linalg.norm(normals, axis=1)-1)>.01).sum())
    _, keys = np.unique(xyz, axis=0, return_inverse=True)
    unique = np.unique(np.sort(keys.reshape(-1)[idx], axis=1), axis=0)
    extent = np.ptp(xyz, axis=0)
    if path.stem.endswith(('_End_L0','_Rear_L0','_Pan_L0','_Mid_L0','_Cab_L0')):
        if not 12 < extent[0] < 28 or not 2 < extent[1] < 4:
            raise ValueError(f'{path}: body scale {extent}')
    return dict(sha256=hashlib.sha256(path.read_bytes()).hexdigest(), triangles=len(idx),
                bounds_mm=np.rint(extent*1000).astype(int).tolist(),
                uv_min=uv.min(axis=0).tolist(),uv_max=uv.max(axis=0).tolist(),
                normal_errors=errors, duplicate_triangles=len(idx)-len(unique),
                colors=len(ao), materials=[a.name for a in m.materials])

args = sys.argv[sys.argv.index('--')+1:]
out = Path(args[0])
items = {}
for name in args[1:]:
    for level in range(3):
        path = Path('Art/Export') / f'{name}_L{level}.fbx'
        items[path.stem] = inspect(path)
with out.open('x') as f:
    json.dump(items,f,indent=2)
for key, rec in items.items():
    if rec['normal_errors'] or rec['duplicate_triangles'] or any(
        b <= a for a,b in zip(rec['uv_min'],rec['uv_max'])):
        raise ValueError(key)
print("Checked",len(items),"FBX files")
