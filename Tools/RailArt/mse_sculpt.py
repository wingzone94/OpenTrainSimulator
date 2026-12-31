"""Edit MSE body meshes in Blender, after the FBX bridge creates the actual datablocks.

Local coordinates are centimetres. Deform the whole skin field continuously,
including glass seals and paint, to avoid pulling decals away from the car.
Only lamp returns add topology. Keep hard edges, transforms and material slots.
"""
import hashlib
import json
from pathlib import Path

import bpy
import numpy as np


def ramp(value, low, high):
    t = np.clip((value-low)/(high-low), 0., 1.)
    return t*t*(3.-2.*t), 6.*t*(1.-t)/(high-low)


def band(z, a, b, c, d):
    rise, dr = ramp(z, a, b)
    fall, df = ramp(z, c, d)
    return rise*(1.-fall), dr*(1.-fall)-rise*df


def section(points, label):
    # Preserve the widest belt under the glazing, the origin and the floor.
    # Roll the shoulder in 11 mm and tuck the bottom return in 8 mm.
    x, y, z = points.T
    sign = np.sign(y)
    edge, de = ramp(abs(y), 114., 141.)
    top, dt = band(z, 282., 337., 344., 377.)
    skirt, ds = band(z, 88., 105., 112., 172.)
    roll, dr = 1.10*top+.80*skirt, 1.10*dt+.80*ds
    out = points.copy()
    out[:, 1] -= sign*edge*roll
    yy = 1.-de*roll
    yz = -sign*edge*dr
    xx = np.ones_like(x)
    xy = np.zeros_like(x)
    xz = np.zeros_like(x)
    if '_End_' in label or '_Rear_' in label or '_Idle_' in label:
        # Draw the outside cheek back 18 mm on the raked cab, 6 mm on
        # the gangway cab. Leave the coupling recess, lamps on the raked
        # cab and centre door on the gangway cab at their existing datums.
        flat = label.startswith(('RSO_B3MSE_End_', 'RSO_B3M600_Idle_'))
        amount = .60 if flat else 1.80
        reach, dx = ramp(x, 858. if flat else 638., 961.)
        cheek, dy = ramp(abs(y), 90., 137.)
        height, dz = band(z, 59., 111., 132., 205.)
        out[:, 0] -= amount*reach*cheek*height
        xx -= amount*dx*cheek*height
        xy -= amount*reach*sign*dy*height
        xz -= amount*reach*cheek*dz
    if np.min(xx*yy) < .85 or not np.isfinite(out).all():
        raise ValueError('Invalid MSE profile field '+label)
    return out, (xx, xy, xz, yy, yz)


def normals_after(normals, loops, jacobian):
    # Apply J^(-T) per corner. A split normal on a panel edge stays split.
    xx, xy, xz, yy, yz = (arr[loops] for arr in jacobian)
    nx, ny, nz = normals.T
    a = nx/xx
    b = (ny-xy*a)/yy
    c = nz-xz*a-yz*b
    v = np.column_stack((a,b,c))
    sizes = np.linalg.norm(v,axis=1)
    if np.min(sizes)<.1 or not np.isfinite(v).all():
        raise ValueError('Invalid custom split normal')
    return v/sizes[:,None]


def read_array(collection, key, width, dtype=np.float32):
    data = np.empty(len(collection)*width, dtype=dtype)
    collection.foreach_get(key,data)
    return data.reshape(-1,width)


def digest(arr):
    return hashlib.sha256(arr.tobytes()).hexdigest()


def fixed_fields(mesh):
    return {
        'loops':digest(read_array(mesh.loops,'vertex_index',1,np.int32)),
        'uv':digest(read_array(mesh.uv_layers['UV0'].data,'uv',2)),
        'color':digest(read_array(mesh.color_attributes['AO'].data,'color',4)),
        'face_materials':digest(read_array(mesh.polygons,'material_index',1,np.int32)),
        'slots':[item.name for item in mesh.materials],
        'triangles':len(mesh.polygons),
        'vertices':len(mesh.vertices),
    }


