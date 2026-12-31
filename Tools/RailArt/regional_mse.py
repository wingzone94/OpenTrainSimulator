"""Prepare the PhotoFleet geometry for Blender and the UE 4.27 FBX importer.

X is forward, U is to the driver's left, Z is rail height. The FBX importer
converts from the right handed frame. Do not reflect the second axis here.
"""
from pathlib import Path
import json
import os
import shutil
import struct
import subprocess
import tempfile
import zlib
import bpy
import numpy as np
from mesh import setup, save, ROOT, OUT
from relative_media import localize
from regional_index import merge_partial, write_index

SRC = Path(__file__).resolve().parent / 'PhotoFleet'


def png(path, array):
    def pack(tag, data):
        return (struct.pack('>I', len(data)) + tag + data +
                struct.pack('>I', zlib.crc32(tag + data)))
    h, w, channels = array.shape
    header = struct.pack('>IIBBBBB', w, h, 8, {3: 2, 4: 6}[channels], 0, 0, 0)
    scan = b''.join(b'\0' + row.tobytes() for row in array)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + pack(b'IHDR', header)
                     + pack(b'IDAT', zlib.compress(scan, 4)) + pack(b'IEND', b''))


def surfaces(palette):
    # 16x16 swatches. The 16% UV gutter protects paint edges in distant mips.
    size = 128
    edge = size * 16
    base = np.zeros((edge, edge, 4), dtype=np.uint8)
    normal = np.full((edge, edge, 3), (128, 128, 255), dtype=np.uint8)
    mask = np.full_like(normal, (255, 134, 0))
    rng = np.random.default_rng(5213020)
    for index, entry in enumerate(palette.values()):
        code, rough, metal, *light = entry
        rgb = np.array(list(bytes.fromhex(code)))
        r, c = divmod(index, 16)
        area = np.s_[r*size:(r+1)*size, c*size:(c+1)*size]
        grain = rng.normal(size=(size, size))
        brush = rng.normal(size=(size, 1)) * metal
        micro = (grain * (.18 + .9*rough) + brush * 1.55) if not light else np.zeros_like(grain)
        base[area][:, :, :3] = np.clip(rgb + micro[:, :, None], 0, 255).round()
        base[area][:, :, 3] = round(255*min(1, light[0] if light else 0))
        mask[area][:, :, 1] = np.clip(rough*255 + micro*3, 0, 255).round()
        mask[area][:, :, 2] = round(metal*255)
        for axis in range(2):
            normal[area][:, :, axis] = np.clip(128 + np.gradient(micro, axis=1-axis), 0, 255).round()
    for key, data in [('N', normal), ('BC', base), ('ORM', mask)]:
        path = ROOT/'Textures'/('Regional_'+key+'.png')
        png(path, data)
        for node in bpy.data.materials['Body'].node_tree.nodes:
            if node.type == 'TEX_IMAGE' and Path(node.image.filepath).name == 'Fleet_'+key+'.png':
                node.image = bpy.data.images.load(str(path), check_existing=True)
                if key != 'BC':
                    node.image.colorspace_settings.name = 'Non-Color'


