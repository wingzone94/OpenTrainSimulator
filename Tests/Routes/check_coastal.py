"""Check the staged loose OTD3 mesh set, independently of Unreal's importer."""
from pathlib import Path
import hashlib
import math
import struct
import sys


def check(root):
    expected={}
    for key in ('K103','K201','K205','K209','U205','U209','U231','W201','K5L','K1L'):
        if key not in ('K5L','K1L'):
            for role in ('End','Rear','Mid','Pan','Leaf'):
                expected[key+'_'+role]=True
        ends=('Namba','Kamo') if key=='W201' else ('Soga','Tokyo') if key.startswith('K') else (
            'Nishi','Fuchu','Omiya','Hachioji','Makuhari','Tokyo')
        for place in ends:
            expected[key+'_'+place]=False
        assert len({hashlib.sha256((root/f'{key}_{e}.otm').read_bytes()).digest() for e in ends})==len(ends),key
    assert set(expected)=={p.stem for p in root.glob('*.otm')}
    total=triangles=0
    for name,glass in expected.items():
        data=(root/f'{name}.otm').read_bytes()
        total+=len(data)
        magic,count=struct.unpack_from('<4sI',data)
        assert magic==b'OTD3' and (2 if glass else 1)<=count<=128 and len(data)<10_000_000,name
        at=8
        for i in range(count):
            color,metal,rough,glow,n=struct.unpack_from('<IfffI',data,at)
            assert color<=0xffffff and all(math.isfinite(x) for x in (metal,rough,glow)),name
            assert 0<n<=180000,name
            at+=20
            end=at+36*n
            for x,y,z,u,v,w in struct.iter_unpack('<6h',memoryview(data)[at:end]):
                assert max(abs(x),abs(y),abs(z))<=14000 and 32758**2<u*u+v*v+w*w<32762**2,name
            at=end
            triangles+=n
        assert at==len(data),name
    print('PASS',len(expected),'OTD3 files',triangles,'triangles',total,'bytes')


if __name__=='__main__':
    check(Path(sys.argv[1]) if len(sys.argv)>1 else Path('Data/Coastal'))
