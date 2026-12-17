# G0（N01 相当）Godot 4.8 Intel Mac 最小 3D 描画検証レポート（2026-12-18）

- **判定**: **G0 合格（640×360 2 回連続成功＋1280×720 成功＋2 時点スクリーンショット目視確認＋既存 203 テスト全 PASS）**
- **OS / 実機**: macOS 26.7.4 (25G429) x86_64 / Intel Core i7-1068NG7 / 16 GB RAM / Intel Iris Plus Graphics
- **エンジン**: Godot Engine `4.8.stable.official.6b1d9928d` (`Mach-O 64-bit executable x86_64`)
- **採用レンダラ**: `gl_compatibility` / `opengl3`（実 GPU: `Intel(R) Iris(TM) Plus Graphics OpenGL Engine`）
  - ※ 参考: `Forward+` (`vulkan` / MoltenVK) は macOS 26.7.4 の Intel Iris Plus で `VK_ERROR_INITIALIZATION_FAILED: Compute pipeline compile failed (AIR builtin function was called but no definition was found)` により不可（UE 5.7.4 Metal ハングと同一の OS/GPU 側 Compute Shader 制約）。

## 実測結果

| 実行条件 | フレーム数 | 実経過秒 | 平均 FPS | p95 (ms) | p99 (ms) | 2 時点スクショ | 終了コード |
|---|---:|---:|---:|---:|---:|---|---:|
| 640×360 Run 1 (`opengl3`) | 310 | 3.452 s | **89.81 fps** | 25.296 | 33.153 | `shot1_frame30.png` / `shot2_frame240.png` 目視確認済 | 0 |
| 640×360 Run 2 (`opengl3`) | 310 | 3.544 s | **87.47 fps** | 21.930 | 39.565 | `shot1_frame30.png` / `shot2_frame240.png` 生成済 | 0 |
| 1280×720 (`opengl3`) | 310 | 3.061 s | **101.27 fps** | **7.724** | 63.060 | `shot1_frame30.png` / `shot2_frame240.png` 生成済 | 0 |

- **目視確認**: `shot1_frame30.png`（左寄り視点）と `shot2_frame240.png`（右寄り視点）の両方で、赤・緑・青の 3 直方体の正確な 3D 描画とカメラ移動を確認。
- **フリーズ・メモリ圧迫**: 0 件（各ラン 6.5〜7.7 秒で正常終了）。
- **既存資産保護**: UE 5.7.4 プロジェクトファイル無変更、`OTCore` / `OTBve` の全 203 テスト（`N02`/`N03`/`N08`）合格状態を維持。
