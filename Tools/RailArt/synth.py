"""Original stereo railway layers. Deterministic, no recordings or sample packs.
The UE4 SoundWave importer takes PCM. Vorbis files are for separate audition.
"""
import json,subprocess,shutil,wave,tempfile,io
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
# One rotor order follows the wheel rate times the transmission ratio.
# Partial levels and sidebands are estimates. The recorded sources are never
# ingested here. Quantizing to a DFT bin makes the angles wrap at four seconds.
series=('113','E217','E235')
ratios=(82/17,6.06,99/14)
orders=(((1,.31),(2,.49),(3,.265),(4,.17),(6,.174),(12,.05)),
        ((1,.17),(2,.317),(4,.376),(6,.181),(8,.094),(12,.109)),
        ((1,.118),(2,.426),(4,.31),(6,.157),(8,.169),(16,.084)))
wheel_radius=.43
def rotor(j,speed):
    shaft=ratios[j]*speed/(np.pi*2*wheel_radius)
    mod=.097*tone(1.25)+.029*tone(speed/(np.pi*2*wheel_radius))+.069*tone(.75,.6)
    response=0
    for k,amp in orders[j]:
        response+=amp*(tone(shaft*k,k*.716,mod*k)+.23*tone(shaft*k+.51,k*.338,mod*k*.72))
    tooth=(82,97,99)[j]*speed/(np.pi*2*wheel_radius)
    response+=.126*tone(tooth,1.2,mod*3)+.041*tone(2*tooth,1.34,mod*7)
    response+=.052*tone(tooth-shaft,.33,mod)+.057*tone(tooth+shaft,.7,mod)
    return response*(.89+.077*tone(1.75)+.034*tone(9.25))+.131*noise(63,319)
for j,name in enumerate(series):
    export('Run'+name,stereo(rotor(j,18.)),.685)
    export('Crawl'+name,stereo(rotor(j,5.)),.619)
    if not j:
        drive=.387*noise(130,636)+.123*noise(381,1463)+.327*tone(177,0,.63*tone(3.25))
        drive+=.209*tone(353.5,.3,.5*tone(5))+.093*tone(709,.25,.8*tone(3.25))
    else:
        # Audible switching tones have their own pitch law. They recede at
        # cruise and reappear under regenerative braking.
        centre,modHz,spread=(732.,42.,1.15) if j==1 else (1527.,83.,.77)
        fm=spread*tone(modHz,.53,.39*tone(1.25))+.18*tone(12.75)
        drive=.448*tone(centre,.52,fm)+.169*tone(centre*2,.1,fm*2)
        drive+=.215*tone(centre*.5,.45,fm*.67)+.17*noise(121,776)+.064*noise(470,1975)
        drive*=.85+.083*tone(7.75)+.056*tone(3.25)
    export('Drive'+name,stereo(drive,.136,.0023),.624 if j==0 else .577)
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
demo+=gain(np.minimum(vel/4,1)*.292)*resample('RunE217',np.maximum(.225,vel/18))
demo+=gain(np.sqrt(vel/25)*.612)*resample('Wheel',np.maximum(.227,vel/25))
q=11-t
demo+=gain(.993/(1+(np.maximum(0,abs(q)-1.55)*2.4)**2))*resample('PassModern',1.087+.141*np.tanh(1.9*q))
demo+=gain(.28*np.exp(-((t-9.6)/.32)**2))*resample('Air',.914)
demo*=gain(np.clip(t*9,0,1)*np.clip((15-t)*1.5,0,1))
export('Preview',[demo[:,0],demo[:,1]],.803,False)
# Generate comparison clips from the C++ mix, keeping all demonstration
# files outside the UE import path. Playback is always user initiated.
with tempfile.TemporaryDirectory() as tmp:
    program=str(Path(tmp)/'audition')
    subprocess.run(['c++','-std=c++17','-O1',str(Path(__file__).with_name('audition.cpp')),'-o',program],check=True)
    controls=np.loadtxt(io.BytesIO(subprocess.check_output([program])))
reset(52)
for j,name in enumerate(series):
    rows=controls[controls[:,0]==j]
    def curve(k):return np.interp(t,rows[:,1],rows[:,k])
    speed=curve(2);motion=np.minimum(speed/1.2,1)
    running=speed/25.
    mix=resample('Idle',.976)*.092
    for k,bank in [(4,'Run'),(6,'Crawl'),(8,'Drive')]:
        mix+=gain(curve(k))*resample(bank+name,curve(k+1))
    mix+=gain(motion*(.069+.421*np.sqrt(running))*.68)*resample('Wheel',np.maximum(.225,running))
    mix+=gain(.217*running**2*.68)*resample('Air',.63+.447*running)
    mix+=gain(motion*curve(3)*(.27-.122*running))*resample('Brake',.802+.228*running)
    mix*=gain(np.clip(t*4,0,1)*np.clip((len(t)/rate-t)*2,0,1))
    export('Ride'+name,mix.T,.763,False)
(preview/'levels.json').write_text(json.dumps(metrics,indent=2)+'\n')
print('Original synthesis, 44100 Hz PCM stereo. Layers',len(layers)-4,'and four audition mixes.')

