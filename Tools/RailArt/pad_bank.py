"""Reduce the game's own sounds to the band of a controller's actuators.
Energy below 170 Hz is kept as it is. Above that the strongest partial is
followed and moved down by whole octaves, so a horn keeps its interval and a
chime its melody. python3 Tools/RailArt/pad_bank.py --root .
"""
import argparse, struct, wave
from pathlib import Path
import numpy as np

RATE=6000
# The classic set predates this folder. Its horn is a formula, its doors are
# close to the 'Early' family in length and character.
SAME={'OnceOpen':'FleetFXOnceOpenEarly','OnceClose':'FleetFXOnceShutEarly'}
def load(path):
    if path.stem=='Horn':
        from horn import sample
        return np.array([sample(i) for i in range(44100)])/32768
    path=path.with_stem(SAME.get(path.stem,path.stem))
    with wave.open(str(path)) as w:
        assert w.getframerate()==44100 and w.getsampwidth()==2
        a=np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,w.getnchannels())
    return a.mean(1)/32768
def reduce(x,loop):
    n=len(x);X=np.fft.rfft(x);f=np.fft.rfftfreq(n,1/44100)
    m=int(round(n*RATE/44100));t=np.arange(m)/RATE
    src=np.arange(n)/44100
    low=np.interp(t,src,np.fft.irfft(X*np.exp(-(f/170)**6),n))
    high=np.fft.irfft(X*(1-np.exp(-(f/170)**6)),n)
    size,hop=2048,441
    pad=np.concatenate([high[-size//2:],high,high[:size//2]]) if loop else np.pad(high,size//2)
    k=np.arange(0,n,hop);win=np.hanning(size)
    freq=np.fft.rfftfreq(size,1/44100);use=(freq>170)&(freq<4000)
    peaks,level=[],[]
    for i in k:
        s=np.abs(np.fft.rfft(pad[i:i+size]*win))*use
        two=[]
        for _ in range(2):
            j=int(s.argmax());two.append((freq[j],s[j]));s[max(0,j-4):j+5]=0
        peaks.append(two);level.append(np.sqrt(np.mean(pad[i+size//2-hop//2:i+size//2+hop//2+1]**2)))
    out=low.copy()
    for part in range(2):
        hz=np.array([p[part][0] for p in peaks]);g=np.array([p[part][1] for p in peaks])
        g=g/np.maximum(1e-9,np.array([p[0][1]+p[1][1] for p in peaks]))
        hz=np.maximum(hz,86);hz=hz/2.**np.floor(np.log2(hz/85))
        if loop: # whole cycles, so the join is silent
            hz=np.full(len(hz),round(np.median(hz)*m/RATE)*RATE/m)
        phase=2*np.pi*np.cumsum(np.interp(t,k/44100,hz))/RATE
        out+=1.6*np.interp(t,k/44100,np.array(level)*g)*np.sin(phase)
    return out*.95/max(1e-9,np.abs(out).max())
if __name__=='__main__':
    cli=argparse.ArgumentParser();cli.add_argument('--root',type=Path,default=Path('.'))
    root=cli.parse_args().root;staging=root/'Art/Staging'
    files=sorted({*staging.glob('FleetFX*.wav'),*staging.glob('OnceDoor_*.wav'),*staging.glob('*Ats*.wav'),
                  *(staging/(n+'.wav') for n in ('Horn','OnceOpen','OnceClose'))})
    heads,pcm,at=b'',b'',0
    for p in files:
        name=p.stem;loop='Once' not in name
        y=(reduce(load(p),loop)*32767).astype('<i2')
        assert len(name)<32
        heads+=struct.pack('<32sIII',name.encode(),at,len(y),int(loop));at+=len(y);pcm+=y.tobytes()
    out=root/'Data/Haptics/PadBank.bin';out.parent.mkdir(exist_ok=True)
    out.write_bytes(b'OTPB'+struct.pack('<II',1,len(files))+heads+pcm)
    print(len(files),'clips',out.stat().st_size,'bytes')
