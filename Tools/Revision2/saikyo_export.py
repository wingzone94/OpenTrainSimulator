"""Export the game mesh into its own existing UE4 FBX 7.4 containers.

Only the nine project-owned, single-material E233-7000 files are accepted.
Preserve scale, scene axes, object names, texture bindings and import paths.
Replace *all* geometry, loop indices, RGB vertex colours, UVs and normals.
The regular Blender path uses the very same Body input. This small exporter
can also produce self-contained glTF inspection copies without a GPU.
"""
import argparse,math,json,time
from collections import defaultdict
import sys,struct,zlib
from pathlib import Path
from dataclasses import dataclass
from array import array
U32=struct.Struct('<I')
Header=struct.Struct('<IIIB')
NIL=bytes(13)
@dataclass
class Node:
    name: str
    props: bytes
    count: int
    kids: list
    ending: bool
    def __getitem__(self,n):
        return next(e for e in self.kids if e.name==n)
    def write(self,out):
        start=len(out)
        name=self.name.encode()
        out.extend(NIL+name+self.props)
        for kid in self.kids:kid.write(out)
        if self.ending:out.extend(NIL)
        Header.pack_into(out,start,len(out),self.count,len(self.props),len(name))
    def floats(self):
        prop=self.props
        tag=chr(prop[0])
        count,enc,sz=struct.unpack_from('<III',prop,1)
        raw=prop[13:13+sz]
        if enc==1:raw=zlib.decompress(raw)
        a=array(tag,raw)
        if sys.byteorder!='little':a.byteswap()
        assert len(a)==count
        return a
    def replace(self,data):
        tag=chr(self.props[0])
        a=array(tag,data)
        if sys.byteorder!='little':a.byteswap()
        raw=zlib.compress(a.tobytes(),1)
        self.props=bytes([ord(tag)])+struct.pack('<III',len(a),1,len(raw))+raw
        self.count=1
def load(path):
    b=Path(path).read_bytes()
    assert b.startswith(b'Kaydara FBX Binary  \0\x1a\0') and U32.unpack_from(b,23)==(7400,)
    def read(off,limit):
        kids=[]
        while off<limit:
            end,n,size,width=Header.unpack_from(b,off)
            off+=13
            if end==0:return kids,off,True
            name=b[off:off+width].decode()
            off+=width
            p=b[off:off+size]
            off+=size
            children,off,termination=read(off,end)
            assert off==end
            kids.append(Node(name,p,n,children,termination))
        return kids,off,False
    children,tail,final=read(27,len(b))
    assert final
    return Node('',b[:27],0,children,True),b[tail:]

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools'/'RailArt'))
from saikyo import Body,TINT,cross,unit
from palette import PALETTE,uv

def minus(a,b):return tuple(x-y for x,y in zip(a,b))
def color(key,ao):
    base,tint=TINT.get(key,(key,(1.,1.,1.)))
    return base,tuple(max(0.,min(1.,c*ao)) for c in tint)
def srgb(c):
    return 12.92*c if c<=.0031308 else 1.055*c**(1./2.4)-.055
def linear(c):
    return c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4
def geom(body,delay):
    # Build a vertex cache per part, like mesh.Mesh.build. Preserve face
    # colours and UV seams per corner, even across shared vertices.
    count=0
    vertices=[]
    shared={}
    normals=defaultdict(lambda:[0.,0.,0.])
    faces=[]
    for j,(section,pts,key,ao,smooth) in enumerate(body.faces):
        if j%500==0 and delay:time.sleep(delay)
        p=[tuple(round(v,6) for v in q) for q in pts]
        d1=minus(p[1],p[0]);d2=minus(p[-1],p[0])
        n=cross(d1,d2)
        if sum(x*x for x in n)<1.e-16:continue
        k=max(range(3),key=lambda i:abs(n[i]))
        a,b=((1,2),(0,2),(0,1))[k]
        lower=[min(q[t] for q in p) for t in (a,b)]
        span=[max(1.e-5,max(q[t] for q in p)-lower[i]) for i,t in enumerate((a,b))]
        mat,rgb=color(key,ao)
        idx=[]
        tex=[]
        face_normal=unit(n)
        for q in p:
            if (section,q) not in shared:
                shared[section,q]=len(vertices)
                vertices.append(q)
            v=shared[section,q]
            idx.append(v)
            tex.append(uv(mat,(q[a]-lower[0])/span[0],(q[b]-lower[1])/span[1]))
            if smooth:
                for t in range(3):normals[v][t]+=face_normal[t]
        assert len(set(idx))==len(idx),section
        # All rounded apertures and end caps have a convex outline.
        for i in range(1,len(idx)-1):
            tri=(0,i,i+1)
            normal=cross(minus(p[i],p[0]),minus(p[i+1],p[0]))
            if sum(x*x for x in normal)<1.e-18:
                count+=1
                continue
            faces.append((tuple(idx[k] for k in tri),tuple(tex[k] for k in tri),
                          mat,rgb,smooth,unit(normal)))
    smooth_normals={k:unit(v) for k,v in normals.items() if sum(q*q for q in v)>1e-12}
    triangles=[]
    for ids,tex,mat,rgb,sm,normal in faces:
        ns=tuple(smooth_normals.get(i,normal) if sm else normal for i in ids)
        triangles.append((ids,tex,mat,rgb,sm,ns))
    return vertices,triangles,count

