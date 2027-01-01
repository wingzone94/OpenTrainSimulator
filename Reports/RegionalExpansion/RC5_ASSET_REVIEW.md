# RC5 素材台帳・配布依存の再点検

[最新の追試と保護停止の記録](RC5_FOLLOWUP.md) ・ [品川の15列車](SHINAGAWA_RC5.md) ・ [路線別の形式照合](UNASSIGNED_RC5.md)

2027年1月1日 JST。基準は `feature/rc5-scenery-fleet` の **7902fd0、UE再取込前**。対象はRC5候補のソースと宣言済みファイル。取込後の変更と配布物の実査はこの記録に含めない。

**出荷判定は保留。** [台帳](../../docs/asset_ledger.csv)の8,125行にRC5の公開再配布まで明示して承認した行は見当たらない。実行時に別途指定される89ファイル中83ファイルには台帳の個別パスがない。これらは証跡・照合範囲の不足を示す数であり、実際に同梱される件数や法的な違反件数を示すものではない。[RC4の配布者確認](../../docs/RC4.md)と旧版の審査結果はRC5に転記していない。

## 1. 公開範囲と証跡

CSVから `status`、`logo_check`、`reviewer`、`reviewed_at`、`redistribution_scope` を再集計。各行は次のいずれか1区分だけに入る。

|台帳の再配布欄|行数|状態|内訳|
|---|---:|---|---|
|Pending per-file review|6,493|保留|放送・無線・自作音|
|No public redistribution|1,565|保留|m6_original 1,557、ot_geography 8|
|個人利用限定・非公開|49|承認|材質1、メッシュ12、テクスチャ36。全て2026-12-19の automated-origin-check|
|未審査|9|保留|UEのEntryマップ、BasicShapes 7件、DroidSansFallback|
|No public distribution clearance|4|保留|BranchLand、RoadCrossings、CabMap、GradeSites|
|RC4 application only. No raw tiles.|4|保留|PilotGeography、PilotBores、PilotLegs、PilotStops|
|非公開試験用・未審査|1|保留|OTWorld.cpp|
|**計**|**8,125**|**保留8,076、承認49**|承認49件の範囲は非公開|

- 審査者・審査日の空欄およびロゴ確認保留が各8,076行。権利者、ライセンス、許諾証跡の空欄が各10行。帰属表示の空欄1,524行、期限欄の空欄8,125行。重複があるため加算しない。期限欄の空欄から無期限の許諾は推定しない。
- [check_assets.py](../../Tests/Packaging/check_assets.py) の必須欄・承認・ロゴの条件式をCSV上で再計算すると8,076行が未達。`--inventory-only` ではこの条件式を実行しない。通常モードも再配布欄の文字列が空かどうかを判定するため、承認済みの非公開49件も配布用途を別に確認する。[プロジェクトの配布用Cook基準](../../docs/ASSET_BUDGET.md)に沿って、実際の収録範囲と照合する。
- **取込前の基準コミットにある同梱説明の版違い。** [credits.html](../../Tools/RailArt/credits.html) 16–17、47–48行にRC4、公開プレリリース、配布者が当該版の公開許諾を確認済みとの記載が残る。[credits.py](../../Tools/RailArt/credits.py) が差し替えるのは2件の集計値だけ。[check_credits.cjs](../../Tests/Routes/check_credits.cjs) は版名と許諾対象の照合を行わない。[package.sh](../../Tools/MacUpdate/package.sh) はこのページをアプリ内外に複製する。RC5の実際の配布条件・根拠と文言をそろえ、両方の最終出力を確認する。

## 2. RC5で直接変わる素材

- [RC5_LODS.csv](RC5_LODS.csv) の243行は81メッシュの各3段階。台帳の `Content/OT/Fleet/SM_OT_{mesh}.uasset` に対応するのは80件で、全て公開再配布不可の記載。新規 `RSO_B3KE5_PanSpare` は登録・取込とも未了。既存80件も対応パスの一致だけで新しいFBXの反映を保証できない。取込時の実行記録、LOD数、パッケージ更新時刻、出力SHA、材質・テクスチャ依存を確認する。[check_rc5.py](../../Tests/Packaging/check_rc5.py) の `--source-only` は取込確認を省略する。
- [小田急3268Fの5部品](RC5_ODAKYU.json) は今回実ファイルのSHA-256を計算し、全5件で台帳と after に一致。before と異なるのは End、Rear、Mid、Pan の4件。Leaf は同一。5件とも `No public redistribution`、審査保留。車体形状の変更履歴・生成元と、非圧縮の単体ファイルをアプリに同梱する範囲を照合する。
- [inventory.py](../../Tools/RailArt/inventory.py) 24–58行と末尾の更新処理では、同じSHAの行を通常維持し、新規行を非公開・審査保留で追加する。Pilot系の設定文字列はRC4限定。取込後の台帳再生成で審査範囲がRC5へ自動更新されることはない。

