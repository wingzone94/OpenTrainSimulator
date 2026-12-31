# JR通勤・近郊と地域車両の前面照合

RC3 の RSO_B3 先頭車の正面レンダーと、日本語版Wikipediaの形式別ギャラリーから選んだ Wikimedia Commons の実車写真を目視比較した。原写真のデータは収録しない。各リンクは閲覧した縮小画像。車体の向き・撮影時期・改修状態・編成番号は不一致の場合がある。

[quality_east.js](../Tools/RailArt/PhotoFleet/quality_east.js) は車体の台帳値を保ったまま、前面や側面のガラスの見え方を形式別に調整。色は反射や日照を含む写真からの仮説で、透過率の実測値ではない。濃い緑の目立つ215系、SR1、227系は既存の近景ガラス処理も使用。E231系各車の連結器下の横材と斜めの切り欠き、321系の灰色の下部、211系の左右に分かれた板などは写真に沿って調整した。後述の形状値は外形に対する比率からの推定で、図面による寸法確定は保留。

[キハ11](../Tools/RailArt/PhotoFleet/kiha11.js) は別生成。中央扉と左右でガラスの色調を分けた。元の緑色は検証用レンダーがシェーダーの入力をそのまま表示した可能性がある。UE4上での視界、日除け、反射の検証が必要。運転台の G313 参照も独立した宿題。

各変更候補56キーで Node の buildMesh による先頭車の L0・L1・L2 生成と全頂点の有限値を確認。ゲーム実装時の差分、材質、実車の寸法一致、照明別の視認性、編成の全号車は未検証。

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
|W113|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/5/59/JRW_series113_Kosei.jpg/330px-JRW_series113_Kosei.jpg)|資料の塗色が異なる。更新色の同一編成を再調査|
|P2092|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/2/2b/Series209-2100_C424.jpg/250px-Series209-2100_C424.jpg)|2100番台のため2000番台の前面変更は保留|
|H233|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/4/43/JRE_Series-E233-T4.jpg/330px-JRE_Series-E233-T4.jpg)|0番台の参考のみ。房総色の確認を保留|
|S235|[写真](https://thumb.wikimedia.org/wikipedia/commons/thumb/7/7a/Series-E235-0_9.jpg/330px-Series-E235-0_9.jpg)|山手線の資料のみ。黄色の塗装根拠を別途確認|
