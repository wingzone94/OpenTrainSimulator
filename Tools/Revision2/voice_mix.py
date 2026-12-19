"""Offline audition, same excerpt of the game's own E235 traction mix for A/B/C."""
import array,math,json,subprocess,sys,wave
from pathlib import Path
root=Path(__file__).resolve().parents[2]
dest=Path(sys.argv[1])
def rms(a):return math.sqrt(sum(x*x for x in a)/len(a))
sr=44100
noise=array.array('h',subprocess.check_output(['ffmpeg','-v','error','-threads','1','-ss','16','-i',str(root/'Art/Audio/RideE235.ogg'),'-t','4','-ac','1','-ar',str(sr),'-f','s16le','-']))
levels={}
for opt in 'ABCD':
    with wave.open(str(dest/(opt+'.wav')),'rb') as w:
        speech=array.array('h',w.readframes(w.getnframes()))[::2]
    dry=[0]*len(noise)
    dry[sr//2:sr//2+len(speech)]=speech
    wet=[v*(.175 if opt=="D" else .52)*min(1,i/2205,(len(noise)-i)/2205) for i,v in enumerate(noise)]
    mix=array.array('h',[int(.85*(s+n)) for s,n in zip(dry,wet)])
    active=[i for i in range(0,len(dry)-882,882) if rms(dry[i:i+882])>350]
    def level(a):return rms([x for i in active for x in a[i:i+882]])
    levels[opt]=dict(peak_dbfs=round(20*math.log10(max(map(abs,mix))/32768),2),
        active_snr_db=round(20*math.log10(level(dry)/level(wet)),2),duration_s=round(len(speech)/sr,3))
    with wave.open(str(dest/(opt+'_rail.wav')),'wb') as w:
        w.setparams((1,2,sr,0,'NONE','not compressed'))
        w.writeframes(mix.tobytes())
(dest/'mix.json').write_text(json.dumps(levels,indent=2)+'\n')
print(levels)
