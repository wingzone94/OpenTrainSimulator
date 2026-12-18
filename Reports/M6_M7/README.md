# OpenTrain Simulator ｜ M6 造形・M7 性能比較・M8 国会図書館調査 報告

2026年12月19日（JST）。ブランチは `ue427/m5-migration`（前回報告 [M5 Acceptance02](../M5/Acceptance02/README.md) の継続）。実機は macOS 26.7.4（Intel Core i7-1068NG7 / Intel Iris Plus Graphics / 16 GiB RAM）、エンジンは **UE 4.27.2**（CL 18319896）、実行モデル設定は Gemini 4 Neon（High）。

---

## 1. ゲート・OS／RHI 別の現在判定

| 対象 | M5 移行・起動 | M6 造形・画質 | M7 6 駅・性能 | M8 全線・時刻表 | M9 最終確認 |
|---|---|---|---|---|---|
| **macOS x86_64 Metal** | **合格** | **証拠不足**（独自 PBR 49 アセット・12 条件・4 画質・個別設定 UI・1 m 基準検証実装済み／Engine 同梱 9 件の権利審査および Forward 用内向きスカイドーム未完） | **証拠不足**（330 タイル全割当・500 m プール化・60 km 6 駅 1 周完走・Forward/Deferred 別 Cook 比較完了／3 周連続 `compare_laps.py` 合格と Forward 60 km 完走が未達） | **証拠不足**（C++ 全 7 便 39 停車確認済み／国会図書館調査で原本誌面は公開外を確認し 3 便 `pending` 維持） | **未実施**（PBR 49 アセット追加後の Shipping 容量 263.87 MB 実測済み） |
| **Windows x64 D3D11** | 環境待ち | 環境待ち | 環境待ち | 環境待ち | 環境待ち |
| **Windows x64 D3D12** | 環境待ち | 環境待ち | 環境待ち | 環境待ち | 環境待ち |

---

## 2. M6 独自 PBR アセット・造形・画質設定・台帳

1. **100% 独自生成 PBR アセット（計 49 `.uasset`、`Content/OT/`）**
   - [generate_pbr_textures.py](../../Tools/GenerateAssets/generate_pbr_textures.py)（標準ライブラリのみ・決定的生成）と UE 4.27.2 エディタコマンドレット [OTGenerateAssetsCommandlet.cpp](../../Source/OTGame/Private/OTGenerateAssetsCommandlet.cpp)（`#if WITH_EDITOR`）により以下を生成。
   - **PBR 親マテリアル 1 種**：`Content/OT/Materials/M_OT_PBR_Master.uasset`（`BaseColorTex`・`NormalTex`・`ORMTex`［R=AO / G=Roughness / B=Metallic］・`Tint`・`Wetness`［雨天濡れ・粗さ下限 0.18 クランプで鏡面化防止］・`EmissiveColor/Strength`・`bUsedWithInstancedStaticMeshes=true`）。
   - **PBR テクスチャ 36 枚（12 系統 × BC／Normal／ORM）**：`Ballast`、`SteelRail`、`WoodSleeper`、`StainlessBody`、`PaintedBody`、`Concrete`、`TactileYellow`、`BuildingFacade`、`TunnelLining`、`RoofCorrugated`、`TerrainGrass`、`CabPanel`（720p で視認可能なアナログ速度計・圧力計・ATC インジケータ盤）。BaseColor は sRGB、Normal は `TC_Normalmap` リニア、ORM は `TC_Masks` リニアとして設定。
   - **独自 StaticMesh 12 種**：`SM_OT_BallastBed`（台形砕石道床）、`SM_OT_RailProfile`（I 型断面レール）、`SM_OT_Sleeper`（面取り枕木）、`SM_OT_TunnelArch`（12 分割馬蹄形アーチトンネル）、`SM_OT_StationCanopy`（V 字ホーム屋根）、`SM_OT_HousePitched`（切妻住宅）、`SM_OT_HillRidge`（山岳稜線）、`SM_OT_TreeCrown`（多段樹木）、`SM_OT_Bogie`（円筒車輪付き台車）、`SM_OT_CarNose_E217`（E217 系斜め前頭部）、`SM_OT_CabConsole`（傾斜計器盤付き運転台）、`SM_OT_Calibration1m`（100 cm 基準立方体）。
2. **全 330 タイルの景観割当**
   - [yokosuka_sobu_network.json](../../Data/Routes/yokosuka_sobu_network.json) の残り 306 タイルすべてに辺・区画別の `assetId` を割り当て、`Tests/Routes/check_tiles.py` で **330 unique tiles / 30 edges / 7 paths / 330 logical asset references**（短区間共通 24 タイル ID 保持）を確認。`OTWorld` が経路の `(edgeId, tileIndex)` から `assetId` を直接参照し、トンネル・都市高層（横浜・東京）・郊外住宅・丘陵を切り替える。
