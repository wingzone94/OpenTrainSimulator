# Beta 3 のダイヤ、配線、検証範囲

> 旧版の運行記録です。宇野みなと線の4便は [Beta 4 の時刻と編成](UnoCalibration.md) を参照してください。

個人利用のMac用試作。実際の運転や旅行の案内には使用できない。運転区間と行先表示が異なる場合は先に運転できる区間を記す。

| 運転区間 | 距離 | 収録した行先と車種 | 設定の根拠と留保 |
|---|---:|---|---|
| 国府津→沼津 | 60.2 km | 普通 沼津行。313系・211系・315系 | [2531Mの公表時刻](https://timetables.jreast.co.jp/2612/train/025/026081.html)を参考に設定。車両を選択可能にし、山北と裾野では異なる年代の特急と交換する |
| 大船→横浜 | 22.1 km | 各駅停車 大宮行・南浦和行はE233系1000番台。八王子行は横浜線のE233系6000番台・205系 | 横浜で乗務終了。終点と区別し、車外表示・放送も直通に合わせる。横浜以北は運転不可 |
| 岡山→宇野 | 32.8 km | 普通 宇野行。113系・223系・227系 Urara | 旧塗色、退役車、他区間を主に走る編成も登場 |
| 久里浜→成田空港 | 100.0 km | 快速 成田空港行。E235系1000番台 | 久里浜〜千葉は既存の短縮軸60 kmを維持。千葉〜空港は40 km。東千葉は通過、空港第２ビルに停車 |
| 我孫子→成田 | 32.9 km | 普通 成田行。E131系0番台 | 駅順と所要時間は公表例を参照。指定車の配車は本作独自の設定 |

## 乗降位置と線路

構内図や配線略図のホーム面数、線路数、乗降側を確認し、走行可能な旅客線を中心に図形を組んだ。原図は再配布しない。複数路線の乗換駅、側線、貨物線、短い切欠き、他社線と車両基地は一部省略した。信号、ポイント、ホーム幅、設置間隔はゲーム上のモデル。列車ごとの実際の番線や位置精度は未確認。

- [御殿場線](https://www.haisenryakuzu.net/documents/jr/tokai/gotemba/)の上大井、谷峨は相対式。南御殿場、大岡は右側に単式。岩波は[JR東海の新上りホーム供用](https://jr-central.co.jp/news/release/_pdf/000039552.pdf)を踏まえ、下りホームの旧上り側を柵付きとした。
- [根岸線](https://www.haisenryakuzu.net/documents/jr/east/negishi/)では新杉田、山手、石川町、関内が相対式。桜木町は島式2面3線、根岸と磯子は旅客ホームを優先。
- [宇野線](https://www.haisenryakuzu.net/documents/jr/west/uno/)は妹尾や八浜を含め相対式。備中箕島、常山と行き違い駅を区別。茶屋町の四国方面は案内のみ。
- [国土交通省の成田空港アクセス資料](https://www.mlit.go.jp/koku/content/001893809.pdf#page=33)と地理院の鉄道中心線を参考に、成田から2.1 km、千葉から31.3 km付近で空港支線を単線に切り替える。分岐の曲率や信号場構内は簡略化している。
- [成田線](https://www.haisenryakuzu.net/documents/jr/east/narita/)は[東我孫子](https://josef1927.com/Narita_Line/Higashi-Abiko.html)に柵を設け、[安食](https://www.town.sakae.chiba.jp/kurashi/kokyokotsu/train/page005599.html)を相対式に変更。[JR空港第２ビル](https://wadattsu261.com/content/naritaairportterminal2-naritahome-info/)では成田空港行きの開扉を左にした。
- [総武本線](https://www.haisenryakuzu.net/documents/jr/east/sobu/)の幕張本郷、幕張、新検見川、西千葉は各停用のホームを別に設ける。津田沼から稲毛までの快速ダイヤは通過。総武快速線の駅を増やさない。
- [ハピラインふくい線](https://www.haisenryakuzu.net/documents/pr/hapiline/)の20駅に共通の駅配置を使用。しきぶは2面をずらし、敦賀は在来線の主要な3面、福井は2面に分ける。小浜線の切欠きや新幹線の全線路は対象外。[相鉄本線の18駅はこちら](SotetsuPlatforms.md)。

## 速度と信号の確認状況

[御殿場線](https://www.u-shizuoka-ken.ac.jp/guide/outline/oike01/ground18/)の路線最高速度は駅間すべてで出せる速度とは異なる。[JR東日本の根岸線の案内](https://www.jreast.co.jp/press/2026/ueno_j/20261105_u01.pdf)にある列車制御と本作の自動運転も区別する。本作は、停車駅と停止位置に連動する簡易的なシナリオ信号、事前に指定した位置別速度、停止余裕に基づく補助制動を用いる。全地点の実制限、信号位置、各現示と運転曲線の再現は未達。前面展望のサムネイル・動画の説明・路線最高速度を局所制限の根拠として扱わない。駅間の全標識・信号を方向別に照合するまでは試作扱いとする。

### 速度資料の読み方と再検査

| 区間 | 公開情報 | 本作の検査と残る課題 |
|---|---|---|
| 岡山〜茶屋町、茶屋町〜宇野 | [JR西日本、線区別最高速度](https://www.westjr.co.jp/company/info/issue/data/pdf/data2025.pdf#page=25) に順に100、95 km/h | 岡山起点14,900 mの両側を別々に照合。境界をまたぐ設定も両側で検査する。個々の曲線・分岐の制限は未照合 |
| 千葉〜佐倉〜成田〜成田空港 | [JR東日本 E235系](https://www.jreast.co.jp/train/local/e235.html) の系列最高120 km/h。[成田空港高速鉄道](https://www.narita-kousoku.jp/) の土屋〜空港は約8.7 km、設計最高130 km/h | 車両側の上限120 km/hを検査。土屋から単線とし、特急列車の速度設定を快速に流用しない |
| 我孫子〜成田 | [E131系](https://www.jreast.co.jp/train/local/e131.html) の系列最高は110 km/h。[乗車記録](https://nihonnohatemade.blog.fc2.com/blog-entry-2515.html) にある支線の上限は二次情報 | 本作は最大85 km/h。車両性能や他区間の数値を局所制限には使わない。0番台の充当は特別設定 |
| 大船〜横浜 | [JR東日本 E233系](https://www.jreast.co.jp/train/local/e233.html) の運行区間、[京浜東北・根岸線の自動運転資料](https://www.jreast.co.jp/press/2026/ueno_j/20261105_u01.pdf)を参照 | ゲーム上の最大は95 km/h。系列共通の数値と、各番台・列車に個別に適用される制限を区別。実際の車内信号の再現は未達 |
| 相鉄・ハピライン | 相鉄本線の[沿線記事](https://takumick.com/2017/07/13/sotetsu-osoi/)は補助資料。ハピラインは下の快速前面展望を参照 | 相鉄の種別別ランカーブは未確認。敦賀方面からの2本は110 km/h未満の設定を検査。全速度標の一致は未確認 |

`audit_timetable` は各ダイヤを1運行ステップずつ進め、区間内の最高速度と制限超過の有無、目標時刻に対する停車のずれを記録する。指定範囲の便、停車駅の結果と、速度帯ごとの結果を別のCSVに書く。結果は本作内の再現性を調べるためのもの。路線そのものの実測値や、描画性能の採点には使用できない。

## 営業距離の基準

営業キロ小数第1位の差を採用。停止位置と実距離の誤差は要検証。公開時刻表は列車の行先と所要時間の点検用、個別の通過時刻、速度と閉塞区間の根拠にはしない。秒単位の運行は試走で設定する。

- [御殿場線](https://kippu-navi.com/data/lines/%E5%BE%A1%E6%AE%BF%E5%A0%B4%E7%B7%9A) は国府津、下曽我、上大井、相模金子、松田、東山北、山北、谷峨、駿河小山、足柄、御殿場、南御殿場、富士岡、岩波、裾野、長泉なめり、下土狩、大岡、沼津。国府津起点のmは 0 3800 6500 8300 10200 13100 15900 20000 24600 28900 35500 38200 40600 45300 50700 53500 55600 57800 60200
- [根岸線](https://kippu-navi.com/data/lines/%E6%A0%B9%E5%B2%B8%E7%B7%9A) は大船、本郷台、港南台、洋光台、新杉田、磯子、根岸、山手、石川町、関内、桜木町、横浜。横浜からの距離を反転した大船起点のmは 0 3600 6100 8000 11000 12600 15000 17100 18300 19100 20100 22100。[JR東日本の大宮直通例](https://timetables.jreast.co.jp/2612/train/010/012271.html) 450B 大船発から横浜発まで31分。
- [宇野線](https://kippu-navi.com/data/lines/%E5%AE%87%E9%87%8E%E7%B7%9A) は岡山、大元、備前西市、妹尾、備中箕島、早島、久々原、茶屋町、彦崎、備前片岡、迫川、常山、八浜、備前田井、宇野。岡山起点のmは 0 2500 4500 8300 10200 11900 13200 14900 18100 20900 22800 24100 26600 30300 32800。[JR西日本の直通例](https://timetable.jr-odekake.net/train-timetable/48311?date=20260911) 657M は57分、[朝の例](https://timetable.jr-odekake.net/train-timetable/123281?date=20261011) 635M は途中の長い停車あり。
- [大船発南浦和行](https://timetables.jreast.co.jp/2612/train/070/074841.html) 560A 大船発から横浜発まで33分。[大船発八王子行](https://timetables.jreast.co.jp/2612/train/140/143941.html) 2131K 所要31分。行先と収録終端は別。
- 前面展望の候補　[御殿場線](https://www.youtube.com/watch?v=aF8FFYhRXus)　[根岸線](https://www.youtube.com/watch?v=VATnOI0mr-g)　[宇野線](https://www.youtube.com/watch?v=yI9fslVdtp8) 。タイトル・説明欄から対象を選定。動画本編の視聴と標識の全件確認は未完了。
- [成田線我孫子支線](https://railway.sidearrow.net/line/detail/0f9f73b4/?type=passengers) の我孫子起点のmは 0 3400 6300 8900 12100 14000 18300 23200 27800 32900。[JR東日本 823M](https://timetables.jreast.co.jp/2612/train/015/017801.html) の停車駅と所要47分を参照。E131系0番台の配車はゲーム内設定。

## 駅名標と地名
- [御殿場駅・駅名標の掲載例](https://sta.nuttari.net/jrc/gotemba/gotemba)、[港南台](https://ekimeihyo.kurikomisan.com/jr_east/negishi/konandai.html)、[宇野の帯色変更](https://kansai-jruser.com/archives/51995971.html)、[宇野線の読み](https://railway.sidearrow.net/line/detail/21af41ee/)、[成田線我孫子支線の読み](https://www.tetsudo.com/column/1653/)。資料から配色と駅名の表記を確認するための参照先。画像やロゴを収録せず、既存書体と自作の線・矢印で組版。全時代・全箇所の完全照合は未了。

## トンネル
- 国土地理院・最適化ベクトルタイルのRailCL（トンネル、地下）をN02軸から24 m以内で採用。複数タイルの同じ坑口は重複を除く。根岸線の横浜側 21899〜21944 はJR以外なので除外。空港地下区間は営業距離38km以降を既存モジュールと接続。表示名と距離はゲームの近似。正式名称や現行延長の照合が不十分な区間は駅間名を使う。
- [御殿場線の第1・2号間](https://trafficnews.jp/post/82006/2)、[箱根第3・4号と第6号甲乙](https://holytiger.blog.fc2.com/blog-entry-13.html)、[第7号](https://llkusaba.karou.jp/eki/zenmen/yaga_gote.htm)、[根岸線の順序](https://neorail.jp/forum/3413/)、[山手周辺](https://blog.hamatokotan.com/station/yamate/)、[矢部野・矢口台](https://favorite-selection.com/railwaypagenegishisentop1.html)、[大道](https://softmachine045.seesaa.net/article/509380175.html)。
- [玉野市](https://www.city.tamano.lg.jp/uploaded/attachment/9910.pdf)と[旧児島トンネル](https://dobohaku.com/dobotetsu/2024/04/07/135/)を照合。電化時に変更があり旧坑口の656.8mは採用せず。現在線の距離は国土地理院の投影値。[寺崎](https://www.library.city.sakura.lg.jp/viewer/info.html?id=483)、[下台](https://obsolete-transport.lalulintas.net/Shimodai_old.html)は名称の確認用。

## 敦賀発の快速と福井高架

[快速の前面展望（敦賀→福井、tyuner ALL-net）](https://www.youtube.com/watch?v=-YYu2sB9UVc) をブラウザで区間ごとに確認。提供された1023Mの時刻表の停車順と同じ。映像内で列車番号は確定できていない。実写や元音声は収録していない。

| 映像内の位置 | 見えたもの | 試作での対応 |
|---|---|---|
| [1分23秒](https://www.youtube.com/watch?v=-YYu2sB9UVc&t=83)〜3分52秒 | 敦賀は左ホーム。庫と高架、立体交差、踏切、道路橋、右カーブの先に複線の坑口 | 3島6線のうちホームを左に見る線へ。高架の交差、庫、踏切、跨線橋、民家を配置 |
| [11分14秒](https://www.youtube.com/watch?v=-YYu2sB9UVc&t=674)〜13分13秒 | 長い暗区間、坑口の先の短い屋根、南今庄の短いホーム屋根、草地 | 敦賀から南今庄は16.6 km。北陸トンネルを13.87 kmのまま保ち、出口から空を挟んで開放側面の覆いを設置 |
| [19分14秒](https://www.youtube.com/watch?v=-YYu2sB9UVc&t=1154)、25分55秒、31分05秒 | 南条は右、武生と鯖江は左。跨線橋の先に低層街区と田園 | 乗降側、停車標、ホーム面と側線の位置を合わせ、土地利用で里山と平野を分けた |
| [39分57秒](https://www.youtube.com/watch?v=-YYu2sB9UVc&t=2397)〜41分20秒 | 赤褐色のトラス、右側の高架、左の市街地、駅進入部の分岐と右ホーム | 川の中央付近に鋼橋、後続に高架上の拡幅と上屋を配置 |

[福井県の連続立体交差事業](https://www.pref.fukui.lg.jp/doc/tokei/ekisyu.html)の旧北陸本線高架延長3.3 kmと[日本車輌の足羽川橋梁](https://www.n-sharyo.co.jp/business/tekko/bridge/pro_railbridge.htm)の形式を参照した。ゲーム座標52.30〜55.60 kmを高架化し、川の帯と両岸を含む53.15〜53.275 kmに専用の塗色を使用。起終点、勾配、高さ、橋脚や桁の寸法は描画用の概算。実測の縦断図は未入手。列車の速度やブレーキの計算には使わない。

映像の40分26〜31秒に線路左側の「35」が読めた。既存の進入制限の開始・解除位置や条件までを証明するものではない。複数線の信号灯を映像の色だけで自列車用とは扱わず、通過時刻も録画の尺から算出しない。信号現示と速度標の全区間一致は未確認。

## 接続の表記
- [相鉄路線図](https://cdn.sotetsu.co.jp/media/2024/about/services/pdf/sotetsu-group-handBook_2024-2025.pdf#page=44) の相鉄本線といずみ野線、新横浜線を参照。広域図の周辺線は乗換経路を示すための主要駅抜粋。羽沢横浜国大・新横浜や湘南台への本線ダイヤの移動は不可。
- [茶屋町の瀬戸大橋線接続](https://eki.jr-odekake.net/premises?id=0651608)。ハピラインふくいは敦賀、越前花堂、大聖寺の接続方向を記載。各線とも現実の乗換保証をしない。
