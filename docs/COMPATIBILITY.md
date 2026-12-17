# 実機・開発環境・BVE互換表

2026-12-17 JST。**UE 5.7.4 は評価候補。Intel Mac の画面表示、Windows対応、BVE互換のいずれも合格判定前。** [再起動前の記録](../evidence/mac-probe.txt) と [次回の試験条件](TEST_PLAN.md) を参照。

## 実機の棚卸し

| 項目 | 確認結果 | 残る検証 |
|---|---|---|
| Mac | MacBookPro16,2、macOS 26.7.4 (25G429)、x86_64、Core i7-1068NG7 2.30 GHz、4コア、16 GB | 熱・長時間駆動、フリーズ原因 |
| GPU | Intel Iris Plus Graphics。OSはMetal対応と表示。動的上限表示は1,536 MB。UEも同値 | 実効GPU予算、連続Present・画質・フレーム時間 |
| UE | 5.7.4 CL 51494982。UnrealEditorにx86_64とarm64あり。RunUAT.sh、同梱DotNet 8.0.412のディレクトリあり | UBTによるプロジェクトC++ビルド、Cook、署名済み配布版 |
| SDK | 既定はCommandLineTools。Xcode 26.6 (17F113) を個別指定、macOS SDK 26.5、Apple clang 21.0.0。エンジン同梱Apple_SDK.jsonの版範囲は15.2.0〜26.9.0 | Xcode選択だけでは初回Metal検出に失敗。範囲内でも動作を保証しない |
| ツール | Metal 32023.883、Blender 4.5.17 x86_64（アプリ情報）、Git 2.53.0、CMake 4.4.5、Ninja 1.13.2 | Blenderの起動・エクスポートや単位往復は未検証 |
| Windows | BOOTCAMPボリュームを検出。Windows起動試験なし | OS版、GPUドライバ、D3D12機能、VS・SDK、実行可否すべて未検証 |

[EpicのUE 5.7 macOS要件](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine?application_version=5.7) は最低CPUにM1またはM2を記載。Intel機はこの最低CPU記載の範囲外。Universalバイナリの存在、RHI初期化、ゲーム画面の安定動作を別々に判定する。

## 実行結果と再現前提

1. 20:47 JST、DEVELOPER_DIRのみ指定した空プロジェクトはMetalコンパイラ検出エラーで終了。終了コードは0だった。ログと画面の両方を合格条件にする。
2. マウント済みのツールを直接呼ぶと、最小カーネルをAIRとmetallibに変換できた。キャッシュを使わない検索、ツールチェーンIDを指定した検索でも検出。どの要因が初回エラーを解消したかは未分離。
3. 20:48 JST、同じプロジェクトで DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer と TOOLCHAINS=com.apple.dt.toolchain.Metal.32023.883 を起動プロセスに指定。Metal SM5、Game Engine Initialized、Template_Default読込完了まで到達。ツールチェーンIDは当該実機限定。更新時は再検出する。
4. Macの応答低下が報告され、終了を要求。ユーザーが再起動。撮影ファイル・連続フレーム・正常終了は確認できず、負荷の原因も未確定。初回と同じ設定の再実行を避ける。これはEditorの -game 試験で、製品の起動成功には数えない。

| 対象 | 採用候補 | 検証経路 |
|---|---|---|
| macOS Intel | Metal、SF_METAL_SM5候補 | 小規模な描画確認 → x86_64 Development → Shipping。実機成功前は対応表示不可 |
| Windows x64 | 通常のDirectX 12。DX12 Ultimate、ハードウェアRT、専用パスなし | [EpicのVS設定](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.7) に沿いVS 2022 17.14、MSVC 14.44系、Windows SDK 10.0.22621.0を候補にUBT判定。Windows実機で -d3d12 とアダプタ名を確認し、ソフトウェア描画と他RHIへの切替は不合格 |

Windows候補のSDKは5.7.4同梱 Engine/Config/Windows/Windows_SDK.json のMainVersion。Mac上のファイル確認でWindowsの動作を代替しない。

## BVE 5・6 読込計画

公開仕様のヘッダー単位で扱う。BVE本体のメジャー版からファイル形式を決め打ちしない。下表は両版向けの設計で、実データでの互換率は未測定。**完全互換を表明しない。**

| 公開書式と対象 | 初期実装範囲 | BVE 5 | BVE 6 |
|---|---|---|---|
| [Scenario 2.00](https://bvets.net/jp/edit/formats/scenario.html) | Title、Author、RouteTitle、VehicleTitle、Comment、単一Route・Vehicle。画像は読み込まず、複数候補・重みは診断しプレビューまで | 未検証 | 未検証 |
| [Vehicle 2.00](https://bvets.net/jp/edit/formats/vehicle/vehicle.html) | Parameters・PerformanceCurveを参照候補にする。Panel、Sound、MotorNoiseは未対応表示 | 未検証 | 未検証 |
| [Vehicle Parameters 2.01](https://bvets.net/jp/edit/formats/vehicle/params.html) | 質量等の対応が確定した数値だけを変換。性能曲線の変換未成立なら運転不可 | 未検証 | 未検証 |
| [Map 2.02](https://bvets.net/jp/edit/formats/route/map.html) | 距離程・単純な制限・駅参照を優先。線形、式、include、構造物、他列車等の未変換箇所を列挙。走行に必要な情報欠落時はプレビューまで | 未検証 | 未検証 |
| Ats32、Ats64、未知DLL・バイナリ・実行コード | 参照を診断し開かない。実行・代替制御なし | 対象外 | 対象外 |

ScenarioとVehicleのコメント規則をMapに流用しない。Mapのセミコロンは命令終端。文字コード省略時はUTF-8、明示shift_jisは変換試験を要する。不正バイト・非対応版を推測で補わない。

### ローカル取込の制限案

- ユーザーが選択したディレクトリを開いたハンドルに固定。全階層でパス区切りを正規化し、絶対パス、ドライブ名、UNC、URL、デバイス、代替データ流、親への遡り、NUL、リンク・ジャンクション・再解析ポイントを拒否。範囲内の親参照も初版は保守的に非対応と明記する。
- 正規化文字列の前方一致に頼らず、各要素をリンク追跡なしで開き、同一ルート内の通常ファイルと確認したハンドルから読む。差替え・別ボリューム・複数ハードリンク・同名衝突・検証不能は拒否。許可したテキスト型のみ、ネット接続・外部処理系・シェル呼出なし。
- 上限案は1ファイル8 MiB、合計64 MiB、256ファイル、深さ16、50万命令、行長64 KiB。読み込み前と処理中の両方で制限。参照循環や上限超過は中止。キャンセル時は仮結果を破棄。
- 画面には相対ファイル、行・列、原因、対処、運転可否を表示。標準コンテンツと混在させず、隔離したユーザー領域のみで削除・再取込可能とする。外部素材と変換結果の同梱・再配布を禁止。
