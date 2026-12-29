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
# rubber against steel, apart = seconds between the leaves, cars felt to follow,
# weak = seconds after shutting at which the closing force is let down, magnet =
# hum of a linear motor, cog = teeth of a rack and pinion felt in the motor tone.
# Listened to by a third party: the E235-1000 (electric, no air at all, motor
# then a soft double thud) and the 115 (air blast, then a heavy metal slam).
# The kind of door engine of each class is a documented fact where STOCK says
# so. How loud and how high each part sounds is an estimate, not a recording.
DOORS={'Jnr':dict(air=1.,exhaust=.8,motor=0,hz=0,roll=.34,body=92,ring=1.,soft=.1,apart=.071),
       'Steel':dict(air=.78,exhaust=.62,motor=0,hz=0,roll=.27,body=121,ring=.66,soft=.3,apart=.052),
       'Early':dict(air=0,exhaust=0,motor=.30,hz=382,roll=.2,body=138,ring=.30,soft=.62,apart=.044),
       'East':dict(air=0,exhaust=0,motor=.27,hz=468,roll=.11,body=104,ring=.10,soft=1.,apart=.118),
       'West':dict(air=.52,exhaust=.44,motor=0,hz=0,roll=.2,body=128,ring=.28,soft=.72,apart=.036),
       'Metro':dict(air=.46,exhaust=.40,motor=0,hz=0,roll=.17,body=117,ring=.24,soft=.76,apart=.063,weak=.62),
       'Hinged':dict(air=.7,exhaust=.55,motor=0,hz=0,roll=.09,body=79,ring=.42,soft=.6,apart=0),
       'Express':dict(air=.40,exhaust=.36,motor=.05,hz=341,roll=.12,body=88,ring=.2,soft=.85,apart=0)}
# Engines by construction. 'seat' is the cylinder under the seat with a belt over
# the lintel, 'pair' one small cylinder per leaf, 'direct' a cylinder over the door.
KINDS={'seat':DOORS['Jnr'],
       'pair':{**DOORS['Jnr'],'air':.86,'exhaust':.92,'apart':.108,'body':97},
       'rackair':DOORS['Steel'],
       'direct':{**DOORS['West'],'air':.60,'exhaust':.50},
       'belt':{**DOORS['West'],'air':.48,'roll':.25,'apart':.028,'weak':.70},
       'screw':dict(air=0,exhaust=0,motor=.31,hz=410,roll=.16,body=126,ring=.20,soft=.78,apart=.052),
       'linear':dict(air=0,exhaust=0,motor=.05,hz=236,roll=.25,body=112,ring=.14,soft=.88,apart=.040,magnet=.20),
       'rack':dict(air=0,exhaust=0,motor=.27,hz=468,roll=.11,body=104,ring=.10,soft=1.,apart=.118,cog=.5),
       'plug':DOORS['Hinged'],'single':DOORS['Express'],
       'slam':{**DOORS['Express'],'motor':0,'air':.62,'exhaust':.5,'body':83,'ring':.5,'soft':.5}}
