# RC5 候補の再開手順

[285系の先頭車と号車別の寝台](../Reports/RegionalExpansion/Sunrise285/README.md)。再取込時は W285_Deluxe と W285_Nobi も対象。旧コンテンツ用の診断を合格記録に使わない。

[統合状況](../Reports/RegionalExpansion/RC5_INTEGRATION.md)・[試験記録](../Reports/RegionalExpansion/TEST_RESULTS.md)

## クラウドの再現

専用ブランチ feature/rc5-scenery-fleet。RC4のタグ、配布物、旧アプリとセーブを保持する。コミットに `[cloud]` を付けると2群の全走と運行台帳を再生成する。追加で `[rc5-art]` はBlenderと12視点、`[odakyu]` は小田急の5部品を生成する。Actionsの保存期間は5日。コミットと生成物を突き合わせ、旧RC4の梱包試験を流用しない。

次はクローンのルートから実行する。初回検査と最新の `rc4-journeys` 成果物は別の場所へ展開する。保存期限後は比較用の各版を別作業ツリーでビルドし、同じテストの scenery モードから再生成できる。

```sh
set -eu
B="$PWD/Saved/check-$(date +%Y%m%d-%H%M%S)"
mkdir -p "$B/before" "$B/after"
gh run download 53101221106 -n rc4-journeys -D "$B/before"
gh run download 53103559815 -n rc4-journeys -D "$B/after"
test "$(cat "$B/before/commit.txt")" = "$(git rev-parse 29f5456)"
test "$(cat "$B/after/commit.txt")" = "$(git rev-parse 462772b)"
python3 Tests/Routes/check_keiyo_calls.py --strict --run "$B/after"
python3 Tools/Routes/Regional/report.py "$B/after"
python3 Tools/Routes/Regional/track_review.py "$B/after/track.tsv"
python3 Tools/Routes/Regional/scenery_review.py "$B/before" "$B/after"
python3 Tests/Probe/rc5_windows.py > "$B/windows.csv"
cmp "$B/windows.csv" Reports/RegionalExpansion/WINDOW_COVERAGE.csv
python3 -m unittest discover -s Tests/Probe -p 'test_*.py'
python3 -m unittest discover -s Tests/Packaging -p 'test_*.py'
python3 Tests/Packaging/check_rc5.py --source-only
node Tests/Packaging/check_sunrise_fbx.cjs
```

## Intel Mac の残工程

新規クローンでは Data/Fonts はGit対象外。既存ファイルを退避し、未配置時は `python3 Tools/RailArt/game_fonts.py "$PWD/Saved/rc5-font-cache" --fetch` で固定ハッシュと照合してから生成する。キャッシュがある場合は `--check` で既存ファイルを検査する。空ファイルでの代用は禁止。

CPU速度制限、熱・メモリ警告が解消し、実機が安定してから、実行ごとに新規の出力先を用意する。保護停止や画面の停止、GPUリセットが発生した場合はログを残し、連続再試行しない。既存Cookと未コミット変更を保護した専用の作業ツリーを使う。UEと重い検査は直列で行う。公開用の署名や配布は行わない。

始めに作業ツリーと空き容量を確認し、Editorの更新とメッシュ取込を行う。同じ93色の既存材質を使用する。今回の差分に材質の差し替えは含まれない。各工程は成功時のみ次に進む。

```sh
set -eu
git status --short --branch
df -h .
pmset -g therm
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
out="$PWD/Saved/RC5-$(date +%Y%m%d-%H%M%S)"
mkdir "$out"
git rev-parse HEAD > "$out/commit.txt"
python3 Tests/Packaging/check_rc5.py --source-only
python3 Tests/Probe/build_mac.py --timeout 3600 --utility --out-dir "$out/editor"
filters=RSO_B3W321_,RSO_B3KE5_,RSO_B3B127_,RSO_B3E127_,RSO_B3B131_,RSO_B3G313_,RSO_B3C313_,RSO_B3C373_,RSO_B3C85_,RSO_B3W285_,RSO_B3C353_,RSO_B3D11_
python3 Tools/RailArt/pipeline_mac.py import "$out/import" --mesh-only --utility --filter "$filters"
python3 Tests/Packaging/check_rc5.py --import-dir "$out/import"
python3 Tools/RailArt/inventory.py
git diff --stat
python3 Tests/Packaging/check_assets.py --inventory-only --ue-root '/Users/Shared/Epic Games/UE_4.27'
```

