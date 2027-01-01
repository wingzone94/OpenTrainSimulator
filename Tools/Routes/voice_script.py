"""Composed announcements: short sentences in a female and a male voice that the
game plays one after another. Order of items follows docs/Announcements/order.md;
the wording is written for this game. Nothing is copied from a real recording.

  voice_script.py --catalogue            write the tables and the C++ index
  voice_script.py --script-only          refresh text only, preserving the live service index
  aivis_voice.py                         records the clips
"""
import argparse,csv,hashlib,io,json,re,sys,wave
from array import array
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
import voice_lines as old
root=old.root;docs=old.docs;out=docs/'script.csv'
VOICES={'F':'morioki','M':'fumifumi'} # AivisSpeech, recorded by aivis_voice.py
JR='ジェーアールヒガシニホン'
FIXED={
 'HazawaShin':'新横浜、日吉方面、東急線直通の電車は、お乗り換えです。',
 'HazawaJR':'武蔵小杉、大崎方面、JR線直通の電車は、お乗り換えです。',
 'KosugiJR':'南武線、横須賀線、湘南新宿ライン、東急東横線、目黒線は、お乗り換えです。',
 'KosugiToyoko':'目黒線、JR南武線、横須賀線、湘南新宿ライン、相鉄線直通の電車は、お乗り換えです。',
 'KosugiFujisawa':'南武線、横須賀線、湘南新宿ライン、相鉄線直通の電車、東急東横線、目黒線は、お乗り換えです。',
 'Hail_east':'ほんじつも、'+JR+'をご利用くださいまして、ありがとうございます。',
 'Hail_west':'ほんじつも、ジェーアールニシニホンをご利用くださいまして、ありがとうございます。',
 'Hail_tokai':'ほんじつも、ジェーアールトーカイをご利用くださいまして、ありがとうございます。',
 'Hail_sotetsu':'ほんじつも、ソーテツセンをご利用くださいまして、ありがとうございます。',
 'Hail_hapi':'ほんじつも、ハピラインフクイをご利用くださいまして、ありがとうございます。',
 'Hail_johoku':'ほんじつも、ジョーホクセンをご利用くださいまして、ありがとうございます。',
 'OneMan':'この列車は、ワンマン列車です。運賃は、おおりの際に、運賃箱へお入れください。',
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
 'Solo':'この列車は、ワンマン運転を行っています。',
 'Cut0':'この列車は、次の駅で運転を打ち切ります。この先へお越しのお客様には、ご迷惑をおかけし、申し訳ございません。',
 'Cut1':'お客様にお知らせします。この列車は、次の駅が終点となります。急な行き先の変更を、深くおわびいたします。',
 'Cut2':'この先の運転を取りやめ、次の駅で運転を終了します。お急ぎのところ、誠に申し訳ございません。',
 'Lost':'お忘れ物のないよう、ご注意ください。',
 'Thanks':'ご乗車、ありがとうございました。',
 'LimitAhead':'この先。','LimitStop':'停止。',
 'Signal_70':'減速70。','Signal_45':'注意45。','Signal_25':'警戒25。',
 **{'Limit_%d'%v:'制限%d。'%v for v in range(5,131,5)},
 'Hail_mm':'ほんじつも、ミナトミライセンをご利用くださいまして、ありがとうございます。',
 'Hail_tokyu':'ほんじつも、トーキューセンをご利用くださいまして、ありがとうございます。',
 'Hail_odakyu':'ほんじつも、オダキューセンをご利用くださいまして、ありがとうございます。',
 'Liner':'この列車は、全車両、座席定員制です。ご乗車には、乗車券のほかに、ライナー券が必要です。',
 'Hail_metro':'ほんじつも、トーキョーメトロをご利用くださいまして、ありがとうございます。',
}
# The driver points and calls; one voice, the one of the driver in the radio talks.
DRIVER='yukyu'
POINT={'Time':'時刻、よし。','Doors':'戸閉め、よし。','Go':'出発、進行。','CabGo':'車内信号、進行。','NextStop':'次駅、停車。','NextPass':'次駅、通過。',
 'NextLast':'次駅、終点、停車。','Stop':'停車。','Pass':'通過。','OnTime':'定時。','Mark':'停止位置、よし。'}
