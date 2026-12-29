"""Record the announcements and the incident talk with the local AivisSpeech
engine (already listening on 127.0.0.1:10101; nothing leaves the computer).

  aivis_voice.py OUT --plan                check every reading, record nothing
  aivis_voice.py OUT --set say|radio [--only PREFIX ...] [--limit N]

Sentences go in ordinary spelling, which the BERT based voice reads best. The
station names in them are then replaced by the reading of readings.csv with the
fall of docs/Announcements/accents.csv (partly the engine's dictionary, partly
estimated). Finished clips are kept, so a run can be stopped and continued.
"""
import argparse,array,csv,hashlib,io,json,math,re,shutil,sys,time,wave
from pathlib import Path
from urllib.parse import urlencode
from urllib.request import Request,ProxyHandler,build_opener
sys.path.insert(0,str(Path(__file__).parent))
import radio_render as rr
REPO=Path(__file__).resolve().parents[2];DOCS=REPO/'docs/Announcements';RATE=44100
SAY={'F':('morioki','ノーマル',.9),'M':('fumifumi','ノーマル',.837),'D':('yukyu','ノーマル',.8)}   # voice, style, speed
LEVEL={'F':1660/32768,'M':1530/32768,'D':1700/32768}                                    # as the recordings they replace
PLAIN={ # katakana of script.csv -> ordinary spelling
 **dict(p.split('=') for p in '''ジェーアールヒガシニホン=JR東日本 ジェーアールニシニホン=JR西日本 ジェーアールトーカイ=JR東海 ソーテツセン=相鉄線 ハピラインフクイ=ハピラインふくい ジョーホクセン=城北線
シナノテツドー=しなの鉄道 エチゴトキメキテツドー=えちごトキめき鉄道 おきゃくさま=お客さま ほんじつ=本日 ふきん=付近 ヨコカワ=横川 カルイザワ=軽井沢
ヨコスカセン=横須賀線 ソーブセン=総武線 ズシ=逗子 ナリタクーコー=成田空港 カシマジングー=鹿島神宮 キミツ=君津 タテヤマ=館山 カズサイチノミヤ=上総一ノ宮 オーハラ=大原 カツウラ=勝浦 オオフナ=大船 トーキョー=東京 チバ=千葉
クリハマ=久里浜 ヨコハマセン=横浜線 シンヨコハマセン=新横浜線 ヨコハマ=横浜 ツーキンキューコー=通勤急行 エビナ=海老名 ダイショウジ=大聖寺 フクイ=福井 ヌマヅ=沼津 ネギシセン=根岸線 オーミヤ=大宮 ミナミウラワ=南浦和 ハチオージ=八王子
ウノミナトセン=宇野みなと線 ウノ=宇野 ナリタセン=成田線 ナリタ=成田 タカサキセン=高崎線 タカサキ=高崎 アサマゴー=あさま号 シンエツセン=信越線 ナガノデンテツセン=長野電鉄線 ナガノ=長野 ナオエツ=直江津 トーキュー=東急 オガワマチ=小川町
ジェーアールセン=JR線 カワゴエセン=川越線 カワゴエ=川越 オカヤマ=岡山 ウエノ=上野 トーカイドーセン=東海道線 アタミ=熱海 アクティー=アクティー オドリコゴー=踊り子号 イズキューシモダ=伊豆急下田 ハママツ=浜松 マイバラ=米原
ジェーアールキョートセン=JR京都線 コーベセン=神戸線 ヒメジ=姫路 サンヨーホンセン=山陽本線 ヒロシマ=広島 シモノセキ=下関 サガミセン=相模線 ハシモト=橋本 ツルミセン=鶴見線 オーギマチ=扇町 ウミシバウラ=海芝浦 コセーセン=湖西線 オーミシオツ=近江塩津
ヤマトジセン=大和路線 ジェイアールナンバ=JR難波 トーカイ=東海 シズオカ=静岡 シンダイ=寝台 サンライズセト=サンライズ瀬戸 サンライズイズモ=サンライズ出雲 タカマツ=高松 イズモシ=出雲市 シナノ=しなの オーサカカンジョーセン=大阪環状線 オーサカ=大阪 ヒダ=ひだ スーパーハクト=スーパーはくと
トットリ=鳥取 クラヨシ=倉吉 ビワジマ=枇杷島 フジサワ=藤沢 オダキューセン=小田急線 オダキュー=小田急 アイアール=IR イシカワテツドーセン=いしかわ鉄道線 クズリューセン=九頭竜線 ホクリクシンカンセン=北陸新幹線 メーテツイヌヤマセン=名鉄犬山線 ちかてつツルマイセン=地下鉄鶴舞線
ちかてつセン=地下鉄線 ちかてつ=地下鉄 エノシマデンテツ=江ノ島電鉄 ホクリクセン=北陸線 ケーハンセン=京阪線 ナンブシセン=南武支線 ナンブセン=南武線 ケイセイセン=京成線 ブルーライン=ブルーライン ケイヒントーホクセン=京浜東北線 サイキョーセン=埼京線 コウミセン=小海線
シンカンセン=新幹線 チチブテツドーセン=秩父鉄道線 ニホンカイヒスイライン=日本海ひすいライン ホクホクセン=ほくほく線 ジョーエツセン=上越線 ウエダデンテツセン=上田電鉄線 カクエキテーシャ=各駅停車 ケイキューセン=京急線 ムサシノセン=武蔵野線 ヤマノテセン=山手線 ヒビヤセン=日比谷線
メグロセン=目黒線 マルノウチセン=丸ノ内線 オーイマチセン=大井町線 ユーラクチョーセン=有楽町線 リンカイセン=りんかい線 オゴセセン=越生線 ギンザセン=銀座線 ハンゾーモンセン=半蔵門線 チューオーセン=中央線 シンジュクセン=新宿線 ケーオーセン=京王線 イズミノセン=いずみ野線
ソーテツ=相鉄 エノシマセン=江ノ島線 アコーセン=赤穂線 ジェーアールタカラヅカセン=JR宝塚線 トーザイセン=東西線 イトーセン=伊東線 ミノブセン=身延線 フクエンセン=福塩線 タカヤマセン=高山線 バンタンセン=播但線 キシンセン=姫新線 ゲイビセン=芸備線 ガントクセン=岩徳線 カコガワセン=加古川線
ゴテンバセン=御殿場線 ハクビセン=伯備線 クサツセン=草津線 ナラセン=奈良線 サガノセン=嵯峨野線 クレセン=呉線 カンサイセン=関西線 イイダセン=飯田線 アイチカンジョーテツドーセン=愛知環状鉄道線 タルミテツドーセン=樽見鉄道線 シエーチカテツセン=市営地下鉄線 ツヤマセン=津山線
ヤマグチセン=山口線 ウベセン=宇部線 ミナトミライセン=みなとみらい線 セトオーハシセン=瀬戸大橋線 シズテツセン=静鉄線
キンテツセン=近鉄線 ナンカイセン=南海線 ハンワセン=阪和線 ワカヤマセン=和歌山線 オーサカヒガシセン=おおさか東線
トーキョーメトロ=東京メトロ ケイヒントーホクセン=京浜東北線 ヤマノテセン=山手線 シンジュク=新宿 シナガワ=品川 ホーメン=方面 チューオー、ソーブセン=中央・総武線 チューオーセイセン=中央西線 チューオーセン=中央線
カクエキテーシャ=各駅停車 マツモト=松本 コーフ=甲府 シノノイセン=篠ノ井線 シナノ=しなの ナガノ=長野 ナカツガワ=中津川 シオジリ=塩尻 オーメセン=青梅線 オーメ=青梅 オクタマ=奥多摩 ツダヌマ=津田沼 チバ=千葉
ハマカワサキ=浜川崎 トーヨーコーソクセン=東葉高速線 トーヨーカツタダイ=東葉勝田台 アズサ=あずさ オーガキ=大垣 オオフナ=大船 タカオ=高尾 タマトシモノレール=多摩都市モノレール チバトシモノレール=千葉都市モノレール
ミドースジセン=御堂筋線 ポートライナー=ポートライナー ロッコーライナー=六甲ライナー カイガンセン=海岸線 サンヨーデンテツセン=山陽電鉄線 モモタローセン=桃太郎線 カベセン=可部線 サンインセン=山陰線 カゴシマセン=鹿児島線 ミネセン=美祢線 オノダセン=小野田線
オーミテツドーセン=近江鉄道線 イズハコネテツドーセン=伊豆箱根鉄道線 エンシューテツドーセン=遠州鉄道線 テンリューハマナコテツドーセン=天竜浜名湖鉄道線 オーイガワテツドーセン=大井川鐵道線 ガクナンデンシャセン=岳南電車線 タケトヨセン=武豊線 ヨーローテツドーセン=養老鉄道線
チズキューコーセン=智頭急行線 ミズシマリンカイテツドーセン=水島臨海鉄道線 ニシキガワセーリューセン=錦川清流線 ワダミサキセン=和田岬線 ハンキューセン=阪急線 ハンシンセン=阪神線 トーキューセン=東急線 トーキュー=東急 トーヨコセン=東急東横線 トーキュー、トーヨコセン=東急東横線 トーブ、アーバンパークライン=東武アーバンパークライン
ショーナンモノレール=湘南モノレール ショーナンシンジュクライン=湘南新宿ライン ケイヨーセン=京葉線 ウツノミヤセン=宇都宮線 ナンボクセン=南北線 チヨダセン=千代田線 アサクサセン=浅草線 ミタセン=三田線 フクトシンセン=副都心線 オーエドセン=大江戸線 ジョーバンセン=常磐線 ソトボーセン=外房線 ウチボーセン=内房線 メーテツセン=名鉄線 ジョーホクセン=城北線
トーキョーモノレール=東京モノレール ツクバエクスプレスセン=つくばエクスプレス線 トデン=都電 アラカワセン=荒川線 フジサンロクデンキテツドーセン=富士山麓電気鉄道線 シブヤ=渋谷
ジョーバンセン=常磐線 オダワラセン=小田原線 タマセン=多摩線 イズハコネテツドー=伊豆箱根鉄道 ダイユーザンセン=大雄山線 ハコネトザンセン=箱根登山線 デンエントシセン=田園都市線
スカイツリーライン=スカイツリーライン アーバンパークライン=アーバンパークライン カナマチセン=金町線 マツドセン=松戸線 リューテツ=流鉄 ナガレヤマセン=流山線 カントーテツドー=関東鉄道 ジョーソーセン=常総線
イズミノセン=いずみ野線 ケイセイ=京成 トーブ=東武 トリデ=取手 ヨヨギウエハラ=代々木上原 カタセエノシマ=片瀬江ノ島 カラキダ=唐木田 シンユリガオカ=新百合ヶ丘 サガミオーノ=相模大野 オダワラ=小田原
ロマンスカー=ロマンスカー ショーナンライナー=湘南ライナー ホームライナーオダワラ=ホームライナー小田原 オハヨーライナーシンジュク=おはようライナー新宿 ショーナン=湘南 サガミハラセン=相模原線 ケイオー=京王 トッキュー=特急 キューコー=急行 ミナトミライセン=みなとみらい線 モトマチ、チューカガイ=元町・中華街 タマガワセン=多摩川線 イノカシラセン=井の頭線 グリーンライン=グリーンライン'''.split())}
# whole stretches between commas that the engine misreads or cuts badly
SEG={ # the engine reads 行って as itte
 'この先の区間で速度規制を行っています':"コノサキノク'カンデ/ソクドキ'セエオ/オコナッテイマ'ス",
 'ホームドアの点検を行っています':"ホオムド'アノ/テンケンオ'/オコナッテイマ'ス",
 'ホームドアの点検を行っているため':"ホオムド'アノ/テンケンオ'/オコナッテイル'タメ",
 '安全の確認を行っておりますので':"アンゼンノ'/カクニンオ'/オコナッテオリマ'スノデ",
 '線路と車両の点検を行っておりますので':"セ'ンロト/シャリョオノ'/テンケンオ'/オコナッテオリマ'スノデ",
 '線路の点検を行っております':"セ'ンロノ/テンケンオ'/オコナッテオリマ'ス",
 '車両の点検を行っておりますので':"シャリョオノ'/テンケンオ'/オコナッテオリマ'スノデ",
 'ワンマン運転を行っています':"ワンマンウ'ンテンオ/オコナッテイマ'ス",
'上野行きです':"ウエノイキデ'ス",'直江津行きです':"ナオエツイキデ'ス",'枇杷島行きです':"ビワジマイキデ'ス",'倉吉方面行きです':"クラヨシホオメンイキデ'ス",
 '新宿方面行きです':"シンジュクホオメンイキデ'ス",'東京方面行きです':"トオキョオホオメンイキデ'ス",
 '海芝浦行きです':"ウミシバウライキデ'ス",'鹿島神宮行きです':"カシマジングウイキデ'ス",'上総一ノ宮行きです':"カズサイチノミヤイキデ'ス",'JR難波行きです':"ジェイアアルナンバイキデ'ス",
 '線路上に置き石':"センロジョ'オニ/オキイシ'",'小田急':"オダキュウ'",'東急':"トオキュウ'",'アクティー':"ア'クティイ",
 '軽井沢では':"カルイザワデ'ワ",'軽井沢の間は':"カルイザワノ'/アイダワ'",'おおさか東線は':"オオサカヒガシセンワ'",'近鉄線は':"キンテツセンワ'",'南海線は':"ナンカイセンワ'",'阪和線':"ハンワセン'",'阪和線は':"ハンワセンワ'",'和歌山線':"ワカヤマセン'",'和歌山線は':"ワカヤマセンワ'",
 '横川では':"ヨコカワデ'ワ",'横川までは':"ヨコカワマ'デワ",'湖西線':"コセエセン'",'湖西線は':"コセエセンワ'",'お降りの際に':"オオリノサ'イニ",
 '常磐線':"ジョオバンセン'",'快速':"カイソク'",'カイソク':"カイソク'",
 '中央西線':"チュウオオセエセン'",'中央西線は':"チュウオオセエセンワ'",'東横線':"トオヨコセン'",'東横線は':"トオヨコセンワ'",'武豊線':"タケトヨセン'",'武豊線は':"タケトヨセンワ'",
 'サンライズ瀬戸':"サンライズセ'ト",'サンライズ出雲':"サンライズイ'ズモ",'4号車と':"ヨンゴ'オシャト",'5号車です':"ゴゴ'オシャデス",'スーパーはくと':"スウパアハ'クト"}
