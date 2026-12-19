"""OT fleet studio. Run via studio_mac.py. All source files are opened read-only."""
import hashlib
import json
import math
import sys
from pathlib import Path
import bpy
from mathutils import Vector

DIR = Path(__file__).resolve().parent
sys.path.insert(0,str(DIR))
import reference_views
ART = DIR.parents[1] / 'Art'
target, role, dest, width, samples, *shots = sys.argv[sys.argv.index('--') + 1:]
assert bpy.app.version[:3] == (4, 5, 17), bpy.app.version
optical = 'optical' in shots
assert not optical or (shots == ['optical'] and role == 'Front')
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
cy = scene.cycles
cy.device = 'CPU'
cy.samples = int(samples)
cy.use_denoising = True
cy.denoiser = 'OPENIMAGEDENOISE'
if int(samples) <= 2:
    cy.denoising_prefilter = 'FAST'
    cy.denoising_quality = 'FAST'
cy.max_bounces = 3
cy.diffuse_bounces = 1
cy.glossy_bounces = 2
cy.transparent_max_bounces = 10
cy.sample_clamp_indirect = 3
cy.seed = 4272
r = scene.render
r.threads_mode = 'FIXED'
r.threads = 1
r.image_settings.file_format = 'PNG'
r.image_settings.color_mode = 'RGB'
r.resolution_percentage = 100
r.resolution_x = int(width)
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
scene.world = bpy.data.worlds.new("Studio daylight")
scene.world.use_nodes = True
scene.world.node_tree.nodes['Background'].inputs[0].default_value = (.49, .55, .62, 1)
scene.world.node_tree.nodes['Background'].inputs[1].default_value = .60

# Read only the L0 objects that were exported by mesh.py, before the Blender
# layout offsets were applied. Build in metres, reflecting FleetView's y.
stock = json.loads((DIR / "stock.json").read_text())[target]
prefix = 'R' + target + '_'
cab = role == 'Front'
green = role.startswith('Green')
spec = stock[role.lower()] if green else stock
portals = spec['doors'] if green else stock['cabDoors' if cab else 'ordinaryDoors']
leaf = prefix + ('Door5' if role == 'Green5' and target == '113' else 'Door4' if green else 'Door')
models = {}


def source(file, names):
    with bpy.data.libraries.load(str(ART / (file + '.blend')), link=False) as (src, dst):
        labels = [name + '_L0' for name in names]
        assert set(labels) <= set(src.objects), (file, set(labels) - set(src.objects))
        dst.objects = labels
    for name, obj in zip(names, dst.objects):
        models[name] = obj.data
        print('Source', file, obj.name, len(obj.data.polygons), flush=True)


def place(name, x=0, y=0, z=0, flip=False, scale=1):
    obj = bpy.data.objects.new(name, models[name])
    scene.collection.objects.link(obj)
    obj.scale = (.01 * scale,) * 3
    obj.location = (x, -y, z)
    obj.rotation_euler.z = math.pi if flip else 0
    return obj


source(target, [prefix + role, leaf] + ([prefix + 'Head', prefix + 'Tail'] if cab else []))
place(prefix + role)
if cab or role=='Coach':
    badge=prefix+('Signs' if cab else 'Side')
    source(target,[badge])
    place(badge)
for x in portals:
    for side in (-1, 1):
        for offset in ([0] if green else [-spec['leaf'] / 2, spec['leaf'] / 2]):
            place(leaf, x + offset, side * (spec['width'] / 2 - .013), flip=side < 0)
if cab:
    head = place(prefix + 'Head')
    tail = place(prefix + 'Tail')
    face = spec['pitch'] / 2
    lcd = target == 'E235'
    source('Cabs', ['Cab' + target, 'CabNeedle'] +
           (['CabPower', 'CabBrake'] if target == '113' else ['CabMain']))
    place('Cab' + target, face)
    place('CabNeedle', face - (1.024 if lcd else 1.013), -.796 if lcd else -.795,
          2.094 if lcd else 2.086, scale=.84 if lcd else 1)
    if target == '113':
        place('CabPower', face - 1.248, -1.149, 2.087)
        place('CabBrake', face - 1.248, -.392, 2.087)
    else:
        place('CabMain', face - 1.248, -1.149, 2.04)

