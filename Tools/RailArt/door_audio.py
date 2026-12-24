"""Original door chimes, door-closed buzzer and ATS tones. No samples and no
transcription of a railway's melody: every note and time here is invented.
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

def buzzer(length,f):
    n=int(length*RATE);t=np.arange(n)/RATE
    x=np.tanh(2.6*np.sin(2*np.pi*f*t)+.8*np.sin(2*np.pi*2*f*t+.5))
    x+=.18*rng.standard_normal(n)*(np.sin(2*np.pi*f*t)>0)
    edge=np.minimum(1,np.minimum(t/.006,(length-t)/.03))
    return x*edge

def latch():
    # Panel contact, lock pin, then the air left in the cylinder.
    n=int(.62*RATE);x=np.zeros(n)
    for at,g in ((.012,1.),(.071,.62)):
        for f,d,w in ((118,.045,1.),(287,.026,.6),(940,.012,.32),(2150,.007,.2)):
            x+=tone(n,at,f,d,g*w,((1,1,1),),.0006)
    t=np.arange(n)/RATE
    air=np.diff(rng.standard_normal(n+1))*np.exp(-np.maximum(0,t-.1)/.11)*(t>.1)
    return x+.11*air

def bell():
    # Exactly one second, twelve strokes, for a seamless loop.
    n=RATE;x=np.zeros(3*n)
    for k in range(36):
        x+=tone(3*n,k/12,1190,.085,1,((1,1,1),(1.52,.55,.8),(2.71,.4,.5),(4.1,.2,.3)),.0012)
    return x[n:2*n]

SOUNDS={
    'OnceDoor_ChimeEast':lambda:chime(((0,784),(.24,659),(.48,784),(.72,659)),SOFT,1.35,.21),
    'OnceDoor_ChimeMetro':lambda:chime(((0,880),(.31,698)),BAR,1.35,.34),
    'OnceDoor_ChimeWest':lambda:chime(((0,1047),(.17,1047),(.34,1047)),SOFT,.95,.09),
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
