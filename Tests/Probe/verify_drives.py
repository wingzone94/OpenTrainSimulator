"""Mac Shipping smoke and station-drive evidence. Paced captures are never benchmarks."""
from pathlib import Path
import json, argparse, struct

def read(p):
    return json.loads(p.read_text(encoding='utf-8-sig'))

def require(ok, message):
    if not ok:
        raise ValueError(message)

def verify(directory):
    reports=list(directory.glob('*report.json'))
    require(len(reports)==1 and 'failed' not in reports[0].name,'one successful report required')
    report=read(reports[0])
    require(read(directory/'exit.json')['code']==0,'process or protection stop')
    require(report['build_config']=='Shipping' and report['rhi']=='Metal','shipping Metal')
    samples=[json.loads(line) for line in (directory/'health.jsonl').read_text().splitlines()]
    require(samples and all(row.get('cpu_speed_limit')==100 and row.get('pressure')==1 and
            row.get('memory_free_pct',0)>=12 and row.get('thermal') in (0,1)
            for row in samples),'guard history incomplete or unstable')
    for photo in sorted(directory.glob('*.png')):
        with photo.open('rb') as f:
            h=f.read(24)
        require(h[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',h[16:24])==(
          report['drawable_width'],report['drawable_height']),str(photo))
    events=report['events']
    if report['test_mode']=='handles':
        obs=[x for x in events if x['event']=='indication']
        keys=[x for x in events if x['event']=='control']
        args=read(directory/'command.json')
        series=next((int(x.split('=')[1]) for x in args if x.startswith('-OTTrain=')),0)
        require(len(obs)==12 and all(x['series']==2-series for x in obs),'train or missing handle state')
        require({x['step'] for x in keys}==set(range(-8,6)),'missed a detent')
        expected=[(0,0),(3,0),(5,0),(0,0),(0,4),(0,8),(0,0),(0,0),(0,0),(0,0),None,(0,1)]
        for n,(row,want) in enumerate(zip(obs,expected)):
            require(row['auto']==int(n==10),'manual override at '+row['shot'])
            require(row['view']==int(3<=n<=9),'view change')
            require(row['pause']==int(6<=n<=8) and row['timetable']==(n-6 if 6<=n<=8 else -1),'timetable')
            if want is not None:require((row['power'],row['brake'])==want,row['shot'])
            if not row['pause']:
                for label,count in [('power',5),('brake',8)]:
                    f=row['actual'+label.title()]
                    match=round(f*count)
                    exact=match if abs(match/count-f)<1.e-7 else -1
                    require(row[label]==exact and abs(row[label+'Pct']-100*f)<=1.,label+' command at '+row['shot'])
            if '-OTNoPhotos' not in args:
                require((directory/(row['shot']+'.png')).is_file(),'missing '+row['shot'])
        return '14 positions, both gauges, automatic, manual takeover, three timetable pages'
    if report['test_mode']=='touchbar':
        observed=[e for e in events if e['event']=='bar']
        expected=[
            # stage, segment, sent, preset id, output limit, size
            ('title',-1,0,0,30,1280,720),
            ('standard',0,1,0,30,1280,720),
            ('ultra',1,1,2,60,1280,720),
            ('prime',2,1,3,60,1920,1080),
            ('back',0,0,0,30,1280,720),
            ('keyboard',1,0,2,60,1280,720),
            ('pause',-1,0,2,60,1280,720),
            ('settings',-1,0,2,60,1280,720),
            ('resumed',0,0,0,30,1280,720)]
        require(len(observed)==len(expected),'bar observations missing')
        for found,want in zip(observed,expected):
            require(tuple(found[k] for k in ('stage','selected','sent','preset','cap','width','height'))==want,
                    f'bar selection/viewport mismatch {want[0]}')
            require(found['key'] and found['attached']==found['visible']==int(want[1]>=0),
                    f'bar visibility mismatch {want[0]}')
            require(found['paused']==int(want[0] in ('pause','settings')),'bar pause state')
        require(report['graphics_save_restore_ok'],'menu setting reload')
        return 'AppKit visible during driving, selections, F4, pause, settings, restore. No physical tap.'
    if report['test_mode']=='maptest':
        if reports[0].name=='area_report.json':
            rows=[v for v in events if v['event']=='area']
            require(len(rows)==8 and len(list(directory.glob('*.png')))==8,'single map + modal')
            require(all((directory/(v['shot']+'.png')).is_file() for v in rows),'capture names')
            frozen=rows[2:]
            require(len({v['tick'] for v in frozen})==1 and all(v['paused'] and not v['busy'] and v['slot']==10
                for v in frozen),'pause or route changed')
            require([v['row'] for v in frozen]==[-1,18,18,27,27,0],'skipped Chiba boundary')
            require([v['confirm'] for v in frozen]==[0,0,1,0,0,0],'confirmation required')
            return 'single area map, Tokyo, cancel, Chiba, disabled east, Kurihama'
        e={v['stage']:v for v in events if v['event']=='map'}
        require(e['pause']['paused']==1 and e['open']['row']==10,'map selection')
        if reports[0].name=='map_short_report.json':
            require(len(list(directory.glob('*.png')))==2,'short capture')
            return 'paused train, route and next station list'
        require(e['busy']['busy']==1 and e['cancel']['busy']==0,'cancel disabled')
        require(all(e['open'][k]==e['cancel'][k] for k in ('m','tick','call','cars','paused')),'cancel changed the journey')
        require(e['arrived']['call']==10 and e['west']['row']==9 and e['rewound']['call']==9,'out and back')
        require(e['rewound']['tick']<e['arrived']['tick'],'no backwards movement')
        require(report['save_ok'] and report['load_ok'] and all(e['rewound'][k]==e['restored'][k]
            for k in ('m','tick','call','cars')),'reloaded state differs')
        require(len(list(directory.glob('*.png')))==5,'missing screenshot')
        return 'pause, navigation, cancel, Nishi-Oi, Musashi-Kosugi, save, reload'
    if report['test_mode']=='chiba':
        stations=[v for v in events if v['event']=='station']
        require(stations and [x['index'] for x in stations]==list(range(len(stations))),'missing calls')
        require(all(x['valid']==1 and abs(x['m']-x['display_m'])<1.0 for x in stations),'station not reached')
        require(all(b['tick']>a['tick'] and b['m']>a['m'] for a,b in zip(stations,stations[1:])),'distance or tick reversed')
        require(all(x['cars']==(11 if x['index']<=5 or x['series']==2 else 15) for x in stations),'formation')
        args=read(directory/'command.json')
        def number(key,default):
            return next((int(a.split('=')[1]) for a in args if a.startswith('-'+key+'=')),default)
        require(len(stations)==number('OTLast',27)+1,'last stop')
        for x in stations:
            if x['index']>=number('OTFirst',0) and '-OTNoPhotos' not in args:
                require((directory/f"JO{x['index']+1:02}_{x['name']}.png").is_file(),'station photo')
        return f"{report['final_service']} {len(stations)} stops, {stations[-1]['display_m']} m"
    raise ValueError('unknown drive')

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('directory',type=Path,nargs='+')
    for directory in parser.parse_args().directory:
        print('PASS',directory.name,verify(directory))