# Restore relative atlas paths and use the emission channel stored in BC.a.
train_objects=[]
photo_angles = {'reference', 'detail', 'daylight', 'optical'}
if photo_angles.intersection(shots):
    # Actual source fleet meshes; distant coaches use the same lower LOD
    # that ships in the game. The track geometry is kept out of studio shots.
    names=[prefix+name for name in ('Coach','Green4','Green5','Door','Door4','Pan','Front')]
    if target=='113':names.append(prefix+'Door5')
    with bpy.data.libraries.load(str(ART / (target+'.blend')),link=False) as (src,dst):
        dst.objects=[name+'_L1' for name in names]
    for key,obj in zip(names,dst.objects):models[key+'_far']=obj.data
    source(target, [prefix+'Side'])
    previous=-spec['pitch']/2
    for j in range(1,11):
        # Match CarLayout.h. The front car in this direction is car 11.
        number=11-j
        part={4:'Green4',5:'Green5',1:'Front'}.get(number,'Coach')
        data=stock[part.lower()] if part.startswith('Green') else stock
        span=data['pitch']
        x=previous-span*.5
        previous-=span
        train_objects.append(place(prefix+part+'_far',x,flip=j==10))
        if number in (3,7,10):
            train_objects.append(place(prefix+'Pan_far',x-6.217))
        if part=='Coach':
            train_objects.append(place(prefix+'Side',x))
        if number==1:
            train_objects.append(place(prefix+'Signs',x,flip=True))
            train_objects.append(place(prefix+'Tail',x,flip=True))
            train_objects.append(place('Cab'+target,x-span*.5,flip=True))
        openings=data['doors'] if part.startswith('Green') else data['cabDoors' if j==10 else 'ordinaryDoors']
        leaf_key='Door5' if target=='113' and part=='Green5' else 'Door4' if part.startswith('Green') else 'Door'
        for doorpos in openings:
            for side in (-1,1):
                for offset in ([0] if part.startswith('Green') else [-data['leaf']/2,data['leaf']/2]):
                    train_objects.append(place(prefix+leaf_key+'_far',x+(-1 if j==10 else 1)*doorpos+offset,side*(data['width']*.5-.013),flip=side<0))
    with bpy.data.libraries.load(str(ART/'RightOfWay.blend'),link=False) as (src,dst):
        dst.objects=['LandTrack_L1','LandLine_L1','LandGantry_L1']
    for name,obj in zip(('track','line','gantry'),dst.objects):
        models[name]=obj.data
    for x in range(-225,26,25):train_objects.append(place('track',x,0,-.242))
    for x in range(-200,1,50):
        train_objects.append(place('line',x,0,-.242))
        train_objects.append(place('gantry',x-6,0,-.242))
for mat in {m for mesh in models.values() for m in mesh.materials}:
    nt = mat.node_tree
    bsdf = nt.nodes.get('Principled BSDF')
    if mat.name.startswith('Glass'):
        bsdf.inputs['Alpha'].default_value = .642
        continue
    for n in list(nt.nodes):
        if n.type != 'TEX_IMAGE':
            continue
        path = ART / 'Textures' / Path(n.image.filepath).name
        assert path.is_file(), path
        n.image.filepath = str(path)
        if path.name == 'Fleet_BC.png':
            n.image.alpha_mode = 'CHANNEL_PACKED'
            nt.links.new(n.outputs['Color'], bsdf.inputs['Emission Color'])
            strength = nt.nodes.new('ShaderNodeMath')
            strength.operation = 'MULTIPLY'
            strength.inputs[1].default_value = 2.1
            nt.links.new(n.outputs['Alpha'], strength.inputs[0])
            nt.links.new(strength.outputs[0], bsdf.inputs['Emission Strength'])
    assert mat.name.startswith('Display') or bsdf.inputs['Emission Strength'].is_linked, mat.name


def surface(name, rgb, roughness, metal=0.):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes['Principled BSDF']
    bsdf.inputs['Base Color'].default_value = (*rgb, 1.)
    bsdf.inputs['Roughness'].default_value = roughness
    bsdf.inputs['Metallic'].default_value = metal
    return m


def block(name, pos, dims, material, bevel=0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=pos)
    o = bpy.context.object
    o.name = name
    o.dimensions = dims
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    o.data.materials.append(material)
    if bevel:
        mod = o.modifiers.new('Edge', 'BEVEL')
        mod.width = bevel
        mod.segments = 3


