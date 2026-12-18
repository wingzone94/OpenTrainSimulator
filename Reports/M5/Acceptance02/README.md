# UE 4.27.2 移行・実機 Metal 検証報告 03（Mac Metal 実提示・パッケージ起動・短区間完走）

2026年12月19日（JST）。ブランチは `ue427/m5-migration`（基準 `e5b3a0f72ed6e2dacccbaf30b9463a163c559524`、前回報告 [Acceptance01](../Acceptance01/README.md) の継続）。**Mac x86_64 Metal の M5 実機描画・パッケージ起動・短区間完走・全回帰は合格**。一方、Windows x64（D3D11／D3D12）は実 Windows 環境待ちのため、クロス OS 全体の M5 完了および旧エンジン固有ファイル撤去は保留し、旧構成・履歴をすべて保持している。

## 実行環境とモデル設定

- **モデル／推論設定**: Gemini 4 Neon（High）。
- **実機**: Intel Core i7-1068NG7、Intel Iris Plus Graphics（Metal: `Intel(R) Iris(TM) Plus Graphics`, `AppleIntelICLGraphicsMTLDriver`, VRAM 1536 MB）、16 GiB RAM、x86_64、macOS 26.7.4（25G429）。
- **ツールチェーン／エンジン**: Xcode 26.6（Build 17F113）、macOS SDK 26.5、Apple Clang 21.0.0、Metal 32023.883、**Unreal Engine 4.27.2**（CL 18319896、`Engine/Build/Build.version` 照合済み）。UE 4.27.2 エンジン本体および OS 全体の SDK 判定は未変更。

## ゲート・OS／RHI 別の判定表

| 対象 | M5 移行・起動 | M6 画質 | M7 6 駅実測 | M8 全線 | M9 再確認 |
|---|---|---|---|---|---|
| macOS x86_64 Metal | **合格**（実提示 3 回・Dev/Ship 各 3 回起動・12 km 短区間実時間完走） | **証拠不足**（12 条件・4 画質・3 系列造形試作済み／写実 PBR 素材と権利審査は未完） | **証拠不足**（500 m タイルプール化・12 km 完走 43.0 fps / p95 28.96 ms 確認済み／60 km 6 駅 3 周と Forward/Deferred 比較は未実施） | **証拠不足**（C++ 全 7 便完走・39 停車・木更津切離確認済み／過去 3 便の時刻表原本照合 3 件 pending） | **未実施**（Shipping 実測容量 261.73 MB 計測済み／全ゲート完走後の最終再確認待ち） |
| Windows x64 D3D11 | 環境待ち | 環境待ち | 環境待ち | 環境待ち | 環境待ち |
| Windows x64 D3D12 | 環境待ち | 環境待ち | 環境待ち | 環境待ち | 環境待ち |

## 今回解決した技術課題と実装内容

1. **実 Metal 提示時刻の採取（`Source/OTGame/Private/Mac/MacPresentTracker.mm`）**:
   - UE 4.27.2 エンジンを変更せず、`CAMetalLayer -nextDrawable` の取得時に `MTLDrawable -addPresentedHandler:` を登録し、実際に画面提示された drawable のみを採取する機構を追加した（Windows 側は実機未確認のため `unavailable` を返す誠実実装）。
   - 実機 Intel Iris Plus ドライバ（`AppleIntelICLGraphicsMTLDriver`）では `MTLDrawable.presentedTime` が 0 を返す一方、`addPresentedHandler:` コールバック自体は全提示フレームで発火し、単調増加する `drawableID`（1..N、欠落 0）と `CACurrentMediaTime()` ナノ秒時刻を記録できることを実測確認した。出典は `MTLDrawable.addPresentedHandler_CACurrentMediaTime`（`present_hw_timestamps=0`）として Actor Tick や GameThread 時間と厳密に分離して記録する。
