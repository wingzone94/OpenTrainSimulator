# RC4 広域車両・対向列車の実装検査

2027-01-01 JST、feature/rc4-four-lines。対象は京葉、武蔵野、関西、旧北陸、ほくほく、大糸の6系統。高山本線の試走4経路は今回の対向追加対象外。

## 車両

RegionalBody.h、RegionalWest.inl は車体断面、窓開口、ドア、灯具、連結器、台車、床下、屋根、座席等をメートル単位で構成し、RegionalRuntime.inl 経由でゲーム内に展開する。車両データの扉中心・幅・台車中心間距離を共用。塗装は自作した概算色で写真、ロゴ、ゲーム素材の取り込みなし。運転台の計器類は既存7種を流用。各形式とも実車寸法への適合とUE画面の合格判定は保留する。

|キー|表示内容と形状の参考資料|未確認事項・近似|
|---|---|---|
|HK100|[北越急行 HK100形](https://www.hokuhoku.co.jp/hk100.html) を参考に両運転台、片側2扉、青帯、屋根集電装置|一般車2両の両運転台。車体20 m、連結面間20.5 m。101・102は対象外|
|HK681・HK683|[北越急行 はくたか](https://www.hokuhoku.co.jp/hakutaka.html) を参考に非貫通流線先頭、前灯・前面幅・帯色の差、6＋3両の連結面に暗い運転台|全車20m。北陸の架空運用も同じ赤帯。グリーン車固有内装は未分離|
|OT120|[大糸線への導入](https://railf.jp/news/2010/03/14/024800.html) と [亀山車の塗色](https://ameblo.jp/m5500sr/entry-12777624966.html) を分離。大糸は橙・赤帯、関西は紫の前面・肩・裾。折戸、両運転台|車号ごとの幕・更新時期。紫色差分は初回CPU検査後に追加|
|OT52|[旧大糸線のキハ52](https://flower.yodoyabashift.com/kiha52_4.html) 国鉄色、窓桟、換気装置、床下2機関|塗色別・車号別の作り分け|
|OT127|[E127系100番台](https://news.mynavi.jp/article/trainphoto-212/) 片側3扉、青系の帯とパンタグラフ付きの端車|編成別屋根上配置|
|KB75|[キハ75形](https://www.yamatyuu.net/other/train/cjrc_kiha75/index.html) ステンレス・橙、3扉、黒い前面窓縁と角形灯ケース|急行かすが運行時の細部|
|HR413・HR415・HR475|[413系](https://www.localline.jpn.com/h6feetpart2/kanazawa/413/413-1.html) 青帯両開き2扉、[415系800番台](https://news.mynavi.jp/article/trainphoto-298/) 茜色3扉、[475系](https://blog.railroad-traveler.info/entry/2018/05/17/195500) 急行色片開き2扉|扉の位置・幅、更新工事時期、前照灯の個体差|
|HR485・HR489|[485系貫通型](https://www.tomytec.co.jp/tomix/report/ho/481-200/481-200_2.html) と [489系](https://jrrollingstock.travel.coocan.jp/intercity/489~jp.html) の高運転台、貫通扉、菱形パンタ、ジャンパ線の差|先頭もゲーム上20m。愛称幕、編成内車種の再現は部分的|
|HR81|[EF81](https://www.hitachihyoron.com/jp/pdf/1969/08/1969_08_06.pdf#page=2) 18.6m、3台車、客扉ゼロ。[24系](https://www.kanorail.com/PC/24kei.htm) 21.3m×9両、折戸・寝台・後端尾灯。日本海とトワイライトで塗色を切替|食堂・電源・個室・展望車を独立再現していない。物理上は平均21.03m|
|HR521|既存 R521_M/T/Door、JR521_Band/Leaf、HF_Head/Tail、Cab521 を共用。別路線の行先表示を抑制|生成13形式の計測外。各アセットはファイルの実体のみ確認|

FleetView.cpp は自車と車両プレビュー、BranchTraffic.inl は対向の表示を担当する。行先は一部に英字表示を用いる。各車固有の計器盤、すべての愛称幕、AO、3段階のLODは未完了。手続き生成は現状1段階。画像や動画による再現度評価、Metal／Windows・フレーム時間・GPUメモリ・実際の描画回数・Cook容量はこの検査で測っていない。

## 対向列車

RegionalMeets.inl の駅名対から当該経路上の実際の駅順・距離を使い、方向ごとに位置を求める。時刻は自車の予定時刻に合わせるゲーム用の設定。現実の列車番号・行き違い時刻の再現ではない。遅延で複線の対象駅間を外れる場合は列車を表示しない。単線は駅構内に全車が収まる交換だけを対象とした。旧型・復刻と現行の組み合わせは分けているが、架空ダイヤの歴史的厳密性は未検証。

- 京葉・武蔵野では京葉本線と武蔵野本線の複線区間を使用。快速ドリームの205系とE231系直通を分けた。[武蔵野線205系の運用歴](https://ksweb.org/article/2020/e002255.php)。成東側・勝浦側の単線区間、むさしの号の貨物支線には対向を置いていない。
- 関西では長島〜桑名と富田浜〜四日市、大和路の複線に設定。亀山〜加茂は加太、伊賀上野、笠置の駅構内を使用。[関西本線の線路形態資料](https://t-take.com/jrw/20260314/NARA_B_2026-10-3.pdf#page=12)。かすが運行時に315系は出さない。
- 旧北陸は架空直通の設定。現行寄りの運行は521系を中心とし、復刻・旧型には413・475・485系を割り当てた。泊以東に521系の対向は設定しない。
- ほくほくは十日町、[まつだい](https://takasakiline.ifdef.jp/matsudai.html)、虫川大杉でHK100を待機させる。上越線・旧北陸の複線部にも対象の直通列車向けの対向を設定。
- 大糸の電化部は[豊科](https://sta.nuttari.net/jre/oito/toyoshina)、信濃松川、白馬でE127を使用。[配線資料](https://www.haisenryakuzu.net/documents/jr/east/oito/?layout=desktop)。非電化部は[根知](https://sta.nuttari.net/jrw/oito/nechi)のみに絞り、キハ52とキハ120を時代で切り替える。

## CPU検査と再開

- test_regional_mesh は13形式62部品。初回、HR485のステップが車体中心から1.531mで検査上限に抵触し、取付け位置を修正。EF81の手すりも内側に移動。再検査で頂点、面向き、法線、車体・扉寸法、開口、編成長、パンタグラフ、種別ごとの運転席通常・ズーム計26本の中央視線について通過。62部品の一時データ合計は11,567,256バイト。ディスク配布量やGPU使用量とは異なる。統合候補 ca84ef6 で亀山色の帯の色差と窓の形状一致を追加検査し通過。
- test_regional_meets は最初に判定関数の定数式化漏れ、次に生成済みの四日市〜南四日市が単線であることを検出。富田浜〜四日市へ移動後、44経路・92列車・170候補・延べ298対向（駅交換64件）を通過。時刻前後90秒の配置、再評価の一致、車体全長を約2m以内の間隔で標本検査。遅延を含めた実走、自動運転での到達、セーブからの復元、目視確認は未実施。
- 統合候補で両CPU試験を再実行した。次はUEで各時代の列車選択、先頭と車内からの視界、開扉、対向の表示、夜間の窓、後部標識、転線部の車体挙動を確認する。

```sh
drive=Source/OTGame/Private/Drive
core=Saved/Round3-20261231-224122/core
for name in regional_mesh regional_meets
do
    nice -n 18 /usr/bin/c++ -std=c++17 -ISource/OTCore/Public -I"$drive" "Tests/Routes/test_$name.cpp" "$core/libOTCore.a" -o "$core/check_$name" && nice -n 18 "$core/check_$name" || exit 1
done
```
