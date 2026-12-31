# 東西線　東陽町〜西船橋の現地照合と検査

RC3 第3回。対象は三鷹からの津田沼直通と東葉勝田台直通の共通区間。数値はゲーム内の経路距離で、営業キロや測量値と区別する。運行時刻、停車位置と本線の中心座標は維持した。駅名リンクは東京メトロ公式の構内図。ホームと番線、通路階の参考とし、線路間隔や分岐器の形状は図から実測していない。

|駅|位置 m|ゲーム内の確認内容|
|---|---:|---|
|[東陽町](https://www.tokyometro.jp/station/yardmap_img/figure_yardmap_toyocho_all.jpg)|25200|地下の対向式2面2線を維持|
|[南砂町](https://www.tokyometro.jp/station/yardmap_img/figure_yardmap_minami-sunamachi_all.jpg)|26400|工事期間の2面・使用2線に分離。背面を柵で閉じ、中央の営業線は置かない|
|[西葛西](https://www.tokyometro.jp/station/yardmap_img/figure_yardmap_nishi-kasai_all.jpg)|29100|高架の相対式2面2線|
|[葛西](https://www.tokyometro.jp/station/yardmap_img/figure_yardmap_kasai_all.jpg)|30300|2面4線。内側2線を快速が通過|
|[浦安](https://www.tokyometro.jp/station/yardmap_img/figure_yardmap_urayasu_all.jpg)|32200|高架の相対式2面2線。西側に第一江戸川橋梁|
|[南行徳](https://www.tokyometro.jp/station/yardmap_img/figure_yardmap_minami-gyotoku_all.jpg)|33400|高架の相対式2面2線|
|[行徳](https://www.tokyometro.jp/station/yardmap_img/figure_yardmap_gyotoku_all.jpg)|34900|高架の相対式2面2線|
|[妙典](https://www.tokyometro.jp/station/yardmap_img/figure_yardmap_myoden_all.jpg)|36200|2面4線。手前で自線側から分かれるように修正|
|[原木中山](https://www.tokyometro.jp/station/yardmap_img/figure_yardmap_baraki-nakayama_all.jpg)|38300|2面4線。内側2線を快速が通過|
|[西船橋](https://www.tokyometro.jp/station/yardmap_img/figure_yardmap_nishi-funabashi_all.jpg)|40200|自線を1面から2面4線に変更。進行左にJR緩行3線・2面と通過2線を集約|

西葛西から原木中山までは線路をまたぐ汎用跨線橋を外し、高架下の改札階と上屋を仮組みした。改札、柱、階段、既存駅舎との干渉、実際の停止目標と番線の対応は要実機確認。西船橋の9線はこの断面で描く本線と隣接線の合計。武蔵野線・京葉線の高架、妙典の車庫や留置・渡り線群、西船橋前後の全分岐器の再現は未完了。JR快速と緩行の相対位置は要追加照合。

## 橋と地表

[地理院地図](https://maps.gsi.go.jp/)の標準地図と空中写真を既存の国土数値情報N02由来の経路に照合。南砂町の地上出口から西船橋手前までの高架の落差を道路側と共通化した。両経路で水面の位置をそろえ、橋上で河道を塞ぐ自動配置の家屋や樹木を抑制した。以下は近似値。

- 27,325〜28,550 m。荒川・中川の橋を旧設定675 mから1,225 mに延長。水路間の陸地と高速道路、下流側に清砂大橋を配置。[橋梁資料](https://www.iot.ac.jp/building/ohgaki/東京の橋/)と[沿線写真](https://www.rail-travel.net/archives/1677)を参照。実橋約1,236 mの各径間と桁形式の混在は既存の25 mトラス部品で簡略化した。
- 31,562.5〜31,712.5 m。[第一江戸川橋梁](https://freedomwalk.blog.fc2.com/blog-entry-200.html)の旧江戸川横断を単径間の青いアーチに修正。中間橋脚を除外。資料の約145 mに対しモデルは150 m、立上り19 mは仮定。初回の12分割で折れが目立ち、24分割にして吊材の上端と手すりを調整した。
- 36,975〜37,400 m。[第二江戸川橋梁](https://freedomwalk.blog.fc2.com/blog-entry-198.html)の江戸川放水路に欠けていたトラスを追加。実橋約418.5 m・7連に対して425 mの反復部品。支点間隔は要修正。

## 再確認

`test_tozai_east` は2経路×各停・快速×10駅のホーム・線路・対向側・分岐を検査し、地面の段差と水域を6.25 mごとに調べる。比較用の形状はテスト実行ファイルに `--profile` を付けて新しいディレクトリの profile.txt に出力し、リポジトリ直下から `blender -b -P Tools/RailArt/quality_tozai.py -- /絶対パス/profile.txt` で描画できる。簡易シーンは軌道を直線にし、背景と路盤を仮配置している。実走の動画やUEの出力はMacで別途検証する。