2. **macOS 26.7.4 AppKit メインスレッド互換シム（`Source/OTGame/Private/Mac/MacMainThreadCompat.mm`）**:
   - Cook 済み `OpenTrainSimulator.app` の初回起動時、シェーダー再コンパイル 0 件・約 1 秒で Metal 初期化まで進んだ直後、UE 4.27.2 の `FSlateMacMenu::PostInitStartup()` が `FCocoaGameThread` から `[NSApp setMainMenu:]` を呼ぶため macOS 26.7.4 の AppKit 仕様により `NSInternalInconsistencyException` で終了した。
   - UE 4.27.2 エンジン本体には手を入れず、`OTGame` 内で公開 AppKit メニュー API（`NSApplication`／`NSMenu`）のみをメインスレッドへ同期委譲するシムを追加し、Development／Shipping 両パッケージの正常起動・正常終了を確認した。
3. **Cook・Stage・Pak・Archive の分離と既存 DDC 再利用（`Tests/Probe/cook_package_mac.py`、`Tests/Probe/build_mac.py`）**:
   - 未 Cook の `UE4Editor -game` が `GlobalShaderMapId` の `WithEditorOnly` 差分で `MacNoEditor` 用 DDC キーを外していた原因を特定。`MacNoEditor` Cook を 1 シェーダーワーカー・ホスト監視付きで完了させ（全 191 パッケージ・424 ファイル、`GlobalShaderCache-SF_METAL_SM5.bin` は 100% DDC ヒット）、`RunUAT BuildCookRun -skipbuild -skipcook -stage -pak -compressed -archive` で Development および Shipping パッケージを生成した。
   - `UnrealPak -list` により `OpenTrainSimulator-MacNoEditor.pak`（1,493 ファイル、18,853,476 bytes、Oodle 圧縮）内に `GlobalShaderCache-SF_METAL_SM5.bin`、`Entry.umap`、`BasicShapeMaterial`、`DroidSansFallback.ttf`／`.ufont`、および両路線 JSON（`kurihama_zushi_slice.json`、`yokosuka_sobu_network.json`）がすべて同梱されていることを確認した。
4. **運転シーン・3 系列造形・12 条件・4 画質・500 m タイルプール（`OTWorld.cpp`、`OTDriveMode.cpp`）**:
   - 初回スクリーンショット目視で検出した展示室回転時のホーム屋根遮蔽と運転席視点の前面貫通扉遮蔽を修正。展示室を専用オープン軌道とし、113系／E217系／E235系1000番台の前面・帯・屋根機器、運転台コンソールと操作値同期レバーを実装。
   - 朝昼夕夜×晴曇雨の 12 条件（`T`/`Y` キーおよび `-OTDriveTest=weather12`）、Low／Medium／High／Ultra 4 画質プリセット（`F4`）と保存・復元（`Saved/OTGraphicsSettings.txt`）、および 500 m タイル 6 スロット・リングプール（境界での一括 `ClearInstances` を廃止）を実装した。
   - 通常起動は純粋なプレイ可能運転モード（自動終了なし）を維持し、自動検証（`-OTDriveTest=launch|slice|bench6|weather12`）は明示フラグ時のみ起動するよう隔離した。

## 実機計測結果（macOS x86_64 Metal）

### 1. C++17／C++20 独立回帰（CMake・Godot 参照なし）

最終確認出力先: `Saved/NeonM5-20261219-011158-cpp-final`

| 構成 | 既存 5 スイート内訳（Data／Sim／HUD／Route／BVE） | 既存合計 | 追加分（7 便／Session／BVE 上限／木更津切離） | 合計成功 | 失敗／スキップ | CTest 終了値 |
|---|---|---:|---:|---:|---|---:|
| C++17 BVE ON | 61／54／58／18／30 | 221 | 7／17／22／13（計 59） | 280 | 0／0 | 0 |
| C++17 BVE OFF | 61／54／58／18／— | 191 | 7／17／—／13（計 37） | 228 | 0／0 | 0 |
| C++20 BVE ON | 61／54／58／18／30 | 221 | 7／17／22／13（計 59） | 280 | 0／0 | 0 |
| C++20 BVE OFF | 61／54／58／18／— | 191 | 7／17／—／13（計 37） | 228 | 0／0 | 0 |