LONG=sorted(PLAIN,key=len,reverse=True);RX=re.compile('|'.join(map(re.escape,LONG)))
VOW={c:v for v,s in zip('アイウエオ',('アカガサザタダナハバパマヤャラワァ','イキギシジチニヒビピミリィ','ウクグスズツヌフブプムユュルヴゥ','エケゲセゼテデネヘベペメレェ','オコゴソゾトドノホボポモヨョロヲォ')) for c in s}
def plain(t):return RX.sub(lambda m:PLAIN[m[0]],t).replace('お降りの方は','おおりのかたは').replace('お降り','おおり')
def phon(k):
    """Reading as spoken: long vowels written out, but Ura and Ue keep their U."""
    out=''
    for i,c in enumerate(k):
        v=VOW.get(out[-1:],'')
        out+=v if c=='ー' else 'オ' if c=='ウ' and v=='オ' and k[i-1:i+2] not in ('ノウラ','ノウエ') else c
    return out.replace('ヅ','ズ').replace('ヂ','ジ')
def moras(k):return re.findall('.[ァィゥェォャュョ]?',k)
def fall(k,a):m=moras(k);return ''.join(m[:a])+"'"+''.join(m[a:])
def rows(name):return list(csv.DictReader((DOCS/name).open(encoding='utf-8-sig')))
def stations():
    acc={(r['駅'],r['読み']):int(r['アクセント']) for r in rows('accents.csv')};out={}
    for r in rows('readings.csv'):
        out.setdefault(r['Auto'][len('OnceAuto_'):],(re.sub('（.*?）','',r['駅']),phon(r['読み']),acc[r['駅'],r['読み']]))
    return out
