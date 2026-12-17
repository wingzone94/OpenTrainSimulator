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

## 4. 事前 Cook（BuildCookRun）＋ Cooked 単体バイナリ検証（2026-12-17 21:30〜21:38 JST）
- **BuildCookRun（Mac / Development / x64 / `-MaxParallelActions=1` / `-map=/Engine/Maps/Entry`）**:
  - **結果**: `BUILD SUCCESSFUL (ExitCode=0)`、所要時間 **342.22 秒（5 分 44 秒）**
  - 生成バイナリ: `OpenTrainSimulator.app`（`Mach-O 64-bit executable x86_64`、IoStore + Oodle Kraken 圧縮）
  - **B0 実測容量**: 論理長 **821,479,157 bytes（0.821 GB / 783.4 MiB）**、ディスク割当 **788 MiB**（予算表の本体枠 0.90 GB 以内）
- **Cooked 単体バイナリ Run 1（640×360 / 15 fps / 60 秒監視）**:
  - 実行開始時 `memory_pressure free=55%`
  - **結果**: 60 秒超過で監視スクリプトが停止要求（`timeout>60s`）。`probe.log` は未生成（UE エンジン初期化ログ到達前に停止）、`SIGKILL` 後も一時的にカーネル待機が発生しその後終了（残留プロセスなし）。
  - 推定要因: `stdout`/`stderr` が `DEVNULL` で未採取だったこと、または新規署名済み 788 MB `.app` 初回起動時の macOS 実行検証（`syspolicyd`/`amfid`）によるブロック。
  - 対策: `Tests/Probe/run_mac_probe.py` に `console.log`（`stdout`/`stderr`）保存を追加済み。自動再試行は未実施（運営者判断待ち）。

## 5. 次の選択肢（承認待ち）
1. `console.log` 採取有効化済みの `run_mac_probe.py` で Cooked 単体バイナリの起動ログを 1 回取得し、初回検証待ちか描画起動失敗かを確定する。
2. 別 UE5 バージョン（または Windows x64 / Boot Camp）での検証へ切り替える。
