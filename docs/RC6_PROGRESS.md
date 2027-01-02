# RC6 進捗

指示書：[RC6.md](RC6.md)。再開時は、この文書と `git log` を照合して「次の作業」から続ける。

## 現在地（2027-01-02）

- 段階0の着手前。**Mac の作業ツリーに未コミットの変更があり、停止中。**
- 改修済みの枠：0/275。車両の形状、材質、`VEHICLE_STATUS.csv` は変更していない。

| 準備 | 状態 |
|---|---|
| 1. 未コミットの変更 | **Mac の RC5 作業ツリーに11件ある**（下記）。触っていない。文書と CI の変更はクラウドのクローンで行った |
| 2. AGENTS.md | リポジトリにない。RC6.md は全文を読んだ |
| 3. 進捗ファイル | この文書を作成 |
| 4. 「現状」の照合 | 実施。RC6.md を訂正 |
| 5. UE 4.27.2、Blender、Metal | **Mac では未確認**（下記） |
| 6. CI | `rc4.yml` の push 対象に `feature/rc6-fleet-quality` を追加 |

`feature/rc5-scenery-fleet` の先端は `628db8a` で、RC6 の分岐元と同じ。取り込む差分はない。

## 実行環境

- この回は Linux のクラウド環境で作業した。Mac の UE、Blender、Metal を起動する手段がなく、撮影と性能計測は未実施。
- Mac には `/Users/Shared/Epic Games/UE_4.27` と `/Applications/Blender.app` のフォルダがある。版と動作は見ていない。
- クラウドでは bpy 4.5.3 で `RSO_B3C353_End` の3段の FBX を書き出せた。保存済みの L0 とはハッシュが違う。形状の差は比べていない。
- RC5 の Editor ビルドは何度か保護停止した後、2027-01-01 21時台に `131bbbb` で成功した。Mac に残る OTGame モジュールの SHA-256 は[記録](../Reports/RegionalExpansion/Sunrise285/README.md)と一致する。現在のソースより古いので、RC6 では再ビルドが必要。
- 最後の再取込は 2027-01-01 23:52 に保護停止した。同じ所で止まる可能性がある。

## Mac の未コミットの変更（2027-01-02、読み取りだけで確認）

作業ツリー `ots-mac-20261231-224122`、ブランチ `feature/rc5-scenery-fleet`、HEAD `628db8a`。

- 変更9件：`SM_OT_RSO_B3W285_` の Desk、End、Idle、Leaf、LeafEnd、Mid、Pan、Rear と `docs/asset_ledger.csv`。
- 未追跡2件：同じく Deluxe、Nobi。
- 中身は 2027-01-01 21:38 に成功した285系の取込結果と、その台帳の更新。
- その後に FBX が変わり、10部品のうち Desk 以外の9部品は現在の FBX より古い。このままコミットしても285系の再取込は終わらない。
- 残る84部品は取り込まれていない。RC5 の再取込待ちは、Desk を除く93部品。
- 隣の古い作業ツリー（`ue427/beta6-models-and-driving`）にも変更が176件ある。RC6 では使わない。

## 「現状」の照合結果

| 元の記述 | ソースでの確認 | 根拠 |
|---|---|---|
| 汚れや雨だれを場所ごとに描けない | 経路Aは位置から計算済み。経路Bにはない | `railway_soil.hlsl`、`OTGenerateAssetsCommandlet.cpp` |
| 経路Bの表面は各1値だけ | 塗装用・ステンレス用の共通画像も使う | `OdakyuMesh.inl` |
| 実行時に `ProbeLight` が変わる | `RSO_`・`R521_` の車体はトンネルの減光だけ。時刻と天候は届かない | `FleetView.cpp` の `SetEnvironment`、`BranchTraffic.inl` |
| E が0点の28枠は経路B中心（要確認） | 経路B 23、E233系5000番台 4、521系 1 | `quality_consists.cpp` の出力と台帳 |
| 取込側は UV0 だけを前提（要確認） | 書き出しは UV0 のみ。取込は UV0 の有無だけを検査 | `mesh.py`、`ReadFbxLod` |
| 反射画像は昼の1枚、差し替えなし | 正しい | `T_OT_Fleet_Refl`、`Environment` の参照箇所 |
| 粗さの下限 0.21（金属 0.32）、ぼかし `rough*6` | 正しい | `OTGenerateAssetsCommandlet.cpp` |
| 経路Aは3段、経路Bは1段 | 正しい。`Art/Regional.json` の983部品はすべて3段 | `OdakyuMesh.inl` |

- 台帳275枠のうち233枠は `quality_consists.cpp` の編成と照合した。残る42枠（横須賀線、相鉄・直通、海老名、ハピライン、誉田の分割編成など）は部品名での照合をしていない。
- 台帳にない対向用の編成は16種。経路Bは14種（京葉・武蔵野・大和路の7、北陸・大糸・関西の7）、経路Aは E233系5000番台と521系。
- 再取込待ちは94部品（12系統）。台帳の「再取込部品数」が0でも、車体が対象に入る枠が20ある。

## 代表6両（段階0の候補）

| 区分 | 枠 | 部品 | 選んだ理由 |
|---|---|---|---|
| ステンレス通勤形 | `drive-209_500` | `RSO_B3S2095` | 経路A。再取込待ちでない |
| 塗装鋼製車 | `drive-115_shonan` | `RSO_B3S115` | 経路A。塗り分けと丸みを見られる |
| 特急 | `drive-e353` | `RSO_B3C353` | 白い曲面。先に再取込が必要 |
| 気動車 | `drive-kiha11_300` | `RSO_B3D11` | 1両で軽い。先に再取込が必要 |
| 小田急3268 | `drive-odakyu3000` | `Od3000` | 経路B |
| Coastal | `drive-205_musashino` | `U205` | 経路B。ステンレスで、映り込みの有無の差を見られる |

## 試験（車両の変更前、`a831b65`）

Ubuntu 24.04、Clang 18 で実行。

- `rc4.yml` の cpp と同じ対象：40/40 合格。続く5つの Python・Node 検査も合格。
- `check_rc5.py --source-only`、`check_sunrise_fbx.cjs`：合格。
- `Tests/Probe`：36件合格。
- `Tests/Packaging`：33件中1件がエラー。`test_real_files` が Git 対象外の `Data/Fonts/Inter-Bold.ttf` を必要とするため。書体を置いた環境で再実行する。
- GCC 13.3 では `Alignment.h:381` の `Surface={}` がコンパイルエラーになる。CI の GCC 15.2 では通る。ソースは変えていない。

## 未確認事項

- 現在のソースでの UE Editor のビルド、93部品の再取込、Metal での撮影。
- RC5 のフレーム時間、三角形数、draw call、メモリ。
- 既存の車両撮影（`traffic` の `-OTFleetReview`）は1形式4視点。段階0の12構図と計測値をそろえるには追加が必要。時刻と天候の指定が効くかは未確認。
- `rc4.yml` の `odakyu`、`rc5-views`、`fleet-index`、`mac-update` は RC5 ブランチ限定のまま。RC6 で使うなら条件の変更が必要。

## 次の作業

1. 上の未コミットの変更の扱いを決めてもらう。案は、RC5 の作業ツリーをそのまま残し、RC6 用の作業ツリーを別に作ること。
2. UE 4.27.2、Blender、Metal の起動を確認する。
3. [RC5.md](RC5.md) の「Intel Mac の残工程」に従い、Editor をビルドして94部品を再取込する（別の作業ツリーでは Desk も対象）。
4. 段階0の12構図を撮影する1つのコマンドを用意し、代表6両の RC5 基準を記録する。