def fixes(t):return {i:SEG[x] for i,x in enumerate(re.split('[、。]',t)) if x in SEG}
def hira(k):
    """The driver's voice drops parts of names it is given in kanji."""
    return ''.join(chr(ord(c)-96) if 'ァ'<=c<='ヶ' else c for c in k)
def station(kana,a,tail=''):
    """AquesTalk style notation of a name, alone or before desu / eki."""
    n=len(moras(kana))
    if tail=='デス':return fall(kana+'デス',a or n+1)
    if tail=='エキ':
        last=moras(kana)[-1];n-=last in 'ンッ' or n>1 and last in 'アイウエオ' and VOW.get(moras(kana)[-2][-1])in(last,'ア' if last=='イ' else last)
        return fall(kana+'エキノ',n)
    return fall(kana,a or n)
def clips(which):
    """name -> role, sentence, {punctuated segment: notation}, reading to check"""
    S=stations();out={}
    if which=='say':
        for r in rows('script.csv'):
            n=r['ファイル'];t=r['読み原稿']
            if r['話者']=='自作の音':continue
            kind,_,key=n[5:].partition('_')
            if kind in ('Next','Soon','End'):
                ja,kana,a=S[key];head={'Next':'次は、','Soon':'まもなく、','End':'まもなく、終点、'}[kind];k=head.count('、')
                out[n]=(n[3],head+ja+'、'+ja+'です。',{k:station(kana,a),k+1:station(kana,a,'デス')},t)
            else:p=plain(t);out[n]=(n[3],p,fixes(p),t)
    else:
        for r in rows('radio.csv'):
            n=r['ファイル'];t=r['台詞'];role=n.split('_')[1]
            if n.startswith('Radio_D_Where_'):
                ja,kana,a=S[n[14:]];out[n]=(role,'ただいま、'+hira(kana)+'駅の手前です。',{1:station(kana,a,'エキ')+"/テマエデ'ス"},t)
            else:out[n]=(role,t,fixes(t),t)
    return out
