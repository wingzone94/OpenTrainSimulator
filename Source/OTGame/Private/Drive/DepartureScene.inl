        // The train is a live UE gallery mesh. Keep its windows and lights
        // outside the navigation column at 16:9 and on wider desktops.
        const auto& Board=D.Home;
        const bool Routes=Board.routes();
        const float X=FMath::Max(48.f,.049f*Width), Y=(Height-720.f)*.5f;
        const float Split=X+(Routes?float(Board.width)+22.f:339.f);
        const float Fall=Routes?11.f:25.f;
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
            const float Left=(Split+Fall*i)*Scale,Right=Left+Fall*Scale;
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
        BoldText(TEXT("BETA 9"),X+275,Y+48,Sea,1.08f);
        if (!Routes) {
            BoldText(TEXT("OpenTrain"),X-4,Y+104,Paper,5.06f);
            BoldText(TEXT("Simulator"),X-4,Y+171,Paper,5.06f);
            Label(TEXT("横須賀線・総武快速線・成田線"),X+1,Y+253,Secondary,1.19f);
            Label(TEXT("相鉄本線・ハピラインふくい"),X+1,Y+277,Secondary,1.19f);
            Label(TEXT("御殿場線・根岸線・宇野みなと線・信越方面"),X+1,Y+301,Secondary,1.19f);
            const TCHAR* Options[]={TEXT("運転を再開"),TEXT("ダイヤ選択"),TEXT("連結ゲーム"),TEXT("設定")};
            const TCHAR* Captions[]={TEXT("RESUME"),TEXT("ROUTES"),TEXT("COUPLING"),TEXT("SETTINGS")};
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
            using BoardType=ot::game::DepartureBoard;
            const auto& Trip=Board.current();
            const auto RouteLine=Board.line();
            auto Tinted=[](unsigned Rgb){return FLinearColor::FromSRGBColor(FColor((Rgb>>16)&255,(Rgb>>8)&255,Rgb&255));};
            auto StockName=[&](const ot::game::Departure& Entry)->FString {
                const auto* Stock=ot::game::expansion::atSlot(Entry.slot);
                if(Entry.mixed)return TEXT("113系＋E217系");
                if(Stock && Stock->model!=-1)return UTF8_TO_TCHAR(ot::game::expansion::stockName(Stock->model));
                if(ot::game::sotetsu::active(Entry.serviceId))
                    return UTF8_TO_TCHAR(ot::game::sotetsu::Stock[ot::game::sotetsu::modelOf(Entry.slot)]);
                return Entry.series<3?FString(Families[Entry.series]):FString(TEXT("521系"));
            };
            auto Clock=[](int Seconds){const int M=(Seconds/60)%1440;return FString::Printf(TEXT("%02d:%02d"),M/60,M%60);};
            // Small vector symbols remain legible at both 720p and 1080p.
            auto SkyIcon=[&](EOTWeather Kind,float IconX,float IconY,FLinearColor Ink){
                auto Stroke=[&](float X1,float Y1,float X2,float Y2){Line(IconX+X1,IconY+Y1,IconX+X2,IconY+Y2,Ink,1.85f);};
                if(Kind==EOTWeather::Clear || Kind==EOTWeather::Snow){
                    const bool Sun=Kind==EOTWeather::Clear;
                    const int Arms=Sun?8:6;
                    if(Sun)Box(IconX-5,IconY-5,10,10,5,Ink);
                    for(int i=0;i<Arms;++i){
                        const float A=2.f*PI*float(i)/float(Arms)+PI*.5f;
                        const float Hx=FMath::Cos(A),Hy=FMath::Sin(A);
                        Stroke(Sun?8*Hx:0.f,Sun?8*Hy:0.f,12*Hx,12*Hy);
                        if(!Sun)for(const float Fork:{-3.f,3.f})Stroke(8*Hx,8*Hy,5*Hx-Fork*Hy,5*Hy+Fork*Hx);
                    }
                }else{
                    const float Base=IconY+(Kind==EOTWeather::Cloudy?3.f:-3.f);
                    Box(IconX-13,Base-6,26,11,5,Ink);
                    Box(IconX-7,Base-12,14,15,7,Ink);
                    if(Kind==EOTWeather::Rain)for(int i=-1;i<=1;++i)Stroke(7*i+1,5,7*i-2,11);
                    else if(Kind==EOTWeather::Thunderstorm){Stroke(1,4,-3,8);Stroke(-3,8,3,8);Stroke(3,8,-1,13);}
                }
            };
            Label(TEXT("路線とダイヤ"),X-2,Y+76,Paper,2.0f);
            Box(X+Board.backLeft,Y+Board.backTop,100,Board.backHeight,8,Lead);
            Center(TEXT("‹  戻る"),X+Board.backLeft+50,Y+Board.backTop+Board.backHeight*.5f,Paper,1.12f);

            const float AreaStep=float(Board.width)/Board.Areas;
            for(int i=0;i<Board.Areas;++i){
                const bool On=Board.area==i;
                Box(X+AreaStep*i,Y+Board.areaTop,AreaStep-5,Board.areaHeight,8,On?Paper:Lead);
                Center(UTF8_TO_TCHAR(BoardType::areas[i]),X+AreaStep*(i+.5f)-2.5f,Y+Board.areaTop+Board.areaHeight*.5f,On?Midnight:Secondary,1.08f);
            }
            auto Slider=[&](float Px,int First,int Shown,int Total,float Span){
                if(Total<=Shown)return;
                Rect(Px,Y+Board.listTop,3,Span,FLinearColor(.35f,.47f,.62f,.22f));
                Rect(Px,Y+Board.listTop+Span*First/Total,3,Span*Shown/Total,Secondary);
            };
            // The column holding the cursor is filled. The other one keeps a
            // plain outline of the same choice, so the path stays readable.
            const bool AtLines=Board.pane==BoardType::Pane::Lines;
            const auto Lines=Board.lines();
            const int LineBase=Board.firstLine();
            for(int r=0;r<Board.lineRows && LineBase+r<int(Lines.size());++r){
                const auto Id=Lines[LineBase+r];
                const auto& Info=BoardType::info[Id];
                const float Top=Y+Board.listTop+r*Board.lineHeight;
                const bool On=Id==RouteLine;
                const FLinearColor Fill=On?(AtLines?Sea:FLinearColor(.026f,.09f,.125f)):Lead;
                Box(X,Top,Board.lineWidth-7,Board.lineHeight-4,7,Fill);
                Box(X+7,Top+8,5,Board.lineHeight-20,2,Tinted(Info.rgb));
                FitField(UTF8_TO_TCHAR(Info.name),X+21,Top+15,1.2f,212.f,On && AtLines?Midnight:Paper,Mode->BodyFont);
                FitField(UTF8_TO_TCHAR(Info.span),X+21,Top+32,.95f,212.f,On && AtLines?Lead:Secondary,Mode->CaptionFont);
            }
            Slider(X+Board.lineWidth-4,LineBase,Board.lineRows,int(Lines.size()),Board.lineRows*Board.lineHeight-4);

            const auto Trains=Board.trains(RouteLine);
            const int TrainBase=Board.firstTrain();
            const float TrainX=X+Board.trainLeft,TrainW=float(Board.width-Board.trainLeft);
            for(int r=0;r<Board.trainRows && TrainBase+r<int(Trains.size());++r){
                const int Row=Trains[TrainBase+r];
                const auto& Entry=Board.services[Row];
                const float Top=Y+Board.listTop+r*Board.trainHeight;
                const bool On=Row==Board.selection,Lit=On && Board.pane==BoardType::Pane::Trains;
                Box(TrainX,Top,TrainW-7,Board.trainHeight-5,8,On?(Lit?Sea:FLinearColor(.026f,.09f,.125f)):Lead);
                // Some older workings have no clock time. Show how long they take.
                if(Entry.departure>0)BoldText(Clock(Entry.departure),TrainX+13,Top+16,Lit?Midnight:Paper,1.62f);
                else FitField(FString::Printf(TEXT("約%d分"),(Entry.seconds+30)/60),TrainX+13,Top+29,1.36f,70.f,Lit?Midnight:Paper,Mode->BodyFont);
                const int Task=ot::game::UnoCoupling::task(Entry.serviceId);
                const FString Class=UTF8_TO_TCHAR(Entry.kind());
                const bool Fast=Class!=TEXT("普通") && Class!=TEXT("各駅停車");
                Box(TrainX+88,Top+8,66,21,5,Lit?Midnight:Fast?FLinearColor(.55f,.09f,.045f):FLinearColor(.07f,.17f,.24f));
                Center(Class,TrainX+121,Top+18.5f,Paper,Class.Len()>3?.98f:1.08f);
                FitField(UTF8_TO_TCHAR(Entry.destination())+FString(TEXT(" 行")),TrainX+163,Top+19,1.36f,TrainW-(Task>=0?234.f:184.f),Lit?Midnight:Paper,Mode->BodyFont);
                FString Detail=U(Entry.origin)+TEXT("発  ")+StockName(Entry)+FString::Printf(TEXT("  %d両"),Entry.cars);
                if(Entry.departure>0)Detail+=FString::Printf(TEXT("  約%d分"),(Entry.seconds+30)/60);
                if(Task>=0){
                    Box(TrainX+TrainW-62,Top+9,46,19,5,Gold);
                    Center(TEXT("連結"),TrainX+TrainW-39,Top+18.5f,Midnight,1.f);
                }
                FitField(Detail,TrainX+88,Top+42,1.06f,TrainW-106.f,Lit?Lead:Secondary,Mode->CaptionFont);
            }
            Slider(X+Board.width-4,TrainBase,Board.trainRows,int(Trains.size()),Board.trainRows*Board.trainHeight-5);

            for(int i=0;i<ot::weather::Count;++i){
                const auto& Sky=ot::weather::Choices[i];
                const bool On=Sky.kind==Board.forecast;
                const float Left=X+i*Board.weatherWidth;
                Box(Left,Y+Board.weatherTop,Board.weatherWidth-5,Board.weatherHeight,7,On?Paper:Lead);
                SkyIcon(Sky.kind,Left+17,Y+Board.weatherTop+21,On?Midnight:Secondary);
                FitField(UTF8_TO_TCHAR(Sky.label),Left+34,Y+Board.weatherTop+21,.98f,26.f,On?Midnight:Paper,Mode->CaptionFont);
            }
            Box(X+Board.startLeft,Y+Board.startTop,Board.width-Board.startLeft,Board.startHeight,10,Sea);
            Center(Board.from>0 && Board.from<int(Trip.calls.size())?U(Trip.calls[Board.from])+TEXT("駅から運転"):FString(TEXT("この列車を運転")),X+(Board.startLeft+Board.width)*.5f,Y+Board.startTop+Board.startHeight*.5f,Midnight,1.45f);

            // Facts and calling points of the highlighted train.
            const float CardW=ot::game::cardWidth(Width,Width-X),CardX=Width-X-CardW,CardY=Y+Board.cardTop;
            Box(CardX,CardY,CardW,Board.cardHeight,13,FLinearColor(.004f,.016f,.033f,.93f));
            const auto* Work=ot::game::expansion::atSlot(Trip.slot);
            FString Facts=FString::Printf(TEXT("%d両    %d駅に停車    約%d分"),Trip.cars,Trip.stops,(Trip.seconds+30)/60);
            if(Work){
                const auto* Road=ot::game::expansion::get(Work->route);
                Facts+=FString::Printf(TEXT("    %.1f km"),double(Road->length()+Road->offset())*.001);
            }
            FitField(StockName(Trip),CardX+20,CardY+23,1.42f,CardW-40,Paper,Mode->BodyFont);
            FitField(Facts,CardX+20,CardY+48,1.12f,CardW-40,Secondary,Mode->CaptionFont);
            const int Calls=int(Trip.calls.size());
            const float TrackL=CardX+30,TrackR=CardX+CardW-30,TrackY=Y+Board.trackTop+Board.trackHeight*.5f;
            const auto Colour=Tinted(BoardType::info[RouteLine].rgb);
            // Where the player takes over: a row with arrows, and the line.
            const bool AtStations=Board.pane==BoardType::Pane::Stations;
            const int From=FMath::Clamp(Board.from,0,FMath::Max(0,Calls-2));
            const float RowL=CardX+Board.stationLeft,RowR=CardX+CardW-20,RowY=Y+Board.stationTop,RowMid=RowY+Board.stationHeight*.5f;
            FitField(TEXT("開始駅"),CardX+20,RowMid,1.12f,60.f,AtStations?Sea:Secondary,Mode->CaptionFont);
            Box(RowL,RowY,RowR-RowL,Board.stationHeight,7,AtStations?Sea:Lead);
            const auto RowInk=AtStations?Midnight:Paper;
            if(From>0)Center(TEXT("‹"),RowL+Board.arrow*.5f,RowMid,RowInk,1.7f);
            if(From<Board.lastStart())Center(TEXT("›"),RowR-Board.arrow*.5f,RowMid,RowInk,1.7f);
            if(Calls>1){
                FString Take=U(Trip.calls[From]);
                if(Trip.departure>0)Take+=TEXT("   ")+Clock(Trip.times[From])+TEXT("発");
                Center(Take,(RowL+RowR)*.5f,RowMid,RowInk,1.24f);
            }
            Rect(TrackL,TrackY-2.5f,TrackR-TrackL,5,FLinearColor(.07f,.12f,.17f));
            const float TakeX=TrackL+(TrackR-TrackL)*From/FMath::Max(1,Calls-1);
            Rect(TakeX,TrackY-2.5f,TrackR-TakeX,5,Colour);
            for(int i=0;i<Calls;++i){
                const bool End=i==0 || i+1==Calls;
                const float Px=TrackL+(TrackR-TrackL)*i/FMath::Max(1,Calls-1),Size=End?13.f:Calls>40?4.f:7.f;
                Box(Px-Size*.5f,TrackY-Size*.5f,Size,Size,Size*.5f,i<From?Secondary:Paper);
            }
            Box(TakeX-8,TrackY-8,16,16,8,Sea);
            if(Calls>1){
                FitField(U(Trip.calls.front()),CardX+20,CardY+133,1.06f,150.f,Paper,Mode->CaptionFont);
                const FString Last=U(Trip.calls.back());
                FitField(Last,CardX+CardW-20-FMath::Min(150.f,Last.Len()*15.f),CardY+133,1.06f,150.f,Paper,Mode->CaptionFont);
            }
            FString Note=TEXT("時刻・配車・速度・信号はゲーム用の暫定設定");
            if(Work && ot::game::expansion::unoRow(Trip.slot)>=0)Note=U(ot::game::expansion::unoEdition(Work->model))+TEXT("   ・   速度と信号は暫定");
            else if(RouteLine==BoardType::Negishi)Note=TEXT("横浜まで運転   ・   速度と信号は暫定");
            FitField(Note,CardX+20,CardY+157,.98f,CardW-40,Gold,Mode->CaptionFont);
            const int Task=ot::game::UnoCoupling::task(Trip.serviceId);
            if(Task>=0){
                Box(CardX+CardW-316,Y+402,316,48,10,Midnight);
                Center(TEXT("J    ")+FString(UTF8_TO_TCHAR(ot::game::UnoCoupling::site(Task)))+TEXT("で連結を練習"),
                    CardX+CardW-158,Y+426,Sea,1.35f);
            }
        }
