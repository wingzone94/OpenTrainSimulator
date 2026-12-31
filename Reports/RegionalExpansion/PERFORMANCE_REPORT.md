# 容量・描画性能

Intel Core i7-1068NG7、Intel Iris Plus Graphics、16 GiB、Metal 3、macOS 26.7.5 上で生成。UE 4.27.2、Xcode 26.6、Blender 4.5.17 LTS。Apple Silicon、Windows 10/11、Windows GPU は未実測。Windows Server 2022 のCIは経路計算のみで描画値を含まない。

|配布容量|上限（十進GB）|扱い|
|---|---:|---|
|広域版の展開後|16（推奨12）|比較対象はRC3更新版7と今回のパッケージ|
|関西本線・大糸線|各8|専用量未配賦|
|高山本線・旧北陸本線|各10|専用量未配賦|
|ほくほく線・京葉線・武蔵野線・その他標準|各5|専用量未配賦|

編成・標識・地物は共通の Content/OT と既存のメッシュ参照を利用。ゲーム側の試走線形は共通C++データ。地域別専用Pakを複製していない。ソースFBX・生成シーン・調査資料・動画は配布上限の集計に混入させない。ファイルの帰属が不明な状態で配布容量を路線数で割らない。

## 未計測の扱い

実時間の走行、停止中の同一視点サンプル、倍速動画作成を別に扱う。監視のために負荷制限を掛けた走行や撮影のフレーム間隔からFPSを推定しない。昼夜・降雨、対向、近遠で中央値・95パーセンタイル、ドロー、GPU、三角形、RSS、LOD切替を比較する。UEの primitives は三角形専用の値と確認できるまで区別する。

## FSR 2.2

[AMDのUE向け手順](https://gpuopen.com/learn/ue-fsr2/) はUE4.27を扱い、静的オブジェクトのWorld Position Offset使用時には速度出力用パッチを案内している。[FSR 2](https://gpuopen.com/fidelityfx-superresolution-2/) のネイティブ経路はD3D12/Vulkan。Windowsでは互換版プラグインの入手とバージョン固定、描画解像度・モーションベクトル・露出、窓ガラスや雨の反応マスクを別ブランチで確認する。[コアのMIT許諾](https://github.com/GPUOpen-Effects/FidelityFX-FSR2/blob/master/LICENSE.txt) の通知を保持し、UEプラグインの同梱物と適用パッチの条件を別途確認する。Metalの対応と効果は未確認。現状は採用保留で、エンジン改変、DLSS導入、FPS向上の認定はいずれも行っていない。
