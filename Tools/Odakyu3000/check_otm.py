"""Verify the OTD3 stream consumed by UE against a previously accepted *layout*."""
from hashlib import sha256
import json, math, sys
from pathlib import Path
from obj_to_otm import HEADER, SLOT, TRI, MAGIC, ROLES

def inspect(path):
    data=path.read_bytes()
    magic,slots=HEADER.unpack_from(data)
    assert magic==MAGIC and 0<slots<=128 and len(data)<=10000000
    offset=HEADER.size
    low=[14001]*3
    high=[-14001]*3
    total=0
    for _ in range(slots):
        color,r,m,e,count=SLOT.unpack_from(data,offset)
        assert all(math.isfinite(v) for v in (r,m,e)) and 0<count<=180000
        offset+=SLOT.size
        total+=count
        end=offset+count*TRI.size
        for tri in TRI.iter_unpack(data[offset:end]):
            for i in (0,6,12):
                x,y,z=tri[i+3:i+6]
                assert abs(math.sqrt(x*x+y*y+z*z)/32760.-1)<.0001
                for j in range(3):
                    v=tri[i+j]
                    if v<low[j]:low[j]=v
                    if v>high[j]:high[j]=v
        offset=end
    assert offset==len(data) and max(map(abs,low+high))<=14000
    return dict(slots=slots,triangles=total,low=low,high=high,sha256=sha256(data).hexdigest())

if __name__=='__main__':
    before,after=map(Path,sys.argv[1:])
    result={}
    for key in ROLES:
        a,b=(inspect(p/(key+'.otm')) for p in (before,after))
        assert a['slots']==b['slots'] and .9 < b['triangles']/a['triangles'] < 1.1
        for bound in ['low','high']:
            assert max(abs(i-j) for i,j in zip(a[bound],b[bound]))<50,(key,bound,a,b)
        # The operating pantograph is intentionally above the HVAC crown.
        if key in ('End','Rear','Mid'):
            assert b['high'][2]<=4120,(key,'roof exceeds 4120 mm',b['high'])
        result[key]=dict(before=a,after=b)
    print(json.dumps(result,indent=2))
