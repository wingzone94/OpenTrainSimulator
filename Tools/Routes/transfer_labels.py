"""Generate HUD interchange entries from the checked-in announcement script.
Run after voice_script.py --catalogue; no audio or network is needed.
"""
import csv
import re
from pathlib import Path

root = Path(__file__).resolve().parents[2]
drive = root / 'Source/OTGame/Private/Drive'
# Longest spoken group wins: the punctuation in a pronunciation is not
# necessarily a boundary between lines (e.g. 中央・総武線各駅停車).
LABELS = """
チューオー、ソーブセン、カクエキテーシャ|中央・総武線各駅停車|ffcb32
ソーブセン、カイソク|総武快速線|6aaaff
ソーブセン、カクエキテーシャ|中央・総武線各駅停車|ffcb32
ジョーバンセン、カイソク|常磐線快速|49bda0
ジョーバンセン、カクエキテーシャ|常磐線各駅停車|84c85c
アイアール|IRいしかわ鉄道線
アイチカンジョーテツドーセン|愛知環状鉄道線
アケチテツドーセン|明知鉄道線
アコーセン|赤穂線
アサクサセン|都営浅草線|fa6b89
アラカワセン|都電荒川線
アーバンパークライン|東武アーバンパークライン
イイダセン|飯田線
イイヤマセン|飯山線
イケガミセン|東急池上線
イケブクロセン|西武池袋線
イシカワテツドーセン|IRいしかわ鉄道線
イズハコネテツドーセン|伊豆箱根鉄道線
イズミノセン|相鉄いずみ野線|6cb4ff
イツカイチセン|五日市線
イトーセン|伊東線
イノカシラセン|京王井の頭線
ウエダデンテツセン|上田電鉄別所線
ウチボーセン|内房線|59bfff
ウツノミヤセン|宇都宮線
ウベセン|宇部線
エノシマセン|小田急江ノ島線
エノシマデンテツ|江ノ島電鉄線|64cb93
エンシューテツドーセン|遠州鉄道線
オゴセセン|東武越生線
オダキューセン|小田急線
オダワラセン|小田急小田原線
オノダセン|小野田線
オーイガワテツドーセン|大井川鐵道線
オーイトセン|大糸線
オーイマチセン|東急大井町線
オーエドセン|都営大江戸線|dc5792
オーサカカンジョーセン|大阪環状線
オーサカヒガシセン|おおさか東線
オーミテツドーセン|近江鉄道線
オーメセン|青梅線
カイガンセン|神戸市営地下鉄海岸線
カコガワセン|加古川線
カゴシマセン|鹿児島本線
カナマチセン|京成金町線
カベセン|可部線
カミコーチセン|アルピコ交通上高地線
カメイドセン|東武亀戸線
カワゴエセン|川越線
カンサイセン|関西本線
ガクナンデンシャセン|岳南電車線
ガントクセン|岩徳線
キシンセン|姫新線
キンテツセン|近鉄線
ギンザセン|銀座線|ffb732
クサツセン|草津線
クズリューセン|越美北線（九頭竜線）
クレセン|呉線
グリーンライン|グリーンライン|49cc83
ケイオーセン|京王線
ケーオーセン|京王線
ケイキューセン|京急線|f3536a
ケイセイセン|京成線|66b7ff
ケイヒントーホクセン|京浜東北線|46c9ff
ケイヨーセン|京葉線|ff5388
ケーハンセン|京阪線
ゲイビセン|芸備線
コウミセン|小海線
コクブンジセン|西武国分寺線
コセーセン|湖西線
ゴテンバセン|御殿場線
サイキョーセン|埼京線|43bd99
サガノセン|嵯峨野線
サガミセン|相模線
サガミハラセン|京王相模原線
サンインセン|山陰本線
サンヨーデンテツセン|山陽電鉄線
シナノテツドーセン|しなの鉄道線
シノノイセン|篠ノ井線
ショーナンシンジュクライン|湘南新宿ライン|ff7857
ショーナンモノレール|湘南モノレール|ff6265
シンカンセン|新幹線|6bc3ff
シンケイセイセン|京成松戸線
シンジュクセン|都営新宿線
セーブ、シンジュクセン|西武新宿線
ちかてつ、シンジュクセン|都営新宿線
シンヨコハマセン|新横浜線
ソーテツ、シンヨコハマセン|相鉄新横浜線|6cb4ff
トーキュー、シンヨコハマセン|東急新横浜線
シーサイドライン|金沢シーサイドライン
ジェーアールタカラヅカセン|JR宝塚線
ジョーエツセン|上越線
ジョーソーセン|関東鉄道常総線
ジョーバンセン|常磐線
ジョーホクセン|城北線
スカイツリーライン|東武スカイツリーライン
セトオーハシセン|瀬戸大橋線
セトセン|名鉄瀬戸線
ソトボーセン|外房線|ff686a
ソーテツセン|相鉄線|6cb4ff
ソーブセン|総武線
タイタセン|太多線
タカサキセン|高崎線
タカヤマセン|高山本線
タケトヨセン|武豊線
タマガワセン|東急多摩川線
セーブ、タマガワセン|西武多摩川線
タマコセン|西武多摩湖線
タマセン|小田急多摩線
タマトシモノレール|多摩都市モノレール
タルミテツドーセン|樽見鉄道線
ダイユーザンセン|伊豆箱根鉄道大雄山線
チズキューコーセン|智頭急行線
チチブテツドーセン|秩父鉄道線
チバトシモノレール|千葉都市モノレール|7ed7ff
チューオーセイセン|中央西線
チューオーセン|中央線|ff7645
チヨダセン|千代田線|32bca0
ツクバエクスプレスセン|つくばエクスプレス
ツヤマセン|津山線
ツルマイセン|鶴舞線
ちかてつツルマイセン|鶴舞線
ツルミセン|鶴見線|ffdb4c
テンリューハマナコテツドーセン|天竜浜名湖鉄道線
デンエントシセン|東急田園都市線
トーカイドーセン|東海道線|ff9a32
トーキューセン|東急線
トーキョーモノレール|東京モノレール
トーザイセン|東西線|64c6e9
トージョーセン|東武東上線
トーヨコセン|東急東横線|ff5270
トーヨーコーソクセン|東葉高速線
ナガノデンテツセン|長野電鉄線
ナガレヤマセン|流鉄流山線
ナラセン|奈良線
ナリタセン|成田線|8bd660
ナンカイセン|南海線
ナンブシセン|南武支線
ナンブセン|南武線|ffcd4d
ナンボクセン|南北線|55bb9d
ニシキガワセーリューセン|錦川清流線
ニホンカイヒスイライン|日本海ひすいライン
ネギシセン|根岸線|46c9ff
ハイジマセン|西武拝島線
ハクビセン|伯備線
ハコネトザンセン|箱根登山電車
ハチコーセン|八高線
ハンキューセン|阪急線
ハンシンセン|阪神線
ハンゾーモンセン|半蔵門線|ae87ed
ハンワセン|阪和線
バンタンセン|播但線
ヒガシヤマセン|東山線
ヒビヤセン|日比谷線|a8b4bc
フクエンセン|福塩線
フクトシンセン|副都心線|b08c6b
フジサンロクデンキテツドーセン|富士急行線
ブルーライン|ブルーライン|5dc0ff
ホクホクセン|ほくほく線
ホクリクシンカンセン|北陸新幹線|73d8ab
ホクリクセン|北陸本線
ポートライナー|ポートライナー
マツドセン|京成松戸線
マルノウチセン|丸ノ内線|ff5365
ミズシマリンカイテツドーセン|水島臨海鉄道線
ミタセン|都営三田線|67a7ff
ミドースジセン|御堂筋線
ミネセン|美祢線
ミノブセン|身延線
ムサシノセン|武蔵野線
メグロセン|東急目黒線|59c6ff
メージョーセン|名城線
メーテツイヌヤマセン|名鉄犬山線
メーテツセン|名鉄線
モモタローセン|桃太郎線
ヤマグチセン|山口線
ヤマノテセン|山手線|97d64d
ユリカモメ|ゆりかもめ|57ceff
ユーラクチョーセン|有楽町線|c7ae7f
ヨコスカセン|横須賀線|6aaaff
ヨコハマセン|横浜線|82c867
ヨーローテツドーセン|養老鉄道線
リンカイセン|りんかい線
ロッコーライナー|六甲ライナー
ワカヤマセン|和歌山線
ワダミサキセン|和田岬線
南武線|南武線|ffcd4d
東急東横線|東急東横線|ff5270
湘南新宿ライン|湘南新宿ライン|ff7857
目黒線|東急目黒線|59c6ff
相鉄線直通の電車|相鉄線直通|6cb4ff
ちかてつセン|地下鉄線
ちかてつ|地下鉄線
""".strip()
# Operator words separated by a pause. The following line name supplies the
# meaningful label. For standalone operator names retain the generic label.
PREFIX = {'トーキュー','トーブ','ケイオー','ケイセイ','セーブ','ソーテツ','オダキュー','メーテツ','イズハコネテツドー','カントーテツドー','トデン','リューテツ'}
SUBWAY = set('アサクサセン オーエドセン カイガンセン ギンザセン グリーンライン シンジュクセン チヨダセン ツルマイセン トーザイセン ナンボクセン ハンゾーモンセン ヒガシヤマセン ヒビヤセン フクトシンセン ブルーライン マルノウチセン ミタセン ミドースジセン メージョーセン ユーラクチョーセン'.split())

