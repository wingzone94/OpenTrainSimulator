"""Check the shipping street palette and optionally compare the prior aerial layer."""
import struct
import sys
import zlib
from pathlib import Path

def tiles(file):
    data=file.read_bytes()
    magic,n=struct.unpack_from('<4sI',data)
    assert magic==b'OTM2' and 0<n<=8192
    cursor=8+16*n
    for i in range(n):
        x,y,start,streets,air=struct.unpack_from('<HHIII',data,8+16*i)
        assert start==cursor and 0<streets<200000 and 0<=air<200000 # city sections have no aerial layer
        cursor+=streets+air
        yield (x,y),data[start:start+streets],data[start+streets:cursor]
    assert cursor==len(data)

def check(current,previous=None):
    old={key:photo for key,_,photo in tiles(previous)} if previous else {}
    tested=set()
    palette=set()
    for key,streets,photo in tiles(current):
        assert key not in tested
        tested.add(key)
        if previous:assert old.pop(key)==photo,key
        assert not photo or len(zlib.decompress(photo))==131072
        pixels=zlib.decompress(streets)
        assert len(pixels)==131072
        palette.update(struct.unpack('<65536H',pixels))
    assert not old
    def rgb565(s):
        r,g,b=bytes.fromhex(s)
        return (r>>3)<<11 | (g>>2)<<5 | b>>3
    for key in ('f5f2e9','ffffff','ffad56','92cef0','9dce9b'):
        assert rgb565(key) in palette,key
    assert rgb565('394d55') not in palette
    print('PASS',len(tested),'street/aerial pairs,',len(palette),'street colors',
          'aerial layer unchanged' if previous else '')

if __name__=='__main__':
    check(Path(__file__).resolve().parents[2]/'Data/Routes/CabMap.bin',
          Path(sys.argv[1]) if len(sys.argv)>1 else None)
