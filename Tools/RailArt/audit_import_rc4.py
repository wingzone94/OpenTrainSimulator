"""Match each reread FBX with its final UE import and tangent-basis pass."""
import argparse
import json
from pathlib import Path
import re
import struct
import zlib
import hashlib

def uniform_white(key,rec):
    # UE omits an all-white RawMesh wedge stream. Only accept a single
    # full-white FBX 7.4 color entry from this exact file, never a missing AO layer.
    raw=(Path('Art/Export')/(key+'.fbx')).read_bytes()
    assert hashlib.sha256(raw).hexdigest()==rec['sha256'],key
    field=b'\x06Colorsd'
    if raw.count(field)!=1:return False
    start=raw.index(field)+len(field)
    n,encoding,size=struct.unpack_from('<III',raw,start)
    if n!=4 or encoding not in (0,1):return False
    buf=raw[start+12:start+12+size]
    return struct.unpack('<4d',zlib.decompress(buf) if encoding else buf)==(1.,1.,1.,1.)


def audit(checked,console):
    fbx=json.loads(checked.read_text())
    log=console.read_text(errors='replace')
    assert 'Success - 0 error(s)' in log
    initial={}
    final={}
    triangles={}
    size={}
    for line in log.splitlines():
        basis=re.search(r'OTBasis SM_OT_(\w+) (L[012]) pass=(\d+) vertices=(\d+) bad=(\d+)',line)
        if basis:
            name,lod,attempt,vertices,bad=basis.groups()
            key=name+'_'+lod
            initial.setdefault(key,int(bad))
            final[key]=int(bad)
        mesh=re.search(r'OTArt FBX (\w+) (L[012]) faces=(\d+) colors=(\d+) materials=(.+)',line)
        if mesh:
            name,lod,count,colors,materials=mesh.groups()
            triangles[name+'_'+lod]=int(count),int(colors),materials.strip()
        built=re.search(r'OTArt built (\w+) min=(.+) max=(.+) lods=(\d+)',line)
        if built:
            name,lo,hi,levels=built.groups()
            xyz=lambda v:[float(x) for x in re.findall(r'[XYZ]=(-?[0-9.]+)',v)]
            assert len(xyz(lo))==len(xyz(hi))==3 and int(levels)==3
            size[name]=[round(10*(b-a)) for a,b in zip(xyz(lo),xyz(hi))]
    assert set(fbx)==set(final)==set(triangles) and len(size)*3==len(fbx)
    for key,rec in fbx.items():
        assert final[key]==0 and not rec['normal_errors'] and not rec['duplicate_triangles'],key
        assert all(a<b for a,b in zip(rec['uv_min'],rec['uv_max'])),key
        count,colors,materials=triangles[key]
        assert count>0 and rec['colors']==3*rec['triangles'],key
        rec['ue_colors']=colors
        if colors==0:
            assert uniform_white(key,rec),key
            rec['ue_white_default']=True
        else:
            assert colors==3*count,key
        rec.update(ue_triangles=count,ue_materials=materials,basis_initial=initial[key],basis_latest=final[key])
        if key.endswith('_L0'):
            mm=size[key[:-3]]
            rec['ue_mm']=mm
            assert all(abs(a-b)<=3 for a,b in zip(mm,rec['bounds_mm'])),(key,mm,rec['bounds_mm'])
    return fbx

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('output',type=Path)
    p.add_argument('batches',nargs='+',type=Path)
    args=p.parse_args()
    report={}
    for batch in args.batches:
        log=batch/('import1' if (batch/'import1').exists() else 'import')/'console.log'
        result=audit(batch/'checked.json',log)
        for k in set(report).intersection(result):
            print('Superseded', k, report[k]['sha256'])
        report.update(result)
        print(batch.name,len(result),'LOD files, corrected',sum(x['basis_initial'] for x in result.values()),'basis entries')
    with args.output.open('x') as f:
        json.dump(report,f,indent=2)
