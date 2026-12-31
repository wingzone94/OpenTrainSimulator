# RC4　開発・実機引き継ぎ

作業ブランチ feature/regional-network-expansion。RC3公開タグは変更しない。[Intel Mac版RC4](https://github.com/wingzone94/OpenTrainSimulator/releases/tag/v0.9.0-rc.4)は2027年1月1日に同じタグと添付ファイルで正式公開。試走の制限は配布メモに記載。mainへの統合は全作業完了後に行う。ユーザーはRC4アプリの公開許諾を確認済みと回答した。素材台帳上の各審査は別途記録し、RC3の審査を変更ファイルに転用しない。素材単体の再配布許可を推定しない。

- [計画と地形資料](REGIONAL_EXPANSION_PLAN.md)
- [試験履歴](../Reports/RegionalExpansion/TEST_RESULTS.md)
- [路線・編成の再集計](../Reports/RegionalExpansion/IMPLEMENTATION_STATUS.md)
- [再開コマンドと残件](../Reports/RegionalExpansion/REMAINING_TASKS.md)
- [配布・更新ヘルパー](../Tools/MacUpdate/README.md)

## クラウド側

GitHub Actions の RC4 regional checks で Linux と Windows Server のコア回帰を実行する。機能ブランチへの push の先頭コミットメッセージに `[cloud]` がある場合、追加で既存分割全走、試走全走、車種・運行の再抽出、固定照明での12視点の形状比較を実行する。比較対象はe645dd5と変更後。M40と京葉5000番台は参照元の代用車との差。画像はAOを省いたCPU検査用で製品素材にしない。クラウド成果物の保管は5日。後続pushでキャンセルされるため終了を確認して取得する。

## Mac側の生成

Xcode と UE 4.27.2、Blender 4.5 LTS が必要。1回ごとに別の新規出力先を指定し、停止理由を解消する前に連続実行しない。各工程の終了コードとログを確認して次へ進む。以下の変数はプロジェクトルート起点。

```sh
set -e
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
export OT_EXPORT_WORKERS=1
out="$PWD/Saved/RC4-$(date +%Y%m%d-%H%M%S)"
ue='/Users/Shared/Epic Games/UE_4.27'
python3 Tests/Probe/build_mac.py --background --out-dir "$out/editor"
python3 Tools/RailArt/batch_rc4.py "$out/art" pilot east m40 green tokyo keiyo
python3 Tools/RailArt/audit_import_rc4.py "$out/imports.json" "$out/art/"{pilot,east,m40,green,tokyo,keiyo}
python3 Tools/RailArt/inventory.py
python3 Tests/Packaging/check_assets.py --inventory-only --ue-root "$ue"
python3 Tests/Probe/build_mac.py --game --config Shipping --background --out-dir "$out/game"
python3 Tests/Probe/cook_package_mac.py --utility --mode cook --config Shipping --serial-shaders --timeout 10800 --out-dir "$out/cook"
python3 Tests/Probe/cook_package_mac.py --utility --mode stage --uncompressed --config Shipping --archive-dir "$out/archive" --out-dir "$out/stage"
```

署名付きアーカイブは Tools/MacUpdate/README.md に従い作成し、展開・検証した候補の .app の絶対パスを APP に設定する。更新署名用秘密鍵はリポジトリ外で管理し、再生成で上書きしない。署名は配布アーカイブの検証用で、Apple公証とは別。

## 走行と撮影

初回は専用セーブで対話起動して短時間で終了する。監視停止や GPU リセット時はログを保全して中止する。安定性を確認後、必要な箇所のみ別々の新規フォルダに撮影する。

```sh
python3 Tests/Probe/run_drive_mac.py "$APP" interactive "$out/first-drive"
python3 Tests/Probe/run_drive_mac.py "$APP" weathermenu "$out/menu"
python3 Tests/Probe/run_drive_mac.py "$APP" extension "$out/east186" --utility --width=854 --height=480 --arg=-OTRoute=186 --arg=-OTLastM=40250 --arg=-OTFocusList=25120+26320+26990+27310+27770+28200+29020+30210+31510+32120+33320+34820+36110+36930+38220+40110 --arg=-OTWindowViews --arg=-OTWithoutHud --arg=-OTSkipMeetPhotos
python3 Tests/Probe/run_drive_mac.py "$APP" extension "$out/clip186" --utility --width=640 --height=360 --arg=-OTRoute=186 --arg=-OTVideoFrom=26950 --arg=-OTLastM=27450 --arg=-OTVideoTicks=15 --arg=-OTWithoutHud --arg=-OTSkipMeetPhotos
python3 Tests/Probe/window_video.py "$out/clip186" "$out/clip186.mp4"
```

OTVideoTicks は撮影間隔をシミュレーションの60 Hzで指定する。1地点3方向を同一tickで撮影し、左・前・右の順に結合。15 tickで12 fpsなら3倍速。撮影は1回2500コマまで。実速度やGPU性能の計測には使用しない。OTTime 1は昼、3は夜、OTWeather 0は晴、2は雨。OTStillStats は静止時の試験。実走と区別する。

## 12視点比較の再現

クラウドの rc4-views-0 と rc4-views-1 は各279組。比較用の e645dd5 が git show で読める作業ツリーで追加14組を作る。PythonにPillowとNumPyが必要。

```sh
c++ -std=c++17 -O3 -dynamiclib Tools/RailArt/audit_raster.cpp -o "$out/draw.so"
VECLIB_MAXIMUM_THREADS=1 python3 Tools/RailArt/cloud_views.py "$out/exported" "$out/draw.so" 0 1 --exported
mkdir -p "$out/review/views"
for src in "$out/comp0" "$out/comp1" "$out/exported"; do
    cp "$src/"*.jpg "$out/review/views/"
done
python3 Tools/Routes/Regional/dashboard.py "$out/review"
```

comp0 と comp1 は上記クラウドの展開先。SOURCE_COMPARISON.csv は各 measurements.csv の見出しを共通化し、candidate順に統合した。クラウド比較の旧版では代用車を参照する場合がある。画像は検査用で、素材や製品パッケージには含まない。実機の照明・AO・反射・可動状態は別に比較する。
