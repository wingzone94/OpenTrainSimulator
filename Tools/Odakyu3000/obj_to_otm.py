#!/usr/bin/env python3
"""Pack the triangulated Blender 3268F OBJ into UE's five OTD3 assets.

    python3 obj_to_otm.py whole.obj data [--palette palette.json] [--report file]

Blender world XYZ, metres, forward_axis='Y', up_axis='Z', triangulation
and normals on. Material names point into the sRGB/PBR JSON palette, avoiding
the lossy conversion to MTL. No bpy, third-party modules or .mtl required.
"""
import argparse
from array import array
from collections import Counter, defaultdict
import json
import math
from pathlib import Path
import struct
import tempfile

HEADER = struct.Struct('<II')
SLOT = struct.Struct('<IfffI')
TRI = struct.Struct('<18h')
MAGIC = 0x3344544F
GROUPS = ('NOSE', 'SIDE', 'MID', 'GEAR', 'PAN', 'LEAF')
ROLES = {
    'End': ('NOSE', 'SIDE', 'GEAR'),
    'Rear': ('NOSE', 'SIDE', 'GEAR'),
    'Mid': ('MID', 'GEAR'),
    'Pan': ('MID', 'GEAR', 'PAN'),
    'Leaf': ('LEAF',),
}


def read_palette(path):
    colors = {}
    for name, values in json.loads(path.read_text(encoding='utf-8')).items():
        rgb, metal, rough, glow = values
        if not isinstance(rgb, int) or not 0 <= rgb <= 0xffffff:
            raise ValueError(f'{name}: expected 24-bit sRGB')
        if not (0 <= metal <= 1 and 0 <= rough <= 1 and 0 <= glow < 1e6):
            raise ValueError(f'{name}: invalid finish {values}')
        colors[name] = (rgb, metal, rough, glow)
    return colors


def classify(obj):
    group, delim, name = obj.partition('__')
    if not delim or group not in GROUPS[:-1]:
        raise ValueError(f'unrecognized object name {obj!r}')
    if group == 'SIDE' and name.startswith('Door_P_01_Fwd'):
        return 'LEAF', name
    # UE instantiates Leaf for every doorway and supplies live service signs.
    # UE assigns individual car numbers as well. Keep only the brand from
    # the optional text curves, never a baked destination or fixed number.
    if name.startswith('Legend_') and not name.lower().startswith('legend_odakyu'):
        return None, name
    if name.startswith(('Door_', 'FrShinjukuLocal', 'FrType', 'Fr3468', 'Fr3268',
                        'Tc_Seats', 'Tc_Handrails', 'Tc_Lighting')):
        return None, name
    if group == 'GEAR' and 'pipework' in name.lower():
        return None, name
    return group, name


def read_vec(buf, index):
    # OBJ indices are global, 1-based; negative indices count back from here.
    i = int(index)
    offset = 3 * (i - 1) if i > 0 else len(buf) + 3 * i
    if i == 0 or offset < 0 or offset + 2 >= len(buf):
        raise ValueError(f'OBJ index out of bounds: {i}')
    return buf[offset], buf[offset+1], buf[offset+2]


def corner(token, vertices, normals):
    vi, _, rest = token.partition('/')
    ni = rest.partition('/')[2]
    return read_vec(vertices, vi), read_vec(normals, ni) if ni else None


def unit(v):
    x, y, z = v
    m = math.sqrt(x*x + y*y + z*z)
    if m <= 1e-16 or not math.isfinite(m):
        return None
    return x/m, y/m, z/m


def geometric(a, b, c):
    u, v, w = b[0]-a[0], b[1]-a[1], b[2]-a[2]
    x, y, z = c[0]-a[0], c[1]-a[1], c[2]-a[2]
    return unit((v*z-w*y, w*x-u*z, u*y-v*x))


def dot(a, b):
    return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]


def pack_normal(n, face):
    # Imported split normals give curved bodywork and wheels smooth shading.
    # Never let zero vectors or inverted normals through to the runtime.
    n = unit(n) if n else None
    if not n or dot(n, face) <= 0:
        n = face
    return round(n[0]*32760), -round(n[1]*32760), round(n[2]*32760)


