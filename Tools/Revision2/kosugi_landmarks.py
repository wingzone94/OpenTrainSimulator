"""Reduce PLATEAU 2022 Kawasaki LOD1 buildings to a local skyline survey.

Read licensed 3D Tiles in a private workspace. No web requests in the game,
no texture imagery or runtime geodata library. Use Blender's local Draco
decoder for the glTF buffers; never distribute the decoder as part of OT.
"""
import argparse
from array import array
import csv
import ctypes as ct
import hashlib
import json
from math import atan2,cos,degrees,hypot,pi,radians,sin,sqrt
from pathlib import Path
import struct
import sys
import time

SOURCE='https://assets.cms.plateau.reearth.io/assets/60/ec803d-7bbd-4574-b6f2-809ffc580419/14130_kawasaki-shi_city_2022_citygml_4_op_bldg_3dtiles_14133_nakahara-ku_lod1/'
DEFAULT=Path('/Applications/Blender.app/Contents/Resources/4.5/scripts/addons_core/io_scene_gltf2/libextern_draco.dylib')
A=6378137.
E=6.6943799901413165e-3

def geocentric(lon,lat,height=0):
    lon,lat=map(radians,(lon,lat))
    n=A/sqrt(1-E*sin(lat)**2)
    return ((n+height)*cos(lat)*cos(lon),(n+height)*cos(lat)*sin(lon),(n*(1-E)+height)*sin(lat))

def local_frame(lon,lat):
    origin=geocentric(lon,lat)
    c,s=cos(radians(lon)),sin(radians(lon))
    ca,sa=cos(radians(lat)),sin(radians(lat))
    def project(x,y,z):
        a,b,d=x-origin[0],y-origin[1],z-origin[2]
        east=b*c-a*s
        north=d*ca-(a*c+b*s)*sa
        up=d*sa+(a*c+b*s)*ca
        return east,north,up
    return project

def decoder(filename):
    lib=ct.CDLL(str(filename))
    ptr,u32,sz=ct.c_void_p,ct.c_uint32,ct.c_size_t
    for name,ret,args in [('Create',ptr,[]),('Release',None,[ptr]),
            ('Decode',ct.c_bool,[ptr,ptr,sz]),('GetVertexCount',u32,[ptr]),
            ('ReadAttribute',ct.c_bool,[ptr,u32,sz,ct.c_char_p]),
            ('GetAttributeByteLength',sz,[ptr,u32]),('CopyAttribute',None,[ptr,u32,ptr])]:
        fn=getattr(lib,'decoder'+name)
        fn.restype=ret
        fn.argtypes=args
    return lib

def unpack(lib,g,data):
    assert len(g['meshes'])==1 and len(g['meshes'][0]['primitives'])==1
    assert g['nodes']==[{'mesh':0}]
    p=g['meshes'][0]['primitives'][0]
    draco=p['extensions']['KHR_draco_mesh_compression']
    v=g['bufferViews'][draco['bufferView']]
    start,size=v.get('byteOffset',0),v['byteLength']
    assert 0<=start<start+size<=len(data)
    d=lib.decoderCreate()
    if not d:raise RuntimeError('Draco initialization')
    try:
        block=data[start:start+size]
        if not lib.decoderDecode(d,block,size):raise ValueError('Draco stream')
        n=lib.decoderGetVertexCount(d)
        def get(name):
            idx=draco['attributes'][name]
            info=g['accessors'][p['attributes'][name]]
            c=info['componentType']
            if not lib.decoderReadAttribute(d,idx,c,info['type'].encode()):raise ValueError(name)
            typ={5126:'f',5123:'H',5125:'I'}[c]
            out=array(typ,[0])*(n*(3 if name=='POSITION' else 1))
            length=lib.decoderGetAttributeByteLength(d,idx)
            if not length==len(out)*out.itemsize or n!=info['count']:raise ValueError('buffer length')
            lib.decoderCopyAttribute(d,idx,out.buffer_info()[0])
            return out
        return get('POSITION'),get('_BATCHID')
    finally:
        lib.decoderRelease(d)

