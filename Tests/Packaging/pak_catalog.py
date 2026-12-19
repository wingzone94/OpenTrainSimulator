"""Read the full-directory index of the project's UE 4.27 unencrypted v11 Paks.

No extraction. Other versions, opaque or incomplete catalogues are reported
as unclassified by the caller. The entry digests are the engine's recorded
values, not new content attestations. Format reference is local UE 4.27.2
Runtime/PakFile/Public/IPlatformFilePak.h and Private/IPlatformFilePak.cpp.
"""
from pathlib import PurePosixPath
from hashlib import sha1
from struct import Struct


class MissingCatalog(ValueError):
    pass


def require(ok,text):
    if not ok:raise MissingCatalog(text)


class Read:
    def __init__(self,data,offset=0):
        self.data=data
        self.pos=offset

    def pull(self,n):
        require(n>=0 and self.pos+n<=len(self.data),'short metadata')
        value=self.data[self.pos:self.pos+n]
        self.pos+=n
        return value

    def num(self,n=4,signed=True):
        return int.from_bytes(self.pull(n),'little',signed=signed)

    def string(self):
        n=self.num()
        if not n:return ''
        require(abs(n)<16384,'bad string length')
        text=self.pull(n if n>0 else -2*n).decode('utf-8' if n>0 else 'utf-16-le')
        require(text.endswith('\0') and '\0' not in text[:-1],'invalid metadata string')
        return text[:-1]


def read_index(f,limit,offset,size,digest):
    require(offset>=0 and 0<size<=134217728 and offset+size<=limit,'invalid metadata range')
    f.seek(offset)
    data=f.read(size)
    require(sha1(data).digest()==digest,'metadata digest mismatch')
    return Read(data)


def catalog(pak):
    size=pak.stat().st_size
    require(size>=221,'not a v11 Pak')
    with pak.open('rb') as f:
        f.seek(-221,2)
        info=Read(f.read(221))
        info.pull(16)
        require(info.num(1)==0,'opaque catalog')
        require(info.num()==0x5a6f12e1 and info.num()==11,'expected UE4.27 v11')
        start=info.num(8)
        root=read_index(f,size-221,start,info.num(8),info.pull(20))
        mount=root.string()
        count=root.num()
        require(0<count<=2000000,'entry count')
        root.pull(8)
        if root.num():root.pull(36)
        require(root.num()==1,'no full directory index')
        folder=read_index(f,size-221,root.num(8),root.num(8),root.pull(20))
        data=root.pull(root.num())
        require(root.num()==0,'unencoded locations')
        require(root.pos==len(root.data),'index trailing bytes')
        nd=folder.num()
        require(0<nd<=2000000,'directory count')
        found={}
        for _ in range(nd):
            prefix=folder.string()
            files=folder.num()
            require(0<=files<=count,'file count')
            for _ in range(files):
                name=prefix+folder.string()
                path=PurePosixPath(name)
                require(name not in found and '..' not in path.parts and not path.is_absolute(),'invalid entry path')
                offset=folder.num()
                require(0<=offset<len(data),'entry location')
                entry=Read(data,offset)
                flags=entry.num(signed=False)
                require(not flags&(1<<22),'opaque entry')
                method=(flags>>23)&63
                if flags&63==63:entry.pull(4)
                def value(bit):
                    return entry.num(4 if flags&(1<<bit) else 8,False)
                pos=value(31)
                raw=value(30)
                stored=value(29) if method else raw
                require(pos+53+stored<=start,'entry outside payload')
                found[name]=dict(raw=raw,stored=stored,method=method,offset=pos)
        require(len(found)==count and folder.pos==len(folder.data),'directory incomplete')
        # Read entry headers in file order. No need to load textures or PCM.
        layout=Struct('<qqqI20s')
        last_end=0
        for name,record in sorted(found.items(),key=lambda kv:kv[1]['offset']):
            pos=record['offset']
            require(pos>=last_end,'overlap')
            f.seek(pos)
            head=f.read(layout.size)
            require(len(head)==layout.size,'entry header truncated')
            _,stored,raw,kind,digest=layout.unpack(head)
            require((stored,raw,kind)==(record['stored'],record['raw'],record['method']),'header mismatch')
            extra=0
            if kind:
                blocks=Read(f.read(4)).num()
                require(0<=blocks<=65535,'block count')
                extra=4+16*blocks
            record['recorded_sha1']=digest.hex()
            record['payload_offset']=pos+53+extra
            last_end=record['payload_offset']+stored
        require(last_end<=start,'payload overrun')
    return mount,found


if __name__=='__main__':
    from pathlib import Path
    import sys
    for p in sys.argv[1:]:
        mount,entries=catalog(Path(p))
        print(Path(p).name, mount, len(entries), sum(x['stored'] for x in entries.values()),
              'stored bytes,',sum(x['method']!=0 for x in entries.values()),'compressed entries')
