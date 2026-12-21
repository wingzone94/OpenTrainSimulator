"""Create short original door one-shots and phase-continuous dual-reed horn loops.
Run before OTGenerateAssets -OTArt -OTAudio -OTAudioPrefix=FleetFX.
All envelope and timbre choices are design values, not recorded frequencies.
"""
from pathlib import Path
import hashlib, json, shutil, subprocess, wave
import numpy as np

ART=Path(__file__).resolve().parents[2]/'Art'
SR=44100
# first partial, second partial, reed buzz, air noise, tremolo
HORNS={'West':(307,389,.38,.12,7),'WestEM':(392,493,.18,.035,5),
       'East':(370,466,.14,.047,6),'Central':(330,440,.27,.076,8),
       'Tokyu':(427,523,.19,.061,7),'Sotetsu':(355,473,.21,.068,4),
       'Metro':(391,494,.34,.155,8),'Ltd':(278,349,.47,.113,9),
       'High':(438,584,.43,.151,4),'Keikyu':(415,554,.22,.059,6),
       'Suburban':(311,392,.46,.194,6)}
# duration, air, motor, whine, terminal stop, double leaf offset
DOORS={'Jnr':(1.49,.47,.04,272,99,.062),'Steel':(1.37,.334,.09,332,134,.039),
       'Early':(1.41,.215,.146,406,154,.056),'East':(1.27,.084,.244,611,183,.026),
       'West':(1.34,.126,.208,489,175,.04),'Metro':(1.17,.086,.205,577,203,.027),
       'Hinged':(1.61,.233,.144,309,116,.012),'Express':(1.32,.172,.191,374,160,.015)}

def texture(n,lo,hi,rng):
    f=np.fft.rfftfreq(n,1/SR)
    env=(1-np.exp(-np.minimum(80,(f/lo)**4)))*np.exp(-np.minimum(80,(f/hi)**4))
    r=np.fft.irfft((rng.standard_normal(len(f))+1j*rng.standard_normal(len(f)))*env,n)
    return r/np.std(r)

def horn(key):
    # All fundamental, sideband and reed components have integral periods.
    a,b,timbre,air,vib=HORNS[key]
    t=np.arange(SR*2)/SR
    rng=np.random.default_rng(134591+a+b)
    def reed(f,k):
        p=2*np.pi*f*t+timbre*.19*np.sin(2*np.pi*(vib+k)*t)
        return (np.sin(p)+timbre*np.sin(p*2)+.63*timbre*np.sin(p*3+.31)
                +timbre**2*(.69*np.sin(p*5)+.4*np.sin(p*7+.51)))*(1+.032*np.sin(2*np.pi*(vib-k)*t))
    x=reed(a,1)+.77*reed(b,-1)+air*texture(len(t),470,5210,rng)
    return np.stack([x+.087*np.roll(x,387),np.roll(x,6)+.118*np.roll(x,441)],axis=1)

def door(key,closing):
    travel,gas,coil,hz,stop,offset=DOORS[key]
    rng=np.random.default_rng(22612+stop+1000*closing)
    end=travel+(.074 if closing else 0.)
    t=np.arange(int((end+.51)*SR))/SR
    def env(at,attack,tail):
        u=np.maximum(0,t-at)
        return -np.expm1(-u/attack)*np.exp(-u/tail)
    def sound(lo,hi):return texture(len(t),lo,hi,rng)
    def hit(at,w):
        u=np.maximum(t-at,0.)
        return (env(at,.001,.075)*(.91*np.sin(2*np.pi*w*u)+.47*np.sin(2*np.pi*w*2.36*u))+
                .37*env(at,.0007,.024)*sound(390,2880))
    u=np.clip((t-.087)/(end-.087),0,1)
    speed=np.minimum(np.minimum(u*5,(1-u)*4.7),1)
    phase=np.cumsum((.62+speed*.38-.19*closing*u)*(1+.016*np.sin(t*59)))*(2*np.pi*hz/SR)
    motor=coil*speed*(np.sin(phase)+.46*np.sin(2*phase)+.241*np.sin(3*phase))
    slide=.23*speed**.5*sound(72,660)*(.89+.15*np.cos(phase*.038))
    jet=gas*((1.21 if closing else .94)*env(.044,.021,.366)+.54*env(end,.011,.14))*sound(630,5510)
    panel=.42*hit(.025,stop*1.39)+.35*hit(.11,stop*.87)
    panel+=(1.08 if closing else .76)*hit(end,stop)
    panel+=.55*hit(end+offset,stop*1.08)+.362*hit(end+.122,stop*2.23)
    x=motor+slide+jet+panel
    stereo=np.stack([x+.114*np.roll(x,438),.93*np.roll(x,21)+.125*np.roll(x,735)],axis=1)
    stereo*=np.clip(np.minimum(t*80,(t[-1]-t)*19),0,1)[:,None]
    return stereo

def make():
    stage=ART/'Staging'
    stage.mkdir(exist_ok=True)
    report={}
    def save(suffix,x,loop=False):
        stem='FleetFX'+suffix
        assert np.isfinite(x).all()
        x=x-np.mean(x,axis=0)
        x=np.tanh(x*(.45 if loop else .56))
        x*= (.62 if loop else .68)/abs(x).max()
        raw=np.rint(x*32767).astype('<i2')
        wav=stage/(stem+'.wav')
        with wave.open(str(wav),'wb') as f:
            f.setparams((2,2,SR,len(x),'NONE','PCM'))
            f.writeframes(raw.tobytes())
        ogg=ART/'Audio'/(stem+'.ogg')
        def ff(*args):
            return subprocess.check_output([shutil.which('ffmpeg'),'-nostdin','-v','error','-threads','1',*args])
        ff('-y','-i',str(wav),'-strict','experimental','-threads','1','-flags:a','+bitexact','-fflags','+bitexact',
           '-c:a','vorbis','-q:a','6',str(ogg))
        check=np.frombuffer(ff('-i',str(ogg),'-f','f32le','-'),'<f4').reshape(-1,2)
        rms=float(np.sqrt(np.mean(check**2)))
        peak=float(abs(check).max())
        jump=float(abs(x[0]-x[-1]).max())
        assert abs(len(check)-len(x))<4096 and .01<rms<.4 and .32<peak<.96,(stem,rms,peak)
        assert jump<(.21 if loop else .004) and (loop or np.std(check[-512:])<.01),(stem,jump)
        report[stem]=dict(sha256=hashlib.sha256(wav.read_bytes()).hexdigest(),ogg=hashlib.sha256(ogg.read_bytes()).hexdigest(),
                          loop=loop,rms=rms,peak=peak,jump=jump)
        print(stem,round(peak,3),round(rms,3),round(jump,3),flush=True)
    for k in HORNS:save('Horn'+k,horn(k),True)
    for k in DOORS:
        for closing in (0,1):save(('OnceShut' if closing else 'OnceOpen')+k,door(k,closing))
    (stage/'stock-fx.json').write_text(json.dumps(report,indent=2)+'\n')

if __name__=='__main__':make()