def sections(s,legs):
    """Where another line begins on a through train: next station -> words."""
    fast='快速' if 'rapid' in s or s.endswith(('_05','_15000')) and '_tz_' in s or '_ty_' in s and s.endswith('_15000') else '各駅停車'
    if '_tz_' in s:parts=[('落合','トーザイセン、%s、ツダヌマ'%fast),('船橋','ソーブセン、各駅停車、ツダヌマ')]
    elif '_ty_' in s:parts=[('落合','トーヨーコーソクセン直通、%s、トーヨーカツタダイ'%fast),('東海神','トーヨーコーソクセン、%s、トーヨーカツタダイ'%fast)]
    elif re.search('_(eo|yo)_',s):parts=[('新綱島','トーキューセン、急行、オガワマチ')]
    elif '_cy_' in s:parts=[('亀有','ジョーバンセン、各駅停車、トリデ')]
    elif '_cu_' in s:parts=[('北千住','チヨダセン、各駅停車、ヨヨギウエハラ')]
    elif '_qd_' in s:parts=[('新高島' if 'local' in s else 'みなとみらい','ミナトミライセン、%s、モトマチ、チューカガイ'%('トッキュー' if 'tokkyu' in s else 'キューコー' if 'express' in s else 'カクエキテーシャ'))]
    elif '_qu_' in s:parts=[('反町' if 'local' in s else '菊名','トーヨコセン、%s、シブヤ'%('トッキュー' if 'tokkyu' in s else 'キューコー' if 'express' in s else 'カクエキテーシャ'))]
    else:parts=[]
    names=[r['駅名'].split('（')[0] for r in legs];first=int(legs[0]['区間']) if '区間' in legs[0] else 0;out=[]
    for station,words in parts:
        if station in names:out.append((names.index(station),'この電車は、'+words+'行きです。'))
    return out
