"""Read only the project's known triangulated L0 FBX and OTD3 layouts for shape comparisons."""
from pathlib import Path
import struct
import subprocess
import zlib
import numpy as np

def fbx(data):
    def read(field, dtype):
        marker=bytes([len(field)])+field.encode()+dtype.encode()
        start=data.index(marker)+len(marker)
        count,compression,length=struct.unpack_from('<III',data,start)
        raw=data[start+12:start+12+length]
        if compression==1:raw=zlib.decompress(raw)
        elif compression!=0:raise ValueError('unknown FBX encoding')
        values=np.frombuffer(raw,dtype='<'+dtype)
        assert len(values)==count
        return values
    xyz=read('Vertices','d').reshape(-1,3)
    faces=read('PolygonVertexIndex','i').reshape(-1,3).copy()
    assert np.all(faces[:,:2]>=0) and np.all(faces[:,2]<0)
    faces[:,2]=~faces[:,2]
    verts=xyz[faces]
    normal=np.cross(verts[:,1]-verts[:,0],verts[:,2]-verts[:,0])
    normal/=np.maximum(np.linalg.norm(normal,axis=1,keepdims=True),1e-12)
    stream=np.empty((len(faces),3,9),dtype='<f')
    stream[:,:,:3]=verts
    stream[:,:,3:6]=normal[:,None,:]
    stream[:,:,6:]=[160,176,193]
    return stream.reshape(-1,9)

def odt(data):
    magic,slots=struct.unpack_from('<II',data)
    assert magic==0x3344544F and 0<slots<=128
    start=8
    result=[]
    for _ in range(slots):
        color,_,_,_,count=struct.unpack_from('<IfffI',data,start)
        start+=20
        assert 0<count<=180000
        tri=np.frombuffer(data,dtype='<i2',count=count*18,offset=start).reshape(-1,6)
        start+=count*36
        stream=np.empty((count*3,9),dtype='<f')
        stream[:,:3]=tri[:,:3]*.001
        stream[:,3:6]=tri[:,3:6]/32760.
        stream[:,6:]=[(color>>b)&255 for b in (16,8,0)]
        result.append(stream)
    assert start==len(data)
    return np.concatenate(result)

def comparisons(cache,draw_pair):
    sources={f'Od3000_{n}':Path(f'Data/Od3000/{n}.otm') for n in ['End','Mid','Pan','Rear','Leaf']}
    sources.update({n:Path(f'Art/Export/{n}_L0.fbx') for family in ['N700S','N700A','E2350']
                    for n in (f'Opp{family}_{role}' for role in ['Front','Coach','Rear'])})
    for name,path in sources.items():
        old=cache/'old.bin'
        new=cache/'new.bin'
        load=odt if path.suffix=='.otm' else fbx
        load(subprocess.check_output(['git','show','e645dd5:'+path.as_posix()])).tofile(old)
        load(path.read_bytes()).tofile(new)
        yield draw_pair(name,old,new)
