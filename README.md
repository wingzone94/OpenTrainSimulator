# OpenTrain Simulator ｜ UE 4.27.2 移行中

個人利用専用。正式エンジンはUE 4.27.2。現在はM5の検証段階で、ゲームの完成版は未提供です。GodotとUE5の開発は停止し、旧版固有ファイルの撤去はM5合格後に実施します。

- [最新の M6 造形・M7 性能比較・M8 国会図書館調査報告](Reports/M6_M7/README.md)
- [M5 Mac Metal 実提示・パッケージ起動・短区間完走報告](Reports/M5/Acceptance02/README.md)
- [木更津での切り離しと移行試験 02](Reports/M5/Acceptance01/README.md)
- [前回の移行記録](Reports/M5/STATUS.md)
- [Astra Highの設計・受入試験](docs/Astra-M5-M9.md)
- [Neon Highへの実装指示](docs/Neon-High-Prompt.md)
- [過去の行先の時刻表出典台帳](docs/timetable_sources.csv)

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
