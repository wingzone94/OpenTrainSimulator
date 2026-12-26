"""Create short original door one-shots and phase-continuous dual-reed horn loops.
Run before OTGenerateAssets -OTArt -OTAudio -OTAudioPrefix=FleetFX.
All envelope and timbre choices are design values, not recorded frequencies.
"""
from pathlib import Path
import hashlib, json, shutil, subprocess, sys, wave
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
# The leaves take the same time on screen: FleetView.cpp, DoorPosition.
OPENS,SHUTS=2.1,2.0
# Mechanism: air = blast, release, motor = servo level and pitch, roll = runner
# noise, body = pitch of the panel, ring = how long bare metal sings, soft =
# rubber against steel, apart = seconds between the leaves, cars felt to follow.
# Listened to by a third party: the E235-1000 (electric, no air at all, motor
# then a soft double thud) and the 115 (air blast, then a heavy metal slam).
# Every other family is placed between these two by its kind of door engine.
DOORS={'Jnr':dict(air=1.,exhaust=.8,motor=0,hz=0,roll=.34,body=92,ring=1.,soft=.1,apart=.071),
       'Steel':dict(air=.78,exhaust=.62,motor=0,hz=0,roll=.27,body=121,ring=.66,soft=.3,apart=.052),
       'Early':dict(air=.34,exhaust=.30,motor=.07,hz=382,roll=.2,body=138,ring=.36,soft=.55,apart=.044),
       'East':dict(air=0,exhaust=0,motor=.27,hz=468,roll=.11,body=104,ring=.10,soft=1.,apart=.118),
       'West':dict(air=.52,exhaust=.44,motor=0,hz=0,roll=.2,body=128,ring=.28,soft=.72,apart=.036),
       'Metro':dict(air=0,exhaust=0,motor=.2,hz=545,roll=.14,body=117,ring=.16,soft=.9,apart=.063),
       'Hinged':dict(air=.7,exhaust=.55,motor=0,hz=0,roll=.09,body=79,ring=.42,soft=.6,apart=0),
       'Express':dict(air=.40,exhaust=.36,motor=.05,hz=341,roll=.12,body=88,ring=.2,soft=.85,apart=0)}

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
    P=DOORS[key]
    rng=np.random.default_rng(90211+sum(map(ord,key))+1000*closing)
    start=.13;end=SHUTS if closing else OPENS
    t=np.arange(int((end+.9)*SR))/SR
    def noise(lo,hi):return texture(len(t),lo,hi,rng)
    def env(at,attack,tail):
        u=np.maximum(0,t-at)
        return -np.expm1(-u/attack)*np.exp(-u/tail)
    def slam(at,gain):
        # Panel modes for bare metal, a short low push for a rubber edge.
        u=np.maximum(t-at,0.);on=t>=at;x=np.zeros(len(t))
        for ratio,g,d in ((1,1,.10),(1.52,.72,.085),(2.41,.6,.07),(4.13,.46,.055),(6.7,.33,.042),(10.3,.24,.03),(16.1,.15,.02)):
            bright=1 if ratio<2 else P['ring']**.6
            x+=g*bright*np.sin(2*np.pi*P['body']*ratio*u*(1+.004*ratio))*np.exp(-u/(d*(.42+.9*P['ring'])))
        x+=(1-.72*P['soft'])*.85*np.exp(-u/.009)*noise(900,6200)
        x+=P['soft']*.9*np.sin(2*np.pi*61*u)*np.exp(-u/.05)
        return gain*on*np.minimum(1,u/.0008)*x
    # Speed of the leaves: quick away, easing in before the stop.
    u=np.clip((t-start)/(end-start),0,1)
    ease=np.minimum(np.minimum(u*7,(1-u)*(3.2 if closing else 4.2)+.10),1)*(u>0)*(u<1)
    x=np.zeros(len(t))
    # Relay in the lintel, the first thing to be heard on every type.
    x+=.10*env(.02,.0004,.006)*noise(1500,7000)
    if P['air']:
        blast=env(.045,.012,.16)+.42*env(.10,.05,.55)
        x+=.62*P['air']*blast*noise(1100,8200)+.20*P['air']*env(.045,.02,.22)*noise(260,900)
        x+=.46*P['exhaust']*(env(end+.03,.010,.13)+.35*env(end+.09,.03,.26))*noise(1700,9000)
    if P['motor']:
        # Servo: runs up, holds, brakes. Gear mesh rides on it; no tremolo.
        run=np.minimum(np.minimum(u*6,(1-u)*3.4),1)
        hz=P['hz']*(.42+.58*run)*(1-.05*closing)
        ph=2*np.pi*np.cumsum(hz)/SR
        x+=P['motor']*run**.7*(np.sin(ph)+.52*np.sin(2*ph+.4)+.30*np.sin(3.02*ph)+.17*np.sin(5.1*ph)
                               +.16*np.sin(11*ph))*(1+.05*noise(6,40))
        x+=.13*P['motor']*run*noise(1800,5200)
    # Hangers roll over the joints of the runner.
    bumps=np.zeros(len(t))
    for k in np.sort(rng.uniform(start+.1,end-.1,9)):bumps+=env(k,.002,.03)*rng.uniform(.4,1)
    x+=P['roll']*ease*(noise(70,520)*(.8+.5*bumps)+P['ring']*.45*bumps*noise(700,3600))
    if P['ring']>.3:x+=.16*P['ring']*ease**2*noise(300,2300)*(.6+.4*np.sin(2*np.pi*23*t))
    hard=(1.15 if closing else .8)*(1.1-.35*P['soft'])
    x+=slam(end,hard)
    if P['apart']:x+=slam(end+P['apart'],hard*.62)
    # A whole side of doors: the next ones land a little later and farther.
    for late,g in ((.031,.30),(.084,.21),(.147,.12)):x+=slam(end+late,hard*g)
    if closing and P['ring']>.3:x+=.10*P['ring']*env(end+.04,.004,.18)*noise(1800,5200)*np.sin(2*np.pi*31*t)
    stereo=np.stack([x+.114*np.roll(x,438),.95*np.roll(x,17)+.125*np.roll(x,735)],axis=1)
    stereo*=np.clip(np.minimum(t*200,(t[-1]-t)*12),0,1)[:,None]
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
    if '--doors' not in sys.argv:
        for k in HORNS:save('Horn'+k,horn(k),True)
    for k in DOORS:
        for closing in (0,1):save(('OnceShut' if closing else 'OnceOpen')+k,door(k,closing))
    book=stage/'stock-fx.json'
    if '--doors' in sys.argv and book.exists():report={**json.loads(book.read_text()),**report}
    book.write_text(json.dumps(report,indent=2)+'\n')

if __name__=='__main__':make()