def labels(sentence):
    mapping = {}
    for row in LABELS.splitlines():
        a,b,*c = row.split('|')
        mapping[tuple(a.split('、'))] = (b,c[0] if c else '86a8bf')
    by_length = sorted(mapping, key=len, reverse=True)
    tokens = sentence.removesuffix('は、お乗り換えです。').split('、')
    result = []
    while tokens:
        # 'ちかてつ' is also a generic announcement; keep it only if
        # no named subway line follows it.
        key = next((k for k in by_length if tuple(tokens[:len(k)])==k and (len(k)>1 or k[0] not in PREFIX|{'ちかてつ'})),None)
        if key is None and len(tokens)>1 and tokens[0] in PREFIX|{'ちかてつ'}:
            # A leading company word before a line name is just a qualifier.
            if (tokens[1],) in mapping and tokens[1] not in PREFIX and tokens[1]!='ちかてつ' and (tokens[0]!='ちかてつ' or tokens[1] in SUBWAY):
                tokens.pop(0);continue
        if key is None:
            key=next((k for k in by_length if tuple(tokens[:len(k)])==k),None)
        if key is None:
            raise ValueError((sentence,tokens[0]))
        item=mapping[key]
        if item not in result:result.append(item)
        del tokens[:len(key)]
    return result

def generate(script_path=None):
    script_path = script_path or root/'docs/Announcements/script.csv'
    with script_path.open(encoding='utf-8-sig') as f:
        sentences={r['ファイル'][12:]:r['読み原稿'] for r in csv.DictReader(f) if r['ファイル'].startswith('SayF_Change_')}
    stations_text=(drive/'AnnouncementScript.inl').read_text()
    stations=re.findall(r'\{"([^"]+)","([^"]+)",([01]),[01]\}', stations_text.split('inline constexpr ServiceTalk')[0])
    out=['// Generated by Tools/Routes/transfer_labels.py from the announcement catalogue.',
         'inline constexpr TransferRow RegionalTransfers[]={']
    for call,key,change in sorted(stations):
        if change!='1':continue
        entries=labels(sentences[key])
        if not entries or len(entries)>10:raise ValueError((call,entries))
        out.append('    {"'+call+'",{{'+','.join('{"'+name+'",0x'+rgb+'}' for name,rgb in entries)+'}},'+str(len(entries))+'},')
    out.append('};')
    (drive/'RegionalTransfers.inl').write_text('\n'.join(out)+'\n')

if __name__=='__main__':
    generate()
