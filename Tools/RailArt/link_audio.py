"""Original stereo coupling effects. No samples, no runtime synthesis.
python3 Tools/RailArt/link_audio.py --root Art
OTGenerateAssets -OTArt -OTAudio -OTAudioPrefix=OnceLink_
"""
import argparse, hashlib, json, shutil, subprocess, wave
from pathlib import Path
import numpy as np

RATE=44100
# Frame and body modes, damping, latch time, reservoir colour, slack.
# Sound-design values in Hz / seconds. These aren't vehicle measurements.
SPECS={
    'U113': ((73,143,322,691,1517),.155,.106,1980,.178),
    'U115': ((88,183,417,784,1804),.129,.079,2540,.138),
    'U227': ((107,251,537,1147,2193),.081,.053,3710,.090),
    'G313': ((96,213,473,872,1841),.093,.062,3210,.119),
    'G211': ((81,168,346,728,1483),.141,.094,2270,.160),
}
UNO=('U113','U115','U227')
PAIRS=[(m,w) for m in UNO for w in UNO]+[('G313','G211'),('G211','G313')]
def stem(m,w,hard):
    return 'OnceLink_'+m+'_'+w+('_Hard' if hard else '_Lock')

def synth(m,w,hard):
    # Separate waves travel through the two frames. Left and right are
    # reflections, with the primary impact deliberately centred for mono.
    seed=int.from_bytes(hashlib.sha256(stem(m,w,hard).encode()).digest()[:8],'little')
    rng=np.random.default_rng(seed)
    n=int(1.36*RATE)
    t=np.arange(n)/RATE
    hz=np.fft.rfftfreq(n,1./RATE)
    def air(lo,hi):
        gain=np.exp(-np.minimum(80,(hz/hi)**4))*(1-np.exp(-np.minimum(80,(hz/lo)**4)))
        a=np.fft.irfft((rng.standard_normal(len(hz))+1j*rng.standard_normal(len(hz)))*gain,n)
        return a/np.std(a)
    def env(start,decay,attack=.0007):
        u=np.maximum(0,t-start)
        return -np.expm1(-u/attack)*np.exp(-u/decay)
    def strike(profile,at,weight,length):
        modes,damp,*_=SPECS[profile]
        x=np.zeros(n)
        for i,(f,g) in enumerate(zip(modes,(.98,.85,.58,.34,.17))):
            # Small pairs of resonances, shortening towards the high end.
            u=t-at
            ph=2*np.pi*f*u
            ring=np.sin(ph)+.38*np.sin(ph*(1.017+.011*i))
            x+=g*ring*env(at,damp*length/(1+.23*i),.0012/(i+1))
        x+=.43*air(140,1010)*env(at,.036*length)+.29*air(1600,8250)*env(at,.010)
        return x*weight
    def delay(x,seconds):
        k=round(seconds*RATE)
        return np.r_[np.zeros(k),x[:-k]]
    a,b=SPECS[m],SPECS[w]
    head=.014
    mobile=strike(m,head,.79,1.1 if hard else .89)
    parked=strike(w,head+.011+.08*b[2],.66,1.27 if hard else .94)
    # The moving draft gear compresses, then the waiting car takes up slack.
    mobile+=.34*env(head+.024,.113,.009)*air(43,148)
    parked+=strike(w,head+a[4]+.24*b[4],.34 if hard else .17,.84)
    if hard:
        # Rebound: deliberately no latch or pressure seal.
        mobile+=strike(m,head+.122+.21*b[4],.43,1.08)
        parked+=.49*env(.049,.188,.028)*air(280,1400)
        mobile+=.27*env(.158,.132,.022)*air(42,230)
    else:
        lock=head+b[2]+.28*a[2]
        parked+=strike(w,lock,.47,.45)
        parked+=.56*env(lock,.021)*air(940,b[3]+1840)
        mobile+=strike(m,lock+.51*a[2],.21,.39)
        # Soft air equalisation, plus the last underframe shudder.
        start=lock+.069+.44*b[2]
        parked+=.21*env(start,.161+.50*b[4],.026)*air(640,b[3]+1390)
        mobile+=.132*env(start+.037,.195,.038)*air(365,a[3])
        mobile+=strike(m,start+.075+a[4],.09,.54)
    mono=mobile+parked
    lr=np.stack((mobile+.88*parked,.88*mobile+parked),axis=1)
    for i,dt in enumerate((.0174,.0231)):
        lr[:,i]+=.14*delay(mono,dt)+.072*delay(mono,.04+dt)+.037*delay(mono,.075+dt*2)
    lr-=lr.mean(axis=0)
    lr*=np.clip(np.minimum((t-.008)*200,(n/RATE-t)*15),0,1)[:,None]
    lr=np.tanh(lr*.37)
    lr*= (.78 if hard else .73)/abs(lr).max()
    return np.rint(lr*32767).astype('<i2')

def write(root,group):
    stage=root/'Staging'
    audio=root/'Audio'
    for d in (stage,audio):d.mkdir(parents=True,exist_ok=True)
    report={}
    for m,w in PAIRS:
        if group!='all' and (group=='uno')!=(m in UNO):continue
        for hard in (False,True):
            key=stem(m,w,hard)
            raw=synth(m,w,hard)
            wav=stage/(key+'.wav')
            with wave.open(str(wav),'wb') as f:
                f.setparams((2,2,RATE,0,'NONE','PCM'))
                f.writeframes(raw.tobytes())
            ogg=audio/(key+'.ogg')
            def call(*args):
                return subprocess.check_output([shutil.which('ffmpeg'),'-nostdin','-v','error','-threads','1',*args])
            call('-y','-i',str(wav),'-strict','experimental','-threads','1','-flags:a','+bitexact',
                 '-fflags','+bitexact','-c:a','vorbis','-q:a','6',str(ogg))
            x=np.frombuffer(call('-i',str(ogg),'-f','f32le','-'),'<f4').reshape(-1,2)
            peak=float(abs(x).max())
            rms=float(np.sqrt(np.mean(x*x)))
            assert abs(len(x)-len(raw))<4096 and .46<peak<.99 and .018<rms<.32,(key,peak,rms)
            assert np.std(x[-880:])<.003 and np.corrcoef(x.T)[0,1]>.6,key
            report[key]=dict(wav=hashlib.sha256(wav.read_bytes()).hexdigest(),
                ogg=hashlib.sha256(ogg.read_bytes()).hexdigest(),peak=peak,rms=rms)
            print(key,round(peak,4),round(rms,4),flush=True)
    (stage/('link-'+group+'.json')).write_text(json.dumps(report,indent=2)+'\n')

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[2]/'Art')
    p.add_argument('--group',choices=['uno','gotemba','all'],default='all')
    args=p.parse_args()
    write(args.root,args.group)
