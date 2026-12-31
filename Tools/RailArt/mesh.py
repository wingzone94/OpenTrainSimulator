"""Metre-space hard-surface kit. Local x faces train head, y right, z up.
Model in game coordinates, reflect to Blender's right-handed basis on output.
Swatches are real UVs and are shared across LODs; AO is vertex-baked.
"""
from math import sin,cos,hypot,sqrt,pi,atan2
from pathlib import Path
import os
import bpy
from mathutils import Vector
from palette import uv
ROOT=Path(__file__).resolve().parents[2]/'Art'
OUT=ROOT/'Export'
OUT.mkdir(exist_ok=True,parents=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.fps=30

def requested(name):
    prefixes=os.environ.get('OT_EXPORT_ONLY','').split(',')
    return name.startswith(tuple(prefixes))

def setup():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    bpy.context.preferences.filepaths.save_version=0
    for key in ['Body','Glass','Sky']:
        mat=bpy.data.materials.new(key)
        mat.use_nodes=True
        nt=mat.node_tree; p=nt.nodes.get("Principled BSDF")
        if key=='Glass':
            p.inputs['Base Color'].default_value=(.06,.14,.17,1)
            p.inputs['Roughness'].default_value=.14
            p.inputs['Alpha'].default_value=.38
            mat.diffuse_color=(.06,.14,.17,.38)
            continue
        for su in (['BC','ORM','N'] if key=='Body' else ['Clear']):
            im=nt.nodes.new('ShaderNodeTexImage')
            path=(ROOT/'Textures'/('Fleet_'+su+'.png' if key=='Body' else 'SkyClear.png'))
            im.image=bpy.data.images.load(str(path),check_existing=True)
            if su in ['BC','Clear']:
                im.location=(-700,450)
                nt.links.new(im.outputs['Color'],p.inputs['Base Color'])
            if su in ['ORM','N']:
                im.image.colorspace_settings.name='Non-Color'
            if su=='ORM':
                im.location=(-700,90)
                sep=nt.nodes.new('ShaderNodeSeparateColor')
                sep.location=(-330,50)
                nt.links.new(im.outputs[0],sep.inputs[0])
                nt.links.new(sep.outputs[1],p.inputs['Roughness'])
                nt.links.new(sep.outputs[2],p.inputs['Metallic'])
            if su=='N':
                im.location=(-700,-260)
                norm=nt.nodes.new('ShaderNodeNormalMap')
                norm.location=(-350,-270)
                nt.links.new(im.outputs[0],norm.inputs[1])
                nt.links.new(norm.outputs[0],p.inputs['Normal'])
def save(filename):
    folder=Path(os.environ.get('OT_SCENE_DIR',ROOT))
    path=folder/(filename+'.blend')
    for im in bpy.data.images:
        if im.source=='FILE' and im.filepath:
            im.filepath='//'+os.path.relpath(ROOT/'Textures'/Path(im.filepath).name,folder)
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True,relative_remap=False)

def rounded(w,h,r,steps=4):
    a=w*.5;b=h*.5;r=min(r,a*.999,b*.999)
    if r<=.00001:return [(-a,-b),(a,-b),(a,b),(-a,b)]
    return [(cx+r*cos((k+j/steps)*pi*.5),cy+r*sin((k+j/steps)*pi*.5))
            for k,(cx,cy) in enumerate(((a-r,b-r),(r-a,b-r),(r-a,r-b),(a-r,r-b))) for j in range(steps+1)]
def quadview(a,b,c,d):return [(a,b),(c,b),(c,d),(a,d)]

