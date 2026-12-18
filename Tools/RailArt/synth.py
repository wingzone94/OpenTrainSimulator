"""Original stereo railway layers. Deterministic, no recordings or sample packs.
The UE4 SoundWave importer takes PCM. Vorbis files are for separate audition.
"""
import json,subprocess,shutil,wave
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[2]/'Art'
staging=root/'Staging';preview=root/'Audio'
for path in [staging,preview]:path.mkdir(parents=True,exist_ok=True)
rate=44100
rng=np.random.default_rng(427231)
ffmpeg=shutil.which('ffmpeg') or '/usr/local/bin/ffmpeg'
layers={};metrics={}
def export(name,signal,level=.74,stage=True):
    left,right=signal
    vals=np.stack([left,right],axis=1)
    vals-=np.mean(vals,axis=0);vals=vals/np.max(abs(vals))*level
    assert np.all(np.isfinite(vals)) and np.max(abs(vals))<.995
    data=(vals*32767).round().astype('<i2')
    wav=(staging if stage else preview)/(name+'.wav')
    with wave.open(str(wav),'wb') as w:
        w.setparams((2,2,rate,len(vals),'NONE','PCM'))
        w.writeframes(data.tobytes())
    subprocess.run([ffmpeg,'-y','-v','error','-nostdin','-i',str(wav),'-strict','experimental','-c:a','vorbis',
        '-q:a','5',str(preview/(name+'.ogg'))],check=True)
    if not stage:wav.unlink()
    metrics[name]={'seconds':len(vals)/rate,'peak':float(np.max(abs(vals))),
                   'rms':float(np.mean(vals**2)**.5),'seamDelta':float(np.max(abs(vals[0]-vals[-1])))}
    layers[name]=vals
def reset(seconds):
    global dur,n,t,f
    dur=seconds;n=round(rate*seconds);t=np.arange(n)/rate;f=np.fft.rfftfreq(n,1./rate)
def noise(low,high):
    spec=(rng.standard_normal(f.shape)+1j*rng.standard_normal(f.shape))
    spec*=np.exp(-np.minimum((f/high)**3,80))*(1-np.exp(-np.minimum((f/low)**3,80)))
    a=np.fft.irfft(spec,n)
    return a/np.std(a)
def tone(hz,phase=0.,fm=0.):
    return np.sin((2*np.pi*round(hz*dur)/dur)*t+phase+fm)
def stereo(x,l=.125,delay=.004):
    d=round(delay*rate)
    return x+l*np.roll(x,d),x*.79+.21*np.roll(x,31)+l*np.roll(x,-d)
def impulse(pos,width):
    return np.exp(-((t-pos+dur/2)%dur-dur/2)**2/(width*width))
reset(4)
for name,hz,harm in [('113',114.,[(1,.52),(2,.43),(3,.245),(4,.18),(6,.119),(9,.044)]),
                     ('E217',158.,[(1,.46),(2,.17),(3,.26),(4,.131),(7,.076),(12,.039)]),
                     ('E235',134.,[(1,.294),(2,.24),(4,.109),(5,.124),(8,.042),(13,.052)])]:
    beat=tone(6.12)*.174+tone(1.25)*.303
    core=sum(gain*tone(hz*i,i*.67,beat*i) for i,gain in harm)
    if name=='113':core+=.18*tone(58,1,beat)+.14*noise(83,315)
    if name=='E217':
        core+=tone(691,0,beat*4)*(.11+.076*tone(3))+.06*tone(849,.4,beat*4)
        core+=noise(196,499)*.075
    if name=='E235':core+=tone(1188,1,beat*3)*.052+noise(174,938)*.107
    export('Run'+name,stereo(core*(.79+.09*tone(6)+.036*tone(23))+.188*noise(42,157)),.63)
# Periodic wheel/rail noise, 4 rail joints per loop, 2.1 m axle pitch at 25 m/s.
hiss=noise(426,2194);rolling=noise(34,153)*.48+noise(180,529)*.19+hiss*.066
rolling*=.856+.148*tone(8.75)+.076*tone(16.5)+.067*tone(3.25)
for i in range(4):
    for offset,amp in [(0,1),(.084,.864),(.55,.41),(.634,.36)]:
        start=i+.04+offset
        dt=(t-start)%dur
        rolling+=amp*(noise(124,1882)*.481*impulse(start,.009)+np.exp(-dt*32)*(
            .973*np.sin(2*np.pi*71*dt)+.511*np.sin(2*np.pi*284*dt)+.149*np.sin(2*np.pi*493*dt)))
