"""Compile local call data and pre-render station announcements in batches.
No text or voice leaves the computer. The server is used only at authoring time.
Usage: voice_lines.py --legs .../services.csv --out ... --catalogue
       voice_lines.py --out ... --port <loopback> --group Auto --offset 0 --limit 48
"""
import argparse,csv,hashlib,io,json,re,sys,wave,struct,time
from array import array
from collections import defaultdict
from pathlib import Path
from urllib.parse import urlencode
from urllib.request import Request,build_opener,ProxyHandler

root=Path(__file__).resolve().parents[2]
drive=root/'Source/OTGame/Private/Drive'
art=root/'Tools/RailArt'
sounds=root/'Art/Staging'
docs=root/'docs/Announcements'
voices={'Auto':('四国めたん',2),'Next':('玄野武宏',11),
        'Approach':('四国めたん',2),'Crew':('玄野武宏',11)}
# Authored safety and transfer reminders, never recordings from an actual PA.
transfer={'枇杷島（城北線）':'トーカイドーセン','小田井':'メーテツイヌヤマセン、ちかてつツルマイセン','山科（湖西線）':'トーカイドーセン、ちかてつ、ケーハンセン','近江塩津':'ホクリクセン','王寺':'ワカヤマセン、キンテツセン','久宝寺':'オーサカヒガシセン','天王寺':'ハンワセン、オーサカカンジョーセン、ちかてつ','新今宮':'オーサカカンジョーセン、ナンカイセン','奈良':'ナラセン、マンヨーマホロバセン',
          '小田原':'シンカンセン、オダキューセン','熱海':'シンカンセン、イトーセン','国府津':'ゴテンバセン','三島':'シンカンセン','富士':'ミノブセン','静岡':'シンカンセン',
          '掛川':'シンカンセン','浜松':'シンカンセン','豊橋':'シンカンセン、イイダセン','岡崎':'アイチカンジョーテツドーセン','金山':'チューオーセン、ちかてつセン',
          '名古屋':'シンカンセン、チューオーセン、カンサイセン','岐阜':'タカヤマセン','大垣':'タルミテツドーセン','米原':'シンカンセン、ホクリクセン',
          '草津':'クサツセン','山科':'コセーセン','京都':'シンカンセン、ナラセン、サガノセン','新大阪':'シンカンセン','大阪':'オーサカカンジョーセン',
          '尼崎':'ジェーアールタカラヅカセン、トーザイセン','三ノ宮':'ちかてつ、シエーチカテツセン','神戸':'','西明石':'シンカンセン','加古川':'カコガワセン','姫路':'シンカンセン、バンタンセン、キシンセン',
          '相生':'シンカンセン、アコーセン','岡山':'シンカンセン、ウノミナトセン、ツヤマセン','倉敷':'ハクビセン','福山':'シンカンセン、フクエンセン','三原':'シンカンセン、クレセン',
          '広島':'シンカンセン、ゲイビセン','岩国':'ガントクセン','徳山':'シンカンセン','新山口':'シンカンセン、ヤマグチセン','宇部':'ウベセン',
          '厚木':'オダキューセン','橋本':'ヨコハマセン、ケーオーセン','浜川崎':'ナンブシセン','新川崎':'','新杉田':'シーサイドライン','桜木町':'ちかてつ、ブルーライン',
          '大船':'トーカイドーセン、ネギシセン','大和':'オダキュー、エノシマセン',
          '西谷':'ソーテツ、シンヨコハマセン','二俣川':'イズミノセン',
          '大聖寺':'アイアール、イシカワテツドーセン','松田':'オダキューセン',
          '茶屋町':'セトオーハシセン','成田':'ケイセイセン','武蔵小杉':'ナンブセン','新横浜':'シンカンセン、ヨコハマセン','日吉':'メグロセン、グリーンライン','自由が丘':'オーイマチセン','中目黒':'ヒビヤセン','渋谷':'ヤマノテセン、ギンザセン、ハンゾーモンセン','新宿三丁目':'マルノウチセン、シンジュクセン','新宿':'チューオーセン、ヤマノテセン','池袋':'ヤマノテセン、マルノウチセン','小竹向原':'ユーラクチョーセン','和光市':'ユーラクチョーセン','朝霞台':'ムサシノセン','坂戸':'オゴセセン','大崎':'ヤマノテセン、リンカイセン','恵比寿':'ヤマノテセン、ヒビヤセン','武蔵浦和':'ムサシノセン','湘南台':'オダキュー、エノシマセン',
          '東京':'シンカンセン','横浜':'ミナトミライセン','新小岩':'ソーブセン、カクエキテーシャ',
          '関内':'ちかてつ、ブルーライン','福井':'ホクリクシンカンセン',
          '赤羽':'ケイヒントーホクセン、サイキョーセン','大宮':'シンカンセン、カワゴエセン','熊谷':'シンカンセン、チチブテツドーセン','高崎':'シンカンセン、ジョーエツセン',
          '軽井沢':'ホクリクシンカンセン','小諸':'コウミセン','上田':'ホクリクシンカンセン、ウエダデンテツセン','長野':'ホクリクシンカンセン、ナガノデンテツセン',
          '上越妙高':'ホクリクシンカンセン','直江津':'ニホンカイヒスイライン、ホクホクセン',
          '海老名':'オダキューセン、サガミセン','四街道':'','鎌倉':'エノシマデンテツ',
          '品川':'ケイキューセン','御殿場':'','宇野':'','越前花堂':'クズリューセン'}
