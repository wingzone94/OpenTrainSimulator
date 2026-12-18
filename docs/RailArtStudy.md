# 横須賀・総武快速線の造形ノート

2026年12月19日。個人用。Google画像検索で3系列の前後・運転台・側面と2階建て車を確認し、動画検索で時期別の走行資料を探した。設計資料の[観察元と制約](AstraVisualPlan.md)および[対向列車](AstraTrafficPlan.md)を併用。第三者の写真や録音、ゲーム画面、模型データ、ロゴを取り込んでいない。車号を特定した正確な復元や全方向の許諾確認は継続中。

|対象|反映した形状と観察元|要確認|
|---|---|---|
|113系|3扉、中央貫通扉、前面の青の境界、丸灯、2段窓、セミクロス席。[横須賀色の記録](https://commons.wikimedia.org/wiki/File:JRE-EC113-1000Yokosuka.jpg)。[同系列の寸法資料](https://isok.jp/rail/car/jrec/113spec.htm)はJR東海車のため機器寸法を共通と断定しない。|先頭車の年代、シールドビーム、台車、コック類|
|4号車 サロ124|[横須賀色の実車解説](https://www.tomytec.co.jp/tomix/products/n/8942.html)、[サロ124-12の公開写真](https://ja.wikipedia.org/wiki/ファイル:JR_ts124_12.jpg)。ステンレス地、上下階の間の青・クリーム・青の帯、車端の腰板、左右各2か所の片引き戸。[編成例](https://ameblo.jp/yururunotoki/entry-12807221245.html)に合わせて5号車に平屋のサロ110形1200番台を採用。|撮影日と個体差、室内配色、帯幅は写真観察の推定。写真の再利用は行わない。|
|E217系|[JR東日本の比較](https://media.jreast.co.jp/articles/4202)と[主要寸法](https://train.mi-ktt.ne.jp/jre/e217/)。傾斜した黒いガラス、3灯、中央部で途切れる更新色の帯。[二階建ての寸法](https://toyokeizai.net/articles/-/353903?page=3)は連結面間20.5m、台車間14.15m、幅2.9m。|普通車の座席区分、更新時期、スカートの形状|
|E235系1000番台|[車両解説](https://www.jametro.or.jp/upload/subway/fLSVhhnvtoFf.pdf#page=52)、[主要諸元](https://jrrollingstock.travel.coocan.jp/Urban/235-1000~jp.html)。横帯、青の額縁、上部の左右灯、クリームから青のドット。サロE234・E235は上下の窓と車端の小窓を別設定。|曲面の肩、ステップ、2階席頭上の位置、運転画面の実装|
|動画の比較候補|[1998年の113系](https://www.youtube.com/watch?v=MsTa_aMGWWM)、[E217系の記録](https://www.youtube.com/watch?v=v74JbQh8Vko)、[E235系の試運転](https://www.youtube.com/watch?v=JamOCy-MebM)。検索段階。|同じ画角で揺れ、戸閉め、連結を比較する試験は未完了。|

## 寸法の扱い

[原本の寸法](../Tools/RailArt/stock.json)の連結面間と車体長、扉位置を分離。既存の20m固定の車両定義は既存の停止誤差やリプレイの互換性を維持する。この場合、20.5mの原本は車端同士を合わせるため長手方向を20/20.5倍に縮める。展示室では原寸。台車の車輪下端のフランジが踏面より低くなる分は接触高さと区別する。レール側の位置は軌間にレール頭部の半幅を加えた中心位置で合わせる。

## 検証の分離

MCP for Blender 2.6.7のstdioセッションを使い、Blender 4.5.17 LTSの検証用シーンに対してプロトコル22で接続した。較正用ファイルに2つ、113.blendに26個のメッシュと材質を確認。サロ124の片開き扉は81cm、サロ110は70cmの設計仮値。スクリプトとFBX輸出後にUE4.27.2のFBX取込み結果を照合。初回はMetalの準備中に応答タイムアウトし、起動完了後の再接続に成功した。検証が終わったシーンの待ち受けは無効にした。
