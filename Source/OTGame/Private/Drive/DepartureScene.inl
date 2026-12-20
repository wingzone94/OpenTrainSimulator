        // The train is a live UE gallery mesh. Keep its windows and lights
        // outside the navigation column at 16:9 and on wider desktops.
        const auto& Board=D.Home;
        const bool Routes=Board.routes();
        const float X=FMath::Max(48.f,.049f*Width), Y=(Height-720.f)*.5f;
        const float Split=X+(Routes?493.f:339.f);
        const FLinearColor Midnight(.0026f,.009f,.019f),Lead(.009f,.028f,.051f);
        const FLinearColor Sea(.128f,.914f,.753f),Secondary(.55f,.679f,.76f);
        Rect(0,0,Split,Height,FLinearColor(.0026f,.009f,.019f,.965f));
        // Interpolate per vertex. Rectangular alpha bands were conspicuous
        // against the sky and left gaps when the back buffer changed size.
        TArray<FCanvasUVTri> Fade;
        Fade.Reserve(24);
        auto Tint=[](float Q) {
            return FLinearColor(.0026f,.009f,.019f,.965f*(1.f-Q*Q*(3.f-2.f*Q)));
        };
        for(int i=0;i<12;++i) {
            const float Left=(Split+25.f*i)*Scale,Right=Left+25.f*Scale;
            const auto A=Tint(i/12.f),B=Tint((i+1)/12.f);
            FCanvasUVTri Top{},Bottom{};
            Top.V0_Pos=FVector2D(Left,0);Top.V1_Pos=FVector2D(Right,0);Top.V2_Pos=FVector2D(Left,H);
            Top.V0_Color=Top.V2_Color=A;Top.V1_Color=B;
            Bottom.V0_Pos=Top.V2_Pos;Bottom.V1_Pos=Top.V1_Pos;Bottom.V2_Pos=FVector2D(Right,H);
            Bottom.V0_Color=A;Bottom.V1_Color=Bottom.V2_Color=B;
            Top.V0_UV=Top.V1_UV=Top.V2_UV=Bottom.V0_UV=Bottom.V1_UV=Bottom.V2_UV=FVector2D::ZeroVector;
            Fade.Add(Top);Fade.Add(Bottom);
        }
        FCanvasTriangleItem Veil(Fade,GWhiteTexture);
        Veil.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(Veil);
        const TCHAR* Families[]={TEXT("113系"),TEXT("E217系"),TEXT("E235系1000番台")};
        auto BoldText=[&](const FString& Text,float Px,float Py,FLinearColor Color,float Pt) {
            WriteGlyphs(Text,Px*Scale,Py*Scale,Color,Face(Pt,Mode->SpeedFont));
        };
        auto Line=[&](float A,float B,float C,float E,FLinearColor Color,float T) {
            DrawLine(A*Scale,B*Scale,C*Scale,E*Scale,Color,T*Scale);
        };
        auto Mark=[&](float A,float B) {
            // Rail profile with a split running line.
            for (int i=0;i<2;++i) Line(A+i*13,B+21,A+i*13+10,B,Sea,3.4f);
            Line(A+4,B+13,A+19,B+13,Sea,2.7f);
            Line(A+11,B+6,A+22,B+6,Sea,2.7f);
        };
        Mark(X+1,Y+46);
        BoldText(TEXT("OPENTRAIN    /    SIMULATOR"),X+38,Y+48,Paper,1.1f);
        if (!Routes) {
            BoldText(TEXT("OpenTrain"),X-4,Y+133,Paper,5.06f);
            BoldText(TEXT("Simulator"),X-4,Y+200,Paper,5.06f);
            Label(TEXT("横須賀線・総武快速線・相鉄本線"),X+1,Y+282,Secondary,1.32f);
            Label(TEXT("ハピラインふくい   敦賀 → 福井 → 大聖寺"),X+1,Y+310,Secondary,1.15f);
            const TCHAR* Options[]={TEXT("運転を再開"),TEXT("ダイヤ選択"),TEXT("設定"),TEXT("終了")};
            const TCHAR* Captions[]={TEXT("RESUME"),TEXT("ROUTES"),TEXT("SETTINGS"),TEXT("EXIT")};
            const float Base=Y+(Board.resume?341.f:365.f);
            for (int i=0;i<Board.count();++i) {
                const int Id=i+(Board.resume?0:1);
                const float Top=Base+i*61.f;
                const bool Chosen=Board.choice==i;
                if (Chosen) Box(X-1,Top,314,52,9,Sea);
                else Rect(X,Top+55,312,1,FLinearColor(.35f,.47f,.62f,.22f));
                Label(Options[Id],X+19,Top+12,Chosen?Midnight:Paper,1.59f);
                Label(Captions[Id],X+175,Top+19,Chosen?Lead:Secondary,1.f);
                if(Chosen) {
                    Line(X+282,Top+20,X+288,Top+26,Midnight,2);
                    Line(X+288,Top+26,X+282,Top+32,Midnight,2);
                }
            }
        } else {
            Label(TEXT("ダイヤ選択"),X-2,Y+78,Paper,2.3f);
            const auto& Trip=Board.current();
            auto OptionText=[&](int Field,int Option)->FString {
                if(Field==0 && Option==3)return TEXT("ハピラインふくい   敦賀発・JR共用");
                if(Field && Board.line()==3)return Field==2?TEXT("521系  2両"):
                    Option?TEXT("快速 1023M   福井行"):TEXT("普通   大聖寺行");
                if(Field==0)return Option==0?TEXT("横須賀線・総武快速線と直通先"):
                    Option==1?TEXT("相鉄本線   海老名 → 横浜"):TEXT("相鉄本線   横浜 → 海老名");
                if(Board.line()){
                    const char* ValueSO=Field==1?ot::game::sotetsu::Types[Option]:ot::game::sotetsu::Stock[Option];
                    FString ResultSO(UTF8_TO_TCHAR(ValueSO));
                    if(Field==2 && Option>=ot::game::sotetsu::RegularStocks)
                        ResultSO+=FString::Printf(TEXT("   %d両"),ot::game::tokyu::Fleet[Option-ot::game::sotetsu::RegularStocks].cars);
                    return ResultSO;
                }
                const auto& T=Board.services[Option];
                return U(T.origin)+TEXT(" → ")+U(T.end)+TEXT("    ")+(T.mixed?TEXT("113＋E217"):Families[T.series]);
            };
            for(int i=0;i<Board.fields()-1;++i) {
                const float Top=Y+158+i*88;
                Label(i==0?TEXT("路線・方向"):i==2?TEXT("車両"):Board.line()?TEXT("種別"):TEXT("運転する列車"),
                      X,Top-24,Secondary,1.05f);
                Box(X,Top,456,55,9,Board.field==i?Sea:Lead);
                const auto OptionInk=Board.field==i?Midnight:Paper;
                Label(OptionText(i,Board.value(i)),X+15,Top+15,OptionInk,1.23f);
                Line(X+419,Top+24,X+427,Top+32,OptionInk,2);
                Line(X+427,Top+32,X+435,Top+24,OptionInk,2);
            }
            Label(FString::Printf(TEXT("%d両   /   %d駅   /   約%d分"),Trip.cars,Trip.stops,(Trip.seconds+30)/60),X,Y+421,Paper,1.37f);
            if(Board.line()) {
                Label(TEXT("試作ダイヤ   ・   速度・信号は暫定"),X,Y+463,Gold,1.13f);
                const int Kind=Board.value(1);
                Label(Board.line()==3?(Kind?TEXT("08:04 敦賀 → 08:45 福井   54 km"):TEXT("敦賀 → 大聖寺   84.3 km")):Kind==1?TEXT("旧急行の停車駅を使用"):Kind==2 && Board.line()==2?
                      TEXT("下り通勤急行はゲーム用の設定"):Board.value(2)==0?
                      TEXT("E233系の横浜発着はゲーム用の設定"):ot::game::sotetsu::through(Trip.slot)?
                      TEXT("東急車の特急  ・  年代をまたぐゲーム用の運用"):TEXT("時刻と配車はゲーム用の設定"),X,Y+489,Secondary,1.02f);
            }
            const bool Ready=Board.field==Board.fields()-1;
            Box(X,Y+527,456,57,10,Ready?Sea:Lead);
            Center(TEXT("運転開始"),X+228,Y+555,Ready?Midnight:Sea,1.53f);
            Label(TEXT("‹   タイトルに戻る"),X+6,Y+611,Secondary,1.21f);
            if(Board.open>=0) {
                const float Top=Y+217+Board.open*88;
                const int N=Board.options(Board.open), First=Board.firstOption(),Rows=FMath::Min(6,N);
                Box(X-4,Top-4,464,Rows*39+8,8,Midnight);
                for(int r=0;r<Rows;++r) {
                    const int I=First+r;
                    Box(X,Top+39*r,456,38,4,Board.option==I?Sea:Lead);
                    Label(OptionText(Board.open,I),X+14,Top+9+39*r,Board.option==I?Midnight:Paper,1.1f);
                }
                if(N>Rows)Rect(X+448,Top+39.f*Rows*First/N,4,39.f*Rows*Rows/N,Secondary);
            }
        }
        if (!D.Status.IsEmpty())Label(D.Status,X,Y+(Routes?642.f:606.f),Gold,1.12f);
        Rect(0,Height-53,Width,53,FLinearColor(.0026f,.009f,.019f,.94f));
        Label(TEXT("クリックで選択・決定    /    ↑ ↓  選択    Enter  決定    Esc  戻る"),X,Height-36,Paper,1.13f);