# Interchanges looked over again on 29 December 2026: the main ones of today.
KT='ケイヒントーホクセン';CL='チューオー、ソーブセン、カクエキテーシャ'
transfer.update({
 '東京':'シンカンセン、ヤマノテセン、'+KT+'、チューオーセン、ちかてつ、マルノウチセン','新橋':'ヤマノテセン、'+KT+'、ちかてつ、ギンザセン、アサクサセン、ユリカモメ',
 '品川':'シンカンセン、ヤマノテセン、'+KT+'、ケイキューセン','川崎':KT+'、ナンブセン、ケイキューセン','横浜':KT+'、ヨコハマセン、トーキュー、トーヨコセン、ソーテツセン、ケイキューセン',
 '戸塚':'ちかてつ、ブルーライン','大船（東海道線）':'ヨコスカセン、ネギシセン、ショーナンモノレール','藤沢':'オダキューセン、エノシマデンテツ','茅ケ崎':'サガミセン',
 '三島':'シンカンセン、イズハコネテツドーセン','沼津':'トーカイドーセン','沼津（東海道線）':'ゴテンバセン','吉原':'ガクナンデンシャセン','金谷':'オーイガワテツドーセン',
 '掛川':'シンカンセン、テンリューハマナコテツドーセン','浜松':'シンカンセン、エンシューテツドーセン','新所原':'テンリューハマナコテツドーセン','豊橋':'シンカンセン、イイダセン、メーテツセン',
 '蒲郡':'メーテツセン','刈谷':'メーテツセン','大府':'タケトヨセン','金山':'チューオーセン、メーテツセン、ちかてつセン','名古屋':'シンカンセン、チューオーセン、カンサイセン、メーテツセン、キンテツセン、ちかてつセン',
 '枇杷島':'ジョーホクセン','岐阜':'タカヤマセン、メーテツセン','大垣':'タルミテツドーセン、ヨーローテツドーセン','米原':'シンカンセン、ホクリクセン、オーミテツドーセン',
 '彦根':'オーミテツドーセン','近江八幡':'オーミテツドーセン','石山':'ケーハンセン','膳所':'ケーハンセン','山科':'コセーセン、ちかてつセン、ケーハンセン',
 '京都':'シンカンセン、ナラセン、サガノセン、コセーセン、キンテツセン、ちかてつセン','新大阪':'シンカンセン、オーサカヒガシセン、ちかてつ、ミドースジセン',
 '大阪':'オーサカカンジョーセン、ジェーアールタカラヅカセン、ちかてつセン、ハンキューセン、ハンシンセン','三ノ宮':'ちかてつセン、ハンキューセン、ハンシンセン、ポートライナー',
 '住吉':'ロッコーライナー','元町':'ハンシンセン','神戸':'ちかてつ、カイガンセン','兵庫':'ワダミサキセン','新長田':'ちかてつセン','垂水':'サンヨーデンテツセン','明石':'サンヨーデンテツセン',
 '姫路':'シンカンセン、バンタンセン、キシンセン、サンヨーデンテツセン','上郡':'チズキューコーセン','東岡山':'アコーセン','岡山':'シンカンセン、セトオーハシセン、ツヤマセン、モモタローセン、ハクビセン',
 '倉敷':'ハクビセン、ミズシマリンカイテツドーセン','新倉敷':'シンカンセン','海田市':'クレセン','広島':'シンカンセン、ゲイビセン、クレセン、カベセン','横川（広島）':'カベセン',
 '岩国':'ガントクセン、ニシキガワセーリューセン','徳山':'シンカンセン、ガントクセン','新山口':'シンカンセン、ヤマグチセン、ウベセン','小野田':'オノダセン','厚狭':'シンカンセン、ミネセン',
 '新下関':'シンカンセン','幡生':'サンインセン','下関':'サンインセン、カゴシマセン',
 '錦糸町':CL+'、ちかてつ、ハンゾーモンセン','市川':CL,'船橋':CL+'、トーブ、アーバンパークライン','津田沼':CL,'稲毛':CL,'千葉':CL+'、ソトボーセン、ウチボーセン、チバトシモノレール'})
