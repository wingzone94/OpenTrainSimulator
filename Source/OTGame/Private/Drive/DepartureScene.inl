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
        BoldText(TEXT("BETA 5"),X+275,Y+48,Sea,1.08f);
        if (!Routes) {
            BoldText(TEXT("OpenTrain"),X-4,Y+104,Paper,5.06f);
            BoldText(TEXT("Simulator"),X-4,Y+171,Paper,5.06f);
            Label(TEXT("横須賀線・総武快速線・成田線"),X+1,Y+253,Secondary,1.19f);
            Label(TEXT("相鉄本線・ハピラインふくい"),X+1,Y+277,Secondary,1.19f);
            Label(TEXT("御殿場線・根岸線・宇野みなと線"),X+1,Y+301,Secondary,1.19f);
            const TCHAR* Options[]={TEXT("運転を再開"),TEXT("ダイヤ選択"),TEXT("連結ゲーム"),TEXT("設定"),TEXT("終了")};
            const TCHAR* Captions[]={TEXT("RESUME"),TEXT("ROUTES"),TEXT("COUPLING"),TEXT("SETTINGS"),TEXT("EXIT")};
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
            Label(Board.byRoute && Board.open==0?TEXT("路線を選択"):TEXT("ダイヤ選択"),X-2,Y+78,Paper,2.3f);
            const auto& Trip=Board.preview();
            // Keep the live selection visible while any picker is open.
            // The far end of a through train is distinct from the end of service.
            const float CardX=Width-X-556.f,CardY=Y+34.f;
            Box(CardX,CardY,556,86,13,FLinearColor(.004f,.016f,.033f,.93f));
            Rect(CardX+154,CardY+17,1,52,FLinearColor(.15f,.31f,.39f));
            Rect(CardX+390,CardY+17,1,52,FLinearColor(.15f,.31f,.39f));
            Label(TEXT("種別"),CardX+21,CardY+12,Secondary,1.09f);
            Label(TEXT("行き先"),CardX+176,CardY+12,Secondary,1.09f);
            Label(TEXT("天気"),CardX+411,CardY+12,Secondary,1.09f);
            const FString DisplayClass=UTF8_TO_TCHAR(Trip.kind());
            const FString DisplayEnd=UTF8_TO_TCHAR(Trip.destination());
            const FString SelectedSky=UTF8_TO_TCHAR(ot::weather::get(Board.forecast).label);
            FitField(DisplayClass,CardX+20,CardY+54,1.81f,118.f,Sea,Mode->BodyFont);
            FitName(DisplayEnd+TEXT(" 行"),CardX+175,CardY+54,1.92f,203.f);
            FitField(SelectedSky,CardX+410,CardY+54,1.81f,99.f,Paper,Mode->BodyFont);
            // A small vector symbol remains legible at both 720p and 1080p.
            const float IconX=CardX+518,IconY=CardY+45;
            const auto SkyInk=Board.forecast==EOTWeather::Clear || Board.forecast==EOTWeather::Thunderstorm?Gold:
                Board.forecast==EOTWeather::Rain?FLinearColor(.34f,.7f,1.f):Paper;
            auto Stroke=[&](float X1,float Y1,float X2,float Y2){
                Line(IconX+X1,IconY+Y1,IconX+X2,IconY+Y2,SkyInk,1.85f);
            };
            if(Board.forecast==EOTWeather::Clear || Board.forecast==EOTWeather::Snow){
                const bool Sun=Board.forecast==EOTWeather::Clear;
                const int Arms=Sun?8:6;
                if(Sun)Box(IconX-6,IconY-6,12,12,6,SkyInk);
                for(int i=0;i<Arms;++i){
                    const float A=2.f*PI*float(i)/float(Arms)+PI*.5f;
                    const float Hx=FMath::Cos(A),Hy=FMath::Sin(A);
                    Stroke(Sun?10*Hx:0.f,Sun?10*Hy:0.f,15*Hx,15*Hy);
                    if(!Sun)for(const float Fork:{-4.f,4.f})Stroke(10*Hx,10*Hy,6*Hx-Fork*Hy,6*Hy+Fork*Hx);
                }
            }else{
                const float Base=IconY+(Board.forecast==EOTWeather::Cloudy?3.f:-4.f);
                Box(IconX-16,Base-7,32,13,6,SkyInk);
                Box(IconX-8,Base-14,17,18,8,SkyInk);
                if(Board.forecast==EOTWeather::Rain){
                    for(int i=-1;i<=1;++i)Stroke(8*i+1,6,8*i-2,13);
                }else if(Board.forecast==EOTWeather::Thunderstorm){
                    Stroke(1,5,-4,10);Stroke(-4,10,3,10);Stroke(3,10,-2,16);
                }
            }
            auto OptionText=[&](int Field,int Option)->FString {
                if(Field==Board.weatherField())return FString(UTF8_TO_TCHAR(ot::weather::Choices[Option].label));
                if(Board.byRoute){
                    if(Field==0){
                        const auto Id=Board.groupAt(Option);
                        return FString::Printf(TEXT("%s    ・    %d 件"),UTF8_TO_TCHAR(Board.names[Id]),Board.rows(Id));
                    }
                    const auto& Entry=Board.services[Board.tripAt(Board.routeOf(Trip),Option)];
                    const auto* Stock=ot::game::expansion::atSlot(Entry.slot);
                    FString Name;
                    if(Entry.mixed)Name=TEXT("113＋E217");
                    else if(Stock && Stock->model>=0)Name=UTF8_TO_TCHAR(ot::game::expansion::Drivers[Stock->model].name);
                    else if(ot::game::sotetsu::active(Entry.serviceId))
                        Name=UTF8_TO_TCHAR(ot::game::sotetsu::Stock[ot::game::sotetsu::modelOf(Entry.slot)]);
                    else if(Entry.series<3)Name=Families[Entry.series];
                    else Name=TEXT("521系");
                    const int Minutes=(Entry.departure/60)%1440;
                    const FString Time=Entry.departure>0?FString::Printf(TEXT("%02d:%02d  "),Minutes/60,Minutes%60):FString();
                    const FString Type=Entry.slot==ot::game::hapi::Rapid?TEXT("快速1023M"):UTF8_TO_TCHAR(Entry.kind());
                    const int Task=ot::game::UnoCoupling::task(Entry.serviceId);
                    const FString Extra=Task<0?FString():Task==0?TEXT("  ・  国府津で連結"):TEXT("  ・  御殿場で連結");
                    return Time+Type+TEXT("   ")+U(Entry.origin)+TEXT(" → ")+UTF8_TO_TCHAR(Entry.destination())+TEXT("   ")+Name+Extra;
                }
                if(Field==0 && Option>=4) {
                    if(Option==4)return TEXT("御殿場線   国府津 → 沼津");
                    if(Option==5)return TEXT("根岸線   大船 → 横浜");
                    return TEXT("宇野みなと線   岡山 → 宇野");
                }
                if(Field && Board.line()>=4){
                    if(Field==1){
                        if(Board.line()==4)return TEXT("普通   沼津行");
                        if(Board.line()==6)return TEXT("普通   宇野行");
                        return Option==0?TEXT("各駅停車   大宮行"):Option==1?
                            TEXT("各駅停車   南浦和行"):TEXT("横浜線直通   八王子行");
                    }
                    const auto* Work=ot::game::expansion::atSlot(ot::game::expansion::selection(Board.line(),Board.value(1),Option));
                    if(!Work)return FString();
                    const auto& Stock=ot::game::expansion::Drivers[Work->model];
                    if(Board.line()==6)return FString::Printf(TEXT("%s   %d両   %02d:%02d発"),
                        UTF8_TO_TCHAR(Stock.name),Stock.cars,Work->minute/60,Work->minute%60);
                    return FString::Printf(TEXT("%s   %d両"),UTF8_TO_TCHAR(Stock.name),Stock.cars);
                }
                if(Field==0 && Option==3)return TEXT("ハピラインふくい   敦賀発・JR共用");
                if(Field && Board.line()==3)return Field==2?TEXT("521系  2両"):
                    Option?TEXT("快速 1023M   福井行"):TEXT("普通   大聖寺行");
                if(Field==0)return Option==0?TEXT("横須賀線・総武快速線・成田線ほか"):
                    Option==1?TEXT("相鉄本線   海老名 → 横浜"):TEXT("相鉄本線   横浜 → 海老名");
                if(Board.line()){
                    const char* ValueSO=Field==1?ot::game::sotetsu::Types[Option]:ot::game::sotetsu::Stock[Option];
                    FString ResultSO(UTF8_TO_TCHAR(ValueSO));
                    if(Field==2 && Option>=ot::game::sotetsu::RegularStocks)
                        ResultSO+=FString::Printf(TEXT("   %d両"),ot::game::tokyu::Fleet[Option-ot::game::sotetsu::RegularStocks].cars);
                    return ResultSO;
                }
                const auto& T=Board.services[Board.mainRow(Option)];
                if(T.slot==ot::game::expansion::AirportSlot)return TEXT("久里浜 → 成田空港   快速   E235系");
                if(T.slot==ot::game::expansion::AbikoSlot)return TEXT("我孫子 → 成田   E131系0番台");
                return U(T.origin)+TEXT(" → ")+U(T.end)+TEXT("    ")+(T.mixed?TEXT("113＋E217"):Families[T.series]);
            };
            for(int i=0;i<Board.fields()-1;++i) {
                if(Board.byRoute && Board.open>=0 && i>Board.open)break;
                const float Top=Y+Board.top(i);
                Label(i==Board.weatherField()?TEXT("天気"):i==0?TEXT("路線"):Board.byRoute?TEXT("ダイヤ  ・  車両"):i==2?TEXT("車両"):Board.line()>=4?TEXT("種別・行先"):Board.line()?TEXT("種別"):TEXT("運転する列車"),
                      X,Top-24,Secondary,1.05f);
                Box(X,Top,456,Board.height,9,Board.field==i?Sea:Lead);
                const auto OptionInk=Board.field==i?Midnight:Paper;
                FitField(OptionText(i,(Board.byRoute && Board.open==i)?Board.option:Board.value(i)),X+15,Top+Board.height*.5f,1.23f,382.f,OptionInk,Mode->BodyFont);
                Line(X+419,Top+21,X+427,Top+29,OptionInk,2);
                Line(X+427,Top+29,X+435,Top+21,OptionInk,2);
            }
            if(!Board.byRoute || Board.open<0){
            Label(FString::Printf(TEXT("%d両   /   %d駅   /   約%d分"),Trip.cars,Trip.stops,(Trip.seconds+30)/60),X,Y+443,Paper,1.31f);
            if(const auto* Work=ot::game::expansion::atSlot(Trip.slot)){
                const auto* Road=ot::game::expansion::get(Work->route);
                const FString RunSummary=FString::Printf(TEXT("%02d:%02d発    %s → %s    %.1f km"),
                    Work->minute/60,Work->minute%60,*U(Trip.origin),*U(Trip.end),double(Road->length()+Road->offset())*.001);
                FitField(RunSummary,X,Y+483,1.12f,450.f,Secondary,Mode->CaptionFont);
                if(Board.line()==6)FitField(U(ot::game::expansion::unoEdition(Work->model))+TEXT("   ・   速度と信号は暫定"),
                    X,Y+500,1.10f,450.f,Gold,Mode->CaptionFont);
                else Label(Board.line()==5?TEXT("横浜まで運転   ・   速度と信号は暫定"):
                    Trip.slot==ot::game::expansion::AbikoSlot?TEXT("ゲーム用の車両運用   ・   速度と信号は暫定"):
                    TEXT("試作ダイヤ   ・   速度と信号は暫定"),X,Y+500,Gold,1.10f);
            }else if(Board.line()) {
                Label(TEXT("試作ダイヤ   ・   速度・信号は暫定"),X,Y+473,Gold,1.13f);
                const int Kind=Board.line()==3?int(Trip.slot==ot::game::hapi::Rapid):ot::game::sotetsu::kindOf(Trip.slot);
                Label(Board.line()==3?(Kind?TEXT("08:04 敦賀 → 08:45 福井   54 km"):TEXT("敦賀 → 大聖寺   84.3 km")):Kind==1?TEXT("旧急行の停車駅を使用"):Kind==2 && Board.line()==2?
                      TEXT("下り通勤急行はゲーム用の設定"):ot::game::sotetsu::modelOf(Trip.slot)==0?
                      TEXT("E233系の横浜発着はゲーム用の設定"):ot::game::sotetsu::through(Trip.slot)?
                      TEXT("東急車の特急  ・  年代をまたぐゲーム用の運用"):TEXT("時刻と配車はゲーム用の設定"),X,Y+500,Secondary,1.02f);
            }
            if(!Board.line() && !ot::game::expansion::atSlot(Trip.slot)){
                FitField(U(Trip.origin)+TEXT(" → ")+U(Trip.end),X,Y+483,1.15f,450.f,Secondary,Mode->BodyFont);
                Label(TEXT("試作ダイヤ   ・   速度と信号は暫定"),X,Y+500,Gold,1.10f);
            }
            const bool Ready=Board.field==Board.fields()-1;
            Box(X,Y+Board.startTop,456,Board.startHeight,10,Ready?Sea:Lead);
            Center(TEXT("運転開始"),X+228,Y+Board.startTop+Board.startHeight*.5f,Ready?Midnight:Sea,1.53f);
            Label(TEXT("‹   タイトルに戻る"),X+6,Y+Board.backTop+9,Secondary,1.21f);
            const int Task=ot::game::UnoCoupling::task(Trip.serviceId);
            if(Task>=0 && Board.open<0){
                Box(CardX+240,Y+578,316,61,10,Midnight);
                Center(Task==0?TEXT("J    国府津で連結を練習"):TEXT("J    御殿場で連結を練習"),
                    CardX+398,Y+608,Sea,1.41f);
            }
            }
            if(Board.open>=0) {
                const float Top=Y+Board.listTop(Board.open),Step=Board.rowHeight;
                const int N=Board.options(Board.open), First=Board.firstOption(),Rows=Board.visibleOptions();
                Box(X-4,Top-4,464,Rows*Step+8,8,Midnight);
                for(int r=0;r<Rows;++r) {
                    const int I=First+r;
                    Box(X,Top+Step*r,456,Step-1,4,Board.option==I?Sea:Lead);
                    FitField(OptionText(Board.open,I),X+14,Top+Step*(r+.5f),1.12f,419.f,Board.option==I?Midnight:Paper,Mode->BodyFont);
                }
                if(N>Rows)Rect(X+448,Top+Step*Rows*First/N,4,Step*Rows*Rows/N,Secondary);
            }
        }
#include "StockPreviewView.inl"
        if (!D.Status.IsEmpty())Label(D.Status,X,Y+(Routes?642.f:638.f),Gold,1.12f);
        Rect(0,Height-53,Width,53,FLinearColor(.0026f,.009f,.019f,.94f));
        Label(TEXT("クリックで選択・決定    /    ↑ ↓  選択    Enter  決定    Esc  戻る"),X,Height-36,Paper,1.13f);
