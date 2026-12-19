"""Check a real Shipping photo sequence. A dark-tunnel sanity check catches
outward-facing triangles. This cannot attest to realism or frame pacing.
"""
import argparse, hashlib, json, statistics, struct, zlib
from pathlib import Path


def png_info(path):
    with path.open('rb') as f:
        if f.read(8)!=b'\x89PNG\r\n\x1a\n':raise ValueError('not PNG')
        parts=[];header=None
        while True:
            n,kind=struct.unpack('>I4s',f.read(8))
            data=f.read(n)
            if len(data)!=n or zlib.crc32(kind+data)!=int.from_bytes(f.read(4),'big'):
                raise ValueError('incomplete '+str(path))
            if kind==b'IHDR':header=struct.unpack('>IIBBBBB',data)
            if kind==b'IDAT':parts.append(data)
            if kind==b'IEND':break
    if not header or header[2:] not in ((8,6,0,0,0),(8,2,0,0,0)):
        raise ValueError('expected 8-bit RGB or RGBA')
    return header[0],header[1],4 if header[3]==6 else 3,b''.join(parts)


def rows(png,limit):
    """Decode standard RGB or RGBA row predictors. Never writes images."""
    w,h,b,packed=png
    n=w*b;data=zlib.decompress(packed)
    if len(data)!=h*(1+n):raise ValueError('corrupt raster')
    row=bytearray(n)
    for y in range(min(h,limit)):
        prev=row
        i=y*(n+1);k=data[i]
        row=bytearray(data[i+1:i+1+n])
        if k==0:pass
        elif k==1:
            for x in range(b,n):row[x]=(row[x]+row[x-b])&255
        elif k==2:
            for x in range(n):row[x]=(row[x]+prev[x])&255
        elif k==3:
            for x in range(n):row[x]=(row[x]+((prev[x]+(row[x-b] if x>=b else 0))>>1))&255
        elif k==4:
            for x in range(n):
                a=row[x-b] if x>=b else 0
                c=prev[x-b] if x>=b else 0
                d=prev[x]
                u,v,z=abs(d-c),abs(a-c),abs(a+d-c-c)
                row[x]=(row[x]+(a if u<=v and u<=z else d if v<=z else c))&255
        else:raise ValueError('bad row predictor')
        yield row


def windshield(png):
    # Sample the area below the pill and above the horizon in normal cab mode.
    w,h,b,_=png
    light=[]
    for y,row in enumerate(rows(png,int(h*.307))):
        if y>h*.216:
            for x in range(int(w*.391)*b,int(w*.566)*b,b):
                light.append((54*row[x]+183*row[x+1]+19*row[x+2])/256.)
    return round(statistics.median(light),3)


def check(folder):
    def read(file):return json.loads((folder/file).read_text(encoding='utf-8-sig'))
    p=read('cabride_report.json')
    if read('exit.json')['code']!=0 or p['build_config']!='Shipping':raise ValueError('unsuccessful build or play')
    if p['test_mode']!='cabride' or not p['door_cut_observed']:raise ValueError('unexpected run')
    events=[x for x in p['events'] if 'shot' in x]
    assets=[x for x in p['events'] if x.get('event')=='assetCheck']
    if len(assets)!=1 or assets[0]['meshesMissing'] or assets[0]['wavesMissing']:raise ValueError('missing assets')
    if len(events)!=44 or events[-1]['pathM']<11938:raise ValueError('incomplete cab ride')
    hashes=set();previous=-1;tick=-1
    values={}
    for i,r in enumerate(events):
        name=r['shot']
        if not name.startswith(f'{i:02}_') or Path(name).name!=name or r['pathM']<=previous or r['tick']<=tick:
            raise ValueError('unordered cab ride')
        path=folder/name
        if not path.is_file(): raise ValueError('missing '+name)
        info=png_info(path)
        if info[:2]!=(p['drawable_width'],p['drawable_height']):raise ValueError('resolution mismatch')
        hashes.add(hashlib.sha256(info[-1]).hexdigest())
        if i in (0,16):values[name]=windshield(info)
        tick=r['tick'];previous=r['pathM']
    if len(hashes)!=len(events):raise ValueError('repeated frames')
    sky=values['00_kurihama.png'];tunnel=values['16_inside.png']
    return dict(gpu=p['gpu'],rhi=p['rhi'],mode=p['test_mode'],frames=len(hashes),
                size=[p['drawable_width'],p['drawable_height']],last_m=previous,
                median_luma_8bit=values,enclosed=sky>50 and tunnel<sky*.46,
                missing_meshes=assets[0]['meshesMissing'],missing_sounds=assets[0]['wavesMissing'],
                door_cut_event=p['door_cut_observed'],max_submit_ms=p['max_tile_swap_ms'])


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('capture',type=Path);cli.add_argument('--out',type=Path)
    args=cli.parse_args();result=check(args.capture)
    if args.out:
        with args.out.open('x') as f:json.dump(result,f,indent=2,ensure_ascii=False)
    print(result)
    if not result['enclosed']:raise SystemExit('bright sky in the long tunnel')