def add_lamp_returns(obj, plates, xyz, old_normals):
    """Follow each actual open panel edge, with a bevel and a recessed return.

    The curved front panel, emitters and their original UVs are retained.
    Both new rings land behind the existing front. They remain separate
    from the body skin and are joined only to their own lamp patch.
    """
    mesh = obj.data
    fixed = fixed_fields(mesh)
    tri = read_array(mesh.loops,'vertex_index',1,np.int32).reshape(-1,3)
    uv = read_array(mesh.uv_layers['UV0'].data,'uv',2)
    ao = read_array(mesh.color_attributes['AO'].data,'color',4)
    slots = read_array(mesh.polygons,'material_index',1,np.int32).ravel()
    verts = xyz.tolist()
    faces, swatches, shades, panels = [], [], [], []
    for material, swatch, selected in plates:
        for side in (-1,1):
            tris = tri[selected]
            side_mask = np.all(side*xyz[tris,1]>0,axis=1)
            patch = tris[side_mask]
            if not len(patch):
                raise ValueError('No MSE vertical lamp panel '+obj.name)
            # Cancel internal edges of the triangulated panel. Only the
            # perimeter is extended, avoiding a separate quad per triangle.
            boundary = {}
            for face in patch.tolist():
                for a,b in zip(face,face[1:]+face[:1]):
                    if (b,a) in boundary:
                        del boundary[b,a]
                    else:
                        boundary[a,b]=True
            rim = sorted(set(a for a,b in boundary))
            if (not rim or len(rim)!=len(boundary) or
                    set(rim)!={b for a,b in boundary}):
                raise ValueError('Lamp panel boundary is not a ring')
            points = xyz[rim].astype(np.float64)
            if not (points[:,0].min()>955 and points[:,0].max()<997 and
                    np.abs(points[:,1]).min()>59 and np.abs(points[:,1]).max()<87 and
                    points[:,2].min()>52 and points[:,2].max()<105):
                raise ValueError('MSE lamp outside expected nose envelope')
            center = .5*(points.min(axis=0)+points.max(axis=0))
            half = .5*np.ptp(points,axis=0)
            if half[1]<4. or half[2]<16.:
                raise ValueError('Expected tall MSE bezel')
            # Taper the bevel radially across the curved patch. Width and
            # height increments are independent of the LOD boundary count.
            metal = material=='gunmetal'
            width, setback, depth = (.28,.34,2.75) if metal else (.16,.21,1.98)
            shade = ao.reshape(-1,3,4)[selected][side_mask].mean(axis=(0,1))
            prev = {a:a for a in rim}
            for distance in (setback,depth):
                ring = {}
                for a,p in zip(rim,points):
                    q = p.copy()
                    q[0] -= distance
                    q[1:] += width*(p[1:]-center[1:])/half[1:]
                    ring[a] = len(verts)
                    verts.append(q.tolist())
                for a,b in boundary:
                    faces.extend(((prev[b],prev[a],ring[a]),(prev[b],ring[a],ring[b])))
                    swatches.extend((swatch,swatch))
                    shades.extend((shade,shade))
                prev = ring
            panels.append(dict(material=material,side=side,edges=len(rim),
                               bevel_mm=width*10,depth_mm=depth*10,triangles=4*len(rim)))
    if len(panels)!=4:
        raise ValueError('Expected two paired MSE lamp housings')
    # Build a new editable mesh datablock preserving the original index prefix.
    pts = np.asarray(verts,np.float32)
    extra = pts[np.asarray(faces)]
    normal = np.cross(extra[:,1]-extra[:,0],extra[:,2]-extra[:,0])
    length = np.linalg.norm(normal,axis=1)
    if np.min(length)<1e-6:
        raise ValueError('Degenerate lamp return')
    normals = np.concatenate((old_normals,np.repeat(normal/length[:,None],3,axis=0)))
    coord = np.array([[.20,.20],[.80,.20],[.80,.80]],np.float32)
    extra_uv = np.tile(coord,(len(faces),1,1))
    mids = np.asarray(swatches)[:,None]
    extra_uv[:,:,0] = (mids%16+extra_uv[:,:,0])/16.
    extra_uv[:,:,1] = 1.-(mids//16+extra_uv[:,:,1])/16.
    merged = bpy.data.meshes.new(obj.name+'_Bevel')
    merged.from_pydata(verts,[],tri.tolist()+faces)
    merged.update()
    for slot in mesh.materials:
        merged.materials.append(slot)
    merged.polygons.foreach_set('material_index',np.r_[slots,np.zeros(len(faces),np.int32)])
    if merged.validate():
        raise ValueError('Blender repaired the MSE lamp mesh')
    merged.uv_layers.new(name='UV0').data.foreach_set('uv',np.vstack((uv,extra_uv.reshape(-1,2))).ravel())
    color = merged.color_attributes.new(name='AO',type='BYTE_COLOR',domain='CORNER')
    color.data.foreach_set('color',np.vstack((ao,np.repeat(np.asarray(shades,np.float32),3,axis=0))).ravel())
    merged.polygons.foreach_set('use_smooth',np.ones(len(merged.polygons),dtype=np.bool_))
    merged.normals_split_custom_set(normals.tolist())
    merged.update()
    if (not merged.has_custom_normals or
            not np.array_equal(read_array(merged.loops,'vertex_index',1,np.int32)[:tri.size,0],tri.ravel()) or
            not np.array_equal(read_array(merged.uv_layers['UV0'].data,'uv',2)[:len(uv)],uv) or
            not np.allclose(read_array(merged.color_attributes['AO'].data,'color',4)[:len(ao)],ao,atol=1e-5) or
            not np.array_equal(read_array(merged.polygons,'material_index',1,np.int32)[:len(slots),0],slots)):
        raise ValueError('Lamp edit changed source assignments')
    original_name = mesh.name
    obj.data = merged
    if mesh.users==0:
        bpy.data.meshes.remove(mesh)
    merged.name = original_name
    group=obj.vertex_groups.new(name='MSE vertical lamp returns')
    group.add(list(range(len(xyz),len(pts))),1.,'REPLACE')
    return panels


def edit_body(obj, record, plates):
    mesh = obj.data
    label = obj.name
    if not mesh.has_custom_normals or len(mesh.loops)!=3*len(mesh.polygons):
        raise ValueError('Expected triangulated body and custom normals: '+label)
    fixed = fixed_fields(mesh)
    points = read_array(mesh.vertices,'co',3)
    old = read_array(mesh.corner_normals,'vector',3)
    loops = read_array(mesh.loops,'vertex_index',1,np.int32).ravel()
    target, jac = section(points.astype(np.float64), label)
    normals = normals_after(old,loops,jac)
    mesh.vertices.foreach_set('co',target.astype(np.float32).ravel())
    mesh.update()
    mesh.normals_split_custom_set(normals.tolist())
    mesh.update()
    after = read_array(mesh.vertices,'co',3)
    actual = read_array(mesh.corner_normals,'vector',3)
    if (fixed_fields(mesh)!=fixed or not mesh.has_custom_normals or
            actual.shape != old.shape or not np.isfinite(actual).all() or
            not np.allclose(np.linalg.norm(actual,axis=1),1.,atol=.002) or
            not np.allclose(target,after,rtol=0,atol=.0001)):
        raise ValueError('MSE attribute or position verification failed: '+label)
    dist = np.linalg.norm(after-points,axis=1)
    affected = np.nonzero(dist>.0001)[0]
    nchanged = int(np.sum(np.linalg.norm(actual-old,axis=1)>.0002))
    if not len(affected) or not nchanged or dist.max()>2.2:
        raise ValueError('MSE edit empty or outside profile envelope: '+label)
    if not np.array_equal(points[:,2],after[:,2]):
        raise ValueError('Vertical datum changed: '+label)
    # Record a small editable selection in each Blender mesh. Exporter does
    # not use armatures, so this selection does not become a deform rig.
    panels = add_lamp_returns(obj,plates,after,actual) if plates else []
    mesh = obj.data
    coords = read_array(mesh.vertices,'co',3)
    final_normals = read_array(mesh.corner_normals,'vector',3)
    if (not np.isfinite(coords).all() or not np.isfinite(final_normals).all() or
            not np.allclose(np.linalg.norm(final_normals,axis=1),1.,atol=.002) or
            not np.array_equal(coords[:len(after)],after)):
        raise ValueError('MSE edited mesh lost geometry or normals')
    record.update(exported=len(mesh.polygons),vertices=len(mesh.vertices))
    group = obj.vertex_groups.new(name='MSE reshaped body')
    group.add(affected.tolist(),1.,'REPLACE')
    record['bounds_cm'] = [coords.min(axis=0).tolist(),coords.max(axis=0).tolist()]
    i = int(np.argmax(dist))
    entry = dict(label=label, before_fields=fixed, fixed=fixed_fields(mesh), lamp_panels=panels, moved_vertices=len(affected),
                 normals_changed=nchanged, max_delta_mm=float(dist[i])*10.,
                 example_vertex=i, before_cm=points[i].tolist(), after_cm=after[i].tolist(),
                 before_xyz_sha256=digest(points), after_xyz_sha256=digest(coords),
                 before_normals_sha256=digest(old), after_normals_sha256=digest(final_normals))
    print('MSE Blender profile',label,len(affected),'vertices',nchanged,'normals',flush=True)
    return entry


def file_hash(path):
    h=hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda:stream.read(1048576),b''):
            h.update(chunk)
    return h.hexdigest()


def save_evidence(root, name, entries):
    paths = [root/(name+suffix+'.blend') for suffix in ('_BeforeEdit','')]
    for file in paths:
        if not file.is_file() or not file.stat().st_size:
            raise RuntimeError('Missing editable source '+str(file))
    source = Path(__file__).resolve().parent
    files = [source/'PhotoFleet/romance.js',source/'PhotoFleet/assembly.js',source/'regional.py',source/'mse_sculpt.py']
    evidence = dict(blender=bpy.app.version_string, units='cm',
                    inputs={f.name:file_hash(f) for f in files},
                    blends={file.name:file_hash(file) for file in paths},
                    meshes=entries)
    (root/'MSE_BlenderEdits.json').write_text(json.dumps(evidence,indent=2)+'\n')
