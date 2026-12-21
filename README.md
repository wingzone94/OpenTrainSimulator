# OpenTrain Simulator ｜ Beta 4

UE 4.27.2 / C++　個人利用限定・非公開。Intel Mac 用のプレリリースです。[Beta 4 の配布ページ](https://github.com/wingzone94/OpenTrainSimulator/releases/tag/v0.5.0-beta.4)から Mac 用の ZIP を入手し、展開後に同梱の遊び方と検証結果を確認してください。

ZIP を展開したフォルダで `車両比較.html` を開くと、ゲームを起動せずに11形式を見比べられます。「重ねて比較」の境界を左右に動かすか、「8つの視点」で車内や屋根を確認してください。車両ごとの走行映像、65ダイヤの試走記録、Mac の実提示間隔も同じページから開けます。画像などの相対パスを保つため、フォルダごと展開してください。

Mac では Finder の標準機能か `ditto -x -k` で展開してください。UE 4.27.2 は起動時にアプリ内の `Contents/UE4/Engine/Binaries/Mac` と `Contents/UE4/OpenTrainSimulator/Binaries/Mac` を探します。空フォルダを省くとプロジェクトを発見できない場合があります。ZIP 作成時は `Tests/Packaging/mac_bundle.py` の `add_runtime_dirs` で両方を格納し、展開したアプリから起動と走行を確認します。

出荷ZIPは、リリースタグのチェックサムを使ってオフラインで検証できます。リポジトリのルートで次のコマンドを実行します。ZIPのパスは保存先に合わせてください。

```sh
python3 Tests/Packaging/check_beta4_release.py /path/to/OpenTrainSimulator-Beta4-Mac-x86_64.zip Reports/Release/Beta4/SHA256SUMS.txt
```

## 最初の運転

「ダイヤ選択」で御殿場線の国府津発、普通 沼津行を選びます。「運転開始」で運転台に移り、D で自動運転を切り替えられます。Enter で一時停止し、F1 で運転時刻表、M で広域路線図を開けます。終了するときはポーズメニューの「終了」を選びます。

## Beta 4 の車両を試す

御殿場線で313系と315系を選び、車外視点で貫通扉の縁、灯具の高さ、オレンジ帯の位置を見比べられます。宇野みなと線は115系D編成、113系B編成、223系0番台、227系Uraraの4便です。列車選択時に参考年代を表示し、223系0番台はゲーム用の特別運用としました。全線で65通りの運転と5種類の天気を選べます。

[車両の変更点、参照した写真と運用記録、旧セーブの扱い](docs/UnoCalibration.md)

## Intel Mac での起動と終了

旧版ではオフライン音声検査中に GPU リセット、描画なしの検査後に終了異常が発生しました。Beta 3 では検査経路を分け、Iris の描画処理とリソース解放を修正しました。再発時は負荷試験を中止して macOS の診断記録と最終フレームを保存します。60 fps と長時間の安定性は個別に検証します。[変更点と再現手順](docs/Beta3Mac.md)

## ダイヤと天気

ダイヤを決定すると右上に種別、行き先、天気が残ります。天気はプルダウンか運転中の Y で晴れ・雨・雷雨・曇り・雪から選べます。根岸線では行き先と乗務終了駅を分けて表示します。

- [ダイヤ選択・天気と検査範囲](docs/WeatherSelection.md)
- [運転の手引き](docs/運転の手引き.md) とアプリ同梱の画像付きPDF
- [Beta 3 時点のダイヤ・駅構内・資料](docs/Beta3Timetables.md) ／ [Beta 3 時点の車両資料](docs/Beta3RollingStock.md) ／ [相鉄本線のホーム](docs/SotetsuPlatforms.md)
- [地図と道路案内](docs/Navigation.md) ／ [放送・話者・利用条件](docs/Revision2/Voice.md) ／ [各駅の原稿](docs/Announcements/routes.csv)
- [容量方針](docs/ASSET_BUDGET.md) ／ [品質基準](docs/ASSET_QUALITY_STANDARD.md) ／ [容量監査](Reports/AssetBudget/STATUS.md)
- [M5〜M9の試験条件](docs/Astra-M5-M9.md) ／ [過去の時刻表出典](docs/timetable_sources.csv)

アプリの起動確認、運行試験、実景との一致、実提示性能は個別に判定します。検査範囲はアプリと一緒に配布する「検証結果.md」で確認できます。以下の旧資料には過去の環境と当時の配布状況が含まれます。

## 旧設計資料（2026年12月17日時点）

以下は従来の判断と証跡を参照するための記録です。現在の手順には上記文書を使用してください。

2026年12月17日・Codex設計セッション ｜ **設計レビュー待ち・G1未通過**

新規ローカルリポジトリ。初期コミットは基本設計と技術検証のみ。旧版の実装・素材・履歴を取り込んでいない。リモートへの送信・公開なし。

## 実行状況チェック

確認日時　2026-12-17 21:02 JST

- [x] Codex 【Astra High】基本設計プロンプトの成果物を確認済み。設計7文書、データ契約の検証例、実機ログをコミット `1462e813931a965deb974c53e731509a81f7a888` に収録。
- [ ] Antigravity 【Neon Medium／High】実装プロンプトは未確認。対応する完了ログ、コミット、動画を特定できていない。未実行とは断定しない。

上記の呼称は依頼上の担当名。実際のモデル名・推論設定を独立に証明するものではない。設計確認のチェックは実装完了や動作保証を意味しない。今回の動画はなし。

## レビューの順序

1. [設計判断と保留事項](docs/DECISIONS.md) でIntel Macの再試験方針、容量緩和案、着手範囲を確認する。
2. [基本構成と収録範囲](docs/ARCHITECTURE.md) と [データ契約](docs/DATA_SCHEMA.md) で依存関係、路線、編成、架空イベント、HUDを確認する。
3. [OS・BVE互換表](docs/COMPATIBILITY.md) と [素材・性能予算](docs/ASSET_BUDGET.md) で実測と計画を区別する。
4. [試験計画](docs/TEST_PLAN.md) を受入基準とし、承認後は [Neonへの引継ぎ](docs/NEON_TASKS.md) のN01〜07を対象とする。

## 確認できた範囲

| 証跡 | 結果 |
|---|---|
| [実機ログ抜粋](evidence/mac-probe.txt) | Intel MacでUE 5.7.4のMetal SM5初期化とテンプレート読込まで。応答低下の報告後に終了要求。再起動後はUEを再実行していない。表示、fps、正常終了、Windows、Cook容量は未確認 |
| [設計チェック記録](evidence/design-check.txt) | [試験用JSON](examples/slice.json) の駅順、両数、タイミング、HUDおよび不正例16件、文書の構成・予算合計を確認。ゲーム本体のテストは未実施 |
| [素材台帳](docs/asset_ledger.csv) | 空のひな型。収録素材の許諾を示すものではない |

試験例の再確認にはリポジトリ直下で `python3 examples/check_slice.py` を実行する。標準ライブラリのみを使用し、UE・GPU・ネットワークは不要。
