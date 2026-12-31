# 私鉄・直通先の写真比較と形状修正

[PhotoFleet の個別設定](../Tools/RailArt/PhotoFleet/quality_private.js) の対象は下表の26キー。旧台帳と PhotoFleet の資料から画像を探し、RailFile の同系列・同番台の編成写真を補った。実車写真と変更前の正面一覧・側面レンダーを目視した。空調カバーの外形、窓の縦桟、側面表示器などを各写真で読み取り、既存の客扉間隔を目安にローカル座標へ合わせた。実寸や機器品番は未確定。撮影された側面から分からない屋根上の左右位置、反対側と逆側先頭の差は推定を含む。写真の転載や画像の投影は行っていない。

|キー|目視した写真|比較結果・残課題|
|---|---|---|
|T3000R|[1](https://railfile.jp/photo/formation/tokyu/sv_tq_3112f_8526z.jpg)|3112更新後。中央ケースより前方に並ぶ2本を設定。灯具は別のBlender試作で検討。|
|T3000|[1](https://railfile.jp/photo/formation/tokyu/sv_tq_3102f_3937z.jpg)|従来色3102のカバー長と前方の突起2本。3112従来色での再確認が必要。|
|T3020|[1](https://train-directory.net/files/2023/08/29/5ef806d254c59a7ed533a290f652fa6ad34e2aeb_a.jpg) [2](https://railfile.jp/photo/formation/tokyu/sv_tq_3121f_4267z.jpg)|3121の側面に見える前寄りと中程の突起2本。|
|T5080|[1](https://shitetsueast.ninpou.jp/tokyu/img/tq5181F-1.JPG) [2](https://railfile.jp/photo/formation/tokyu/sv_tq_5184f_6390z.jpg)|5184の空調カバーを長くし、前寄りの突起を残す。正面資料は別編成。|
|T50504000|[1](https://train-directory.net/files/2026/06/08/f24f291b552f3212bb5346f1f91d9d5fc9f3665c_b.jpg) [2](https://railfile.jp/photo/formation/tokyu/sv_tq_4011f_3069z.jpg)|4011側を基に中央カバーを後方に移動、長さと前方突起を調整。|
|T50A|[1](https://railfile.jp/photo/formation/tokyu/sv_tq_5151f_6738z.jpg)|5151の屋根寸法を5155への候補に使用。装飾は採用せず。|
|T505|[1](https://railfile.jp/photo/formation/tokyu/sv_tq_5162f_2905z.jpg)|5162の更新前の屋根配置から推定。更新後の機器交換と塗色は未照合。|
|S8000|[1](https://railfile.jp/photo/formation/sotetsu/sv_st_8701f_5912z.jpg) [2](https://www.sotetsu.co.jp/_nuxt/series_8000_1100w.BeHSym1z.jpg)|8701の短いカバーと前側の突起。正面の別編成は外観確認のみ。|
|S9000|[1](https://railfile.jp/photo/formation/sotetsu/sv_st_9504f_2803z.jpg) [2](https://cdn.sotetsu.co.jp/assets/2/img/fan/gallery/train/series_9000_renewal@1100w.jpg)|9504側の長短2区画の屋根カバー。前後の長さと間隔を調整。|
|S10000|[1](https://railfile.jp/photo/formation/sotetsu/sv_st_10502f_2785z.jpg) [2](https://www.sotetsu.co.jp/_nuxt/series_10000_1100w.CVuXoz20.jpg)|10702の中央ケースを短縮。運転室側の突起位置を変更。|
|S11000|[1](https://railfile.jp/photo/formation/sotetsu/sv_st_11002f_3203z.jpg) [2](https://www.sotetsu.co.jp/_nuxt/series_11000_1100w.CX1Qrm4Y.jpg) [3](https://train-directory.net/files/2024/06/06/1ba52cf862be5fc130d38b3be2c46abfafbb6cbf_b.jpg)|11002の前寄り2本の突起を分離。戸間の細窓は既存のまま。|
|S12000|[1](https://railfile.jp/photo/formation/sotetsu/sv_st_12101f_3204z.jpg) [2](https://www.sotetsu.co.jp/_nuxt/series_12000_1100w.BgAhDIL3.jpg)|12101の屋根の短い突起を前後に配置。乗務員室寄りの戸間窓は実車より広いまま。|
|S20000|[1](https://railfile.jp/photo/formation/sotetsu/sv_st_20101f_5941z.jpg) [2](https://cdn.sotetsu.co.jp/assets/2/img/fan/gallery/train/series_20000@1100w.jpg)|20101の中央カバーと前方2本。20105の個体差は未確認。|
|O400|[1](https://railfile.jp/photo/formation/odakyu/sv_oe_4057f_2302z.jpg)|4057の戸間は太い柱で分かれない。単窓化、角丸と表示器幅、後ろ寄りの空調を調整。|
|C160|[1](https://railfile.jp/photo/formation/tokyometro/sv_me_16117f_4512z.jpg) [2](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/chiyoda_16000/images/index_img_01.jpg)|16117の屋上カバー外形は中央1区画。2区画の既存形状を変更し、客室窓の細い中桟と後方の表示器を再現。|
|P05|[1](https://railfile.jp/photo/formation/tokyometro/sv_me_05-143f_2791z.jpg) [2](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/tozai_05/images/index_img_01.jpg)|05-143の戸間2分割窓、後方の表示器、前側の突起。既存の6次車想定と13次車の台帳差は要解決。|
|P07|[1](https://railfile.jp/photo/formation/tokyometro/sv_me_07-106f_2794z.jpg) [2](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/tozai_07/images/index_img_01.jpg)|07-106の中央カバーと表示器位置。既存の両脇の狭い窓は維持。|
|P15|[1](https://railfile.jp/photo/formation/tokyometro/sv_me_15113f_2810z.jpg) [2](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/tozai_15000/images/index_img_01.jpg)|15113の幅広扉間の3面窓は維持し、狭い中央表示器と前側の突起を調整。|
|M100|[1](https://railfile.jp/photo/formation/tokyometro/sv_me_10105f_1397z.jpg)|10105の細い中桟を追加し、中央ケースを延長。側面表示を後方に移動。|
|M17T|[1](https://railfile.jp/photo/formation/tokyometro/sv_me_17103a_4029281z.jpg)|10両。17103の窓中央の桟、カバー、表示器を合わせる。|
|M170|[1](https://railfile.jp/photo/formation/tokyometro/sv_me_17182f_3633z.jpg)|8両。17182の窓幅と屋上突起を個別調整。中央の屈曲した突起は未再現。|
|S600|[1](https://railfile.jp/photo/formation/seibu/sv_sb_6154f_3165z.jpg)|6154の客室窓中央桟と中央表示器を再現。戸袋部分の輪郭は未再現。|
|S400|[1](https://railfile.jp/photo/formation/seibu/sv_sb_40151f_200229z.jpg)|40151の角丸の窓と中桟、前方の屋上突起。イラストは使用せず。|
|T900|[1](https://railfile.jp/photo/formation/tobu/sv_tb_9108f_2008z.jpg)|9108の戸間に太い縦柱を配置。短い中央ケースから連続する長いカバーに変更。内部機器の区分は未確認。|
|T507|[1](https://railfile.jp/photo/formation/tobu/sv_tb_51071f_1392z.jpg)|51071のカバーの長さと表示器幅を調整。戸間ごとの非対称な窓割りは未反映。|
|PKQ|[1](https://railfile.jp/photo/formation/keikyu/sv_kq_1065f_2805z.jpg)|1065先頭車の中央の空調を1基に変更。18 m実車と生成時の基準長の差が残る。|

## 別経路・未反映の対象

- 小田急3000形 [写真1](https://railfile.jp/photo/formation/odakyu/sv_oe_3265f_3501z.jpg)　3265を参考に閲覧。3268の専用OTMとは別編成。
- 小田急MSE [写真1](https://www.agui.net/oer/oer60000-17s-hadano.jpg) [写真2](https://prtimes.com/i/12974/531/resize/d12974-531-230254-0.jpg)　前面灯具と先頭側窓割り。専用生成経路。
- 小田急RSE [写真1](https://livedoor.blogimg.jp/odapedia/imgs/3/8/38246f68-s.jpg)　下部の開口と正面の傾斜。専用生成経路。
- 東京メトロ5000系 [写真1](https://www.asahi-net.or.jp/~wb4t-okzk/tozai/sharyo/5000.jpg)　丸形灯と貫通扉の比率。第59編成への適用可否は保留。

東葉高速2000系、海老名留置車、OdaOdakyu・OdaChiyoda の別描画経路はこの変更に含まない。対象キーでも側面窓と表示器の設定は共通の中間車生成に波及する。各号車の写真との比較、ドア開閉、客室側からの窓縁、屋上配管と集電装置の干渉、遠景とUE実機は再検証が必要。

## 個別設定の再検証

PhotoFleet の order.json 順にスクリプトを読み、対象26キーについて Meet・RSO・RSO_B3 のうち存在する先頭車 End を列挙した。31種類 × LOD 3段階で buildMesh を実行し、93件の三角形配列が空でなく各頂点の座標・法線・色が有限であることを確認した。

個別設定を反映した31種類のL0側面をCPUで再描画し、4057の大窓、16117の中央カバー、9108の連続した屋上機器、1065の単一カバーなどを目視で確認した。分離された客扉メッシュはこの側面検査に含まれない。9108と1065は実車写真より戸間のガラスが広く見える。今後は側面窓の寸法を実測資料で特定し、動的な扉を含む編成で比較する。ゲーム用バイナリの更新や実機の画質認定は行っていない。

## 第3回の再調整

前回の側面比較で残った東武9108、京急1065を再確認した。表の実車写真を基に、東武は左右2枚の窓を中央の金属桟で分ける形にして開口を狭めた。京急は戸間にあった2本の中桟を除き、幅2.46 mの単窓として再作図した。幅は写真からの推定。京急の車体長と連結ピッチ、乗務員室脇の細窓は追加の確認が必要。

東京メトロの公式車両紹介から次の画像を目視した。内装写真が示す製造次や改修時期とゲーム内編成の一致は確認できていない。

|形式|公式資料|今回の修正と残る差|
|---|---|---|
|05系|[客室](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/tozai_05/images/index_img_03.jpg)・[運転台](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/tozai_05/images/index_img_02.jpg)|座面と背もたれを赤紫系に変更。写真の運転台と現行の共用計器配置には差があり、ハンドルは保留。|
|07系|[客室](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/tozai_07/images/index_img_03.jpg)・[計器](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/tozai_07/images/index_img_02.jpg)|座面色を変更し、丸形計器に銀色の外周と内側の段差を追加。実車の赤みや計器数は未再現。|
|15000系|[客室](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/tozai_15000/images/index_img_03.jpg)・[車端](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/tozai_15000/images/index_img_04.jpg)・[運転台](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/tozai_15000/images/index_img_05.jpg)|戸間座席の袖仕切りを壁側へ高くなる曲面にし、丸形計器の縁を暗色の金属で造形。車端の優先席、案内画面の表示内容は未再現。|
|16000系|[客室](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/chiyoda_16000/images/index_img_04.jpg)・[運転台](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/chiyoda_16000/images/index_img_07.jpg)・[表示例](https://www.tokyometro.jp/corporate/enterprise/passenger_rail/cars/working/chiyoda_16000/images/index_img_08.jpg)|濃紺の袖仕切り上部と黄色い手すり、表示器の立体枠と間のつまみを追加した。実車の2画面に対してゲーム側の3画面を維持。最初の試作で枠が画面を横切ったため、実際のゲーム内画面の端へ移動し、再描画で解消を確認した。|

先頭・後尾・中間・集電装置付き・運転台のうち存在する29アセットを3段階で生成し、87件の三角形配列と頂点の有限性を確認。戸間窓2件、客室4件、運転台3件を同じカメラで変更前後比較した。運転台は椅子の手前を除く断面、客室は車体の片側を除く断面で確認した。袖仕切りの追加は近景の1両当たり15000系576三角形、16000系1,032三角形。追加計器枠は近景で07系・15000系各432三角形、16000系332三角形。針と可動部の干渉、扉の動作、座席からの視認性、描画負荷は実機で検証する。
