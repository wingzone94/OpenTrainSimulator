"""Read all nine vehicle exports with Blender's installed FBX reader.

This runs the isolated parser, without launching the editor, GPU or bpy.
Decode the GLBs separately and compare every triangle with the FBX mesh.
"""
import argparse
import csv
import hashlib
import importlib
import json
import math
from pathlib import Path
import struct
import sys
import time
import types
from collections import Counter

def use_blender(path):
    if not (path/'parse_fbx.py').is_file():raise ValueError('Specify --reader with the directory containing parse_fbx.py')
    module=types.ModuleType('fbx_reader')
    module.__path__=[str(path)]
    sys.modules['fbx_reader']=module
    return importlib.import_module('fbx_reader.parse_fbx').parse

def child(element,name):
    matches=[e for e in element.elems if e.id==name.encode()]
    assert len(matches)==1
    return matches[0]

def read_glb(path):
    data=path.read_bytes()
    magic,v,sz,n,title=struct.unpack_from('<4sIII4s',data)
    assert (magic,v,sz,title)==(b'glTF',2,len(data),b'JSON')
    spec=json.loads(data[20:20+n])
    assert spec['asset']['version']=='2.0' and len(spec['meshes'])==1
    count,tag=struct.unpack_from('<I4s',data,20+n)
    assert tag==b'BIN\x00' and count==len(data)-28-n==spec['buffers'][0]['byteLength']
    assert 'uri' not in spec['buffers'][0]
    def array(ix):
        a=spec['accessors'][ix]
        view=spec['bufferViews'][a['bufferView']]
        fmt={(5126,'VEC3'):'<3f',(5121,'VEC4'):'<4B',(5125,'SCALAR'):'<I'}[a['componentType'],a['type']]
        s=struct.Struct(fmt)
        stride=view.get('byteStride',s.size)
        start=view['byteOffset']+a.get('byteOffset',0)
        assert start%4==0 and (a['count']-1)*stride+s.size+a.get('byteOffset',0)<=view['byteLength']
        return [s.unpack_from(data,28+n+start+j*stride) for j in range(a['count'])]
    tris=Counter()
    for prim in spec['meshes'][0]['primitives']:
        attr=prim['attributes']
        pts=array(attr['POSITION'])
        normals=array(attr['NORMAL'])
        assert len(pts)==len(normals)==len(array(attr['COLOR_0']))
        assert all(.9999<math.hypot(*p)<1.0001 for p in normals)
        # Basis conversion from glTF Y-up to FBX Z-up, both in metres.
        # This is a rotation with positive determinant. Reversing Y or the
        # order of the three indices here would hide mirrored cab details.
        coords=[(x,-z,y) for x,y,z in pts]
        ids=[i for i, in array(prim['indices'])]
        assert prim['mode']==4 and len(ids)%3==0 and min(ids)>=0 and max(ids)<len(pts)
        for j in range(0,len(ids),3):
            tris[tuple(coords[k] for k in ids[j:j+3])]+=1
    return tris

def check(path,parse,glb,expected_cm=295.):
    raw,version=parse(str(path))
    assert version==7400
    geom=child(child(raw,'Objects'),'Geometry')
    v=child(geom,'Vertices').props[0]
    i=child(geom,'PolygonVertexIndex').props[0]
    assert len(v)%3==0 and len(i)%3==0
    ids=[~x if x<0 else x for x in i]
    assert min(ids)>=0 and max(ids)<len(v)//3
    assert all((val<0)==(j%3==2) for j,val in enumerate(i))
    assert all(len(set(ids[j:j+3]))==3 for j in range(0,len(ids),3))
    assert len(child(child(geom,'LayerElementSmoothing'),'Smoothing').props[0])==len(i)//3
    edges=child(geom,'Edges').props[0]
    assert min(edges)>=0 and max(edges)<len(i)
    for ch,tag,indices,n in [('Normal','Normals','NormalsIndex',3),('Color','Colors','ColorIndex',4),('UV','UV','UVIndex',2)]:
        layer=child(geom,'LayerElement'+ch)
        d=child(layer,tag).props[0]
        f=child(layer,indices).props[0]
        assert len(d)%n==0 and len(f)==len(i) and min(f)>=0 and max(f)<len(d)//n
        if ch=='Normal':
            assert all(.9999<math.hypot(*d[j:j+3])<1.0001 for j in range(0,len(d),3))
        else:assert min(d)>=0. and max(d)<=1.
        if ch=='Color':assert len(d)>40
    assert min(v[::3])==-1000. and max(v[::3])==1000.
    width=max(v[1::3])-min(v[1::3])
    assert abs(width-expected_cm)<.00001,(path,width,expected_cm)
    assert abs(max(v[2::3])-401.15)<.00001
    if glb is not None:
        expected=read_glb(glb)
        # Convert the FBX doubles to GLB's actual float32 format. Decimal
        # rounding on both sides would fail at exact half-micron boundaries.
        f32=struct.Struct('<3f')
        q=[f32.unpack(f32.pack(*(x/100. for x in v[j:j+3]))) for j in range(0,len(v),3)]
        observed=Counter(tuple(q[k] for k in ids[j:j+3]) for j in range(0,len(i),3))
        assert observed==expected,(path,len(expected-observed),len(observed-expected))
    return [path.name,len(v)//3,len(i)//3,round(width*10,2),round(max(v[2::3])*10,2),
            'PASS','PASS' if glb else 'N/A','NOT TESTED',hashlib.sha256(path.read_bytes()).hexdigest()]

if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('files',type=Path)
    ap.add_argument('report',type=Path)
    ap.add_argument('--glb',type=Path)
    ap.add_argument('--reader',type=Path,default=Path('/Applications/Blender.app/Contents/Resources/4.5/scripts/addons_core/io_scene_fbx'))
    ap.add_argument('--delay',type=float,default=0.)
    args=ap.parse_args()
    parser=use_blender(args.reader)
    rows=[]
    for role in ('Front','Rear','Coach'):
        prev=2**32
        for level in (0,1,2):
            stem=f'OppE2337000_{role}_L{level}'
            row=check(args.files/(stem+'.fbx'),parser,(args.glb/(stem+'.glb')) if args.glb and not level else None)
            assert row[2]<prev
            prev=row[2]
            print(*row[:7],flush=True)
            rows.append(row)
            if args.delay:time.sleep(args.delay)
    with args.report.open('w',encoding='utf-8-sig',newline='') as f:
        csv.writer(f).writerows([['file','vertices','triangles','width_mm','height_mm','Blender_FBX_parser','GLB_faces','UE4_import','sha256']]+rows)
