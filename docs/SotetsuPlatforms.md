# 相鉄本線のホーム配置

Beta 3。横浜〜海老名の18駅は[相模鉄道の各駅情報](https://www.sotetsu.co.jp/train/stations/)から構内図を照合した。表の距離はゲームの横浜起点。各駅名から確認に用いた原図へ移動できる。原図はゲームと配布物に収録しない。

| 駅 | 距離 | 旅客ホーム | ゲームでの高さ |
|---|---:|---|---|
| [横浜](https://cdn.sotetsu.co.jp/media/2026/train/stations/yokohama.pdf) | 0.0 km | 頭端式4面3線 | 駅舎内 |
| [平沼橋](https://cdn.sotetsu.co.jp/media/2026/train/stations/hiranumabashi.pdf) | 0.9 km | 島式1面2線 | 地上 |
| [西横浜](https://cdn.sotetsu.co.jp/media/2026/train/stations/nishiyokohama.pdf) | 1.8 km | 島式1面2線 | 地上 |
| [天王町](https://cdn.sotetsu.co.jp/media/2026/train/stations/tennocho-03.pdf) | 2.4 km | 相対式2面2線 | 高架 |
| [星川](https://cdn.sotetsu.co.jp/media/2026/train/stations/hoshikawa.pdf) | 3.3 km | 島式2面4線 | 高架 |
| [和田町](https://cdn.sotetsu.co.jp/media/2026/train/stations/wadamachi.pdf) | 4.3 km | 相対式2面2線 | 地上 |
| [上星川](https://cdn.sotetsu.co.jp/media/2026/train/stations/kamihoshikawa.pdf) | 5.0 km | 相対式2面2線 | 地上 |
| [西谷](https://cdn.sotetsu.co.jp/media/2026/train/stations/nishiya-02.pdf) | 6.9 km | 島式2面4線 | 地上 |
| [鶴ケ峰](https://cdn.sotetsu.co.jp/media/2026/train/stations/tsurugamine.pdf) | 8.5 km | 相対式2面2線 | 地上 |
| [二俣川](https://cdn.sotetsu.co.jp/media/2026/train/stations/futamatagawa.pdf) | 10.5 km | 島式2面4線 | 地上 |
| [希望ケ丘](https://cdn.sotetsu.co.jp/media/2026/train/stations/kibogaoka.pdf) | 12.2 km | 相対式2面2線 | 地上 |
| [三ツ境](https://cdn.sotetsu.co.jp/media/2026/train/stations/mitsukyo-02.pdf) | 13.6 km | 相対式2面2線 | 地上 |
| [瀬谷](https://cdn.sotetsu.co.jp/media/2026/train/stations/seya.pdf) | 15.5 km | 島式2面4線 | 地上 |
| [大和](https://cdn.sotetsu.co.jp/media/2026/train/stations/yamato/yamato.pdf) | 17.4 km | 島式1面2線 | 地下 |
| [相模大塚](https://cdn.sotetsu.co.jp/media/2026/train/stations/sagamiotsuka/sagamiotsuka.pdf) | 19.3 km | 島式1面2線 | 地上 |
| [さがみ野](https://cdn.sotetsu.co.jp/media/2026/train/stations/sagamino/sagamino.pdf) | 20.5 km | 相対式2面2線 | 地上 |
| [かしわ台](https://cdn.sotetsu.co.jp/media/2026/train/stations/kashiwadai/kashiwadai.pdf) | 21.8 km | 島式2面4線 | 地上 |
| [海老名](https://cdn.sotetsu.co.jp/media/2026/train/stations/ebina_03.pdf) | 24.6 km | 島式1面2線 | 駅舎内 |

## 走行時の扱い

- 横浜は乗車と降車でホームを分ける。天王町と星川は高架でつながり、星川は各停を外側に入れる。大和は地下。海老名では発車直後だけ小田急側の列車も描画する。
- 駅ごとに線路とホームをまとめて左右反転し、運転方向から見た開扉側と対向線の位置を求める。ドア位置は車両の乗降口と照合する。通過列車はホームドアの動作対象外。
- 両方向各17通りの列車を選べる。急行、下り通勤急行、東急車による横浜発着などを含み、現行の実運用とは異なる。信号と制限速度の地点、列車別番線の指定、駅舎と階段の寸法、側線の全数は未照合。
- 設定は `SotetsuSites.h`、配置と描画は `BuildSotetsuPlatforms.inl`、`PlatformView.cpp`、大和の地下区間は `BuildRegionalBores.inl` を参照。

## 参考資料の照合用ハッシュ

2026年12月20日に確認したPDFのSHA-256。資料が更新された場合は、再取得したファイルと駅ごとに比較する。

- 横浜 `e7ecd7dfaca30125dd7d14777e3ecfb36e956e3d97287180dec1ebab40c483f0`
- 平沼橋 `56cbad8ff3cdb564b33509dbb52a9c4834864dd68af017d79b507bb88cd843df`
- 西横浜 `87da9d0b4ffa9ec4f04ebb1e5d0a959c55677a033736ace29d93bc761e441c72`
- 天王町 `831795f9284984b45af1379ac355b253f841cabb0abc3e9cb15a6c3bb2de9713`
- 星川 `66d51e8838b771bba7314fc948c2357e47b17c1319b26cfb9cb60a19b07018fd`
- 和田町 `1f570eb175f25a56dc498f8f60ffc39e37fae8669d283430fa38cc6802de4bd5`
- 上星川 `2553d93ba6e41018cc08bbdfaa7c237466c26a7b9f0f9e283ad8bfec1b2b5fd3`
- 西谷 `7854d813c3fb7c541abaa37439183069c10df05dc4b0891d2db6d198f03235e3`
- 鶴ケ峰 `f8aee00f55c8786e3653318e301eb35741c39949e0dd08746a08606d6bb73444`
- 二俣川 `0be61c0310f21a9eef3a69ec8c18d16144e2848dd9bf26b5fce6d50c67875513`
- 希望ケ丘 `762baf01cc7236c0d66f366a94adaf16b2cb53e6385efb8268f1cddf1ef788cb`
- 三ツ境 `9c5cb40fe06f2a18099b240446003035780ba909090438494a936dd0236144e7`
- 瀬谷 `7f919b1ae6cfcf93f2b64c2a3d4937a1db1d27110528179d7f9a6cffd8fc6817`
- 大和 `890ea4172fa3bedb29014e3f9cf33fcae2fad006d855124300ccd10aaf6a03b3`
- 相模大塚 `2c2b2cd2a645aaf9ccdb110136b3781a6c1dfa669b6933d85c19823ed435210c`
- さがみ野 `81077c392a3fed2798ee8cc1688bd58138e3825770c58e31d0ef2621a844a370`
- かしわ台 `84eb62f1f0b8816d27744a3e640aea3449afd4c77a3c6ddb2229020b695074d6`
- 海老名 `0d65bd549beec021e37fd894ac5231747254eda999c853a8754a33f9d9755a69`
