# 旧北陸本線の架空直通（RC4）

## 区間と列車

米原〜直江津のゲーム内延長は353,475 m。ZW/ZYが直江津行き、ZX/ZZが米原行き。ZW/ZXの普通は83駅、ZY/ZZは主要15駅に停車する。各列車名は時代を混在させた架空ダイヤ。特急・寝台特急の全列車が同じ15駅に停車する設定であり、実在した列車の全停車駅や実際の運行時分は再現していない。車種・列車名は four_lines.py で定義している。

| 区間 | 現在の事業者 | ゲームでの区分 |
|---|---|---|
| 米原〜敦賀 | [JR西日本](https://eki.jr-odekake.net/premises?id=0541413) | ha / jr_west |
| 敦賀〜大聖寺 | [ハピラインふくい](https://www.hapi-line.co.jp/route/) | hb / hapi |
| 大聖寺〜倶利伽羅 | [IRいしかわ鉄道](https://www.ishikawa-railway.jp/station/) | hc / ir |
| 倶利伽羅〜市振 | [あいの風とやま鉄道](https://ainokaze.co.jp/faretable/takaoka) | hd / ainokaze |
| 市振〜直江津 | [えちごトキめき鉄道](https://www.echigo-tokimeki.co.jp/guide/hisui-line/) | he / hisui |

管理者は駅間単位で経路に書き込み、架空の一体運行と分離。境界駅と乗換駅は一致しない。[大聖寺の案内](https://www.hapi-line.co.jp/guide/faq/)の通り事業者境界で必ず乗り換えるわけではない。乗換候補には武生、越前花堂、芦原温泉、大聖寺、加賀温泉、小松、西金沢、倶利伽羅、滑川、魚津、泊、市振を追加した。接続保証はない。

[越前市の開業案内](https://www.city.echizen.lg.jp/office/030/015/shikibuekimaehiroba.html)と[事業者の駅案内](https://www.hapi-line.co.jp/route/station/archives/7)に基づき、N02-25に含まれない2026年3月14日開業のしきぶ駅を王子保〜武生間に追加した。従来のハピライン専用経路 Hapi.h の距離比25対18を用いて前後駅間を按分し、25 m刻みに合わせた。既存駅ID・列車ID・前後駅の座標は維持。ZW/ZYの79,350 m、ZX/ZZの274,125 mに2面2線の相対式ホームを配置した。普通は30秒停車、優等は通過。

## 電源・速度

全区間複線・電化。米原側と直江津側は直流1,500 V、中間は交流20 kV・60 Hz。従来一律 mixed としていた駅間を分割し、[敦賀〜南今庄](https://deadsection.image.coocan.jp/dead_sec/tsuruganew/tsuruganew.htm)と[えちご押上ひすい海岸〜梶屋敷](https://deadsection.image.coocan.jp/dead_sec/itoigawa/itoigawa.htm)のみ進行方向に応じて交直切替を記録した。無電区間の正確な位置、ノッチ処理、車上切替操作は未実装。[実車の285系は直流専用](https://express22.xsrv.jp/maintarminal/jrwest285/)であり、交流区間への直通は架空設定でのみ扱う。

[JR西日本2014年の線区別速度](https://www.westjr.co.jp/company/info/issue/data/pdf/data2014.pdf#page=22)と[現行の線区別速度](https://www.westjr.co.jp/company/info/issue/data/pdf/data2025.pdf#page=25)を参考に、米原〜近江塩津120 km/h、近江塩津以東は最大130 km/hを基本とした。富山周辺は旧資料の読取結果に区間の重複があり、小杉〜東富山を暫定120 km/hに統一。局所の曲線・分岐制限、現行の各社線での営業最高速度を網羅した値ではない。仮想運転用の車種上限は413・415系800番台・475系100、EF81牽引110、521・485・489系120、その他の特急130 km/h。普通の相対時刻は23,222秒、優等は14,853秒と14,855秒。実走時間は未計測。

## 配線の反映範囲

[米原](https://train.skygrass.net/railway/jrw/st25/maibara.html)、[近江塩津](https://train.skygrass.net/railway/jrw/st25/omishiotsu.html)、[武生・鯖江・福井](https://ninotugi.blog.fc2.com/blog-entry-167.html)、[芦原温泉](https://train.skygrass.net/railway/jrw/st18/awaraonsen.html)、[加賀温泉](https://stationpr.nengu.jp/third_sector_and_subway/st0751.html)、[小松](https://www.hokuriku-rail.com/HokurikuEki/Eki/Komatsu/Komatsu.html)、[金沢](https://train.skygrass.net/railway/jrw/st17/kanazawa.html)、[高岡](https://ainokaze.co.jp/wp-content/uploads/2015/05/68fe02c2e0125b7fc921ca2354f0d974.pdf)、[富山](https://ainokaze.co.jp/8305)、[泊](https://www.town.asahi.toyama.jp/material/files/group/13/bariahuri.pdf#page=14)、[魚津](https://www.hokuriku-rail.com/HokurikuEki/Eki/Uozu/Uozu.html)、[糸魚川](https://eki.jr-odekake.net/premises?id=0541482)などの在来線の主な通り抜け線に合わせ、同じ線路を逆向きに走る旧はくたかもホームの向きを揃えた。

切り欠きホームと行止まり線、他線専用線は未完。例として福井・富山は通り抜け4線、金沢は6線、糸魚川は3線の描画で、実在する構内全体の線数とは異なる。番線割当・現地の開扉側・ホーム有効長や貨物側線、筒石前後の坑口は未照合。沿線の市街地・郊外・山間区分を追加したが、個々の建物・地形の映像照合は未実施。

## 確認方法

一時ディレクトリに4経路とQ4/Q5の該当部分を再生成。Pythonの照合では4経路で全83駅のIDと順序が一致し、上下を反転した同一駅の距離差は最大25 m。各方向の82駅間に2回ずつ、旧はくたかの接続区間に1回ずつ交直切替を確認。隣接する停車駅間の表定速度は普通最大74.0 km/h、優等最大94.0 km/h。これは設定時刻の算術確認で、運転結果ではない。

独立したC++検査のターゲットは test_hokuriku_coast、実行指定は ctest -R '^RC4_HokurikuCoast$' --output-on-failure。全列車の行先、停車順、駅・設備、乗換、事業者と電源の切替、車種別速度を検査する。走行中の映像・GPU負荷・各実機でのセーブ互換はこの検査の対象外。

2027-01-01 14時35分（日本時間）にIntel Mac上で優先度を下げ、既存の libOTCore.a と test_hokuriku_coast.cpp を単独リンクして実行。終了コード0。ZW/ZX各4本、ZY/ZZ各8本、計24本の静的検査が通過した。UE実走は含まない。しきぶ新設に伴い駅間を順番に採番する内部エッジとタイルには分割後の変化があるため、旧セーブを再利用する場合の検証を要する。
