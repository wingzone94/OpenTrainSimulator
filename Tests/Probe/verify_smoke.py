"""Validate the diagnostic smoke evidence. Never infer GPU presents from UE ticks."""
import csv
import json
import math
import struct
import subprocess
from pathlib import Path


def decode(raw):
    return raw.decode('utf-16' if raw.startswith((b'\xff\xfe', b'\xfe\xff')) else 'utf-8-sig')


def rgb_signature(bmp):
    if len(bmp)<54 or bmp[:2]!=b'BM':
        raise ValueError('missing BMP header')
    offset = struct.unpack_from('<I',bmp,10)[0]
    width, height, planes, bits, compression = struct.unpack_from('<iiHHI',bmp,18)
    if (width,abs(height),planes)!=(640,360,1) or bits not in (24,32) or compression not in (0,3):
        raise ValueError('expected 640x360 BGR/BGRA')
    step = bits//8
    size = 640*360*step
    data = bmp[offset:offset+size]
    if offset<54 or len(data)!=size:
        raise ValueError('truncated pixels')
    counts=[0,0,0]
    pixels=bytearray()
    for i in range(0,size,step):
        b,g,r=data[i:i+3]
        pixels.extend((r,g,b))
        if r>max(g,b)+18: counts[0]+=1
        if g>max(r,b)+18: counts[1]+=1
        if b>max(r,g)+18: counts[2]+=1
    if min(counts)<100:
        raise ValueError(f'not enough red, green and blue pixels: {counts}')
    return pixels, counts


def iris_plus(name):
    canonical = name.lower().replace('(r)', '').replace('(tm)', '')
    return ' '.join(canonical.split()) in ('intel iris plus', 'intel iris plus graphics')


def verify(root, frames):
    info = json.loads((root/'exit.json').read_text())
    if info.get('code')!=0 or 'stop' in info:
        raise ValueError('abnormal termination')
    samples=[json.loads(line) for line in (root/'health.jsonl').read_text().splitlines()]
    if len(samples)<3 or samples[0].get('pgid')!=-1 or any(
            'stop' in s or s['thermal'] not in (0,1) or s['pressure']!=1 for s in samples):
        raise ValueError('invalid monitor status')
    if any(not 0<b['monotonic']-a['monotonic']<2 for a,b in zip(samples,samples[1:])):
        raise ValueError('monitor gap')
    summary = dict(line.split('=',1) for line in decode((root/'summary.txt').read_bytes()).splitlines() if '=' in line)
    if summary.get('rhi','').lower()!='metal' or not iris_plus(summary.get('gpu','')):
        raise ValueError('expected hardware Metal / Intel Iris Plus')
    if int(summary['frames'])!=frames:
        raise ValueError('actor tick count mismatch')
    ticks=list(csv.DictReader(decode((root/'frames.csv').read_bytes()).splitlines()))
    if len(ticks)!=frames-1 or any(int(row['frame'])!=i or not math.isfinite(float(row['interval_ms']))
            or float(row['interval_ms'])<=0 for i,row in enumerate(ticks,1)):
        raise ValueError('invalid actor tick intervals')
    shots=[]
    for name in ('shot1_frame30.png','shot2_frame240.png'):
        path = root/name
        if not samples[0]['time'] <= path.stat().st_mtime <= info['time']:
            raise ValueError('stale screenshot')
        target=root/(name+'.bmp')
        subprocess.run(['sips','-s','format','bmp',str(path),'--out',str(target)],check=True,timeout=10)
        shots.append(rgb_signature(target.read_bytes()))
    diff=sum(abs(a-b)>12 for a,b in zip(shots[0][0],shots[1][0]))
    if diff<1000:
        raise ValueError('insufficient camera motion')
    result=dict(gpu=summary['gpu'],rhi=summary['rhi'],actor_ticks=frames,
                rgb_counts=[s[1] for s in shots],changed_channels=diff,monitor_samples=len(samples),
                presented_frames=None,present_p95_ms=None,status='証拠不足')
    (root/'smoke.json').write_text(json.dumps(result,ensure_ascii=False,indent=2))
    return result
