# JR特急・近郊・寝台・貨物の写真照合

RC3の先頭車正面の縮小レンダリングと以下の写真を目視比較した。撮影条件・時期・車番は一致しない。画像は参照のみ。寸法は既存形状を基準にした推定で、実測の合否や100点評価には使わない。緑色の窓はプレビューが透過シェーダー用の頂点値を表示する場合があるため、実車の塗色差から除いた。

表の増分は quality_express.js 単独の先頭車 End、LOD0 の三角形数。変更13件はLOD0〜2で有限の頂点値と登録済みマテリアル名を確認し、LOD1・2の三角形数は不変。215系はLOD1のワイパー位置にも変更あり。ダッシュはこのファイルでの変更なし。

|形式|写真|照合・変更・残課題|増分|
|---|---|---|---:|
|183系 L183|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/7/7f/JR_East_183-1000_Minakami.jpg/330px-JR_East_183-1000_Minakami.jpg)|国鉄色の細帯は灯具の位置で一枚の赤い面に合流。赤い面と下部灯の暗い外周を追加。|944|
|189系 L189|[実車](https://www.uraken.net/rail/alltrain/ltdec/189asama.jpg)|あさま色は緑の下が灰色。183系の赤い面は適用せず、下部灯の外周だけ追加。|320|
|185系 E185|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/7/7a/Series185-C6_Shonan-Liner.jpg/330px-Series185-C6_Shonan-Liner.jpg)|C6の尾灯下に短い斜線。タイフォン両側に濃色の折り返しを追加。編成と表示は照合保留。|12|
|215系 E215|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/6/60/Series215-NL1.jpg/330px-Series215-NL1.jpg)|NL1の中央貫通扉を挟むワイパーの傾きとステップ下の影を修正。|632|
|251系 V251|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/b/b1/Series251.jpg/330px-Series251.jpg)|上下のガラスと中央の3灯を確認。灯具の仕切りを立体化。展望席は未照合。|40|
|E257系 C257|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/8/89/JR_East_E257_Limited_Express_Azusa.jpg/330px-JR_East_E257_Limited_Express_Azusa.jpg)|旧あずさ色の白い角と黒い前面、三角形の灯具を確認。反射の明るさは撮影条件に左右される。500・2000・2500番台への転用は保留。|—|
|E259系 P259|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/f/f3/Series-E259_NE018.jpg/330px-Series-E259_NE018.jpg)|NE018の黒い旧前面とゲームの更新後の銀色は時期が異なる。更新後資料が必要。|—|
|285系 W285|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/0/02/Series285-0_I2.jpg/330px-Series285-0_I2.jpg)|I2の左右各2灯の周囲と下の細い暗部を追加し、ワイパーを立体化。寝台室と14両併結の検証は別途必要。|1452|
|E353系 C353|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/9/96/SeriesE353-S108.jpg/330px-SeriesE353-S108.jpg)|S108の縦長の灯具と濃色面を確認。発光状態と車長の差を要検証。|—|
|373系 C373|[実車](https://train.mi-ktt.ne.jp/wp-content/themes/simple/train/central/373f.jpg)|F10の黒い幌と扉の境に合わせ、ゴムの縦縁を追加。表示内容は別列車。|400|
|383系 C383|[実車](https://www.uraken.net/rail/alltrain/ltdec/383.jpg)|ワイパーの関節を立体化。貫通形の反対端は別途照合する。|200|
|383系 客室|[実車](https://www.uraken.net/rail/alltrain/ltdec/syanai/383.jpg)|青みを抑えた濃色の座席と幅広い白系の枕カバー。既存の布地を維持し、頂点色とカバー形状を調整。|上記に含む|
|HC85系 C85|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/a/ae/JR_C_HC85_D3_Nagoya_20220703.jpg/330px-JR_C_HC85_D3_Nagoya_20220703.jpg)|D3の二重の橙帯を確認。側面へ回り込む曲線は斜め画像で再確認する。|—|
|681系 J681|[実車](https://www.uraken.net/rail/alltrain/ltdec/681.jpg)|流線形側の連結器カバーの継ぎ目を追加。帯と編成の一致は保留。|320|
|683系 J683|[実車](https://www.rail-travel.net/wp-content/uploads/2021/01/DSC0000tt-672x372.jpg)|貫通側の連結状態。幌と機器を側面から再検証する。|—|
|683系4000番台|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/0/00/JRW_Series683-4000R.jpg/330px-JRW_Series683-4000R.jpg)|681系と異なる前面。流線形先頭とこの貫通形側の寸法は個別照合が必要。|—|
|EF210 F210|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/f/f4/JRF_EF210-117.jpg/330px-JRF_EF210-117.jpg)|117号機の窓下の横棒に車体への取付部を追加。|80|
|EF510 F510|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/7/7a/JRE_EF510-501_and_JRF_EF510-1_in_Omiya_20100522.jpg/330px-JRE_EF510-501_and_JRF_EF510-1_in_Omiya_20100522.jpg)|赤い1号機を参照。既存の横棒の取付部を車体長に合わせて追加。12号機との相違は保留。|80|
|EF63 F63|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/0/07/JRE-EF6316-JRW-EC489-Hakusan.jpg/330px-JRE-EF6316-JRW-EC489-Hakusan.jpg)|前面両端の縦手すりに上下の取付部を追加。18・19号機の実測値は未確認。|160|
|EF64 F64|[実車](https://upload.wikimedia.org/wikipedia/commons/thumb/0/0e/EF64-1049.jpg/120px-EF64-1049.jpg)|縦手すりの取付部を長い車体の既存座標に合わせ追加。遠景の1049号機から1024号機の形状は確定できない。|160|

## 残る検証

UE4.27.2で視界・灯具・発光・LOD切替、Intel Mac MetalとWindowsで負荷を確認する。反対端、運転台、客室、屋根、床下は個別の根拠と同条件画像が必要。EH200、コキ、タキ、旧出力の対向用FBXも別途照合する。

## 第3回の追補

上表の三角形増分は第2回時点の記録。以下は追加で目視確認した写真・図面と、第3回での変更。写真・図面のデータは取り込んでいない。塗色・形状の推定を含む。

|対象|実車画像|変更と限界|
|---|---|---|
|E257系0番台|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/e/ed/JREaste-SeriesE257-0NormalSeat.JPG/330px-JREaste-SeriesE257-0NormalSeat.JPG)|普通席の暗いベースと淡色の枕カバー。多色模様は保留。|
|E257系500番台|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/2/25/Series-E257-500-NB18.jpg/330px-Series-E257-500-NB18.jpg)・[2](https://upload.wikimedia.org/wikipedia/commons/thumb/5/5d/E257-500_interior_Katsuura_20110827.JPG/330px-E257-500_interior_Katsuura_20110827.JPG)|NB18の貫通扉下部に合わせて表示器の金属縁・敷居を追加。普通席は青系、枕カバーを拡大。NB10の標記は維持。|
|E257系2000番台|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/6/69/Series-E257-2000_NA05_Odoriko-EXP.jpg/330px-Series-E257-2000_NA05_Odoriko-EXP.jpg)・[2](https://upload.wikimedia.org/wikipedia/commons/thumb/c/cc/Series-E257-2000_inside.jpg/330px-Series-E257-2000_inside.jpg)|NA05の青い側帯を確認。普通席を青緑、枕カバーを深めに変更。グリーン車は未分離。|
|E257系2500番台|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/8/80/Series_E257-2500_NC-34_Shonan.jpg/330px-Series_E257-2500_NC-34_Shonan.jpg)|NC34の黒い貫通部に合わせた扉周辺と敷居。NC31の標記は維持。2000番台の普通席は適用していない。|
|E259系|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/6/68/JR_E259_%E6%88%90%E7%94%B0%E3%82%A8%E3%82%AF%E3%82%B9%E3%83%97%E3%83%AC%E3%82%B9_Narita_Express_%E6%9C%AC%E5%85%AB%E5%B9%A1%E9%A7%85_%2820240524%29_-_cropped.jpg/250px-JR_E259_%E6%88%90%E7%94%B0%E3%82%A8%E3%82%AF%E3%82%B9%E3%83%97%E3%83%AC%E3%82%B9_Narita_Express_%E6%9C%AC%E5%85%AB%E5%B9%A1%E9%A7%85_%2820240524%29_-_cropped.jpg)・[2](https://upload.wikimedia.org/wikipedia/commons/thumb/7/7f/E259_standard_seating_20110211.jpg/330px-E259_standard_seating_20110211.jpg)|2024年の更新塗装の銀色パネル下部に継ぎ目を追加。座席は暗色、枕カバーは赤。座席写真は更新前で、更新後の同一性は未確認。|
|E353系|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/9/96/E353_series_economy_car_interior.jpg/330px-E353_series_economy_car_interior.jpg)・[2](https://upload.wikimedia.org/wikipedia/commons/thumb/9/97/E353_series_economy_car_outlet.jpg/330px-E353_series_economy_car_outlet.jpg)|普通席の青と薄青、枕カバー幅を調整。座席コンセントと背面網は未着手。|
|HC85系|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/a/a6/JR_C_HC85_moha84-103_inside_20220703.jpg/330px-JR_C_HC85_moha84-103_inside_20220703.jpg)|普通席の赤から橙への明度・色差と縦に長い枕カバー。織り柄、正確な彩度は未確認。|
|373系|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/3/39/JRC-Kuha372-11.jpg/330px-JRC-Kuha372-11.jpg)・[2](https://upload.wikimedia.org/wikipedia/commons/thumb/8/8e/Series373_Inside.jpg/330px-Series373_Inside.jpg)|普通席は紫系と白の幅広い枕カバー。車端のセミコンパートメントは未分離。|
|EH200形|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/9/96/EH200-10-Shinonoi-Line.jpg/330px-EH200-10-Shinonoi-Line.jpg)・[2](https://upload.wikimedia.org/wikipedia/commons/thumb/5/51/EH200-8_Takasaki_20100509.jpg/500px-EH200-8_Takasaki_20100509.jpg)|10号機・8号機に見られる黄色の乗務員扉。14号機モデルの両車体で手すりの浮いた端を車体につなぎ、取手を追加。取手形状と位置は推定。|
|285系先頭車|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/a/ac/Jr285_single.jpg/330px-Jr285_single.jpg)・[2](https://upload.wikimedia.org/wikipedia/commons/thumb/5/58/JRW_series285_Single_Twin.JPG/330px-JRW_series285_Single_Twin.JPG)|シングルの仕切り、寝具、窓台、照明、シングルツインの上段を試作。前面貫通部の継ぎ目も修正。|
|285系中間車|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/f/ff/JRW_series285_%27Nobinobi_Seat%27_%28Upper_section%29.JPG/330px-JRW_series285_%27Nobinobi_Seat%27_%28Upper_section%29.JPG)・[2](https://upload.wikimedia.org/wikipedia/commons/thumb/c/c9/JRW_series285_%27Nobinobi_Seat%27_%28Lower_berth%29.JPG/330px-JRW_series285_%27Nobinobi_Seat%27_%28Lower_berth%29.JPG)・[3](https://upload.wikimedia.org/wikipedia/commons/thumb/a/a3/JRW_series285_Lounge.JPG/330px-JRW_series285_Lounge.JPG)|ノビノビ座席上下段とラウンジを確認。中間車を一律にシングルに変えず、役割の細分化を待つ。|
|185系|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/c/cd/Seat_of_JR_185_Original.jpg/330px-Seat_of_JR_185_Original.jpg)・[2](https://upload.wikimedia.org/wikipedia/commons/thumb/c/ce/Seat_of_JR_185-200.JPG/330px-Seat_of_JR_185-200.JPG)|原型と200番台で背もたれ・肘掛けが異なる。対象編成と更新時期の特定が必要。|
|215系|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/9/91/215_series_Green_Car_seat_20060618.jpg/330px-215_series_Green_Car_seat_20060618.jpg)・[2](https://upload.wikimedia.org/wikipedia/commons/thumb/a/ab/Seat_of_JR_215.JPG/330px-Seat_of_JR_215.JPG)|普通席の固定ボックスとグリーン席の違いを確認。号車別の割り当て未対応。|
|251系|[1](https://upload.wikimedia.org/wikipedia/commons/thumb/0/04/JREast251-Kuro250.JPG/330px-JREast251-Kuro250.JPG)|クロ250の側面に二層窓と機器開口を確認。左右別の測定が必要。|

### 寝台の配置と検証範囲

[JR西日本の編成案内](https://www.jr-odekake.net/railroad/train/sunriseseto_izumo/)と[1号車の座席表](https://www.jr-odekake.net/railroad/train/sunriseseto_izumo/img/seat_no1.jpg)で、上階のシングル9室と下階のシングル10室・シングルツイン1室を確認。W285の先頭車は、従来の左右各4窓×上下2階に片側4窓を追加。両側の窓と寝台を対応させた。室数とバンクの左右差が根拠で、山側・海側の向き、窓と部屋の一対一対応、短縮した車体内の寸法は仮定。個室扉、階段、上下階の通路、寝具の布質、号車別の機器は未完。

運転台では共通設計の参照先から両数まで継承する不具合を修正。編成表示は各モデルの規定両数を使う。同じ車両モデルで運用中に編成を変更した際の追従は未実装。モニター枠に上下の奥行きを追加した。実車の画面を転写したものではなく、計器の数・位置・可動指針の実車照合は持ち越し。

Nodeで87個の Desk と39個の車体をLOD0〜2の計378件生成し、頂点の有限値とマテリアルの登録を確認。W285の End / Rear / Idle では各LODで下階4＋7、上階4＋5の窓を確認。第3回のW285 Endは65,557 / 23,931 / 6,239三角形。LOD0・1で寝台の存在も検査した。固定カメラの簡易CPU描画で、W285の室内断面、E257系2000番台の運転台、HC85系の座席、E257系2500番台の貫通部、EH200形乗務員扉の前後比較を目視。断面では車殻を非表示にした。UE4での照明・可視性、実測性能、全車両の写真一致は未検証。


## RC5　285系

[285系の先頭車と号車別の寝台](../Reports/RegionalExpansion/Sunrise285/README.md)に出典、形状と暫定箇所を追記した。丸形計器と左右の操作器、台車の長さ補正とヨーダンパ、個室の洗面台とノビノビ座席の床を更新。車端部、床下、室内仕上げと運転台の実機確認は残る。