def readrows(path):
    with path.open(encoding='utf-8-sig') as f:return list(csv.DictReader(f))
def writecsv(file,head,rows):
    with file.open('w',encoding='utf-8-sig',newline='') as stream:
        w=csv.writer(stream,lineterminator='\n')
        w.writerow(head);w.writerows(rows)
def katakana(s):
    return ''.join(chr(ord(c)+96) if 'ぁ'<=c<='ゖ' else c for c in s)

OLDER=[]
def lexicon():
    lex={}
    for row in readrows(root/'docs/Revision2/station_readings.csv'):
        lex[row['id']]=(row['name'],row['reading'])
    # Read only the text table. No PIL dependency in the audio tool.
    import ast
    mod=ast.parse((art/'regional_panels.py').read_text())
    data=ast.literal_eval(next(s.value for s in mod.body if isinstance(s,ast.Assign) and s.targets[0].id=='data'))
    for family,lines in data.items():
        table=[s.split() for s in lines.splitlines()]
        found=re.findall(r'\{"((?:so|hp)_\w+)","([^"]+)",\d+\}',(drive/(family+'.h')).read_text())
        assert [a[0] for a in table]==[b[1] for b in found]
        for (k,ja),(_,kana,latin) in zip(found,table):
            lex[k]=(ja,katakana(kana))
    # Tokyo to Shimonoseki, Sagami and Tsurumi lines: readings beside the generators.
    import tokaido,sagami,kosei,johoku
    def long(k):
        # Long vowels as spoken. A word boundary keeps its vowel (Inoue, Ono-ura).
        o='おこそとのほもよろごぞどぼぽょ';u='うくすつぬふむゆるぐずぶゅ';out=''
        for i,c in enumerate(k):
            p=k[i-1] if i else ''
            out+='ー' if (c=='う' and p and p in o+u or c=='お' and p and p in o and out[-1:]!='ー') and k[i-1:i+2] not in ('のうら','のうえ','とおん') else c
        return katakana(out)
    west={'横川':'横川（広島）','戸田':'戸田（山口）','島田':'島田（山口）','大船':'大船（東海道線）','沼津':'沼津（東海道線）'}
    seen=set()
    for ja,k,r in tokaido.stations():
        lex['tm_'+r]=(west[ja] if r in ('yokogawa','heta','shimata','ofuna','numazu') else ja,long(k))
    for key,_,_,_,_,t in sagami.LINES:
        for ja,k,_ in sagami.rows(t):lex[key+'_'+tokaido.roman(k)]=(ja,long(k))
    # Shared spellings that sound or change differently on these lines.
    other={'柏原':'柏原（大阪）','山科':'山科（湖西線）'}
    for key,_,_,_,_,t in kosei.LINES:
        for ja,k,_ in kosei.rows(t):lex[key+'_'+kosei.latin(k)]=(other.get(ja,ja),long(k))
    for key,_,_,_,_,t in johoku.LINES:
        # Hira and Biwajima are other stations, or other platforms, elsewhere.
        for ja,k,_ in johoku.rows(t):lex[key+'_'+johoku.latin(k)]=({'比良':'比良（城北線）','枇杷島':'枇杷島（城北線）'}.get(ja,ja),long(k))
    # The lines of 28 December 2026; each keeps its own interchanges.
    import city_tables,city_talk,city
    old={n for n,_ in lex.values()}
    for ja in old:transfer.setdefault(ja,'')
    chains=OLDER or OLDER.extend(city.CHAINS) or OLDER
    import city_more # takes the place of the older list while it draws
    for key in chains+city_more.CHAINS:
        for ja,k,_,_ in city_tables.stations(key):
            place='西条（篠ノ井線）' if ja=='西条' else city_talk.names(key,ja,transfer)
            lex[key+'_'+city.latin(k)]=(place,long(k))
    lex['ng_yokohama']=lex['kt_yokohama'] # goes on as the Keihin-Tohoku line
    lex['mo_osakiend']=lex['mo_osaki'] # the far end of a full turn
    names={}
    tables=[(art/f).read_text() for f in ('branch_names.tsv','shinetsu_names.tsv','sotokyu_names.tsv')]
    for row in '\n'.join(tables).splitlines():
        if row.startswith('#') or not row:continue
        route,ja,kana,latin=row.split('\t')
        names.setdefault(ja,katakana(kana))
    for k,ja in re.findall(r'\{"([a-z0-9_]+)","([^"]+)",\d+,-?\d+,-?\d+\}',(drive/'BranchLines.h').read_text()+(drive/'ShinetsuStops.inl').read_text()+(drive/'SotokyuStops.inl').read_text()):
        if k not in lex:lex[k]=(ja,names[ja])
    adjust={'自由が丘':'ジユーガオカ','祐天寺':'ユーテンジ','池袋':'イケブクロ','要町':'カナメチョー','新宿三丁目':'シンジュクサンチョーメ','都立大学':'トリツダイガク','学芸大学':'ガクゲーダイガク','田園調布':'デンエンチョーフ','東松山':'ヒガシマツヤマ','森林公園':'シンリンコーエン','湘南台':'ショーナンダイ','いずみ中央':'イズミチューオー','緑園都市':'リョクエントシ','西大井':'ニシオーイ','大崎':'オーサキ','十条':'ジュージョー','戸田公園':'トダコーエン','西大宮':'ニシオーミヤ','指扇':'サシオーギ','羽沢横浜国大':'ハザワヨコハマコクダイ','明治神宮前＜原宿＞':'メージジングーマエ','平和台':'ヘーワダイ','和光市':'ワコーシ','北参道':'キタサンドー','代官山':'ダイカンヤマ','地下鉄成増':'チカテツナリマス','与野本町':'ヨノホンマチ','湯尾':'ユノオ','王子保':'オーシオ','越前花堂':'エチゼンハナンドー',
            '牛ノ谷':'ウシノヤ','大土呂':'オードロ','大岡':'オーオカ','東山北':'ヒガシヤマキタ',
            '二俣川':'フタマタガワ','天王町':'テンノーチョー','木下':'キオロシ',
            '下総松崎':'シモーサマンザキ','空港第２ビル':'クーコーダイニビル',
            '備中箕島':'ビッチューミシマ','東我孫子':'ヒガシアビコ','希望ケ丘':'キボーガオカ',
            '新小岩':'シンコイワ','新木':'アラキ','大宮':'オーミヤ','大屋':'オーヤ','鴻巣':'コーノス','北鴻巣':'キタコーノス','行田':'ギョーダ','本庄':'ホンジョー',
            '屋代高校前':'ヤシロコーコーマエ','妙高高原':'ミョーコーコーゲン','上越妙高':'ジョーエツミョーコー','信濃国分寺':'シナノコクブンジ','上大井':'カミオーイ','酒々井':'シスイ'}
    return {k:(n,adjust.get(n,r)) for k,(n,r) in lex.items()}

