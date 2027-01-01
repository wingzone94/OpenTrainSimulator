# RC4 ほくほく線・大糸線の運転条件

12経路の経路ID、駅IDと既存線形を保持。車両・列車名は別管理。時刻はゲーム内の相対秒で、年代ごとの停車例と現在の乗換案内を区別する。

## ほくほく線

|経路|扱い|停車・所要時間|上限|
|---|---|---|---|
|q0 / q1|普通、全12駅|六日町〜犀潟 約58分、交換待ちは固定しない|95 km/h|
|q2|超快速、2015年参考|越後湯沢・十日町・直江津 57分|ほくほく線内110 km/h|
|q3|超快速、2020年参考|直江津・虫川大杉・まつだい・十日町・六日町・越後湯沢 61分|同上|
|q4 / q5|旧はくたか、2002年参考|越後湯沢・直江津・魚津・富山・高岡・金沢、逆向きは糸魚川も停車。150 / 164分|ほくほく線内の一部160 km/h|

[北越急行の会社概要](https://www.hokuhoku.co.jp/company.html)の営業キロ59.5 kmに対してゲーム内のq0は59.300 km。直通時のHUDは上越線・ほくほく線・信越本線・旧北陸本線の各区間に切り替える。設備管理者IDは現行会社で別に保持。

[北越急行の速度案内](https://www.hokuhoku.co.jp/answer.html)、[2023年改正](https://hokuhoku.co.jp/press/20221216.pdf#page=2)、[2015年改正](https://www.hokuhoku.co.jp/press/20141219-n.pdf#page=1)、[2020年改正](https://hokuhoku.co.jp/press/20191213.pdf#page=1)、[JR東日本のはくたか増発資料](https://www.jreast.co.jp/press/2001_2/20011206/index.html)を参考にした。各停の所要時間、秒単位の補間、旧はくたかの中間駅間の運転時分、直通先・加減速区間の速度はゲーム用の仮設定。現行の定期列車とは扱わない。

[旧はくたかの設備](https://hokuhoku.co.jp/hakutaka.html)と[線区別の距離・速度資料](https://ja.wikipedia.org/wiki/北越急行ほくほく線)を参考に、赤倉・薬師峠・儀明の信号場を隣駅間の比率で既存トンネル内に配置した。q0では順に8,450 m、23,625 m、34,000 m。退避線中心間4.6 m、中央直線300 m、前後各240 mの分岐は描画用近似。旅客停車や乗降と切り離し、反対方向では左右を反転する。信号の現示は既存の進行状況に連動する簡略処理。年代別の休止、交換列車の排他、GG現示、信号機位置・分岐器の実測照合は未実装。くびき、[越後湯沢](https://stationjr.nengu.jp/JR_higashinihon/st0095.html)、[直江津](https://ninotugi.blog.fc2.com/blog-entry-245.html)の在来線旅客ホームと線数を修正。側線・番線指定の再現は未完了。

## 大糸線

[沿線の区間案内](https://info-otari.jp/oito_line/)の70.1 km＋35.3 kmに対し、ゲームでは松本〜南小谷が70.050 km、南小谷〜糸魚川が35.425 km。全線単線、南小谷でJR東日本の電化区間とJR西日本の非電化区間が接続する。南小谷の乗換は現在走行中の区間に応じて反対側だけを表示する。松本の中央本線、信濃大町の[扇沢方面](https://www.alpico.co.jp/traffic/local/hakuba/ogizawa/)、白馬の[八方方面](https://www.alpico.co.jp/traffic/station/hakuba_sta/)も案内する。

- q6 / q7 は33駅、q8 / q9 は9駅に停車。全駅停車の時刻は距離ベースの仮設定。
- qc / qe は松本・豊科・穂高・信濃大町・白馬・南小谷。現行の[JR東日本の改正資料](https://www.jreast.co.jp/press/2024/nagano/20241213_na01.pdf#page=3)では白馬発着に短縮されており、[停車例](https://timetables.jreast.co.jp/2701/train/110/111001.html)から南小谷まで延長した復刻想定。全区間の時刻は創作を含む。
- 松本〜信濃大町95、信濃大町〜南小谷85、南小谷〜中土65、中土〜小滝85、小滝〜糸魚川65 km/h。[JR西日本の線区別最高速度](https://www.westjr.co.jp/company/info/issue/data/pdf/data2025.pdf#page=25)、[東側の線区資料](https://ja.wikipedia.org/wiki/大糸線)を使用。局所の曲線・分岐制限を網羅していない。
- [北松本](https://sta.nuttari.net/jre/oito/kita-matsumoto)、[一日市場](https://sta.nuttari.net/jre/oito/hitoichiba)、[豊科](https://sta.nuttari.net/jre/oito/toyoshina)、[信濃松川](https://sta.nuttari.net/jre/oito/shinano-matsukawa)、[信濃常盤](https://sta.nuttari.net/jre/oito/shinano-tokiwa)、[信濃大町](https://sta.nuttari.net/jre/oito/shinano-omachi)、[配線資料](https://www.haisenryakuzu.net/documents/jr/east/oito/)などを参考に、島内・穂高・有明・安曇追分・簗場・白馬を含む交換駅のホーム型と線数を更新。開扉・ホーム長・現地の進入番線は要実機確認。

## 検査

Tools/Routes/Regional/snow_routes.py から一時領域に限定再生成。12経路の既存駅間データと停止座標に欠落なし、6経路×3信号場が前後410 mを含め既存トンネル内に収まることをPythonで確認。C++の独立検査は test_hokuhoku_oito をビルドし、ctest -R '^RC4_HokuhokuOito$' --output-on-failure で実行できる。描画、信号間隔、車窓動画、実時分、連続走行、高速時の読込みと性能はここでは合格にしていない。

初回の独立テスト通過後、旧北陸本線の運転条件との整合のため、q4・q5の小杉〜東富山にも暫定120 km/hを適用。根拠と切替位置の留保は [旧北陸本線の記録](REVIEW_HOKURIKU_COAST.md) に記載した。
