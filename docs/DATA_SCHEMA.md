# データ契約 v1.0 案

編集形式はUTF-8 JSON。標準データはビルド時に検証してCookし、BVEは同じ論理型へローカル変換する。実行時に外部JSONから任意のUEクラスを生成しない。[手計算可能な試験例](../examples/slice.json) は論理項目の抜粋で、実在距離・時刻・性能値は含めない。

## 共通規則

- Manifest は schemaVersion（major.minor）、packId、revision、kind（core / route / vehicle / local）、requires（packIdと版）、files（相対名とSHA-256）、rightsIds を持つ。参照先の欠落、依存循環、未知のmajor、新しい未対応minorは拒否。移行はコピーに対して行い、再検証後のみ切替。
- IDは小文字英数字・ハイフン・下線で構成し、パック内で型ごとに一意。外部参照は packId/id。表示名や配列位置を恒久IDにしない。local は専用名前空間で、標準IDを差し替えられない。
- 距離 m、時間 s、速度 m/s、質量 kg、力 N、内部浮動小数は有限の64 bit。時刻は運行日0時からの非負整数秒で翌日も継続。UE境界だけで m → cm、HUD境界だけで m/s → km/h。ID重複・負長・非有限値・単位不明・必須値欠落は診断付きで拒否する。

## 路線と運行

| 型 | 必須項目と制約 |
|---|---|
| Node | id、name、kind（station / junction / portal）。分岐では駅と接続点を兼ねてよい |
| Edge | id、from、to、lengthM > 0、geometryId、tileIds[]、operatorIds[]。片方向。反対方向は別辺で同じ形状を逆参照可能 |
| Geometry / Tile | 形状は基準点と弧長順の位置・接線。線路距離に沿ったタイル範囲 [startM,endM) と可視アセットIDを保持。最終端だけ閉区間。隙間や重複を拒否 |
| Path | id、edgeIds[]。隣接辺は終点と始点が一致。累積距離配列 D[0]=0、D[i+1]=D[i]+lengthM[i]。ループは有限の辺列に展開 |
| Service | id、pathId、formationId、calls[]、events[]、speedBands[]、seed、era、serviceClass。era は架空年代、serviceClass は普通・快速・在来線特急・寝台特急等。共用区間は operatorIds で表現 |
| Call | vertex（辺列の境界番号 0…n）、nodeId、arrS、depS。停車する駅のみ。vertexは厳密昇順、端点を含み、駅IDと経路が一致。arrS ≤ depS ≤ 次arrS。始発到着・終着出発は同時刻で代用可 |
| SpeedBand | startM、endM、limitMps、noticeM?。正長、重複なし。予告開始位置を省略すれば予告を作らない。指示速度は独立したゲーム用指示イベントから取得 |
| Event | id、callIndex、trigger、kind、payload。実行キーは runId＋eventId。時刻同値なら定義順。成功済みのみ消費し、再開時の二重適用を防ぐ |

駅の到着判定案は目標±2 m、速度0.1 m/s以下を30 tick維持。成立後は表示距離だけ停車点に合わせ、実停止誤差を別途記録。終着では最終イベント解決後にCompletedへ遷移。通過駅を次停車駅に数えない。

## 編成とイベント

| 型 | 項目・意味 |
|---|---|
| CarSpec | id、series（113 / e217 / e235_1000）、lengthM、massKg、driveCurveId、brakeCurveId、dragCurveId、doorGroups[]、modelId。質量・長さは正。各曲線は速度昇順のゲーム用サンプルを線形補間し、端は固定 |
| Unit | id、series、role（main / addon）、carIds[]。論理車種IDの順序付き配列で基本11両または付属4両。同型車の参照は繰り返し可 |
| Formation | id、units[]（unitId、reverse）。単独11、単独4、または11＋4の15。編成内の物理車IDは編成世代・ユニット位置・車位置から生成。再合成後に総質量・長さ・力の合計を更新 |
| Compatibility | 同系列、または113系とE217系の両順のみ。異形式は fictionalMix=true の場合だけ許可。E235系1000番台との混結を暗黙許可しない |
| AutoCut | 田浦の到着で発動。payload は編成別の車位置・doorGroup。存在しない位置は事前拒否。演出に限定し、出発で消去 |
| Detach | 中間駅の停車成立時に暗転を開始。payload.unitId のユニットを30 tick後に外し、60 tick後に暗転を解除する。2ユニットのうち片方の指定が必須。残った車両の向きは保持し、世代を一度だけ進める。 |
| RhythmJoin | 逗子・佐倉の停車中のみ。payload は追加Unit、targetTick、halfWindowTicks。開始からの入力tickとの差の絶対値が窓以下なら成功。入力なし・範囲外は再試行。編成検証失敗なら演出前に中止 |

編成合成は旧Snapshotを変更せず候補を構築し、全検証に通ったtickで一括交換する。自動演出は車両のモデル固有ロジックに書き込まない。

## HUD と運行の受け渡し

Snapshot = {runId, tick, phase, pathM, speedMps, formationId, generation, callIndex, mode, limitMps?, commandMps?, notice?}。phase は Ready / Running / Stopped / Joining / Completed / Failed / Paused。notice は {atM, limitMps}。callIndex は直近に到着成立した停車駅を指す。停車前は前駅のまま。Pausedでは直前表示を保持。

| 表示値 | 変換規約 |
|---|---|
| speedKmh | max(0, speedMps × 3.6)を整数四捨五入。全車種で同一 |
| nextName / remainingM | 次Callの駅名と max(0, 次駅距離 − 表示距離)。終着到着で両方 null |
| legRatio | 走行中は (表示距離 − 前駅距離) / (次駅距離 − 前駅距離) を0…1に制限。中間駅の到着成立で次区間の0、終着で1。分母ゼロはデータ拒否 |
| routeRatio | 表示距離 / D[n] を0…1に制限。始発0、終着1。両バーとも表示専用でドラッグ・キー・コントローラーから位置変更不可 |
| mode / limit / command | normalでは「制限」＋白い円。atcでは同じ制限欄を残し「指示」＋青い菱形を併記。指示なしなら数値を作らない。色に依存しない |
| preview | noticeM ≤ pathM < atM の明示予告のみ、残距離と予告速度を表示。未設定・期限切れ・終着で欄ごと消去。ゼロ速度は欠損と区別 |

## BVE変換ポート

入力は ImportRequest {rootHandle, scenarioRelativePath, importerVersion, seed}。選択したルートの読取権限をセッション内だけ保持。各参照は記述ファイルの親を基準に解決する。規則と拒否条件は [互換表](COMPATIBILITY.md) に従う。

1. ヘッダーと符号化を判定し、独自字句解析で SourceSpan {relativePath, line, column} を付与。未知命令を推測しない。
2. ScenarioのTitle等をローカル表示名へ、Routeを辺・停車点候補へ、VehicleをUnit候補へ写像。パラメータは単位が一致する検証済み項目のみ使用。編成長や必須性能が決まらない場合はプレビュー専用。
3. ImportResult {status, sourceHash, parserVersion, candidate?, diagnostics[]}。status は ready / previewOnly / rejected。診断は severity、code、span、message、対処を持つ。例は「vehicle.txt 4行目｜W_PLUGIN｜外部機能は使用できません。車両情報のみ表示します」。
4. 共通検証器と禁止参照検査を通った ready だけをローカル領域に一括登録。previewOnlyは一覧表示まで、rejectedは登録ゼロ。失敗時は既存データを維持。外部コンテンツはCook・同期・公開対象から除外する。
