# RC4 再点検とMuse分担の統合

公開版 a46071e と再点検ブランチ feature/rc4-four-lines を区別する。掲載した運転試験は固定時間刻みのC++コアで行う。Macのプレイ観察と合算しない。

## 運転画面

- タイトルへ移る際に、完走した列車を再開候補から外した。途中駅を選ぶと選択駅からの残り駅数と時間を表示し、従来の全区間距離は隠す。
- 補正を含む走行で採点を行わない理由を修正した。選択肢のある運転整理中に早送りを解除。東西線の直通と京葉線東京〜蘇我の列車で踏切事故の抽選を車両点検に振り替えた。全線の踏切位置との自動照合は今後の課題。
- 初回タイトルの停止・ちらつき・表示崩れは未解決。ゲームスレッドのフレーム間隔を画面ごとに区切って記録する。Metalによる画面提示と区別する。

## 車両

[HK100形](https://www.hokuhoku.co.jp/hk100.html)を普通と復刻超快速、[681系と683系](https://www.hokuhoku.co.jp/hakutaka.html)を復刻はくたかに割り当てた。大糸線は南小谷を境に普通の電車と気動車を分けた。旧北陸本線は架空運用で、285系の全線直通は交直流化した架空設定。実車の電源適合を確認した扱いにしない。

Museの車体修正は 725e112 で統合。HK100の窓割り、灯具、抵抗器と排雪器、681と683の側窓・屋根・連結器・灯具の差、台車・パンタグラフ、キハ120の前灯を変更。寸法や機器の位置には推定を含む。形状検査で13形式62部品を確認。共用運転台、塗色、AO、段階LOD、停車位置での扉、画面上のテキスト重なり、UE実機での12視点の同条件比較は未検証。追加したOTD3は車体と扉40点、行先表示32点、計23,221,512バイト。アプリの展開容量は未計測。

### HK100形の再修正 1830c1b

初案の前面全体の紺色、中央貫通扉、客室窓の中央縦桟、乗降口とパンタグラフの位置が一般車と異なっていた。[北越急行の写真](https://www.hokuhoku.co.jp/hk100.html)、[一般車の寸法図](https://www.hokuhoku.co.jp/img/hk100/zu1-dai.gif)、[諸元](https://www.hokuhoku.co.jp/img/hk100/zu2-dai.gif)、[六日町のHK100-6](https://mlkipper5.blog.fc2.com/blog-entry-2164.html)で再点検。最後の資料は2024年7月26日掲載で、撮影日は未確定。図・写真をモデルに取り込んでいない。

- 白地と青帯2本、屋根際の赤線、青い貫通扉の下部の赤、中央上の前灯、左右の角形尾灯を専用形状に変更。客室は幅1,080 mmの固定窓8枚、間の柱410 mmで構成。乗務員扉を分離。
- 車体長と連結面間距離を分けた。車体20 m、幅2.8 m、屋根高さ約3.62 m、車両ピッチ20.5 m、一般車36.5 t。幅1 mの客用扉の中心は車体中心から±7.405 m。台車中心間13.8 m、軸距2.1 m、車輪直径860 mm。集電装置を台車中心付近に移動。
- [12視点の数値](REGIONAL_VIEWS.csv)のHK100だけは0939b89と1830c1bの閉扉比較。4個の扉を加えた三角形数は9,124から10,124。別形式の21モデルは0ae1a08とca84ef6の車体単体。簡易画像は両面の重複による斑点を抑えるため表面だけを描画。側面の色や反射、窓の透過、上部表示器、可動扉、雪かき器や連結器の細部は実機未確認。運転台の専用化、101・102号車、ロゴ・車番、実車との全面一致は未達。

## 配線と駅の距離

[国土数値情報・鉄道データ令和7年度版](https://nlftp.mlit.go.jp/ksj/gml/datalist/KsjTmplt-N02-2025.html)を加工。取得ZIPのSHA-256は aaf76af133b2e771e538fabc4646d2e443dc1d5a67b221382a28d744e706cc9f。修正前に同じ標高データで再生成し、13ファイルと駅間表が一致した。

Museが担当した京葉線・武蔵野線11組22列車では、上下の同名駅の位置の和と全長との差が延べ82件、うち京葉線内55件あった。方向ごとに25 m格子へ丸めたことが原因。先に生成した方向を基準に、逆向きだけ全長から引いて位置を決める方式を採用した。Codex側で同一形状を逆走する全24経路組に適用。片方向197地点を25 m補正し、駅ID・駅順・停車扱い・経路全長と誉田駅の位置は不変。勝浦発東京行きの生成時分は1秒短縮。異なる系統間での駅位置や実在の上下別ホームのずれ、実地との照合は別に残る。

修正区間の旧入力記録が異なる線形や編成に適用されないよう識別値を更新した。旧版のセーブ・リプレイを開けない場合がある。旧版とセーブを引き続き保管する。

## 再試験

```sh
cmake -S . -B build-rc4 -DCMAKE_BUILD_TYPE=Release
cmake --build build-rc4 --target test_regional_mesh test_regional_meets test_frame_intervals test_disruption test_keiyo_musashino test_kansai_operations test_hokuriku_coast test_hokuhoku_oito test_regional_inventory --parallel 1
python3 Tests/Routes/test_chainage.py
python3 Tests/Routes/check_coastal.py
mkdir -p build-rc4/audit
build-rc4/test_regional_inventory trials > build-rc4/audit/new.tsv
build-rc4/test_regional_inventory layout > build-rc4/audit/track.tsv
python3 Tests/Routes/check_keiyo_calls.py --strict --run build-rc4/audit
build-rc4/test_regional_inventory drive
```

## 12視点の再生成

空の作業先と、比較する各コミットの読み取り専用ソースを使う。Python環境はNumPy・Pillowを用意する。以下はLinux用。対象の先頭車はEnd、集電装置付き中間車はPan、集電装置付き先頭車はEndPan、客車はMidという名前で出力する。HK100の個別比較例を示す。

```sh
set -eu
work=$(mktemp -d)
mkdir "$work/before" "$work/after"
for pair in before=0939b89 after=1830c1b
do
  dir="$work/${pair%=*}"
  git archive "${pair#*=}" Source/OTGame/Private/Drive Source/OTCore/Public | tar -xf - -C "$dir"
  c++ -std=c++17 -I"$dir/Source/OTCore/Public" -I"$dir/Source/OTGame/Private/Drive" Tools/RailArt/regional_views.cpp -o "$dir/stream"
  "$dir/stream" "$dir" HK100
done
c++ -std=c++17 -O2 -shared -fPIC Tools/RailArt/audit_raster.cpp -o "$work/draw.so"
OPENBLAS_NUM_THREADS=1 python3 Tools/RailArt/cloud_views.py "$work/pairs" "$work/draw.so" 0 1 --regional "$work/before" "$work/after" 0939b89 HK100-v2
```

全13形式を生成するときはstream末尾のHK100を外す。ダッシュボードの出力先に regional ディレクトリを作り、画像とREGIONAL_VIEWS.csvの版を揃えてから Tools/Routes/Regional/dashboard.py に出力先を渡す。JPEG圧縮前に全12方向の画素差を測定する。
