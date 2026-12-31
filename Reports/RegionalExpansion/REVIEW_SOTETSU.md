# RC4 相鉄関連の独立点検

2027年1月1日。対象は相鉄線内を通る6経路48列車。[列車別一覧](SOTETSU_REVIEW.csv) と [駅別一覧](TRACK_STATIONS.csv) を列車IDで突合し、修正前の全駅行について駅順、距離の増加、始終着、停車数、停車時のホーム有無を確認した。該当する不整合は0件だったが、**実際のホーム形状や開扉側が正しいとは限らない**。実機動画による合格は0件。

|経路|区間|列車|通過を含む駅行|始終発を含む停車|
|---|---|---:|---:|---:|
|p_so_yokohama|海老名→横浜|17|306|160|
|p_so_ebina|横浜→海老名|17|306|160|
|p_b3_eo|海老名→新横浜→小川町|4|256|154|
|p_b3_yo|湘南台→新横浜→小川町|2|126|76|
|p_b3_ek|海老名→新宿→川越|5|190|154|
|p_b3_yk|湘南台→新宿→川越|3|111|92|
|計||48|1,295|796|

同じメニューの p_b3_fj 新宿→藤沢2列車14駅行も同じ方法で確認した。相鉄線内を通らないため上表から除外。いずみ野線を走るのは湘南台発の計5本。直通逆方向といずみ野線の湘南台行きは未収録。

## 今回見つけた差異と修正

- [いずみ中央](https://www.sotetsu.co.jp/train/stations/izumichuo/) は [島式1面2線](https://www.ecomo-rakuraku.jp/ja/station/いずみ中央/) 。従来は相対式で左側にホームを生成した。湘南台発5列車のホームを島式に変更。停車3本では右側が開扉対象となり、通過2本では線間とホームの位置が変わる。
- [北参道](https://www.tokyometro.jp/station/kita-sando/yardmap/index_print.html) も [島式1面2線](https://www.ecomo-rakuraku.jp/ja/station/北参道/) 。小川町行き6列車すべて通過。いずみ中央と合わせて生成元の `Tools/Routes/sotokyu.py` と `SotokyuTrack.inl` の形状を変更した。既存駅順から4配列を再計算し、変更対象は上記2駅に限定した。線形・標高・地表は再生成していない。
- [中目黒](https://www.tokyu.co.jp/railway/station_map/pdf/ty03-naka-meguro.pdf) の内側2線は日比谷線。旧線の桜木町→渋谷だけ残っていた余分な並走高架を除外した。`ParallelDecks.inl` の525 m区間と `BranchLand.h` の両端を6経路で照合した。qd・qa は1,950〜2,475 m、qu は25,800〜26,325 m、qb は23,800〜24,325 m、eo は40,925〜41,450 m、yo は38,125〜38,650 m。旧線でも中目黒・日吉に専用の駅構造を適用。2004年以前の線形に現代の日比谷線7両編成は追加していない。
- [JR武蔵小杉の2022年12月供用開始資料](https://www.jreast.co.jp/press/2022/yokohama/20220916_y1.pdf) による下りホームは長さ311 m、基本幅約5 m。相鉄・JR直通と新宿→藤沢のほか、従来1面2線を仮設定していた湘南新宿ライン4列車にも専用駅構造を適用。高崎→小田原と宇都宮→逗子は下り左、逆方向は上り右。線路、駅描画、新幹線高架の上下判定を共通化した。東急武蔵小杉は別駅として扱う。階段の位置・開口、南武線の交差、通路とホーム端は要実機照合。

## 重点地点の確認と保留

|地点|確認した処理|残る確認|
|---|---|---|
|[相鉄海老名](https://cdn.sotetsu.co.jp/media/2026/train/stations/ebina_02.pdf)・[小田急海老名](https://www.odakyu.jp/station/ebina/homeview/)|本線と海老名発直通9本で左の小田急4線、2面、留置線、駅舎を配置。直通は小田急10両の接近を指定|並走距離・線路間隔は近似。ホームからの見え方、合流部、停車中の車両出現時刻、俯瞰時の端部を撮影。横浜発では接近演出なし|
|[かしわ台](https://cdn.sotetsu.co.jp/media/2022/train/stations/kashiwadai_02.pdf)・[瀬谷](https://www.sotetsu.co.jp/media/2019/trans/train/station/pdf/seya_01.pdf)・[二俣川](https://cdn.sotetsu.co.jp/media/2022/train/stations/futamatagawa_01.pdf)・[西谷](https://www.sotetsu.co.jp/train/stations/nishiya/)|現行データは各2面4線。かしわ台、瀬谷、西谷では横浜行きと直通でホーム側が異なる|番線の差を一括修正せず列車別の待避・発着番線と突合する|
|[いずみ野](https://www.sotetsu.co.jp/media/2019/trans/train/station/pdf/izumino_01.pdf)・[羽沢横浜国大](https://cdn.sotetsu.co.jp/media/2026/train/stations/hazawayokohamakokudai/hazawayokohamakokudai.pdf)|いずみ野2面4線、羽沢横浜国大2面2線。JR・東急分岐の描画あり|立体交差、屋根、羽沢貨物線との位置関係|
|[新横浜](https://www.tokyu.co.jp/special/chokutsusen/assets/pdf/station-map2025.pdf)・[日吉](https://www.tokyu.co.jp/railway/station_map/pdf/ty13-hiyoshi_0.pdf)|新横浜2面3線、日吉2面4線。専用の天井・駅ビルを配置|外観、ホームドア、柱と架線の干渉、駅前後の合流。[元住吉の外側通過線](https://www.tokyu.co.jp/area/motosumiyoshi/article/arti-01K8W9Q5CS12XKTTGPDEEJMP7G/)と[祐天寺の中央通過線](https://www.tokyu.co.jp/railway/station_map/pdf/ty04-yutenji_0.pdf)の渡り・追越運用|
|中目黒の車両|現在線と相鉄直通の内側にメトロ・東武各7両を配置するコードあり|静止した簡易モデル。営業運転、発着順、旧線の時代別車両、ホーム端の車体干渉、別の浮遊物の有無|
|[直通先の路線名](https://www.tokyu.co.jp/special/chokutsusen/)・[明治神宮前〈原宿〉](https://www.tokyometro.jp/station/meiji-jingumae/index.html)|運転画面は新横浜→日吉→渋谷→和光市で順に東急新横浜線、東急東横線、東京メトロ副都心線、東武東上線に切替。駅名は指定の全角記号で「明治神宮前＜原宿＞」。副都心線・千代田線・直通データと駅名板の原稿を確認|停車距離誤差による切替遅延、Cook済み駅名板、音声。系統選択時の名称は継続使用|

## 再確認

`Tests/Routes/test_expansion.cpp` と駅別一覧の再出力で形状、開扉、反対線間隔、余分な並走高架の除外を確認し、結果は [テスト記録](TEST_RESULTS.md) と照合する。RC4の新規パッケージで各駅進入・停車・発車後を前方・左右から録画し、列車ID・方向・距離・天候・映像時刻で対応付ける。この独立点検の範囲はソース、登録データ、公開資料であり、全線実景照合・UE描画・GPU計測は未実施。

[東急の改良記録](https://www.tokyu.co.jp/history/chapter08_2_1/)を参照し、現在の祐天寺は28本（停車6・通過22）に2面3線を適用。旧線4本は2面2線。[元住吉と祐天寺の追加工事](REVIEW_MOTOSUMIYOSHI.md)で下り側の接続も近似。
