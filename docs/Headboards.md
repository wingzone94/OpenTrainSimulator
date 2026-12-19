# 前面・側面表示と運転台の版面

## 写真と描き起こし

表示は組み合わせ可能な文字・図形と自作の面で組んだ。資料写真や既存ゲームの画像をモデルへ貼り付ける処理はない。編成札・書体・塗装・寸法は推定を含み、原寸図面に基づく保証はない。

- 113系の展示は [1999年2月の品川駅の写真を含む記録](https://mrpl.blog.fc2.com/blog-entry-264.html) に合わせた。横須賀色、白い「横須賀線－総武線」幕、黄色い106札と5窓の運行番号器の97を組み合わせる。「横」「総」は約1.8倍の高さで、ほかの文字は下揃え。上の庇と窓枠は別部品。実運転時の運行番号はシミュレーターの架空列番の末尾数字2桁。色地の行先幕は側面用。展示室の見本と運転ダイヤを混同しない。
- E217系は [正面の実車写真](https://commons.wikimedia.org/wiki/File:Series-E217_Y7.jpg) と [横須賀・総武快速線での運用例](https://www.ekimeguri.com/lines/jr-e/sobu/217.html) を参考に、左の橙色列番、右の線名、中央の貫通扉を区別する。展示用の札はY-7。両側の普通車行先は日本語と英字を同時に点灯するゲーム向けのレイアウト。
- E235系1000番台は [JR東日本の発表](https://www.jreast.co.jp/press/2018/20180902.pdf) と [J-10の写真](https://commons.wikimedia.org/wiki/File:Series-E235-1000_J10.jpg) を参照。青い前面縁は左右対称の断面を角で連続させた。展示の4412F、快速、JO06、逗子、Zushiは写真の組み合わせ。前面と側面に専用のフルカラー表示器があり、走行時は選択便の行先を表示する。
- 前面を撮ったE217系・E235系の比較写真の作者は各リンクのMaedaAkihiko。いずれも資料として閲覧した。写真を同梱していない。駅番号画像の帰属は [駅番号の記録](StationNumbers.md) と独立したローカルページに分けた。
- [BIZ UDGothic Bold](https://github.com/google/fonts/tree/main/ofl/bizudgothic) は Copyright 2022 The BIZ UDGothic Project Authors、SIL Open Font License 1.1。生成時にSHA-256で版を検査する。ゲームとGitの両方にフォント本体を含めない。運転台の図表は独自意匠。針とハンドルは走行に連動し、モニタの機器配置図、凡例、確認票は固定図。

## 生成と確認

ローカルのFreeTypeとlibpngを使用する。コマンド中の変数はそれぞれ生成先の作業ディレクトリとフォントの絶対パスを指定する。macOS用ラッパーは熱・速度制限・メモリ圧迫を監視し、生成物のフォルダを毎回新規に作る。

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Werror Tools/RailArt/sign_letters.cpp $(pkg-config --cflags --libs freetype2) -o "$WORK/letters"
python3 -B Tools/RailArt/pipeline_mac.py signs Saved/MakeBoards --letters "$WORK/letters" --font "$BIZ"
python3 -B Tools/RailArt/pipeline_mac.py maps Saved/MakeMaps --letters "$WORK/letters" --font "$BIZ"
python3 -B Tools/RailArt/pipeline_mac.py build Saved/MakeBodies --parts 113 E217 E235 cabs
python3 -B Tests/Routes/test_headboards.py
python3 -B Tests/Routes/test_commuter_rim.py
```

UE 4.27.2 Editorのビルド後、同じパイプラインの import と --surfaces を使う。CarSignsは全車共通の4096×2048。角の継ぎ目に6pxの余白を確保し、移動しない札と8行の可変行先を区分した。行先が未登録なら行先を消し、固定の表示板を維持する。乗務員室・前面を含めてFBX・Blenderデータと一緒に保存する。

Shippingの headboards モードは展示の正面拡大・正面・斜め・角と、全8便の前面と側面を撮影する。`Tests/Routes/check_boards.py` は枚数、便、材料、駅番号、二段表示の点灯箇所を検査する。文字の誤り、見た目の再現度、全車の実物との一致は人による比較が必要。
