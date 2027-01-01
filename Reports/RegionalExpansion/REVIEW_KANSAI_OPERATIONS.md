# RC4 関西本線の停車・配線・地下区間

2027年1月1日。対象は名古屋～亀山～加茂～奈良～天王寺～JR難波の50駅。既存経路の距離とIDを保持し、[前回の記録](REVIEW_KANSAI.md)以降の差分をまとめた。現地測量や映像による照合は未了。

## 停車と案内

| 経路 | 片道の駅数 | 停車 | 運転区間・種別 |
| --- | ---: | ---: | --- |
| ze・zf | 18 | 18 | 名古屋～亀山 普通 |
| zg・zh | 12 | 12 | 亀山～加茂 普通 |
| zi・zj | 22 | 22 | 加茂～JR難波 普通 |
| zk・zl | 18 | 9 | 名古屋～亀山 快速 |
| zm・zn | 32 | 7 | 名古屋～奈良 急行かすが復刻 |
| zo・zp | 22 | 13 | 加茂～JR難波 区間快速 |
| zq・zr | 19 | 10 | 加茂～天王寺 大和路快速 |

- [JR東海の河曲駅時刻表](https://railway.jr-central.co.jp/time-schedule/srch/_pdf/data/202603/kansai_Kawano_B_wh_d.pdf)と[停車駅表](https://train.mi-ktt.ne.jp/rosen/kansaihonsen/)に合わせ、快速は名古屋・桑名・四日市と四日市以南の各駅に停車。従来は4駅のみだった。大和路快速は収録範囲の天王寺まで。
- [2005年6月の記録](https://ttakewebpage.com/archives/22718845.html)を参考に、かすがは名古屋8時55分～奈良11時03分と奈良17時16分～名古屋19時26分を設定。桑名・四日市・亀山・柘植・伊賀上野に停車し、加茂と木津は通過。着発の一方しか記録がない途中駅では停車時間を25秒と仮定。運転時の時刻補正後の実着発と歴史的ダイヤの一致は未確認。
- 亀山・加茂で乗車区間を重ねて案内しないようにした。名古屋・弥富・柏原・王寺・天王寺・新今宮・JR難波などで他社線を補完。三郷は武蔵野線の Misato（rc4_z6_585）と大和路線の Sango（rc4_zi_sango）を別ノードに分けた。旧セーブ互換性は未確認。

## 線路と景観

- [単複線と最高速度](https://kansaisen.mi-ktt.ne.jp/rekishi/)、[配線略図](https://www.haisenryakuzu.net/documents/jr/tokai/kansai/)、[朝明信号場](https://www.kuwana-shakyo.com/contents_detail.php?co=kak&frmId=758)、[運転線図](https://f-kawasaki.sakura.ne.jp/diagram/kansai/kansai_weekday2019.pdf#page=2)を参照。名古屋～笹島付近、弥富～桑名、朝明信号場～富田、富田浜～四日市、南四日市～伊勢鉄道分岐付近を複線とし、永和～弥富の白鳥信号場付近に交換区間を置いた。境界はゲーム距離による近似。名古屋～河原田は上限120 km/h、河原田～亀山は95 km/h。以西の既存設定は据え置き。木曽川・揖斐川側の水面とトラス、沿線の市街・工場・田畑を区分した。
- [関](https://train.skygrass.net/railway/jrw/st24/seki.html)・[加太](https://train.skygrass.net/railway/jrw/st24/kabuto.html)・[山間区間](https://express22.xsrv.jp/maintarminal/jwkansai/)を参照。亀山～加茂は非電化単線とし、各駅に交換線を設けた。加茂は島式2面3線で、亀山方面の普通は中央、通過・大和路線は外側を使用。加茂～木津は電化単線。信号場での列車交換や待ち時間の再現は未検証。
- [加太隧道](https://kansaisen.mi-ktt.ne.jp/kankou_spot/kabutozuidou/)は[延長の記録](https://www.jstage.jst.go.jp/article/journalhs1990/13/0/13_0_1/_pdf#page=8)を基に930 mで設定。[笠置町の木津川橋梁](https://www.town.kasagi.lg.jp/contents_detail.php?frmId=1394)は[橋梁資料](https://www.library-jsce.jp/archives/jscelib/committee/2003/bridge/T1-002.htm)を参考に、単線用の低い側径間と高い中央径間、桁をゲーム内175 mに配置。坑口・橋台の正確な位置、桁割り、架線・車体との干渉は要確認。
- [大和路線](https://express22.xsrv.jp/maintarminal/jryamatojilineguide2/)と[開扉側一覧](https://origuchi.webtool-japan.com/stations/yamatoji/list)を参照し、木津・久宝寺・JR難波は2面4線、奈良・王寺は代表3面5線を表示。各駅の全側線、他線ホーム、列車別の番線変更は未再現。
- [大阪市の地下化資料](https://www.city.osaka.lg.jp/kensetsu/cmsfiles/contents/0000212/212236/1-7kannsaihonnsenn2.pdf)と[JR難波の沿革](https://kansaisen.mi-ktt.ne.jp/station_history/jr-namba/)を参照。今宮側からJR難波へ高架～地下の縦断補正を加えた。駅から275～1,275 mの間で14.72 m下げ、坑口は775 m地点に置いた。ホームを囲む地下箱と4線分の車止めを使用し、坑口に生成される山と樹木を除いた。位置・高さは既存のゲーム線形に合わせた近似。

## 検査

2027年1月1日14時37分（JST）にMacで既存の libOTCore.a をリンクして [test_kansai_operations](../../Tests/Routes/test_kansai_operations.cpp) を実行。14経路で停車駅順、開扉可能なホーム面、対向線位置、単複線境界、電化、河川、坑口、JR難波手前1.5 kmの25 mごとの高低差（0.626 m以下）、乗換案内の検査に合格。別途 Python で50駅のID、延べ286駅枠・182停車、[駅間表](REGIONAL_LEGS.csv)を[生成規則](../../Tools/Routes/Regional/kansai_routes.py)で分けた302区間と8トンネル区間の一致を確認。数は上下・列車種別ごとの経路を重複して数えたもの。

UE側の描画ファイルはこの単体試験の対象外。実走時の映像、全線の支障・信号、実車モデル、Metalの性能、Windows動作は未判定。
