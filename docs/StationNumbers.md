# 駅ナンバリングの出典とローカル組み込み

表示用の駅コードは [首都圏の駅一覧（JR東日本）](https://www.jreast.co.jp/press/2016/20160402.pdf#page=4) と [千葉支社の資料](https://www.jreast.co.jp/chiba/news/pdf/pre1801_number.pdf) で照合する。横須賀線・総武快速線・総武本線・成田線の JO と、並走する京浜東北線の JK、中央・総武線各駅停車の JB を区別する。運転士の案内で「通過案内」と表示しても停車駅やブレーキの目標は変わらない。

## 帰属

[原典一覧](../Tools/RailArt/jo_sources.csv) の1行が1画像に対応する。Commons のファイル名・URL・更新日時、作者、出典、CC BY-SA 4.0、MediaWiki のハッシュを記録した。例として [逗子 JO06](https://commons.wikimedia.org/wiki/File:JR_JO-06_station_number.png) は CrossHatch が自作した図案。[成田空港 JO37](https://commons.wikimedia.org/wiki/File:JR_JO-37_station_number.png) は作者欄がJR東日本で、出典に同社の資料が記載されている。会社がゲーム利用を公認したとは扱わない。

- 原本と、この画像を縮小・配置して作成した駅番号テクスチャには [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/deed.ja) を適用する。駅番号を含む原本とローカルで作成したテクスチャは個人利用端末に置く。
- 独立した「素材クレジット.html」に作者・原典・利用条件・加工内容を表示する。原本はページ内に含め、リンク先の閲覧を除いて外部通信を必要としない。このページをパッケージに添付する。
- ゲームでは独立した1枚のテクスチャを表示器とHUDで共有する。外部画像を同梱しない構成ではHUDの番号欄を畳み、表示器は自作の文字版に切り替わる。外部画像がない構成で駅別画像の検証を通過したことにはならない。
- 著作権や商標の公開向け審査は別途必要。ローカル資産台帳にも照合結果と審査状態を記録する。公開可能と推定して自作素材に合算しない。

## 乗換先の駅別画像

[乗換駅の台帳](../Tools/RailArt/transfer_sources.csv) で駅名、番号、作者、原典、画像の版、寸法、許諾を記録する。駅別画像が手に入っていない番号には路線色と文字を使う。JO28、JO33、JO35は既存の駅別画像を共有する。CM03、JE18には現時点で採用済みの駅別原画がない。自作の番号やCommonsの寄稿作品を、鉄道各社の公式素材とは呼ばない。

乗換用の512角テクスチャは最大64枠。ファイル内の番号を引いて使い、取得できなかった駅の枠を隣の画像で埋めない。JRの縦長画像は番号の範囲を切り出す。SVGはリビジョンの照合後にのみ、外部参照を拒否してローカルで描画する。PNGも元ファイルのハッシュと寸法を検証する。各原典の作者、CC BY-SA 4.0またはパブリックドメインとの記載、加工内容は同梱の別ページで閲覧できる。画像を外した構成も起動可能。提供先の配布条件の再確認なしに外部配布しない。

## 再生成

外部素材、フォント、キャッシュ、アプリはGit管理外。フォントは下記のコマンドで各作者の公開物から原本とライセンスを検証してプロジェクト内に配置する。OSのフォント登録は変更しない。マシンに合わせてlibpngの探索先を指定する。データを用意してからGameターゲットをビルドする。

```sh
python3 -B Tools/RailArt/game_fonts.py Saved/FontCache --fetch
mkdir -p Saved/Commons
c++ -std=c++17 -O1 -I/usr/local/include Tools/RailArt/number_atlas.cpp -L/usr/local/lib -lpng -o Saved/Commons/number_atlas
c++ -std=c++17 -O1 -I/usr/local/include Tools/RailArt/transfer_atlas.cpp -L/usr/local/lib -lpng -o Saved/Commons/transfer_atlas
npm install --prefix Saved/Commons/svg-tools --ignore-scripts @resvg/resvg-js@2.6.2
python3 -B Tools/RailArt/station_art.py Saved/Commons --fetch --pack Saved/Commons/number_atlas
python3 -B Tools/RailArt/pipeline_mac.py import Saved/ImportNumbers --numbers
python3 -B Tools/RailArt/transfer_art.py Saved/Commons --fetch
python3 -B Tools/RailArt/transfer_art.py Saved/Commons --pack Saved/Commons/transfer_atlas
python3 -B Tools/RailArt/credits.py Saved/Commons Saved/素材クレジット.html
node Tests/Routes/check_credits.cjs Saved/素材クレジット.html
```

通信制限の応答を受けた場合は指定された時間を空けてから再開する。ローカルの取得済み画像だけを納める場合は乗換用の取得行を省く。台帳と照合して不足を検出したい場合は乗換用の生成行に `--require-all` を指定する。生成と実機起動の両方で画像数を突き合わせる。クレジットは実際に組み込んだ版に合わせて再作成する。