## 3. 放送・地理・書体の確認

- [放送原稿](../../docs/Announcements/script.csv) 5,490件と[無線原稿](../../docs/Announcements/radio.csv) 991件を、台帳の音声名から `S_OT_` を除いたキーで照合。原稿側6,481件の台帳欠落は0件。台帳側の放送5,502件には原稿不明12件がある。`S_OT_SayF_` と `S_OT_SayM_` の各6件で、末尾は `End_cc_otsuki`、`Hail_mm`、`Train_JobanOdawara`、`Train_JobanTama`、`Train_Otsuki`、`Train_TokyoRapid`。原稿履歴、話者、現在の参照元、Cook混入を追跡する。
- 話者記録は fumifumi 2,740、morioki 2,722、yukyu 976、阿井田 茂39、計6,477。ほか自作音4、上記不明12。無線分は[台帳生成器](../../Tools/RailArt/inventory.py)が役名コードから付与する。[音声制作記録](../../docs/Revision2/Voice.md) は個人利用と記し、掲載本数も現行原稿と異なる。出力音声ごとに使用モデル・生成時の規約版、配布形態、帰属、実際の収録波形との対応を再確認する。ファイル名の一致だけでは話者と音源の来歴は確定できない。
- 地理16件のうち15件のソース `.inl` のSHAは実ファイルに一致。残りの CabMap.bin は存在のみ確認。上記RC4限定の4件には国土数値情報N02-25と地理院標高の加工範囲を、地図と建物にはOSM、国土地理院、PLATEAU等の出典別の加工・帰属記録を確認する。[BranchTerrain.h](../../Source/OTGame/Private/Drive/BranchTerrain.h) の直接・間接includeを追うと、独立した `source_uri` がない地理ファイルも10件ある。直接は Shinetsu、Sotokyu、Tokaido、Local、Kosei、Johoku、Fujisawa、City の各 Geography.inl。間接は BranchGeography.inl 内の UnoUp、AsamaUp の各 Geography.inl。親のテキストハッシュに子ファイルの内容は含まれない。
- 書体関連の条件が台帳にある駅名等のテクスチャ42件とSobuBoards 1件を確認。配布するフォント本体、看板への描画、配布物のライセンス文書を分けて確認する。Mac梱包は Data/Fonts のOFL文書3件と、外部指定の BIZUDGothic-OFL.txt、NotoSansCJK-OFL.txt の計5件を複製する手順。外部指定2件の現物・版は未確認。

## 4. 依存の取りこぼし

[OTGame.Build.cs](../../Source/OTGame/OTGame.Build.cs) 28–40行の RuntimeDependencies を展開した。全89ファイルの存在を確認した。以下の台帳外83件は明示パスの比較で、8,125行の内訳とは別集計。

|種別|宣言数|台帳一致|台帳外|確認対象|
|---|---:|---:|---:|---|
|NonUFS 小田急|5|5|0|小田急5部品の実体とStage後の一致|
|NonUFS Coastal|72|0|72|ワイルドカードで23,221,512バイト。車体・扉・表示板と派生元、余分なファイルの混入|
|UFS ルートJSON|3|0|3|Slice 1件と Routes 2件の由来とパッケージ内の実体|
|UFS 地図|1|1|0|Data/Routes/CabMap.bin の加工元・帰属・実体|
|UFS 振動|1|0|1|Data/Haptics/PadBank.bin の生成・変換元|
|UFS 書体|7|0|7|Inter 2、NotoSansJP 2、OFL文書3|
|**計**|**89**|**6**|**83**| |

- [梱包設定](../../Config/DefaultGame.ini) は Entry、BasicShapes、Game/OT を対象にし、Game/OT/Validation を除外。Content/OT の `.uasset` は8,094パスで台帳との双方の差は0。内訳は音声6,739、車両等1,241、テクスチャ91、メッシュ12、材質11。UE側の台帳9件は実体SHA一致。これはCook済み依存の全数確認ではない。
- asset_id、source_uri に各重複0件、SHA欄の形式不正0件。parent_ids 記入は14行15参照のみで、未解決IDは0。承認49件中13件の親は未審査の OTWorld.cpp。未記入8,111行を「依存なし」とは扱えない。材質・音声・フォント・実行時に名前解決する車体と表示板を、実際のCook、Pak一覧、Stage、実行時の未解決ログで突合する。
- Macの梱包スクリプトが個別に比較するOTMは小田急5件。Coastal 72件と、Stage後に追加される更新ヘルパー、アイコン、説明・帰属文書、UEやOS側の同梱ライブラリは梱包後に別途照合する。OTBveの有効化設定とパッケージ実体を確認し、利用者が別途読み込む素材の同梱を推定しない。

## 5. 取込後に残る検査

