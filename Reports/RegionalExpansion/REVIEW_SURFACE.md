# RC4 久里浜・千葉間の地上ホーム

## 対象と判定

修正前の `cloud-tamachi/track.tsv` で `geometry=surface` の11経路15列車を抽出した。26駅ID、延べ173地点枠（停車142、通過31）のうち、進行方向によってホームが1面から2面に変わっていたのは次の9駅114枠（停車93、通過21）。旧描画は片側の床を描いた後、久里浜方面を運転する場合だけ別の床を足していた。向きに関係なく同じ地理座標へ固定した。新川崎は1面、千葉は5面となる。駅ごとに車両中心からホーム中心への向きと開扉の一致も検査する。

表の線数はゲーム内の駅基準断面で縦方向に描画する軌道の数。側線、並走線、旅客用ホームのない線路も含む。面数は床の独立した列数。開扉はゲームで設定した代表番線の進行方向基準で、通過中は開けない。現地測量値でもUE実機の観察値でもない。

| 駅と照合資料 | 枠 | 描画する面・線 | 千葉方面／久里浜方面 | 実装した範囲 |
|---|---:|---|---|---|
| [戸塚](https://wadattsu261.com/content/totsuka-yokosuka-shonanshinjuku-tokaidohome-info/) | 15 | 2面6線 | 右／右 | [1・4番の外側に横須賀線、2・3番に東海道線](https://nacl-hokuriku.com/rosen/tokaidohonsen/017totsuka.htm)。[1番側の貨物複線と東戸塚方の立体交差](https://ameblo.jp/s-limited-express/entry-12818239833.html)を追加。 |
| [横浜](https://wadattsu261.com/content/yokohama-yokosuka-shonanshinjukuline-info/) | 15 | 4面10線 | 右／右 | [JR4面8線](https://www.ekimeguri.com/lines/jr-e/yokosuka/13.html)と京急の並走2線。横須賀線は10・9番。京急の旅客ホームはこの4面に含めない。 |
| [新川崎](https://www.ekimeguri.com/lines/jr-e/yokosuka/14.html) | 15 | 1面8線 | 右／右 | 旅客1面2線に既存の並走2線と側線4線を併記。新鶴見の留置線総数は未照合。 |
| [錦糸町](https://wadattsu261.com/content/kinshicho-soburapid-sobuslowhome-info/) | 14 | 2面4線 | 右／右 | 快速3・4番と緩行1・2番を分離。 |
| [市川](https://stationjr.nengu.jp/JR_higashinihon/st0071.html) | 7 | 2面6線 | 右／右 | 快速・緩行とも島式。快速ホーム外側の通過線2本を追加。 |
| [船橋](https://stationjr.nengu.jp/JR_higashinihon/st0033.html) | 14 | 2面4線 | 右／右 | 快速・緩行を別々の島とした。 |
| [津田沼](https://wadattsu261.com/content/tsudanuma-soburapid-sobuslowhome-info/) | 14 | 3面6線 | 右／左 | [快速・緩行それぞれの中線と3・4番共用ホーム](https://www.ekimeguri.com/lines/jr-e/sobu/33.html)。千葉行は1番、東京行は3番を使用。 |
| [稲毛](https://wadattsu261.com/content/inage-soburapid-sobuslowhome-info/) | 7 | 2面4線 | 右／右 | 3・4番を快速、1・2番を緩行の島とした。 |
| [千葉](https://stationjr.nengu.jp/JR_higashinihon/st0001.html) | 13 | 5面10線 | 右／右 | [3・4番の降車側](https://wadattsu261.com/content/chiba-soburapidhome-no3-4-info/)から東京発は4番、東京行は3番を代表に設定。実際は列車・番線によって異なる。 |

## 描画と経路

- [SurfaceStations.h](../../Source/OTGame/Private/Drive/SurfaceStations.h) と [BuildSurfaceStation.inl](../../Source/OTGame/Private/Drive/BuildSurfaceStation.inl) が共通の軸と床を定義する。久里浜方面は運転台停止点を駅基準から245 m戻す。快速用の床は320 m、緩行専用は220 m。横浜・千葉の追加線は24 mずつ異なる位置で分け、同じ区間の軌道と架線の重ね描きを抑えた。旧直通経路で停車点自体を持たない市川・稲毛も `SobuRapid` の位置に描く。この通過景観は台帳の駅IDを増やさない。
- [Alignment.h](../../Source/OTGame/Private/Drive/Alignment.h) と [TrafficPose.h](../../Source/OTGame/Private/Drive/TrafficPose.h) でプレイヤー・対向列車・並走列車の位置を線路に合わせた。戸塚では東海道2線と横須賀線の高さを分け、[BuildLandscape.inl](../../Source/OTGame/Private/Drive/BuildLandscape.inl) の軌道、架線、桁と揃えた。圧縮区間内での補間で最高8.8 m。大船側では既存の大船構内の軸順に合わせて久里浜方面の線路が上を渡る近似を採用。実物の大船側で東京方面が上を渡る構造との差が残る。
- 江戸川の旧トラスと市川のホーム進入部が干渉するため、ゲームの短縮区間 `e_12` でトラス中心を錦糸町起点3,400 mから3,000 mへ移した。下りでも地理座標の二重反転を避け、荒川・中川・江戸川の順序を共通化した。実際の橋長・縦断勾配を再現した値ではない。
- [配線検査](../../Tests/Routes/test_regional_inventory.cpp) では[並走区分](../../Source/OTGame/Private/Drive/TrafficPlan.h)、[並走列車](../../Source/OTGame/Private/Drive/KanagawaTraffic.h)、トンネル、武蔵小杉の合流、[横浜周辺](../../Source/OTGame/Private/Drive/BuildTokyo.inl)、[品川](../../Source/OTGame/Private/Drive/BuildShinagawa.inl)、[西側貨物線](../../Source/OTGame/Private/Drive/BuildTotsuka.inl)、[総武緩行線](../../Source/OTGame/Private/Drive/BuildSobuLocal.inl)を判定する。駅の地理基準点で `TC_Track` と `TC_WayTrack` を数え、高架メッシュ内蔵線や交差線は除外。9駅では各床の両側に軸が存在し、ホーム中心と軸の距離が4.84 mであること、軸間隔が3.49 m以上であることを確認する検査を追加した。未算出の間隔は `-1` のまま。
- [上下運転検査](../../Tests/Routes/test_down.cpp) に11両それぞれの車体中心・開扉側と戸塚立体交差の車輪高さ・架線離隔、[千葉方面検査](../../Tests/Routes/test_chiba.cpp) に江戸川トラスの離隔を追加した。

## 検証記録

修正前の延べ741線260面に対し、9駅の設定を旧台帳に当てた算術上の予測は延べ979線415面。再ビルド後の照合は統合試験結果を参照。戸塚の地理座標を1 m刻みで式から独立計算したところ、線路中心の水平距離が3.6 m未満の範囲で上下のレール面高低差は最小8.35 m以上。これは桁や架線の実形状を読み取った実測ではない。

未検証は実機の前面・左右の展望、ドアの実描画、桁と架線の建築限界、分岐器の細部、駅舎・高架・周辺建物と資料写真の一致。代表番線以外の進路、千葉での方面別の扇形分岐、新鶴見全体、横浜の他社線全ホーム、戸塚の大船側の実際の交差順は残件。駅名ごとの同数化だけで実景一致を認定しない。

```sh
awk -F '\t' '$10=="surface" {n++; a+=$11; b+=$12; if($11<0 || $12<0 || $14!=1) bad++; seen[$5,$12]=1}
 END {print "対象",n,"線",a,"面",b,"未集計または開扉不整合",bad+0; for(k in seen) {split(k,t,SUBSEP); if(++seenStation[t[1]]>1) print "面数差",t[1]}}' "$TRACK_TSV"
```
