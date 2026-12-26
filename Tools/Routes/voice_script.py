"""Composed announcements: short sentences in a female and a male voice that the
game plays one after another. Order of items follows docs/Announcements/order.md;
the wording is written for this game. Nothing is copied from a real recording.

  voice_script.py --catalogue            write the tables and the C++ index
  voice_script.py --render --port N --part I/K   synthesise a share of the clips
"""
import argparse,csv,hashlib,io,json,re,sys,wave
from array import array
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
import voice_lines as old
root=old.root;docs=old.docs;out=docs/'script.csv'
VOICES={'F':('四国めたん',2),'M':('玄野武宏',11)}
JR='ジェーアールヒガシニホン'
FIXED={
 'Hail_east':'ほんじつも、'+JR+'をご利用くださいまして、ありがとうございます。',
 'Hail_west':'ほんじつも、ジェーアールニシニホンをご利用くださいまして、ありがとうございます。',
 'Hail_tokai':'ほんじつも、ジェーアールトーカイをご利用くださいまして、ありがとうございます。',
 'Hail_sotetsu':'ほんじつも、ソーテツセンをご利用くださいまして、ありがとうございます。',
 'Hail_hapi':'ほんじつも、ハピラインフクイをご利用くださいまして、ありがとうございます。',
 'Hail_johoku':'ほんじつも、ジョーホクセンをご利用くださいまして、ありがとうございます。',
 'OneMan':'この列車は、ワンマン列車です。運賃は、お降りの際に、運賃箱へお入れください。',
 'Hail_shinano':'ほんじつも、シナノテツドーをご利用くださいまして、ありがとうございます。',
 'Hail_toki':'ほんじつも、エチゴトキメキテツドーをご利用くださいまして、ありがとうございます。',
 'Manner':'優先席ふきんでは、混雑時には、携帯電話の電源を、お切りください。そのほかの場所では、マナーモードに設定のうえ、通話は、ご遠慮ください。',
 'Smoke':'車内は、全車両、禁煙です。皆様のご協力を、お願いいたします。',
 'Priority':'優先席を必要とされるおきゃくさまが、いらっしゃいましたら、席をお譲りください。',
 'Green':'グリーン車は、4号車と、5号車です。グリーン車をご利用の際は、グリーン券が必要です。',
 'Limited':'この列車は、全車両、特急列車です。ご乗車には、乗車券のほかに、特急券が必要です。',
 'Banker':'ヨコカワと、カルイザワの間は、急な坂を越えるため、機関車を連結して運転いたします。',
 'Couple':'ヨコカワでは、機関車を連結するため、しばらく停車いたします。',
 'Uncouple':'カルイザワでは、機関車を切り離します。',
 'Release':'ヨコカワでは、機関車を切り離すため、しばらく停車いたします。',
 'Descent':'ヨコカワまでは、急な坂を下るため、先頭に機関車を連結して運転いたします。',
 'EachStop':'この電車は、各駅に停まります。',
 'Sudden':'急停車することがありますので、お立ちのおきゃくさまは、つり革や手すりにおつかまりください。',
 'Danger':'危険物の持ち込みは、固くお断りいたします。不審なものを見つけられたときは、乗務員にお知らせください。',
 'Lost':'お忘れ物のないよう、ご注意ください。',
 'Thanks':'ご乗車、ありがとうございました。',
 'LimitAhead':'この先。','LimitOrder':'信号の指示です。','LimitStop':'停止です。',
 **{'Limit_%d'%v:'制限、%dキロ。'%v for v in range(5,131,5)},
}
def services():
    """service id -> (greeting, spoken train, extra sentences after the next stop)"""
    ids=[];first={};last={}
    for r in old.readrows(docs/'routes.csv'):
        ids.append(r['ダイヤ'])if r['ダイヤ'] not in ids else None
        first.setdefault(r['ダイヤ'],r['前駅']);last[r['ダイヤ']]=r['駅名']
    lex=old.lexicon();read={n:k for n,k in lex.values()}
    read.update({'大宮':'オーミヤ','南浦和':'ミナミウラワ','八王子':'ハチオージ','伊豆急下田':'イズキューシモダ','静岡':'シズオカ','高松・出雲市':'タカマツ、およびイズモシ','大阪':'オーサカ','鳥取・倉吉':'トットリ、クラヨシ方面'})
    for s in ids:
        end=last[s];hail='east';extra=['Manner'];kind='普通';chime='';before=[]
        if s.startswith('svc_so_'):
            hail='sotetsu';chime='Chime';extra=['Priority','Manner'];kind=['特急','急行','ツーキンキューコー','各駅停車'][int(s.split('_')[3])]
        elif s.startswith('svc_hp_'):hail='hapi';chime='Chime';before=['Danger','Smoke'];kind='快速' if '1023' in s else '普通'
        elif '_gt_' in s:hail='tokai';extra=['Smoke','Priority','Manner']
        elif '_un_' in s or '_uo_' in s:hail='west';kind='ウノミナトセン、普通'
        elif '_ng_' in s:
            end='八王子' if 'hachioji' in s else '南浦和' if 'minamiurawa' in s else '大宮'
            kind='ネギシセン、各駅停車'
        elif re.search('_(eo|yo)_',s):hail='sotetsu';extra=['Priority','Manner'];kind='トーキュー、シンヨコハマセン直通、急行'
        elif re.search('_(ek|yk)_',s):hail='sotetsu';extra=['Priority','Manner'];kind='ジェーアールセン直通、各駅停車'
        elif '_sd_' in s:kind='特急、アサマゴー';chime='Bell';extra=['Limited','Descent','Manner']
        elif '_su_karuizawa_189' in s or '_st_naoetsu_189' in s:
            kind='特急、アサマゴー' if '_su_' in s else '特急';chime='Bell';extra=['Limited','Banker','Manner']
        elif '_su_' in s:kind='シンエツセン、普通'
        elif '_sn_' in s:hail='shinano';before=['EachStop','Priority','Sudden'];extra=['Manner']
        elif '_my_' in s:hail='toki';chime='Chime';before=['EachStop','Smoke','Manner'];extra=[]
        elif '_tk_' in s:kind='タカサキセン、普通';extra=['Manner']
        elif '_ab_' in s:kind='ナリタセン、普通'
        elif re.search('_t[a-g]_',s) and '_tr_' not in s:
            line=s.split('_')[2];fast='特急、オドリコゴー' if 'odoriko' in s else '新快速' if 'special' in s else '快速' if 'rapid' in s else '快速、アクティー' if s.endswith('atami_215') else '普通'
            hail='east' if line=='ta' else 'tokai' if line in('tb','tc') else 'west'
            kind=fast if 'odoriko' in s else ('トーカイドーセン、' if line<'td' else 'ジェーアールキョートセン、コーベセン直通、' if line=='td' else 'サンヨーホンセン、')+fast
            extra=['Limited','Smoke','Manner'] if 'odoriko' in s else ['Priority','Manner'];chime='Bell' if 'odoriko' in s else 'Chime' if line=='td' else ''
            if 'odoriko' in s:end='伊豆急下田'
            limited={'ta_tokai':('特急、トーカイ','静岡'),'_sunrise_':('シンダイ特急、サンライズセト、ならびに、サンライズイズモ','高松・出雲市'),'tc_shinano':('特急、シナノ','大阪'),
                     'tc_hida':('特急、ヒダ','大阪'),'td_hakuto':('特急、スーパーハクト','鳥取・倉吉')}
            for key,(name,place) in limited.items():
                if key in s:kind,end,extra,chime=name,place,['Limited','Smoke','Manner'],'Bell'
        elif '_sm_' in s:kind='サガミセン、普通';extra=['Priority','Manner']
        elif '_fj_' in s:kind='埼京線直通、東海道貨物線経由、各駅停車';extra=['Priority','Manner']
        elif '_jh_' in s:hail='johoku';kind='ジョーホクセン、普通';extra=['OneMan','Priority','Manner']
        elif '_ks_' in s or '_ym_' in s:
            hail='west';chime='Chime';extra=['Priority','Manner']
            kind=('コセーセン、' if '_ks_' in s else 'ヤマトジセン、')+('新快速' if 'special' in s else '快速' if 'rapid' in s else '普通')
        elif '_tr_' in s or '_tu_' in s:kind='ツルミセン、普通';extra=['Priority','Manner']
        elif s.startswith('svc_down'):kind='ヨコスカセン直通、快速';extra=['Green','Manner']
        elif s.startswith('g1_'):kind='ヨコスカセン、普通'
        else:
            kind='ヨコスカセン、普通' if end in('大船','逗子') else 'ソーブセン直通、快速'
            if end=='東京':kind='ヨコスカセン、普通'
            extra=['Green','Manner']
        yield s,'Hail_'+hail,('この列車は、' if '_jh_' in s or '特急、' in kind+'、' and not s.startswith('svc_so_') else 'この電車は、')+kind+'、'+read[end]+'行きです。',extra,chime,before
