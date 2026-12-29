"""Sights named by the navigator as they go by.

Usage: landmarks.py COORDS.json   (add --fetch to refresh it from ja.wikipedia)
Published coordinates (Wikipedia, CC BY-SA 4.0) are projected on the surveyed
axis in NavigationAxis.inl. A sight is kept for a section only when the line
passes within its own limit; nothing is placed by hand except FIXED.
"""
import json,math,re,sys,time,urllib.parse,urllib.request
from pathlib import Path
root=Path(__file__).resolve().parents[2];drive=root/'Source/OTGame/Private/Drive'
# label | English | article | farthest distance from the line, metres
SIGHTS=[l.split('|') for l in '''
久里浜港|Kurihama Port|久里浜港|1200
横須賀港|Yokosuka Port|横須賀港|1500
ヴェルニー公園|Verny Park|ヴェルニー公園|500
鶴岡八幡宮|Tsurugaoka Hachimangu|鶴岡八幡宮|1000
円覚寺|Engaku-ji Temple|円覚寺|350
建長寺|Kencho-ji Temple|建長寺|900
大船観音|Ofuna Kannon|大船観音寺|500
鎌倉車両センター|Kamakura Rail Yard|鎌倉車両センター|500
横浜ランドマークタワー|Yokohama Landmark Tower|横浜ランドマークタワー|700
横浜スタジアム|Yokohama Stadium|横浜スタジアム|500
横浜中華街|Yokohama Chinatown|横浜中華街|700
根岸森林公園|Negishi Forest Park|根岸森林公園|1200
總持寺|Soji-ji Temple|總持寺|900
等々力陸上競技場|Todoroki Stadium|等々力陸上競技場|1400
池上本門寺|Ikegami Honmon-ji|池上本門寺|1500
東京総合車両センター|Tokyo Rail Yard|東京総合車両センター|700
東京タワー|Tokyo Tower|東京タワー|1300
浜離宮恩賜庭園|Hama-rikyu Gardens|浜離宮恩賜庭園|700
皇居|Imperial Palace|皇居|1200
東京スカイツリー|Tokyo Skytree|東京スカイツリー|1800
両国国技館|Ryogoku Kokugikan|両国国技館|500
亀戸天神社|Kameido Tenjin|亀戸天神社|900
江戸川|Edo River|市川橋_(江戸川)|900
幕張車両センター|Makuhari Rail Yard|幕張車両センター|700
千葉城|Chiba Castle|亥鼻城|1300
千葉ポートタワー|Chiba Port Tower|千葉ポートタワー|2000
佐倉城|Sakura Castle|佐倉城|1600
印旛沼|Lake Inba|印旛沼|3500
成田山新勝寺|Naritasan Shinsho-ji|成田山新勝寺|1200
成田国際空港|Narita Airport|成田国際空港|1500
香取神宮|Katori Shrine|香取神宮|2500
鹿島神宮|Kashima Shrine|鹿島神宮|1000
水郷佐原あやめパーク|Sawara Ayame Park|水郷佐原あやめパーク|2500
蘇我スポーツ公園|Soga Sports Park|蘇我スポーツ公園|1500
海ほたる|Umihotaru|海ほたるパーキングエリア|1000
木更津駐屯地|Camp Kisarazu|木更津駐屯地|2500
鋸山|Mt. Nokogiri|鋸山_(千葉県)|2000
東京湾フェリー 金谷港|Tokyo Bay Ferry|金谷港_(千葉県)|800
館山城|Tateyama Castle|館山城|2500
釣ヶ崎海岸|Tsurigasaki Beach|釣ヶ崎海岸|1500
八幡岬|Cape Hachiman|八幡岬|2500
大和スポーツセンター|Yamato Sports Center|大和スポーツセンター|900
厚木海軍飛行場|Naval Air Facility Atsugi|厚木海軍飛行場|2200
相模国分寺跡|Sagami Kokubun-ji Site|相模国分寺|1200
かしわ台車両センター|Kashiwadai Rail Yard|かしわ台車両センター|600
日産スタジアム|Nissan Stadium|横浜国際総合競技場|1800
慶應義塾大学 日吉キャンパス|Keio Univ. Hiyoshi|慶應義塾大学日吉キャンパス|700
多摩川|Tama River|丸子橋|700
代々木公園|Yoyogi Park|代々木公園|700
明治神宮|Meiji Shrine|明治神宮|900
東京都庁|Tokyo Metropolitan Gov.|東京都庁舎|1200
新宿御苑|Shinjuku Gyoen|新宿御苑|900
サンシャイン60|Sunshine 60|サンシャイン60|900
光が丘公園|Hikarigaoka Park|光が丘公園|1500
川越城|Kawagoe Castle|川越城|2500
時の鐘|Toki no Kane|時の鐘_(川越市)|1800
森林公園|Musashi Kyuryo Park|国営武蔵丘陵森林公園|3500
埼玉スタジアム2002|Saitama Stadium 2002|埼玉スタジアム2002|1500
さいたまスーパーアリーナ|Saitama Super Arena|さいたまスーパーアリーナ|500
鉄道博物館|The Railway Museum|鉄道博物館_(さいたま市)|700
氷川神社|Hikawa Shrine|氷川神社|1300
尾久車両センター|Oku Rail Yard|尾久車両センター|500
上野恩賜公園|Ueno Park|上野恩賜公園|600
飛鳥山公園|Asukayama Park|飛鳥山公園|900
さきたま古墳群|Sakitama Tumuli|埼玉古墳群|3500
熊谷スポーツ文化公園|Kumagaya Sports Park|熊谷スポーツ文化公園|1500
籠原運輸区|Kagohara Rail Yard|高崎車両センター籠原派出所|1500
高崎城|Takasaki Castle|高崎城|1300
高崎白衣大観音|Takasaki Kannon|高崎白衣大観音|3500
富岡製糸場|Tomioka Silk Mill|富岡製糸場|1000
妙義山|Mt. Myogi|妙義山|6500
碓氷峠鉄道文化むら|Usui Railway Village|碓氷峠鉄道文化むら|700
浅間山|Mt. Asama|浅間山|9500
懐古園|Kaikoen Garden|小諸城|600
上田城|Ueda Castle|上田城|900
戸倉上山田温泉|Togura-Kamiyamada Onsen|戸倉上山田温泉|2500
姨捨の棚田|Obasute Rice Terraces|姨捨の棚田|4000
川中島古戦場|Kawanakajima Battlefield|川中島古戦場|3500
善光寺|Zenko-ji Temple|善光寺|2000
長野総合車両センター|Nagano Rail Yard|長野総合車両センター|700
黒姫山|Mt. Kurohime|黒姫山_(長野県)|8500
野尻湖|Lake Nojiri|野尻湖|4000
妙高山|Mt. Myoko|妙高山|11000
高田城|Takada Castle|高田城_(越後国)|1600
春日山城|Kasugayama Castle|春日山城|2500
国府津車両ベース|Kozu Rail Yard|国府津車両センター|700
曽我梅林|Soga Plum Grove|曽我梅林|1500
酒匂川|Sakawa River|酒匂川|2500
河村城|Kawamura Castle|河村城|1200
富士スピードウェイ|Fuji Speedway|富士スピードウェイ|3500
足柄サービスエリア|Ashigara Service Area|足柄サービスエリア|1200
富士山|Mt. Fuji|富士山|21000
駒門風穴|Komakado Wind Cave|駒門風穴|1500
沼津車両基地|Numazu Rail Yard|静岡車両区#沼津|1000
沼津港|Numazu Port|沼津港|2500
敦賀港|Tsuruga Port|敦賀港|2500
気比神宮|Kehi Shrine|気比神宮|1500
今庄宿|Imajo-juku|今庄宿|700
鯖江市 西山公園|Nishiyama Park|西山公園_(鯖江市)|1500
福井城|Fukui Castle|福井城|700
丸岡城|Maruoka Castle|丸岡城|2500
芦原温泉|Awara Onsen|芦原温泉|1500
岡山城|Okayama Castle|岡山城|2000
岡山操車場跡|Okayama Dome|岡山ドーム|1500
児島湖|Lake Kojima|児島湖|3500
児島湾|Kojima Bay|児島湾|3000
常山城|Tsuneyama Castle|常山城|1500
宇野港|Uno Port|宇野港|900
手賀沼|Lake Teganuma|手賀沼|2500
利根川|Tone River|利根川|2000
房総のむら|Boso no Mura|千葉県立房総のむら|2500
'''.strip().splitlines()]
# Added with the Tokaido, San'yo, Sagami and Tsurumi lines (Beta 9).
TRUNK=[l.split('|') for l in '''
品川車両基地|Shinagawa Rail Yard|東京総合車両センター田町センター|700
川崎大師|Kawasaki Daishi|平間寺|2800
東芝未来科学館|Toshiba Science Museum|東芝未来科学館|600
江の島|Enoshima|江の島|5000
湘南平|Shonandaira|湘南平|2500
大磯ロングビーチ|Oiso Long Beach|大磯ロングビーチ|1500
小田原城|Odawara Castle|小田原城|900
石垣山城|Ishigakiyama Castle|石垣山城|1500
真鶴岬|Cape Manazuru|真鶴岬|3500
熱海城|Atami Castle|熱海城|2200
初島|Hatsushima|初島|12000
丹那断層|Tanna Fault|丹那断層|2500
三嶋大社|Mishima Taisha|三嶋大社|1200
沼津御用邸|Numazu Imperial Villa|沼津御用邸|3500
愛鷹山|Mt. Ashitaka|愛鷹山|12000
田子の浦港|Tagonoura Port|田子の浦港|2000
薩埵峠|Satta Pass|薩埵峠|900
清水港|Shimizu Port|清水港|2500
日本平|Nihondaira|日本平|5000
静岡車両区|Shizuoka Rail Yard|静岡車両区#静岡|700
駿府城|Sunpu Castle|駿府城|900
登呂遺跡|Toro Ruins|登呂遺跡|2500
安倍川|Abe River|安倍川|3000
焼津港|Yaizu Port|焼津港|2000
蓬莱橋|Horai Bridge|蓬莱橋|2500
大井川|Oi River|大井川橋_(静岡県道381号)|2500
掛川城|Kakegawa Castle|掛川城|900
エコパスタジアム|Ecopa Stadium|静岡県小笠山総合運動公園スタジアム|1800
天竜川|Tenryu River|天竜川橋|2500
浜松城|Hamamatsu Castle|浜松城|1500
アクトシティ浜松|Act City Hamamatsu|アクトシティ浜松|500
浜名湖|Lake Hamana|浜名湖|5000
吉田城|Yoshida Castle|吉田城_(三河国)|1800
岡崎城|Okazaki Castle|岡崎城|2500
桶狭間古戦場|Okehazama Battlefield|桶狭間古戦場伝説地|2500
熱田神宮|Atsuta Shrine|熱田神宮|900
名古屋城|Nagoya Castle|名古屋城|2500
清洲城|Kiyosu Castle|清洲城|900
国宝 犬山城|Inuyama Castle|犬山城|1500
岐阜城|Gifu Castle|岐阜城|4000
墨俣一夜城|Sunomata Castle|墨俣城|5000
大垣城|Ogaki Castle|大垣城|1200
関ケ原古戦場|Sekigahara Battlefield|関ヶ原古戦場|1800
伊吹山|Mt. Ibuki|伊吹山|9000
佐和山城|Sawayama Castle|佐和山城|1200
彦根城|Hikone Castle|彦根城|1200
安土城|Azuchi Castle|安土城|2200
近江八幡 八幡堀|Hachiman-bori Moat|八幡山城|4000
草津宿本陣|Kusatsu-juku Honjin|草津宿本陣|1000
瀬田の唐橋|Seta-no-Karahashi|瀬田の唐橋|1000
石山寺|Ishiyama-dera|石山寺|2800
膳所城|Zeze Castle|膳所城|1500
琵琶湖疏水|Lake Biwa Canal|琵琶湖疏水記念館|3000
清水寺|Kiyomizu-dera|清水寺|2500
京都タワー|Kyoto Tower|京都タワー|600
東寺|To-ji Temple|東寺|1000
京都鉄道博物館|Kyoto Railway Museum|京都鉄道博物館|500
桂川|Katsura River|久世橋_(京都市)|1500
サントリー山崎蒸溜所|Suntory Yamazaki Distillery|サントリー山崎蒸溜所|700
高槻城|Takatsuki Castle|高槻城|1500
太陽の塔|Tower of the Sun|太陽の塔|3000
新大阪駅|Shin-Osaka Station|淀川橋梁_(東海道本線)|10
梅田スカイビル|Umeda Sky Building|梅田スカイビル|900
尼崎城|Amagasaki Castle|尼崎城|1800
阪神甲子園球場|Hanshin Koshien Stadium|阪神甲子園球場|2500
神戸ポートタワー|Kobe Port Tower|神戸ポートタワー|1000
須磨海浜公園|Suma Seaside Park|須磨海浜公園|900
明石海峡大橋|Akashi Kaikyo Bridge|明石海峡大橋|2500
明石市立天文科学館|Akashi Planetarium|明石市立天文科学館|600
明石城|Akashi Castle|明石城|700
姫路城|Himeji Castle|姫路城|1600
赤穂城|Ako Castle|赤穂城|2500
備前国分寺跡|Bizen Kokubun-ji Site|備前国分寺|2500
吉井川|Yoshii River|吉井川|2500
岡山城|Okayama Castle|岡山城|2000
吉備津神社|Kibitsu Shrine|吉備津神社|2500
倉敷美観地区|Kurashiki Bikan Quarter|大原美術館|1200
福山城|Fukuyama Castle|福山城_(備後国)|600
尾道 千光寺|Senko-ji Temple|千光寺_(尾道市)|700
三原城|Mihara Castle|三原城|500
瀬野八|Senohachi Grade|八本松駅|300
マツダスタジアム|Mazda Stadium|MAZDA Zoom-Zoom_スタジアム広島|600
広島城|Hiroshima Castle|広島城|1800
原爆ドーム|Atomic Bomb Dome|原爆ドーム|2500
宮島 厳島神社|Itsukushima Shrine|厳島神社|3500
岩国基地|MCAS Iwakuni|岩国飛行場|3000
錦帯橋|Kintai Bridge|錦帯橋|5500
徳山港|Tokuyama Port|徳山下松港|2500
防府天満宮|Hofu Tenmangu|防府天満宮|1500
宇部興産専用道路|Ube Private Road|宇部伊佐専用道路|2500
関門橋|Kanmon Bridge|関門橋|5000
海峡ゆめタワー|Kaikyo Yume Tower|海峡ゆめタワー|900
寒川神社|Samukawa Shrine|寒川神社|1500
相模川|Sagami River|相模川|2500
海老名サービスエリア|Ebina Service Area|海老名サービスエリア|1500
相模原公園|Sagamihara Park|神奈川県立相模原公園|1500
キリンビール横浜工場|Kirin Yokohama Brewery|キリンビール横浜工場|900
東芝エネルギーシステムズ|Toshiba Energy Systems|東芝エネルギーシステムズ|1500
海芝公園|Umishiba Park|海芝公園|400
味美二子山古墳|Ajiyoshi Futagoyama Kofun|味美二子山古墳|1200
春日井市役所|Kasugai City Hall|春日井市|2500
庄内緑地公園|Shonai Ryokuchi Park|庄内緑地|1800
清洲城|Kiyosu Castle|清洲城|2600
貝殻山貝塚|Kaigarayama Shell Mound|朝日遺跡|1500
ミッドランドスクエア|Midland Square|ミッドランドスクエア|4500
琵琶湖|Lake Biwa|琵琶湖|14000
近江大津宮|Omi Otsu Palace Site|近江大津宮|900
日吉大社|Hiyoshi Taisha|日吉大社|2200
浮御堂|Ukimido|満月寺_(大津市)|2200
白鬚神社|Shirahige Shrine|白鬚神社_(高島市)|900
メタセコイア並木|Metasequoia Avenue|メタセコイア並木|3500
竹生島|Chikubu Island|竹生島|9500
比良山|Hira Mountains|武奈ヶ岳|7500
大和郡山城|Koriyama Castle|郡山城_(大和国)|1500
法隆寺|Horyu-ji|法隆寺|2000
四天王寺|Shitenno-ji|四天王寺|1200
通天閣|Tsutenkaku|通天閣|900
あべのハルカス|Abeno Harukas|あべのハルカス|600
京セラドーム大阪|Kyocera Dome Osaka|大阪ドーム|1500
鶴見線営業所|Tsurumi Line Depot|弁天橋駅|300
'''.strip().splitlines()]
TRUNK=[r for r in TRUNK if r[3]!='10']
# Lines of 28 December 2026: the capital, the Chuo and Shinonoi lines.
CITY=[l.split('|') for l in '''
鉄道博物館|Railway Museum|鉄道博物館_(さいたま市)|1500
さいたまスーパーアリーナ|Saitama Super Arena|さいたまスーパーアリーナ|500
飛鳥山公園|Asukayama Park|飛鳥山公園|400
旧古河庭園|Kyu-Furukawa Gardens|旧古河庭園|700
上野動物園|Ueno Zoo|恩賜上野動物園|700
東京スカイツリー|Tokyo Skytree|東京スカイツリー|3200
神田明神|Kanda Myojin|神田明神|700
東京駅丸の内駅舎|Tokyo Station Marunouchi Building|東京駅|300
東京国際フォーラム|Tokyo International Forum|東京国際フォーラム|300
東京タワー|Tokyo Tower|東京タワー|1300
浜離宮恩賜庭園|Hama-rikyu Gardens|浜離宮恩賜庭園|700
泉岳寺|Sengaku-ji Temple|泉岳寺|700
六本木ヒルズ|Roppongi Hills|六本木ヒルズ森タワー|3000
目黒雅叙園|Hotel Gajoen Tokyo|目黒雅叙園|600
渋谷スクランブルスクエア|Shibuya Scramble Square|渋谷スクランブルスクエア|300
国立代々木競技場|Yoyogi National Gymnasium|国立代々木競技場|700
明治神宮|Meiji Shrine|明治神宮|900
新宿御苑|Shinjuku Gyoen|新宿御苑|700
東京都庁舎|Tokyo Metropolitan Government Building|東京都庁舎|1000
サンシャイン60|Sunshine 60|サンシャイン60|900
六義園|Rikugien Gardens|六義園|600
国立競技場|National Stadium|国立競技場|700
迎賓館赤坂離宮|State Guest House|迎賓館赤坂離宮|900
東京ドーム|Tokyo Dome|東京ドーム|500
ニコライ堂|Holy Resurrection Cathedral|ニコライ堂|400
両国国技館|Ryogoku Kokugikan|両国国技館|300
中野サンプラザ|Nakano Sunplaza|中野サンプラザ|300
井の頭恩賜公園|Inokashira Park|井の頭恩賜公園|900
多摩川|Tama River|多摩川橋梁_(中央本線)|600
国営昭和記念公園|Showa Kinen Park|国営昭和記念公園|1200
高尾山|Mount Takao|高尾山|3500
相模湖|Lake Sagami|相模湖|1200
猿橋|Saruhashi Bridge|猿橋|900
勝沼ぶどう郷|Katsunuma Vineyards|ぶどうの丘|1500
武田神社|Takeda Shrine|武田神社|2800
甲府城|Kofu Castle|甲府城|400
南アルプス|Southern Alps|甲斐駒ヶ岳|14000
八ヶ岳|Yatsugatake|赤岳|14000
諏訪湖|Lake Suwa|諏訪湖|2500
高島城|Takashima Castle|高島城|1300
松本城|Matsumoto Castle|松本城|1500
善光寺平|Zenkoji Plain|姨捨_(千曲市)|2500
川中島古戦場|Kawanakajima Battlefield|川中島古戦場|3000
善光寺|Zenko-ji Temple|善光寺|2800
奈良井宿|Narai-juku|奈良井駅|600
御嶽山|Mount Ontake|御嶽山_(長野県)|26000
寝覚の床|Nezame no Toko|寝覚の床|700
木曽福島|Kiso-Fukushima|福島関|900
馬籠宿|Magome-juku|馬籠宿|5000
中津川宿|Nakatsugawa-juku|中津川宿|900
恵那峡|Ena Gorge|恵那峡|3500
ナゴヤドーム|Nagoya Dome|ナゴヤドーム|1200
奥多摩湖|Lake Okutama|奥多摩湖|7000
御岳渓谷|Mitake Gorge|御岳渓谷|600
青梅鉄道公園|Ome Railway Park|青梅鉄道公園|700
皇居|Imperial Palace|皇居|900
日本武道館|Nippon Budokan|日本武道館|900
葛西臨海公園|Kasai Rinkai Park|葛西臨海公園|3500
幕張メッセ|Makuhari Messe|幕張メッセ|2500
日産スタジアム|Nissan Stadium|横浜国際総合競技場|1200
町田GIONスタジアム|Machida GION Stadium|町田GIONスタジアム|3500
'''.strip().splitlines()]
# Kept where the drawing or the request asks for them.
FIXED=[('su',34400,'めがね橋','Megane-bashi Bridge'),('st',135800,'めがね橋','Megane-bashi Bridge'),
       ('su',31630,'丸山信号場','Maruyama Signal Station'),('st',133030,'丸山信号場','Maruyama Signal Station')]
