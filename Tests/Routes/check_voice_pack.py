"""Offline Beta 3 announcement audit. No speaker output and no network access.

    check_voice_pack.py --ue --report /path/to/levels.csv
    --plan DIR --legacy FILE ...  Also compare with synthesis records
    --wav                        Also check the intermediate authoring WAVs
Requires NumPy. The installed project uses only USoundWave assets.
"""
import argparse,csv,collections,hashlib,io,json,math,sys,wave
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[2]
sheets=root/'docs/Announcements'
audio=root/'Content/OT/Audio'
def load(name):
    with (sheets/name).open(encoding='utf-8-sig') as f:return list(csv.DictReader(f))
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--ue',action='store_true')
    parser.add_argument('--wav',action='store_true')
    parser.add_argument('--plan',type=Path)
    parser.add_argument('--legacy',type=Path,nargs='+',default=[])
    parser.add_argument('--report',type=Path)
    args=parser.parse_args()
    assert args.wav or args.ue
    bank=load('sentences.csv')
    records=load('routes.csv')
    legacy={}
    for old in args.legacy:
        src=json.loads(old.read_text())
        assert src['version']=='0.26.2' and src['credit']=='VOICEVOX:玄野武宏'
        for rec in src['records']:
            legacy[Path(rec['file']).stem]={**rec,'engine':src['version'],'style':src['style']}
    routes=collections.defaultdict(set)
    for r in records:
        for k in ('自動案内','車掌案内','車掌次駅','自動到着'):
            routes[r[k]].add(r['ダイヤ'])
    assert len(bank)==544 and set(routes)=={s['ファイル'] for s in bank}
    if args.ue:
        names={p.stem[5:] for p in audio.glob('S_OT_Once*_*.uasset')}
        assert names==set(routes),sorted(names^set(routes))
    if args.plan:
        plan=json.loads((args.plan/'plan.json').read_text())
        assert set(plan)==set(routes)
    report=[];counts=collections.Counter();digests={}
    for entry in bank:
        name=entry['ファイル']
        wav=None
        if args.ue:
            data=(audio/('S_OT_'+name+'.uasset')).read_bytes()
            i=data.find(b'RIFF')
            assert i>0 and data[i+8:i+12]==b'WAVE',name
            wav=data[i:i+8+int.from_bytes(data[i+4:i+8],'little')]
        if args.wav:
            src=(root/'Art/Staging'/(name+'.wav')).read_bytes()
            if wav:assert src==wav,name
            wav=src
        digest=hashlib.sha256(wav).hexdigest()
        assert digest not in digests,(digests.get(digest),name)
        digests[digest]=name
        with wave.open(io.BytesIO(wav),'rb') as f:
            assert (f.getnchannels(),f.getsampwidth(),f.getframerate())==(2,2,44100),name
            n=f.getnframes()
            frames=np.frombuffer(f.readframes(n),'<i2').reshape(-1,2)
            assert len(frames)==n and len(wav)==44+4*n,name
        frame=frames.astype('float32')
        seconds=n/44100
        peak=int(abs(frame).max())
        clipped=int(np.count_nonzero((frame>=32767)|(frame<=-32768)))
        mean=np.sqrt(np.mean(frame**2,axis=0))
        assert 400<peak<=32768 and 1.<seconds<11. and mean.min()>30,name
        assert not clipped,(name,clipped)
        if args.plan:
            spec=plan[name]
            assert entry['話者']=='VOICEVOX:'+spec['speaker'] and spec['text']==entry['読み原稿'] and spec['ja']==entry['駅']
            if name in legacy:
                note=legacy[name]
                assert note['reading']==spec['text']
            else:
                note=json.loads((args.plan/(name+'.json')).read_text())
                assert note['signature']==hashlib.sha256(json.dumps(spec,sort_keys=True).encode('utf8')).hexdigest(),name
            if 'お降りの方は、' in spec['text']:
                assert 'おおりのかたは、' in spec['synthesis_text'],name
                mora=''.join(m['text'] for p in note['query']['accent_phrases'] for m in p['moras'])
                assert 'オオリノカタワ' in mora and 'オフリノ' not in mora,(name,mora)
            assert note['sha256']==digest and note['peak']==peak and note['engine']=='0.26.2',name
            assert abs(seconds-note['seconds'])<.0001 and note['style']['id']==spec['style'],name
        counts[entry['場面']]+=1
        report.append([name,entry['駅'],entry['話者'],entry['読み原稿'],len(routes[name]),round(seconds,4),
                       round(20*math.log10(peak/32768),2),round(20*math.log10(float(mean.mean())/32768),2),clipped,digest])
    if args.report:
        args.report.parent.mkdir(exist_ok=True,parents=True)
        with args.report.open('w',encoding='utf-8-sig',newline='') as f:
            w=csv.writer(f)
            w.writerow(['アセット','駅','クレジット','原稿','対象便数（旧セーブ含む）','秒','最大 dBFS','実効 dBFS','飽和標本数','WAV SHA-256'])
            w.writerows(report)
    print('PASS',sum(counts.values()),'unique recordings',dict(counts),'peak max',max(r[6] for r in report),'dBFS')
    print('PASS',len(records),'legs',len(set(r['ダイヤ'] for r in records)),'services including legacy')
    print('Verified WAV',args.wav,'UE',args.ue,'synthesis',bool(args.plan),'listening NOT TESTED')
if __name__=='__main__':main()
