# 再開台帳

Intel Mac版RC4は試走区間を含む正式リリースとして公開済み。main統合は全作業を終えた後。試走は営業列車の完全再現を保証しない。既存RC3の検査結果は合格根拠から除外する。

## 走行と資料

1. 東西線9本を別セーブで確認し、前方・左右の車窓、ホーム柵、勾配、荒川・中川と並行道路、葛西通過線、旧江戸川橋、妙典分岐、放水路、原木中山、西船橋の隣接線を各駅の停止誤差と照合する。距離・方向・天候と資料の日付を揃えて再撮影する。
2. 横須賀線・総武快速線の田浦のドアカットとトンネル、逗子分割、大船・横浜・新川崎の配線、武蔵小杉の対向と新幹線高架、品川、東京地下、錦糸町から千葉の構造を再点検する。209系900番台の当該区間からの除外は既存の TrafficPlan.h にあり、他の年代まで消さない。成田空港・鹿島神宮・君津・館山・勝浦直通も通しで検証する。
3. 藤沢の反転、開扉側、湘南新宿・相鉄JR・いずみ野・東急・小田急の対向、停車、案内を実機で確認する。案内候補の存在は全駅の網羅を意味しない。通過連絡線で自線が案内されないか、既存の同名駅との接続を精査する。
4. 京葉系統は誉田2番線の分割併合と各編成の方向幕を実機で再撮影する。むさしの号は国立支線の坑口、与野配線と逆方向を再撮影し、府中本町発着の系統も別途確認する。むさしのドリームは年代別停車駅・配色を検証する。
5. 5路線の全駅間は REGIONAL_LEGS.csv。電源区分 mixed は交直切替点の現地照合が必要。試走のダイヤ・代走・方向転換・勾配・坑口・川・橋・配線・信号場・並行路線・雪景色・駅固有の形状は未完成。特に長大トンネルの高速タイル境界、飛騨川と宮川、仁科三湖と姫川を優先。
6. 形式ごとの不足は REQUESTED_FLEET.csv、実際にゲームにある車両は VEHICLE_STATUS.csv を使用。全編成に対して写真の同一編成・時期を検証し、12視点を同一カメラ・照明で比較する。屋根・台車・床下、計器・独立運転台、客室・扉・行先、PBRとLODを確認。改悪時は直前の最良形状を戻す。検索候補を写真照合済みとしない。
7. 今回はMac Metalを優先し、Windows 10/11 x64 実機はユーザー指定により次回以降に分離する。各ゲーム本体で昼夜雨雪、近遠・対向、フレーム時間、GPU、メモリ、ドロー数、三角形数、LOD遷移を比較する。季節、HLOD、非同期ストリーミング、共有テクスチャ、長距離メモリの改善効果はこれから測定する。

## 実行手順

新しい作業ディレクトリで実行する。生成とUEと実機走行を重ねない。異常終了時は当該フォルダの exit.json、health.jsonl、console.log、drive_stop.json が存在する場合はすべて保全し、GPUリセット・熱・メモリ問題・画面停止の場合は続けて再実行しない。

```sh
out="$PWD/Saved/RC4-$(date +%Y%m%d-%H%M%S)"
cmake -S . -B "$out/core" -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/core" --parallel 2 --target test_tozai_east test_fujisawa test_regional_inventory test_expansion
ctest --test-dir "$out/core" --output-on-failure -R '^(RC4_.*|TozaiEast|TozaiJourneys)$'
"$out/core/test_expansion" short
ctest --test-dir "$out/core" --output-on-failure -R '^BranchJourneys[AB]$'
"$out/core/test_regional_inventory" > "$out/old.tsv"
"$out/core/test_regional_inventory" trials > "$out/new.tsv"
ctest --test-dir "$out/core" -V -R '^TozaiJourneys$' > "$out/tozai.log"
sed -n 's/^[0-9]*: EAST.//p' "$out/tozai.log"  > "$out/east.tsv"
python3 Tools/Routes/Regional/report.py "$out"
python3 Tools/RailArt/batch_rc4.py "$out/production"
```

最後のコマンドは分割対象を表示する。計測済みの組を除外して1組ずつ指定し、共有索引の不変部分と生成時刻を再確認する。生成後に素材台帳を更新し、変更SHAをすべて人手審査待ちとする。Macビルド・Cook・配布と撮影方法は docs/RC4.md を参照。

## 京葉線の同条件再撮影

監視停止の原因を確認し解消したあと、新規の保存先を使用する。以下は蘇我方面の例。323は10,100〜10,600 m、15 tickで `-OTClearCab` を外し、331は12,600〜13,070 m、30 tick。動画名に付ける識別子は初回が無印、景観追加版がb、樹木修正版がc。撮影済みの同名ファイルを上書きしない。

```sh
APP='/Applications/OpenTrain Simulator.app'
out="$PWD/Saved/Keiyo-$(date +%Y%m%d-%H%M%S)"
mkdir "$out"
python3 Tests/Probe/run_drive_mac.py "$APP" extension "$out/327" --utility --width=640 --height=360 --arg=-OTRoute=327 --arg=-OTLastM=29920 --arg=-OTVideoFrom=29500 --arg=-OTVideoTicks=30 --arg=-OTClearCab --arg=-OTWithoutHud --arg=-OTTime=1 --arg=-OTWeather=0 --arg=-OTSkipMeetPhotos
python3 Tests/Probe/window_video.py "$out/327" "$out/clip327c.mp4"
python3 Tools/Routes/Regional/keiyo_video.py "$out"
```

新しい検査ディレクトリに比較元のmp4と同名csvをペアで複製すると、速度・位置とシミュレーション時刻が同じ動画を比較できる。過去の候補の結果を現行アプリの合否に使わない。
