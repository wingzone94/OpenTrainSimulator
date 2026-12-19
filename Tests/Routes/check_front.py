"""Verify packaged title navigation, snapshots and settings in an isolated save directory."""
import argparse
import hashlib
import json
from pathlib import Path
from check_cabride import png_info

# home, routes, selection, options, pause, selected train family, headboard atlas page
EXPECTED={
    '01_title':   (1,0,0,0,0,2,9),
    '02_settings':(1,0,0,1,0,2,9),
    '03_cancel':  (1,0,0,0,0,2,9),
    '04_ofuna':   (1,1,0,0,0,2,9),
    '05_airport': (1,1,1,0,0,1,1),
    '06_kashima': (1,1,2,0,0,0,2),
    '07_apply':   (1,1,2,0,0,0,2),
    '08_drive':   (0,0,0,0,0,2,9),
    '09_pause':   (0,0,0,0,1,2,9),
    '10_back':    (1,0,0,0,0,2,9),
    '11_resume':  (0,0,0,0,0,2,9)
}

def inspect(folder,width,height,icon_count):
    def read(file):
        return json.loads((folder/file).read_text(encoding='utf-8-sig'))
    doc=read("front_report.json")
    def records(kind):return [e for e in doc['events'] if e.get('event')==kind]
    if read("exit.json")['code'] or doc['build_config']!='Shipping' or doc['test_mode']!='front':
        raise ValueError('not a clean packaged navigation run')
    if (doc['drawable_width'],doc['drawable_height'])!=(width,height):
        raise ValueError('wrong back buffer')
    faces,=records('typefaces')
    assets,=records('assetCheck')
    atlas,=records('transferIcons')
    numbers,=records('stationNumbers')
    if not all(faces[k] for k in ('body','caption','speed')) or assets['meshesMissing'] or assets['wavesMissing']:
        raise ValueError('missing resources')
    if assets['channelsPlaying'] or not numbers['loaded'] or atlas['count']!=icon_count:
        raise ValueError('unexpected audio or artwork')
    nav=records('navigation')
    if [e['shot'] for e in nav]!=list(EXPECTED):raise ValueError('incorrect sequence')
    photos={}
    for i,event in enumerate(nav):
        name=event['shot']
        key=tuple(event[k] for k in ('home','routes','selection','options','pause','series','panel'))
        if key!=EXPECTED[name] or event['index']!=8:raise ValueError((name,key))
        if event['hud']!=int(i>=6):raise ValueError('cancel/apply failed at '+name)
        path=folder/(name+'.png')
        if png_info(path)[:2]!=(width,height):raise ValueError('wrong screenshot size')
        photos[name]=hashlib.sha256(path.read_bytes()).hexdigest()
    if len(set(photos[k] for k in ('01_title','02_settings','04_ofuna','05_airport','06_kashima','08_drive','09_pause','10_back')))!=8:
        raise ValueError('static/duplicated screenshot')
    ticks=[e['tick'] for e in nav]
    if any(ticks[:7]) or not 0<ticks[7]<=ticks[8]==ticks[9]<ticks[10]:
        raise ValueError('time advanced while selecting routes, or failed to resume')
    settings=dict(x.split('=',1) for x in (folder/'OTGraphicsSettings.txt').read_text(encoding='utf-8-sig').splitlines())
    if settings.get('hud')!='1':raise ValueError('HUD selection did not persist')
    return dict(size=[width,height],frames=photos,icons=icon_count,ticks=ticks,rhi=doc['rhi'],gpu=doc['gpu'],
                scripted_input=True,hardware_controller_tested=False)

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    cli.add_argument('--width',type=int,default=1280)
    cli.add_argument('--height',type=int,default=720)
    cli.add_argument('--icons',type=int,required=True)
    cli.add_argument('--out',type=Path)
    a=cli.parse_args()
    data=inspect(a.folder,a.width,a.height,a.icons)
    if a.out:
        with a.out.open('x') as stream:json.dump(data,stream,indent=2,ensure_ascii=False)
    print('Navigation verified',len(data['frames']),data['size'],'transfer icons',data['icons'])