def build(root, label, lod, keys, collection, record):
    raw = np.fromfile(root/(label+'.f32'), dtype='<f4').reshape(-1, 3, 11)
    assert len(raw) == record['count'] and np.isfinite(raw).all()
    pts = (raw[:, :, :3] * 100).round(4)
    cross = np.cross(pts[:, 1]-pts[:, 0], pts[:, 2]-pts[:, 0])
    keep = np.linalg.norm(cross, axis=1) > 1e-7
    pts, raw, cross = pts[keep], raw[keep], cross[keep]
    verts, ids = np.unique(pts.reshape(-1, 3), axis=0, return_inverse=True)
    ids = ids.reshape(-1, 3)
    unique = np.sort(np.unique(np.sort(ids, axis=1), axis=0, return_index=True)[1])
    ids, pts, raw, cross = ids[unique], pts[unique], raw[unique], cross[unique]
    mesh = bpy.data.meshes.new(label)
    mesh.from_pydata(verts.tolist(), [], ids.tolist())
    mesh.update()
    mesh.materials.append(bpy.data.materials['Body'])
    glass_keys = [keys.index(k) for k in ('clear', 'cabclear') if k in keys]
    glass = np.isin(raw[:, 0, 9], glass_keys)
    if glass.any():
        mesh.materials.append(bpy.data.materials['Glass'])
        mesh.polygons.foreach_set('material_index', glass.astype(np.int32))
    if mesh.validate() or not len(ids):
        raise ValueError('Invalid triangle mesh '+label)
    # Project on the two strongest in-plane axes, preserving brushed-metal direction.
    pairs = np.array([[1, 2], [0, 2], [0, 1]])[abs(cross).argmax(axis=1)]
    xy = np.take_along_axis(pts, pairs[:, None, :], axis=2)
    xy -= xy.min(axis=1, keepdims=True)
    xy /= np.maximum(xy.max(axis=1, keepdims=True), 1e-8)
    swatch = raw[:, :, 9]
    xy[:, :, 0] = (swatch % 16 + .16 + .68*xy[:, :, 0])/16
    xy[:, :, 1] = 1 - (swatch // 16 + .84 - .68*xy[:, :, 1])/16
    mesh.uv_layers.new(name='UV0').data.foreach_set('uv', xy.ravel())
    tint = np.ones((len(ids), 3, 4), dtype=np.float32)
    tint[:, :, :3] = np.clip(raw[:, :, 6:9], 0, 1)
    color = mesh.color_attributes.new(name='AO', type='BYTE_COLOR', domain='CORNER')
    color.data.foreach_set('color', tint.ravel())
    mesh.polygons.foreach_set('use_smooth', np.ones(len(ids), dtype=np.bool_))
    mesh.normals_split_custom_set(raw[:, :, 3:6].reshape(-1, 3).tolist())
    mesh.update()
    obj = bpy.data.objects.new(label, mesh)
    collection.objects.link(obj)
    record.update(exported=len(ids), vertices=len(verts), glass=int(glass.sum()),
                  bounds_cm=[verts.min(axis=0).tolist(), verts.max(axis=0).tolist()])
    print('OTModel', label, 'triangles', len(ids), 'glass', record['glass'], flush=True)
    obj.hide_viewport = bool(lod)
    obj.hide_render = bool(lod)
    plates=[]
    if label.startswith(('RSO_B3M600_End_', 'RSO_B3M600_Rear_', 'RSO_B3MSE_Rear_')):
        lamp_id=record['parts'].index('lamps')
        # The service hatches also contain gunmetal screws. Select only
        # the two tall lamp faces, before extending their open boundaries.
        radial = np.abs(pts[:,:,1])
        face_zone = np.all((radial>59.) & (radial<87.) &
                           (pts[:,:,2]>52.) & (pts[:,:,2]<105.) &
                           (pts[:,:,0]>955.) & (pts[:,:,0]<997.),axis=1)
        for mat in ('gunmetal','obsidian'):
            idx=keys.index(mat)
            selection=np.flatnonzero(face_zone & (raw[:,0,10]==lamp_id)&(raw[:,0,9]==idx))
            # Keep only components spanning the full lamp height. The
            # nearby small access-cover screws can share this swatch.
            adjacent={}
            for face in selection:
                for vertex in ids[face]:
                    adjacent.setdefault(vertex,set()).add(face)
            unseen=set(selection)
            chosen=[]
            while unseen:
                pending=[unseen.pop()]
                component=[]
                while pending:
                    t=pending.pop()
                    component.append(t)
                    for vertex in ids[t]:
                        more=adjacent[vertex].intersection(unseen)
                        pending.extend(more)
                        unseen.difference_update(more)
                if np.ptp(pts[component,:,2])>32.:
                    chosen.extend(component)
            plates.append((mat,idx,np.asarray(sorted(chosen),dtype=np.int32)))
    return obj,plates


def export_edited(obj, lod):
    label = obj.name
    position = obj.location.copy()
    obj.location = (0.,0.,0.)
    obj.hide_viewport = False
    obj.hide_render = False
    bpy.context.view_layer.update()
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    if list(bpy.context.selected_objects) != [obj]:
        raise RuntimeError('Unexpected FBX selection '+label)
    result = bpy.ops.export_scene.fbx(
        filepath=str(OUT/(label+'.fbx')), use_selection=True, axis_forward='-Y',
        axis_up='Z', global_scale=1., apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS',
        mesh_smooth_type='FACE', use_triangles=True, colors_type='SRGB', object_types={'MESH'},
        bake_anim=False, use_custom_props=False, path_mode='STRIP', use_metadata=False)
    if 'FINISHED' not in result:
        raise RuntimeError(label+' FBX export failed')
    localize(OUT/(label+'.fbx'))
    obj.location = position
    obj.select_set(False)
    obj.hide_viewport = bool(lod)
    obj.hide_render = bool(lod)
    return obj


def generate():
    setup()
    with tempfile.TemporaryDirectory(prefix='Regional-', dir=ROOT) as tmp:
        root = Path(tmp)
        subprocess.run([shutil.which('node') or '/usr/local/bin/node',
                        str(SRC/'export.cjs'), tmp], check=True)
        manifest = json.loads((root/'assets.json').read_text())
        archive = ROOT/'Regional.json'
        # A partial export can contain the original R521 / Meet* set. It
        # must not remove other material / mesh records from the shared index.
        merge = bool(os.environ.get('OT_EXPORT_ONLY'))
        if merge and not archive.is_file():
            raise FileNotFoundError('Partial export requires the shared Regional.json')
        previous = json.loads(archive.read_text()) if merge else {}
        if merge and previous['palette'] != manifest['palette']:
            raise ValueError('A new palette requires a full export')
        from mse_sculpt import edit_body, save_evidence, file_hash
        expected = {'RSO_B3'+family+'_'+role for family in ('M600','MSE')
                    for role in ('End','Rear','Mid','Pan')}
        expected.add('RSO_B3M600_Idle')
        if set(manifest['meshes']) != expected:
            raise ValueError('Isolated MSE stage requires the 9 body meshes')
        surfaces(manifest['palette'])
        bodies=[]
        for i, (name, records) in enumerate(manifest['meshes'].items()):
            group = bpy.data.collections.new(name)
            bpy.context.scene.collection.children.link(group)
            for lod, rec in enumerate(records):
                obj,plates = build(root, name+'_L'+str(lod), lod, list(manifest['palette']), group, rec)
                obj.location.y = 440*i
                bodies.append((obj,lod,rec,plates))
        name='Branch_M600_MSE'
        if len(bodies)!=27:
            raise ValueError('Expected 9 bodies with 3 LODs')
        bpy.context.view_layer.update()
        save(name+'_BeforeEdit')
        entries=[]
        for obj,lod,record,plates in bodies:
            entry=edit_body(obj,record,plates)
            export_edited(obj,lod)
            entry['export_sha256']=file_hash(OUT/(obj.name+'.fbx'))
            entries.append(entry)
        bpy.context.view_layer.objects.active=None
        bpy.context.view_layer.update()
        save(name)
        save_evidence(ROOT,name,entries)
        write_index(archive, merge_partial(previous, manifest) if merge else manifest)