# A level, untextured inspection floor. Rail top z=0 in the stock data.
floor = surface('Floor', (.205, .245, .285), .52)
steel = surface('Track', (.165, .175, .19), .3, .74)
rail = surface('Head', (.41, .44, .47), .21, .82)
block('Deck', (0, 0, -.32), (500, 500, .32), floor)
classic_floor=bpy.context.object
for sg in [-1, 1]:
    for z, w, h, mat in [(-.151, .136, .018, steel), (-.089, .025, .11, steel), (-.02, .068, .04, rail)]:
        block('Rail', (0, sg*.5675, z), (22.7, w, h), mat, .005)


def aim(o, target):
    o.rotation_euler = (Vector(target) - o.location).to_track_quat('-Z', 'Y').to_euler()


def light(name, pos, power, size, rgb, point):
    data = bpy.data.lights.new(name, 'AREA')
    data.shape = 'RECTANGLE'
    data.size, data.size_y = size
    data.energy = power
    data.color = rgb
    obj = bpy.data.objects.new(name, data)
    scene.collection.objects.link(obj)
    obj.location = pos
    aim(obj, point)


light('Warm key', (12, -7, 10), 2950, (7, 5), (1, .896, .79), (6, 0, 1.85))
light('Long softbox', (-4, -6, 8), 2800, (16, 2.5), (.84, .92, 1), (0, 0, 1.9))
light('Rim', (-1, 5, 8), 4600, (19, 2.8), (.76, .87, 1), (0, 0, 2.4))
light('Vertical bounce', (16, 3, 4), 760, (2, 6), (1, .975, .94), (9, 0, 2))
camera = bpy.data.cameras.new("Inspection")
scene.camera = bpy.data.objects.new("Inspection", camera)
scene.collection.objects.link(scene.camera)
camera.sensor_fit = 'HORIZONTAL'
camera.sensor_width = 36.
camera.clip_start = .015
camera.clip_end = 600.
# Fixed positions for before/after alignment. Unit is one metre.
views = {
    'left': ((21., -4.83, 2.318), (9.14, 0., 1.973), 78., .86),
    'right': ((21., 4.83, 2.318), (9.14, 0., 1.973), 78., .86),
    'sign': ((18., 0., 3.223), (9.67, 0., 3.101), 105., .441),
    'blind': ((14., .06, 3.26), (9.67, 0., 3.375), 85., .412),
    'rim': ((18., 1.4, 2.119), (9.48, 1.068, 3.172), 149., .78),
    'angle': ((21., -7.65, 3.65), (4.97, 0., 1.43), 52., .58),
    'side': ((0., -34., 2.), (0., 0., 2.), 22.65, .31),
    'front': ((30., 0., 2.), (0., 0., 2.), 6.35, .82),
    'rear': ((30., 0., 2.), (0., 0., 2.), 6.35, .82),
    'cab': ((8.05, .78, 2.45), (9.10, .68, 2.14), 20., .59),
}
# Seamless background. Keep the cove behind the rolling stock in each view.
profile = [(13 + 6*math.sin(j*math.pi/48), -.16 + 6*(1-math.cos(j*math.pi/48))) for j in range(25)]
profile.append((19., 30.))
backdrop = bpy.data.meshes.new('Cyclorama')
backdrop.from_pydata([(-d, y, z) for d,z in profile for y in (-60,60)], [],
                     [(i, i+1, i+3, i+2) for i in range(0, 2*len(profile)-2, 2)])
for polygon in backdrop.polygons:
    polygon.use_smooth = True
backdrop.materials.append(floor)
sweep = bpy.data.objects.new('Seamless', backdrop)
scene.collection.objects.link(sweep)
# Daylight shots share the reference projection and use the same sun.
area_lights = [o for o in scene.objects if o.type == 'LIGHT']
if optical:
    import studio_optical
    # Keep the cab fill independent of the four studio softboxes.
    optics = studio_optical.configure(models, ART / 'Textures', light, face)
