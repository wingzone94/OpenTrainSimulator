# G1（久里浜〜逗子 6 駅 5 辺）Godot 4.8 + OTCore GDExtension 垂直スライス検証レポート

2026-12-18 ｜ **G1 垂直スライス Intel Mac 実機完走確認済み**

## 1. 構成とビルド
- **エンジン**: Godot Engine `4.8.stable.official.6b1d9928d` (`x86_64` / `gl_compatibility` / `opengl3`)
- **GDExtension**: `GodotExtension/src/ot_godot_ext.cpp` → `libOTGodotExt.dylib` (355 KB, `x86_64`, `OTCore` + `OTBve` 直接リンク)
- **データ**: `Data/Slice/kurihama_zushi_slice.json`（久里浜→衣笠→横須賀→田浦→東逗子→逗子、12,000 m、113系 11 両＋逗子で E217系 4 両併結）
- **単体・回帰テスト**: `ctest` 全 4 スイート **203 passed / 0 failed**（`N02`: 61, `N03 Sim`: 54, `N03 HUD`: 58, `N08 BVE`: 30）

## 2. Intel Mac 1280×720 実機自動運転テスト結果
- **実 GPU**: `Intel(R) Iris(TM) Plus Graphics OpenGL Engine`
- **運行完走**: `phase=Completed` / `ticks=42238` / `path_m=11999.48`（終着停止誤差 `-0.52 m`、±2 m 以内）
- **停車・イベント**: `stop_count=5`（中間 4 駅＋終着）、`autocut_count=1`（田浦自動ドアカット発動＆出発解除）、`join_success_count=1`（逗子連結成功、`car_count=11 → 15`）
- **500 m 区間ストリーミング**: `max_active_tiles=6`（前方 1,500 m＋後方 800 m を動的交換、可視欠落 0）
- **フレーム性能（1280×720）**: `frames=1807` / `elapsed_s=15.977 s` / **平均 `113.10 fps`** / **`p95=13.251 ms`**（仮予算 33.3 ms 以下） / **`p99=47.743 ms`**（仮予算 50.0 ms 以下）
- **目視確認済みスクリーンショット**:
  - `g1_shot1_kurihama_start.png`: 運転席フレーム、1067mm 線路、デジタル速度計、次駅「衣笠」、表示専用シークバー、制限 90 km/h
  - `g1_shot2_preview_atc.png`: 79 km/h 走行中、次駅「田浦 残 447 m」、通常「○ 制限 90 km/h」＋ATC「◆ 指示 72 km/h」＋「予告: 447 m先 72 km/h」
  - `g1_shot3_taura_autocut.png`: トンネル＋田浦ホーム停車、「田浦ドアカット自動演出中（Car 0 / front_cut）」、次駅「東逗子 残 3000 m」へ切替

## 3. ローカル起動方法（個人利用プレイ用）
```bash
~/Applications/Godot.app/Contents/MacOS/Godot --path GodotProject --rendering-driver opengl3 --resolution 1280x720 --windowed
```
- 操作: `W`/`↑` 加速、`S`/`↓` ブレーキ、`Space` 連結タイミング入力、`A` 通常/ATC 切替、`P` ポーズ、`R` リトライ、`Esc` 終了