3. **個別画質設定 UI と 12 条件**
   - `O` キーで個別画質設定パネル（プリセット Low/Medium/High/Ultra・描画距離・動的影・AA・テクスチャ品質・内部解像度・雨粒・植生・VSync・上限 FPS の適用／保存／初期化）を実装。
   - 朝昼夕夜×晴曇雨の 12 条件（雨天 `Wetness=0.85`、夕夜間 `Emissive` 強調）および `m6gallery`（113／E217／E235-1000 前方斜め、1 m 基準立方体付き側面、113＋E217 混結編成、720p 運転台計器盤）を Shipping 実機で撮影・目視確認した（生出力: `Saved/NeonM6-20261219-013434-m6gallery`、`Saved/NeonM6-20261219-013434-weather12`）。
4. **素材台帳（`docs/asset_ledger.csv`）**
   - 自作 49 点すべてを `status=approved`・`logo_check=passed`・SHA-256 付きで登録（計 59 行、`check_assets.py --inventory-only` 問題 0 件）。UE 4.27.2 同梱 Engine 素材 9 件は `pending` を維持している。

---

## 3. M7 実機計測：6 駅 60 km ベンチマークおよび Forward vs Deferred 比較

### A. Deferred Shipping による 6 駅 60 km 等倍実時間ベンチマーク（1 周目）

対象便: `svc_narita_airport_e217`（seed 101、E217 系 11 両、1280×720、昼晴、Low、運転席、久里浜 60 秒準備後に発車、PNG 収録分離）。出力先: `Saved/NeonM7-20261219-023633-bench6-lap1-clean`（`Tests/Benchmark/summarize.py` で集計）。

- **全体成績（実提示 81,416 フレーム、欠落 0、2,253.6 秒、時刻異常 0）**：
  - 平均 **37.122 fps** / 1% Low **22.167 fps** / p95 **33.590 ms** / p99 **36.585 ms** / max 318.565 ms（100 ms 超 17 回）
  - 500 m タイルプール入替：123 回、**最大入替時間 0.43 ms**
  - 描画コール 129 / ポリゴン 245,124 / ピーク物理メモリ **466.56 MiB**（4 GiB 予算内）
- **指定 6 駅別（前後 500 m）**：

| 駅（距離） | 平均 fps | 1% Low fps | p95 ms | p99 ms | max ms | 100 ms 超 |
|---|---:|---:|---:|---:|---:|---:|
| 久里浜（0 m） | 39.80 | 27.69 | 31.53 | 34.35 | 43.62 | 0 |
| 田浦（7,000 m） | 36.62 | 19.72 | 33.98 | 37.77 | 99.80 | 0 |
| 逗子（12,000 m） | 38.03 | 23.84 | 32.51 | 34.87 | 91.22 | 0 |
| 横浜（25,500 m） | 37.24 | 24.84 | 33.32 | 35.96 | 77.65 | 0 |
| 東京（38,500 m） | 36.40 | 23.17 | 33.99 | 36.36 | 85.66 | 0 |
| 千葉（60,000 m） | 37.96 | 23.27 | 33.02 | 36.38 | 70.44 | 0 |

- **500 m 境界（前後 2 秒）**：119 境界を実測（60,000 m は停止位置 59,998.94 m のため未通過欠測）、最悪 p95 36.84 ms。全 5 停車駅（田浦・逗子・横浜・東京・千葉）の停止誤差はいずれも -1.06 m（±2 m 基準内）。

### B. Forward vs Deferred 別 Cook 実測比較（1280×720、Metal、同一 49 PBR アセット）

`r.ForwardShading=True` で別 Cook・Shipping Stage（`Ship-Forward2-20261219-040048`）を実施し、Deferred（`Ship-Deferred-20261219-023633`）と実測比較した。

| 比較条件 | 方式 | 実提示 | 平均 fps | 1% Low fps | p95 ms | p99 ms | Draw / Tris | ピーク RSS | 展開後論理容量 |
|---|---|---:|---:|---:|---:|---:|---|---:|---:|
| `m6gallery`（同一 150 フレーム・6 枚撮影） | Deferred | 150 | 35.302 | — | 47.454 | — | 147 / 253,224 | 320.35 MiB | 263.87 MB |
| `m6gallery`（同一 150 フレーム・6 枚撮影） | **Forward** | 150 | **45.865** (+29.9%) | — | **28.745** (-39.4%) | — | 132 / 252,319 | 326.08 MiB | 270.95 MB |
| 0〜12 km 久里浜→逗子（実時間） | Deferred（60 km 走行の 0〜12 km 区間） | 21,610 | 38.056 | 23.042 | 32.803 | 35.663 | 129 / 245,124 | 466.56 MiB | 263.87 MB |
| 0〜12 km 久里浜→逗子（実時間） | **Forward**（12 km 短区間完走） | 38,336 | **53.587** (+40.8%) | **26.907** | **26.629** (-6.17 ms) | **29.753** | 112 / 247,621 | 353.86 MiB | 270.95 MB |

