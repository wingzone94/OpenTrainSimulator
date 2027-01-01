# RC5 品川駅の並行線・ホーム離隔検査

## 対象と実行

[駅別台帳](TRACK_STATIONS.csv)で並行線の描画位置を確認待ちとしていた横須賀線「shinagawa」の15列車を対象にした。番号は1～7、9～15、62。うち13～15は下り。ゲームとセーブには変更を加えていない。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target test_shinagawa --parallel 2
ctest --test-dir build -C Release -R '^RC5_Shinagawa$' -V --output-on-failure
```

[独立試験](../../Tests/Routes/test_shinagawa.cpp)は列車番号、列車ID、上下、地理基準点、基準点での9本の軸位置、並行線の最大横移動、直線部材と線形の差、最小軸間、最小ホーム端離隔をタブ区切りで標準出力に記録する。単位はm。CTestの合否だけでは各値が残らないので詳細ログを保存する。

## 検査の根拠

- [CMakeの抽出処理](../../Tests/Routes/shinagawa_geometry.cmake)が[BuildLandscape.inl](../../Source/OTGame/Private/Drive/BuildLandscape.inl)から本線、並行線の生成条件、並行線の呼び出し、通常ホームの4区間をビルド先へ取り出す。区間境界を一意に特定できない場合は生成を止める。[BuildShinagawa.inl](../../Source/OTGame/Private/Drive/BuildShinagawa.inl)はそのまま展開する。
- 各列車を `RunSession` で開き、[Alignment.h](../../Source/OTGame/Private/Drive/Alignment.h) の `geography` で描画方向を揃える。下りの停車位置は地理基準から245 mずれるため、駅の所有セルを車両停止地点から決めない。品川の地理基準点は通常38,310 m、逗子発は26,310 m。駅全長が1セルに収まることを確認する。
- 本線2本と並行2本はゲームの `Tracks` を実行する。 `Surface.track`、`Gates.widening`、`Locals.shift` と曲率判定、6.25 m／25 m分割を含む。品川追加5本とホームも同じく描画指示を記録し、両端の線形から平面上の直線部材を復元。駅基準点の300 m手前から20 m先まで、0.25 m刻みの各断面で9本の軸と4面のホームが存在するか調べる。1列車1,281断面、計19,215断面。
- ホーム端は[通常生成のコンクリート縁石](../../Tools/RailArt/scenery.py)から中心距離3.033 m、幅0.253 mを採用し、外端まで3.1595 mとした。縮小ホームは描画時の横倍率0.497を反映する。直線・標準位置の場合、自線から通常ホーム端まで1.6765 m、対向線と並行線の間の縮小ホーム端まで約1.6797 m。この2値は寸法計算例で、描画の測定結果ではない。
- 回帰条件は軸間3.49 m以上、軸からホーム端まで1.60 m以上、並行線の理論位置と部材の投影位置との差0.10 m未満。既存の[配線検査](../../Tests/Routes/test_regional_inventory.cpp)と上記の生成寸法を基にしたゲーム内の変更検知用。車体との隙間や実鉄道の安全基準を判定しない。

## 検証の範囲

MacのUEビルド中に軽量なPythonで抽出4区間の一意性、品川15枠の番号一致、各320 mの対象区間が同一駅セルに収まること、ホーム端寸法を確認した。追加C++試験の結果は統合側のクラウドログで確認する。台帳の基準軸を実描画値として転記していない。

UE上のメッシュ原点、部材の継ぎ代、実アセットのCook結果、車体限界、屋根・架線柱・他階の線路、視点・カリング・隣接タイルの切替を含む映像は未検査。CPU上で合格しても実機での車窓・配線合格には含めない。

## 2027年1月1日 C++ 再検査

[Actions 53108611919](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53108611919) の 1d8a62d で Ubuntu と Windows Server 2022 の各36件が成功した。詳細出力から[15列車の測定表](SHINAGAWA_TRACKS.csv)を保存し、負のゼロと軸リスト末尾の空白を正規化して両OSの全欄一致を確認した。19,215断面の最小軸間は4.0000 m、ホーム端までの最小距離は1.6765 m。この範囲は回帰条件を満たす。初回は試験側でFVectorが未定義だったため、ホームの横倍率を取り込める型を追加して再実行した。実機映像の確認は引き続き必要。
