# 全経路の線路配置監査

[経路別集計](TRACK_COVERAGE.csv)と[駅・経由点ごとの観測](TRACK_STATIONS.csv)を分けた。時刻表に出ない通過点や同じ駅の別列車も含む。各行の samples は次の点までの走査回数。終端では0。試走列車を含む。経路IDはゲーム上の単位で、方向別の重複がある。

```sh
cmake --build "$out/core" --target test_regional_inventory test_expansion --parallel 2
"$out/core/test_regional_inventory" layout > "$out/track.tsv"
python3 Tools/Routes/Regional/track_review.py "$out/track.tsv"
"$out/core/test_expansion" short > "$out/short.log"
python3 Tools/Routes/Regional/sotetsu_review.py "$out/short.log"
```

- geometry は抽出方法。branch・sotetsu・fukui は走行時の駅配線を読み、開扉側のホーム縁と番線間隔を検査。JR-gate・metro・peninsula・surface は専用描画に合わせた個別検査。ホーム枚数と本数は走行用の配線から取れる範囲。半島は停止標断面の留置線も含む。地上は専用の描画条件から集計。詳細は[半島](REVIEW_PENINSULA.md)と[地上](REVIEW_SURFACE.md)を参照。別タイルの追加景観と他社線は網羅していない。-1 は取得できない項目。opening は運転方向から見た L（左）と R（右）。通過点の値は停車を仮定した側でドア操作を意味しない。
- max_step は6.25m以下の隣接サンプル間で平面上の位置が最大何m動いたか。max_lateral_step は対向線の相対位置の変化。6.26m、1.5m、駅の線路中心間隔3.4mは調査候補を抽出するための値。分岐、カント、橋脚、トンネルの高さ、渡り線や実際の現示・対向経路の正しさをこれだけで保証できない。
- ロジック上の本数と、実際のモデルの見え方を別に点検する。特に相模線の隣の東海道線4線は独立した方向で描画。茅ケ崎で相模線の1面2線しか表に出なくても、追加分は別途実機で確認する。実車との完全一致はどの経路も未認定。

## 茅ケ崎

[JR東日本の案内](https://www.jreast.co.jp/press/2025/yokohama/20251226_y01.pdf)と[構内・分岐の写真記録](https://ameblo.jp/s-limited-express/entry-12858270779.html)を参照。橋本行き・八王子行き両方に、東海道貨物線と旅客線のホーム、架線、留置線、駅上の通路を配置。相模線の左カーブに東海道線を追従させない。配置は駅基準の近似。留置線の実際の番線・接続、東海道線側からの逆視点を継続確認する。

## 尻手〜浜川崎

[川崎市の概要](https://www.city.kawasaki.jp/kawasaki/cmsfiles/contents/0000025/25729/22-3.pdf)、[鉄道コムの貨物線解説](https://www.tetsudo.com/report/324/2.html)、現地記録の[川崎新町](https://ameblo.jp/s-limited-express/entry-12820040906.html)・[小田栄](https://ameblo.jp/s-limited-express/entry-12825048098.html)・[浜川崎](https://ameblo.jp/s-limited-express/entry-12719885259.html)を参照。位置の基礎は[鉄道データ N02](https://nlftp.mlit.go.jp/ksj/gml/datalist/KsjTmplt-N02-2025.html)。写真は組み込んでいない。

八丁畷の右側に並走線、川崎新町に2面と通過線を含む4線、小田栄に共用複線と踏切を挟むホーム、浜川崎に左へ離れる貨物線、頭端の旅客ホーム、車止め、連絡線、駅前道路、廃線跡の高架、離れた鶴見線のホームを配置。線路の合流・分離は近似。旅客列車は既存の尻手発3本。鶴見線側から見た南武支線の駅舎・ホームも追加。貨物列車の運行や信号制御と方向別の動画は未検証。

[原当麻](https://ekimeguri.blog.jp/harataima.html)は相模線の橋本行きと八王子直通の双方で島式1面2線、[武蔵白石](https://kaisatsugazo.net/musashi-shiraishi.html)は相対式2面2線に修正。駅の線数と開扉側を回帰試験に追加。
