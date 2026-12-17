# Neon実装引継ぎ

**設計承認待ち。現在は未着手扱いで割り当てる計画。Antigravityの過去の実行有無は未確認。** 当該リポジトリは基本設計のみ。以下は承認後に新設できるパスを示す。各タスクで依存を先に満たし、変更・証跡を分離する。担当名は推奨割当で実行履歴を示さない。

## 最優先　G1の範囲

| ID・担当 | 依存 / 変更可能ファイル | 作業と受入条件 | 停止条件 |
|---|---|---|---|
| N01 Neon High | 設計・再試験方針の承認。OpenTrainSimulator.uproject、Config/**、Source/*.Target.cs、Source/OTGame/**、Content/Probe/**、Tests/Probe/** | 最小C++プロジェクト。UE版、UBT、両OS実GPU、[最小描画](TEST_PLAN.md)の2回成功をOS別に記録 | フリーズ兆候・60秒超・描画欠落で当該OSの試験停止。勝手に別エンジンへ移らない |
| N02 Neon Medium | 設計承認。Source/OTCore/Data/**、Source/OTCore/OTCore.Build.cs、Tests/Data/**、Data/Slice/** | [データ契約](DATA_SCHEMA.md)の検証器。6駅5辺、分岐・通過・日跨ぎの正常例と破損例を回帰表どおり判定。試験例は読取専用 | 曖昧な単位、参照未解決、既存例を書き換えないと通らない場合 |
| N03 Neon High | N02。Source/OTCore/Sim/**、Tests/Sim/** | 60 Hz固定刻み、簡易車両、編成合成、駅イベントと再生。G1-02・05、許可/禁止編成の全例に合格 | 描画依存、誤差超過、イベント重複 |
| N04 Neon Medium | N01の対象OS成功、N02。Source/OTWorld/**、Content/Slice/**、Tests/World/** | 区間交換、簡易運転席と駅、昼、曲線、トンネル、末尾延長。G1-03の欠落0件、異常時に再試行可能 | 境界停止・可視欠落・メモリ圧迫 |
| N05 Neon Medium | N03、N01の対象OS成功。Source/OTView/**、Content/UI/**、Tests/HUD/** | HUD、予告、ATC、連結判定の表示。G1-04に合格。運行状態への直接書込0件 | 欠損値の誤表示、シークで移動、車種別HUD複製 |
| N06 Neon High | N03〜05。Source/OTGame/**、Tests/Replay/**、Data/Slice/** | 入力・時計・ワールド・HUDを接続。簡易車両で6駅3周、G1-02〜05を実機で再確認 | 重複計算、停止不可、再生差。片方のみ成功なら共通合格を保留 |
| N07 Neon High | N06、両OSのN01。Config/**、Build/Packaging/**、Tests/Perf/**、Reports/G1/** | OS別Cook、B0〜B2、G1-01〜07全件と権利台帳照合。実測値、ログ、画面、設定、バージョン、SHAを提出 | 予算超過・継続不能・証拠不足で量産停止。設計担当へ差し戻す |

N02・03の純粋なデータ試験はGPUの有無に依存しない。N01の失敗を成功扱いして描画作業を進めない。G1ではUE組込の単純形状と自作試験材質だけを使用する。

## G1レビュー後に個別承認

| ID・担当 | 依存 / 変更可能ファイル | 作業と受入条件 | 停止条件 |
|---|---|---|---|
| N08 Neon High | G1、取込方針承認。Plugins/OTBve/**、Tests/Bve/** | 優先機能として独立開発。5・6向け各1組以上の自作Scenario/Vehicleで項目別の結果と未対応理由を表示。異常系全件とプラグイン無効時の標準完走を確認 | 外部実行・範囲外読取各1件で取込機能を無効化。標準パックに依存を追加しない |
| N09 Neon Medium＋素材担当 | G1、個別の権利確認。Content/Common/**、Content/Trains/**、Data/Vehicles/**、docs/asset_ledger.csv | 3系列の自作外観・運転席、基本・付属・15両。原型・配色・ロゴなしを照合し全編成の回帰合格 | 権利証跡欠落、実車原型からの逸脱、GPU予算超過 |
| N10 Neon High | G1、N09、パック区分承認。Data/Routes/**、Content/Routes/**、docs/asset_ledger.csv、Tests/Routes/** | 第1弾7終点、佐倉連結、過去の定期行先を含む架空ダイヤ。7経路完走と各追加時の容量再測定 | 経路断絶・許諾不足・目標超過。第2弾の素材投入は禁止 |
| N11 Neon Medium | N09。Source/OTView/Gallery/**、Tests/Gallery/** | 既存3系列の選択・回転・ズームに限定。専用施設とモデル複製0 | 追加施設や別モデルが必要になった場合 |
| N12 Neon Medium | G1、各段階の承認。Source/OTGame/Features/**、Source/OTWorld/Features/**、Tests/Features/** | AI一編成 → 天候・時間帯各2種 → 車内外各1視点 → コントローラー実機1台。段階ごとにG1回帰と機能OFFの比較を提出 | 予算逸脱・入力競合時は当該機能を戻す。実機がなければ未検証 |
| N13 設計担当＋QA | N09〜11、出荷対象機能の確定。Reports/Release/**、docs/COMPATIBILITY.md、docs/asset_ledger.csv | [公開審査](TEST_PLAN.md)の必須項目を全件照合。N08・12未完部分は配布対象から隔離し、範囲変更は明示承認を得る | 未解決項目・対象ハッシュ不一致・公開承認なし。自動配布しない |

各担当は作業開始前にブランチと差分を読み、無関係な作業を保持する。台帳や設定など同じファイルを更新する場合は先行差分を取り込んでから編集する。成果報告は「ID、OS、実行日時、SHA、変更パス、試験数、実測値、証跡、未確認、停止理由」を1件ずつ残す。ログや動画から個人情報と外部素材を除く。
