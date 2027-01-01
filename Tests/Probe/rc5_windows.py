"""Generate service windows and validate RC5 gameplay traces. Never starts the app."""
import csv
import json
import math
from pathlib import Path
import plistlib
from rc5_identity import BINARY, PAK, verify
import sys

REPORTS=Path(__file__).resolve().parents[2]/'Reports/RegionalExpansion'

def require(ok, message):
    if not ok:
        raise ValueError(message)

def plan(folder=REPORTS):
    def records(name):
        with (folder/name).open(encoding='utf-8-sig',newline='') as file:
            yield from csv.DictReader(file)
    stops={}
    for row in records('TRACK_STATIONS.csv'):
        if row['stop']=='1':
            stops.setdefault(int(row['slot']),[]).append(row)
    services={}
    for route in records('ROUTE_COVERAGE.csv'):
        slot=int(route['番号'])
        group=stops[slot]
        require(slot not in services and len(group)==int(route['停車駅数']),slot)
        require(all(s['service']==route['列車ID'] and s['path']==route['経路ID'] for s in group),slot)
        require(group[0]['station']==route['始発'] and group[-1]['station']==route['終着'],slot)
        marks=[int(s['metres']) for s in group]
        require(len(marks)>=2 and marks[0]>=0 and all(a<b for a,b in zip(marks,marks[1:])),slot)
        services[slot]=(route['列車ID'],route['経路ID'],route['路線'],route['始発'],route['終着'],marks[0],marks[-1])
    require(set(services)==set(stops) and len({s[0] for s in services.values()})==len(services),'roster mismatch')
    return services

def write_plan(file):
    writer=csv.writer(file,lineterminator='\n')
    writer.writerow('番号 列車ID 経路ID 路線 始発 終着 始発位置m 終着位置m 左 前 右 実景照合'.split())
    for slot,route in sorted(plan().items()):
        writer.writerow([slot,*route,*(['未確認']*4)])

def validate(run,report,frames,end):
    """Require the packaged RC5 identity and a short, synchronized, silent Metal trace."""
    args_path=run/'command.json'
    args=json.loads(args_path.read_text())
    def option(key):
        value,=[s.split('=',1)[1] for s in args if s.startswith('-'+key+'=')]
        return int(value)
    require('-OTDriveTest=extension' in args and '-nosound' in args,'expected a silent extension run')
    require(report['test_mode']=='extension' and report['rhi']=='Metal' and report['build_config']=='Shipping','wrong build or mode')
    binary=Path(args[0])
    info=binary.parent.parent/'Info.plist'
    meta=plistlib.loads(info.read_bytes())
    require(meta.get('OTReleaseTag')=='v0.9.0-rc.5' and meta.get('CFBundleVersion')=='0.9.9'
            and binary.name==meta['CFBundleExecutable']=='OpenTrainSimulator-Mac-Shipping','not packaged RC5')
    require(max(info.stat().st_mtime_ns,binary.stat().st_mtime_ns)<=args_path.stat().st_mtime_ns,'app changed after launch')
    record=run/'rc5-build.json'
    require(record.is_file() and record.stat().st_mtime_ns<=args_path.stat().st_mtime_ns,'missing prelaunch RC5 identity')
    identity=verify(binary,record)
    slot=option('OTRoute')
    service,path,line,origin,destination,start,stop=plan()[slot]
    require(end['slot']==slot and end['id']==service==report['final_service'] and end['valid']==1,'wrong service')
    first,last,step=map(option,['OTVideoFrom','OTLastM','OTVideoTicks'])
    require(start<=first<last<=stop and 1<=step<=3600,'outside the service or invalid interval')
    require(report['final_path_m']+.01>=last,'capture ended before requested position')
    require(2<=len(frames)<=2500 and frames[1]['tick']-frames[0]['tick']==step,'wrong sampling rate')
    marks=[r['m'] for r in frames]
    require(all(math.isfinite(m) and first<=m<last+.001 for m in marks) and
            all(b+.001>=a for a,b in zip(marks,marks[1:])),'invalid sample location')
    require(marks[0]<=first+1 and marks[-1]>marks[0] and marks[-1]>=last-step-1,'incomplete distance')
    require(0<=option('OTTime')<=3 and option('OTWeather') in (0,2),'use clear or rain')
    return dict(service=service,slot=slot,path=path,line=line,origin=origin,destination=destination,
                from_m=first,until_m=last,first_sample_m=marks[0],last_sample_m=marks[-1],
                max_step_m=round(max(b-a for a,b in zip(marks,marks[1:])),3),ticks=step,
                time_id=option('OTTime'),weather_id=option('OTWeather'),order=['left','front','right'],
                release=meta['OTReleaseTag'],build=meta['CFBundleVersion'],binary=str(binary),
                build_sha256=identity['build_sha256'],binary_sha256=identity['files'][BINARY]['sha256'],
                pak_sha256=identity['files'][PAK]['sha256'],frames=len(frames),review='未確認')

if __name__=='__main__':
    write_plan(sys.stdout)