Python 検査: `check_tiles.py`（330 タイル・30 辺・7 経路・24 論理素材 ID）、`test_timetable.py`（5/5 OK）、`test_summary.py`（4/4 OK）、`test_compare_laps.py`（3/3 OK）、`test_inventory.py`（3/3 OK）、`test_verify_smoke.py`（実提示検証含む 5/5 OK）、`check_assets.py --inventory-only`（0 件）。`check_timetable.py --m8` は過去 3 便（館山・大原・勝浦）が原本未照合 `pending` のため終了値 1（想定どおり）。

### 2. 実機 Metal 最小描画試験（640×360、15 fps 上限、60 秒監視、パッケージ単体）

| 試験出力先（`Saved/` 配下） | GPU／RHI | 実提示フレーム | 平均 fps | 1% Low fps | p95 ms | p99 ms | 画素変化 | 終了値 | 判定 |
|---|---|---:|---:|---:|---:|---:|---:|---:|---|
| `NeonM5-20261219-004439-probe1` | Intel Iris Plus／Metal | 310（欠落 0） | 14.732 | 6.930 | 79.054 | 105.939 | 34,987 | 0 | **合格** |
| `NeonM5-20261219-004439-probe2` | Intel Iris Plus／Metal | 310（欠落 0） | 14.951 | 7.678 | 76.690 | 111.852 | 34,987 | 0 | **合格** |
| `NeonM5-20261219-011158-probe-final` | Intel Iris Plus／Metal | 310（欠落 0） | 15.013 | 9.027 | 79.649 | 93.814 | 34,987 | 0 | **合格** |

全 3 回とも赤・緑・青の 3 立方体およびカメラ移動を `shot1_frame30.png`／`shot2_frame240.png` の目視と BMP 検査で確認。熱状態は終始 fair（1）、メモリ圧迫は通常（1）。

### 3. パッケージ単体起動（Development 各 3 回／Shipping 各 3 回、1280×720）および 12 条件

| 区分 | 出力先（`Saved/` 配下） | 実提示 | 平均 fps | p95 ms | 8 系統・3 視点・展示室 | 保存／復帰／再生 | BVE（Ready／Preview／Rejected） | 終了値 |
|---|---|---:|---:|---:|---|---|---|---:|
| Dev 1〜3 | `NeonM5-20261219-005348-dev-launch-{1..3}` | 各 175 | 38.25〜39.37 | 31.67〜35.78 | 全確認 | True／True／True | Ready（`session_ok=True`）／PreviewOnly／Rejected | 各 0 |
| Ship 1〜3 | `NeonM5-20261219-005534-ship-launch-{1..3}` | 各 175 | 41.89〜42.34 | 32.50〜35.98 | 全確認 | True／True／True | Ready（`session_ok=True`）／PreviewOnly／Rejected | 各 0 |
| Ship 12 条件 | `NeonM5-20261219-005534-ship-weather12` | 195 | 37.234 | 126.066（12 枚 PNG 保存含む） | 朝昼夕夜×晴曇雨 12 枚取得 | 画質設定保存復元 True | — | 0 |

### 4. Shipping パッケージ単体による 12 km 短区間等倍実時間完走（`g1_local_113_mix`、seed 17）

出力先: `Saved/NeonM5-20261219-005844-ship-slice`（1280×720、Metal、等倍実時間）