class Engine:
    def __init__(self,port=10101):
        self.op=build_opener(ProxyHandler({}));self.url='http://127.0.0.1:%d/'%port
        self.styles=[(s['name'],t['name'],t['id']) for s in json.loads(self.call('speakers')) for t in s['styles']]
    def call(self,path,query=None,body=None):
        data=None if query is None else b'' if body is None else json.dumps(body).encode()
        with self.op.open(Request(self.url+path+('?'+urlencode(query) if query else ''),data,{'Content-Type':'application/json'}),timeout=600) as f:return f.read()
    def voice(self,who,how):
        own=[s for s in self.styles if who.lower() in s[0].lower()];assert own,who
        return next((i for _,t,i in own if t.lower()==how.lower()),own[0][2])
    def query(self,text,voice,fixed):
        q=json.loads(self.call('audio_query',dict(text=text,speaker=voice)))
        if fixed:
            segs=[[]]
            for p in q['accent_phrases']:
                segs[-1].append(p)
                if p['moras'][-1]['text'] in ',.!?、。' or p.get('pause_mora'):segs.append([])
            segs=[s for s in segs if s]
            for i,note in fixed.items():
                new=json.loads(self.call('accent_phrases',dict(text=note,speaker=voice,is_kana='true')))
                end=segs[i][-1];stop=[m for m in end['moras'] if m['text'] in ',.!?、。']
                new[-1]['moras']+=stop;new[-1]['pause_mora']=end.get('pause_mora');segs[i]=new
            q['accent_phrases']=[p for s in segs for p in s]
        P=q['accent_phrases'];i=0
        while i+1<len(P): # "kudasai mashite" is one word
            a,b=(''.join(m['text'] for m in x['moras']) for x in P[i:i+2])
            if a.endswith('クダサイ') and b.startswith('マシテ'):P[i+1]['accent']=len(P[i]['moras'])+1;P[i+1]['moras']=P[i]['moras']+P[i+1]['moras'];del P[i]
            i+=1
        return q