# Articles without machine-readable coordinates; approximate map positions.
BY_HAND={'富士山':[35.3606,138.7274],'成田山新勝寺':[35.7861,140.3184],'川中島古戦場':[36.5903,138.1861],
         '春日山城':[37.1489,138.2050],'高田城_(越後国)':[37.1103,138.2556],'河村城':[35.3605,139.0806],'浜離宮恩賜庭園':[35.6597,139.7634],
         '掛川城':[34.7753,138.0142],'関ヶ原古戦場':[35.3706,136.4614],'高槻城':[34.8447,135.6178],'梅田スカイビル':[34.7053,135.4903],
         '阪神甲子園球場':[34.7213,135.3616],'錦帯橋':[34.1676,132.1783],'関門橋':[33.9617,130.9587]}
TOMEI='東名高速道路'
# Odakyu, Chiyoda, Joban and Shonan lines, 29 December 2026.
MORE=[l.split('|') for l in '''
東京都庁舎|Tokyo Metropolitan Government|東京都庁舎|1300
新宿御苑|Shinjuku Gyoen|新宿御苑|900
明治神宮|Meiji Shrine|明治神宮|900
代々木公園|Yoyogi Park|代々木公園|800
豪徳寺|Gotoku-ji Temple|豪徳寺|700
よみうりランド|Yomiuri Land|よみうりランド|1800
日本民家園|Japan Open-Air Folk House Museum|川崎市立日本民家園|1200
丹沢大山|Mount Oyama|大山_(神奈川県)|8500
小田原城|Odawara Castle|小田原城|700
江の島|Enoshima|江の島|1500
新江ノ島水族館|Enoshima Aquarium|新江ノ島水族館|700
サンリオピューロランド|Sanrio Puroland|サンリオピューロランド|900
国会議事堂|National Diet Building|国会議事堂|700
東京タワー|Tokyo Tower|東京タワー|1800
湯島天満宮|Yushima Tenmangu|湯島天満宮|500
根津神社|Nezu Shrine|根津神社|500
東京スカイツリー|Tokyo Skytree|東京スカイツリー|4500
上野動物園|Ueno Zoo|恩賜上野動物園|700
柴又帝釈天|Shibamata Taishakuten|題経寺|1800
手賀沼|Lake Teganuma|手賀沼|2500
松戸中央公園|Matsudo Central Park|松戸中央公園|600
二宮町吾妻山公園|Azumayama Park|吾妻山公園|900
湘南平|Shonandaira|湘南平|1600
大船観音|Ofuna Kannon|大船観音寺|700
'''.strip().splitlines()]
# Toyoko and Minatomirai lines, the same day.
TOYOKO=[l.split('|') for l in '''
恵比寿ガーデンプレイス|Yebisu Garden Place|恵比寿ガーデンプレイス|1200
駒沢オリンピック公園|Komazawa Olympic Park|駒沢オリンピック公園|1700
等々力陸上競技場|Todoroki Stadium|等々力陸上競技場|1400
慶應義塾大学 日吉キャンパス|Keio University Hiyoshi|慶應義塾大学日吉キャンパス|700
日産スタジアム|Nissan Stadium|横浜国際総合競技場|2600
三ツ沢公園|Mitsuzawa Park|三ツ沢公園|1700
横浜ランドマークタワー|Yokohama Landmark Tower|横浜ランドマークタワー|700
横浜赤レンガ倉庫|Yokohama Red Brick Warehouse|横浜赤レンガ倉庫|800
横浜スタジアム|Yokohama Stadium|横浜スタジアム|700
山下公園|Yamashita Park|山下公園|500
横浜中華街|Yokohama Chinatown|横浜中華街|600
'''.strip().splitlines()]
MEGURO=[l.split('|') for l in '''
林試の森公園|Rinshi-no-mori Park|林試の森公園|900
東京科学大学 大岡山キャンパス|Science Tokyo Ookayama Campus|東京科学大学|600
洗足池|Senzoku-ike Pond|洗足池|1200
等々力陸上競技場|Todoroki Stadium|等々力陸上競技場|1400
慶應義塾大学 日吉キャンパス|Keio University Hiyoshi|慶應義塾大学日吉キャンパス|700
'''.strip().splitlines()]
MORELINES='od ou oe ow of oz ot oy cy cu jk jn ln lu lx lt lb'.split()
def fetch(path):
    out=json.loads(path.read_text()) if path.exists() else {};names=list(dict.fromkeys(t for _,_,t,_ in SIGHTS+TRUNK+CITY+MORE+TOYOKO+MEGURO if t not in out))
    for i in range(0,len(names),40):
        q=urllib.parse.urlencode(dict(action='query',prop='coordinates',redirects=1,format='json',colimit=500,titles='|'.join(n.replace('_',' ') for n in names[i:i+40])))
        r=json.load(urllib.request.urlopen(urllib.request.Request('https://ja.wikipedia.org/w/api.php?'+q,headers={'User-Agent':'Mozilla/5.0'}),timeout=30))['query']
        to={}
        for k in ('normalized','redirects'):
            for x in r.get(k,[]):to[x['from']]=x['to']
        at={p['title']:p['coordinates'][0] for p in r['pages'].values() if p.get('coordinates')}
        for n in names[i:i+40]:
            t=n.replace('_',' ')
            while t in to:t=to[t]
            if t in at:out[n]=[at[t]['lat'],at[t]['lon']]
        time.sleep(1)
    path.write_text(json.dumps(out,ensure_ascii=False,indent=0))
