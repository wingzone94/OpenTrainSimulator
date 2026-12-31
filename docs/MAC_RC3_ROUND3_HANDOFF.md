# Mac版Codexへの引き継ぎ用プロンプト

以下をそのままMac版Codexに渡してください。

---

wingzone94/OpenTrainSimulator の [PR #3](https://github.com/wingzone94/OpenTrainSimulator/pull/3) で進めた第3回の車両・車窓改善を、このMacで引き継いでください。**バージョンはRC3を維持**。まず東西線の東陽町〜西船橋を走行確認し、並行して車両の未確認箇所を全件管理してください。計画だけで終えず、安全に実行できる検査、修正、再生成、再計測、記録まで進めてください。現状は合格0件。Cloudでの確認は形状差、簡易画像、経路計算までです。

## 作業の開始

1. 手元の変更を保護し、originのURLと空き容量を確認してください。既存クローンがなければ GitHub の対象リポジトリを取得してください。以下をクローンのルートから実行し、作業ツリーが完全なチェックアウトになっているか、LFS対象が実体か確認してください。取得できない大容量資産を空のデータで置き換えないでください。

```sh
git status --short --branch
git remote get-url origin
git fetch origin refs/heads/codex/fleet-quality-rc3
stamp=$(date +%Y%m%d-%H%M%S)
git worktree add -b "codex/mac-rc3-$stamp" "../ots-mac-$stamp" FETCH_HEAD
cd "../ots-mac-$stamp"
git rev-parse HEAD
git diff --stat 6ba0a3d..HEAD
```

2. PRの先端と取得したSHAを照合し、`docs/VEHICLE_MODEL_QUALITY_STANDARD.md`、`docs/VEHICLE_MODEL_QUALITY_REPORT.md`、`docs/VEHICLE_MODEL_PROGRESS.json`、`docs/QUALITY_*.md`、`docs/TOZAI_EAST.md`、`docs/Beta3Mac.md` を読んでください。比較元は第2回の 6ba0a3d。必要なら別の読み取り用ワークツリーを作ってください。Cloudの比較ZIPは展開後の index.html が入口です。検査用モデルZIPではAOなどを省略しているため、製品には使わずソースから通常工程で生成してください。ZIPが手元になくても作業できます。
3. macOS、CPU、GPU、RAM、ディスク、Xcode、CMake、Node、Blender 4.5 LTS、UE 4.27.2、プロジェクトのMac Editorビルドの有無を記録してください。Apple Siliconでの結果はIntel Macでの実測と区別し、Windowsも別に残してください。

## 最初の検査

```sh
out="$PWD/Saved/Round3-$stamp"
cmake -S . -B "$out/core" -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/core" --target test_tozai_east test_expansion --parallel 2
ctest --test-dir "$out/core" -R '^TozaiEast$' --output-on-failure
"$out/core/test_expansion" short
node Tools/RailArt/PhotoFleet/check_b901.cjs
```

最初の失敗を保存し、原因を修正して再試験してください。経路の全走は `ctest --test-dir "$out/core" -R '^BranchJourneys[AB]$' --output-on-failure` で別に実行してください。UEのビルドや実機検査とは負荷の高い処理を重ねないでください。

## 車両の生成とUEへの反映

- `Tools/RailArt/README.md`、`pipeline_mac.py`、`make.py` と `Tools/Odakyu3000/README.md` の現行手順を確認してください。生成は書き換えを伴うので専用ワークツリー内で実施してください。最初は例えば `OT_EXPORT_WORKERS=1 python3 Tools/RailArt/pipeline_mac.py build "$out/metro05" --parts regional --filter RSO_B3P05` で対象と出力を確認し、時間制限と空き容量に合わせて全件を分割してください。部分出力で共有索引を欠損させないでください。regional以外の113、E217、E235、shonan、tokaidogreen、tokyo等の該当部品と、小田急の別工程・5個のOTMも忘れずに。
- 通常のAOと各3段階のLODを生成し、UE4Editor-CmdのOTGenerateAssetsで対象メッシュ・材質を再インポートしてください。既存材質と変更範囲に応じて `pipeline_mac.py import` の `--filter`、`--regional`、`--surfaces` を選択。新しい出力先を毎回用意してください。幾何、UV、法線、スケール、扉アニメーション、可動計器、行先表示と重複描画を検査してください。
- `python3 Tools/RailArt/inventory.py` のハッシュ変更をレビューし、`python3 Tests/Packaging/check_assets.py --inventory-only --ue-root '/Users/Shared/Epic Games/UE_4.27'` で宣言済み素材と依存を検査してください。既存の権利審査の結果を引き継がないでください。Mac Shippingを新しい出力先にビルド・Cookし、旧RC3と区別できるように実行ファイルとアセットのSHAを記録してください。

展開後の容量は docs/ASSET_BUDGET.md の広域版推奨12 GB、上限16 GBを適用します。比較元と候補のアプリ、Cook済みContent/OT、測定ログ、空の出力先を対応する変数に設定し、実機検査後に以下を実行してください。

```sh
python3 Tests/Packaging/asset_budget.py --scope extended --build "before=$OLD_APP" --build "after=$APP" --candidate --cooked "$COOKED_CONTENT_OT" --run "$GUARDED_RUN" --out "$AUDIT_DIR"
```

## 実機で優先する確認

1. 新規パッケージの .app の絶対パスを APP に設定し、`python3 Tests/Probe/run_drive_mac.py "$APP" interactive "$out/first-drive"` を使って専用セーブで開始してください。初回は低負荷で短時間に限定し、各走行で別の出力先を使用してください。画面停止、GPUリセット、熱・メモリ警告があれば中止してログを保全し、連続再実行しないでください。
2. 津田沼直通4本と東葉勝田台直通5本で東陽町〜西船橋を確認してください。列車IDは `svc_b3_tz_*` と `svc_b3_ty_*`。現行メニューで番号を再確認し、各停・快速の両方を試してください。南砂町のホームと柵、地上へ出る勾配、荒川・中川と並行道路、葛西の通過線、青い旧江戸川橋、妙典の分岐、江戸川放水路、原木中山、西船橋のJR隣接線を前方と左右の窓から撮影。駅ごとに停車位置・開扉側・対向の進路・架線・橋脚・車両限界・水際の浮きと欠落を確認。実景との相違には方向、距離、天候、資料の日付を記録し、修正後は同条件で再撮影してください。
3. 249評価枠を形式・番台・編成に分け直し、未登録差分も運用データから再点検。実車画像を編成・撮影時期ごとに検索して、出典と一致した部位を記録。海老名留置2種、115系横須賀色の113系代用、285系の中間車、グリーン車、独立運転台を優先。全車の外装・運転台・客室・台車と床下を個別に手修正し、同一カメラと照明の12視点を反復比較してください。資料不足は保留し、悪化した候補は直前の最良版に戻してください。写真やゲーム素材を転用しないでください。
4. Metalで同一設定の昼・夜・雨、近景と遠景、対向時のフレーム時間の中央値・95パーセンタイル、描画回数、三角形数、メモリ、LOD切替を計測。計測できない値は未検証としてください。配布済みRC3を使った結果を今回の変更の検証に流用しないでください。
5. 上記3つの品質管理ファイルに各枠のA〜G、初期・最新・最高、根拠、画像パス、問題、次の作業、実機条件を残してください。完了を一括認定しないでください。修正と検証記録を新しい専用ブランチにコミットし、元ブランチ・公開済みRC3を上書きせず、差分、失敗、再開コマンドと未完了件数を日本語で報告してください。
