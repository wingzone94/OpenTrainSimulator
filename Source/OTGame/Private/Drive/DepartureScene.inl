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
            Label(TEXT("横須賀線・総武快速線"),X+1,Y+287,Secondary,1.44f);
            const TCHAR* Options[]={TEXT("運転を再開"),TEXT("路線選択"),TEXT("設定"),TEXT("終了")};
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
            Label(TEXT("路線選択"),X-2,Y+81,Paper,2.47f);
            Label(TEXT("出発駅    /    路線"),X+1,Y+136,Sea,1.16f);
            Label(TEXT("行先"),X+179,Y+136,Secondary,1.16f);
            Label(TEXT("車両"),X+333,Y+136,Secondary,1.16f);
            const int First=FMath::Clamp(Board.selection-5,0,FMath::Max(0,int(Board.services.size())-10));
            for (int i=First;i<FMath::Min(int(Board.services.size()),First+10);++i) {
                const auto& Trip=Board.services[i];
                const bool Chosen=i==Board.selection;
                const float Top=Y+162+(i-First)*44;
                if (Chosen)Box(X-10,Top,472.f,41.f,8.f,Sea);
                else Rect(X,Top+42,453,1,FLinearColor(.365f,.53f,.66f,.155f));
                const bool OrigId=NumberIcon(Trip.origin,X,Top+7,27,true);
                const bool EndId=NumberIcon(Trip.end,X+179,Top+6,29,true);
                Label(U(Trip.origin),X+(OrigId?34.f:2.f),Top+10,Chosen?Midnight:Paper,1.15f);
                Label(Trip.slot==0?TEXT("試作"):U(Trip.corridor()),X+101,Top+12,Chosen?Lead:Secondary,.96f);
                Label(U(Trip.end),X+(EndId?215.f:179.f),Top+9,Chosen?Midnight:Paper,1.48f);
                Label(Trip.mixed?TEXT("113＋E217"):Families[Trip.series],X+333,Top+13,Chosen?Lead:Secondary,1.04f);
            }
            const auto& Trip=Board.current();
            if(First>0)Center(TEXT("↑"),X+456,Y+145,Sea,1.28f);
            if(First+10<int(Board.services.size()))Center(TEXT("↓"),X+456,Y+618,Sea,1.28f);
            Label(FString::Printf(TEXT("%d両   /   %d駅   /   約%d分"),Trip.cars,Trip.stops,(Trip.seconds+30)/60),
                  X,Y+613,Sea,1.16f);
        }
        if (!D.Status.IsEmpty())Label(D.Status,X,Y+(Routes?642.f:606.f),Gold,1.12f);
        Rect(0,Height-53,Width,53,FLinearColor(.0026f,.009f,.019f,.94f));
        Label(Routes?TEXT("↑ ↓  選択    Enter  開始    Esc  戻る    1～3  千葉行    4～6  久里浜行    0  東京行"):
                     TEXT("↑ ↓  選択    Enter  決定    O  設定    1  久里浜 → 千葉    4  千葉 → 久里浜    0  逗子 → 東京"),X,Height-36,Paper,1.13f);
        const FString Tag=Routes?FString::Printf(TEXT("%02d   /   %02d"),Board.selection+1,int(Board.services.size())):TEXT("E235系1000番台");
        Center(Tag,Width-X-63,Height-26,Sea,1.15f);