def sections():
    t=(drive/'NavigationAxis.inl').read_text();a,b=t.split('RasterSections')
    k=[tuple(map(float,x)) for x in re.findall(r'^    \{([-\d.]+),([-\d.]+),([-\d.]+)\},$',a,re.M)]
    return {e:k[int(i):int(j)] for e,i,j in re.findall(r'\{"(\w+)",(\d+),(\d+)\}',b)}
def pixel(lat,lon):
    s=256*2**14;return (lon+180)/360*s,(1-math.asinh(math.tan(math.radians(lat)))/math.pi)/2*s
def nearest(track,p,scale):
    best=(1e18,0.)
    for (m,x,y),(n,u,v) in zip(track,track[1:]):
        dx,dy=u-x,v-y;l=dx*dx+dy*dy
        t=0. if l==0 else min(1,max(0,((p[0]-x)*dx+(p[1]-y)*dy)/l))
        d=math.hypot(x+t*dx-p[0],y+t*dy-p[1])*scale
        if d<best[0]:best=(d,m+t*(n-m))
    return best
# The published point lies too far from the bridge, or names the wrong yard here.
DROP={('tg','原爆ドーム'),('ks','京都タワー'),('ta','酒匂川'),('tb','静岡車両区#沼津')}
NEW='ta tb tc td te tf tg sm tr tu ks ym jh'.split()
CITYLINES='kt kr mo mi mr yh ch az ce cs sh cw cn om oo cl tz nb ty hc'.split()
def append(path,NEW=NEW,own=None):
    '''Rows for the new sections only. Earlier rows, some set by hand, stay as they are.'''
    if '--fetch' in sys.argv:fetch(path)
    at={**json.loads(path.read_text()),**BY_HAND};at['静岡車両区#静岡']=at['静岡車両区#沼津'];tracks=sections();rows=[];lost=[];unused=[];seen=set()
    for label,en,title,reach in own or SIGHTS+TRUNK:
        if title in seen:continue
        seen.add(title)
        if title not in at:lost.append(title);continue
        lat,lon=at[title];p=pixel(lat,lon);scale=40075016.7/(256*2**14)*math.cos(math.radians(lat));n=0
        for e in NEW:
            if (e,title) in DROP:continue
            d,m=nearest(tracks[e],p,scale)
            if d<=float(reach) and tracks[e][0][0]+1<m<tracks[e][-1][0]-150:rows.append((e,round(m),label,en,d));n+=1
        if not n and (own or [label,en,title,reach] in TRUNK):unused.append(label)
    # Two sights within 60 m share one moment on the panel; the nearer one stays.
    rows=[r for r in rows if not any(o[0]==r[0] and o[2]!=r[2] and abs(o[1]-r[1])<60 and o[4]<r[4] for o in rows)]
    rows.sort(key=lambda r:(NEW.index(r[0]),r[1]));f=drive/'LandmarkTable.inl'
    old=[l for l in f.read_text().splitlines() if not re.match(r'    \{"(%s)",'%'|'.join(NEW),l)]
    assert old[-1]=='};'
    f.write_text('\n'.join(old[:-1]+['    {"%s",%d.,"%s","%s"}, // %d m'%r for r in rows]+['};'])+'\n',encoding='utf8')
    print(len(rows),'new rows; no coordinates:',lost,'; out of reach:',unused)