1. [RC5手順](../../docs/RC5.md) に沿って候補を別出力へ取り込み、81部品のログ、LOD、新規ファイルと差し替え分のSHAを突合する。再生成する台帳の差をこの基準と比較し、変更分に前回の審査を引き継がない。
2. 台帳だけの照合と、全候補の許諾対象・ロゴ・帰属・期限・改変・再配布形態の記録を分離する。出力物と審査記録の対応を確定し、上記の未特定12音声、台帳外の明示依存83件、地理10件を解消または実際の非収録を確認する。
3. 新規のShipping・Cook・Stageから最終アーカイブまで、実行ファイル、Pakの収録パス、非Pakファイル、外付けクレジットを追跡する。対象OS別に未解決依存と除外の根拠を残す。

この点検は読み取り専用の集計と限定的なハッシュ確認。比較した実体は小田急5、UE 9、地理15、OTWorld.cpp 1の計30件。全資産の再ハッシュ、ビルド、Cook、実機調査、外部への照会、法的な可否判定は行っていない。

|取込前の照合基準|SHA-256|
|---|---|
|docs/asset_ledger.csv|`be4451895d8d1b8c5eac3fbd44edf49a956ae7693ebfceaef842acdd55df225c`|
|Reports/RegionalExpansion/RC5_LODS.csv|`7c098ff2914b6039d7f7ce501b68e271a2549c847e823fa4d223f17e148b1b8a`|
|Reports/RegionalExpansion/RC5_ODAKYU.json|`796ae6a12722e2224062138981969578f4b43e0fb3bb6769625ece956d05cfac`|
|Source/OTGame/OTGame.Build.cs|`e6d975cc358b2cb32f59e825ef18b2c4198674b20755b77187ab7619ed0da786`|
|Tools/RailArt/credits.html|`5deb202115cb280dd50d51b467e835ac50e12a6a5bd5342aa817e2246dbf856a`|


## 追記　取込前のクレジット修正

上記の基準コミットの確認後、クレジットのテンプレートと集計・検査処理を修正した。RC5 ローカル検査版と表示し、素材審査の継続と公開許諾の判断保留を明記した。表示する登録数、審査保留、承認、承認のうち個人利用限定・非公開の件数とSHA-256は、集計時の台帳から算出する。上表の credits.html のSHAは修正前の値。

ファイルを出力せずメモリ内で確認した。現行の台帳では8,125件、保留8,076件、承認49件、うち非公開限定49件。検査は正常な文面を通し、旧版名、許諾確認済みとの追記、公開プレリリースとの追記、件数合計の矛盾、台帳ハッシュの改変、判断保留の記載欠落の6例を拒否した。この検査で判断できるのは文面、件数間の整合、台帳の同一性である。権利審査、アプリ内外の最終同梱ファイルの突合は引き続き未実施。

## 取込前の追補　実行時依存と原稿の修正

同日、上記の点検後に以下を修正した。増加は登録漏れの是正による。

- [実行時依存の抽出](../../Tools/RailArt/runtime_assets.py)を台帳生成とパッケージ検査に組み込んだ。OTGame.Build.cs の宣言からNonUFS 77件、UFS 12件を取得。未登録だった83件のSHAを記録して保留とし、既存6件のSHAも照合。取込前の台帳は8,208行、保留8,159行、非公開限定の承認49行。未知の式・重複・欠落・空ファイルは検査で拒否する。再配布を許可するステータスは追加していない。
- [車内放送の原稿生成](../../Tools/Routes/voice_script.py)の出力を隔離して比較。初回の生成では明治神宮前の旧表記が乗換辞書の「明治神宮前＜原宿＞」に一致せず、乗換案内2行を失うことが分かった。旧読みキーを維持して辞書照合を修正し、`--script-only` で既存5,490行を維持したまま大月終着など12行を追加した。ファイル名と原稿が放送5,502件すべてで一致。12件の話者は生成元で指定された名義。既存音声の波形・権利の確認は保留。録音と運行中の放送インデックスは変更していない。従来の `--catalogue` はサービス表も上書きし、現行の相鉄や小田急等の追加運用が失われるため、原稿だけの更新には使用しない。
- RC5のクレジットをローカル検査版に変更し、素材台帳のSHA・集計件数・非公開限定の承認件数・公開許諾保留の表記を検証。RC4の許諾表記を流用しない。

## 17時02分の追試　取込前

低速で全ファイルを再照合。inventory.py の生成結果は8,208行で変更なし。Intel Mac の UE 4.27.2 を指定した check_assets.py --inventory-only は不一致0件。既存台帳の全SHAを照合した。新しいPanSpareのUEパッケージは未生成のため対象外。Cook依存、UE上の表示や配布条件は未検証。

Macの梱包検査は [runtime_assets.py](../../Tools/RailArt/runtime_assets.py) で77件のNonUFSを照合するように変更。実際のStageを待つ間、専用フォルダに原本を隔離して検査した。書体のライセンス文書は既存アプリの5件と前回梱包フォルダが一致し、うち3件はData/Fontsの文書とも一致。これによってRC5の公開審査は承認しない。
