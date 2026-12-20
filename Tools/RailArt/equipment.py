"""Author short original stereo inserts for Beta 3. No sampled recordings.
The WAV is imported as USoundWave, the OGG copy is for individual audition.
"""
from pathlib import Path
import wave,hashlib,json,shutil,subprocess
import numpy as np

base=Path(__file__).resolve().parents[2]/'Art'
staging=base/'Staging'
bank=base/'Audio'
rate=44100
rng=np.random.default_rng(246001023)
metrics={}
def duration(seconds):
    global n,t,f
    n=int(round(rate*seconds))
    t=np.arange(n)/rate
    f=np.fft.rfftfreq(n,1/rate)
def tone(hz,phase=0.):
    return np.sin(2*np.pi*round(hz*n/rate)*rate/n*t+phase)
def band(lo,hi):
    spec=(rng.standard_normal(len(f))+1j*rng.standard_normal(len(f)))
    spec*=np.exp(-np.minimum((f/hi)**4,80))*(1-np.exp(-np.minimum((f/lo)**4,80)))
    z=np.fft.irfft(spec,n)
    return z/np.std(z)
def impact(start,attack,tail):
    dt=np.maximum(0,t-start)
    return (1-np.exp(-dt/attack))*np.exp(-dt/tail)
def export(name,s,peak,loop):
    name='Mech'+name
    stereo=np.stack([s,s*.73+.27*np.roll(s,29)],axis=-1)
    # Short, frequency-dependent reflections from cab glass and the bulkhead.
    for chan,delay,gain in ((0,371,.142),(1,512,.133),(0,1401,.046),(1,1360,.057)):
        stereo[:,chan]+=np.roll(s,delay)*gain
    stereo-=np.mean(stereo,axis=0)
    if not loop:
        stereo*=np.clip(np.minimum(t,n/rate-t)*33.,0,1)[:,None]
    stereo*=peak/np.max(abs(stereo))
    assert np.isfinite(stereo).all() and abs(stereo).max()<.98
    raw=(32767*stereo).round().astype('<i2')
    file=staging/(name+'.wav')
    with wave.open(str(file),'wb') as w:
        w.setparams((2,2,rate,0,'NONE','PCM'))
        w.writeframes(raw.tobytes())
    ogg=bank/(name+'.ogg')
    subprocess.run([shutil.which('ffmpeg'),'-v','error','-nostdin','-y','-i',str(file),
        '-strict','experimental','-threads','1','-c:a','vorbis','-q:a','5',str(ogg)],check=True)
    check=subprocess.run([shutil.which('ffmpeg'),'-v','error','-nostdin','-threads','1','-i',str(ogg),
        '-ac','2','-ar',str(rate),'-f','s16le','-'],capture_output=True,check=True)
    delta=len(check.stdout)//4-n
    assert abs(delta)<=4096,(name,delta)
    rms=float(np.sqrt(np.mean(stereo**2)))
    seam=float(np.max(abs(stereo[0]-stereo[-1])))
    assert .018<rms<.32 and seam<.062,(name,rms,seam)
    metrics[name]=dict(stereo=True,rate=rate,seconds=n/rate,peak=peak,rms=rms,seam=seam,loop=loop,
        wav=hashlib.sha256(file.read_bytes()).hexdigest(),ogg=hashlib.sha256(ogg.read_bytes()).hexdigest())
    print(name,round(n/rate,3),round(rms,3),round(seam,4),flush=True)
def create():
    for dest in (staging,bank):dest.mkdir(exist_ok=True)
    # One wheel flange and a short rail ring. Separate axles are timed
    # by distance travelled in the simulator, independent of clip rate.
    duration(.62)
    low=band(42,333)
    rail=band(687,4300)
    ring=.88*tone(94)+.67*tone(193,.4)+.35*tone(463,.12)+.15*tone(941)
    strike=impact(.015,.0013,.057)*(.53*low+ring)+.32*impact(.018,.0006,.017)*rail
    strike+=.21*impact(.056,.003,.096)*(tone(74,.68)+low)
    export('OncePoint',strike,.84,False)
    duration(1.23)
    jet=band(333,5850)
    brake=impact(.022,.0024,.057)*band(75,691)+.58*jet*impact(.027,.032,.251)
    brake+=.214*impact(.31,.018,.088)*(jet+tone(261))
    export('OnceRelease',brake,.656,False)
    duration(3.5)
    rotor=tone(25.143, .087*tone(.5714))
    pump=.54*rotor+tone(50.286,.21*rotor)+.54*tone(100.57)+.33*tone(150.86,.22*rotor)
    pump+=.225*band(51,210)+.164*band(175,876)*(.7+.3*rotor)
    export('Pump',pump,.53,True)
    duration(4.)
    # Tunnel pressure bed and back-wall echo, not a copy of the source wheel loop.
    flow=.63*band(34,128)+.57*band(72,276)+.14*band(242,983)
    echo=flow+.42*np.roll(flow,1597)+.16*np.roll(flow,3024)
    export('Tunnel',echo*(1+.084*tone(3.25)+.085*tone(.75)),.69,True)
    duration(4.)
    play=.45+.32*tone(.75,.29*tone(1.5))+.18*tone(2.75,.23)
    waver=.79*tone(3.5)+.92*tone(.75)
    flange=play*(.72*tone(725.25,waver)+.31*tone(1450.5,2*waver)+.267*band(583,2210))
    flange+=.46*band(150,789)+.11*tone(1047.5,waver)
    export('Flange',flange,.51,True)
    (bank/'equipment.json').write_text(json.dumps(metrics,indent=2)+'\n')
if __name__=='__main__':create()