class Mesh:
    def __init__(self,name,lod=0):
        self.name=name;self.lod=lod;self.data=[];self.part='structure'
    def face(self,pts,m,tex=None,ao=1.,smooth=False):
        if len(pts)<3:return
        if tex is None:
            # Dominant-axis projection for stable orientation on each face.
            n=(Vector(pts[1])-Vector(pts[0])).cross(Vector(pts[-1])-Vector(pts[0]))
            if n.length_squared<1e-16:return
            dim=max(range(3),key=lambda i:abs(n[i]))
            a,b=((1,2),(0,2),(0,1))[dim]
            u=[p[a] for p in pts]; v=[p[b] for p in pts]
            x,y=min(u),min(v)
            wx=max(1e-5,max(u)-x);wy=max(1e-5,max(v)-y)
            tex=[((k-x)/wx,(j-y)/wy) for k,j in zip(u,v)]
        if not isinstance(ao,(list,tuple)):ao=[ao]*len(pts)
        self.data.append((self.part,pts,m,tex,ao,smooth))
    def shell(self,rings,m,caps=True,smooth=False,ao=1.):
        # Rings follow the right-hand rule about their common axis.
        if caps:
            self.face(rings[0][::-1],m,ao=ao)
            self.face(rings[-1],m,ao=ao)
        for a,b in zip(rings,rings[1:]):
            for j in range(len(a)):
                k=(j+1)%len(a)
                self.face([a[j],a[k],b[k],b[j]],m,ao=ao,smooth=smooth)
    def box(self,x,y,z,l,w,h,m,ao=1.):
        if min(l,w,h)<1e-5:return
        self.shell([[(x+i*l*.5,y+j*w*.5,z+k*h*.5) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]] for k in (-1,1)],m,ao=ao)
    def panel(self,axis,c,w,h,r,t,m,bevel=0.,skew=0.,steps=None,ao=1.):
        """Rounded extrusion with UV-mapped face, optional chamfer and rake."""
        if min(w,h,t)<1e-5:return
        x,y,z=c
        def point(u,v,d):
            if axis=='x':return (x+d+skew*v,y+u,z+v)
            if axis=='y':return (x+u,y-d+skew*v,z+v)
            return (x+u,y+v,z+d)
        n=steps or (4 if self.lod==0 else 2 if self.lod==1 else 1)
        b=min(bevel,t*.45,w*.25,h*.25,r*.9) if self.lod==0 else 0.
        sec=[(-t/2,b),(t/2,b)] if b<.0001 else [(-t/2,b),(-t/2+b,0.),(t/2-b,0.),(t/2,b)]
        rings=[[point(u,v,d) for u,v in rounded(w-2*edge,h-2*edge,r-edge,n)] for d,edge in sec]
        self.shell(rings,m,caps=True,ao=ao)
    def rod(self,a,b,r,m,n=None,ao=1.,caps=True):
        v=Vector(b)-Vector(a)
        if v.length<1e-5:return
        v.normalize()
        u=v.orthogonal().normalized();w=v.cross(u)
        n=n or [10,6,4][self.lod]
        circle=[r*(cos(2*pi*j/n)*u+sin(2*pi*j/n)*w) for j in range(n)]
        self.shell([[tuple(Vector(c)+d) for d in circle] for c in [a,b]],m,caps,True,ao)
    def tube(self,p,r,m,n=None):
        for a,b in zip(p,p[1:]):self.rod(a,b,r,m,n)
    def prism(self,axis,a,b,profile,m,ao=1.):
        def p(d,u,v):
            if axis=='x':return(d,u,v)
            if axis=='y':return(u,-d,v)
            return(u,v,d)
        a,b=sorted((-a,-b) if axis=='y' else (a,b))
        area=sum(x*v-u*y for (x,y),(u,v) in zip(profile,profile[1:]+profile[:1]))
        if area<0:profile=profile[::-1]
        self.shell([[p(d,u,v) for u,v in profile] for d in (a,b)],m,ao=ao)
    def build(self,export=True):
        vertices=[];faces=[];tex=[];shade=[];glasses=[];smooth=[];groups={};unique={}
        sky=self.name=='Sky'
        for part,pts,m,uvs,ao,sm in self.data:
            f=[]
            for q in pts:
                p=(round(q[0]*100,4),round(-q[1]*100,4),round(q[2]*100,4))
                k=(p,part)
                if k not in unique:
                    unique[k]=len(vertices)
                    groups.setdefault(part,[]).append(len(vertices))
                    vertices.append(p)
                f.append(unique[k])
            if len(set(f))!=len(f):continue
            # Blender uses a reflected Y, so also reverse winding.
            faces.append(f[::-1])
            tex.extend(uvs[::-1] if sky or self.name=='LandTamaWater' or m in ('Leaf','Display') else [uv(m if m!='Glass' else 'glass',*q) for q in uvs[::-1]])
            shade.extend(ao[::-1]);glasses.append(m=='Glass');smooth.append(sm)
        label=self.name+'_L'+str(self.lod)
        if self.name in ('Cab113','CabE217','CabE235'):
            from ambient import visibility
            shade=visibility(vertices,faces,shade,reach=18.)
        mesh=bpy.data.meshes.new(label)
        mesh.from_pydata(vertices,[],faces)
        mesh.update()
        if mesh.validate(verbose=True):raise RuntimeError('invalid geometry '+label)
        obj=bpy.data.objects.new(label,mesh)
        if self.name.endswith(('_Signs','_Side')):
            assert all(row[2]=='Display' for row in self.data)
            if 'Display' not in bpy.data.materials:
                display=bpy.data.materials.new('Display')
                display.use_nodes=True
                nt=display.node_tree
                bsdf=nt.nodes.get('Principled BSDF')
                texnode=nt.nodes.new('ShaderNodeTexImage')
                texnode.image=bpy.data.images.load(str(ROOT/'Textures'/'CarSigns.png'),check_existing=True)
                nt.links.new(texnode.outputs['Color'],bsdf.inputs['Emission Color'])
                bsdf.inputs['Emission Strength'].default_value=1.55
                bsdf.inputs['Base Color'].default_value=(.001,.002,.005,1)
                bsdf.inputs['Roughness'].default_value=.33
                bsdf.inputs['Specular IOR Level'].default_value=.13
            mesh.materials.append(bpy.data.materials['Display'])
        elif self.name.startswith('LandLeaf'):
            if 'Leaf' not in bpy.data.materials:
                foliage=bpy.data.materials.new('Leaf')
                foliage.use_nodes=True
                nt=foliage.node_tree;bsdf=nt.nodes.get('Principled BSDF')
                texnode=nt.nodes.new('ShaderNodeTexImage')
                texnode.image=bpy.data.images.load(str(ROOT/'Textures'/'RailwayFlora.png'),check_existing=True)
                nt.links.new(texnode.outputs['Color'],bsdf.inputs['Base Color'])
                nt.links.new(texnode.outputs['Alpha'],bsdf.inputs['Alpha'])
                bsdf.inputs['Roughness'].default_value=.91
                texnode.location=(-451,324)
            mesh.materials.append(bpy.data.materials['Leaf'])
        else:
            mesh.materials.append(bpy.data.materials['Sky' if sky else 'Body'])
        if any(glasses):mesh.materials.append(bpy.data.materials['Glass'])
        layer=mesh.uv_layers.new(name='UV0')
        for i,v in enumerate(tex):layer.data[i].uv=v
        vc=mesh.color_attributes.new(name='AO',type='BYTE_COLOR',domain='CORNER')
        for i,v in enumerate(shade):
            # Rooted stems use alpha=0, flexible blade tips approach 1.
            # Retain the opaque hard-surface AO convention for other meshes.
            vc.data[i].color=v if isinstance(v,tuple) else (v,v,v,1)
        for poly,glass,sm in zip(mesh.polygons,glasses,smooth):
            poly.material_index=int(glass);poly.use_smooth=sm
        for group,ids in groups.items():obj.vertex_groups.new(name=group).add(ids,1.,'REPLACE')
        coll=bpy.data.collections.get(self.name)
        if not coll:
            coll=bpy.data.collections.new(self.name)
            bpy.context.scene.collection.children.link(coll)
        coll.objects.link(obj)
        bpy.context.view_layer.objects.active=obj
        bpy.ops.object.select_all(action='DESELECT');obj.select_set(True)
        mesh.calc_loop_triangles()
        print('OTModel',label,'triangles',len(mesh.loop_triangles),'parts',len(groups),flush=True)
        if export and requested(self.name):
            bpy.ops.export_scene.fbx(filepath=str(OUT/(label+'.fbx')),use_selection=True,axis_forward='-Y',
                axis_up='Z',global_scale=1.,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                mesh_smooth_type='FACE',use_triangles=True,colors_type='SRGB',object_types={'MESH'},
                bake_anim=False,use_custom_props=False,path_mode='STRIP',use_metadata=False)
            if self.name.startswith(('R113_','RE217_','RE235_','Opp')):
                from relative_media import localize
                media='CarSigns.png' if self.name.endswith(('_Signs','_Side')) else 'Fleet_*.png'
                localize(OUT/(label+'.fbx'),media,match_geometry=True)
        obj.select_set(False)
        obj.hide_viewport=bool(self.lod);obj.hide_render=bool(self.lod)
        return obj