def phrases(name,kana,key,final):
    arrive='まもなく、'+kana+'です。'
    prompt='次は、'+kana+'、'+kana+'です。'
    if key.startswith('un_'):prompt='次は、'+kana+'です。'
    if key.startswith('gt_'):prompt='次は、'+kana+'、'+kana+'です。'
    if key.startswith('so_'):prompt='次は、'+kana+'です。'
    if key.startswith('hp_'):prompt='次は、'+kana+'、'+kana+'に、止まります。'
    if name=='空港第２ビル':prompt='次は、クーコーダイニビルです。'
    conductor='次は、'+kana+'です。'
    close='まもなく、'+kana+'、'+kana+'です。'
    if final:
        arrive='まもなく、終点、'+kana+'です。'
        close='まもなく、終点、'+kana+'です。お忘れ物に、ご注意ください。'
    elif transfer.get(name):
        close='まもなく、'+kana+'です。'+transfer[name]+'は、お乗り換えです。'
    elif key.startswith(('un_','hp_','gt_')):
        close='まもなく、'+kana+'に着きます。お降りの方は、お支度ください。'
    return dict(Auto=prompt,Next=conductor,Approach=arrive,Crew=close)
def apply_readings(bank):
    # Kana avoids the homographs お降り -> オフリ and 方 -> ホオ.
    # Include the override in the per-clip digest so stale WAVs cannot pass.
    for row in bank.values():
        adjusted=row['text'].replace('お降りの方は、','おおりのかたは、')
        if adjusted!=row['text']:
            row['synthesis_text']=adjusted
    writecsv(docs/'reading_overrides.csv',['ファイル','原稿','合成時の読み'],
        ([key,row['text'],row['synthesis_text']] for key,row in sorted(bank.items()) if row.get('synthesis_text')))

