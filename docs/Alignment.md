# 横須賀線の車窓と大船進入

## 実装済みの区間

久里浜から大船までの車窓は、運転台から見た駅、曲線、トンネル、踏切の順序を参照し、試作ダイヤの距離に合わせて手で調整した。[逗子〜大船の前面展望](https://www.youtube.com/watch?v=vhQFjAn7P-0) のうち、鎌倉駅の屋根と踏切、北鎌倉駅の細いホーム、その先の留置線と高架、終点の左カーブが照合点。映像や音声は収録しない。

大船手前の坂は `OfunaProfile.h` に集約。ゲームの久里浜起点18,720〜19,120 mに最大33‰の下りを設けた。両端の80 mで勾配を連続的に変化させた。実測縦断面は未取得で、距離・勾配・高さはいずれも試作値。軌道、沿線、車体、カメラに同じ標高を適用する。両台車の高さから車体の傾きを求め、編成の各車にかかる重力の前後成分を集計する。元の試作路線や外部インポートに無条件で適用しない。

## 方位を照合するための任意のツール

[国土交通省・国土数値情報 鉄道データ 2025年](https://nlftp.mlit.go.jp/ksj/gml/datalist/KsjTmplt-N02-2025.html) を使用する。取得した版の出典と [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) の表示を派生ファイルに残す。元データも派生データもビルド、パッケージ、実行には不要。

```sh
python3 -B Tools/Routes/generate_alignment.py Saved/N02-25_GML.zip Saved/local-directions.json
python3 -B Tools/Routes/generate_alignment.py Saved/N02-25_GML.zip Saved/network-directions.json --route yokosuka_sobu_network
```

入力の版を検査してJR東日本の対象路線を抽出し、駅を通る連続した折れ線を探索する。各線分の方位を求め、ゲームの通過案内と駅間距離に合わせて距離軸を換算する。未加工の線分方位をそのまま実機のカメラに入れると、分岐部で向きが急変する場合がある。出力は方位の照合用としてのみ使う。高低差、曲線半径、番線、配線や全線の風景が確定したことにはならない。

## 大船進入の計測

```sh
python3 Tests/Probe/run_drive_mac.py Saved/App descent Saved/Down --arg=-OTCompact --arg=-OTScale=75 --arg=-OTWarmupSec=10
python3 -B Tests/Benchmark/descent.py Saved/Down --cpus 8 --out Saved/down.json
```

無音のMac Shipping版で開始位置まで60 Hzの自動運転を進め、ウォームアップ後は壁時計で走行させる。エンジン経過時間、GPU処理時間、Metal表示時刻、温度・CPU速度制限・メモリ圧迫を分離する。描画更新の欠落、途中停止、実表示時刻の欠落、コールバックのみの記録がある場合は画面上のFPSを確定しない。表示時刻が揃った場合だけ、坂の区間の平均60 fps以上かつp95が16.67 ms以内かを診断する。M7の全線合格を示す試験ではない。
