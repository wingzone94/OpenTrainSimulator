// Encounter locations for the RC4 regional services. Each row is mirrored
// by station name so stop metre and index changes cannot swap the two legs.
// An empty second station means an opposing consist held inside a loop.
// Fictitious encounter times, not imported working timetables.
#define OTS_DUO(A,B,TYPE,FROM,TO,ERA) \
    regionalMeet(Route::Pilot##A,data::TrainSeries::Series##TYPE,FROM,TO,MeetEra::ERA), \
    regionalMeet(Route::Pilot##B,data::TrainSeries::Series##TYPE,FROM,TO,MeetEra::ERA),

// Keiyo. Do not send a ten-car through train onto either single-line tail.
OTS_DUO(Z0,Z1,209_Keiyo,"新木場","葛西臨海公園",Any)
OTS_DUO(Z0,Z1,E233_5000,"稲毛海岸","千葉みなと",Any)
OTS_DUO(Z2,Z3,209_Keiyo,"新木場","葛西臨海公園",Any)
OTS_DUO(Z2,Z3,E233_5000,"稲毛海岸","千葉みなと",Any)
OTS_DUO(Z4,Z5,E233_5000,"新木場","葛西臨海公園",Current)
OTS_DUO(Z4,Z5,205_Keiyo,"新木場","葛西臨海公園",Earlier)
OTS_DUO(Z4,Z5,E233_5000,"稲毛海岸","千葉みなと",Current)
OTS_DUO(Z4,Z5,201_Keiyo,"稲毛海岸","千葉みなと",Earlier)

// Musashino. The Omiya service shares the short Shin-Kodaira–Nishi-Urawa
// section. Avoid presenting a JM local on either of its freight links.
OTS_DUO(Z6,Z7,209_Musashino,"新小平","新秋津",Current)
OTS_DUO(Z6,Z7,205_Musashino,"新小平","新秋津",Earlier)
OTS_DUO(Z6,Z7,E231_Musashino,"東川口","南越谷",Current)
OTS_DUO(Z6,Z7,205_Musashino,"東川口","南越谷",Earlier)
OTS_DUO(Z6,Z7,209_Musashino,"新松戸","新八柱",Current)
OTS_DUO(Z6,Z7,205_Musashino,"新松戸","新八柱",Earlier)
OTS_DUO(Z8,Z9,E233_5000,"舞浜","新浦安",Current)
OTS_DUO(Z8,Z9,205_Keiyo,"舞浜","新浦安",Earlier)
OTS_DUO(Z8,Z9,209_Musashino,"新松戸","新八柱",Current)
OTS_DUO(Z8,Z9,205_Musashino,"新松戸","新八柱",Earlier)
OTS_DUO(Z8,Z9,E231_Musashino,"東川口","南越谷",Current)
OTS_DUO(Z8,Z9,205_Musashino,"東川口","南越谷",Earlier)
OTS_DUO(Z8,Z9,209_Musashino,"新小平","新秋津",Current)
OTS_DUO(Z8,Z9,205_Musashino,"新小平","新秋津",Earlier)
OTS_DUO(ZA,ZB,209_Musashino,"新小平","新秋津",Any)
OTS_DUO(ZA,ZB,E231_Musashino,"東所沢","新座",Any)
OTS_DUO(ZC,ZD,209_Musashino,"新小平","新秋津",Any)
OTS_DUO(ZC,ZD,E231_Musashino,"東川口","南越谷",Any)
OTS_DUO(ZC,ZD,209_Musashino,"新松戸","新八柱",Any)

// Kansai. The restored Kasuga predates the introduction of the 315.
OTS_DUO(ZE,ZF,313_3000,"長島","桑名",Any)
OTS_DUO(ZE,ZF,315_3000,"富田浜","四日市",Any)
OTS_DUO(ZK,ZL,313_3000,"長島","桑名",Any)
OTS_DUO(ZK,ZL,315_3000,"富田浜","四日市",Any)
OTS_DUO(ZM,ZN,313_3000,"長島","桑名",Any)
OTS_DUO(ZM,ZN,KiHa120,"加太","",Any)
OTS_DUO(ZM,ZN,KiHa120,"伊賀上野","",Any)
OTS_DUO(ZM,ZN,KiHa120,"笠置","",Any)
OTS_DUO(ZG,ZH,KiHa120,"加太","",Any)
OTS_DUO(ZG,ZH,KiHa120,"伊賀上野","",Any)
OTS_DUO(ZG,ZH,KiHa120,"笠置","",Any)
OTS_DUO(ZI,ZJ,221,"奈良","郡山",Any)
OTS_DUO(ZI,ZJ,221,"三郷","河内堅上",Current)
OTS_DUO(ZI,ZJ,201_Yamatoji,"三郷","河内堅上",Earlier)
OTS_DUO(ZO,ZP,221,"奈良","郡山",Any)
OTS_DUO(ZO,ZP,221,"三郷","河内堅上",Any)
OTS_DUO(ZQ,ZR,221,"奈良","郡山",Any)
OTS_DUO(ZQ,ZR,221,"三郷","河内堅上",Any)

// Fictional through Hokuriku operation, with AC/DC sets and a historical
// rather than a modern 521 north of Tomari.
#define OTS_COAST(A,B) \
    OTS_DUO(A,B,521_Hokuriku,"長浜","虎姫",Current) \
    OTS_DUO(A,B,485,"長浜","虎姫",Earlier) \
    OTS_DUO(A,B,521_Hokuriku,"武生","鯖江",Current) \
    OTS_DUO(A,B,475,"武生","鯖江",Earlier) \
    OTS_DUO(A,B,521_Hokuriku,"大聖寺","加賀温泉",Current) \
    OTS_DUO(A,B,413,"大聖寺","加賀温泉",Earlier) \
    OTS_DUO(A,B,521_Hokuriku,"高岡","越中大門",Current) \
    OTS_DUO(A,B,413,"高岡","越中大門",Earlier) \
    OTS_DUO(A,B,485,"青海","糸魚川",Earlier)
OTS_COAST(ZW,ZX)
OTS_COAST(ZY,ZZ)
#undef OTS_COAST

// HokuHoku. A local waits for the through express at a platform, never
// inside a tunnel or on the adjacent open single line.
#define OTS_HK(A,B) \
    OTS_DUO(A,B,HK100,"十日町","",Any) \
    OTS_DUO(A,B,HK100,"まつだい","",Any) \
    OTS_DUO(A,B,HK100,"虫川大杉","",Any)
OTS_HK(Q0,Q1)
OTS_HK(Q2,Q3)
OTS_HK(Q4,Q5)
#undef OTS_HK
OTS_DUO(Q2,Q3,HK100,"越後湯沢","石打",Any)
OTS_DUO(Q4,Q5,HK100,"越後湯沢","石打",Any)
OTS_DUO(Q4,Q5,485,"糸魚川","青海",Any)
OTS_DUO(Q4,Q5,475,"魚津","黒部",Any)
OTS_DUO(Q4,Q5,413,"石動","倶利伽羅",Any)

// Oito. Nechi is the only crossing on the unwired western section.
#define OTS_OITO(A,B) \
    OTS_DUO(A,B,E127_100,"豊科","",Any) \
    OTS_DUO(A,B,E127_100,"信濃松川","",Any) \
    OTS_DUO(A,B,E127_100,"白馬","",Any)
OTS_OITO(Q6,Q7)
OTS_OITO(QC,QE)
#undef OTS_OITO
OTS_DUO(Q8,Q9,KiHa120,"根知","",Current)
OTS_DUO(Q8,Q9,KiHa52,"根知","",Earlier)
#undef OTS_DUO