def compile_plan(legsfile,out):
    doc=readrows(legsfile)
    lex=lexicon()
    docs.mkdir(exist_ok=True)
    # A route boundary can be a hand-off, e.g. a Negishi through service.
    def terminal(row):
        return row['last']=='1' and not row['service'].startswith('svc_b3_ng_')
    legs=set();incoming=defaultdict(list)
    for item in doc:
        a,b=item['from'],item['to']
        assert a!=b and a in lex and b in lex,(a,b)
        legs.add((a,b))
        incoming[b].append(terminal(item))
    assert len(set(t['service'] for t in doc))>=65
    # Preserve original recording keys for shared stations. Duplicate names
    # have one announcement per phrase when the transfer text also matches.
    prefer={}
    for k,(ja,kana) in lex.items():
        if k in incoming:prefer.setdefault(ja,k)
    bank={}
    table=[]
    for key in sorted(incoming):
        ja,reading=lex[key]
        first=prefer[ja]
        kana=lex[first][1]
        final=all(flag for k in incoming if lex[k][0]==ja for flag in incoming[k])
        targets={}
        for mode,text in phrases(ja,kana,first,final).items():
            speaker,style=voices[mode]
            name='Once'+mode+'_'+first
            targets[mode]=name
            bank[name]=dict(group=mode,station=first,ja=ja,kana=kana,text=text,speaker=speaker,style=style,asset=name)
        table.append([key,ja,kana,'終点のみ' if final else '途中駅または直通',*(targets[g] for g in voices)])
    mapped={r[0]:r[4:] for r in table}
    # A common name can be an intermediate stop or the actual destination.
    # Reuse the departure sentence. Only arrival phrases containing the
    # terminal qualifier need two more recordings, regardless of route count.
    overrides={}
    for leg in doc:
        a,b=leg['from'],leg['to']
        if not terminal(leg) or (a,b) in overrides:continue
        ja=lex[b][0]
        if all(flag for k in incoming if lex[k][0]==ja for flag in incoming[k]):continue
        first=prefer[ja]
        kana=lex[first][1]
        text=phrases(ja,kana,first,True)
        group=mapped[b][:2]
        for mode in ('Approach','Crew'):
            source=bank['Once'+mode+'_'+first]
            name=source['asset']+'_final'
            bank[name]=dict(source,text=text[mode],asset=name)
            group.append(name)
        overrides[a,b]=group
    rows=[[a,b,*mapped[b]] for a,b in sorted(legs)]
    def legrow(r):
        b=r['to']
        active=overrides.get((r['from'],b),mapped[b]) if terminal(r) else mapped[b]
        return [r['service'],r['order'],r['from'],b,r['last'],lex[b][0],active[0],active[3],active[1],active[2],int(terminal(r))]
    writecsv(docs/'readings.csv',['駅キー','駅','読み','用途',*voices],table)
    writecsv(docs/'routes.csv',['ダイヤ','停車順','前駅','次駅','運転範囲の末端','駅名','自動案内','車掌案内','車掌次駅','自動到着','終点放送'],
         (legrow(r) for r in doc))
    apply_readings(bank)
    writecsv(docs/'sentences.csv',['ファイル','話者','場面','駅','読み原稿','確認'],
         ([n,'VOICEVOX:'+r['speaker'],r['group'],r['ja'],r['text'],'聞き取り確認待ち'] for n,r in sorted(bank.items())))
    (out/'plan.json').write_text(json.dumps(bank,indent=1,ensure_ascii=False)+'\n')
    print('PASS',len(doc),'legs',len(rows),'directed pairs',len(overrides),'alternate arrivals',len(table),'station keys',len(bank),'clips')
