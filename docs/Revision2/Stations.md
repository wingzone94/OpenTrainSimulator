# 久里浜〜千葉の駅名標と駅ナンバリング

## 照合範囲

久里浜 JO01 から千葉 JO28 まで28駅の現行型を対象とした。駅ごとの表記と比較写真のファイル名を [駅別台帳](../../Tools/RailArt/jo_panels.csv) に記録した。2026年12月19日に [横須賀線各駅の写真](https://ekimeihyo.net/e/jre/yokosuka.php) と [総武線各駅の写真](https://ekimeihyo.net/e/jre/sobu.php) を目視した。写真は外観、駅名、分岐、記号の確認にのみ使用した。写真の画素をゲームや校正用の画像に取り込んでいない。

- [JR東日本の駅ナンバリング導入資料](https://www.jreast.co.jp/press/2016/20160402.pdf#page=4) で線区記号と数字、黒地のスリーレターコードの位置を確認。
- [導入開始時の案内](https://www.jreast.co.jp/press/2016/tokyo/20160804_t01.pdf#page=2) と [駅ナンバリング路線図](https://www.jreast.co.jp/stamp-rally/pdf/jrnumbering.pdf#page=2) も参照。沿線にない大崎 JS17 は西大井の分岐先として表示。
- 乗換案内など既存の番号画像は [原作者・版・ライセンスの記録](../StationNumbers.md) と同梱の「素材クレジット.html」を参照。画像枠上端の切り抜き範囲を拡大した。乗換路線には該当するJR駅のコードを重ね、他社線への付加を避ける。

|駅|駅番号|コード|
|---|---|---|
|大船|JO09・JS09|OFN|
|戸塚|JO10・JS10|TTK|
|横浜|JO13・JS13|YHM|
|武蔵小杉|JO15・JS15|MKG|
|品川|JO17|SGW|
|新橋|JO18|SMB|
|東京|JO19|TYO|
|川崎（並走区間）|JK16|KWS|
|大崎（西大井の分岐）|JS17|OSK|

## 版面と設置

駅名、よみ、欧文、簡体字、ハングル、特定都区市内の記号、緑の進行帯を個別に組んだ。逗子〜西大井はJO・JSを併記。久里浜の始端、逗子・大船・東京の両方向、武蔵小杉の羽沢横浜国大方面、西大井の大崎方面、千葉の東千葉方面は表示を分けた。車両の行先表示も東京・大船の番号に対応する。

1枚の4096×4096テクスチャで56面を扱う。1面は992×240で、上下8・左右16画素の端色を繰り返して縮小時の隣接文字混入を抑える。裏面で文字を反転させず、進行方向と両隣の駅を入れ替える。屋外は支柱または上屋からの吊り下げ、地下は天井の支持具で表現した。地形と沿線の既存の500 m単位の描画に合わせる。

現地の製造年代、設置高さ、駅ごとの全番線の向きと基数、専用書体、退色や光源色、全言語の文字間隔、現地での改修は未照合。標準面は駅番号が増える方向を右とし、反対面を逆順にする。同じ駅で混在する旧型や番線ごとに異なる掲示を網羅していない。近接する駅番号にも該当するコードを表示する。比較用画像の色はテクスチャ原稿の色で、ゲーム画面では光と縮小の影響を受ける。

## 生成と試験

[書体の準備](../Headboards.md) に従って FreeType 用の letters を用意する。既存の Inter Bold・SemiBold、BIZ UDGothic Bold と同じ入力処理で、[Noto Sans CJK 韓国語](https://github.com/notofonts/noto-cjk/tree/main/Sans/OTF/Korean) と [簡体字](https://github.com/notofonts/noto-cjk/tree/main/Sans/OTF/SimplifiedChinese) の Regular OTF を使う。後者2つは BIZ と同じディレクトリに置く。[SIL OFL 1.1](https://github.com/notofonts/noto-cjk/blob/main/Sans/LICENSE) の書体。生成器が各版の SHA-256 を検査する。生成用の追加フォント本体は配布物に含めない。

```sh
python3 -B Tools/RailArt/pipeline_mac.py panels Saved/MakePlates --letters "$WORK/letters" --font "$BIZ"
python3 -B Tools/RailArt/pipeline_mac.py signs Saved/MakeLabels --letters "$WORK/letters" --font "$BIZ"
python3 -B Tools/RailArt/pipeline_mac.py build Saved/MakeSupports --parts metro --filter LandStationName,LandSubStanding,LandSubBracket,LandSubCeiling
python3 -B Tests/Routes/test_platform_panels.py
python3 -B Tools/Revision2/panel_guide.py Saved/MakePlates/proof "$PROOF"
```

UE 4.27.2 の Development Editor に当該変更をビルド後、専用の取込ステップを実行し、CookとStageをやり直す。作業前の保護設定と停止条件を維持する。

```sh
python3 -B Tools/RailArt/pipeline_mac.py import Saved/ImportPlates --filter LandStationName,LandSubStanding,LandSubBracket,LandSubCeiling --boards
python3 Tools/RailArt/inventory.py
```

Tests/Routes/test_platform_panels.py は全駅の順、両面の駅名、帯と分岐、後退方向、端色、黒いコード欄の有無を画像データから検査する。Tests/Sim/test_fleet.cpp は番号の切り出し範囲、他社線への誤付与、駅の異体字を検査する。表示の判読性は実機画面で別に確認する。