def pack_triangle(group, name, corners):
    (a, na), (b, nb), (c, nc) = corners
    dx = dy = 0
    if group == 'LEAF':
        # BranchGeometry.inl gives 1.395 m half-width. The forward leaf in
        # side.py is centred 333 mm forward of the first 6.85 m portal.
        dx, dy = 7183, 1395
    elif name.startswith('Tc_Cab_partition'):
        # The desk and chair share this mesh. The live cab supplies both.
        if max(a[0], b[0], c[0]) > 8.10:
            return None
        dx = 7917 - 7450
    original = geometric(a, b, c)
    if not original:
        return None
    if name.startswith('FrWindshieldGlass') and original[0] < .98:
        return None
    if name.startswith(('FrLetter', 'FrEmblem')) and original[0] < 0:
        # Single-sided decals must face the leading end.
        original = tuple(-x for x in original)
        na = nb = nc = None
    def mm(p):
        return round(p[0]*1000)-dx, round(p[1]*1000)-dy, round(p[2]*1000)
    a, b, c = mm(a), mm(b), mm(c)
    normal = geometric(a, b, c)
    if not normal:
        return None
    # Preserve the intended facing even if a thin detail changed winding
    # during mm quantisation. UE is left-handed: reflect Y on positions and
    # normals alike, without a second global reversal of the triangle order.
    if dot(normal, original) < 0:
        b, c = c, b
        nb, nc = nc, nb
        normal = tuple(-x for x in normal)
    if max(map(abs, a+b+c)) > 14000:
        raise ValueError(f'{name}: outside UE mesh bounds, check OBJ units')
    return TRI.pack(a[0], -a[1], a[2], *pack_normal(na, normal),
                    b[0], -b[1], b[2], *pack_normal(nb, normal),
                    c[0], -c[1], c[2], *pack_normal(nc, normal))


def parse_obj(source, colors):
    # Keep just two flat arrays plus packed bytes for each unique source
    # group. Reusing the same gear across four roles costs no extra buffers.
    vertices, normals = array('d'), array('d')
    batches = {k: defaultdict(bytearray) for k in GROUPS}
    seen, kept = Counter(), Counter()
    group, name, material = None, '', ''
    for lineno, raw in enumerate(source, 1):
        parts = raw.split('#', 1)[0].split()
        if not parts:
            continue
        tag = parts[0]
        try:
            if tag in ('v', 'vn'):
                if len(parts) < 4:
                    raise ValueError('short vector')
                buf = vertices if tag == 'v' else normals
                buf.extend(map(float, parts[1:4]))
            elif tag == 'o' or (tag == 'g' and '__' in raw):
                group, name = classify(' '.join(parts[1:]))
                seen[name.split('.')[0]] += 1
            elif tag == 'usemtl':
                material = ' '.join(parts[1:])
            elif tag == 'f':
                if not name:
                    raise ValueError('expected named OBJ object before faces')
                if not group:
                    continue
                if len(parts) != 4:
                    raise ValueError('export with export_triangulated_mesh=True')
                if material not in colors:
                    raise ValueError(f'{name}: unknown palette key {material!r}')
                data = pack_triangle(group, name, (corner(p, vertices, normals)
                                                    for p in parts[1:]))
                if data is not None:
                    batches[group][colors[material]].extend(data)
                    kept[name.split('.')[0]] += 1
        except (ValueError, IndexError, OverflowError, struct.error) as e:
            raise ValueError(f'OBJ line {lineno}: {e}') from e
    for group, slots in batches.items():
        if not slots:
            raise ValueError(f'no usable {group} triangles; check visibility and object names')
    for part in ('FrWindshieldGlass', 'Tc_Cab_partition_and_desk'):
        if seen[part] and not kept[part]:
            raise ValueError(f'{part}: no usable triangles')
    return batches


def write_role(folder, role, batches):
    slots = defaultdict(list)
    for group in ROLES[role]:
        for key, chunk in batches[group].items():
            if role == 'Rear' and key[3] > 4:
                key = (0x8B1912, key[1], key[2], 1.05)
            slots[key].append(chunk)
    if not 1 <= len(slots) <= 128:
        raise ValueError(f'{role}: too many or no material slots')
    triangles = 0
    with (folder / (role+'.otm')).open('wb') as out:
        out.write(HEADER.pack(MAGIC, len(slots)))
        for key, chunks in slots.items():
            count = sum(map(len, chunks)) // TRI.size
            if not 1 <= count <= 180000:
                raise ValueError(f'{role}: {count} triangles in one material')
            triangles += count
            out.write(SLOT.pack(*key, count))
            for chunk in chunks:
                out.write(chunk)
        if out.tell() > 10000000:
            raise ValueError(f'{role}: exceeds UE file size limit')
    return len(slots), triangles


def convert(obj, palette, dst, report):
    with obj.open(encoding='utf-8-sig') as source:
        batches = parse_obj(source, read_palette(palette))
    dst.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dst) as temp:
        stage = Path(temp)
        record = {role: write_role(stage, role, batches) for role in ROLES}
        for role in ROLES:
            f = stage / (role+'.otm')
            f.replace(dst / f.name)
    report.parent.mkdir(parents=True, exist_ok=True)
    report.write_text(json.dumps(record, indent=2)+'\n', encoding='utf-8')
    print(json.dumps(record))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input', type=Path, help='whole.obj or its containing directory')
    parser.add_argument('output', type=Path, help='directory for the five .otm files')
    parser.add_argument('--palette', type=Path, help='default: palette.json beside OBJ')
    parser.add_argument('--report', type=Path, help='default: OUTPUT/モデル構成.json')
    args = parser.parse_args()
    obj = args.input / 'whole.obj' if args.input.is_dir() else args.input
    try:
        convert(obj, args.palette or obj.with_name('palette.json'),
                args.output, args.report or args.output / 'モデル構成.json')
    except (OSError, ValueError) as e:
        parser.error(str(e))


if __name__ == '__main__':
    main()