直列ビルドに限り上記の手順では上限を1時間に指定する（省略時15分）。温度・CPU・メモリ等の監視条件や試走時間は変わらない。時間満了でも終了記録と負荷を確認し、異常がある場合は連続再実行しない。

作業ツリー、コマンド記録から終了までのuasset更新時刻、FBX更新時刻を照合するため、同じMacの同じ作業先で直後に検査する。取込ログの94部品と各3 LOD、ファイル差分、ハッシュ、ガラス、車体幅と扉位置を照合する。素材の権利審査と配布可否は別途確認する。Cook先に旧データが残っていないことを確認してから以下を実施する。

```sh
set -eu
python3 Tests/Probe/build_mac.py --timeout 3600 --game --config Shipping --utility --out-dir "$out/game"
python3 Tests/Probe/cook_package_mac.py --mode cook --utility --config Shipping --serial-shaders --timeout 10800 --out-dir "$out/cook"
python3 Tests/Probe/cook_package_mac.py --mode stage --utility --config Shipping --uncompressed --archive-dir "$out/archive" --timeout 5000 --out-dir "$out/stage"
staged=$(find "$out/archive" -type d -name '*.app' -prune -print -quit)
test -d "$staged"
src=Tools/MacUpdate
xcrun swiftc -j 1 -target x86_64-apple-macosx12.0 "$src/Update.swift" "$src/App.swift" -o "$out/OTUpdate"
resources="/Applications/OpenTrain Simulator.app/Contents/Resources"
bash "$src/package.sh" "$staged" "$out/OTUpdate" "$resources/OpenTrainSimulator.icns" "$resources/Credits/FontLicenses" "$out/inspection"
APP="$out/inspection/OpenTrain Simulator Mac/OpenTrain Simulator.app"
test -d "$APP"
find "$APP" -type f \( -name '*.pak' -o -name '*.otm' -o -name '*-Shipping' \) -exec shasum -a 256 {} + > "$out/sha256.txt"
python3 Tests/Probe/rc5_identity.py "$APP" "$out/rc5-build.json"
python3 Tests/Probe/run_drive_mac.py "$APP" startup "$out/title" --rc5-identity "$out/rc5-build.json" --arg=-OTTitleSeconds=10
python3 Tests/Probe/title_intervals.py "$out/title"
```

旧アプリから参照するのはアイコンと書体のライセンス文書だけ。梱包中に77件の外部メッシュをソースと台帳に照合し、ローカル検査用に署名する。配布、更新用の署名や旧アプリの置換は行わない。

タイトルの表示時刻と状態を確認し、安定後に専用セーブで `python3 Tests/Probe/run_drive_mac.py "$APP" interactive "$out/first-drive" --rc5-identity "$out/rc5-build.json"` を短時間だけ実行。画面記録は方向・天候・撮影位置・時刻・ビルドSHAで管理。RC4観察の17項目、東西線9列車、綾瀬、海老名、尻手〜浜川崎、大宮、誉田、山岳路線を先に確認。前面・左右の窓、橋脚、分岐器・対向、開扉、乗換表示、車両12視点、昼夜雨、近遠、Metalの中央値とp95を記録。全路線の動画照合が必要。Windows実機は別日。容量は [ASSET_BUDGET](ASSET_BUDGET.md) に従い展開後推奨12 GB、上限16 GB。旧アプリ、Cook済みContent/OT、実測ログ、空の監査先を対応付けて実行する。