- **所要時間／実提示**: 749.299 秒、**32,222 フレーム実提示**（`present_dropped = 0`）、平均 **43.032 fps**、1% Low **20.057 fps**、p95 **28.963 ms**、p99 **36.949 ms**、max 193.779 ms（100 ms 超 19 回、イベント時の PNG キャプチャ含む）。
- **500 m タイルプール入替**: 27 回、**最大入替時間 0.268 ms**。
- **全 5 駅停車・イベント**:
  - 衣笠（tick 10,761、2,999.49 m、誤差 -0.51 m）
  - 横須賀（tick 20,024、5,499.48 m、誤差 -0.52 m）
  - 田浦（tick 26,287、6,999.49 m、誤差 -0.51 m、トンネル進入・`先頭車 ドアカット` 発動 → tick 26,291 発車時解除）
  - 東逗子（tick 37,049、9,999.48 m、誤差 -0.52 m）
  - 逗子（tick 44,812、11,999.48 m、誤差 -0.52 m、連結プロンプト表示 → tick 44,932 で 11→15 両連結成功・完了、F5/F9/F6 保存・復帰・リプレイ成功）
- **ホスト監視（748 サンプル）**: 熱状態終始 fair（1）、メモリ圧迫終始通常（1）、`CPU_Speed_Limit` 56〜100%、RSS 最大 466.9 MiB（4 GiB 予算内）、対象プロセス CPU 最大 82.4%。

### 5. Shipping パッケージ実測容量と SHA-256

`Tests/Packaging/inventory.py Saved/NeonM5-Packages/Ship2-20261219-005534/MacNoEditor --scope standard`:

- **論理合計**: 261,730,419 bytes（**261.73 MB**／標準目標 5 GB に対し -4,738,269,581 bytes、上限 8 GB に対し -7,738,269,581 bytes）
- **ディスク割当合計**: 261,779,456 bytes（**261.78 MB**、25 ファイル、重複ハッシュ 3 件：いずれも UE 4.27.2 同梱 `RadioEffectUnit.component` の `Contents/Resources` と `Contents/UE4/Engine/Build/Mac` 間の重複）
- **主要 SHA-256**:
  - `OpenTrainSimulator-Mac-Shipping`: `1232adf9e493580cd32b7af445aba345c6d32575901a1b74c69affe6a3c06843`
  - `OpenTrainSimulator-MacNoEditor.pak`: `2fc8e8bacd8251cfdd2b7ea9b7d2647ce74061b344e5b504c8553d2ad49a35b3`
  - `OpenTrainSimulator`（Development）: `0a8f2d0aa0c20e301891c45070511addc0497ec2f4cb63c5c5433d53a92795ca`
  - `Data/Slice/kurihama_zushi_slice.json`: `5d4211f1816aab938431ed16a1b85c76e4355894e89d9aa088fc97ac988c5ca4`
  - `Data/Routes/yokosuka_sobu_network.json`: `7a745fbe5ba2fd606c7ee81065bc249956930952f708de08f122383cdd8dcad8`

## 残る不具合・未完項目と次の改善

1. **Windows x64（D3D11／D3D12）**: 実 Windows 環境でのビルド、Cook、DXGI／ETW 実提示計測、D3D11／D3D12 起動・完走試験が未実施（環境待ち）。完了後にクロス OS の M5 合格を確定し、旧エンジン固有ファイルの専用撤去コミットを実施する。
2. **M6 写実造形・権利審査**: 現在は UE 4.27.2 同梱 `BasicShapes` ベースの試作造形。独自の実車メッシュ・PBR マテリアル・運転台計器・駅舎・306 区画の固有景観の制作と、`docs/asset_ledger.csv` の権利・ロゴ審査（`status=approved`）が必要。
3. **M7 6 駅 60 km ベンチマーク（3 周）と Forward／Deferred 比較**: `-OTDriveTest=bench6`（久里浜→千葉 60,000 m、60 秒準備後計測）は実装済みだが、約 50 分×3 周の実時間計測と Forward／Deferred 別 Cook 比較は未実施。
4. **M8 過去行先の時刻表原本照合**: 館山（2015 年 3・4 月号、2020 年 12 月・2021 年 3 月号）・大原（2004 年 9・10 月号）・勝浦（1998 年 11・12 月号）の『JR時刻表』『JTB時刻表』原本該当欄の実査が未入手のため `pending` を維持。
