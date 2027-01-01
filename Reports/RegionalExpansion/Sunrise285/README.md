# RC5　285系の形状と号車別の照合

2027年1月1日。候補は審査中。ここに掲載した画像は生成した形状の静止画。UEの画面や実車写真は含まない。A〜Gは旧版の履歴を維持し、RC5の新しい点数は付けていない。

## 編成の向きと岡山の連結　9b40131・8790cab・9ed356b

[西行き3号車](consist/drive_0-side.png) ／ [東京方面3号車](consist/branch_1-side.png) ／ [56両の配置表](consist/formations.csv)

[7・8号車の修正前](consist/before.png) ／ [幌の途中形状](consist/meet_0-join-half.png) ／ [接続後](consist/meet_0-join.png) ／ [斜めから](consist/meet_0-detail.png)

静止画は出力済みFBXとC++の配置を検査用に投影した。幌の材質は仮表示。途中形状は対向14両の車間に進捗50%の部品を置いた比較用で、岡山の実画面ではない。

- [モハネ285](https://railfile.jp/west/car/2014/11/mn285-1.html)のラウンジ、[モハネ285-200](https://railfile.jp/west/car/2014/11/mn285-201.html)の平屋個室を上り方に統一。運転7両は乗降位置と可動扉を同じ軸に置く。東京方面の対向7両は既存の向きが正しい。逆方向はテスト用で運用増設なし。対向14両では中間車10両を対象とし、7・8号車の向きと消灯用メッシュを維持した。
- [I1＋I3の編成資料](https://railfile.jp/west/formation/2020/06/285_i1_i3a.html)と[模型の前面貫通扉](https://www.tomytec.co.jp/tomix/report/ho/285/285_06.html)を参考にした。対向14両の幌は2両の取付位置を結ぶ。岡山では成立後に幌と渡り板を動かす。展開時間、折り数、幅は演出用の仮値。外扉の開閉・室内からの通り抜けは未実装。[試作の隙間](consist/rim-first.png)から前面の文字が見えたため、取付枠を追加し同じ角度で再検査した。実機での遮蔽は未検証。2・6号車の車端差や機器メーカーの差も未解決。
- Intel MacでCMakeのSunriseFormationとUnoCouplingAndWheelを実行。7両149.84 m、14両299.68 m。両方向で各車の扉中心と号車・連結面を検査。岡山の成功・再試行・強衝突を3通りの時間刻みで検査。実際のフレームレートは未測定。
- 再検査は cmake --build build --target test_sunrise_formation test_uno_coupling の後、ctest --test-dir build -R '^(SunriseFormation|UnoCouplingAndWheel)$' --output-on-failure。CSVは test_sunrise_formation の標準出力。unit_carは各7両内、centre_mとdoor_mは先頭の連結面から後方への距離。axisは車体ローカルXの向きで進行方向が正。
- 9b40131の[クラウド試験](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53152504716)でLinuxとWindows各40件、全走を含む5件、mac-update通過。幌追加後の最終結果は別実行で判定する。静止画の作成時点でCPU速度制限の低下が続き、更新後のUEは未起動。Editorを更新後、9部品の再取込、Shipping、実車資料との同条件比較、昼・夜・雨の映像と性能を3枠ごとに確認する。

## RC5 車体再調整　b4cdd1e

[直前のRC5と同じ画角で比較](index.html)　[斜め前](post/End-angle-0.png)　[後尾](post/Rear-angle-0.png)　[併結部の先頭車](post/Idle-angle-0.png)

比較ページはローカルで開く。ガラス反射と照明は検査用。可動扉を閉位置に置き、運転台と編成の他車は省略。

[2025年8月掲載の停車時の写真](https://www.tetsudo.com/event/54926/picture/51368/)でライト外周と側面への絞り、[2026年5月掲載の走行時の写真](https://railf.jp/news/2026/05/04/040000.html)でガラス下のワイパー台、分割スカートの裾、屋根に沿う上段窓を目視比較した。車番と撮影条件の一致は未確認。写真やマークの画像データは取り込んでいない。

- 貫通扉の両脇をライトの上で絞り、左右の灯具に黒い縁と反射板を追加した。連結器側の取付金具、スカートの反りと点検蓋を修正した。ブラケットの実寸と併結時の干渉は未検証。
- 先頭車とMid・Deluxeの上段窓を高さ3.681 mまで伸ばした。窓・見込み・ゴム枠は同じ断面に沿わせ、Pan・Nobiの窓は別設定を維持。窓上端や床下パネルの位置は写真に基づく仮寸法。2号車と6号車の車端差は残る。
- 試作で屋根の端を継ぎ目に押し付けた際、先頭車の各LODに極小面が2枚生じた。接合部で奥行きを連続的に変え、ガラスと前面外板を回帰検査の対象にした。
- [最初の生成](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53147016281)後、スカートの背面が側面から見えていた。3c7c949を使うと検査が失敗することを確認。片側の幅を1.165 mから1.070 mに狭め、各LODで背面が外板の内側にあることを検査した。
- [再生成](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53147903587)でBlender 4.5.3の通常工程を使用。アーカイブと内部283件のSHA-256を確認。先頭車の出力は 80,174 / 33,446 / 11,082 三角形。285系FBX合計 21,042,760 バイト。Cook後容量は未計測。
- 285系のFBX 30点で極小面0枚、運転視線60条件通過。初回UE取込時と比較して9部品の再取込が必要。[初回との比較表](recheck.csv)で再取込対象はDeluxe・End・Idle・Leaf・LeafEnd・Mid・Nobi・Pan・Rear。履歴にある3部品だけの手順では不足する。新たなUE起動やアプリの入替はしていない。

## 前回のMac取り込みとガラス下端の再検査

[131bbbbの試験](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53135573489)に続いてIntel MacのUE 4.27.2 Editorをビルドした。OTGameモジュールのSHA-256は `b50cc83442a341965f5bcf6da18ae21fe5185642430ebf1d41a457e24841110d`。公開版のアプリは使用していない。全94部品の一括再取込は実行時間の上限を見込んで中断し、B127の4部品を退避して元に戻した。285系だけを通常のOTGenerateAssetsで生成した。

1. 10部品30 LODの初回取込はエラー0件、警告23件。11 LODの合計26頂点で接線基底が不正だった。既存の修復処理後は全件0。初回の警告にはMLSDK未検出も含む。
2. End、Idle、Rearの各LOD0と2で出力より各2枚少なかった。ガラス開口の下辺と曲面の分割位置がほぼ一致し、切り抜きで小さな三角形が残った。UEのFBX読込時と同じセンチメートル単精度で外積の長さの二乗が1e-8未満になる12枚と一致した。
3. [d959f86の再生成](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53139796156)で開口とワイパーは固定し、ガラス外周の下辺だけを1 mm下げた。新しい9 FBXで再測定し、30ファイル全体で極小面は0枚。FBX合計20,402,120バイト。先頭車12視点の画素差集計は修正前後で同一。Linux、Windows Server 2022で各39試験と追加1試験、別の全走を含む5試験が通った。実機の描画や性能は対象外。

d959f86当時は30 LODで極小面0枚、再取込待ち3部品だった。

[初回UE取込の検査表](ue-131bbbb.csv)は131bbbb専用。UEファイル10点は合計28,576,132バイト。エディタ上の素材で、配布容量の実測には使わない。[FBX統合版92a259aの試験](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53142182267)もLinux・Windows Serverで各39件と追加1件が合格。22時13分、前面ガラスを更新した3部品の再取込はCPU速度上限97％で起動中に保護停止。保存0件。初回10件のSHA-256に変化なし。Desk、Deluxe、Leaf、LeafEnd、Mid、Nobi、PanはFBXが一致。End、Idle、Rearは未反映。UEを連続起動しない。この履歴は今回の車体を検証した記録には使わない。

## 今回の再開手順

再開時はMacの安全状態と作業先を再確認し、新しい出力先へ再取込した後で検査する。下記の最初の引数は同じ作業ツリーの初回10件の記録。別環境では10件すべてを再生成し、成功した1件の取込記録を指定する。

```sh
python3 Tools/RailArt/pipeline_mac.py import "$OUT/reimport" --mesh-only --utility --filter RSO_B3W285_Deluxe,RSO_B3W285_End,RSO_B3W285_Idle,RSO_B3W285_Leaf,RSO_B3W285_LeafEnd,RSO_B3W285_Mid,RSO_B3W285_Nobi,RSO_B3W285_Pan,RSO_B3W285_Rear
python3 -B Tests/Packaging/check_sunrise_import.py "$IMPORT_285" "$OUT/reimport" --csv "$OUT/285.csv"
```

この検査は285系のエディタ用メッシュに限定。全94部品の審査、実機走行、昼夜雨の映像、権利審査、配布容量の確認は含まない。運転7両・対向7両・対向14両は未認定。

## 先頭車

|変更前|変更後|
|---|---|
|![旧斜め前](angle-before.png)|![新斜め前](angle-after.png)|
|![旧正面](face-before.png)|![新正面](face-after.png)|

同じ画角と照明の簡易CPU描画。旧FBXは5882b42、新FBXの生成元はb4cdd1e。UVに対応する色と頂点色を使用。ガラスは視認用の仮色で、ヘッドライトの発光、夜間の照り返しや雨天の光沢は再現していない。別に[先頭車単体の12方向](cab-12.jpg)でfb3091cとb4cdd1eを比較した。可動扉と運転台は別部品のためこの図には出ない。車内、運転台、走行中の対向を含む品質基準の12視点は未完。

[鉄道コムの正面写真](https://www.tetsudo.com/event/54926/picture/51368/)と[鉄道ファンの走行写真](https://railf.jp/news/2024/05/07/083100.html)を参考に、前面の傾斜、窓柱、ワイパー、貫通扉、左右2灯と横長の尾灯、スカートを修正。[主要諸元](https://iamreck.g2.xrea.com/ec285/shogen.html)の屋根高さ4.09 m、幅2.935 m、先頭車21.67 mと中間車21.30 mを使用。20 m基準のFBXはゲーム側で長さを補正する。機器を含む外接寸法と車体基準は別。運転席・計器の高さを83 cm、中央方向に22 cm補正。窓と目線の相対位置はモデルで合わせた値。台車中心間隔の実寸、ガラスと貫通路の実機照合は残る。

## 運転台と台車の再比較

[実車の運転台・客室](https://www.shikoku.org.uk/JR/CAR/EC285CABIN.htm)、[W-DT58とW-TR242の写真](https://www.shikoku.org.uk/JR/CAR/EC285TYPE.htm)、[DT58の諸元](https://www.jumper-coupler.com/bogie/DT58.html)を照合。写真は素材に使用していない。運転台は1999年4月27日撮影の資料を参考にした。現在の編成ごとの改修差は未確認。

|変更前|変更後|
|---|---|
|![旧運転台](desk-before.png)|![左右独立の操作器と160 km/h計](desk-after.png)|
|![旧台車](truck-before.png)|![電動台車の側面](truck-after.png)|

285系専用の木目調操作卓、丸形計器と右モニター、独立した力行・ブレーキハンドル、160 km/h目盛に更新。[初案](desk-first.png)は共通ハンドルが計器に重なった。修正後の画像は共通部品を0.66倍にした姿勢。これは操作時の視認性を優先した仮寸法。前後比較は全体を見るため後方から撮影している。[通常運転の目線からの見え方](desk-eye.png)も別に確認。通常・岡山の2視点から3つの丸形計器に対し、力行0〜35度と制動0〜45度を各1度刻みで検査。CabMainの三角形を計器面に投影し、計492条件で重なりなし。カメラの揺れや前後移動は対象外。

比較画像は速度80 km/h、力行0、ブレーキ指令40%相当。CabMainとCabNeedleを計算上の位置に合成した静止画。運転台の全体が見えるよう座席を省いた。実際の操作応答は未検証。補助計器と右モニターの動作は未実装。P/Bは制動・力行指令で空気圧を示さない。速度目盛の変更は走行上限に影響しない。

台車の長手方向の伸びを補正し、低いヨーダンパと支持金具を造形。シングルデラックスに洗面鉢を追加し、ノビノビ座席をカーペット床に変更。車輪径860 mm、軸距2,100 mm。台車中心間13.8 mはシミュレーションの値で、実車寸法の確定は保留。運転・7両対向・14両対向の各描画で車体だけが先頭車21.67 m、中間車21.30 mに伸びるよう台車寸法を逆補正した。窓から見える寝具、洗面台と配管は概形。

[04e2db5の生成・検査](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53134397443)。Blender 4.5.3の出力と索引を含む283ファイルのハッシュを照合。同一の扉2部品を保持し、8部品24ファイルを更新。全30ファイルは19,404,792バイトから20,401,400バイト。当時の先頭車は77,606 / 32,368 / 10,544三角形。通常と岡山の目線から車体・机の視線60本を確認。14両対向の扉は共通テーブルが片側12.5 mm外に出ていたため、車体半幅を1.4675 mにそろえた。車輪の半径、上下各14区画、33目盛も検査。[FBX検査表](geometry.csv)と外観画像は今回の候補に更新。運転台・台車の比較は04e2db5時点のもの。

## 7両編成の構成

[JR西日本の編成・座席表](https://www.jr-odekake.net/railroad/train/sunriseseto_izumo/)とRailFileのI1編成各車を参照。2編成目は各番号に7を加える。窓の間隔、特に通路側や車端の開口、扉とラウンジの位置は推定。室内図は近側の外板と屋根を省いた断面。号車ごとの区画数の確認に使い、実際に客室から見える範囲の判定には使わない。

|号車と資料|部品|今回の表現|車体と室内|
|---|---|---|---|
|[1](https://railfile.jp/west/car/2014/11/tnc285-2.html)・[7](https://railfile.jp/west/car/2014/11/tnc285-1.html)|End / Rear / Idle|先頭、後尾、消灯。側面窓と乗務員扉を修正|[正面](face-after.png)|
|[2・6](https://railfile.jp/west/car/2014/11/tn285-1.html)|Mid|シングルとシングルツイン。2・6号車の端部の違いは未再現|[側面A](Mid-left.png)・[B](Mid-right.png)・[断面](Mid-cut.png)|
|[3](https://railfile.jp/west/car/2014/11/mn285-1.html)|Pan|ソロ20室とラウンジ。屋根のパンタグラフ2基と抵抗器|[側面A](Pan-left.png)・[B](Pan-right.png)・[断面](Pan-cut.png)|
|[4](https://railfile.jp/west/car/2014/11/tns285-1.html)|Deluxe|上階6室と机・洗面鉢、下階ツイン4室|[側面A](Deluxe-left.png)・[B](Deluxe-right.png)・[断面](Deluxe-cut.png)|
|[5](https://railfile.jp/west/car/2014/11/mn285-201.html)|Nobi|ノビノビ座席を上下各14区画、車端にシングル2室。カーペットと畳んだ寝具|[側面A](Nobi-left.png)・[B](Nobi-right.png)・[断面](Nobi-cut.png)|

7両の下りは3・4・5号車の順。東京方面の対向は5・4・3号車の順。岡山は出雲7号車と瀬戸8号車を向かい合わせる。別の14両対向描画は両方向とも中央の2両を消灯。従来コンテンツの診断モードでは新部品を要求しない。岡山の連結後の本線運転やサンライズ全区間の実装を示すものではない。

## 再検査

リポジトリ直下で実行。FBXの検査はBlender 4.5系のこのプロジェクトの出力に限定する。

```sh
node Tools/RailArt/PhotoFleet/check_rc4.cjs
node Tests/Routes/check_branch_models.cjs W285
python3 -B Tests/Packaging/check_rc5.py --source-only
node Tests/Packaging/check_sunrise_fbx.cjs
```

### 前回の記録（2388549）

- [Blender出力](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53128618628)の外部SHA-256、格納コミットと内部283ファイルのハッシュを照合。共有索引は981件から983件。従来の285系以外のメッシュとパレットは不変。変更9部品の27ファイルを採用し、運転台本体3ファイルは従来のまま。
- 10部品・3 LODの三角形・インデックス・有限座標・単位法線・パレットUVを確認。先頭車の三角形は75,814 / 31,712 / 10,544。全30ファイルは13,192,800バイトから19,404,792バイト。配布容量は未計測。
- 通常の目線、岡山の目線、机の遮蔽を各LODで5方向ずつ検査。45件通過。運転台の動的部品とガラス越しの実映像は未検証。
- 次の実機検査は[RC5手順](../../../docs/RC5.md)を参照。94部品のUE再取込後、運転・対向・連結の3枠ごとに昼夜雨、近遠、動的計器、扉と編成順を記録する。
