# RC5　車両分担の第7回までの照合

2027年1月1日。Muse の第3〜7回で増えた21件を[照合表](RC5_FLEET_CASES.csv)へ追加し、全74件とした。初期の提案とその訂正は別行で保存。Museの対象272枠、誉田3枠を含むRC5の275枠の合否とは独立した検査項目数。全件未認定。

## 反映内容

- 第3〜6回の差分は行数記載などに不備があり `git apply --check` が失敗。提案と資料を突き合わせて実装した。第7回では個々の変更前後を受領した。書き込み先はRC5専用ブランチ。Museの専用コピーは変更していない。
- [ウラ1編成](https://4gousya.net/jr_e/4122.php?f=1)・[ウラ81編成](https://4gousya.net/jr_e/jr_e/4122.php?f=81)・[京葉線](https://4gousya.net/line/8111.php)の209系10両と中央総武線500番台10両、[常磐快速線マト118](https://4gousya.net/jr_e/4101.php?f=118)・[中央総武線ミツB901](https://4gousya.net/jr_e/4107.php?f=B901)の10両は、両端から3・8両目に集電車を配置。武蔵野線8両の指定とは区別した。
- [東西線の編成資料](https://4gousya.net/line/8205.php)と[津田沼方1号車の確認](https://itreni.net/jnrkeishikipage/ec/ece231/jrece231_800.html)に基づき、E231系800番台、05-143F、15000系、東葉高速2000系は2・5・8号車、07-106Fは2・4・7・9号車。05系の全次車を同じとみなさない。自車は東行で先頭のunitNumberが10。実車の2・5・8号車は内部の9・6・3に対応するので、146案を292に訂正。西行対向車は車列の向きを反転。15000系の1両内の搭載数や集電装置の向きは個別の形状確認が必要。
- 大和路線201系の[ND619](https://railway-enjoy.net/pictures/jr/201/yamatoji/ND619/index.html)と[ND620](https://railway-enjoy.net/pictures/jr/201/yamatoji/ND620/index.html)を照合。JR難波側から2・4両目がモハ201。加茂側からは3・5両目。メニュー354・356の表示方向と対向の両方を区別した。新規列車の設定は含まない。
- [321系](https://4gousya.net/line/8312.php)は保留。先頭車を選ぶ処理が集電車より優先され、車両位置だけを訂正しても先頭車のパンタグラフは増えない。専用の屋根、2基搭載の形状、両方向での干渉を要確認。

## 検査の範囲

[最初の11種類](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53111657650)はLinux・Windows Server 2022とMac更新試験で成功。[201系追加後](https://github.com/wingzone94/OpenTrainSimulator/actions/runs/53112543967)は別実行でLinuxとWindowsが各36件成功し、Mac更新試験も成功した。自車の編成と対向車の部品選択は[回帰テスト](../../Tests/Routes/test_regional_meets.cpp)を参照。PhotoFleetの対象10種類でC++値と生成定義を照合。Pan・Midの両方があることを確認した。UEの描画・品質は未確認。未検証の項目には加点しない。

## Intel Mac ローカル再開

17時10分、f88b180のEditorビルドを直列で再開。RunSession.cppの次のOTWorld.cppでCPU速度上限が92%となり、17時11分56秒に監視が停止させた。温度状態1、メモリ圧力1。停止記録はSaved/RC5-20270101-171000/editorに保存。17時32分までの20分間はビルドを行わず、速度制限の再発を確認。以降の再開では、変更後のソースを再ビルドしてから再取込する。クラウド試験はMacのUEビルド成功を示さない。
