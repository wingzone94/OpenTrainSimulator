# JR通勤・近郊と地域車両の前面照合

RC3 の RSO_B3 先頭車の正面レンダーと、日本語版Wikipediaの形式別ギャラリーから選んだ Wikimedia Commons の実車写真を目視比較した。原写真のデータは収録しない。各リンクは閲覧した縮小画像。車体の向き・撮影時期・改修状態・編成番号は不一致の場合がある。

[quality_east.js](../Tools/RailArt/PhotoFleet/quality_east.js) は車体の台帳値を保ったまま、前面や側面のガラスの見え方を形式別に調整。色は反射や日照を含む写真からの仮説で、透過率の実測値ではない。濃い緑の目立つ215系、SR1、227系は既存の近景ガラス処理も使用。E231系各車の連結器下の横材と斜めの切り欠き、321系の灰色の下部、211系の左右に分かれた板などは写真に沿って調整した。後述の形状値は外形に対する比率からの推定で、図面による寸法確定は保留。

[キハ11](../Tools/RailArt/PhotoFleet/kiha11.js) は別生成。中央扉と左右でガラスの色調を分けた。元の緑色は検証用レンダーがシェーダーの入力をそのまま表示した可能性がある。UE4上での視界、日除け、反射の検証が必要。運転台の G313 参照も独立した宿題。

第3回までの変更候補60キーで Node の buildMesh による先頭車の L0・L1・L2 生成と全頂点の有限値を確認。ゲーム実装時の差分、材質、実車の寸法一致、照明別の視認性、編成の全号車は未検証。

