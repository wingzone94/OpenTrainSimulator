"""Original one-second, seamless two-reed horn loop. No recordings."""
from math import sin, tau
from pathlib import Path
import wave
import struct


def sample(i):
    # Whole cycles over a second, including breath and small pitch modulation.
    t = i * tau / 44100
    a = 327*t + .062*sin(6*t)
    b = 415*t + .041*sin(5*t)
    def reed(p):
        return sin(p) + .31*sin(2*p) + .19*sin(3*p) + .09*sin(5*p)
    return round(6650 * (reed(a) + .83*reed(b)) * (1 + .023*sin(7*t)))


if __name__ == '__main__':
    out = Path(__file__).resolve().parents[2]/'Art/Staging/Horn.wav'
    out.parent.mkdir(exist_ok=True,parents=True)
    with wave.open(str(out),'wb') as w:
        w.setparams((2,2,44100,44100,'NONE','PCM'))
        w.writeframes(b''.join(struct.pack('<hh',sample(i),sample(i-7)) for i in range(44100)))