def spoken(q):return ''.join(m['text'] for p in q['accent_phrases'] for m in p['moras'] if m['text'] not in ',.!?、。')
def same(k):return re.sub('(?<=[エケゲセゼテデネヘベペメレェ])イ','エ',phon(k))
def missing(t,q):
    """Words written in katakana in the script that are not heard as written."""
    raw=spoken(q);said=same(raw);return [w for w in re.findall('[ァ-ヴー]{2,}',t) if same(w) not in said and w not in raw]
def show(q):return ' '.join(''.join(m['text'] for m in p['moras'][:p['accent']])+'＼'+''.join(m['text'] for m in p['moras'][p['accent']:]) for p in q['accent_phrases'])
FAST={'F':10.,'M':8.5,'D':99.}           # announcements: the usual pace is 7.4 and 5.6
PACE=8.;PAUSE={'、':.26}   # driver: morae a second without silence, seconds between phrases
def speech(x):
    """First and last sounding sample, seconds of sound, longest silence inside."""
    k=RATE//50;e=[sum(s*s for s in x[i:i+k])/k for i in range(0,len(x)-k+1,k)];top=sorted(e)[int(len(e)*.95)]*10**-2.2 # room noise lies about 26 dB down
    on=[i for i,v in enumerate(e) if v>top]
    while len(on)>8 and on[3]-on[0]>5:del on[0] # a lone breath before the first word
    gaps=[b-a for a,b in zip(on,on[1:]) if b-a>7]
    return on[0]*k,(on[-1]+1)*k,(on[-1]-on[0]+1-sum(gaps))/50.,max(gaps,default=0)/50.
