# RC4 地上区間の配線集計

[台帳](TRACK_STATIONS.csv) の `geometry=surface` は横須賀・総武快速線とその直通系統の11経路15列車。26駅ID、延べ173地点枠（停車142、通過31）を対象とした。ここで数えるのはゲームの描画コードが配置する線路とホーム。UEを起動して実測した本数でも、現地調査による実在の番線数でもない。

## 集計基準

[検査コード](../../Tests/Routes/test_regional_inventory.cpp) は走行経路から [Alignment.h](../../Source/OTGame/Private/Drive/Alignment.h) の `geography` を参照し、ホーム生成に使う駅の基準点で集計する。下りは運転台の停車位置より245 m先の地理座標に戻す。CSVの `ref_m` は引き続き運転台位置を表す。並走線は駅構内でも増減するため、同じ断面で両方向を比較する。

- [BuildLandscape.inl](../../Source/OTGame/Private/Drive/BuildLandscape.inl) の本線2本を起点に、並走2本の生成条件を確認。地理座標の500 mタイルごとに [交通区分](../../Source/OTGame/Private/Drive/TrafficPlan.h)、[並走列車の対象区間](../../Source/OTGame/Private/Drive/KanagawaTraffic.h)、総武緩行線、武蔵小杉からの合流条件、[トンネル判定](../../Source/OTGame/Private/Drive/OTWorld.cpp)を適用する。
- [BuildTokyo.inl](../../Source/OTGame/Private/Drive/BuildTokyo.inl) の横浜から0～2,350 mの2線と3,000～4,400 mの4線は、基準点を含む25 m区間の始点で判定。[BuildShinagawa.inl](../../Source/OTGame/Private/Drive/BuildShinagawa.inl) は追加5線。[BuildTotsuka.inl](../../Source/OTGame/Private/Drive/BuildTotsuka.inl) の西側貨物線と [BuildSobuLocal.inl](../../Source/OTGame/Private/Drive/BuildSobuLocal.inl) の折返し線も条件に含めた。
- 面数はホーム床の列数。片側の通常ホーム、下り用の追加ホーム、西大井の対向ホーム、品川の追加ホーム、並走する緩行線のホームを生成条件で数える。通常駅では下り運転時だけ追加されるホームがあり、上下の面数差は描画条件そのものに残る。
- `TC_Track` と `TC_WayTrack` の縦方向の軌道を対象にした。別の橋梁・高架メッシュに内蔵されたレール、交差線、別断面の留置線は集計外。軸間隔は集計しておらず `min_axis_gap=-1` のまま。ホーム幅、建築限界、分岐器の接続、実際の停車位置、逆方向との見え方は実機の同一カメラ条件で確認する。

## 検証の状態

修正前の台帳では173地点枠すべてで `roads=-1`。上記の判定を検査側に追加した。ゲーム本体の描画処理に変更はない。5835d56のクラウド再ビルド後、173地点枠で延べ741線・260面。未集計0枠。上下の形状差については、下りの追加ホームがどの場面で必要か実機で比較する。

```sh
awk -F '\t' '$10=="surface" {n++; if ($11<0 || $12<0) unknown++; count[$11"線 "$12"面"]++}
    END {print "対象",n,"線数または面数不明",unknown+0; for(k in count) print k,count[k]}' "$out/cloud-axes/track.tsv"
```