def fbx(src,output,geometry,delay):
    scene,footer=load(src)
    obj=scene['Objects']
    assert len([n for n in obj.kids if n.name=='Geometry'])==1
    g=obj['Geometry']
    assert src.stem.encode() in g.props
    if src.stem!=output.stem:
        # Blender 7400 writes a 64-bit local ID and a length-prefixed
        # name, followed by the FBX class suffix and attribute type.
        for kind in ('Geometry','Model'):
            node=obj[kind]
            p=node.props
            assert p[:1]==b'L' and p[9:10]==b'S'
            end=14+U32.unpack_from(p,10)[0]
            assert p[14:end].startswith(src.stem.encode())
            name=output.stem.encode()+b'\x00\x01'+kind.encode()
            node.props=p[:10]+U32.pack(len(name))+name+p[end:]
    assert tuple(g['LayerElementMaterial']['Materials'].floats())==(0,)
    vs,faces,_=geometry
    def mirror(p):return (p[0],-p[1],p[2])
    g['Vertices'].replace(v*100. for p in vs for v in mirror(p))
    indices=[];edges={};smooth=[]
    normal_ids={};uv_ids={};rgb_ids={}
    ni=[];ui=[];ci=[]
    for i,(ids,tex,mat,rgb,sm,ns) in enumerate(faces):
        if delay and i%1800==0:time.sleep(delay)
        a,b,c=ids[::-1]
        for x,y in ((a,b),(b,c),(c,a)):
            edges.setdefault((min(x,y),max(x,y)),len(indices))
            indices.append(x)
        indices[-1]=~c
        smooth.append(int(sm))
        col=tuple(round(srgb(x)*255.)/255. for x in rgb)+(1.,)
        colid=rgb_ids.setdefault(col,len(rgb_ids))
        for j in (2,1,0):
            ni.append(normal_ids.setdefault(mirror(ns[j]),len(normal_ids)))
            ci.append(colid)
            ui.append(uv_ids.setdefault(tex[j],len(uv_ids)))
    g['PolygonVertexIndex'].replace(indices)
    g['Edges'].replace(edges.values())
    g['LayerElementSmoothing']['Smoothing'].replace(smooth)
    for channel,values,idx,table,refs in (
            ('Normal','Normals','NormalsIndex',normal_ids,ni),
            ('Color','Colors','ColorIndex',rgb_ids,ci),
            ('UV','UV','UVIndex',uv_ids,ui)):
        layer=g['LayerElement'+channel]
        assert b'ByPolygonVertex' in layer['MappingInformationType'].props
        assert b'IndexToDirect' in layer['ReferenceInformationType'].props
        layer[values].replace(v for row in table for v in row)
        layer[idx].replace(refs)
    out=bytearray(scene.props)
    for n in scene.kids:n.write(out)
    assert footer[-140:-136]==U32.pack(7400)
    out.extend(NIL+footer[:20])
    out.extend(bytes(16-len(out)%16))
    out.extend(footer[-140:])
    output.write_bytes(out)
    reread=load(output)[0]['Objects']['Geometry']
    assert list(reread['PolygonVertexIndex'].floats())==indices
    assert len(reread['Vertices'].floats())==3*len(vs)
    return len(out)

