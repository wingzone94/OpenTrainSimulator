"""Door chimes, door-closed buzzer and ATS tones, all synthesised. No samples.
How many strokes a chime gives, how far apart and near which pitch was measured
on public videos (docs in STOCK_FACTS below); the waveforms are our own.
python3 Tools/RailArt/door_audio.py --root Art
OTGenerateAssets -OTArt -OTAudio -OTAudioPrefix=OnceDoor_   (and OnceAts, Ats)
"""
import argparse, wave
from pathlib import Path
import numpy as np

RATE=44100
rng=np.random.default_rng(20261223)

def tone(n,at,f,decay,gain,partials,attack=.003):
    t=np.arange(n)/RATE-at
    on=t>=0
    u=np.where(on,t,0)
    x=np.zeros(n)
    for k,(ratio,g,d) in enumerate(partials):
        x+=g*np.sin(2*np.pi*f*ratio*u+.3*k)*np.exp(-u/(decay*d))
    return gain*x*on*-np.expm1(-u/attack)

BAR=((1,1,1),(2.76,.22,.35),(5.4,.07,.16))
SOFT=((1,1,1),(2,.27,.62),(3,.09,.4))
def chime(notes,partials,length,decay):
    n=int(length*RATE)
    return sum(tone(n,at,f,decay,1,partials) for at,f in notes)

PURE=((1,1,1),(2,.05,.5))
def pairs(high,low,every,times):
    # A short high stroke that stops as the low one starts to ring.
    n=int((every*times+.35)*RATE);t=np.arange(n)/RATE;x=np.zeros(n)
    for k in range(times):
        at=k*every
        x+=tone(n,at,high,.6,.9,SOFT)*np.clip((at+.235-t)/.03,0,1)
        cut=np.clip((at+every-t)/.03,0,1) if k<times-1 else 1
        x+=tone(n,at+.215,low,.62,1,SOFT)*cut
    return x*np.clip((n/RATE-t)/.12,0,1)

def buzzer(length,f):
    n=int(length*RATE);t=np.arange(n)/RATE
    x=np.tanh(2.6*np.sin(2*np.pi*f*t)+.8*np.sin(2*np.pi*2*f*t+.5))
    x+=.18*rng.standard_normal(n)*(np.sin(2*np.pi*f*t)>0)
    edge=np.minimum(1,np.minimum(t/.006,(length-t)/.03))
    return x*edge

def latch():
    # Panel contact and lock pin. Air belongs to the door engine, stock_fx.py.
    n=int(.62*RATE);x=np.zeros(n)
    for at,g in ((.012,1.),(.071,.62)):
        for f,d,w in ((118,.045,1.),(287,.026,.6),(940,.012,.32),(2150,.007,.2)):
            x+=tone(n,at,f,d,g*w,((1,1,1),),.0006)
    return x

def bell():
    # Exactly one second, twelve strokes, for a seamless loop.
    n=RATE;x=np.zeros(3*n)
    for k in range(36):
        x+=tone(3*n,k/12,1190,.085,1,((1,1,1),(1.52,.55,.8),(2.71,.4,.5),(4.1,.2,.3)),.0012)
    return x[n:2*n]

SOUNDS={
    # STOCK_FACTS: pitch in Hz and spacing in seconds, read off a spectrum (12 Hz steps).
    # 209, E231-500, E233 and Tozai 15000: 815 then 609, every 1.02 s, three times.
    'OnceDoor_ChimeEast':lambda:pairs(815,609,1.02,3),
    # E235: one high stroke near 2496, every 0.97 s, three times.
    'OnceDoor_ChimeNew':lambda:chime(((0,2496),(.97,2496),(1.94,2496)),PURE,3.0,.52),
    'OnceDoor_ChimeTriple':lambda:pairs(809,609,.96,3),
    # 05: 703 then 574, every 1.4 s, twice.
    'OnceDoor_ChimeMetro':lambda:pairs(703,574,1.40,2),
    # 223-2000: 762 then 504, every 0.95 s, twice.
    'OnceDoor_ChimeWest':lambda:pairs(762,504,.95,2),
    # 5050: 996 then 797, 0.6 s later, once.
    'OnceDoor_ChimeTokyu':lambda:chime(((0,996),(.60,797)),SOFT,1.7,.45),
    # 313: 703 then 527, every 1.0 s, twice.
    'OnceDoor_ChimeCentral':lambda:pairs(703,527,1.0,2),
    'OnceDoor_Latch':latch,
    'OnceDoor_Buzzer':lambda:buzzer(.55,172),
    'AtsBell':bell,
    'OnceAtsConfirm':lambda:chime(((0,1175),(.36,932),(.72,1175)),BAR,1.5,.3),
}
def write(path,x,peak):
    # Early reflections, different on each side, centred direct sound.
    out=np.stack([x,x],1)
    if 'AtsBell' not in path.name:
        for c,(delay,g) in enumerate(((.0113,.21),(.0147,.21))):
            k=int(delay*RATE);out[k:,c]+=g*x[:-k]
        fade=int(.02*RATE);out[-fade:]*=np.linspace(1,0,fade)[:,None]
    out*=peak/np.abs(out).max()
    with wave.open(str(path),'wb') as w:
        w.setnchannels(2);w.setsampwidth(2);w.setframerate(RATE)
        w.writeframes((out*32767).astype('<i2').tobytes())
if __name__=='__main__':
    cli=argparse.ArgumentParser();cli.add_argument('--root',type=Path,default=Path('Art'))
    root=cli.parse_args().root
    for name,make in SOUNDS.items():
        write(root/'Staging'/(name+'.wav'),make(),.66)
        print(name)
