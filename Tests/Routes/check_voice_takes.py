"""Finds bad takes among the AivisSpeech recordings without listening:
too slow or too fast for the reading, long gaps, a cut start or end, clicks,
hum instead of speech, wrong level.   check_voice_takes.py DIR [DIR ...]"""
import csv,json,re,sys,wave
from pathlib import Path
import numpy as np
with (Path(__file__).resolve().parents[2]/'docs/Announcements/phrases.csv').open(encoding='utf-8-sig') as h:READ={r['文']:r['読み（目で確認済み）'] for r in csv.DictReader(h)}
def clicks(x):
    """Lone steps and spikes in a calm waveform. A loud "sh" also jumps, but among
    many others, and the voice itself rises over several samples."""
    q=np.diff(x);d=abs(q)
    for i in np.flatnonzero(d>.4):
        if i<4 or i>len(d)-5 or np.median(np.r_[d[max(0,i-60):i-3],d[i+4:i+60]])>.05:continue
        side=max(d[i-1],d[i+1]);back=min(abs(q[i]+q[i-1]),abs(q[i]+q[i+1]))
        if side<.3*d[i] or back<.3*d[i]:return True
    return False
bad=[];rate={};n=0
for d in map(Path,sys.argv[1:]):
    for note in sorted(d.glob('*.json')):
        f=note.with_suffix('.wav')
        if not re.match('Say|Radio_',f.name) or not f.exists():continue
        r=json.loads(note.read_text());n+=1
        with wave.open(str(f)) as w:x=np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,w.getnchannels())[:,0]/32768.
        k=int(.02*44100);e=np.sqrt((x[:len(x)//k*k].reshape(-1,k)**2).mean(1)+1e-12);top=np.percentile(e,95);loud=e>top*.06
        on=np.flatnonzero(loud);first,last=on[0]*.02,(len(e)-1-on[-1])*.02
        gap=max(np.diff(on).max()*.02 if len(on)>1 else 0,0)
        m=len(re.findall('.[ァィゥェォャュョ]?',r['reading']));why=[]
        # The pace counts sounding time only: a long pause can hide a rushed phrase.
        db=20*np.log10(e);son=np.flatnonzero(db>np.percentile(db,95)-26);jump=np.diff(son)
        speech=(son[-1]-son[0]+1-jump[jump>7].sum())*.02;pace=m/max(speech,.05)
        if pace>11.:why.append('rushed %.1f'%pace)
        who=f.name[:5] if f.name[0]=='S' else f.name[:7];rate.setdefault(who,[]).append((pace,f.stem))
        if gap>(.7 if f.name.startswith('Radio_D_') else .95):why.append('gap %.2f'%gap)
        if last<.02 or first<.01 and f.name[0]=='S':why.append('cut at an end')
        if abs(x).max()>.95 or clicks(x):why.append('click')
        if last>.7 or first>.6:why.append('silence at an end %.2f %.2f'%(first,last))
        if e.std()/e.mean()<.35:why.append('hum')
        if not re.match('Say._(Next|Soon|End)_|Radio_D_Where_',f.name): # names are checked against readings.csv by aivis_voice.py
            says=''.join(READ.get(q,'?'+q+'?') for q in re.split('[、。？！]',r['text']) if q)
            if says!=r['reading']:why.append('reading '+says+' / '+r['reading'])
        if why:bad.append((f.stem,why))
for who,v in rate.items():
    p=np.array([a for a,_ in v]);mid=np.median(p);print(who,len(v),'median %.1f morae/s, 1%%-99%% %.1f-%.1f'%(mid,np.percentile(p,1),np.percentile(p,99)))
    bad+=[(s,['pace %.1f'%a]) for a,s in v if a<mid*.62 or a>mid*1.55]
print('FAIL' if bad else 'PASS',n,'takes');[print(' ',s,', '.join(w)) for s,w in bad[:60]]
sys.exit(bool(bad))