```sh
python3 Tests/Packaging/asset_budget.py --scope extended --build "before=$OLD_APP" --build "after=$APP" --candidate --cooked "$COOKED_CONTENT_OT" --run "$GUARDED_RUN" --out "$AUDIT_DIR"
```

更新ツールの梱包と署名は [MacUpdate](../Tools/MacUpdate/README.md) を参照。公開用アーカイブの展開・更新・ロールバック、権利と実機確認が残る。

## 三方向の短い動画

上のタイトル確認と手動運転後、安定時のみ実施。MacUpdateの package.sh で版情報を付けた検査用アプリを使用する。Stage直後のアプリは版情報が未設定なので、この動画検査には使えない。署名後に一度だけ rc5_identity.py で実行ファイル、Info.plist、Content/Paks、Data のSHA-256を記録する。各起動前と動画化前にファイル一覧、サイズ、種別、inode、更新・変更時刻を照合する。動画のJSONに実行ファイル、主PAK、全対象の集約SHAを残す。移動・変更後は再採取する。署名や全依存の検証は別途行う。既存アプリは入れ替えない。

例は東西線のメニュー186番、三鷹発津田沼行きのうち南砂町の先500m、昼・晴。撮影中は保護機能を有効にしたまま1本ずつ実行し、異常時は停止する。出力名を再利用しない。OTVideoTicksは60Hzの運行時刻での撮影間隔で、15なら12fps再生時に3倍速となる。

```sh
set -eu
: "${APP:?Set path to the packaged RC5 app}"
clip="$out/east186-$(date +%Y%m%d-%H%M%S)"
python3 Tests/Probe/run_drive_mac.py "$APP" extension "$clip" --rc5-identity "$out/rc5-build.json" --utility --width=640 --height=360 --arg=-OTRoute=186 --arg=-OTVideoFrom=26950 --arg=-OTLastM=27450 --arg=-OTVideoTicks=15 --arg=-OTTime=1 --arg=-OTWeather=0 --arg=-OTWithoutHud --arg=-OTSkipMeetPhotos
python3 Tests/Probe/window_video.py "$clip" "$clip.mp4" --rc5
```

FFmpegとffprobeが必要。最大2,500コマ。左・前・右の画像と時刻、列車ID、対象区間、終了記録を照合し、動画と同名のCSVとJSONに時刻、撮影距離、条件、動画SHAを保存する。位置は経路起点基準。途中始発の場合は [列車別の範囲](../Reports/RegionalExpansion/WINDOW_COVERAGE.csv) の始発位置から指定する。エンコード成功時も実景の判定は未確認。実車の前面展望、資料の撮影日、方向、天候を記録し、修正前後を同条件で比較する。収録動画はFPS測定に使わない。

### 京葉線・武蔵野線の固定編成

2027-01-01 照合。号車と描画順を分離し、固定編成の自車と対向で先頭側を入れ替える。運転中の物理車両IDは変更しない。誉田の分割・併合編成は別処理。旧型車は下記の編成例をモデルとし、同形式の全編成に通用するとは限らない。