def glb(name,output,geometry,delay):
    # Each swatch retains its own roughness/metallicity. Vertex colour is
    # used only for tint and ambient occlusion. No external image resources.
    vs,faces,_=geometry
    def y_up(p):return p[0],p[2],-p[1]
    parts=defaultdict(list)
    for f in faces:parts[f[2]].append(f)
    data=bytearray()
    views=[];accessors=[];materials=[];prims=[]
    for i,(mat,group) in enumerate(parts.items()):
        if delay and i%3==0:time.sleep(delay)
        hexcolor,rough,metal,emit=PALETTE[mat]
        base=[linear(int(hexcolor[j:j+2],16)/255.) for j in (0,2,4)]
        materials.append(dict(name=mat,doubleSided=True,
            pbrMetallicRoughness=dict(baseColorFactor=base+[1.],metallicFactor=metal,roughnessFactor=rough),
            emissiveFactor=[v*emit for v in base]))
        cache={};points=[];indices=[]
        offset=len(data)
        for ids,tex,m,rgb,sm,ns in group:
            for j,v in enumerate(ids):
                k=(v,ns[j],rgb)
                if k not in cache:
                    cache[k]=len(cache)
                    pos=y_up(vs[v])
                    points.append(pos)
                    data.extend(struct.pack('<6f4B',*pos,*y_up(ns[j]),*(round(c*255) for c in rgb),255))
                indices.append(cache[k])
        vi=len(views);ai=len(accessors)
        views.append(dict(buffer=0,byteOffset=offset,byteLength=len(data)-offset,byteStride=28,target=34962))
        # Use float32 extrema from the byte stream for strict readers.
        lims=list(zip(*[struct.unpack('<3f',struct.pack('<3f',*p)) for p in points]))
        accessors.append(dict(bufferView=vi,componentType=5126,type='VEC3',count=len(cache),
                              min=list(map(min,lims)),max=list(map(max,lims))))
        accessors.append(dict(bufferView=vi,byteOffset=12,componentType=5126,type='VEC3',count=len(cache)))
        accessors.append(dict(bufferView=vi,byteOffset=24,componentType=5121,type='VEC4',count=len(cache),normalized=True))
        views.append(dict(buffer=0,byteOffset=len(data),byteLength=4*len(indices),target=34963))
        data.extend(struct.pack('<%dI'%len(indices),*indices))
        accessors.append(dict(bufferView=vi+1,componentType=5125,type='SCALAR',count=len(indices)))
        prims.append(dict(attributes=dict(POSITION=ai,NORMAL=ai+1,COLOR_0=ai+2),indices=ai+3,material=i,mode=4))
    spec=dict(asset=dict(version='2.0',generator='OpenTrain Simulator inspection export'),
              scene=0,scenes=[dict(nodes=[0])],nodes=[dict(name=name,mesh=0)],
              meshes=[dict(name=name,primitives=prims)],materials=materials,buffers=[dict(byteLength=len(data))],
              bufferViews=views,accessors=accessors)
    b=json.dumps(spec,separators=(',',':'),allow_nan=False).encode()
    b+=b' '*((-len(b))%4)
    output.write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(b)+len(data),len(b),b'JSON')+b+
                       struct.pack('<I4s',len(data),b'BIN\x00')+data)

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('destination',type=Path)
    ap.add_argument('--source',type=Path,default=ROOT/'Art/Export')
    ap.add_argument('--delay',type=float,default=0.)
    ap.add_argument('--glb',type=Path)
    ap.add_argument('--role',choices=['Front','Coach','Rear'])
    args=ap.parse_args()
    if args.source.resolve()==args.destination.resolve():ap.error('Use a separate output directory for inspection')
    args.destination.mkdir(parents=True,exist_ok=True)
    if args.glb:args.glb.mkdir(parents=True,exist_ok=True)
    for role in ([args.role] if args.role else ['Front','Coach','Rear']):
        for lod in (0,1,2):
            name=f'OppE2337000_{role}_L{lod}'
            geometry=geom(Body(role,lod),args.delay)
            source=args.source/(name+'.fbx')
            size=fbx(source,args.destination/source.name,geometry,args.delay)
            if args.glb and not lod:glb(name,args.glb/(name+'.glb'),geometry,args.delay)
            print(name,len(geometry[0]),len(geometry[1]),geometry[2],size,flush=True)
if __name__=='__main__':main()
