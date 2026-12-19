"""Inventory an unpacked private candidate. Does not inspect inside Pak archives."""
import argparse
import collections
import hashlib
import json
import os
from pathlib import Path


# Decimal GB, applied to the entire installed Shipping tree, not to the ZIP.
BUDGET_GB={'short':(3,5),'standard':(8,12),'extended':(12,16)}

def allocated(path, stat):
    if os.name != 'nt':
        return stat.st_blocks*512
    import ctypes
    from ctypes import wintypes
    length = ctypes.WinDLL('kernel32',use_last_error=True).GetCompressedFileSizeW
    length.argtypes = (wintypes.LPCWSTR,ctypes.POINTER(wintypes.DWORD))
    length.restype = wintypes.DWORD
    high = wintypes.DWORD()
    ctypes.set_last_error(0)
    low = length(str(path),ctypes.byref(high))
    if low==0xffffffff and ctypes.get_last_error():
        raise ctypes.WinError(ctypes.get_last_error())
    return high.value*(1<<32)+low


def inventory(root, scope):
    if not root.is_dir() or root.is_symlink():
        raise ValueError('expected an unpacked candidate directory')
    files = []
    digests = collections.defaultdict(list)
    seen={}
    logical=disk=0
    for path in sorted(root.rglob('*')):
        st=path.lstat()
        name=path.relative_to(root).as_posix()
        if path.is_symlink() or getattr(st,'st_file_attributes',0)&0x400:
            raise ValueError('linked entry needs separate review')
        if set(name.lower().split('/')) & {'localimports','savegames','saved','.git','godotproject','godotextension'}:
            raise ValueError('unexpected development or local content')
        if path.is_dir():
            continue
        if not path.is_file():
            raise ValueError('special file')
        digest=hashlib.sha256()
        with path.open('rb') as src:
            for block in iter(lambda:src.read(1048576),b''):
                digest.update(block)
        after=path.stat()
        if (after.st_size,after.st_mtime_ns,after.st_ino)!=(st.st_size,st.st_mtime_ns,st.st_ino):
            raise ValueError('candidate changed during inventory')
        sha=digest.hexdigest()
        digests[sha].append(name)
        size=allocated(path,st)
        logical+=st.st_size
        key=(st.st_dev,st.st_ino)
        if key not in seen:
            disk+=size
            seen[key]=st.st_nlink
        seen[key]-=1
        files.append(dict(path=name,sha256=sha,logical=st.st_size,allocated=size))
    if any(seen.values()):
        raise ValueError('external hard link or unstable link count')
    if not files:
        raise ValueError('empty candidate')
    target,limit=BUDGET_GB[scope]
    return dict(scope=scope,logical_bytes=logical,allocated_bytes=disk,
                recommended_bytes=target*10**9,maximum_bytes=limit*10**9,
                recommended_fraction=logical/(target*10**9),maximum_fraction=logical/(limit*10**9),
                limit_exceeded=logical>limit*10**9,
                logical_minus_target=logical-target*10**9,logical_minus_limit=logical-limit*10**9,
                allocated_minus_target=disk-target*10**9,allocated_minus_limit=disk-limit*10**9,
                duplicates={k:n for k,n in digests.items() if len(n)>1},files=files)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('root',type=Path)
    parser.add_argument('--scope',choices=list(BUDGET_GB),required=True)
    args=parser.parse_args()
    report=inventory(args.root,args.scope)
    print(json.dumps(report,ensure_ascii=False,indent=2))
    if report['limit_exceeded']:raise SystemExit(2)
