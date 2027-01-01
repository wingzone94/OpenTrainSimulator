# RC5　285系の形状と号車別の照合

2027年1月1日。候補は審査中。ここに掲載した画像は生成した形状の静止画。UEの画面や実車写真は含まない。A〜Gは旧版の履歴を維持し、RC5の新しい点数は付けていない。

## 先頭車

|変更前|変更後|
|---|---|
|![旧斜め前](angle-before.png)|![新斜め前](angle-after.png)|
|![旧正面](face-before.png)|![新正面](face-after.png)|

同じ画角と照明の簡易CPU描画。旧FBXはbb2a5dc、新FBXの生成元は2388549。UVに対応する色と頂点色を使用。ガラスは視認用の仮色で、ヘッドライトの発光、夜間の照り返しや雨天の光沢は再現していない。別に[先頭車単体の12方向](cab-12.jpg)でfb3091cとbe4e3e2を比較した。可動扉と運転台は別部品のためこの図には出ない。車内、運転台、走行中の対向を含む品質基準の12視点は未完。

[鉄道コムの正面写真](https://www.tetsudo.com/event/54926/picture/51368/)と[鉄道ファンの走行写真](https://railf.jp/news/2024/05/07/083100.html)を参考に、前面の傾斜、窓柱、ワイパー、貫通扉、左右2灯と横長の尾灯、スカートを修正。[主要諸元](https://iamreck.g2.xrea.com/ec285/shogen.html)の屋根高さ4.09 m、幅2.935 m、先頭車21.67 mと中間車21.30 mを使用。20 m基準のFBXはゲーム側で長さを補正する。機器を含む外接寸法と車体基準は別。運転席・計器の高さを83 cm、中央方向に22 cm補正。窓と目線の相対位置はモデルで合わせた値。専用の計器盤への更新、台車中心間隔と車輪位置、ガラスと貫通路の実機照合は残る。

## 7両編成の構成

[JR西日本の編成・座席表](https://www.jr-odekake.net/railroad/train/sunriseseto_izumo/)とRailFileのI1編成各車を参照。2編成目は各番号に7を加える。窓の間隔、特に通路側や車端の開口、扉とラウンジの位置は推定。室内図は近側の外板と屋根を省いた断面。号車ごとの区画数の確認に使い、実際に客室から見える範囲の判定には使わない。

|号車と資料|部品|今回の表現|車体と室内|
|---|---|---|---|
|[1](https://railfile.jp/west/car/2014/11/tnc285-2.html)・[7](https://railfile.jp/west/car/2014/11/tnc285-1.html)|End / Rear / Idle|先頭、後尾、消灯。側面窓と乗務員扉を修正|[正面](face-after.png)|
|[2・6](https://railfile.jp/west/car/2014/11/tn285-1.html)|Mid|シングルとシングルツイン。2・6号車の端部の違いは未再現|[側面A](Mid-left.png)・[B](Mid-right.png)・[断面](Mid-cut.png)|
|[3](https://railfile.jp/west/car/2014/11/mn285-1.html)|Pan|ソロ20室とラウンジ。屋根のパンタグラフ2基と抵抗器|[側面A](Pan-left.png)・[B](Pan-right.png)・[断面](Pan-cut.png)|
|[4](https://railfile.jp/west/car/2014/11/tns285-1.html)|Deluxe|上階6室と机、下階ツイン4室|[側面A](Deluxe-left.png)・[B](Deluxe-right.png)・[断面](Deluxe-cut.png)|
|[5](https://railfile.jp/west/car/2014/11/mn285-201.html)|Nobi|ノビノビ座席を上下各14区画、車端にシングル2室。床・寝具は仮表現|[側面A](Nobi-left.png)・[B](Nobi-right.png)・[断面](Nobi-cut.png)|

7両の下りは3・4・5号車の順。東京方面の対向は5・4・3号車の順。岡山は出雲7号車と瀬戸8号車を向かい合わせる。別の14両対向描画は両方向とも中央の2両を消灯。従来コンテンツの診断モードでは新部品を要求しない。岡山の連結後の本線運転やサンライズ全区間の実装を示すものではない。

## 再検査

リポジトリ直下で実行。FBXの検査はBlender 4.5系のこのプロジェクトの出力に限定する。

```sh
node Tools/RailArt/PhotoFleet/check_rc4.cjs
node Tests/Routes/check_branch_models.cjs W285
python3 -B Tests/Packaging/check_rc5.py --source-only
node Tests/Packaging/check_sunrise_fbx.cjs
```

- [Blender出力](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53128618628)の外部SHA-256、格納コミットと内部283ファイルのハッシュを照合。共有索引は981件から983件。従来の285系以外のメッシュとパレットは不変。変更9部品の27ファイルを採用し、運転台本体3ファイルは従来のまま。
- [10部品・3 LOD](geometry.csv)の三角形・インデックス・有限座標・単位法線・パレットUVを確認。先頭車の三角形は75,814 / 31,712 / 10,544。全30ファイルは13,192,800バイトから19,404,792バイト。配布容量は未計測。
- 通常の目線、岡山の目線、机の遮蔽を各LODで5方向ずつ検査。45件通過。運転台の動的部品とガラス越しの実映像は未検証。
- 次の実機検査は[RC5手順](../../../docs/RC5.md)を参照。94部品のUE再取込後、運転・対向・連結の3枠ごとに昼夜雨、近遠、動的計器、扉と編成順を記録する。