|キー|目視照合の写真|試作・保留点|
|---|---|---|
|A131|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/d/df/Series-E131-R06.jpg/330px-Series-E131-R06.jpg)|ガラス色調|
|N131|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/9/9c/JRE_Series-E131-200_N18.jpg/330px-JRE_Series-E131-200_N18.jpg)|ガラス色調|
|B131|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/3/35/JRE_Series-E131-1000_T1.jpg/330px-JRE_Series-E131-1000_T1.jpg)|ガラス色調|
|M131|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/a/ac/JRE_Series-E131-500_G10.jpg/330px-JRE_Series-E131-500_G10.jpg)|ガラス色調|
|B127|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/9/98/JRE_Series-E127-0_V1.jpg/250px-JRE_Series-E127-0_V1.jpg)|ガラス色調|
|E127|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/2/2c/ETR_E127-V7_20210619_Takada-Station.jpg/250px-ETR_E127-V7_20210619_Takada-Station.jpg)|ガラス色調|
|Y217|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/c/c3/Series-E217_Y7.jpg/330px-Series-E217_Y7.jpg)|ガラス色調|
|B101|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/2/2d/JRE-EC101-Nambu-Line.jpg/120px-JRE-EC101-Nambu-Line.jpg)|ガラス色調|
|B103|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/7/72/JNR103_Tsurumi_04p5678v.jpg/250px-JNR103_Tsurumi_04p5678v.jpg)|ガラス色調|
|T113|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/f/f6/113_series_K60_Acty_Ofuna_20030630_fixed.jpg/330px-113_series_K60_Acty_Ofuna_20030630_fixed.jpg)|ガラス色調|
|Y113|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/a/aa/113-1000_at_Sobu_Main_Line.jpg/250px-113-1000_at_Sobu_Main_Line.jpg)|ガラス色調|
|U113|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/55/JRW_Series113-2000_B09.jpg/120px-JRW_Series113-2000_B09.jpg)|ガラス色調|
|S115|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/5f/Shinetsu_115_fixed.jpg/330px-Shinetsu_115_fixed.jpg)|ガラス色調|
|N115|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/7/7d/JRE_115_N13.jpg/250px-JRE_115_N13.jpg)|ガラス色調|
|K115|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/b/b1/Shinano-Railway-115-S4.jpg/250px-Shinano-Railway-115-S4.jpg)|ガラス色調|
|U115|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/e/e5/JRW_115_series_D-01_20220102.jpg/250px-JRW_115_series_D-01_20220102.jpg)|ガラス色調|
|C201|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/2/24/JRE_201_series_Chu%C5%8D_line_rapid_2001-05-13.jpg/330px-JRE_201_series_Chu%C5%8D_line_rapid_2001-05-13.jpg)|ガラス色調|
|M205|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/e/e0/Yamanote_Line_205_series_set_3_Tabata_Station_20030202.JPG/330px-Yamanote_Line_205_series_set_3_Tabata_Station_20030202.JPG)|ガラス色調|
|Y205|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/1/16/205_H28.JPG/250px-205_H28.JPG)|ガラス色調|
|B205|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/0/0c/JRE_Series205-1100_T17.jpg/250px-JRE_Series205-1100_T17.jpg)|ガラス色調・スカート開口|
|J205|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/4/44/JRE-Series205-1000-1.jpg/250px-JRE-Series205-1000-1.jpg)|ガラス色調・スカート開口|
|T211|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/2/20/JRE_211kei_C1.JPG/330px-JRE_211kei_C1.JPG)|ガラス色調・スカート開口|
|N211|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/0/0b/Series211-1000_N324_20240311.jpg/120px-Series211-1000_N324_20240311.jpg)|ガラス色調・スカート開口|
|G211|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/3/3e/JRC_Series211-GG3.jpg/250px-JRC_Series211-GG3.jpg)|ガラス色調・スカート開口|
|S231|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/d/d8/JRE_Series-E231_B11.jpg/330px-JRE_Series-E231_B11.jpg)|ガラス色調・スカート開口|
|S2319|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/a/a7/JR_East_E231-900_Series_Mitsu_B901.jpg/250px-JR_East_E231-900_Series_Mitsu_B901.jpg)|ガラス色調|
|J231|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/c/c5/E231%E7%B3%BB0%E7%95%AA%E5%8F%B0%E3%83%9E%E3%83%88101%E7%B7%A8%E6%88%90.jpg/250px-E231%E7%B3%BB0%E7%95%AA%E5%8F%B0%E3%83%9E%E3%83%88101%E7%B7%A8%E6%88%90.jpg)|ガラス色調・スカート開口|
|M231|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/1/1c/JRE-E231-500-for-JRyamanote-line.jpg/250px-JRE-E231-500-for-JRyamanote-line.jpg)|ガラス色調・スカート開口|
|T231|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/8/8c/JRE_Series-E231-800_K5.jpg/330px-JRE_Series-E231-800_K5.jpg)|ガラス色調・スカート開口|
|K231|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/2/2d/JRE_Series-E231-1000_S-13.jpg/250px-JRE_Series-E231-1000_S-13.jpg)|ガラス色調・スカート開口|
|C233|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/4/43/JRE_Series-E233-T4.jpg/330px-JRE_Series-E233-T4.jpg)|ガラス色調|
|N233|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/9/90/Series-E233-1000_175F.jpg/330px-Series-E233-1000_175F.jpg)|ガラス色調|
|J233|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/d/d8/Series-E233-2000-14F.jpg/330px-Series-E233-2000-14F.jpg)|ガラス色調|
|K233|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/b/b8/JRE_Series-E233-3000_E-58.jpg/250px-JRE_Series-E233-3000_E-58.jpg)|ガラス色調|
|Y233|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/8/8e/Series-E233-6000-H002.jpg/330px-Series-E233-6000-H002.jpg)|ガラス色調|
|S233|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/2/23/Rinkai-line_SeriesE233-7000_101.jpg/330px-Rinkai-line_SeriesE233-7000_101.jpg)|ガラス色調|
|M235|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/7/7a/Series-E235-0_9.jpg/330px-Series-E235-0_9.jpg)|ガラス色調|
|Y235|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/5c/SeriesE235-1000-F01.jpg/120px-SeriesE235-1000-F01.jpg)|ガラス色調|
|P209|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/3/32/Keihin-tohoku_209_series.jpg/330px-Keihin-tohoku_209_series.jpg)|ガラス色調|
|P2099|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/69/209-90.jpg/330px-209-90.jpg)|ガラス色調|
|S2095|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/3/35/JREast-209-500-Mitsu511.jpg/330px-JREast-209-500-Mitsu511.jpg)|ガラス色調・スカート開口|
|K2095|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/1/1e/JRE_209-500_Ura80.jpg/250px-JRE_209-500_Ura80.jpg)|ガラス色調・スカート開口|
|E215|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/60/Series215-NL1.jpg/250px-Series215-NL1.jpg)|ガラスと連結器開口の幅・高さ|
|C311|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/a/a7/Series311-G5.jpg/330px-Series311-G5.jpg)|ガラス色調・スカート開口|
|G313|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/8/84/Series313-3000_R107.jpg/250px-Series313-3000_R107.jpg)|ガラス色調|
|C313|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/a/ad/Series313-5000_Y116.jpg/250px-Series313-5000_Y116.jpg)|ガラス色調|
|G315|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/9/9d/JRC_Series315-3000_C101.jpg/120px-JRC_Series315-3000_C101.jpg)|ガラス色調|
|W207|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/c/c5/Series-207-1000-S51_%282021-05-25%29.jpg/330px-Series-207-1000-S51_%282021-05-25%29.jpg)|ガラス色調・スカート開口|
|W221|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/c/c8/JRW_Series221_NB809.jpg/330px-JRW_Series221_NB809.jpg)|ガラス色調・スカート開口|
|W223|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/57/Series223-2000-V7.jpg/330px-Series223-2000-V7.jpg)|ガラス色調|
|U223|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/f/f2/Series223-102.jpg/330px-Series223-102.jpg)|ガラス色調|
|W225|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/58/Series225-0-I7-Rapid_%282021-09-07%29.jpg/330px-Series225-0-I7-Rapid_%282021-09-07%29.jpg)|ガラス色調・スカート開口|
|U227|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/1/1e/JRW_Series227-500_L01.jpg/330px-JRW_Series227-500_L01.jpg)|ガラス色調|
|W321|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/61/Series-321-D17_%282021-11-25%29.jpg/330px-Series-321-D17_%282021-11-25%29.jpg)|ガラス色調・スカート開口|
|KSR1|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/7/75/Series-SR1-200_S204.jpg/250px-Series-SR1-200_S204.jpg)|ガラス色調|
|D11|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/8/87/TKJ_J%C5%8Dhoku_Line_Kiha11-300.jpg/250px-TKJ_J%C5%8Dhoku_Line_Kiha11-300.jpg)|左右の風防と貫通扉の色調|
|W113|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/f/f4/113%E7%B3%BB7500%E7%95%AA%E5%8F%B0R2.jpg/120px-113%E7%B3%BB7500%E7%95%AA%E5%8F%B0R2.jpg) [写真2](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/5b/113%E7%B3%BB7500%E7%95%AA%E5%8F%B0R.jpg/120px-113%E7%B3%BB7500%E7%95%AA%E5%8F%B0R.jpg) [写真3](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/66/113R.jpg/120px-113R.jpg) [写真4](https://thumb.wikimedia.org/wikipedia/commons/thumb/b/b8/Tc111-7751.jpg/120px-Tc111-7751.jpg)|更新色の茶色い窓帯、下の青線、銀色扉。L01編成との一致は未確定|
|P2092|[写真1](https://train-directory.net/files/2021/01/27/6a864042c945f9fe74008327f1e86a17396ae2ff_b.jpg) [写真2](https://img.railfile.jp/cdn-cgi/image/width=1200,format=auto,quality=65/jpeg/car/east/sv_je_tc_209-2007a_6164z.jpg)|房総色とクハ209-2007の窓桟、窓高さ、先頭車冷房機の長さ。反対側の窓割り要確認|
|H233|[写真1](https://cdn-ak.f.st-hatena.com/images/fotolife/w/warayono/20261006/20261006194825.jpg) [写真2](https://cdn-ak.f.st-hatena.com/images/fotolife/w/warayono/20261006/20261006194849.jpg) [写真3](https://img.railfile.jp/cdn-cgi/image/width=1200,format=auto,quality=65/jpeg/car/east/sv_je_tc_e233-49a_19838z.jpg)|房総色の水色と黄色の上下関係・幅、戸袋脇の窓幅|
|S235|[写真1](https://img.railfile.jp/cdn-cgi/image/width=1200,format=auto,quality=65/jpeg/car/east/sv_je_tc_e234-31a_6210z.jpg)|B31編成の黄色い戸と戸上帯・窓幅。前面枠は扉と同じ黄色を仮置き|

## 第3回の客室照合

前回保留した末尾4件は別資料で外装を再照合した。先頭車の冷房機は側面写真に対する長さ比で推定した。色や寸法は仮値であり、写真の画角、検査時期、編成差が残る。

[localInterior.js](../Tools/RailArt/PhotoFleet/localInterior.js) の一般席を対象に、写真で確認した座面と背ずりを頂点色で分けた。E131・E233・E235の表中のロングシート区画は近景で袖仕切りを高くし、角を丸めた。優先席やモケットの織り柄、袖仕切りの番台別寸法は未検証。C311とC313はG313用の固定ボックス処理から分離した。座席の転換動作は未実装。表にない客室の色をこの回で確定していない。

|キー|車内写真|観察色・試作内容|
|---|---|---|
|B101|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/1/14/101_series_one-man_Mc101-130_interior.jpg/250px-101_series_one-man_Mc101-130_interior.jpg)|赤褐色|
|B103|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/a/a1/JNR_103_interior.jpg/120px-JNR_103_interior.jpg)|濃青|
|U115|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/0/0f/JRW_Moha114-316_Inside.jpg/250px-JRW_Moha114-316_Inside.jpg)|赤茶|
|G211|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/8/8f/211%E7%B3%BB5000%E7%95%AA%E5%8F%B0_%E8%BB%8A%E5%86%85%282023%E5%B9%B45%E6%9C%88%29.jpg/120px-211%E7%B3%BB5000%E7%95%AA%E5%8F%B0_%E8%BB%8A%E5%86%85%282023%E5%B9%B45%E6%9C%88%29.jpg)|ワイン色|
|T211|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/8/80/JR-Saha211-3061_Inside.jpg/120px-JR-Saha211-3061_Inside.jpg)|青緑|
|C201|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/2/22/Inside_of_JNR_201.jpg/250px-Inside_of_JNR_201.jpg)|淡い青緑|
|M205|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/b/ba/JRE_Moha205-26_Inside.jpg/120px-JRE_Moha205-26_Inside.jpg)|緑|
|J205|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/3/33/JRE-Series205-1000_Inside.jpg/120px-JRE-Series205-1000_Inside.jpg)|青|
|B205|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/8/8c/JRE_Kuha204-1101_Inside.jpg/120px-JRE_Kuha204-1101_Inside.jpg)|緑|
|P2092|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/b/b0/JRE_Kuha208-2008_Inside.jpg/120px-JRE_Kuha208-2008_Inside.jpg)|青、先頭車の扉間を対面配置に変更。白い背面シェル。扉間の列数は推定|
|E127|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/1/18/Series-ET127-0_Inside.jpg/120px-Series-ET127-0_Inside.jpg)|緑|
|A131|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/0/06/Series-E131-0_Inside.jpg/250px-Series-E131-0_Inside.jpg)|青と黄土|
|N131|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/59/SeriesE131-200_Inside.jpg/250px-SeriesE131-200_Inside.jpg)|紺|
|M131|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/e/ec/Series-E131-500_Inside.jpg/250px-Series-E131-500_Inside.jpg)|青|
|B131|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/2/2d/Series-E131-1000_Moha-E131-1007_Inside.jpg/250px-Series-E131-1000_Moha-E131-1007_Inside.jpg)|青と黄土|
|Y217|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/4/48/E217-inside-longseat.jpg/120px-E217-inside-longseat.jpg) [写真2](https://thumb.wikimedia.org/wikipedia/commons/thumb/4/49/Saha-E217-2_Semi-cross-seat.jpg/120px-Saha-E217-2_Semi-cross-seat.jpg)|青と濃紺|
|J231|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/4/43/Inside-JR-EastE231-Mato01.jpg/120px-Inside-JR-EastE231-Mato01.jpg)|濃青|
|M231|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/8/8a/JReast_SahaE231-4633-inside.jpg/250px-JReast_SahaE231-4633-inside.jpg)|青緑|
|K231|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/f/fa/E231-8000_inside-long.jpg/120px-E231-8000_inside-long.jpg) [写真2](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/5c/Series-E231-Takasaki-Line_Inside.jpg/120px-Series-E231-Takasaki-Line_Inside.jpg)|青|
|C233|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/4/46/Seat_of_JR_E233.jpg/120px-Seat_of_JR_E233.jpg)|茶と橙|
|N233|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/1/1f/Series-E233-1000_Inside.jpg/120px-Series-E233-1000_Inside.jpg)|青|
|Y233|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/f/f2/E233-6000_Inside.jpg/120px-E233-6000_Inside.jpg)|深緑|
|S233|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/0/09/JRE-Series-E233-7000_Inside.jpg/120px-JRE-Series-E233-7000_Inside.jpg)|暗い青緑|
|J233|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/9/9f/Kuha-E233-2018_Inside.jpg/120px-Kuha-E233-2018_Inside.jpg)|濃青|
|K233|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/f/f7/Series-E233-3000_Inside-Long.jpg/120px-Series-E233-3000_Inside-Long.jpg)|青|
|M235|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/a/ab/JRE_Kuha-E235-19_7-Long-seat.jpg/120px-JRE_Kuha-E235-19_7-Long-seat.jpg)|灰と黄緑|
|Y235|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/62/E235-1000_inside.jpg/120px-E235-1000_inside.jpg)|青|
|C311|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/4/41/Series311_Inside.jpg/120px-Series311_Inside.jpg)|灰青、転換クロス配置。枕の色は未調整|
|C313|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/5e/Saha313-5006_Inside.jpg/120px-Saha313-5006_Inside.jpg)|青、転換クロス配置|
|W221|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/6c/JRW-Series221R_Inside.jpg/120px-JRW-Series221R_Inside.jpg)|茶|
|U223|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/1/15/Series223-0_interior.JPG/120px-Series223-0_interior.JPG)|青灰|
|W223|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/9/99/JRW_series223-2000-4_inside.jpg/120px-JRW_series223-2000-4_inside.jpg)|暗緑|
|W225|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/6a/JRWSeries225-0-seat1.JPG/120px-JRWSeries225-0-seat1.JPG)|赤みのある暗褐色|
|U227|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/c/c2/JRW_Moha226-520_Inside.jpg/120px-JRW_Moha226-520_Inside.jpg)|焦茶|
|W321|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/d/d4/JR-Series321_Inside.jpg/250px-JR-Series321_Inside.jpg)|苔色|
|KSR1|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/0/05/Series-SR112-203_Inside.jpg/250px-Series-SR112-203_Inside.jpg)|黒と赤|
|W113|[写真1](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/6b/113%E7%B3%BB7700%E7%95%AA%E5%8F%B0R%E5%AE%A4%E5%86%85.jpg/120px-113%E7%B3%BB7700%E7%95%AA%E5%8F%B0R%E5%AE%A4%E5%86%85.jpg) [写真2](https://thumb.wikimedia.org/wikipedia/commons/thumb/e/ef/113-Newseat.jpg/120px-113-Newseat.jpg)|茶系二色、枕カバー|

### 客室・台車・運転台の補足写真候補

同系列や別番台を含む。番号は検索時の識別子で、車番を意味しない。

- [E217-14](https://thumb.wikimedia.org/wikipedia/commons/thumb/9/91/Series-E217_Green-car-2F.jpg/120px-Series-E217_Green-car-2F.jpg)
- [E217-15](https://thumb.wikimedia.org/wikipedia/commons/thumb/3/31/Series-E217_Green-car-1F.jpg/120px-Series-E217_Green-car-1F.jpg)
- [E231-22](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/5a/JR-East-E231-TR246T.jpg/120px-JR-East-E231-TR246T.jpg)
- [E231-23](https://thumb.wikimedia.org/wikipedia/commons/thumb/c/ce/JR-East-E231-TR255A.jpg/120px-JR-East-E231-TR255A.jpg)
- [E231-86](https://thumb.wikimedia.org/wikipedia/commons/thumb/e/ec/E231_green_car_2F.JPG/120px-E231_green_car_2F.JPG)
- [E231-87](https://thumb.wikimedia.org/wikipedia/commons/thumb/7/79/E231_green_car_1F.JPG/120px-E231_green_car_1F.JPG)
- [E231-13](https://thumb.wikimedia.org/wikipedia/commons/thumb/8/89/JR-EastE231-cab001.jpg/120px-JR-EastE231-cab001.jpg)
- [E233-23](https://thumb.wikimedia.org/wikipedia/commons/thumb/3/34/JReastE233-DT71.jpg/120px-JReastE233-DT71.jpg)
- [E233-24](https://thumb.wikimedia.org/wikipedia/commons/thumb/a/ad/JReastE233-TR255.jpg/120px-JReastE233-TR255.jpg)
- [E233-37](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/6e/JRE_Saro-E233-15_Inside_2F.jpg/250px-JRE_Saro-E233-15_Inside_2F.jpg)
- [E233-38](https://thumb.wikimedia.org/wikipedia/commons/thumb/a/aa/JRE_Saro-E232-15_Inside_1F.jpg/250px-JRE_Saro-E232-15_Inside_1F.jpg)
- [E235-8](https://thumb.wikimedia.org/wikipedia/commons/thumb/b/b9/JReast-E235-DT80.jpg/120px-JReast-E235-DT80.jpg)
- [E235-39](https://thumb.wikimedia.org/wikipedia/commons/thumb/9/97/20211024_Saro_E235-1002-GreenCar-2F_Inside.jpg/120px-20211024_Saro_E235-1002-GreenCar-2F_Inside.jpg)
- [E235-40](https://thumb.wikimedia.org/wikipedia/commons/thumb/f/fd/20211024_Saro_E235-1002-GreenCar-1F_Inside.jpg/120px-20211024_Saro_E235-1002-GreenCar-1F_Inside.jpg)
- [E235-41](https://thumb.wikimedia.org/wikipedia/commons/thumb/2/2a/20211024_Saro_E235-1002-GreenCar_Inside.jpg/120px-20211024_Saro_E235-1002-GreenCar_Inside.jpg)
- [113-40](https://thumb.wikimedia.org/wikipedia/commons/thumb/e/e9/JNR_EC113_Green_Car_seat.jpg/250px-JNR_EC113_Green_Car_seat.jpg)
- [521-6](https://thumb.wikimedia.org/wikipedia/commons/thumb/8/89/JRW_Kuha520-20_Cab.jpg/120px-JRW_Kuha520-20_Cab.jpg)
- [211-20](https://thumb.wikimedia.org/wikipedia/commons/thumb/1/10/Series211-1000_Kuha210-1009_cab.jpg/120px-Series211-1000_Kuha210-1009_cab.jpg)
- [211-25](https://thumb.wikimedia.org/wikipedia/commons/thumb/d/d6/JR%E6%9D%B1%E6%B5%B7211%E7%B3%BB%E9%81%8B%E8%BB%A2%E5%8F%B0.jpg/120px-JR%E6%9D%B1%E6%B5%B7211%E7%B3%BB%E9%81%8B%E8%BB%A2%E5%8F%B0.jpg)
- [113-77](https://thumb.wikimedia.org/wikipedia/commons/thumb/e/ef/JR%E8%A5%BF%E6%97%A5%E6%9C%AC113%E7%B3%BB5300%E7%95%AA%E5%8F%B0%E9%81%8B%E8%BB%A2%E5%8F%B0.jpg/120px-JR%E8%A5%BF%E6%97%A5%E6%9C%AC113%E7%B3%BB5300%E7%95%AA%E5%8F%B0%E9%81%8B%E8%BB%A2%E5%8F%B0.jpg)
- [205-53](https://thumb.wikimedia.org/wikipedia/commons/thumb/7/74/JRE_Kuha204-1101_Cab.jpg/250px-JRE_Kuha204-1101_Cab.jpg)
- [103-1](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/64/JNR_Tc103-235cab.jpg/250px-JNR_Tc103-235cab.jpg)
- [207-12](https://thumb.wikimedia.org/wikipedia/commons/thumb/7/75/JRWEST_207-1000_cab.jpg/120px-JRWEST_207-1000_cab.jpg)
- [E235-43](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/6c/E235%E7%B3%BB%E9%81%8B%E8%BB%A2%E5%B8%AD.jpg/120px-E235%E7%B3%BB%E9%81%8B%E8%BB%A2%E5%B8%AD.jpg)
- [E217-2](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/5d/E217%E7%B3%BB%E9%81%8B%E8%BB%A2%E5%8F%B0.jpg/120px-E217%E7%B3%BB%E9%81%8B%E8%BB%A2%E5%8F%B0.jpg)
- [E233-77](https://thumb.wikimedia.org/wikipedia/commons/thumb/6/6f/JRE_seriesE233train_type3000_cab.JPG/120px-JRE_seriesE233train_type3000_cab.JPG)
- [E131-15](https://thumb.wikimedia.org/wikipedia/commons/thumb/3/34/SeriesE131-200_Cab.jpg/120px-SeriesE131-200_Cab.jpg)
- [321-8](https://thumb.wikimedia.org/wikipedia/commons/thumb/b/bc/JR_WEST_321_cab.jpg/250px-JR_WEST_321_cab.jpg)
- [225-17](https://thumb.wikimedia.org/wikipedia/commons/thumb/3/3d/225-0_cab.jpg/120px-225-0_cab.jpg)
- [221-32](https://thumb.wikimedia.org/wikipedia/commons/thumb/d/d5/JRW_Series_221_set_A10_cockpit.jpg/120px-JRW_Series_221_set_A10_cockpit.jpg)
- [315-10](https://thumb.wikimedia.org/wikipedia/commons/thumb/0/0c/JRC_Kuha314-4_Cab.jpg/120px-JRC_Kuha314-4_Cab.jpg)