def read(file,lib,project,cut):
    with file.open('rb') as f:
        magic,version,size,a,b,c,d=struct.unpack('<4s6I',f.read(28))
        assert magic==b'b3dm' and version==1 and file.stat().st_size==size
        feature=json.loads(f.read(a))
        f.seek(b,1)
        meta=json.loads(f.read(c))
        f.seek(d,1)
        magic,version,_,n,kind=struct.unpack('<4s4I',f.read(20))
        assert magic==b'glTF' and version==2 and kind==0x4e4f534a
        gltf=json.loads(f.read(n))
        n,kind=struct.unpack('<II',f.read(8))
        assert kind==0x004e4942
        data=f.read(n)
        assert len(data)==n
    heights=meta['bldg:measuredHeight']
    assert len(heights)==feature['BATCH_LENGTH']==len(meta['gml_id'])
    wanted={i:[] for i,h in enumerate(heights) if h is not None and h>=cut}
    print(file.name,len(heights),'records,',len(wanted),'selected',flush=True)
    if not wanted:return []
    x,y,z=gltf['extensions']['CESIUM_RTC']['center']
    xyz,ids=unpack(lib,gltf,data)
    assert min(ids)>=0 and max(ids)<len(heights)
    for j,idx in enumerate(ids):
        if idx not in wanted:continue
        a,b,c=xyz[j*3:j*3+3]
        wanted[idx].append(project(x+a,y-c,z+b))
    out=[]
    for i,points in wanted.items():
        if not points:raise ValueError('missing feature '+str(i))
        lo=tuple(map(min,zip(*points)))
        hi=tuple(map(max,zip(*points)))
        dx,dy,h=[b-a for a,b in zip(lo,hi)]
        east,north=[(a+b)/2 for a,b in zip(lo[:2],hi[:2])]
        out.append(dict(tile=file.name,gml=meta['gml_id'][i],name=meta['gml:name'][i] or '',
                    use=meta['bldg:usage'][i] or '',storeys=meta['bldg:storeysAboveGround'][i],
                    height=heights[i],east=east,north=north,span_east=dx,span_north=dy,
                    mesh_height=h,ground=lo[2],points=points))
    return out

def nearest(line,e,n):
    best=None
    for (m,x,y),(p,a,b) in zip(line,line[1:]):
        dx,dy=a-x,b-y
        length=hypot(dx,dy)
        if length<.01:continue
        t=max(0,min(1,((e-x)*dx+(n-y)*dy)/(length*length)))
        dist=hypot(e-x-t*dx,n-y-t*dy)
        # Route direction: right is east when heading north.
        right=((e-x)*dy-(n-y)*dx)/length
        candidate=dist,m+(p-m)*t,right,atan2(dx,dy)
        if best is None or dist<best[0]:best=candidate
    if not best:raise ValueError('route projection')
    return best

def survey(w,lib,minimum):
    path=json.loads((w/'chain.json').read_text())
    pos=next(s for s in path['stations'] if s[1]=='武蔵小杉')
    m0,_,_,lon,lat=pos
    assert m0==30460
    project=local_frame(lon,lat)
    line=[(pos,*project(*geocentric(x,y))[:2]) for pos,x,y in path['curve'] if 29000<=pos<=32200]
    out=[]
    for suffix in [7,8,35,36]:
        tile=w/'city'/('data%d.b3dm'%suffix)
        for r in read(tile,lib,project,minimum):
            d,m,lateral,theta=nearest(line,r['east'],r['north'])
            vertices=r.pop('points')
            f=[x*sin(theta)+y*cos(theta) for x,y,z in vertices]
            p=[x*cos(theta)-y*sin(theta) for x,y,z in vertices]
            r.update(chain=m,kosugi=m-m0,offset=lateral,range=d,orientation=degrees(theta),
                     along=max(f)-min(f),across=max(p)-min(p))
            out.append(r)
        time.sleep(.25)
    return out

def dump(file,rows):
    with file.open('w',newline='',encoding='utf-8-sig') as f:
        writer=csv.DictWriter(f,list(rows[0]))
        writer.writeheader()
        writer.writerows({k:round(x,3) if isinstance(x,float) else x for k,x in r.items()} for r in rows)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('source',type=Path)
    p.add_argument('out',type=Path)
    p.add_argument('--decoder',type=Path,default=DEFAULT)
    p.add_argument('--height',type=float,default=35)
    opts=p.parse_args()
    table=survey(opts.source,decoder(opts.decoder),opts.height)
    table.sort(key=lambda r:-r['height'])
    opts.out.mkdir(exist_ok=True,parents=True)
    dump(opts.out/'survey.csv',table)
    print('max difference in height',max(abs(r['mesh_height']-r['height']) for r in table))
