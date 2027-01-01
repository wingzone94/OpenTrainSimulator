        // The train is a live UE gallery mesh. Keep its windows and lights
        // outside the navigation column at 16:9 and on wider desktops.
        const auto& Board=D.Home;
        const bool Routes=Board.routes();
        const float X=FMath::Max(48.f,.049f*Width), Y=(Height-720.f)*.5f;
        const float Split=X+(Routes?float(Board.width)+22.f:446.f);
        const float Fall=Routes?11.f:25.f;
        const FLinearColor Midnight(.0026f,.009f,.019f),Lead(.009f,.028f,.051f);
        const FLinearColor Sea(.128f,.914f,.753f),Secondary(.55f,.679f,.76f);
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
#include "ShowroomView.inl"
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
        const float Brand=Y+(Routes?37.f:48.f); // the list needs the room
        Mark(X+1,Brand-2);
        BoldText(TEXT("OPENTRAIN    /    SIMULATOR"),X+38,Brand,Paper,1.1f);
        BoldText(TEXT("RC5"),X+275,Brand,Sea,1.08f);
        if (!Routes) {
#if PLATFORM_MAC
            Box(X+326,Brand-8,103,32,8,Lead);
            Center(TEXT("更新を確認  U"),X+377.5f,Brand+8,Sea,1.04f);
#endif
            BoldText(TEXT("OpenTrain Simulator"),X-3,Y+98,Paper,3.0f);
            using Entry=ot::game::DepartureBoard::Entry;
            int Trains=0;
            for(const auto& Trip:Board.services)Trains+=int(Trip.slot>=0 && !Trip.origin.empty());
            auto Text=[&](Entry Kind,FString& Name,FString& Note){
                switch(Kind){
                    case Entry::Resume:{
                        Name=TEXT("運転を再開");Note=TEXT("止めたところから続ける");
                        const auto& Now=Board.services[Board.rowFor(D.Index)];
                        if(D.DeparturesLoaded && Now.slot==D.Index && !Now.origin.empty())
                            Note=FString(UTF8_TO_TCHAR(ot::game::DepartureBoard::info[ot::game::DepartureBoard::routeOf(Now)].name))+
                                TEXT("    ")+UTF8_TO_TCHAR(Now.destination())+TEXT(" 行");
                        break;}
                    case Entry::Routes:Name=TEXT("運転する");
                        Note=D.DeparturesLoaded?FString::Printf(TEXT("%d路線・%d本から、会社・路線・列車・開始駅を選ぶ"),int(Board.lines(0).size()),Trains):FString(TEXT("路線・列車・開始駅を選ぶ"));break;
                    case Entry::Showroom:Name=TEXT("車両展示室");Note=TEXT("全形式を回して見る");break;
                    case Entry::Coupling:Name=TEXT("連結ゲーム");Note=TEXT("低速で静かにつなぐ");break;
                    case Entry::Sounds:Name=TEXT("車両の音");Note=TEXT("警笛とドアを聴く");break;
                    default:Name=TEXT("設定");Note=TEXT("画質・音・操作");break;
                }
            };
            // Vector signs, drawn around the middle of a 30 px field.
            auto Sign=[&](Entry Kind,float Cx,float Cy,FLinearColor Ink){
                auto Stroke=[&](float X1,float Y1,float X2,float Y2){Line(Cx+X1,Cy+Y1,Cx+X2,Cy+Y2,Ink,2.1f);};
                switch(Kind){
                    case Entry::Resume:case Entry::Routes:Stroke(-6,-9,9,0);Stroke(9,0,-6,9);Stroke(-6,9,-6,-9);break;
                    case Entry::Showroom: // a train front on its rail
                        Stroke(-8,-10,8,-10);Stroke(-8,-10,-9,7);Stroke(8,-10,9,7);Stroke(-9,7,9,7);Stroke(-8,-1,8,-1);
                        Stroke(-13,12,13,12);Rect(Cx-6,Cy+2,3,3,Ink);Rect(Cx+3,Cy+2,3,3,Ink);break;
                    case Entry::Coupling:
                        Stroke(-14,0,-5,0);Stroke(14,0,5,0);Stroke(-5,-7,-5,7);Stroke(5,-7,5,7);Stroke(-5,-7,0,-7);Stroke(5,7,0,7);break;
                    case Entry::Sounds:
                        Stroke(-12,-4,-6,-4);Stroke(-12,4,-6,4);Stroke(-12,-4,-12,4);Stroke(-6,-4,1,-10);Stroke(-6,4,1,10);Stroke(1,-10,1,10);
                        Stroke(6,-4,7,0);Stroke(7,0,6,4);Stroke(10,-8,12,0);Stroke(12,0,10,8);break;
                    default: // three sliders
                        for(int k=-1;k<=1;++k){Stroke(-12,8*k,12,8*k);Rect(Cx+(k?-6.f*k:5.f)-2.5f,Cy+8*k-4,5,8,Ink);}break;
                }
            };
            for(int i=0;i<Board.count();++i){
                const auto Card=Board.card(i);
                const auto Kind=Board.entry(i);
                const bool Chosen=Board.choice==i,Wide=i<Board.wide();
                const float Cx=X+Card.x,Cy=Y+Card.y;
                Box(Cx,Cy,Card.w,Card.h,12,Chosen?Sea:Lead);
                FString Name,Note;Text(Kind,Name,Note);
                const auto Fore=Chosen?Midnight:Paper,Soft=Chosen?Lead:Secondary;
                if(Wide){
                    Sign(Kind,Cx+36,Cy+38,Chosen?Midnight:Sea);
                    FitField(Name,Cx+70,Cy+27,1.95f,Card.w-90.f,Fore,Mode->BodyFont);
                    FitField(Note,Cx+70,Cy+55,1.12f,Card.w-90.f,Soft,Mode->CaptionFont);
                }else{
                    Sign(Kind,Cx+Card.w-32,Cy+27,Chosen?Midnight:Sea);
                    FitField(Name,Cx+17,Cy+29,1.5f,Card.w-76.f,Fore,Mode->BodyFont);
                    FitField(Note,Cx+17,Cy+63,1.06f,Card.w-34.f,Soft,Mode->CaptionFont);
                }
            }
        } else {
            using BoardType=ot::game::DepartureBoard;
            const auto& Trip=Board.current();
            const auto RouteLine=Board.line();
            auto Tinted=[](unsigned Rgb){return FLinearColor::FromSRGBColor(FColor((Rgb>>16)&255,(Rgb>>8)&255,Rgb&255));};
            auto StockName=[&](const ot::game::Departure& Entry)->FString {return UTF8_TO_TCHAR(ot::game::stockTitle(Entry).c_str());};
            auto Clock=[](int Seconds){const int M=(Seconds/60)%1440;return FString::Printf(TEXT("%02d:%02d"),M/60,M%60);};
            // Small vector symbols remain legible at both 720p and 1080p.
            auto SkyIcon=[&](EOTWeather Kind,float IconX,float IconY,FLinearColor Ink){
                auto Stroke=[&](float X1,float Y1,float X2,float Y2){Line(IconX+X1,IconY+Y1,IconX+X2,IconY+Y2,Ink,1.85f);};
                if(Kind==EOTWeather::Fog || Kind==EOTWeather::Gale){
                    // Broken lines for the fog, lines with a curl for the wind.
                    const bool Air=Kind==EOTWeather::Gale;
                    for(int i=-1;i<=1;++i)Stroke(Air?-12:i?-11:-7,6*i,Air?(i?7:3):i?7:12,6*i);
                    if(Air){Stroke(7,-6,11,-9);Stroke(11,-9,8,-12);Stroke(7,6,11,9);Stroke(11,9,8,12);}
                }else if(Kind==EOTWeather::Typhoon){
                    Box(IconX-5,IconY-5,10,10,5,Ink);
                    for(const float Way:{-1.f,1.f}){
                        Stroke(5*Way,-1*Way,9*Way,-5*Way);Stroke(9*Way,-5*Way,8*Way,-10*Way);Stroke(8*Way,-10*Way,3*Way,-12*Way);
                    }
                }else if(Kind==EOTWeather::Clear || Kind==EOTWeather::Snow || Kind==EOTWeather::Blizzard){
                    const bool Sun=Kind==EOTWeather::Clear;
                    const int Arms=Sun?8:6;
                    if(Sun)Box(IconX-5,IconY-5,10,10,5,Ink);
                    for(int i=0;i<Arms;++i){
                        const float A=2.f*PI*float(i)/float(Arms)+PI*.5f;
                        const float Hx=FMath::Cos(A),Hy=FMath::Sin(A);
                        Stroke(Sun?8*Hx:0.f,Sun?8*Hy:0.f,12*Hx,12*Hy);
                        if(!Sun)for(const float Fork:{-3.f,3.f})Stroke(8*Hx,8*Hy,5*Hx-Fork*Hy,5*Hy+Fork*Hx);
                    }
                    if(Kind==EOTWeather::Blizzard)for(int i=-1;i<=1;i+=2)Stroke(-14,11*i+2,14,11*i-2);
                }else{
                    const float Base=IconY+(Kind==EOTWeather::Cloudy?3.f:-3.f);
                    Box(IconX-13,Base-6,26,11,5,Ink);
                    Box(IconX-7,Base-12,14,15,7,Ink);
                    if(Kind==EOTWeather::Rain)for(int i=-1;i<=1;++i)Stroke(7*i+1,5,7*i-2,11);
                    else if(Kind==EOTWeather::Downpour)for(int i=-2;i<=2;++i)Stroke(5*i+2,4,5*i-3,13);
                    else if(Kind==EOTWeather::Thunderstorm){Stroke(1,4,-3,8);Stroke(-3,8,3,8);Stroke(3,8,-1,13);}
                }
            };
            Label(TEXT("路線とダイヤ"),X-2,Y+70,Paper,2.0f);
            FitField(TEXT("会社を切り替える    Q  E"),X+236,Y+Board.backTop+Board.backHeight*.5f+3,1.06f,260.f,Secondary,Mode->CaptionFont);
            // Numbered headings lead from the left to the right.
            const FLinearColor Field(.026f,.075f,.108f);
            auto Step=[&](int Number,const FString& Name,const FString& More,float Px,float Py,float Room,bool On){
                Box(Px,Py,20,20,10,On?Sea:Field);
                Center(FString::FromInt(Number),Px+10,Py+10,On?Midnight:Paper,1.06f);
                FitField(Name,Px+28,Py+10,1.2f,Room-28.f,On?Sea:Paper,Mode->BodyFont);
                if(!More.IsEmpty())FitField(More,Px+Room-52.f,Py+10,1.02f,52.f,Secondary,Mode->CaptionFont);
            };
            Box(X+Board.backLeft,Y+Board.backTop,100,Board.backHeight,8,Lead);
            Center(TEXT("‹  戻る"),X+Board.backLeft+50,Y+Board.backTop+Board.backHeight*.5f,Paper,1.12f);

            // The way through the four steps; every one can be clicked again.
            const int Stage=Board.stage();
            const FString Chosen[]={UTF8_TO_TCHAR(BoardType::companies[Board.area].name),UTF8_TO_TCHAR(BoardType::info[RouteLine].name),
                UTF8_TO_TCHAR(Trip.destination())+FString(TEXT(" 行")),Trip.calls.empty()?FString():U(Trip.calls[FMath::Clamp(Board.from,0,int(Trip.calls.size())-1)])};
            const TCHAR* Steps[]={TEXT("会社"),TEXT("路線"),TEXT("列車"),TEXT("開始駅")};
            for(int i=0;i<Board.Crumbs;++i){
                const bool On=int(Board.pane)==i;
                const float TabX=X+i*BoardType::crumbWidth(),TabW=BoardType::crumbWidth()-5.f,Mid=Y+Board.areaTop+Board.areaHeight*.5f;
                Box(TabX,Y+Board.areaTop,TabW,Board.areaHeight,8,On?Paper:Lead);
                FitField(FString::Printf(TEXT("%d %s"),i+1,Steps[i]),TabX+9,Mid,1.f,48.f,On?Midnight:Sea,Mode->CaptionFont);
                FitField(Chosen[i],TabX+60,Mid,1.06f,TabW-68.f,On?Midnight:Secondary,Mode->BodyFont);
            }
            auto Slider=[&](float Px,int First,int Shown,int Total,float Span){
                if(Total<=Shown)return;
                Rect(Px,Y+Board.listTop,3,Span,FLinearColor(.35f,.47f,.62f,.22f));
                Rect(Px,Y+Board.listTop+Span*First/Total,3,Span*Shown/Total,Secondary);
            };
            // How full the train is: five figures and the estimated percentage.
            auto Load=[&](float Px,float Py,int Percent,bool Dark){
                const int Filled=ot::game::crowdStep(Percent);
                const FLinearColor Warm=Dark?Midnight:Filled>=5?FLinearColor(.95f,.17f,.08f):Filled==4?Gold:Sea;
                const FLinearColor Empty=Dark?FLinearColor(0.f,.09f,.12f,.32f):FLinearColor(.35f,.47f,.62f,.25f);
                for(int k=0;k<5;++k){
                    const FLinearColor& Ink=k<Filled?Warm:Empty;
                    Box(Px+k*7.f+1.f,Py,4,4,2,Ink);Box(Px+k*7.f,Py+5,6,8,2,Ink);
                }
                FitField(FString::Printf(TEXT("%d%%"),Percent),Px+38,Py+7,1.02f,34.f,Dark?Midnight:Paper,Mode->BodyFont);
            };
            auto CrewMark=[&](ot::game::Crew Staff,float Px,float Py,bool Dark){
                const bool Alone=Staff==ot::game::Crew::OneMan;
                Box(Px,Py,68,19,5,Dark?Midnight:Alone?FLinearColor(.02f,.30f,.17f):FLinearColor(.10f,.20f,.30f));
                Center(UTF8_TO_TCHAR(ot::game::crewName(Staff)),Px+34,Py+9.5f,Paper,Alone?1.02f:.9f);
            };
            // The column holding the cursor is filled. The other one keeps a
            // plain outline of the same choice, so the path stays readable.
            const bool AtLines=Board.pane==BoardType::Pane::Lines;
            const auto Lines=Board.lines();
            const FLinearColor Kept(.026f,.09f,.125f);
            auto Entry=[&](float Px,float Top,float Room,const char* Name,const char* More,unsigned Rgb,bool On,bool Lit){
                Box(Px,Top,Room,Board.lineHeight-4,7,On?(Lit?Sea:Kept):Lead);
                Box(Px+7,Top+8,5,Board.lineHeight-20,2,Tinted(Rgb));
                FitField(UTF8_TO_TCHAR(Name),Px+21,Top+15,1.2f,Room-31.f,On && Lit?Midnight:Paper,Mode->BodyFont);
                FitField(UTF8_TO_TCHAR(More),Px+21,Top+32,.95f,Room-31.f,On && Lit?Lead:Secondary,Mode->CaptionFont);
            };
            if(Stage==0){
                const bool AtFirms=!AtLines;
                const int FirmBase=Board.firstArea();
                Step(1,TEXT("会社"),FString::Printf(TEXT("%d 社"),Board.Areas-1),X,Y+Board.stepTop,Board.lineWidth-7.f,AtFirms);
                for(int r=0;r<Board.lineRows && FirmBase+r<Board.Areas;++r){
                    const auto& Firm=BoardType::companies[FirmBase+r];
                    Entry(X,Y+Board.listTop+r*Board.lineHeight,Board.lineWidth-7.f,Firm.name,Firm.note,Firm.rgb,FirmBase+r==Board.area,AtFirms);
                }
                Slider(X+Board.lineWidth-4,FirmBase,Board.lineRows,Board.Areas,Board.lineRows*Board.lineHeight-4);
            }
            if(Stage<2){
                const float LineX=Stage?X:X+Board.trainLeft,LineW=(Stage?float(Board.lineWidth):float(Board.width-Board.trainLeft))-7.f;
                const int LineBase=Board.firstLine();
                Step(2,TEXT("路線"),FString::Printf(TEXT("%d 路線"),int(Lines.size())),LineX,Y+Board.stepTop,LineW,AtLines);
                for(int r=0;r<Board.lineRows && LineBase+r<int(Lines.size());++r){
                    const auto Id=Lines[LineBase+r];
                    const auto& Info=BoardType::info[Id];
                    Entry(LineX,Y+Board.listTop+r*Board.lineHeight,LineW,Info.name,Info.span,Info.rgb,Id==RouteLine,AtLines);
                }
                Slider(LineX+LineW+3.f,LineBase,Board.lineRows,int(Lines.size()),Board.lineRows*Board.lineHeight-4);
            }
            if(Stage==2){
                // The route map. Any station where the train calls can be the start.
                const auto Halts=Board.halts();
                const int N=int(Halts.size());
                Step(4,TEXT("路線図から開始駅を選ぶ"),FString::Printf(TEXT("%d 駅"),N),X,Y+Board.stepTop,Board.width-7.f,true);
                Box(X,Y+Board.listTop,Board.width-7.f,470,12,Lead);
                const auto Colour=Tinted(BoardType::info[RouteLine].rgb);
                const FLinearColor Gone(.13f,.19f,.25f);
                const int Here=Board.mapIndex(Halts),First=BoardType::mapFirst(Here,N),Count=BoardType::mapColumns(N);
                const float Mid=X+306.f;
                const FString RouteTitle=U(Halts.front().name)+FString(TEXT("  →  "))+U(Halts.back().name);
                Center(RouteTitle,Mid,Y+221,Paper,FMath::Min(1.42f,41.f/FMath::Max(1,RouteTitle.Len())));
                if(Trip.departure>0 && !Trip.times.empty())
                    Center(Clock(Trip.times.front())+TEXT("発      ")+Clock(Trip.times.back())+TEXT("着"),Mid,Y+253,Secondary,1.12f);
                Center(FString::Printf(TEXT("%d / %d"),Here+1,N),Mid,Y+286,Sea,1.05f);
                auto Overview=[&](int I){return X+52.f+509.f*I/FMath::Max(1,N-1);};
                Line(Overview(0),Y+530,Overview(N-1),Y+530,Gone,4);
                Line(Overview(First),Y+530,Overview(First+Count-1),Y+530,Colour,5);
                for(int i=0;i<N;++i)if(Halts[i].call>=0)
                    Box(Overview(i)-2,Y+528,4,4,2,Secondary);
                Box(Overview(Here)-6,Y+524,12,12,6,Sea);
                Center(TEXT("← →  停車駅を選択      ↑ ↓  6駅ずつ移動"),Mid,Y+590,Secondary,1.f);
                for(int i=First;i<First+Count;++i){
                    const auto A=BoardType::haltAt(i-First,N);
                    const float Half=BoardType::mapPitch(N)*.5f;
                    if(i>0)Line(X+A.x-Half,Y+A.y,X+A.x,Y+A.y,i<=Here?Gone:Colour,6.f);
                    if(i+1<N)Line(X+A.x,Y+A.y,X+A.x+Half,Y+A.y,i<Here?Gone:Colour,6.f);
                }
                const float Pitch=FMath::Min(BoardType::mapPitch(N),110.f)-5.f;
                for(int i=First;i<First+Count;++i){
                    const auto P=BoardType::haltAt(i-First,N);
                    const bool Now=i==Here,Stops=Halts[i].call>=0,End=Halts[i].call>Board.lastStart();
                    const float Size=Now?19.f:Stops?12.f:6.f;
                    Box(X+P.x-Size*.5f,Y+P.y-Size*.5f,Size,Size,Size*.5f,Now?Sea:!Stops?Gone:i<Here?Secondary:Paper);
                    if(Now)Box(X+P.x-4.f,Y+P.y-4.f,8,8,4,Midnight);
                    const FString Name=U(Halts[i].name);
                    const float Pt=FMath::Min(1.12f,Pitch/(Name.Len()*11.2f));
                    Center(Name,X+P.x,Y+P.y+22.f,Now?Sea:Stops?Paper:FLinearColor(.25f,.34f,.42f),Pt);
                    if(Stops && Trip.departure>0 && BoardType::mapRow(N)>50.f)
                        Center(Clock(Trip.times[Halts[i].call])+(End?TEXT("着"):TEXT("")),X+P.x,Y+P.y+43.f,Secondary,.88f);
                }
            }

            const auto Trains=Board.menuTrains(RouteLine);
            const int TrainBase=Board.firstTrain();
            const float TrainX=X+Board.trainLeft,TrainW=float(Board.width-Board.trainLeft);
            if(Stage==1){
            Step(3,TEXT("列車"),FString::Printf(TEXT("%d 本"),int(Trains.size())),TrainX,Y+Board.stepTop,TrainW-7.f,Board.pane==BoardType::Pane::Trains);
            for(int r=0;r<Board.trainRows && TrainBase+r<int(Trains.size());++r){
                const int Row=Trains[TrainBase+r];
                const auto& TrainEntry=Board.services[Row];
                const float Top=Y+Board.listTop+r*Board.trainHeight;
                const bool On=Row==Board.selection,Lit=On && Board.pane==BoardType::Pane::Trains;
                Box(TrainX,Top,TrainW-7,Board.trainHeight-5,8,On?(Lit?Sea:FLinearColor(.026f,.09f,.125f)):Lead);
                // The time it takes for every train; the clock time, if any, is below.
                FitField(FString::Printf(TEXT("約%d分"),(TrainEntry.seconds+30)/60),TrainX+13,Top+19,1.36f,70.f,Lit?Midnight:Paper,Mode->BodyFont);
                Load(TrainX+13,Top+39,ot::game::crowdOf(TrainEntry),Lit);
                const int Task=ot::game::UnoCoupling::task(TrainEntry.serviceId);
                const FString Class=UTF8_TO_TCHAR(TrainEntry.kind());
                const auto Staff=ot::game::crewOf(TrainEntry);
                const bool Solo=Staff!=ot::game::Crew::Conductor;
                const bool Fast=Class!=TEXT("普通") && Class!=TEXT("各駅停車");
                Box(TrainX+88,Top+8,66,21,5,Lit?Midnight:Fast?FLinearColor(.55f,.09f,.045f):FLinearColor(.07f,.17f,.24f));
                Center(Class,TrainX+121,Top+18.5f,Paper,Class.Len()>4?6.1f/Class.Len():Class.Len()>3?.98f:1.08f);
                FitField(UTF8_TO_TCHAR(TrainEntry.destination())+FString(TEXT(" 行")),TrainX+163,Top+19,1.36f,TrainW-184.f-(Task>=0?50.f:0.f)-(Solo?70.f:0.f),Lit?Midnight:Paper,Mode->BodyFont);
                FString Detail=U(TrainEntry.origin)+(TrainEntry.departure>0?TEXT("  ")+Clock(TrainEntry.departure):FString())+TEXT("発  ")+StockName(TrainEntry)+FString::Printf(TEXT("  %d両"),TrainEntry.cars);
                if(const char* Via=BoardType::odakyuConnection(TrainEntry)){
                    Detail=FString(UTF8_TO_TCHAR(Via))+TEXT("  ")+Detail;
                    if(Class==TEXT("急行"))Detail=FString(TEXT("架空  "))+Detail;
                }
                if(const auto* Job=ot::game::expansion::working(TrainEntry.serviceId))
                    if(ot::game::expansion::sotokyu(Job->route)){
                        if(ot::game::expansion::sotetsuLimited(Job->pattern))Detail+=TEXT("  相鉄特急");
                        if(ot::game::expansion::saikyoRapid(Job->pattern))Detail+=TEXT("  埼京線快速");
                        else if(!ot::game::expansion::sotokyuJr(Job->route))Detail+=TEXT("  東急線内は急行");
                        if(*Job->pattern)Detail+=TEXT("（試験）");
                    }
                if(Task>=0){
                    Box(TrainX+TrainW-62,Top+9,46,19,5,Gold);
                    Center(TEXT("連結"),TrainX+TrainW-39,Top+18.5f,Midnight,1.f);
                }
                if(Solo)CrewMark(Staff,TrainX+TrainW-(Task>=0?64.f:14.f)-68.f,Top+9,Lit);
                FitField(Detail,TrainX+88,Top+42,1.06f,TrainW-106.f,Lit?Lead:Secondary,Mode->CaptionFont);
            }
            Slider(X+Board.width-4,TrainBase,Board.trainRows,int(Trains.size()),Board.trainRows*Board.trainHeight-5);
            }

            // Facts and calling points of the highlighted train.
            const float CardW=ot::game::cardWidth(Width,Width-X),CardX=Width-X-CardW,CardY=Y+Board.cardTop;
            Box(CardX,CardY,CardW,Board.cardHeight,13,FLinearColor(.004f,.016f,.033f,.93f));
            FitField(TEXT("出発の設定"),CardX+Board.cardInset,CardY+20,1.2f,150.f,Paper,Mode->BodyFont);
            const auto* Work=ot::game::expansion::atSlot(Trip.slot);
            const int Calls=int(Trip.calls.size());
            const int From=FMath::Clamp(Board.from,0,FMath::Max(0,Calls-2));
            const bool Partial=From>0 && int(Trip.times.size())==Calls;
            const int Duration=Partial?Trip.times.back()-Trip.times[From]:Trip.seconds;
            FString Facts=Partial?
                FString::Printf(TEXT("%d両    選択駅から%d駅    約%d分"),Trip.cars,Calls-From-1,(Duration+30)/60):
                FString::Printf(TEXT("%d両    %d駅に停車    約%d分"),Trip.cars,Trip.stops,(Duration+30)/60);
            if(Work && !Partial){
                const auto* Road=ot::game::expansion::get(Work->route);
                Facts+=FString::Printf(TEXT("    %.1f km"),double(Road->length()+(Road->offset()?64810:0))*.001);
            }
            // Crew and load stand beside the stock, for every train.
            CrewMark(ot::game::crewOf(Trip),CardX+CardW-88,CardY+37,false);
            Load(CardX+CardW-166,CardY+40,ot::game::crowdOf(Trip),false);
            FitField(TEXT("乗車率は推定  ")+U(ot::game::crowdWord(Trip)),CardX+CardW-166,CardY+68,1.02f,150.f,Secondary,Mode->CaptionFont);
            FitField(StockName(Trip),CardX+20,CardY+46,1.42f,CardW-196,Paper,Mode->BodyFont);
            FitField(Facts,CardX+20,CardY+68,1.1f,CardW-196,Secondary,Mode->CaptionFont);
            const float TrackL=CardX+30,TrackR=CardX+CardW-30,TrackY=Y+Board.trackTop+Board.trackHeight*.5f;
            const auto Colour=Tinted(BoardType::info[RouteLine].rgb);
            // Where the player takes over: a row with arrows, and the line.
            const bool AtStations=Board.pane==BoardType::Pane::Stations;
            const float RowL=CardX+Board.stationLeft,RowR=CardX+CardW-20,RowY=Y+Board.stationTop,RowMid=RowY+Board.stationHeight*.5f;
            FitField(TEXT("開始駅"),CardX+20,RowMid,1.12f,60.f,AtStations?Sea:Secondary,Mode->CaptionFont);
            Box(RowL,RowY,RowR-RowL,Board.stationHeight,7,AtStations?Sea:Field);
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
                FitField(U(Trip.calls.front()),CardX+20,CardY+148,1.06f,150.f,Paper,Mode->CaptionFont);
                const FString Last=U(Trip.calls.back());
                FitField(Last,CardX+CardW-20-FMath::Min(150.f,Last.Len()*15.f),CardY+148,1.06f,150.f,Paper,Mode->CaptionFont);
            }
            FString Note=TEXT("時刻・配車・速度・信号は暫定");
            if(Work && ot::game::expansion::unoRow(Trip.slot)>=0)Note=U(ot::game::expansion::unoEdition(Work->model))+TEXT("   ・   速度と信号は暫定");
            if(Board.refused>=0)Note=TEXT("天気は、1区間を走り切ると選べるようになります");
            FitField(Note,CardX+192,CardY+20,.98f,CardW-212,Gold,Mode->CaptionFont);
            // The weather and the button belong to the departure as well.
            FitField(TEXT("天気  W"),CardX+20,Y+BoardType::weatherY(0),1.12f,60.f,Secondary,Mode->CaptionFont);
            const float SkyStep=BoardType::weatherStep(CardW);
            if(Board.guided){
                // The weather of the day, picked by the game.
                const float Mid=Y+BoardType::weatherY(Board.weatherColumns);
                Box(CardX+Board.cardInset,Mid-Board.weatherHeight*.5f,Board.stationLeft-Board.cardInset-6.f,Board.weatherHeight,7,Board.automatic?Paper:Field);
                Center(TEXT("おまかせ"),CardX+(Board.cardInset+Board.stationLeft-6.f)*.5f,Mid,Board.automatic?Midnight:Paper,.98f);
            }
            for(int i=0;i<ot::weather::Count;++i){
                const auto& Sky=ot::weather::Choices[i];
                const bool Here=Sky.kind==Board.forecast,Today=Here && Board.automatic,On=Here && !Today;
                const bool Shut=!Board.open(Sky.kind);
                const float Mid=Y+BoardType::weatherY(i),Left=CardX+BoardType::weatherX(i,CardW)-SkyStep*.5f;
                Box(Left,Mid-Board.weatherHeight*.5f,SkyStep-((i+1)%Board.weatherColumns?5.f:0.f),Board.weatherHeight,7,On?Paper:Today?FLinearColor(.02f,.24f,.25f):Field);
                const FLinearColor Quiet(.20f,.30f,.38f);
                SkyIcon(Sky.kind,Left+(Shut?17.f:20.f),Mid,On?Midnight:Today?Sea:Shut?Quiet:Secondary);
                FitField(UTF8_TO_TCHAR(Sky.label),Left+(Shut?32.f:38.f),Mid,1.04f,SkyStep-(Shut?48.f:45.f),On?Midnight:Today?Paper:Shut?Quiet:Paper,Mode->CaptionFont);
                if(Shut){
                    // A small padlock until one section has been driven.
                    const float Lx=Left+SkyStep-11.f;const FLinearColor Metal=Today?Paper:Secondary;
                    Box(Lx-4.f,Mid-1.f,8,7,1.5f,Metal);
                    Line(Lx-2.5f,Mid-1.f,Lx-2.5f,Mid-4.f,Metal,1.3f);Line(Lx+2.5f,Mid-1.f,Lx+2.5f,Mid-4.f,Metal,1.3f);
                    Line(Lx-2.5f,Mid-4.f,Lx,Mid-5.5f,Metal,1.3f);Line(Lx,Mid-5.5f,Lx+2.5f,Mid-4.f,Metal,1.3f);
                }
            }
            Box(CardX+Board.cardInset,Y+Board.startTop,CardW-2*Board.cardInset,Board.startHeight,10,Sea);
            Center(Board.from>0 && Board.from<Calls?U(Trip.calls[Board.from])+TEXT("駅から運転"):FString(TEXT("この列車を運転")),
                CardX+CardW*.5f,Y+Board.startTop+Board.startHeight*.5f,Midnight,1.5f);
            const int Task=ot::game::UnoCoupling::task(Trip.serviceId);
            if(Task>=0){
                Box(CardX+CardW-Board.taskWidth,Y+Board.taskTop,Board.taskWidth,Board.taskHeight,10,Midnight);
                Center(TEXT("J    ")+FString(UTF8_TO_TCHAR(ot::game::UnoCoupling::site(Task)))+TEXT("で連結を練習"),
                    CardX+CardW-Board.taskWidth*.5f,Y+Board.taskTop+Board.taskHeight*.5f,Sea,1.35f);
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
        // Only the keys that do something where the cursor is.
        using At=ot::game::DepartureBoard::Pane;
        Label(!Routes?TEXT("↑ ↓ ← →  選ぶ    Enter  決定    クリックでも選べます"):
            Board.pane==At::Companies?TEXT("↑ ↓  会社を選ぶ    → / Enter  路線へ    W  天気    Esc  タイトルへ"):
            Board.pane==At::Lines?TEXT("↑ ↓  路線を選ぶ    → / Enter  列車へ    Q E  会社    W  天気    ← / Esc  会社へ"):
            Board.pane==At::Trains?TEXT("↑ ↓  列車を選ぶ    Enter  この列車を運転    →  路線図で開始駅を選ぶ    ← / Esc  路線へ    W  天気"):
            TEXT("↑ ↓ ← →  路線図の駅を選ぶ    Enter  この駅から運転    Esc  列車へ    W  天気    クリックでも選べます"),X,Height-36,Paper,1.13f);
