    if(D.Link.active()){
        using Exercise=ot::game::UnoCoupling;
        const auto& L=D.Link;
        const auto& A=L.motion;
        const float X=(Width-1280.f)*.5f;
        const FLinearColor Night(.003f,.014f,.028f,.96f),Edge(.038f,.079f,.116f,.99f);
        const FLinearColor Peach(1.f,.48f,.47f),Light(.74f,.83f,.88f);
        auto Text=[&](const FString& T,float Left,float Top,float Z,FLinearColor Color){
            Label(T,X+Left,Top,Color,Z);
        };
        auto Badge=[&](const FString& T,float Left,float Top,float Span,float Tall,bool Active,float Z=1.38f){
            Box(X+Left,Top,Span,Tall,8,Active?Teal:Edge);
            Center(T,X+Left+.5f*Span,Top+.5f*Tall,Active?Night:Paper,Z);
        };
        auto Figures=[&](FString T,float Left,float Mid,float Size,float Max,FLinearColor Color){
            FitField(T,X+Left,Mid,Size,Max,Color,Mode->SpeedFont);
        };
        const bool Side=L.view==Exercise::View::Side;
        Box(X+36,20,573,66,14,Night);
        Rect(X+55,35,4,36,Teal);
        const bool Gt=L.onBranch();
        const auto Leave=L.atOkayama() && D.Home.active() && !D.Home.routes()?TEXT("Esc   タイトルへ"):Gt?(D.Home.active()?TEXT("Esc   ダイヤ選択"):TEXT("Esc   運転に戻る")):TEXT("Esc   車両選択");
        Text(L.atOkayama()?TEXT("岡山    /    東京行き"):!Gt?TEXT("宇野みなと線    /    茶屋町"):L.fromAhead()?TEXT("信越本線    /    軽井沢"):L.atYokokawa()?TEXT("信越本線    /    横川"):L.event==0?TEXT("御殿場線    /    国府津"):TEXT("御殿場線    /    御殿場"),72,29,1.09f,Teal);
        Text(TEXT("連結ゲーム"),71,47,1.73f,Paper);
        Rect(X+250,34,1,38,Edge);
        // The platform-side lens looks toward +Y. The exercising train
        // enters from the right on that side, including the pair picker.
        const bool FromRight=Side || L.selecting();
        const float ActiveX=FromRight?438.f:270.f;
        const float WaitingX=FromRight?270.f:438.f;
        Text(TEXT("進入"),ActiveX+1.f,30,1.01f,Gold);
        Text(TEXT("待機"),WaitingX+1.f,30,1.01f,Light);
        const TCHAR* Names[]={TEXT("113系"),TEXT("115系"),TEXT("227系")};
        const TCHAR* Types[]={TEXT("113系  B"),TEXT("115系  D"),TEXT("227系  L")};
        const TCHAR* Moving=L.atOkayama()?TEXT("出雲 7号車"):L.atYokokawa()?TEXT("EF63 重連"):Gt?(L.event==0?TEXT("313系"):TEXT("211系")):Types[L.moving];
        const TCHAR* Waiting=L.atOkayama()?TEXT("瀬戸 8号車"):L.atYokokawa()?(L.waitingModel()==Exercise::g189?TEXT("189系"):TEXT("115系")):Gt?(L.event==0?TEXT("211系"):TEXT("313系")):Types[L.standing];
        Text(Moving,ActiveX,48,1.5f,Gold);
        Text(FromRight?TEXT("←"):TEXT("→"),393,45,1.66f,Muted);
        Text(Waiting,WaitingX,48,1.5f,Paper);
        Box(X+923,18,325,59,13,Night);
        Center(TEXT("V"),X+953,47,Teal,1.42f);
        if(!L.selecting() && !L.atYokokawa()){
            Box(X+780,18,140,59,13,Night);
            Badge(TEXT("C   運転席"),788,23,125,48,L.cab);
        }
        Badge(TEXT("正面"),982,23,126,48,!Side && !L.cab);
        Badge(TEXT("側面"),1113,23,129,48,Side);
        if(L.hasPassage()){
            Box(X+620,22,150,58,9,Night);
            Center(L.passage()>=1.f?TEXT("幌 接続完了"):(L.atOkayama()?TEXT("幌 接続中"):TEXT("幌 自動接続中")),X+695,44,Teal,1.22f);
            Rect(X+635,65,120,3,Edge);
            Rect(X+635,65,120*L.passage(),3,Teal);
        }
        if(L.selecting()){
            Badge(TEXT("J   岡山   サンライズ連結"),620,22,286,54,false,1.25f);
            const float Y=Height-231;
            Box(X+34,Y,1212,218,17,Night);
            const TCHAR* Rows[]={TEXT("進入する車両"),TEXT("待機する車両"),TEXT("開始視点")};
            for(int R=0;R<3;++R){
                const int Selected=R==0?L.moving:R==1?L.standing:int(L.view);
                const float Top=Y+22+51*R;
                if(L.field==R)Rect(X+50,Top+9,3,25,Teal);
                Text(Rows[R],65,Top+11,1.26f,R==L.field?Paper:Muted);
                for(int K=0;K<(R==2?2:3);++K){
                    const auto T=R==2?(K?FString(TEXT("側面")):FString(TEXT("正面"))):
                        FString::Printf(TEXT("%s   %d両"),Names[K],ot::game::expansion::Drivers[Exercise::types[K]].cars);
                    Badge(T,188+147*K,Top,139,43,K==Selected,1.29f);
                }
            }
            Rect(X+649,Y+24,1,140,Edge);
            Text(TEXT("接触時は 4 km/h 以下"),679,Y+23,1.63f,Paper);
            Text(TEXT("8 m 先の車両へ 15 秒以内に連結。ゆっくり近づくほど高得点。"),679,Y+60,1.17f,Light);
            Text(FString::Printf(TEXT("成功  %d / 9 通り"),L.cleared()),679,Y+103,1.32f,Teal);
            Text(FString::Printf(TEXT("この組合せの最高  %d 点"),L.best[L.pair()]),679,Y+136,1.16f,Light);
            Badge(TEXT("Enter    連結を始める"),918,Y+110,306,58,true,1.47f);
            Text(TEXT("Esc   タイトルへ"),64,Y+181,1.16f,Paper);
            Text(TEXT("↑ ↓  項目     ← →  選択     クリックでも操作できます"),241,Y+181,1.13f,Muted);
            Text(TEXT("異形式の連結を含むゲーム専用の設定です"),822,Y+181,1.12f,Muted);
        }else if(L.paused()){
            Box(X+437,Height-242,406,215,16,Night);
            Center(TEXT("一時停止"),Width*.5f,Height-202,Paper,1.85f);
            Badge(TEXT("Enter    続ける"),466,Height-166,348,46,true);
            Badge(TEXT("R    やり直す"),466,Height-112,348,46,false);
            Center(Leave,Width*.5f,Height-46,Light,1.2f);
        }else if(L.ended()){
            const bool Ok=L.joinedCars()>0;
            const bool TimeUp=A.result==Exercise::Result::Timeout;
            const auto Tint=Ok?Teal:Peach;
            const float Y=Height-156;
            Box(X+36,Y,1208,134,16,Night);
            Rect(X+60,Y+26,4,82,Tint);
            Text(Ok?TEXT("連結成功"):TimeUp?TEXT("時間切れ"):TEXT("接触速度超過"),82,Y+18,2.25f,Tint);
            Text(Ok && L.atOkayama()?FString(TEXT("瀬戸・出雲  14両  東京行き")):Ok?FString::Printf(TEXT("%d 両編成    %s ＋ %s"),L.joinedCars(),Gt?Moving:Names[L.moving],Gt?Waiting:Names[L.standing])+(L.atYokokawa()?TEXT("    碓氷峠へ"):TEXT("")):
                TimeUp?FString::Printf(TEXT("残り %d cm    少し早めに力行"),L.centimetres()):TEXT("手前から制動し、4 km/h 以下で接触"),82,Y+75,1.36f,Paper);
            Figures(FString::FromInt(A.score()),439,Y+51,3.64f,104,Paper);
            Text(TEXT("点"),546,Y+43,1.48f,Muted);
            Text(TimeUp?TEXT("制限時間  15 秒"):FString::Printf(TEXT("接触  %.2f km/h"),A.kmh()),440,Y+83,1.28f,Light);
            Text(FString::Printf(TEXT("成功  %d / %d"),L.cleared(),L.rounds()),649,Y+32,1.59f,Paper);
            Text(L.newBest?TEXT("記録更新"):FString::Printf(TEXT("最高  %d 点"),L.best[L.pair()]),650,Y+81,1.26f,Tint);
            Badge(TEXT("Enter   もう一度"),836,Height-118,194,52,true);
            Badge(Leave,1040,Height-118,184,52,false);
        }else{
            const float Y=Height-171;
            const bool Ready=L.page==Exercise::Page::Ready;
            const auto Tint=A.tooFast()?Peach:Teal;
            Box(X+36,Y,1208,153,16,Night);
            Text(TEXT("速度"),62,Y+14,1.23f,Light);
            Text(TEXT("接触  4 以下"),144,Y+15,1.14f,Tint);
            Figures(FString::Printf(TEXT("%.2f"),A.kmh()),61,Y+68,3.24f,117,Tint);
            Text(TEXT("km/h"),186,Y+62,1.27f,Paper);
            Rect(X+62,Y+100,176,5,Edge);
            Rect(X+62,Y+100,FMath::Clamp(float(A.kmh())*22.f,.1f,176.f),5,Tint);
            Rect(X+149,Y+95,2,15,Gold);
            Rect(X+262,Y+22,1,87,Edge);
            Text(TEXT("連結まで"),289,Y+15,1.23f,Light);
            const int Cm=L.centimetres();
            Figures(Cm<100?FString::Printf(TEXT("%d"),Cm):FString::Printf(TEXT("%.2f"),Cm*.01),
                    285,Y+68,3.24f,124,Paper);
            Text(Cm<100?TEXT("cm"):TEXT("m"),417,Y+62,1.39f,Teal);
            const float Progress=FMath::Clamp(1.f-float(A.metres())*.125f,0.f,1.f);
            for(int I=0;I<=16;++I)Rect(X+290+I*21,Y+(I%2?102:98),1,I%2?5:9,Muted);
            Rect(X+290,Y+95,336,3,Edge);
            Rect(X+290,Y+95,336.f*Progress,3,Teal);
            Box(X+285+336.f*Progress,Y+89,10,15,3,Teal);
            Text(TEXT("残り時間"),505,Y+15,1.19f,Light);
            Figures(FString::Printf(TEXT("%.1f"),L.tenths()*.1),503,Y+66,2.38f,88,L.tenths()<=30?Peach:Paper);
            Text(TEXT("秒"),598,Y+55,1.22f,Muted);
            Rect(X+653,Y+22,1,87,Edge);
            Text(TEXT("マスコン"),681,Y+15,1.23f,Light);
            const int N=L.lever.notch;
            Figures(N==0?FString(TEXT("N")):FString::Printf(N>0?TEXT("P%d"):TEXT("B%d"),FMath::Abs(N)),
                679,Y+70,3.04f,84,N<0?Gold:N>0?Teal:Paper);
            Text(N==0?TEXT("中立"):N<0?TEXT("制動"):TEXT("力行"),776,Y+60,1.3f,Light);
            Badge(TEXT("↑ 力行"),924,Y+40,98,55,N>0);
            Badge(TEXT("中立"),1025,Y+40,98,55,N==0);
            Badge(TEXT("↓ 制動"),1126,Y+40,98,55,N<0);
            Text(Ready?TEXT("↑ で力行すると計測開始"):A.tooFast()?TEXT("速度超過    ↓ で制動"):A.speed==0?
                TEXT("まだ手前です    ↑ で力行"):TEXT("接触速度が低いほど高得点"),62,Y+120,1.19f,Tint);
            Text(D.WheelMode==1?TEXT("ホイール   上で力行・下で制動"):D.WheelMode==2?
                TEXT("ホイール   下で力行・上で制動"):TEXT("↑ ↓  同時で中立"),437,Y+120,1.17f,Light);
            Text(Gt?TEXT("V  視点切替     Esc  戻る      Enter  ポーズ"):TEXT("V  視点切替     Esc  車両選択      Enter  ポーズ"),870,Y+120,1.16f,Light);
        }
        return;
    }