sun_data = bpy.data.lights.new('Daylight', 'SUN')
sun_data.energy = 2.25
sun_data.angle = math.radians(4.)
sun_data.color = (1., .91, .79)
sun = bpy.data.objects.new('Daylight', sun_data)
scene.collection.objects.link(sun)
sun.location = (5.6, 5.5 if target == '113' else -5.5, 6.1)
aim(sun, (0., 0., 0.))
background = scene.world.node_tree.nodes['Background']
sunlit = {'daylight', 'detail', 'optical'}
if sunlit.intersection(shots):
    # Fingerprints are sampled before the first shot. The guard runs Blender
    # by itself and no asset builds should run in parallel.
    sources = [ART / (name+'.blend') for name in (target,'Cabs','RightOfWay')]
    sources.extend([DIR/'stock.json', DIR/'reference_views.py', Path(__file__).resolve()])
    if optical:
        sources.append(DIR/'studio_optical.py')
    sources.extend(sorted({ART/'Textures'/Path(im.filepath).name for im in bpy.data.images
                           if im.source == 'FILE' and im.filepath}))
    source_digests = {str(f.relative_to(DIR.parents[1])):hashlib.sha256(f.read_bytes()).hexdigest()
                      for f in sources}
for shot in shots:
    natural = shot in sunlit
    sun.hide_render = not natural
    for obj in area_lights:
        obj.hide_render = natural
    background.inputs[1].default_value = .31 if natural else .60
    if cab:
        head.hide_render = shot == 'rear'
        tail.hide_render = not head.hide_render
    ref=shot in photo_angles
    for obj in train_objects:obj.hide_render=not ref
    for obj in scene.objects:
        if obj.name.split('.')[0] in ('Rail','Seamless'):obj.hide_render=ref
    camera.shift_x=camera.shift_y=0.
    classic_floor.location.z=-.65 if ref else -.32
    if ref:
        pos,at,optic,ratio,camera.shift_x,camera.shift_y=reference_views.view(target)
    else:pos, at, optic, ratio = views[shot]
    sweep.rotation_euler.z = math.atan2(pos[1]-at[1], pos[0]-at[0])
    scene.camera.location = pos
    aim(scene.camera, at)
    r.resolution_y = round(r.resolution_x * ratio)
    # Border renders use the original plate coordinates, not a shorter
    # camera standoff. Keep inclusive/exclusive bounds at integral pixels.
    r.use_border = r.use_crop_to_border = (shot in ('detail', 'optical'))
    x0, y0, x1, y1 = 0, 0, r.resolution_x, r.resolution_y
    if r.use_border:
        x0 = round((112 if target == '113' else 464) * r.resolution_x / 960)
        x1 = x0 + round(480 * r.resolution_x / 960)
        y0, y1 = (round(y * r.resolution_y / 640) for y in (64, 624))
        r.border_min_x = (x0 + .01) / r.resolution_x
        r.border_max_x = (x1 + .01) / r.resolution_x
        r.border_min_y = (r.resolution_y - y1 + .01) / r.resolution_y
        r.border_max_y = (r.resolution_y - y0 + .01) / r.resolution_y
    if shot in ['side', 'front', 'rear']:
        camera.type = 'ORTHO'
        camera.ortho_scale = optic
    else:
        camera.type = 'PERSP'
        camera.lens = optic
    path = Path(dest) / f'{target}_{role}_{shot}.png'
    if path.exists():
        raise FileExistsError(path)
    r.filepath = str(path)
    bpy.ops.render.render(write_still=True)
    if natural:
        # Include the exact input identities and camera transform in the
        # monitor log. This also protects against comparing stale .blend files.
        data = dict(target=target, role=role, shot=shot, samples=cy.samples, seed=cy.seed,
                    blender=bpy.app.version_string, sensor_mm=camera.sensor_width, lens_mm=camera.lens,
                    position_m=pos, aim_m=at, shift=[camera.shift_x, camera.shift_y],
                    full_size=[r.resolution_x,r.resolution_y], crop=[x0,y0,x1,y1],
                    input_sha256=source_digests,
                    png_sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        if optical:
            data['optics'] = optics
        print('OT compare', json.dumps(data, ensure_ascii=False), flush=True)
        if path.parent.name.startswith('Astra'):
            with path.with_suffix('.json').open('x',encoding='utf-8') as sidecar:
                json.dump(data, sidecar, ensure_ascii=False, indent=2)
    print('OT render', path, flush=True)
