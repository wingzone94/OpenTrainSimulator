"""Thin windows and painted metal for the optical inspection shot only.

The source .blend files are never changed. The reflection probe uses the
sin(elevation) convention of reflection.py, not an equirectangular HDRI.
"""
import math

import bpy

IOR = 1.52
PASS = (.56, .68, .70, 1.)
CAB_WATTS = 8.


def paint(tree, base, bsdf):
    """Keep the existing normal/roughness/metal/emission setup from mesh.py."""
    corners = tree.nodes.new('ShaderNodeVertexColor')
    corners.layer_name = 'AO'
    color = tree.nodes.new('ShaderNodeMixRGB')
    color.blend_type = 'MULTIPLY'
    color.inputs[0].default_value = 1.
    tree.links.new(base, color.inputs[1])
    tree.links.new(corners.outputs['Color'], color.inputs[2])
    tree.links.new(color.outputs['Color'], bsdf.inputs['Base Color'])


def glazing(tree, probe):
    """A single sheet with no ray displacement. Preserve the real view through
    the opening, including visors, wipers and the separately loaded cab.
    Evaluate both lobes every sample so a 2 spp inspection stays legible.
    """
    tree.nodes.clear()

    def make(kind):
        return tree.nodes.new('ShaderNode' + kind)

    def feed(socket, value):
        if isinstance(value, (int, float, tuple)):
            socket.default_value = value
        else:
            tree.links.new(value, socket)

    def mathop(op, a, b):
        n = make('Math')
        n.operation = op
        feed(n.inputs[0], a)
        feed(n.inputs[1], b)
        return n.outputs[0]

    def mix(a, b, factor, mode='MIX'):
        n = make('MixRGB')
        n.blend_type = mode
        for i, value in enumerate((factor, a, b)):
            feed(n.inputs[i], value)
        return n.outputs['Color']

    geo = make('NewGeometry')
    ray = make('VectorMath')
    ray.operation = 'SCALE'
    feed(ray.inputs[0], geo.outputs['Incoming'])
    ray.inputs['Scale'].default_value = -1.
    mirror = make('VectorMath')
    mirror.operation = 'REFLECT'
    feed(mirror.inputs[0], ray.outputs[0])
    feed(mirror.inputs[1], geo.outputs['Normal'])
    xyz = make('SeparateXYZ')
    feed(xyz.inputs[0], mirror.outputs[0])
    # Blender mirrors the train's Y (mesh.py), and PNG rows count down
    # whereas Blender texture coordinates count up.
    angle = mathop('ARCTAN2', xyz.outputs['Y'], xyz.outputs['X'])
    uv = make('CombineXYZ')
    feed(uv.inputs['X'], mathop('MULTIPLY', angle, -1. / math.tau))
    feed(uv.inputs['Y'], mathop('ADD', .5, mathop('MULTIPLY', .499, xyz.outputs['Z'])))
    env = make('TexImage')
    env.image = probe
    env.extension = 'REPEAT'
    env.interpolation = 'Linear'
    feed(env.inputs['Vector'], uv.outputs[0])

    # Two uncoated interfaces with incoherent internal reflections.
    # At normal incidence F_sheet = 2F / (1+F) is approximately 0.082.
    dielectric = make('Fresnel')
    dielectric.inputs['IOR'].default_value = IOR
    f = dielectric.outputs['Fac']
    sheet = mathop('DIVIDE', mathop('MULTIPLY', 2., f), mathop('ADD', 1., f))
    outward = mathop('SUBTRACT', 1., geo.outputs['Backfacing'])
    exterior = mathop('MULTIPLY', sheet, outward)
    absorption = mix((.96, .97, .98, 1.), PASS, outward)
    transmit = make('BsdfTransparent')
    feed(transmit.inputs['Color'], mix(absorption, (0., 0., 0., 1.), exterior))

    # The LDR probe represents external illumination. Do not let it light the
    # cab again, cast shadows, or project a bright sky onto the inside glass.
    path = make('LightPath')
    visible = mathop('MULTIPLY', path.outputs['Is Camera Ray'], exterior)
    radiance = make('Emission')
    feed(radiance.inputs['Color'], mix(env.outputs['Color'], (.87, .96, 1., 1.), 1., 'MULTIPLY'))
    feed(radiance.inputs['Strength'], visible)
    result = make('AddShader')
    feed(result.inputs[0], transmit.outputs[0])
    feed(result.inputs[1], radiance.outputs[0])
    feed(make('OutputMaterial').inputs['Surface'], result.outputs[0])


def configure(models, texture_dir, light, face):
    path = texture_dir / 'Fleet_Refl.png'
    probe = bpy.data.images.load(str(path), check_existing=True)
    probe.colorspace_settings.name = 'sRGB'
    materials = set()
    for mesh in models.values():
        for mat in mesh.materials:
            if mat.name.startswith('Body'):
                layer = mesh.color_attributes.get('AO')
                assert layer and layer.domain == 'CORNER', mesh.name
            materials.add(mat)
    bodies = panes = 0
    for mat in materials:
        tree = mat.node_tree
        if mat.name.startswith('Body'):
            bsdf = tree.nodes['Principled BSDF']
            base = bsdf.inputs['Base Color'].links[0].from_socket
            paint(tree, base, bsdf)
            bodies += 1
        elif mat.name.startswith('Glass'):
            glazing(tree, probe)
            panes += 1
    assert bodies > 0 and panes > 0, (bodies, panes)
    # A practical, non-visible ceiling fill. Only the first cab is inspected.
    light('Cab interior', (face-1.32, 0., 3.08), CAB_WATTS, (1.54, .22),
          (1., .955, .899), (face-.86, 0., 2.01))
    return dict(probe=path.name, ior=IOR, absorption_rgb=PASS[:3], cab_watts=CAB_WATTS,
                body_materials=bodies, glass_materials=panes, corner_attribute='AO')