export('Wheel',stereo(rolling,.147,.006))
export('Air',stereo(.65*noise(29,119)+.49*noise(156,546)+.103*noise(570,2481),.37,.011),.602)
export('Idle',stereo(.38*noise(62,176)+.124*tone(59)+.052*tone(119)+.093*noise(260,921),.229),.42)
brake=noise(239,1668)*.267+noise(1369,4119)*.082+tone(861,0,.105*tone(4))*(.064+.069*tone(5))+.175*noise(59,174)
export('Brake',stereo(brake),.612)
patter=noise(233,3124)*.201+noise(49,437)*.22
for k in range(118):
    start=rng.uniform(0,4);i=int(start*rate);d=min(n-i,319)
    patter[i:i+d]+=rng.uniform(.061,.5)*np.exp(-np.arange(d)/53)*np.sin(np.arange(d)*rng.uniform(.15,.4))
export('Rain',stereo(patter,.35,.023),.535)
reset(2)
# Passing bogies and car gaps. A right-biased stereo field for oncoming traffic.
for j,name in enumerate(['Dc','Induction','Modern','Express']):
    low=noise(29,161);mid=noise(117,751);high=noise(593,3187)
    flow=low*.443+mid*.316+high*.169+tone(183+j*40,.38,.438*tone(4))*.166
    flow+=tone([334,653,879,492][j],0,.97*tone(12))*.071
    for i in range(4):
        flow+=(.395*mid+.399*low+.281*high)*impulse(i*.5+.045,.052)
        for offset in [.076,.128,.391,.443]:
            flow+=(low*.72+high*.334+.375*tone(191))*impulse(i*.5+offset,.015)
    export('Pass'+name,(np.roll(flow,21)*.61+.101*low,flow+.147*high))
reset(1.65)
for closing in (False,True):
    air=noise(427,3891);hum=noise(163,424)
    valve=.22*impulse(.157,.112)*air
    gate=np.clip((t-.118)*12,0,1)*np.clip((1.211-t)*13,0,1)
    slide=gate*(.166*hum+.059*tone(266,0,8*t*t)+.068*air)
    slam=(.751*hum+.514*tone(92)+.149*air)*(impulse(1.207,.037)+.49*impulse(1.283,.041))
    fx=slide+valve+slam*(1 if closing else .57)
    if closing:fx+=.112*impulse(.071,.061)*tone(774)+.131*impulse(.313,.081)*tone(616)
    fx[:487]*=np.linspace(0,1,487);fx[-501:]*=np.linspace(1,0,501)
    export('OnceClose' if closing else 'OnceOpen',stereo(fx),.735)
reset(15.)
# Isolated listening demo based on the very same layers. Not a captured gameplay trace.
vel=np.clip((t-1)/8,0,1)*24
def resample(name,pitch):
    a=layers[name];u=np.cumsum(np.broadcast_to(pitch,t.shape))%len(a)
    i=np.floor(u).astype(int);r=(u-i)[:,None]
    return (1-r)*a[i]+r*a[(i+1)%len(a)]
def gain(x):return np.array(x)[:,None]
demo=resample('Idle',1)*.15
demo[:len(layers['OnceClose'])]+=.47*layers['OnceClose']
demo+=gain(np.minimum(vel/4,1)*.292)*resample('RunE217',.345+vel/24)
demo+=gain(np.sqrt(vel/25)*.612)*resample('Wheel',np.maximum(.227,vel/25))
q=11-t
demo+=gain(.993/(1+(np.maximum(0,abs(q)-1.55)*2.4)**2))*resample('PassModern',1.087+.141*np.tanh(1.9*q))
demo+=gain(.28*np.exp(-((t-9.6)/.32)**2))*resample('Air',.914)
demo*=gain(np.clip(t*9,0,1)*np.clip((15-t)*1.5,0,1))
export('Preview',[demo[:,0],demo[:,1]],.803,False)
(preview/'levels.json').write_text(json.dumps(metrics,indent=2)+'\n')
print('Original synthesis, 44100 Hz PCM stereo. Layers',len(layers)-1,'and one audition mix.')

