        if(Board.showroom()){
            using Hall=ot::game::Showroom;
            const auto& Show=D.Show;
            const float PanelW=X+Hall::width+18.f;
            Rect(0,0,PanelW,Height,FLinearColor(.0026f,.009f,.019f,.93f));
            Mark(X+1,Y+30);
            FitField(TEXT("車両展示室"),X+1,Y+Hall::backTop+Hall::backHeight*.5f,2.1f,Hall::backLeft-20.f,Paper,Mode->BodyFont);
            Box(X+Hall::backLeft,Y+Hall::backTop,100,Hall::backHeight,8,Lead);
            Center(TEXT("‹  戻る"),X+Hall::backLeft+50,Y+Hall::backTop+Hall::backHeight*.5f,Paper,1.12f);
            const float Half=Hall::width*.5f;
            for(int i=0;i<2;++i){
                const bool On=int(Show.passing)==i;
                Box(X+Half*i,Y+Hall::tabTop,Half-5,Hall::tabHeight,8,On?Paper:Lead);
                Center(FString::Printf(TEXT("%s  %d"),i?TEXT("すれ違い車両"):TEXT("運転できる車両"),int(i?Show.met.size():Show.driven.size())),
                    X+Half*(i+.5f)-2.5f,Y+Hall::tabTop+Hall::tabHeight*.5f,On?Midnight:Secondary,1.12f);
            }
            auto Title=[&](int Item)->FString{
                return Show.passing?FString(UTF8_TO_TCHAR(ot::traffic::Types[Item].name)):FString(UTF8_TO_TCHAR(ot::game::stockTitle(Board.services[Item]).c_str()));
            };
            const auto& Items=Show.list();
            const int First=Show.first();
            for(int r=0;r<Hall::rows && First+r<int(Items.size());++r){
                const bool On=First+r==Show.row();
                const float Top=Y+Hall::listTop+r*Hall::rowHeight;
                Box(X,Top,Hall::width-9,Hall::rowHeight-4,7,On?Sea:Lead);
                FitField(Title(Items[First+r]),X+15,Top+19,1.28f,Hall::width-88.f,On?Midnight:Paper,Mode->BodyFont);
                const int Cars=Show.passing?ot::traffic::Types[Items[First+r]].count:Board.services[Items[First+r]].cars;
                Label(FString::Printf(TEXT("%d両"),Cars),X+Hall::width-60,Top+11,On?Lead:Secondary,1.1f);
            }
            if(int(Items.size())>Hall::rows){
                const float Span=Hall::rows*Hall::rowHeight-4.f;
                Rect(X+Hall::width-4,Y+Hall::listTop,3,Span,FLinearColor(.35f,.47f,.62f,.22f));
                Rect(X+Hall::width-4,Y+Hall::listTop+Span*First/Items.size(),3,Span*Hall::rows/Items.size(),Secondary);
            }
            if(Show.item()>=0){
                // Name plate over the train, controls under it.
                const float BarX=Width-X-Hall::barWidth,BarY=Y+Hall::barTop;
                const bool Whole=Show.wholeTrain(Board);
                const int CarCount=Show.cars(Board);
                const bool Ready=!Show.passing || D.World.Nearby().family==Show.item();
                Box(BarX,Y+26,Hall::barWidth,74,13,FLinearColor(.004f,.016f,.033f,.86f));
                FitField(Title(Show.item()),BarX+22,Y+51,1.95f,Hall::barWidth-190.f,Paper,Mode->BodyFont);
                if(CarCount>0 && Show.body==0)Center(FString::Printf(TEXT("%d両目 / %d両"),Show.car+1,CarCount),BarX+Hall::barWidth-84,Y+51,Paper,1.35f);
                FString Note;
                if(!Ready)Note=TEXT("読み込み中");
                else if(Show.passing)Note=TEXT("沿線ですれ違う列車");
                else{
                    // The lines this class works in the game.
                    const auto Name=ot::game::stockTitle(Board.services[Show.item()]);
                    TArray<int> Lines;
                    for(const auto& Entry:Board.services)if(Entry.slot>=0 && !Entry.origin.empty() && !Entry.mixed && ot::game::stockTitle(Entry)==Name)
                        Lines.AddUnique(int(ot::game::DepartureBoard::routeOf(Entry)));
                    for(const int Id:Lines)Note+=(Note.IsEmpty()?TEXT(""):TEXT("、"))+FString(UTF8_TO_TCHAR(ot::game::DepartureBoard::info[Id].name));
                }
                FitField(Note,BarX+22,Y+80,1.12f,Hall::barWidth-44.f,Secondary,Mode->CaptionFont);
                if(CarCount>0){
                    // The train from its leading end. The chosen car is lit.
                    const float StripY=Y+Hall::stripTop,CarW=Hall::carWidth(CarCount);
                    Box(BarX,StripY,Hall::arrowWidth-5,Hall::stripHeight,8,Show.car>0?Midnight:Lead);
                    Center(TEXT("‹"),BarX+(Hall::arrowWidth-5)*.5f,StripY+Hall::stripHeight*.5f,Show.car>0?Paper:Secondary,1.5f);
                    Box(BarX+Hall::barWidth-Hall::arrowWidth+5,StripY,Hall::arrowWidth-5,Hall::stripHeight,8,Show.car+1<CarCount?Midnight:Lead);
                    Center(TEXT("›"),BarX+Hall::barWidth-(Hall::arrowWidth-5)*.5f,StripY+Hall::stripHeight*.5f,Show.car+1<CarCount?Paper:Secondary,1.5f);
                    for(int i=0;i<CarCount;++i){
                        const bool On=i==Show.car && Show.body==0;
                        Box(BarX+Hall::arrowWidth+i*CarW+1.5f,StripY+3,CarW-3,Hall::stripHeight-6,FMath::Min(7.f,CarW*.2f),On?Sea:Midnight);
                        Center(FString::FromInt(i+1),BarX+Hall::arrowWidth+(i+.5f)*CarW,StripY+Hall::stripHeight*.5f,On?Midnight:Paper,1.1f);
                    }
                }
                for(int i=0;i<Hall::Looks;++i){
                    const bool On=Show.look==i && Show.body==0;
                    Box(BarX+i*Hall::lookWidth,BarY,Hall::lookWidth-5,Hall::barHeight,8,On?Paper:Midnight);
                    Center(UTF8_TO_TCHAR(Hall::looks[i].name),BarX+(i+.5f)*Hall::lookWidth-2.5f,BarY+Hall::barHeight*.5f,On?Midnight:Paper,1.14f);
                }
                if(Whole){
                    Box(BarX+Hall::bodyLeft,BarY,Hall::bodyWidth,Hall::barHeight,8,Midnight);
                    Center(FString(TEXT("C  "))+UTF8_TO_TCHAR(Hall::bodies[Show.body]),BarX+Hall::bodyLeft+Hall::bodyWidth*.5f,BarY+Hall::barHeight*.5f,Paper,1.1f);
                }
                if(!Show.passing){
                    Box(BarX+Hall::driveLeft,BarY,Hall::barWidth-Hall::driveLeft,Hall::barHeight,9,Sea);
                    Center(TEXT("この車両で運転"),BarX+(Hall::driveLeft+Hall::barWidth)*.5f,BarY+Hall::barHeight*.5f,Midnight,1.3f);
                }
            }
            Rect(0,Height-53,Width,53,FLinearColor(.0026f,.009f,.019f,.94f));
            Label(TEXT("↑ ↓  形式    ← →  向き    Z X  車両を移動    Q E  一覧の切り替え    ドラッグ  回転    ホイール  拡大    Enter  この車両で運転    Esc  戻る"),X,Height-36,Paper,1.13f);
            return;
        }
