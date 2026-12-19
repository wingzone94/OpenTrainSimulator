"""Build the optional, local transfer artwork from pinned Commons originals."""
from pathlib import Path
import argparse
import csv
import hashlib
import re
import subprocess
import struct
import tempfile
from urllib.parse import unquote
from station_art import check_file, obtain

folder=Path(__file__).resolve().parent
root=folder.parents[1]
licenses=('https://creativecommons.org/licenses/by-sa/4.0/','Public domain')

def records():
    with (folder/'transfer_sources.csv').open(encoding='utf8',newline='') as f:
        items=list(csv.DictReader(f))
    offered=set(re.findall(r'r\.add\("([A-Z0-9]+)"',(root/'Source/OTGame/Private/Drive/Transfers.h').read_text()))
    ids=[r['id'] for r in items]
    if len(ids)!=len(set(ids)) or len(ids)>64:raise ValueError('bad image index')
    for r in items:
        name=unquote(r['url'].rsplit('/',1)[-1])
        title=unquote(r['file'].split('File:',1)[-1])
        if (r['id'] not in offered or not r['author'] or not r['name'] or not r['credit'] or
            not r['file'].startswith('https://commons.wikimedia.org/wiki/File:') or title!=name or
            not re.fullmatch(r'https://upload\.wikimedia\.org/wikipedia/commons/[a-f0-9]/[a-f0-9]{2}/[^/\?#]+\.(png|svg)',r['url']) or
            r['licence'] not in licenses or not re.fullmatch('[0-9a-f]{40}',r['sha1'])):
            raise ValueError('check the origin and licence of '+r['id'])
    return items

def original(cache,r):
    return cache/(r['id']+Path(r['url']).suffix)

def verified(cache,items):
    valid=[]
    for r in items:
        path=original(cache,r)
        if not path.exists():continue
        if path.suffix=='.png':check_file(path,r)
        elif hashlib.sha1(path.read_bytes()).hexdigest()!=r['sha1']:raise ValueError('changed SVG '+r['id'])
        valid.append(r)
    return valid

def pack(cache,items,tool):
    dst=root/'Data/Transit/transfer.oticons'
    dst.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as temp:
        cmd=[str(tool.resolve()),str(dst.with_suffix('.part'))]
        for r in items:
            src=original(cache,r)
            if src.suffix=='.svg':
                image=Path(temp)/(r['id']+'.png')
                # Local conversion only, after verification of the exact Commons revision.
                subprocess.run(['node',str(folder/'transfer_svg.cjs'),str(cache/'svg-tools'),str(src),str(image)],check=True)
                src=image
            cmd.extend([r['id'],str(src)])
        subprocess.run(cmd,check=True)
        tmp=Path(cmd[1])
        data=tmp.read_bytes()
        if data[:8]!=b'OTTR0001' or len(data)!=520+512*512*4:raise ValueError('invalid atlas')
        ids=[data[i:i+8].rstrip(b'\0').decode() for i in range(8,520,8)]
        if [k for k in ids if k]!=[r['id'] for r in items]:raise ValueError('missing station')
        tmp.replace(dst)
    print('transfer images',len(items),hashlib.sha256(data).hexdigest())

if __name__=='__main__':
    a=argparse.ArgumentParser()
    a.add_argument('cache',type=Path)
    a.add_argument('--pack',type=Path)
    a.add_argument('--fetch',action='store_true')
    a.add_argument('--require-all',action='store_true')
    args=a.parse_args()
    data=records()
    if args.fetch:
        for i,r in enumerate(data):obtain(args.cache,r,True,i==len(data)-1)
    found=verified(args.cache,data)
    absent=[i['id'] for i in data if i not in found]
    print('Not installed:',', '.join(absent) if absent else 'none')
    if absent and args.require_all:raise SystemExit(2)
    if args.pack:pack(args.cache,found,args.pack)
