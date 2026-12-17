# N01 Intel Mac 検証レポート（2026-12-17）

- **ID**: N01（Intel Mac x86_64）
- **OS / 実機**: macOS 26.7.4 (25G429) x86_64 / Intel Core i7-1068NG7 / 16 GB RAM / Intel Iris Plus Graphics (VRAM 1536 MB)
- **UE / SDK**: UE 5.7.4 (CL 51494982) / Xcode 26.6 (17F113) / macOS SDK 26.5 / Metal Toolchain `com.apple.dt.toolchain.Metal.32023.883`
- **実行日時**: 2026-12-17 21:24〜21:29 JST
- **判定**: **UBT C++ ビルド合格 / 最小描画 Run 1 は 60 秒監視期限超過で即時停止（N01 保留・自動再試行なし）**

## 1. 平常時負荷（開始前）
- `uptime`: load averages `4.53 5.38 16.24`
- `memory_pressure`: Swapins `0`, Swapouts `0`, 実行直前 free `48%`
- 空きディスク容量: `298 GiB`

## 2. UBT C++ ビルド（並列数 1 制限）
- ターゲット: `OpenTrainSimulatorEditor Mac Development` (`-Architecture=x64 -MaxParallelActions=1`)
- `DefaultBuildSettings = BuildSettingsVersion.V6`（UE 5.7 共有ビルド環境適合のため V5 から更新）
- ログ確認: `Executing up to 1 actions based on MaxProcessorCount override`
- 結果: **Result: Succeeded**（19 actions / 154.97 秒、`UnrealEditor-OTCore.dylib`・`UnrealEditor-OTGame.dylib` 生成）

## 3. 最小 GPU 描画プローブ Run 1（640×360 / 15 fps 上限 / 60 秒監視）
- コマンド方針: `/Engine/Maps/Entry` + `AOTProbeGameMode` / `AOTProbeSceneActor`（3 色のキューブ＋移動カメラ、空・雲なし、`-metal -windowed -ResX=640 -ResY=360 -NoSound -MaxFPS=15`）
- ログ確認事項:
  - `LogMetal: Vendor ID: 32902, Device ID: 35411, VRAM (MB): 1536`
  - `LogShaderCompilers: Display: Using 1 local workers for shader compilation`（シェーダー並列数 1 制限を確認）
  - 応答低下・フリーズ・メモリプレッシャー警告は発生せず、60 秒で監視スクリプトが `SIGTERM` 送信、`Mac GracefulTerminationHandler` で安全終了
- **停止理由 (`timeout>60s`) の特定原因**:
  - Uncooked `-game` 初回起動のため、`DefaultPostProcessMaterial` / `DefaultLightFunctionMaterial` / `DefaultDeferredDecalMaterial` / `WorldGridMaterial` の `METAL_SM5` シェーダーが DDC 未キャッシュ状態であり、1 ワーカーでのオンザフライコンパイル中に 60 秒の上限へ到達した。
  - スクリーンショット（2 時点）・300 フレーム提示・FPS 計測には未到達。

## 4. 次の提案（DECISIONS.md 方針準拠・承認待ち）
1. **Cook と実行の工程分離（推奨）**: `RunUAT.sh BuildCookRun` で `OpenTrainSimulator Mac Development` を事前ビルド＆事前 Cook（並列数 1 制限）し、シェーダーコンパイル済みの **Cooked 単体実行ファイル** に対して 60 秒監視の最小描画プローブ（2 回）を実施する。
2. それでも単体 Cooked 実行で 60 秒超過・描画不能・応答低下が発生する場合は、別 UE5 バージョン候補の比較へ移行する。
