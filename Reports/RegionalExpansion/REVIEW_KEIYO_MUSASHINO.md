# RC4 京葉・武蔵野の配線と旅客案内

2027年1月1日。14経路の駅・ドア・線路・橋梁を対象にした更新記録。[前回記録](REVIEW_KEIYO.md)の番号と誉田の併結・分割は維持した。地点は通過駅を含む。以下の番線は、同じ運転区間の実列車を参考にゲームで選んだ例であり、全列車の番線を再現したとは扱わない。

|経路ID末尾|区間|片道の地点／停車|今回の主な変更|
|---|---|---:|---|
|z0・z1|東京～勝浦|36／25|新浦安で内側本線を使用、千葉みなと上りは単式側へ|
|z2・z3|東京～成東|26／19|勝浦系統と同じ京葉区間の配線。大網以遠の東金線を維持|
|z4・z5|東京～蘇我|18／18|新浦安の下り2番線・上り4番線、千葉みなと下り1番線・上り3番線|
|z6・z7|府中本町～西船橋|26／26|貨物中線、島式駅、吉川美南の方向別取扱い|
|z8・z9|むさしのドリーム|35／30|東京から市川塩浜経由。府中本町基準で進行方向が反転する区間のホームと橋を統一|
|z8・z9|東京～府中本町 各駅停車|35／35|E231系。八丁堀・越中島・潮見・吉川美南・越谷レイクタウンにも停車し停止目標を表示|
|za・zb|むさしの号|14／11|西浦和で島式の外側を通過、与野・さいたま新都心で貨物線を走行。国立の大宮行きは2番線|
|zc・zd|府中本町～海浜幕張|30／30|海浜幕張2番線着・同番線発。出発時は進行方向が反転|

## 番線とドア

[JR東日本 931Y](https://timetables.jreast.co.jp/2701/train/115/117091.html)・[736Y](https://timetables.jreast.co.jp/2701/train/165/165471.html)・[869E](https://timetables.jreast.co.jp/2701/train/130/132341.html)・[1712E](https://timetables.jreast.co.jp/2701/train/135/135851.html) と [京葉線の開扉側](https://origuchi.webtool-japan.com/stations/keiyo/list) を参照。前回の14例で異なっていた327新浦安・331千葉みなと・345海浜幕張はすべて自線・対向・側線・ホーム面の相対位置を変更して左側を使用。[千葉みなとの島式と単式](https://stationjr.nengu.jp/JR_higashinihon/st0038.html) は両面の中線を廃止し、1・2番線が同じ島式、3番線が独立した配置。海浜幕張からの復路は2番線を逆向きに使用する。運行ごとの進路選択と信号制御は今後の検査対象。

[武蔵野線の開扉側](https://origuchi.webtool-japan.com/stations/musashino/list) を照合。北府中・北朝霞・東川口・船橋法典で島式に修正し、吉川美南は西船橋方面1番線、府中本町方面3番線に設定。[西国分寺](https://ekimeguri.blog.jp/nishikokubunji.html)、[新秋津](https://ameblo.jp/s-limited-express/entry-12499635770.html)、[東浦和](https://ameblo.jp/s-limited-express/entry-12702943246.html)、[南流山](https://ameblo.jp/s-limited-express/entry-12746300046.html)、[市川大野](https://ameblo.jp/s-limited-express/entry-12752206863.html) は相対ホーム間に貨物中線を追加。[府中本町](https://stationjr.nengu.jp/JR_higashinihon/st0437.html) は武蔵野線の島式と外側の通過線2本を実装。南武線側のホームと線路は未収録。

[旧むさしのドリーム](https://igtekken.cloudfree.jp/HINODE/209.pdf#page=24) の東京・新木場・葛西臨海公園・舞浜・新浦安・市川塩浜・西船橋と当時の武蔵野線各駅を確認。越谷レイクタウン・吉川美南は通過地点として残り、開業前の景観は未再現。[むさしの号 大宮行き](https://timetables.jreast.co.jp/2701/train/030/034851.html)・[八王子行き](https://timetables.jreast.co.jp/2701/train/030/034801.html) の11駅順を検査対象に設定。[中央線の開扉側](https://origuchi.webtool-japan.com/stations/chuo/list)、[国立](https://wadattsu261.com/content/kunitachi-chuorapidhome-info/)、[八王子](https://wadattsu261.com/content/hachioji-chuorapid-hachiko-kawagoehome-info/)、[大宮](https://wadattsu261.com/content/jm-musashinohome-all-info/6/) と照合。立川は中央線部分、大宮は代表する着発面を扱い、全線のホーム・貨物設備や全分岐は未再現。

[西浦和](https://ninotugi.blog.fc2.com/blog-entry-288.html) は内側2線が島式に接し、大宮支線の2線が外側を通る。[与野](https://ameblo.jp/s-limited-express/entry-12774535877.html)・[さいたま新都心](https://ameblo.jp/s-limited-express/entry-12781236400.html) は大宮支線・貨物側の走行線にホームが接しないよう分離し、東側に京浜東北線と東北本線を並べた。駅間の代表8線を連続表示し、駅の前後で標準の分岐へ摺り付ける。線路間隔・合流点・操車場全体の接続は推定。走行映像で中央線との位置関係、与野付近の上下交差、各分岐での浮きと支障の確認が必要。

## 景観と案内

[荒川橋梁](https://freedomwalk.blog.fc2.com/blog-entry-122.html) は約1,300ゲームmのうち水面を一部に限定し、トラスと河川敷を分離。[江戸川橋梁](https://www.ktr.mlit.go.jp/edogawa/study/sora/edo/detail/27ha03.html) は実長409.45 mに対し400ゲームmの下路トラス。吉川手前の中川と[日野～立川の多摩川](https://bokka.cloudfree.jp/2009/02/10/tamagawa-kyoryo/)にも橋を追加。位置は既存線形の25 mセルによる概算。トラスは既存共通モデルで、実橋の塗色や支間長は別検証。水面以外にビルが並ばないよう通常の市街地描画を除いた。

[JR東日本東京近郊路線図](https://www.jreast.co.jp/map/pdf/map_tokyo.pdf) に基づき東京・立川・大宮等の乗換、新習志野と幕張豊砂の系統別案内を補完。京葉線と武蔵野線が重なる駅で乗車中の系統を除く。英字のみ表示できる案内板で内部IDを出さないよう、京葉・武蔵野・ほくほく・大糸の直通先込み171駅に簡易英字名を付した。[駅ナンバリング図](https://www.jreast.co.jp/e/downloads/pdf/numbering_e.pdf) も参照。全駅の大文字・ハイフンの公式表記一致は未認定。

## 回帰検査

- `test_keiyo_musashino` は駅順・停車数、番線ごとのホームと扉、中央通過線、両方向の橋位置と水面、乗換、英字の欠落を検査する。
- `test_regional_inventory trials` は外側線路と通過時に自線へ接しないホームを検査。`test_regional_inventory honda` で誉田の編成変更を別に確認する。
- 統合担当の実行で `test_keiyo_musashino` が合格。元データの停車数と171駅の英字表の集合一致をPythonで照合した。その後、E231系の5駅の停止目標を補完し、京葉地下区間の坑口に自動生成される山・樹木を除外。これらUEの描画変更は単体試験の対象外。実測FPS、映像、車両の再現度、全駅の実配線に対する合格は付けていない。