**比較から得られた設計知見**:
- **性能面**：Intel Iris Plus（共有メモリ帯域の狭い iGPU）では Forward Shading が G-Buffer 帯域を削減し、平均 **53.59 fps（+40.8%）**・p95 **26.63 ms**・p99 **29.75 ms** と M7 基準（p95 ≤ 33.3 ms、p99 ≤ 50 ms）を余裕で満たす。
- **描画面の課題**：Forward Shading では `ExponentialHeightFog` が無限遠の空を描画しないため、背景の空が黒く表示された（負スケール球では UE4 が自動で裏面カリングを反転するため未解消）。次工程で内向き法線の専用スカイドーム StaticMesh を追加した上で、Forward 60 km×3 周（`compare_laps.py`）を実施すれば、画質と M7 性能（p95 ≤ 33.3 ms）の両立が見込める。現時点の `Config/DefaultEngine.ini` は空が正常描画される Deferred（`r.ForwardShading=False`）に戻してある。
- **ホスト保護停止記録**：Forward 60 km 計測試行（`Saved/NeonM7-20261219-040309-bench6-forward-lap1`）は 17 分 50 秒時点で `CPU_Speed_Limit = 43` の 10 秒継続により `mac_guard.py` が安全停止した（熱状態 fair・メモリ圧迫通常・RSS 348 MiB）。Deferred 12 km 単独再計測（`Saved/NeonM7-20261219-042151-cmp12k-deferred`）は田浦撮影時の >0.5 秒スパイクによる一時停止で上限到達したため、`slice` モードにも時刻異常復帰処理を追加した。

---

## 4. M8 過去行先の国立国会図書館アーカイブ調査結果

国立国会図書館デジタルコレクション（`dl.ndl.go.jp`）、国立国会図書館サーチ（`ndlsearch.ndl.go.jp`）、リサーチ・ナビ、および NDL WARP（`warp.da.ndl.go.jp`）を調査した。

1. **所蔵・請求記号の確認**：
   - **『JR時刻表』**（交通新聞社、1988 年 5 月〜）：国立国会図書館請求記号 **`Z5-345`**
   - **『JTB時刻表』**（JTBパブリッシング、1988 年 11 月〜）／**『交通公社の時刻表』**（1948 年 3 月〜1988 年 10 月）：請求記号 **`Z5-351`**
2. **オンライン公開可否**：
   - 対象年代（1998・2004・2015・2020 年）の市販時刻表は著作権保護期間内のため、**ログイン不要のインターネット公開では本文・誌面が公開されておらず、エージェントから直接該当欄を閲覧・照合することは不可**。
   - NDL WARP でも 1998・2004 年の時刻表誌面ページ自体は取得できなかった。
3. **利用者による原本照合の正規経路**：
   - 日本国内に住民登録があり国立国会図書館の個人利用者登録（本登録）を行っていれば、**「個人向けデジタル化資料送信サービス（個人送信）」**（デジタルコレクションで「送信サービスで閲覧可能」フィルタを指定）または公共・大学図書館の **「図書館向けデジタル化資料送信サービス（図書館送信）」**、あるいは来館閲覧・遠隔複写によって該当号の誌面を照合できる。
   - 優先照合対象号：勝浦（1998 年 11・12 月号）、大原（2004 年 9・10 月号）、館山（2015 年 3・4 月号、2020 年 12 月・2021 年 3 月号）。
4. **M8 台帳の扱い**：
   - M8 必須条件に従い、未照合のまま列車番号・ページ・時刻を生成せず、[docs/timetable_sources.csv](../../docs/timetable_sources.csv) の 3 便は引き続き **`pending`** を厳格維持する（`check_timetable.py --m8` は終了値 1）。

---

## 5. 最終回帰・ビルド検証（本報告時点）

- **C++17 / C++20 独立ビルド（BVE ON / OFF、4 構成すべて終了値 0）**：出力 `Saved/NeonM7-20261219-045310-cpp-final`
  - `cpp17-on` / `cpp20-on`：既存 5 スイート **221 件**（データ 61・物理/イベント 54・HUD 58・経路 18・BVE 30）＋ 追加 **59 件**（7 方面・リプレイ 7・RunSession 17・BVE 上限 22・木更津分割 13）＝ 計 **280 件** 全合格。
  - `cpp17-off` / `cpp20-off`：既存 **191 件** ＋ 追加 **37 件** ＝ 計 **228 件** 全合格。
- **Python 契約・集計テスト**：`check_tiles.py`（330 タイル・30 辺・7 経路・330 参照）、`test_timetable.py`（5/5）、`check_timetable.py`（構造正常、`--m8` は 3 件 `pending` により終了値 1）、`test_summary.py`（4/4）、`test_compare_laps.py`（3/3）、`test_inventory.py`（3/3）、`test_verify_smoke.py`（5/5）、`check_assets.py --inventory-only`（問題 0 件）。
- **UE 4.27.2 Mac Game 最終ビルド確認**：`Saved/NeonM7-20261219-045709-build-verify`（`OpenTrainSimulator` Mac Development、`bve=ON`、Apple clang 21.0.0、終了値 0）。

