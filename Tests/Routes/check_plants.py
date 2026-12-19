"""Validate the Mac/Windows vegetation photographic run. The two fence shots
have the same pose and simulation tick. A moving cutout should change some
pixels. This is a smoke test, not a rating of visual realism or wind accuracy.
"""
import argparse,json
from pathlib import Path
from check_cabride import png_info,rows

def check(folder):
    def read(f):return json.loads((folder/f).read_text(encoding='utf-8-sig'))
    report=read('plants_report.json')
    if read('exit.json')['code']!=0 or report['test_mode']!='plants' or report['build_config']!='Shipping':
        raise ValueError('expected clean Shipping run')
    assets=[a for a in report['events'] if a.get('event')=='assetCheck']
    if len(assets)!=1 or assets[0]['meshesMissing'] or assets[0]['wavesMissing']:
        raise ValueError('missing assets')
    events=[a for a in report['events'] if 'shot' in a]
    if (len(events)!=23 or len(set(a['shot'] for a in events))!=23
        or events[-1]['pathM']<9309 or sorted(set(e['camera'] for e in events))!=[0,1,2,4,5,6,7,8,9]):
        raise ValueError('missing vegetation coverage')
    for key in ('pathM','tick','camera'):
        if events[1][key]!=events[2][key]:raise ValueError('camera changed between wind photographs')
    samples=[]
    for i,r in enumerate(events):
        file=folder/r['shot']
        png=png_info(file)
        if i==0:size=png[:3]
        if png[:3]!=size or file.stat().st_size<15000:raise ValueError('unexpected image '+file.name)
        if i in (1,2):samples.append(png)
    w,h,b=size
    measured=green=motion=outside=else_motion=0
    for y,(a,c) in enumerate(zip(*(rows(s,h) for s in samples))):
        if y%3:continue
        for x in range(0,w*b,b*3):
            r,g,bl=a[x:x+3]
            leafy=g>r*1.022 and g>bl*1.17 and g>37
            change=max(abs(a[x+i]-c[x+i]) for i in range(3))
            if leafy:
                green+=1
                if change>10:motion+=1
            else:
                outside+=1
                if change>10:else_motion+=1
            measured+=1
    if green<measured*.015:raise ValueError('insufficient green detail at the fence')
    if motion<green*.002:raise ValueError('no visible change between identical camera poses')
    return dict(frames=len(events),width=w,height=h,gpu=report['gpu'],rhi=report['rhi'],
        all_assets=True,pose_tick=events[1]['tick'],pose_m=events[1]['pathM'],
        green_fraction=round(green/measured,5),changed_green_fraction=round(motion/green,5),
        changed_other_fraction=round(else_motion/max(outside,1),5),max_submit_ms=report['max_tile_swap_ms'])

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('folder',type=Path);p.add_argument('--out',type=Path)
    a=p.parse_args();r=check(a.folder)
    if a.out:
        with a.out.open('x') as f:json.dump(r,f,indent=2)
    print(r)
