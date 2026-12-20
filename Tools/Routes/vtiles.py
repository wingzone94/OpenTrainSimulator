import gzip,struct,os,json,sys,math
from pathlib import Path
folder=Path(os.environ['B'])/'geo/nav'
os.chdir(folder)
def var(a,p):
    v=shift=0
    while 1:
        t=a[p];p+=1
        v|=(t&127)<<shift
        if t<128:return v,p
        shift+=7
def unpack(a):
    i=0
    while i<len(a):
        v,i=var(a,i);yield v
def parse(a):
    i=0
    while i<len(a):
        w,i=var(a,i)
        k=w>>3
        typ=w&7
        if not typ:v,i=var(a,i)
        elif typ==2:
            n,i=var(a,i);v=a[i:i+n];i+=n
        elif typ==1:v=struct.unpack_from('<d',a,i)[0];i+=8
        elif typ==5:v=struct.unpack_from('<f',a,i)[0];i+=4
        else:raise ValueError('wire')
        yield k,v
def value(a):
    key,n=next(parse(a))
    if key==1:return n.decode()
    return n

def vector(file,filter_names):
    p=file.read_bytes()
    if p[:2]==b'\x1f\x8b':p=gzip.decompress(p)
    for k,row in parse(p):
        if k!=3:continue
        data=list(parse(row))
        name=next(v for k,v in data if k==1).decode()
        if name not in filter_names:continue
        keys=[v.decode() for k,v in data if k==3]
        vs=[value(v) for k,v in data if k==4]
        sz=next((v for k,v in data if k==5),4096)
        for k,g in data:
            if k!=2:continue
            f=dict(parse(g))
            props=iter(unpack(f.get(2,b'')))
            info={keys[a]:vs[b] for a,b in zip(props,props)}
            yield name,info,f.get(3),f[4],sz
def paths(data,sz):
    x=y=0;line=[];it=iter(unpack(data))
    for op in it:
        typ=op&7
        if typ==7:continue
        if typ==1 and line:yield line;line=[]
        for _ in range(op>>3):
            a,b=next(it),next(it)
            x+=(a>>1)^-(a&1);y+=(b>>1)^-(b&1)
            line.append((x*512/sz,y*512/sz))
    if line:yield line
if __name__=='__main__':
 for f in sorted(Path('map').glob('*'))[10:34:6]:
    print(f,[(d.get('ref'),d.get('class'),d.get('network'),d.get('name')) for n,d,t,g,s in vector(f,['transportation_name']) if 'ref' in d][:8])