def synthesis(E,v,q,speed,pre,post):
    q=dict(q,outputSamplingRate=RATE,outputStereo=False,speedScale=speed,prePhonemeLength=pre,postPhonemeLength=post)
    with wave.open(io.BytesIO(E.call('synthesis',dict(speaker=v),q))) as w:
        assert (w.getframerate(),w.getsampwidth(),w.getnchannels())==(RATE,2,1);raw=array.array('h',w.readframes(w.getnframes()))
    return [s/32768. for s in raw]
DONE={}
def phrases(E,v,q,text,speed):
    """The driver's voice rushes whatever follows a comma: speak phrase by phrase,
    measure each one and try again until its pace is right."""
    segs=[[]]
    for p in q['accent_phrases']:
        segs[-1].append(p)
        if p['moras'][-1]['text'] in ',.!?、。':segs.append([])
    segs=[s for s in segs if s];words=[t for t in re.split('(?<=[、。？！])',text) if t]
    assert len(segs)==len(words),(text,len(segs));out=[0.]*int(.06*RATE)
    for i,(seg,word) in enumerate(zip(segs,words)):
        one=dict(q,accent_phrases=seg,kana=word);key=word+show(one)
        if key not in DONE:
            n=len(moras(spoken(one)));rate=speed;best=None
            for _ in range(4):
                x=synthesis(E,v,one,rate,.05,.12);a,b,sec,gap=speech(x);pace=n/sec
                lost=pace*speed/rate>10.5 and one['kana']==word
                if lost:one=dict(one,kana=hira(spoken(one))+'。') # it left something out
                off=abs(math.log(pace/PACE))+max(0.,gap-.2)*2
                if best is None or off<best[0]:
                    loud=math.sqrt(sum(s*s for s in x[a:b])/(b-a));a=max(0,a-int(.06*RATE));best=(off,pace,[s*.1/max(loud,1e-4) for s in x[a:b+int(.08*RATE)]])
                if off<.12:break
                rate=speed if lost else min(1.3,max(.6,rate*(PACE/pace)**.8))
            y=best[2];k=int(.01*RATE)
            for j in range(k):y[j]*=j/k;y[-1-j]*=j/k
            DONE[key]=(y,best[1])
        out+=DONE[key][0]+[0.]*int((.12 if i==len(words)-1 else PAUSE.get(word[-1],.42))*RATE)
    return out