# One entry for each class. The first word is the engine. A star marks a kind that
# is taken from similar stock because no description of it was found.
STOCK={
 '113':('seat',{}),'115':('pair',{}),'115W':('direct',dict(ring=.62,body=99,soft=.4)),
 '113W':('direct',dict(ring=.66,body=94,soft=.36)),
 '101':('seat',dict(body=88,ring=1.08,air=1.08,roll=.40)),
 '103':('seat',dict(body=95,ring=.98,roll=.37,apart=.079)),
 '201':('seat',dict(body=101,ring=.86,air=.92,exhaust=.7,roll=.30,apart=.060)),
 '205':('rackair',{}),'205S':('rackair',dict(body=126,ring=.60,roll=.31,apart=.057)),
 '205N':('rackair',dict(body=118,ring=.70,air=.84,apart=.047)),
 '211*':('rackair',dict(body=113,ring=.62,air=.72,apart=.060)),
 '211C*':('rackair',dict(body=110,ring=.58,air=.70,exhaust=.70,apart=.066)),
 '215*':('single',dict(air=.66,exhaust=.55,motor=0,ring=.46,soft=.55,body=101)),
 '185*':('slam',{}),'189':('slam',dict(body=76,air=.74,ring=.58)),
 '209':('direct',dict(body=134,ring=.40,soft=.56,air=.50,exhaust=.40,apart=.048)),
 '209E':('screw',dict(motor=.36,hz=446,body=139,ring=.27,soft=.60)),
 'E217':('screw',dict(motor=.34,hz=421,body=136,ring=.25,soft=.64,apart=.047)),
 'E231':('screw',dict(motor=.30,hz=396,body=131,ring=.22,soft=.72)),
 'E231M':('screw',dict(motor=.29,hz=404,body=129,ring=.21,soft=.75,apart=.057)),
 'E231T':('screw',dict(motor=.31,hz=390,body=133,ring=.23,soft=.70,apart=.049)),
 'E231P':('linear',dict(apart=.026,magnet=.24,body=127)),
 'E231K':('linear',{}),
 'E233':('screw',dict(motor=.24,hz=372,body=116,ring=.15,soft=.90,apart=.061)),
 'E233N':('screw',dict(motor=.24,hz=379,body=114,ring=.15,soft=.91,apart=.058)),
 'E233L':('linear',dict(magnet=.17,body=108,soft=.93)),
 'E233K':('linear',dict(magnet=.18,body=106,soft=.92,apart=.044)),
 'E233J':('linear',dict(magnet=.17,body=109,soft=.93,apart=.037)),
 'E235':('rack',{}),'E235Y':('rack',dict(hz=481,body=107,apart=.110)),
 'E131':('rack',dict(hz=455,body=110,motor=.25,apart=.104)),
 'E131M':('rack',dict(hz=449,body=112,motor=.25,apart=.108)),
 'E131T':('rack',dict(hz=458,body=109,motor=.26,apart=.099)),
 'E131N':('rack',dict(hz=452,body=111,motor=.26,apart=.112)),
 'SR1*':('rack',dict(hz=462,body=106,motor=.25,apart=.096)),
 'E127*':('direct',dict(body=132,ring=.42,soft=.58,air=.56)),
 'ET127*':('direct',dict(body=130,ring=.44,soft=.56,air=.58,apart=.042)),
 'E257*':('single',{}),'E353*':('single',dict(air=.22,exhaust=.2,motor=.14,hz=362,body=91,soft=.95,ring=.12)),
 'E259*':('single',dict(air=.36,body=90)),
 '05':('direct',dict(body=122,ring=.30,air=.50,exhaust=.42,weak=.62)),
 '07*':('direct',dict(body=119,ring=.29,air=.48,apart=.043)),
 '15000':('direct',dict(body=108,ring=.24,air=.55,exhaust=.46,roll=.26,soft=.80,apart=.054,weak=.66)),
 'T2000*':('direct',dict(body=116,ring=.27,air=.50,exhaust=.43,apart=.048,weak=.62)),
 '5000M*':('seat',dict(body=106,ring=.84,air=.94)),
 '16000*':('rack',dict(hz=497,body=114,motor=.22,apart=.071)),
 '3000T':('belt',{}),'5050T':('belt',dict(body=121,ring=.24,apart=.034)),
 '5080T':('belt',dict(body=123,ring=.24,apart=.031)),
 '3020T':('rack',dict(hz=489,body=113,motor=.23,apart=.090)),
 'S8000*':('rackair',dict(body=127,ring=.5,air=.68)),'S9000*':('belt',dict(body=131,ring=.34,weak=0)),
 'S10000':('screw',dict(hz=401,body=128,motor=.30)),'S11000':('screw',dict(hz=376,body=115,motor=.25,ring=.15,soft=.9)),
 'S12000*':('rack',dict(hz=472,body=105,apart=.113)),'S20000':('rack',dict(hz=505,body=116,motor=.22,apart=.084)),
 'O4000':('screw',dict(hz=384,body=117,motor=.26,ring=.16,soft=.88)),
 'MSE*':('single',dict(body=93)),'RSE*':('plug',{}),
 'K1000':('direct',dict(body=125,ring=.26,air=.46,weak=.60)),
 '207*':('direct',dict(body=131,ring=.36,soft=.62)),'221*':('direct',dict(body=124,ring=.44,soft=.55,air=.66)),
 '223*':('direct',{}),'225*':('direct',dict(body=120,ring=.22,soft=.80,air=.48,weak=.64)),
 '227':('direct',dict(body=122,ring=.21,soft=.82,air=.46,exhaust=.40,apart=.041,weak=.60)),
 '321':('direct',dict(body=126,ring=.25,soft=.78,air=.50,apart=.032)),
 '521*':('direct',dict(body=127,ring=.25,soft=.75,air=.52,apart=.039)),
 '285*':('single',dict(body=84,air=.48)),'683*':('single',dict(body=86,air=.44)),'681*':('plug',dict(body=82)),
 '311*':('direct',dict(body=118,ring=.46,soft=.54,air=.64)),
 '313':('direct',dict(body=129,ring=.24,soft=.76,air=.50,exhaust=.42,weak=.66)),
 '313G':('direct',dict(body=131,ring=.25,soft=.74,air=.51,exhaust=.42,apart=.040,weak=.66)),
 '315':('rack',dict(hz=438,body=112,motor=.24,apart=.087)),
 '373*':('direct',dict(body=112,ring=.32,soft=.70,air=.50)),'383*':('single',dict(air=.46,body=92)),
 'HC85*':('single',dict(air=.34,body=94,soft=.92)),'HOT7*':('plug',dict(body=85,air=.62)),
 'KH11*':('slam',dict(body=99,ring=.62,air=.70)),'N700*':('plug',dict(body=74,air=.52,ring=.2,soft=.9)),
}
def recipe(name):
    for key in (name,name+'*'):
        if key in STOCK:
            kind,own=STOCK[key];return {**KINDS[kind],**own}
    return DOORS[name]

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
    P=recipe(key)
    rng=np.random.default_rng(90211+sum(map(ord,key))+1000*closing)
    start=.13;end=SHUTS if closing else OPENS
    t=np.arange(int((end+(1.25 if P.get('weak') and closing else 1.35 if P['air'] and not closing else .9))*SR))/SR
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
        # Opening, the supply keeps hissing well past the travel: about three seconds
        # on a 103, falling by 11 dB. Shutting is a short puff.
        blast=env(.045,.012,.16)+(.42*env(.10,.05,.55) if closing else .62*env(.07,.05,1.9))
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
    if P.get('cog'):
        run=np.minimum(np.minimum(u*6,(1-u)*3.4),1)
        teeth=2*np.pi*np.cumsum(58*run**.8)/SR
        x+=P['cog']*.11*run*(np.maximum(0,np.sin(teeth))**6)*noise(500,2600)
        if closing:x+=.10*P['cog']*env(end+.16,.010,.07)*np.sin(2*np.pi*P['hz']*.38*t) # leaves pressed together
    if P.get('magnet'):
        # Coil hum follows the speed; the leaf is carried by magnets, not by gears.
        run=np.minimum(np.minimum(u*9,(1-u)*5.5),1)
        hum=2*np.pi*np.cumsum(74+112*run)/SR
        x+=P['magnet']*run**.6*(np.sin(hum)+.6*np.sin(2*hum+.7)+.35*np.sin(6*hum)+.12*np.sin(12*hum+.2))
        x+=.16*P['magnet']*run*noise(240,1700)
    if P.get('weak') and closing:
        # The force is let down a moment after shutting: a second, softer hiss.
        x+=.30*P['exhaust']*(env(end+P['weak'],.020,.10)+.3*env(end+P['weak']+.05,.03,.18))*noise(2100,8200)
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
    for k in [*DOORS,*(n.rstrip('*') for n in STOCK)]:
        for closing in (0,1):save(('OnceShut' if closing else 'OnceOpen')+k,door(k,closing))
    book=stage/'stock-fx.json'
    if '--doors' in sys.argv and book.exists():report={**json.loads(book.read_text()),**report}
    book.write_text(json.dumps(report,indent=2)+'\n')

if __name__=='__main__':make()