def render(args):
    folder=args.out
    plan=json.loads((folder/'plan.json').read_text())
    opener=build_opener(ProxyHandler({}))
    def call(path,query=None,body=None):
        data=None if query is None else b'' if body is None else json.dumps(body).encode()
        url='http://127.0.0.1:'+str(args.port)+'/'+path
        if query:url+='?'+urlencode(query)
        with opener.open(Request(url,data,{'Content-Type':'application/json'}),timeout=160) as f:return f.read()
    version=json.loads(call('version'))
    assert version=='0.26.2',version
    speakers=json.loads(call('speakers'))
    names=sorted(a for a,r in plan.items() if r['group']==args.group)
    if args.pilot:names=['OnceAuto_nishi_oi','OnceCrew_nishi_oi','OnceAuto_hp_nanjo','OnceCrew_un_uno','OnceApproach_so_nishiya']
    elif args.only:names=args.only
    else:names=names[args.offset:args.offset+args.limit]
    assert names
    print('requested',len(names),names[0],names[-1],flush=True)
    for i,name in enumerate(names):
        r=plan[name]
        speaker,=[s for s in speakers if s['name']==r['speaker']]
        style,=[s for s in speaker['styles'] if s['name']=='ノーマル']
        assert style['id']==r['style']
        dest=sounds/(name+'.wav')
        note=folder/(name+'.json')
        fingerprint=hashlib.sha256(json.dumps(r,sort_keys=True).encode('utf8')).hexdigest()
        if dest.exists() and not args.force:
            if note.exists():
                rec=json.loads(note.read_text())
                assert rec['signature']==fingerprint and rec['sha256']==hashlib.sha256(dest.read_bytes()).hexdigest()
                continue
            if name.startswith('OnceNext_') and (root/'Content/OT/Audio'/('S_OT_'+name+'.uasset')).exists():continue
            raise FileExistsError(dest)
        # Offline synthesis uses a single CPU worker. Yield between new files
        # so that the renderer and filesystem can drain their work.
        if i:time.sleep(.85)
        q=json.loads(call('audio_query',dict(text=r.get('synthesis_text',r['text']),speaker=style['id'])))
        phrases=q['accent_phrases']
        assert len(phrases)>1,name
        if 'お降りの方は、' in r['text']:
            moras=''.join(m['text'] for p in phrases for m in p['moras'])
            assert 'オオリノカタワ' in moras,(name,moras)
        crew=r['group'] in ('Next','Crew')
        if r['station']=='nishi_oi':
            for phrase in phrases:
                if ''.join(m['text'] for m in phrase['moras']).startswith('ニシオーイ'):
                    phrase['accent']=3
            phrases=json.loads(call('mora_pitch',dict(speaker=style['id']),phrases))
        for n,p in enumerate(phrases):
            if p.get('pause_mora'):p['pause_mora']['vowel_length']=.221 if n==0 else .181
        q.update(accent_phrases=phrases,speedScale=.987 if crew else .98,
            intonationScale=1.03 if crew else .906,pitchScale=-.008 if not crew else 0.,
            prePhonemeLength=.14,postPhonemeLength=.24,outputSamplingRate=44100,outputStereo=True)
        raw=call('synthesis',dict(speaker=style['id'],enable_interrogative_upspeak='false'),q)
        with wave.open(io.BytesIO(raw),'rb') as src:
            assert (src.getframerate(),src.getsampwidth(),src.getnchannels())==(44100,2,2)
            frames=src.readframes(src.getnframes())
        peak=max(map(abs,array('h',frames)))
        secs=len(frames)/176400
        assert 400<peak<=32768 and 1.0<secs<11.0,(name,peak,secs)
        part=folder/(name+'.tmp')
        with wave.open(str(part),'wb') as stream:
            stream.setparams((2,2,44100,0,'NONE','not compressed'))
            stream.writeframes(frames)
        rec=dict(signature=fingerprint,sha256=hashlib.sha256(part.read_bytes()).hexdigest(),
            seconds=secs,peak=peak,engine=version,speaker=speaker['speaker_uuid'],style=style,query=q,**{'source':r})
        note.write_text(json.dumps(rec,ensure_ascii=False)+'\n')
        part.replace(dest)
        print(i+1,name,round(secs,3),peak,flush=True)
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--legs',type=Path)
    p.add_argument('--out',required=True,type=Path)
    p.add_argument('--port',type=int,default=50021)
    p.add_argument('--catalogue',action='store_true')
    p.add_argument('--pilot',action='store_true')
    p.add_argument('--force',action='store_true')
    p.add_argument('--group',choices=list(voices),default='Auto')
    p.add_argument('--offset',type=int,default=0)
    p.add_argument('--limit',type=int,default=52)
    p.add_argument('--only',nargs='+')
    args=p.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    if args.catalogue:compile_plan(args.legs,args.out)
    else:render(args)