def main():
    if '--city' in sys.argv:return append(Path(sys.argv[1]),[k for k in CITYLINES if k in sections()],CITY)
    if '--more' in sys.argv:return append(Path(sys.argv[1]),[k for k in MORELINES if k in sections()],MORE)
    if '--toyoko' in sys.argv:return append(Path(sys.argv[1]),['qd','qu','qa','qb'],TOYOKO)
    if '--meguro' in sys.argv:return append(Path(sys.argv[1]),['qm','qn'],MEGURO)
    if '--append' in sys.argv:return append(Path(sys.argv[1]))
    path=Path(sys.argv[1])
    if '--fetch' in sys.argv:fetch(path)
    at={**BY_HAND,**json.loads(path.read_text())};rows=[(*r,0.) for r in FIXED];lost=[];unused=[]
    tracks=sections()
    for label,en,title,reach in SIGHTS:
        if title not in at:lost.append(label);continue
        lat,lon=at[title];p=pixel(lat,lon);scale=40075016.7/(256*2**14)*math.cos(math.radians(lat));n=0
        for e,track in tracks.items():
            d,m=nearest(track,p,scale)
            # The closest point must be abreast, not the end of the section.
            if d<=float(reach) and track[0][0]+1<m<track[-1][0]-150:rows.append((e,round(m),label,en,d));n+=1
        if not n:unused.append(label)
    # The motorway is a sight of its own on the Gotemba line.
    last=-999
    for m in re.findall(r'\{"gt",(\d+)\.,"%s"'%TOMEI,(drive/'RoadCrossings.inl').read_text()):
        if int(m)-last>400:rows.append(('gt',int(m),TOMEI,'Tomei Expressway',0.))
        last=int(m)
    # Uno -> Okayama is the same line turned round, 32.8 km.
    rows+=[('uo',32800-m,a,b,d) for e,m,a,b,d in rows if e=='un']
    order=[*tracks,'uo'];rows.sort(key=lambda r:(order.index(r[0]),r[1]))
    out=['// Generated by Tools/Routes/landmarks.py. Coordinates: ja.wikipedia (CC BY-SA 4.0),','// projected on the N02-25 axis; the last column is the distance from the line.',
         'inline constexpr Landmark LandmarkTable[]={']+['    {"%s",%d.,"%s","%s"}, // %d m'%(e,m,a,b,d) for e,m,a,b,d in rows]+['};']
    (drive/'LandmarkTable.inl').write_text('\n'.join(out)+'\n',encoding='utf8')
    print(len(rows),'rows; no coordinates:',lost,'; out of reach:',unused)
if __name__=='__main__':main()