- 京葉線は東京側が1号車。[103系ケヨ307](https://j-tetsu.online/2024/09/post-12084/) と [205系ケヨ11](https://2nd-train.net/formations/data/id/4131/) は3・6・9号車、[201系ケヨ70](https://2nd-train.net/formations/data/id/4140/) は3・5・9号車に集電装置を割り当てる。
- [武蔵野線の編成表](https://4gousya.net/jr_e/line/8112.php) と照合。府中本町側が8号車の4M4T編成を対象とする。2・6号車の集電装置を自車・対向で区別し、むさしの号を含む上下4組を検査する。
- Tests/Routes/test_regional_meets.cpp は号車ごとの集電装置と描画方向を検査する。UE上での最終的な表示は要確認。

### 誉田の中間運転台と対向列車

- 併結中の6・7号車には消灯車体を使用。前後端の灯具と通常車の側面表示を維持する。旧Content比較モードだけは既存のRearを使う。分割後の先頭・最後尾は通常のEnd・Rear。
- 生成元 bb74713 の[Blender出力](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53122157870)から消灯車体の3段階のみを追加。既存978項目は維持。通常車に消灯指定が広がらないよう生成条件を分離した。
- 京葉・武蔵野の14経路で対向車用の行先部品を路線選択時に読み込む。むさしの号の共用区間ですれ違う普通列車は府中本町・西船橋方面を表示。出会い時刻と列車設定はシミュレーション用。対向の発光・表示位置・切替は実機確認待ち。

### 321系と285系

- [321系D1編成](https://4gousya.net/jr_w/6416.php?f=D1)に合わせ、集電車を2・5・7号車に変更。米原から姫路の自車は1号車先頭、対向は7号車先頭。東海道線では各車に上昇・折畳み各1基を表現する。[副パンタ使用例](https://ntmuseum.blog.fc2.com/blog-entry-599.html)。屋根上の取付位置は推定。生成した3 LODで空調機との前後の離隔と集電部の高さを検査。UE実機での向きと架線接触は未確認。
- [285系諸元](https://iamreck.g2.xrea.com/ec285/shogen.html)に合わせて、先頭車21.67 m、中間車21.30 m、7両149.84 m。14両対向描画で使っていた20 mの原形からの長手方向の補正を7両でも適用。扉は各車片側1か所。車体に合わせた扉位置・移動量はモデル上の値。台車中心間距離は図面未照合で従来の13.8 mを計算に使用。号車固有の窓と寝台設備、車輪位置、停車時の実景は未完。

### 岡山のサンライズ連結と路線選択

ダイヤに登録済みの285系サンライズは東京→熱海（125）と姫路→岡山（129）。熱海〜姫路、岡山以西の高松・出雲市方面、上りの通し運転は未収録。北陸の架空列車と対向モデルはこの数に含めない。

タイトルの「連結ゲーム」で J または「岡山　サンライズ連結」を選択。姫路発岡山行きのダイヤ選択でも J で開始できる。岡山の既存線形を逆向きに使う独立練習で、東京行きの出雲7号車を瀬戸8号車に寄せる。↑で力行、↓で制動。初期距離8 m、制限15秒、接触時4 km/h以下。Vで視点変更、Cで運転席、結果画面のEnterで再挑戦、Escで戻る。成功後の14両での本線出発、285系専用の幌接続アニメーションと録音は未実装。連結音は既存のゲーム用効果音を共用。

路線選択時のみ先頭車の高精細LODを指定し、連結器からの距離を基準にカメラを配置する。屋根上の高さが430 cmを超える車体は水平画角を51度から56.5度に広げる。連結ボタンの有無で上下の構図を変更。高・最高設定のみ選択画面の接触陰影を有効にする。低負荷設定と運転中の自動LODを保つ。

#### Mac実機検査

以下は新しくCookしたShippingアプリの絶対パスを APP に設定し、前段の実機保護条件を満たした場合に限り1本ずつ実行。停止・警告時はログを保存し次の試験を中止する。出力先は未使用のものを指定する。

```sh
python3 Tests/Probe/run_drive_mac.py "$APP" unolink "$out/okayama-title" --utility --arg=-OTOkayama
python3 Tests/Probe/verify_drives.py "$out/okayama-title"
```

```sh
python3 Tests/Probe/run_drive_mac.py "$APP" maptest "$out/okayama-board" --utility --arg=-OTChooser --arg=-OTRoute=129 --arg=-OTTaskPractice
python3 Tests/Probe/verify_drives.py "$out/okayama-board"
```

96点は固定操作列での連結ゲームの得点。画像の実車一致度や描画性能は別に検査する。10_okayama_preview、連結直前、14両成立、復帰後の画像を確認し、前面・パンタの見切れ、行先、灯具、連結面の隙間、欠落とボタン重なりを記録する。短時間の自動操作ではFPSを評価しない。
