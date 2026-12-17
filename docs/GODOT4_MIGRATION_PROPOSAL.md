# 設計変更提案：Godot 4 + C++ / GDExtension への移行案（承認待ち）

2026-12-18 ｜ **提案のみ・承認なしに全面移行しない** ｜ 既存 UE 5.7.4 プロジェクトおよび `OTCore` / `OTBve`（203 テスト合格）は保護済み

## 1. 背景（UE5 実測結果の要約）
本機（MacBookPro16,2 / Intel Core i7-1068NG7 / 16 GB / Intel Iris Plus Graphics / **macOS 26.7.4** / **Xcode 26.6**）での実測により、以下の構造的不適合が確定した（詳細：[Reports/G1/N01_mac_probe_report.md](../Reports/G1/N01_mac_probe_report.md)）。

| エンジン候補 | UBT C++ ビルド | Metal 実機描画 (N01) | 判定 |
|---|---|---|---|
| **UE 5.7.4** | 成功（154.97 秒、B0 Cook 0.821 GB） | `FEngineLoop::Init()` 直後の 1 フレーム目で GPU ハング（公式要件は Apple Silicon） | **不合格** |
| **UE 5.4.4** | 失敗（`Apple_SDK.json` 上限 `16.9.0` に対し `Xcode 26.6` で `Mac - buildable: False`） | 隔離起動も 45 秒タイムアウト | **不合格** |
| **UE 5.3 系** | `MaxVersion` がさらに古い（Xcode 15 系）ため Xcode 26.6 で同様の SDK 拒否 | 未実施 | 構造的に不適合見込み |

## 2. 提案：Godot 4（4.3 / 4.4 系）+ C++20 / GDExtension
既存の **`OTCore`（データ契約・60 Hz 固定刻み物理・編成合成・イベント・HUD モデル）** と **`OTBve`（BVE 5・6 独自パーサー・セキュリティ読取器）** は **UE 非依存の標準 C++20 ライブラリ** として構築済みであり、**1 行も破棄せずにそのまま GDExtension（C++ 動的ライブラリ）へリンク可能**。

### アーキテクチャ対応表（Astra 設計 0.1 の境界を 100% 維持）
| Astra 設計モジュール | UE5 案 | Godot 4 + GDExtension 案 | 変更の有無 |
|---|---|---|---|
| **OTCore** | `libOTCore` (標準 C++20) | **そのまま流用**（GDExtension からリンク） | **無変更（173 テスト維持）** |
| **OTBve** | `libOTBve` (標準 C++20) | **そのまま流用**（任意 GDExtension プラグイン） | **無変更（30 テスト維持）** |
| **OTGame** | `AGameModeBase` / UObject | `OTGameController` (`Node` / GDExtension C++) | 薄いラッパーのみ新規作成 |
| **OTWorld** | Level Streaming / Spline | `Path3D` + 非同期 `ResourceLoader` による 500 m 区間交換 | Godot 3D ノードで実装 |
| **OTView** | UMG | `Control` / `CanvasLayer`（Snapshot 読取専用・シーク不可） | Godot UI で実装 |
| **描画バックエンド** | RHI (Metal SM5 / DX12) | **Forward+ / Compatibility (OpenGL 3 / MoltenVK / Metal / D3D12)** | Intel Iris Plus で軽量・安定動作 |

### 16 GB Intel Mac における主な利点
1. **軽量なメモリ・CPU 負荷**: Godot 4 本体は約 100 MB、起動数秒、CMake/SCons による GDExtension ビルドも数秒〜数十秒（16 GB Intel Mac でフリーズリスクが極めて低い）。
2. **Xcode 26.6 との高互換性**: 標準 AppleClang 21.0.0（すでに `OTCore` / `OTBve` を警告ゼロでビルド済み）でそのままビルド可能。
3. **B0 パッケージ容量の大幅削減**: UE 5.7.4 の B0 は 0.821 GB だったが、Godot 4 なら本体ランタイム約 80〜120 MB に収まり、5 GB / 8 GB 予算に大きな余裕が生まれる。
4. **Blender 4.5.17 との直接連携**: `.glb` / `.gltf`（PBR・LOD・法線・1 m = 1 unit）をそのままインポート可能。

## 3. リスクと留意点
- フォトリアル表現（特に影・反射・遠景）は UE5 標準より手動調整が必要（ただし本プロジェクトは元々 Nanite・Lumen・HW RT 非依存の PBR＋LOD＋ベイク照明方針のため整合性が高い）。
- Oodle Kraken 圧縮は UE 固有のため、Godot 4 の標準 PCK（Zstd / Deflate）＋VRAM 圧縮テクスチャ（BC7 / ETC2）へ切替える（Astra 設計との差分として明記）。

## 4. 承認後の段階的手順（ゲート方式を維持）
1. **G0（N01 相当・最小描画検証）**: Godot 4 を導入し、`OTCore` をリンクした最小 GDExtension＋3 色キューブ＆移動カメラの 640×360 / 1280×720 描画テストを Intel Mac で 2 回連続成功・スクリーンショット確認する。
2. **G1（久里浜〜逗子 6 駅 5 辺）**: `kurihama_zushi_slice.json` をそのまま読み込み、簡易車両・500 m 区間交換・共通デジタル HUD・田浦自動演出・逗子 11+4 連結ミニゲームを完走させる。
3. **既存 UE 5.7.4 ファイルの扱い**: 承認があるまで `OpenTrainSimulator.uproject` / `Source/OTGame` は削除せず保持する。
