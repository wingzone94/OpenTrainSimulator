"""Pre-render validated sentences using a loopback-only VOICEVOX engine.
No server, microphone or external service is required in the game.
"""
from pathlib import Path
from urllib.parse import urlencode
from urllib.request import Request,build_opener,ProxyHandler
import argparse,csv,hashlib,io,json,struct,wave
root=Path(__file__).resolve().parents[2]
docs=root/'docs/Revision2'

def script():
    with (docs/'station_readings.csv').open(encoding='utf-8-sig') as f:
        stations={r['id']:r for r in csv.DictReader(f)}
    with (docs/'announcements.csv').open(encoding='utf-8-sig') as f:
        rows=list(csv.DictReader(f))
    result={}
    for row in rows:
        key=row['next']
        data=stations[key]
        assert row['from'] in stations and data['reading'] and row['from']!=key
        assert row['text']=='次は、'+data['name']+'です。'
        assert row['asset']=='OnceNext_'+key
        result[key]=data
    return result

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--port',type=int,default=50021)
    ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--pilot',action='store_true')
    ap.add_argument('--only',nargs='+',help='regenerate specified station keys')
    args=ap.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    opener=build_opener(ProxyHandler({}))
    def call(path,query=None,body=None):
        data=None if query is None else b'' if body is None else json.dumps(body).encode()
        uri='http://127.0.0.1:'+str(args.port)+'/'+path
        if query: uri+='?'+urlencode(query)
        with opener.open(Request(uri,data,{'Content-Type':'application/json'}),timeout=80) as stream:
            return stream.read()
    version=json.loads(call('version'))
    speaker,=[s for s in json.loads(call('speakers')) if s['name']=='玄野武宏']
    style,=[s for s in speaker['styles'] if s['name']=='ノーマル']
    speaker_id=style['id']
    settings=dict(version=version,speaker_uuid=speaker['speaker_uuid'],style=style,credit='VOICEVOX:玄野武宏',records=[])
    for key,data in script().items():
        if args.only and key not in args.only:continue
        if args.pilot and key!='nishi_oi':continue
        variants=[('OnceNext_'+key,float(data['speed']),float(data['pause_s']),int(data['accent']))]
        if args.pilot:variants=[('A',1.,.12,0),('B',.945,.235,3),('C',.925,.27,4)]
        for asset,speed,pause,accent in variants:
            text='次は、'+data['reading']+'です。'
            q=json.loads(call('audio_query',dict(text=text,speaker=speaker_id)))
            phrases=q['accent_phrases']
            if len(phrases)<2 or not phrases[0].get('pause_mora'):raise ValueError((key,phrases))
            if accent:
                assert accent<=len(phrases[1]['moras'])
                phrases[1]['accent']=accent
                phrases=json.loads(call('mora_pitch',dict(speaker=speaker_id),phrases))
            phrases[0]['pause_mora']['vowel_length']=pause
            # Keep the initial /n/ audible against the wheel tone.
            if not args.pilot and key=='nishi_oi':
                ni=phrases[1]['moras'][0]
                assert ni['consonant']=='n'
                ni['consonant_length']=.086
                ni['vowel_length']=.091
            q.update(accent_phrases=phrases,speedScale=speed,intonationScale=.93,
                     prePhonemeLength=.10,postPhonemeLength=.22,outputSamplingRate=44100,outputStereo=True)
            raw=call('synthesis',dict(speaker=speaker_id,enable_interrogative_upspeak='false'),q)
            with wave.open(io.BytesIO(raw),'rb') as w:
                assert (w.getframerate(),w.getsampwidth(),w.getnchannels())==(44100,2,2)
                frames=w.readframes(w.getnframes())
            peak=max(abs(v[0]) for v in struct.iter_unpack('<h',frames))
            assert 400<peak<=32768 and 1.0<len(frames)/176400<7.0
            dest=args.out/(asset+'.wav')
            with wave.open(str(dest),'wb') as w:
                w.setparams((2,2,44100,0,'NONE','not compressed'))
                w.writeframes(frames)
            settings['records'].append(dict(file=dest.name,station=key,reading=text,query=q,peak=peak,
                sha256=hashlib.sha256(dest.read_bytes()).hexdigest(),seconds=len(frames)/176400))
            print(asset,peak,[(p['accent'],''.join(m['text'] for m in p['moras'])) for p in phrases],flush=True)
    (args.out/'query.json').write_text(json.dumps(settings,ensure_ascii=False,indent=2)+'\n')
    (args.out/'CREDIT.txt').write_text('車内放送音声　VOICEVOX:玄野武宏（ノーマル）\n個人利用限定。音声モデルやエンジンは含みません。\n')
if __name__=='__main__':main()