def services():
    """service id -> (greeting, spoken train, extra sentences after the next stop)"""
    ids=[];first={};last={}
    for r in old.readrows(docs/'routes.csv'):
        ids.append(r['ダイヤ'])if r['ダイヤ'] not in ids else None
        first.setdefault(r['ダイヤ'],r['前駅']);last[r['ダイヤ']]=r['駅名']
    lex=old.lexicon();read={n:k for n,k in lex.values()}
    read.update({'大宮':'オーミヤ','南浦和':'ミナミウラワ','八王子':'ハチオージ','伊豆急下田':'イズキューシモダ','静岡':'シズオカ','高松・出雲市':'タカマツ、およびイズモシ','大阪':'オーサカ','鳥取・倉吉':'トットリ、クラヨシ方面'})
    read.update({'渋谷・新宿方面':'シブヤ、シンジュクホーメン','品川・東京方面':'シナガワ、トーキョーホーメン'})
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
        elif re.search('_(eo|yo)_',s):hail='sotetsu';extra=['Priority','Manner'];kind='トーキューセン直通、各駅停車'
        elif re.search('_(ek|yk)_',s):hail='sotetsu';extra=['Priority','Manner'];kind='ジェーアールセン直通、各駅停車'
        elif '_sd_' in s:kind='特急、アサマゴー';chime='Bell';extra=['Limited','Descent','Manner']
        elif '_su_karuizawa_189' in s or '_st_naoetsu_189' in s:
            kind='特急、アサマゴー' if '_su_' in s else '特急';chime='Bell';extra=['Limited','Banker','Manner']
        elif '_su_' in s:kind='シンエツセン、普通'
        elif '_sn_' in s:hail='shinano';before=['EachStop','Priority','Sudden'];extra=['Manner']
        elif '_my_' in s:hail='toki';chime='Chime';before=['EachStop','Smoke','Manner'];extra=[]
        elif '_tk_' in s:kind='タカサキセン、普通';extra=['Manner']
        elif '_ab_' in s:kind='ナリタセン、普通'
        elif re.search('_t[a-g]_',s) and '_tr_' not in s and '_tc_ogaki_' not in s:
            line=s.split('_')[2];fast='特急、オドリコゴー' if 'odoriko' in s else '新快速' if 'special' in s else '快速' if 'rapid' in s else '快速、アクティー' if s.endswith('atami_215') else '普通'
            hail='east' if line=='ta' else 'tokai' if line in('tb','tc') else 'west'
            kind=fast if 'odoriko' in s else ('トーカイドーセン、' if line<'td' else 'ジェーアールキョートセン、コーベセン直通、' if line=='td' else 'サンヨーホンセン、')+fast
            extra=['Limited','Smoke','Manner'] if 'odoriko' in s else ['Priority','Manner'];chime='Bell' if 'odoriko' in s else 'Chime' if line=='td' else ''
            if 'odoriko' in s:end='伊豆急下田'
            limited={'ta_tokai':('特急、トーカイ','静岡'),'_sunrise_':('シンダイ特急、サンライズセト、ならびに、サンライズイズモ','高松・出雲市'),'tc_shinano':('特急、シナノ','大阪'),
                     'tc_hida':('特急、ヒダ','大阪'),'td_hakuto':('特急、スーパーハクト','鳥取・倉吉')}
            for key,(name,place) in limited.items():
                if key in s:kind,end,extra,chime=name,place,['Limited','Smoke','Manner'],'Bell'
        elif re.search('_(kt|kr|ku|mo|mi|mr|yh|ch|az|ce|cs|sh|cw|cn|om|oo|cl|tz|nb|ty|hc|og|od|ou|oe|ow|of|oz|ot|oy|cy|cu|jk|jn|ln|lu|lx|lt|lb|qd|qu|qa|qb|qm|qn)_',s):
            line=s.split('_')[2];extra=['Priority','Manner']
            fast='中央特快' if 'special' in s else '快速' if 'rapid' in s or line=='tz' and s.endswith(('_05','_15000')) or line=='ty' and s.endswith('_15000') else ''
            kind,end={'kt':('ケイヒントーホクセン、',"大船"),'kr':('ケイヒントーホクセン、','大船'),'ku':('ケイヒントーホクセン、','大宮'),'mo':('ヤマノテセン、','渋谷・新宿方面'),'mr':('ヤマノテセン、','渋谷・新宿方面'),
                'mi':('ヤマノテセン、','品川・東京方面'),'yh':('ヨコハマセン、','八王子'),'ch':('チューオーセン、','高尾'),'az':('特急、アズサ','松本'),'ce':('チューオーセン、','甲府'),
                'cs':('チューオーセン、','松本'),'sh':('シノノイセン、','長野'),'cw':('チューオーセン、','中津川'),'cn':('チューオーセン、','塩尻'),'om':('オーメセン、','青梅'),
                'oo':('オーメセン、','奥多摩'),'cl':('チューオー、ソーブセン、','千葉'),'tz':('トーザイセン直通、','津田沼'),'nb':('ナンブシセン、','浜川崎'),
                'ty':('トーザイセン、トーヨーコーソクセン直通、','東葉勝田台'),'hc':('サガミセン、ヨコハマセン直通、','八王子'),'og':('トーカイドーセン、','大垣'),
                'od':('オダキューセン、','小田原'),'ou':('オダキューセン、','新宿'),'oe':('エノシマセン、','藤沢'),'ow':('エノシマセン、','相模大野'),'of':('エノシマセン、','片瀬江ノ島'),'oz':('エノシマセン、','藤沢'),
                'ot':('タマセン、','唐木田'),'oy':('タマセン、','新百合ヶ丘'),'cy':('チヨダセン、ジョーバンセン直通、','取手'),'cu':('ジョーバンセン、チヨダセン直通、','代々木上原'),
                'jk':('ジョーバンセン、','取手'),'jn':('ジョーバンセン、','上野'),'ln':('','小田原'),'lx':('','小田原'),'lu':('','新宿'),'lt':('','東京'),'lb':('','東京'),'qm':('メグロセン、','日吉'),'qn':('メグロセン、','目黒'),'qd':('トーヨコセン、ミナトミライセン直通、','元町・中華街'),'qu':('ミナトミライセン、トーヨコセン直通、','渋谷'),'qa':('トーヨコセン、','桜木町'),'qb':('トーヨコセン、','渋谷')}[line]
            if line in('mo','mi','mr'):kind=kind.rstrip('、');extra=['Priority','Manner']
            elif line=='az':chime='Bell';extra=['Limited','Smoke','Manner']
            elif 'shinano' in s:kind='特急、シナノ';end='長野';chime='Bell';extra=['Limited','Smoke','Manner']
            elif 'tokkyu' in s:kind+='特急'
            elif 'romance' in s:kind='特急、ロマンスカー';chime='Bell';extra=['Limited','Smoke','Manner']
            elif 'shonan' in s:kind='特急、ショーナン';chime='Bell';extra=['Limited','Smoke','Manner']
            elif 'liner' in s:
                # The names of the time: home bound to Odawara, good morning to Shinjuku.
                kind={'ln':'ホームライナーオダワラ','lu':'オハヨーライナーシンジュク'}.get(line,'ショーナンライナー');chime='Bell';extra=['Liner','Smoke','Manner']
            else:kind+=('快速急行' if fast and line in('od','ou','oe','ow') else fast) or ('急行' if 'express' in s else '各駅停車' if line in('kt','kr','ku','ch','cl','tz','ty','od','ou','oe','ow','of','oz','ot','oy','cy','cu','qd','qu','qa','qb','qm','qn') else '普通')
            hail='mm' if line=='qu' else 'tokyu' if line in('qd','qa','qb','qm','qn') else 'tokai' if line in('cw','cn') or line=='sh' and 'shinano' in s else 'west' if line=='og' else 'metro' if line in('ty','cy') else 'odakyu' if line in('od','ou','oe','ow','of','oz','ot','oy') else 'east'
            if line in('nb','oo','cn','qd','qu','qm','qn') and 'shinano' not in s:extra=['OneMan']+extra
        elif '_tc_ogaki_' in s:hail='west';kind='トーカイドーセン、普通';end='姫路';extra=['Priority','Manner']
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
        yield s,'Hail_'+hail,('この列車は、' if '_jh_' in s or '特急、' in kind+'、' and not re.search('^svc_so_|_q[duabmn]_',s) else 'この電車は、')+kind+'、'+read[end]+'行きです。',extra,chime,before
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
def compile_(script_only=False):
    old.lexicon() # adds the interchanges of the city lines to old.transfer
    names={r['駅キー']:r for r in old.readrows(docs/'readings.csv')}
    text=dict(FIXED);station=[];final={r['次駅'] for r in old.readrows(docs/'routes.csv') if r['終点放送']=='1'}
    first=lambda r:r['Auto'][len('OnceAuto_'):]
    ends={first(names[k]) for k in final}
    ends.add('cc_otsuki')
    for key,r in sorted(names.items()):
        f=first(r);kana=r['読み'];text['Next_'+f]='次は、%s、%sです。'%(kana,kana)
        text['Soon_'+f]='まもなく、%s、%sです。'%(kana,kana)
        if f in ends:text['End_'+f]='まもなく、終点、%s、%sです。'%(kana,kana)
        # Historical readings use the short name. Transfer data uses the full sign.
        station_name='明治神宮前＜原宿＞' if r['駅']=='明治神宮前' else r['駅']
        line=old.transfer.get(station_name,'')
        if line:text['Change_'+f]=line+'は、お乗り換えです。'
        if f=='musashi_kosugi':text['Change_'+f]='南武線、湘南新宿ライン、相鉄線直通の電車、東急東横線、目黒線は、お乗り換えです。'
        station.append((key,f,int(bool(line)),int(f in ends)))
    trains={};rows=[];legs={}
    for r in old.readrows(docs/'routes.csv'):legs.setdefault(r['ダイヤ'],[]).append(r)
    for s,hail,say,extra,chime,before in services():
        name=trains.setdefault(say,'Train_%02d'%len(trains));text[name]=say
        later=[]
        for call,words in sections(s,legs[s]):
            other=trains.setdefault(words,'Train_%02d'%len(trains));text[other]=words;later.append((call,other))
        rows.append((s,chime,hail,name,before,extra,','.join('{%d,"%s"}'%x for x in (later+[(0,'')]*2)[:2])))
    text.update({'Train_Otsuki': 'この電車は、チューオーセン、快速、オーツキ行きです。', 'Train_TokyoRapid': 'この電車は、チューオーセン、快速、トーキョー行きです。', 'Train_JobanOdawara': 'この電車は、チヨダセン、オダキューセン直通、各駅停車、オダワラ行きです。', 'Train_JobanTama': 'この電車は、チヨダセン、オダキュータマセン直通、各駅停車、カラキダ行きです。'})
    bank={'Say%s_%s'%(v,n):dict(text=t,speaker=VOICES[v]) for n,t in sorted(text.items()) for v in VOICES}
    bank.update({'SayD_'+n:dict(text=t,speaker=DRIVER) for n,t in sorted(text.items()) if n.startswith(('Limit','Signal_')) and n!='Limited'})
    bank.update({'SayD_Point_'+n:dict(text=t,speaker=DRIVER) for n,t in sorted(POINT.items())})
    lines=[[n,'AivisSpeech:'+r['speaker'],r['text']] for n,r in bank.items()]
    lines+=[['Say%s_%s'%(v,n),'自作の音',n] for n in sorted(TUNES) for v in VOICES]
    old.writecsv(out,['ファイル','話者','読み原稿'],lines)
    if script_only:
        print('Script rows',len(lines))
        return
    L=['// Generated by Tools/Routes/voice_script.py.','inline constexpr StationTalk stations[]={']
    if 'cc_tokyo' not in names:station.append(('cc_tokyo','tokyo',1,1))
    L+=['    {"%s","%s",%d,%d},'%x for x in station]+['};','inline constexpr ServiceTalk services[]={']
    L+=['    {"%s","%s","%s","%s",{%s},{%s},{%s}},'%(s,c,h,n,three(b),three(x),l) for s,c,h,n,b,x,l in rows]+['#include "ThroughSpeech.inl"','};']
    (old.drive/'AnnouncementScript.inl').write_text('\n'.join(L)+'\n')
    print('PASS',len(rows),'services',len(trains),'train lines',len(station),'stations',len(bank),'clips')
if __name__=='__main__':
    p=argparse.ArgumentParser()
    mode=p.add_mutually_exclusive_group()
    mode.add_argument('--catalogue',action='store_true')
    mode.add_argument('--script-only',action='store_true')
    a=p.parse_args()
    if a.catalogue or a.script_only:compile_(a.script_only)
