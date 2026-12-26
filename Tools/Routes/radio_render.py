"""Record the incident talk with the local AivisSpeech engine.

  radio_render.py AIVIS_DIR OUT [--limit N] [--only PREFIX] [--check]

AIVIS_DIR holds engine/ and home/. The engine is started here, listens on the
loopback address only, runs offline and is stopped at the end. Finished clips
are kept, so the run can be stopped and continued at any time. A dispatcher is
heard through the radio and the intercom conductor through a handset; the
driver and the passenger address stay clear. OUT/seconds.json is for
radio_script.py --seconds.
"""
import argparse,array,csv,io,json,math,os,random,subprocess,sys,time,wave
from pathlib import Path
from urllib.parse import urlencode
from urllib.request import Request,ProxyHandler,build_opener
REPO=Path(__file__).resolve().parents[2]
RATE=44100
# role -> part of the speaker's name, style, passband in Hz, hiss
VOICES={'C':('阿井田','Calm',(350.,2900.),.006),'D':('yukyu','ノーマル',None,0.),
        'T':('fumifumi','ノーマル',(280.,3300.),.002),'P':('fumifumi','ノーマル',None,0.)}
def biquad(x,kind,f):
    w=2*math.pi*f/RATE;a=math.sin(w)/1.4142;c=math.cos(w)
    b=((1-c)/2,1-c,(1-c)/2) if kind=='low' else ((1+c)/2,-(1+c),(1+c)/2)
    b0,b1,b2=(v/(1+a) for v in b);a1,a2=-2*c/(1+a),(1-a)/(1+a)
    x1=x2=y1=y2=0.;out=[]
    for v in x:
        y=b0*v+b1*x1+b2*x2-a1*y1-a2*y2;x2,x1,y2,y1=x1,v,y1,y;out.append(y)
    return out
def line(x,band,hiss,seed):
    """A narrow, slightly driven channel that opens and closes with the talker."""
    if not band:return x
    for _ in range(2):x=biquad(biquad(x,'high',band[0]),'low',band[1])
    top=max(map(abs,x)) or 1.;r=random.Random(seed)
    x=[math.tanh(2.1*v/top)*.62+r.gauss(0,hiss) for v in x]
    n=int(.012*RATE)
    for i in range(min(n,len(x)//2)):x[i]*=i/n;x[-1-i]*=i/n
    return x
def main():
    p=argparse.ArgumentParser();p.add_argument('aivis',type=Path);p.add_argument('out',type=Path)
    p.add_argument('--limit',type=int);p.add_argument('--only',default='');p.add_argument('--check',action='store_true');a=p.parse_args()
    rows=[(r['ファイル'],r['台詞']) for r in csv.DictReader((REPO/'docs/Announcements/radio.csv').open(encoding='utf-8-sig')) if r['ファイル'].startswith('Radio_'+a.only)]
    a.out.mkdir(parents=True,exist_ok=True)
    known=a.out/'text.json';was=json.loads(known.read_text()) if known.exists() else {}
    todo=[(n,t) for n,t in rows if was.get(n)!=t or not (a.out/(n+'.wav')).exists()][:a.limit]
    print(len(rows),'clips,',len(todo),'to record',flush=True)
    if a.check or not todo:return
    port=10101;engine=(a.aivis/'engine/macOS-x64').resolve()
    env=dict(os.environ,HOME=str((a.aivis/'home').resolve()),HF_HUB_OFFLINE='1',TRANSFORMERS_OFFLINE='1')
    proc=subprocess.Popen([str(engine/'run'),'--host','127.0.0.1','--port',str(port),'--disable_sentry','--cpu_num_threads','2'],
        cwd=engine,env=env,stdout=(a.out/'engine.log').open('w'),stderr=subprocess.STDOUT,preexec_fn=lambda:os.nice(10))
    op=build_opener(ProxyHandler({}))
    def call(path,query=None,body=None):
        url='http://127.0.0.1:%d/%s'%(port,path)+('?'+urlencode(query) if query else '')
        data=None if query is None else b'' if body is None else json.dumps(body).encode()
        with op.open(Request(url,data,{'Content-Type':'application/json'}),timeout=600) as f:return f.read()
    try:
        for _ in range(180):
            if proc.poll() is not None:sys.exit('engine ended, see engine.log')
            try:call('version');break
            except OSError:time.sleep(1)
        else:sys.exit('engine did not answer')
        styles=[(s['name'],t['name'],t['id']) for s in json.loads(call('speakers')) for t in s['styles']]
        ids={}
        for role,(who,how,_,_) in VOICES.items():
            own=[s for s in styles if who.lower() in s[0].lower()]
            if not own:sys.exit('no voice %s in %s'%(who,styles))
            ids[role]=next((i for _,t,i in own if t.lower()==how.lower()),own[0][2])
        notes=json.loads((a.out/'accents.json').read_text()) if (a.out/'accents.json').exists() else {}
        spent=said=0.
        for k,(name,text) in enumerate(todo,1):
            role=name.split('_')[1];_,_,band,hiss=VOICES[role];t=time.time()
            q=json.loads(call('audio_query',dict(text=text,speaker=ids[role])))
            q.update(outputSamplingRate=RATE,outputStereo=False,prePhonemeLength=.05,postPhonemeLength=.12)
            with wave.open(io.BytesIO(call('synthesis',dict(speaker=ids[role]),q))) as w:
                assert w.getframerate()==RATE and w.getsampwidth()==2 and w.getnchannels()==1
                raw=array.array('h',w.readframes(w.getnframes()))
            x=line([v/32768. for v in raw],band,hiss,name)
            loud=math.sqrt(sum(v*v for v in x)/max(1,len(x)));gain=min(.12/max(loud,1e-4),.89/max(1e-4,max(map(abs,x))))
            with wave.open(str(a.out/(name+'.wav')),'wb') as w:
                w.setnchannels(1);w.setsampwidth(2);w.setframerate(RATE)
                w.writeframes(array.array('h',[int(max(-1,min(1,v*gain))*32767) for v in x]).tobytes())
            was[name]=text;known.write_text(json.dumps(was,ensure_ascii=False,indent=0))
            notes[name]=[(''.join(m['text'] for m in p['moras']),p['accent']) for p in q['accent_phrases']]
            (a.out/'accents.json').write_text(json.dumps(notes,ensure_ascii=False,indent=0))
            spent+=time.time()-t;said+=len(x)/RATE
            if k%10==0 or k==len(todo):print(k,'/',len(todo),'%.1f s of speech in %.0f s'%(said,spent),flush=True)
    finally:
        proc.terminate()
        try:proc.wait(20)
        except subprocess.TimeoutExpired:proc.kill()
    out={}
    for n,_ in rows:
        f=a.out/(n+'.wav')
        if f.exists():
            with wave.open(str(f)) as w:out[n[len('Radio_'):]]=round(w.getnframes()/RATE,2)
    (a.out/'seconds.json').write_text(json.dumps(out,indent=0));print('PASS',len(out),'clips')
if __name__=='__main__':main()
