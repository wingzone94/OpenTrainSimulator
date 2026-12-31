# 京葉線確認記録

2027年1月1日。比較元は32ba990。既存の試走番号を維持し、勝浦・成東の停車駅は旧土休日の運行を参考にした。時刻と編成を含め架空設定。比較時点の東京〜蘇我はゲーム内42,850 m。実測距離や営業キロの表示ではない。

## 運行

|番号|区間|確認内容|
|---|---|---|
|327〜334|東京〜蘇我|上下各4本、18駅。209系500番台・E233系1000番台・103系・201系。代走や他線の塗装・編成が残る。|
|323・324|東京〜蘇我〜大網〜勝浦|上下各1本。京葉区間11駅停車。永田・本納・新茂原・八積を通過に修正。従来の各29駅から各25駅。|
|325・326|東京〜蘇我〜大網〜成東|上下各1本、各19駅。大網で東金線へ。|
|339・340|東京〜市川塩浜〜西船橋〜府中本町|むさしのドリーム。両方向とも二俣新町を経由しない。旧ダイヤと異なる時刻、当時未開業の駅の描画、横浜線205系代用が残る。|
|345・346|府中本町〜西船橋〜南船橋〜海浜幕張|二俣新町を経由せず新習志野・幕張豊砂に停車。現行の東京発着各停は別途必要。|

[JR東日本の東京〜蘇我各停](https://timetables.jreast.co.jp/2701/train/115/117091.html)、[海浜幕張方面の直通](https://timetables.jreast.co.jp/2701/train/130/132341.html)、[2024年改正](https://www.jreast.co.jp/press/2023/chiba/20231215_c01.pdf#page=8)、[旧快速の記録](https://odekake.life/keiyo-line_commuter-rapid/)を参照。勝浦・成東は独立した10両固定のE233系5000番台。誉田での前4両成東・後6両勝浦への分割と逆方向の併合、短いホーム、専用の行先・進路・信号は未再現。成東0番線に10両が収まる扱いは実際と異なる。武蔵野線の209系・E231系も8両への調整が必要。

## 配線・高さ

- [東京](https://media.jreast.co.jp/articles/905)の地下駅は1面2線から2面4線へ。車止めを配置し、越中島から潮見への上り勾配、蘇我側の地平への接続を追加。地下の端は東京基準のゲーム内3,950 m。縦断と構造物は推定。
- [京葉線配線資料](https://www.haisenryakuzu.net/documents/jr/east/keiyo/)を参照。八丁堀・越中島・潮見・新木場・舞浜・二俣新町を島式に修正。[葛西臨海公園](https://ameblo.jp/s-limited-express/entry-12475229070.html)は内側2線の間に1面、通過列車は外側2線を使用。舞浜の列車長別停止位置と新浦安の待避割当は未再現。
- [西船橋](https://www.jreast.co.jp/estation/stations/1171.html)の京葉・武蔵野ホーム、[南船橋](https://www.jreast.co.jp/estation/stations/1500.html)、[海浜幕張](https://www.jreast.co.jp/estation/stations/413.html)は2面4線、[新習志野](https://kaisatsugazo.net/shin-narashino.html)は3面4線。全分岐・留置線や折返し番線、立体交差、京葉車両センターは未完成。
- [幕張豊砂の設計](https://www.jred.co.jp/projects/p127.html)と[開扉側](https://wadattsu261.com/content/makuharitoyosuna-keiyohome-info/)を照合。上り高架と下り地平の間を7.36 mと仮定し、上下とも進行方向右側にホームを配置。千葉みなとは2面3線、[蘇我](https://www.jreast.co.jp/press/2025/chiba/20250911_c01.pdf)は3面6線。蘇我の折返しと直通で自線の位置を変える。貨物線・他社線や側線の全接続は未確認。
- [外房線](https://www.ekimeguri.com/lines/jr-e/sotobo/index.html)で上総一ノ宮〜東浪見、長者町〜御宿を単線化し、[三門](https://kaisatsugazo.net/mikado.html)は1面1線。誉田・上総一ノ宮・大原・勝浦は2面3線。交換・待避列車の運行や実際の番線割当、駅舎と沿線の一致は未認定。

試験結果は [TEST_RESULTS.md](TEST_RESULTS.md) と [駅別台帳](TRACK_STATIONS.csv) を参照。時刻表・ゲーム内経路・描画の各判定を分ける。資料の画像は収録していない。
