"""Measure the actual UE4.27 offline master captured by CheckSoundMix.inl.

Uses only a rendered file and this project's original voices. Never opens an
input/output device. Requires NumPy. All levels below are before PCM conversion.
"""
import argparse,csv,io,math,json,wave
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[2]
def reference(name):
    # Read from the production assets, even after Art/Staging is discarded.
    packed=(root/'Content/OT/Audio'/('S_OT_'+name+'.uasset')).read_bytes()
    start=packed.index(b'RIFF')
    with wave.open(io.BytesIO(packed[start:]),'rb') as source:
        assert source.getsampwidth()==2
        y=np.frombuffer(source.readframes(source.getnframes()),'<i2').astype(float)
        return y.reshape(-1,source.getnchannels()).mean(axis=1)/32768.,source.getframerate()
def level(a):
    return round(20*math.log10(max(1.e-9,float(np.sqrt(np.mean(a*a))))),2)
def reduced(x,hz,rate=6000):
    # One-pole box filter before converting both signals to the comparison rate.
    window=max(1,round(hz/rate))
    z=np.convolve(x,np.ones(window)/window,mode='same')
    return np.interp(np.arange(0,len(z)-1,hz/rate),np.arange(len(z)),z)
def locate(samples,phrase,rate=6000):
    # Normalized cross-correlation over valid, complete occurrences only.
    y=phrase-phrase.mean()
    n=len(y)
    assert len(samples)>n>0
    k=1 << (len(samples)+n-1).bit_length()
    cc=np.fft.irfft(np.fft.rfft(samples,k)*np.fft.rfft(y[::-1],k),k)[n-1:len(samples)]
    e=np.r_[0.,np.cumsum(samples*samples)]
    denom=np.sqrt(np.maximum(1.e-12,(e[n:]-e[:-n])*np.sum(y*y)))
    r=cc/denom
    p=int(np.argmax(r))
    return dict(offset=round(p/rate,4),match=round(float(r[p]),4),
                duration=round(n/rate,3),level=level(samples[p:p+n]))
def write_wav(file,a,hz):
    with wave.open(str(file),'wb') as dest:
        dest.setparams((a.shape[1],2,hz,0,'NONE','not compressed'))
        dest.writeframes(np.rint(np.clip(a,-1,1)*32767).astype('<i2').tobytes())
def main():
    p=argparse.ArgumentParser()
    p.add_argument('folder',type=Path)
    p.add_argument('--wav',action='store_true')
    args=p.parse_args()
    dest=args.folder
    files=list(dest.glob('soundmix*report.json'))
    assert len(files)==1
    events=json.loads(files[0].read_text(encoding='utf-8-sig'))['events']
    by={x['event']:x for x in events}
    info=by['soundmix']
    hz,ch=info['hz'],info['channels']
    pcm=np.fromfile(dest/'master.f32','<f4').astype(float)
    assert len(pcm)==info['samples'] and hz>0 and ch in (1,2)
    a=pcm.reshape(-1,ch)
    assert np.all(np.isfinite(a))
    stats=dict(**info,duration=round(len(a)/hz,3),peak=round(float(np.max(np.abs(a))),5),
        clipped=int(np.sum(np.abs(a)>=1)),level=level(a),mute=level(a[-int(hz*.38):,:]))
    if args.wav:write_wav(dest/'master.wav',a,hz)
    ok=(info['valid']==1 and stats['clipped']==0 and -75.<stats['level']<0.
        and stats['mute'] < -75. and stats['duration']>=13. and not by['announcements']['missing'])
    with (root/'docs/Announcements/routes.csv').open(encoding='utf-8-sig') as f:
        rows=[x for x in csv.DictReader(f) if x['ダイヤ']==info['service']]
    row=rows[0]
    with (root/'docs/Announcements/readings.csv').open(encoding='utf-8-sig') as f:
        station={x['駅キー']:x['Auto'][9:] for x in csv.DictReader(f)}[row['次駅']]
    names=dict(女声発車='SayF_Next_'+station,男声到着='SayM_Soon_'+station,
               男声発車='SayM_Next_'+station,女声到着='SayF_Soon_'+station)
    modes=[['女声発車','男声到着'],['女声発車','女声到着'],['男声発車','男声到着'],[]]
    active=modes[info['voice']]
    found={}
    x=reduced(a.mean(axis=1),hz)
    for key in names:
        y,sr=reference(names[key])
        res=locate(x,reduced(y,sr))
        found[key]={**res,'asset':names[key]}
        if key in active:
            ok &= res['match']>.55
        else:
            ok &= res['match']<.35
    if active:ok &= found[active[0]]['offset']<found[active[1]]['offset']
    stats['result']='PASS' if ok else 'FAIL'
    stats['phrases']=found
    (dest/'mix_analysis.json').write_text(json.dumps(stats,indent=2,ensure_ascii=False)+'\n')
    print(stats['result'],info['service'],info['voice'],stats['duration'],'s',
          'peak',stats['peak'],'RMS dBFS',stats['level'],'muted',stats['mute'])
    for key,item in found.items():print(key,item)
    return 0 if ok else 1
if __name__=='__main__':raise SystemExit(main())
