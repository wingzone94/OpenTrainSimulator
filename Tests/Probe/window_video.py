"""Encode three simultaneous cab headings from a successful guarded extension run."""
import argparse,csv,json,subprocess,hashlib
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('run',type=Path)
p.add_argument('output',type=Path)
p.add_argument('--fps',type=int,default=12)
a=p.parse_args()
def require(ok,why):
    if not ok:raise SystemExit(why)
require(1<=a.fps<=60 and not a.output.exists(),'choose a fresh output file and 1–60 fps')
require(not (a.run/'drive_stop.json').exists() and json.loads((a.run/'exit.json').read_text())['code']==0,'guard or process failed')
events=json.loads((a.run/'extension_report.json').read_text())['events']
end,=[e for e in events if e['event']=='extension']
frames=[e for e in events if e['event']=='ride_frame']
require(end['valid'] and len(frames)>=2,'incomplete run')
step=frames[1]['tick']-frames[0]['tick']
require(step>0,'bad interval')
expected=set()
for i,r in enumerate(frames):
    require(r['frame']==i and r['tick']==frames[0]['tick']+i*step,'nonuniform tick or missing frame')
    for view in range(3):
        expected.add(a.run/f'Ride_{view}_{i:06}.png')
require(set(a.run.glob('Ride_*.png'))==expected and all(f.stat().st_size>64 for f in expected),'incomplete frame set')
# The outside cameras are yaw -82 and +82. Preserve the centre frame's aspect ratio.
cmd=['ffmpeg','-nostdin','-v','error','-n','-xerror','-filter_complex_threads','1']
for v in [1,0,2]:
    cmd+=['-threads','1','-framerate',str(a.fps),'-i',str(a.run/f'Ride_{v}_%06d.png')]
cmd+=['-filter_complex','[0:v][1:v][2:v]hstack=inputs=3,pad=ceil(iw/2)*2:ceil(ih/2)*2',
      '-an','-c:v','libx264','-threads','1','-pix_fmt','yuv420p','-preset','veryfast','-crf','19',
      '-movflags','+faststart',str(a.output)]
subprocess.run(cmd,check=True)
probe=subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries','stream=nb_frames','-of','csv=p=0',str(a.output)])
require(int(probe)==len(frames),'decoded frame count differs')
with a.output.with_suffix('.csv').open('x') as file:
    writer=csv.writer(file,lineterminator='\n')
    writer.writerow(['service','slot','seconds','frame','tick','metres','sim_seconds_per_second'])
    for r in frames:writer.writerow([end['id'],end['slot'],round(r['frame']/a.fps,4),r['frame'],r['tick'],r['m'],step*a.fps/60])
print(end['id'],len(frames),frames[0]['m'],frames[-1]['m'],'speed factor',step*a.fps/60,hashlib.sha256(a.output.read_bytes()).hexdigest())
