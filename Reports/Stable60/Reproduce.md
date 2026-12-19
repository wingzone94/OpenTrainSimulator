# 再現手順

UE 4.27.2 CL 18319896 / Blender 4.5.17 LTS。非公開の個人用作業コピーで実行する。駅番号画像、乗換用画像、フォントと出典は既存のローカルパックを使用し、Gitから除外した。素材台帳はハッシュと審査状況を区別する。変更した形状、配色、音程は独自設計の作例。

## 素材

Blenderの全体原本と選択したFBXを書き出す。警笛は44100 Hzの整数周期の2音と倍音を合成。単独取り込みでは専用の新規作業コピーを使い、Art/Stagingに他のWAVを置かない。既存のEngineやSDKに変更は不要。

```sh
parts=R113_Front,RE217_Front,RE235_Front,Cab113,CabE217,CabE235,LandShelter,LandOffice,LandApart
python3 Tools/RailArt/pipeline_mac.py build Saved/Fleet --parts 113 E217 E235 cabs route --filter "$parts"
python3 Tests/Probe/build_mac.py --out-dir Saved/Editor
python3 Tools/RailArt/pipeline_mac.py import Saved/Import --filter "$parts" --coat
python3 Tools/RailArt/horn.py
python3 Tools/RailArt/pipeline_mac.py import Saved/Audio --sounds
python3 Tools/RailArt/inventory.py
python3 Tests/Packaging/check_assets.py --inventory-only --ue-root '/Users/Shared/Epic Games/UE_4.27'
```

## Mac Shipping

各コマンドは空き領域とCPU速度上限、メモリ圧迫を確認してから1本ずつ実行する。出力先は毎回別にする。保護停止時は後続の試験を行わない。ForwardとDeferredの比較では別の作業コピーでDefaultEngine.iniのr.ForwardShadingを切り替えて、それぞれでCookとStageを行う。実行時の設定変更だけでは比較できない。

```sh
python3 Tests/Probe/build_mac.py --game --config Shipping --out-dir Saved/Game
python3 Tests/Probe/cook_package_mac.py --mode cook --config Shipping --out-dir Saved/Cook
python3 Tests/Probe/cook_package_mac.py --mode stage --config Shipping --out-dir Saved/Stage --archive-dir Saved/Mac
python3 Tests/Probe/run_drive_mac.py Saved/Mac controls Saved/Controls
python3 Tests/Probe/verify_controls.py Saved/Controls
python3 Tests/Probe/run_drive_mac.py Saved/Mac benchshort Saved/Short --arg=-OTPreset=0 --arg=-OTScale=100 --arg=-OTWarmupSec=6 --arg=-OTMeasureSec=12 --arg=-OTCompact
python3 Tests/Benchmark/stable60.py Saved/Short
```

controlsは最初にP1・P2・P1・中立・B1・中立と操作する。次に自動運転の固定ステップで逗子まで進め、連結案内で手動に戻す。Space、右、Enter、パッド決定で連結が起きないこと、↑でP1、↓で中立、惰行で接触して15両化することを検査する。連結中は1更新につき固定4ステップ進める。スクリプト入力による機能確認のため、実キーボードの遅延や音の聴感、性能の評価に使わない。

benchshortは短時間の診断用。bench12は逗子、bench6は千葉まで。長距離では実走行に合わせて--timeoutを指定する。OTRouteは1〜7、OTViewは運転席0・車外1・客室2、OTTimeは朝0から夜3、OTWeatherは晴れ0から雨2。OTCeiling=60は上限あり、OTScale=75は縮小描画の診断用。動的解像度を追加していない。scaleはCVarの値で、GPU内部の実ピクセル計測ではない。

実表示はMTLDrawable.presentedTimeから得た正の時刻のみ。1% Lowは遅い順に切り上げ1%を抽出し平均間隔の逆数。描画統計はエンジンの診断値で、GT・RT・GPU時間は同時進行し得る。メモリは4 Hz、ホストは約1 Hz。起動、同期撮影、時刻欠損、実表示とシミュレーションを区別する。stable60の判定は時間予算に限定し、33.3 ms超は別集計する。長時間の安定性や入力応答、画質、容量は個別に確認する。

weather12とm6galleryは静止画専用。ridefilmは運転シミュレーションを1枚あたり3ティックずつ進めた96枚の連番を出力する。20 fpsで再生するとゲーム内時間に一致する。実時間での画面収録、実提示fpsの証拠として扱わない。