def main():
    p=argparse.ArgumentParser();p.add_argument('out',type=Path);p.add_argument('--set',choices=('say','radio'),default='say')
    p.add_argument('--plan',action='store_true');p.add_argument('--only',nargs='+');p.add_argument('--limit',type=int);a=p.parse_args()
    a.out.mkdir(parents=True,exist_ok=True);E=Engine();C=clips(a.set)
    names=[n for n in sorted(C) if not a.only or any(n.startswith(x) for x in a.only)]
    if a.plan:
        with (a.out/('plan_%s.csv'%a.set)).open('w',encoding='utf-8-sig',newline='') as f:
            bad=[];w=csv.writer(f);w.writerow(['ファイル','原稿','漢字の文','読み','高さの下がり目'])
            for n in names:
                role,text,fixed,t=C[n]
                if n.startswith('SayM_'):continue
                q=E.query(text,E.voice('morioki','ノーマル'),fixed);w.writerow([n,t,text,spoken(q),show(q)]);bad+=[(n,x) for x in missing(t,q)]
        print('FAIL' if bad else 'PASS','planned',a.set,len(names),len(bad),bad[:60]);return
    made=0;reused=0;said=0.;t0=time.time()
    TAKES={json.loads(f.read_text())['signature']:f.stem for f in sorted(a.out.glob('*.json'))}
    for n in names:
        role,text,fixed,_=C[n];wav=a.out/(n+'.wav');note=a.out/(n+'.json')
        if a.set=='say':who,how,speed=SAY[role];band,hiss=None,0.
        else:(who,how,band,hiss),speed=rr.VOICES[role],.8
        own=role=='D'
        sign=hashlib.sha256(json.dumps([text,sorted(fixed.items()),who,how,speed,band,hiss]+(['phrases 2',PACE,PAUSE] if own else [])).encode()).hexdigest()
        if wav.exists() and note.exists() and json.loads(note.read_text())['signature']==sign:continue
        twin=TAKES.get(sign) # the same words by the same voice under another name
        if twin and (a.out/(twin+'.wav')).exists() and json.loads((a.out/(twin+'.json')).read_text())['signature']==sign: # it may have been recorded anew since
            for e in ('.wav','.json'):shutil.copyfile(a.out/(twin+e),a.out/(n+e))
            reused+=1;continue
        v=E.voice(who,how);q=E.query(text,v,fixed)
        ends=(.12,.2) if a.set=='say' else (.05,.12)
        x=phrases(E,v,q,text,speed) if own else synthesis(E,v,q,speed,*ends)
        if a.set=='say' and n[5:].split('_')[0] in ('Next','Soon','End','Solo'):
            # Names with whispered vowels come out hurried: say those a little slower.
            fast=lambda y:len(moras(spoken(q)))/speech(y)[2]
            if fast(x)>FAST[role]:
                y=synthesis(E,v,q,speed*.85,*ends);print('again',n,text,'%.1f -> %.1f'%(fast(x),fast(y)),flush=True);x=min((x,y),key=fast)
        x=rr.line(x,band,hiss,n);loud=math.sqrt(sum(s*s for s in x)/len(x));top=max(map(abs,x))
        want=LEVEL[role] if a.set=='say' else .12;gain=min(want/max(loud,1e-4),.89/max(top,1e-4))
        pcm=array.array('h',(int(s*gain*32767) for s in x))
        if a.set=='say':pcm=array.array('h',(s for s in pcm for _ in (0,1)))
        tmp=a.out/(n+'.tmp')
        with wave.open(str(tmp),'wb') as w:w.setparams((2 if a.set=='say' else 1,2,RATE,0,'NONE','not compressed'));w.writeframes(pcm.tobytes())
        tmp.replace(wav);note.write_text(json.dumps(dict(signature=sign,text=text,reading=spoken(q),accents=show(q),seconds=len(x)/RATE,rms=loud*gain,peak=top*gain),ensure_ascii=False))
        made+=1;said+=len(x)/RATE
        if made%25==0:print(time.strftime('%T'),made,'%.0f s of speech in %.0f s'%(said,time.time()-t0),flush=True)
        if a.limit and made>=a.limit:break
    print('DONE made',made,'reused',reused,'of',len(names),'%.0f s in %.0f s'%(said,time.time()-t0))
if __name__=='__main__':main()
