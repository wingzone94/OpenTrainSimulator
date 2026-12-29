"""Offline audit of the announcement bank. No speaker output, no network access.

    check_voice_pack.py --wav    The authoring files in Art/Staging
    check_voice_pack.py --ue     The imported sounds in Content/OT/Audio
    --notes DIR                  Also compare with the synthesis records
    --report FILE                Write the measured levels as CSV
Requires NumPy. Nobody listens here: pronunciation is judged from the records.
"""
import argparse,collections,csv,hashlib,io,json,math,wave
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[2]
audio=root/'Content/OT/Audio'
speakers={'SayF_':'AivisSpeech:morioki','SayM_':'AivisSpeech:fumifumi','SayD_':'AivisSpeech:yukyu'} # D: the driver calls the limits
roles={'C':'指令','D':'運転士','T':'車掌','P':'車掌（車内放送）'}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--ue',action='store_true');p.add_argument('--wav',action='store_true')
    p.add_argument('--notes',type=Path);p.add_argument('--report',type=Path)
    args=p.parse_args()
    assert args.wav or args.ue
    with (root/'docs/Announcements/script.csv').open(encoding='utf-8-sig') as f:bank=list(csv.DictReader(f))
    with (root/'docs/Announcements/radio.csv').open(encoding='utf-8-sig') as f:talk=list(csv.DictReader(f))
    names=[r['ファイル'] for r in bank]
    assert len(set(names))==len(names)>1300
    # Each sentence exists once per voice, word for word the same.
    text={r['ファイル']:r['読み原稿'] for r in bank}
    assert {n[5:] for n in names if n[:5]=='SayF_'}=={n[5:] for n in names if n[:5]=='SayM_'}
    assert all(roles[r['ファイル'][6]]==r['役'] for r in talk) and len({r['ファイル'] for r in talk})==len(talk)>690
    bank+=[{'ファイル':r['ファイル'],'話者':'会話','読み原稿':r['台詞']} for r in talk];text.update({r['ファイル']:r['台詞'] for r in talk})
    if args.ue:
        have={q.stem[5:] for k in ('Say','Radio_') for q in audio.glob('S_OT_'+k+'*.uasset')}
        want={r['ファイル'] for r in bank}
        assert have==want,sorted(have^want)[:20]
        assert not list(audio.glob('S_OT_OnceAuto_*'))+list(audio.glob('S_OT_OnceCrew_*')),'old recordings are back'
    report=[];seen={}
    for row in bank:
        name=row['ファイル'];tune=row['話者']=='自作の音';data=None
        assert tune or row['話者']=='会話' or row['話者']==speakers[name[:5]],name
        if args.ue:
            raw=(audio/('S_OT_'+name+'.uasset')).read_bytes();i=raw.find(b'RIFF')
            assert i>0 and raw[i+8:i+12]==b'WAVE',name
            data=raw[i:i+8+int.from_bytes(raw[i+4:i+8],'little')]
        if args.wav:
            src=(root/'Art/Staging'/(name+'.wav')).read_bytes()
            assert data is None or src==data,name+' was imported before its last change'
            data=src
        digest=hashlib.sha256(data).hexdigest()
        # Two stations may share one transfer sentence, never two sentences one sound.
        assert tune or text[seen.setdefault(digest,name)]==text[name],(seen[digest],name)
        with wave.open(io.BytesIO(data)) as f:
            assert (f.getnchannels(),f.getsampwidth(),f.getframerate())==(2,2,44100),name
            n=f.getnframes();frames=np.frombuffer(f.readframes(n),'<i2').reshape(-1,2).astype('float32')
        assert len(frames)==n and len(data)==44+4*n,name
        seconds=n/44100;peak=int(abs(frames).max());level=float(np.sqrt((frames**2).mean()))
        clipped=int(np.count_nonzero(abs(frames)>=32767))
        assert 400<peak<32767 and .4<seconds<16. and level>30 and not clipped,(name,peak,seconds,level,clipped)
        if args.notes and not tune:
            note=json.loads((args.notes/(name+'.json')).read_text())
            assert note['text'] and abs(note['seconds']-seconds)<.01,name+' does not match its record'
        report.append([name,row['話者'],row['読み原稿'],round(seconds,3),round(20*math.log10(peak/32768),2),round(20*math.log10(level/32768),2),digest])
    if args.report:
        with args.report.open('w',encoding='utf-8-sig',newline='') as f:
            w=csv.writer(f);w.writerow(['アセット','クレジット','原稿','秒','最大 dBFS','実効 dBFS','WAV SHA-256']);w.writerows(report)
    print('PASS',len(report),'recordings',dict(collections.Counter(r[1] for r in report)),'peak max',max(r[4] for r in report),
          'dBFS, longest',max(r[3] for r in report),'s. WAV',args.wav,'UE',args.ue,'listening NOT TESTED')
if __name__=='__main__':main()
