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