def three(x):return ','.join('"%s"'%e for e in (x+['','',''])[:3])
TUNES={ # hertz, start, decay. Our own notes, not a railway's melody.
 'Chime':[(1318.5,0,.34),(1046.5,.34,.5)],
 'Bell':[(784,0,.5),(987.8,.28,.5),(1174.7,.56,.5),(1568,.84,.6),(1318.5,1.26,.5),(1174.7,1.54,.5),(987.8,1.82,.5),(1174.7,2.1,.9)]}
def tune(name):
    import math
    notes=TUNES[name];n=int(44100*(notes[-1][1]+notes[-1][2]*2.2+.15));a=[0.]*n
    for hz,at,decay in notes:
        for i in range(int((at+.05)*44100),n):
            t=i/44100-at-.05
            a[i]+=min(1.,t*400)*math.exp(-t/decay*2.4)*(math.sin(6.283185*hz*t)+.32*math.exp(-t*9)*math.sin(6.283185*hz*3.01*t)+.12*math.exp(-t*22)*math.sin(6.283185*hz*5.4*t))
    k=9000/max(map(abs,a));out=array('h')
    for i,v in enumerate(a):
        x=int(v*k*min(1.,(n-i)/2000));out.append(x);out.append(x)
    return out.tobytes()
def compile_():
    names={r['駅キー']:r for r in old.readrows(docs/'readings.csv')}
    text=dict(FIXED);station=[];final={r['次駅'] for r in old.readrows(docs/'routes.csv') if r['終点放送']=='1'}
    first=lambda r:r['Auto'][len('OnceAuto_'):]
    ends={first(names[k]) for k in final}
    for key,r in sorted(names.items()):
        f=first(r);kana=r['読み'];text['Next_'+f]='次は、%s、%sです。'%(kana,kana)
        text['Soon_'+f]='まもなく、%s、%sです。'%(kana,kana)
        if f in ends:text['End_'+f]='まもなく、終点、%s、%sです。'%(kana,kana)
        line=old.transfer.get(r['駅'],'')
        if line:text['Change_'+f]=line+'は、お乗り換えです。'
        station.append((key,f,int(bool(line)),int(f in ends)))
    trains={};rows=[]
    for s,hail,say,extra,chime,before in services():
        name=trains.setdefault(say,'Train_%02d'%len(trains));text[name]=say
        rows.append((s,chime,hail,name,before,extra))
    bank={'Say%s_%s'%(v,n):dict(text=t,speaker=VOICES[v][0],style=VOICES[v][1]) for n,t in sorted(text.items()) for v in VOICES}
    lines=[[n,'VOICEVOX:'+r['speaker'],r['text']] for n,r in bank.items()]
    lines+=[['Say%s_%s'%(v,n),'自作の音',n] for n in sorted(TUNES) for v in VOICES]
    old.writecsv(out,['ファイル','話者','読み原稿'],lines)
    L=['// Generated by Tools/Routes/voice_script.py.','inline constexpr StationTalk stations[]={']
    L+=['    {"%s","%s",%d,%d},'%x for x in station]+['};','inline constexpr ServiceTalk services[]={']
    L+=['    {"%s","%s","%s","%s",{%s},{%s}},'%(s,c,h,n,three(b),three(x)) for s,c,h,n,b,x in rows]+['};']
    (old.drive/'AnnouncementScript.inl').write_text('\n'.join(L)+'\n')
    print('PASS',len(rows),'services',len(trains),'train lines',len(station),'stations',len(bank),'clips')