#include "StockPreviewView.inl"
        if(Routes && D.Travel.busy()){
            Rect(0,0,Width,Height,FLinearColor(.0026f,.009f,.019f,.72f));
            const float Bx=Width*.5f-210.f,By=Y+300.f;
            Box(Bx,By,420,112,13,FLinearColor(.004f,.016f,.033f,.98f));
            const auto& Trip=Board.current();
            Center(U(Trip.calls[FMath::Clamp(Board.from,0,int(Trip.calls.size())-1)])+TEXT("駅で準備しています"),Width*.5f,By+34,Paper,1.45f);
            Rect(Bx+30,By+62,360,6,FLinearColor(.07f,.17f,.24f));
            Rect(Bx+30,By+62,360*float(D.Travel.progress()),6,Sea);
            Center(TEXT("Esc  中止"),Width*.5f,By+90,Secondary,1.08f);
        }
        if (!D.Status.IsEmpty())Label(D.Status,X,Y+(Routes?642.f:638.f),Gold,1.12f);
        Rect(0,Height-53,Width,53,FLinearColor(.0026f,.009f,.019f,.94f));
        Label(Routes?TEXT("↑ ↓  選ぶ    ← →  路線・列車・開始駅    Q E  地域    W  天気    Enter  決定・発車    Esc  戻る"):
            TEXT("クリックで選択・決定    /    ↑ ↓  選択    Enter  決定    Esc  戻る"),X,Height-36,Paper,1.13f);