def bank():return {r['ファイル']:dict(text=r['読み原稿'],speaker=r['話者'].replace('VOICEVOX:',''),style=dict(VOICES.values()).get(r['話者'].replace('VOICEVOX:',''),-1)) for r in old.readrows(out)}
def render(args):
    i,k=map(int,args.part.split('/'));B=bank();names=sorted(B)[i::k]
    if args.only:names=args.only
    op=old.build_opener(old.ProxyHandler({}));args.notes.mkdir(parents=True,exist_ok=True)
    def call(path,query,body=None):
        url='http://127.0.0.1:%d/%s?%s'%(args.port,path,old.urlencode(query))
        data=b'' if body is None else json.dumps(body).encode()
        with op.open(old.Request(url,data,{'Content-Type':'application/json'}),timeout=160) as f:return f.read()
    made=0
    for n in names:
        r=B[n];dest=old.sounds/(n+'.wav');note=args.notes/(n+'.json');sign=hashlib.sha256(json.dumps(r,sort_keys=True).encode()).hexdigest()
        if dest.exists() and note.exists() and json.loads(note.read_text())['signature']==sign:continue
        q=dict(accent_phrases=[])
        if r['style']<0:frames=tune(r['text'])
        else:
            male=n[3]=='M';q=json.loads(call('audio_query',dict(text=r['text'],speaker=r['style'])))
            if 'nishi_oi' in n:
                for p in q['accent_phrases']:
                    if ''.join(m['text'] for m in p['moras']).startswith('ニシオーイ'):p['accent']=3
                q['accent_phrases']=json.loads(call('mora_pitch',dict(speaker=r['style']),q['accent_phrases']))
            for j,p in enumerate(q['accent_phrases']):
                if p.get('pause_mora'):p['pause_mora']['vowel_length']=.22 if j==0 else .19
            q.update(speedScale=.987 if male else .98,intonationScale=1.03 if male else .906,pitchScale=0. if male else -.008,
                prePhonemeLength=.12,postPhonemeLength=.2,outputSamplingRate=44100,outputStereo=True)
            raw=call('synthesis',dict(speaker=r['style'],enable_interrogative_upspeak='false'),q)
            with wave.open(io.BytesIO(raw)) as w:
                assert (w.getframerate(),w.getsampwidth(),w.getnchannels())==(44100,2,2);frames=w.readframes(w.getnframes())
        peak=max(map(abs,array('h',frames)[::7]));secs=len(frames)/176400
        assert 400<peak and .5<secs<17.,(n,peak,secs)
        tmp=args.notes/(n+'.tmp')
        with wave.open(str(tmp),'wb') as w:w.setparams((2,2,44100,0,'NONE','not compressed'));w.writeframes(frames)
        tmp.replace(dest);note.write_text(json.dumps(dict(signature=sign,seconds=secs,peak=peak,
            moras=''.join(m['text'] for p in q['accent_phrases'] for m in p['moras'])),ensure_ascii=False));made+=1
    print('PART',args.part,'made',made,'of',len(names))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--catalogue',action='store_true');p.add_argument('--render',action='store_true')
    p.add_argument('--port',type=int,default=50121);p.add_argument('--part',default='0/1');p.add_argument('--notes',type=Path,default=Path('/tmp/say'))
    p.add_argument('--only',nargs='+');a=p.parse_args()
    if a.catalogue:compile_()
    if a.render:render(a)
