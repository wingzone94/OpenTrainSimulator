    const float Scale=FMath::Max(.4f,FMath::Min(W/1280.f,H/720.f));
    const float Width=W/Scale, Height=H/Scale;
    const FLinearColor Muted(.47f,.61f,.69f), Teal(.105f,.86f,.75f), Pane(.005f,.015f,.032f,.89f);
    auto Rect=[&](float X,float Y,float A,float B,FLinearColor C) {
        DrawRect(C,X*Scale,Y*Scale,A*Scale,B*Scale);
    };
    // Measure and rasterize at the final point size. Avoid resampling the
    // small default Canvas font, particularly on 720p Japanese labels.
    const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const float Dpi=FMath::Max(.5f,Canvas->GetDPIScale());
    auto Face=[&](float Z,UFont* Override=nullptr) {
        UFont* Family=Override?Override:Z<1.14f?Mode->CaptionFont:Mode->BodyFont;
        if (!Family)Family=GEngine->GetMediumFont();
        return FSlateFontInfo(Family,FMath::Max(6,FMath::RoundToInt(9.6f*Scale*Z/Dpi)),Family->LegacyFontName);
    };
    auto WriteGlyphs=[&](const FString& T,float X,float Y,FLinearColor C,const FSlateFontInfo& Info) {
        FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X),FMath::RoundToFloat(Y)),FText::FromString(T),Info,C);
        Canvas->DrawItem(Item);
    };
    auto Label=[&](const FString& T,float X,float Y,FLinearColor C,float Z=1.24f) {
        WriteGlyphs(T,X*Scale,Y*Scale,C,Face(Z));
    };
    auto Center=[&](const FString& T,float X,float Y,FLinearColor C,float Z=1.24f) {
        const auto Info=Face(Z);
        const auto Size=Measure->Measure(T,Info,Dpi);
        WriteGlyphs(T,X*Scale-Size.X*.5f,Y*Scale-Size.Y*.5f,C,Info);
    };
    auto Box=[&](float X,float Y,float A,float B,float R,FLinearColor C){
        int N=FMath::RoundToInt(FMath::Min(B*.5f,R)*Scale);
        const int X0=FMath::RoundToInt(X*Scale), Y0=FMath::RoundToInt(Y*Scale);
        const int L=FMath::RoundToInt(A*Scale), V=FMath::RoundToInt(B*Scale);
        if (V>2*N) DrawRect(C,X0,Y0+N,L,V-2*N);
        for (int i=0;i<N;++i) {
            const int Cut=FMath::RoundToInt(N-FMath::Sqrt(float(N*N)-(N-i-.5f)*(N-i-.5f)));
            DrawRect(C,X0+Cut,Y0+i,L-2*Cut,1);
            DrawRect(C,X0+Cut,Y0+V-1-i,L-2*Cut,1);
        }
    };
    auto FitField=[&](const FString& Name,float X,float Y,float Size,float MaxWidth,FLinearColor Color,UFont* Font) {
        auto Info=Face(Size,Font);
        auto Bounds=Measure->Measure(Name,Info,Dpi);
        while (Bounds.X>MaxWidth*Scale && Info.Size>4) {
            --Info.Size;
            Bounds=Measure->Measure(Name,Info,Dpi);
        }
        WriteGlyphs(Name,X*Scale,Y*Scale-Bounds.Y*.5f,Color,Info);
        return Bounds.X/Scale;
    };
    auto FitName=[&](const FString& Name,float X,float Y,float Size,float MaxWidth) {
        FitField(Name,X,Y,Size,MaxWidth,Paper,Mode->BodyFont);
    };
    auto RemainingText=[&](double M){return U(ot::settings::remaining(M,D.DistanceUnit));};
#include "PreparationView.inl"
#include "BenchmarkView.inl"
#include "UnoLinkView.inl"
    if (D.Home.active() && !D.SettingsOpen) {
#include "DepartureScene.inl"
        return;
    }
    if (!D.Run) {Box(20,20,420,56,12,Pane); Label(D.Status,40,36,Gold); return;}
    const auto& Sim=D.Run->state();
    const auto& S=Sim.currentSnapshot();
    const auto& Service=Sim.service();
    if (S.detachBlackout && !D.Home.active()) {
        DrawRect(FLinearColor::Black,0,0,W,H);
        if (!D.PauseOpen && !D.SettingsOpen) return;
    }
    if (D.HideHud && !D.SettingsOpen && !D.PauseOpen && !D.ShowHelp && !D.ShowTelemetry && !S.joinPrompt &&
        S.phase!=ot::sim::RunPhase::Failed && !S.activeDoorCut && S.phase!=ot::sim::RunPhase::Completed) return;
    const auto Hud=ot::sim::buildHudDisplay(S,Service,Sim.resolvedPath(),Sim.nodeNames());
    const auto& End=Service.calls.back().nodeId;
    const auto EndName=Sim.nodeNames().find(End);
    const auto* Through=ot::game::expansion::working(Service.id);
    const auto* NewLine=ot::game::expansion::serviceInfo(Service.id);
    const auto Destination=Through?FString(UTF8_TO_TCHAR(Through->destination)):U(EndName==Sim.nodeNames().end()?End:EndName->second);
    const TCHAR* Models[]={TEXT("113系"),TEXT("E217系"),TEXT("E235系1000番台")};
    auto QualityName=[](EOTQualityPreset P){return FString(UTF8_TO_TCHAR(OTQualityModes[OTQualityIndex(P)].Label));};
    const TCHAR* Textures[]={TEXT("低"),TEXT("標準"),TEXT("高"),TEXT("最高")};
    const TCHAR* Views[]={TEXT("運転台"),TEXT("車外"),TEXT("普通車"),TEXT("グリーン車  2階"),TEXT("グリーン車  1階")};
    const FString WeatherName=UTF8_TO_TCHAR(ot::weather::get(D.Weather).label);
    const TCHAR* Hours[]={TEXT("朝"),TEXT("昼"),TEXT("夕方"),TEXT("夜")};
    const auto Where=D.SettingsOpen?D.HudPref.draft:D.HudPref.active;
    const bool Pill=Where==ot::game::HudLocation::CenterPill;
    const FString Location=Pill?TEXT("中央ピル"):TEXT("右上");
    auto Value=[](std::optional<int32> N){return N?FString::FromInt(*N):FString(TEXT("—"));};
    auto Clock=[](int T){return FString::Printf(TEXT("%02d:%02d:%02d"),T/3600,T/60%60,T%60);};
    const FString Arrival=Hud.nextArrivalS?Clock(ot::game::scheduledSeconds(*Hud.nextArrivalS,Service.calls.front().depS,int(D.TimeOfDay))):FString(TEXT("--:--:--"));
    const int Series=FMath::Clamp(D.World.Fleet.Series,0,2);
    const FString RunModel=Through && Through->model>=0?
        FString(UTF8_TO_TCHAR(ot::game::expansion::Drivers[Through->model].name)):
        ot::game::hapi::active(Service.id)?FString(TEXT("521系")):
        ot::game::sotetsu::active(Service.id)?FString(UTF8_TO_TCHAR(ot::game::sotetsu::Stock[ot::game::sotetsu::modelOf(D.Index)])):
        FString(Models[Series]);
#include "RouteMapView.inl"
    if (D.Gallery>=0 && !D.PauseOpen && !D.SettingsOpen) {
        if (D.World.Traffic.Inspect>=0) {
            const auto& Type=ot::traffic::Types[D.World.Traffic.Inspect];
            const bool Loaded=D.World.Nearby().family==D.World.Traffic.Inspect;
            Box(21,18,435,65,14,Pane);
            Label(FString::Printf(TEXT("すれ違い車両    %02d / %d     %d両"),D.World.Seen.ordinal(D.World.Traffic.Inspect),D.World.Seen.total(),Type.count),40,26,Teal,1.1f);
            Label(Loaded?FString(UTF8_TO_TCHAR(Type.name)):FString(TEXT("読み込み中")),40,46,Paper,1.41f);
            Box(Width*.5f-297,Height-61,594,41,20,Pane);
            Center(TEXT("← →  系列     ドラッグ  回転     ホイール  拡縮     M  運転車両     G  戻る"),Width*.5f,Height-41,Paper,1.16f);
            return;
        }
        const TCHAR* G4[]={TEXT("サロ124   横須賀色"),TEXT("サロE216"),TEXT("サロE234-1000")};
        const TCHAR* G5[]={TEXT("サロ110-1200"),TEXT("サロE217"),TEXT("サロE235-1000")};
        const TCHAR* Items[]={TEXT("先頭車"),G4[Series],G5[Series],TEXT("中間電動車"),TEXT("4・5号車"),
            TEXT("最後尾"),TEXT("運転台"),TEXT("4号車  2階席"),TEXT("4号車  1階席"),TEXT("5号車  客室")};
        Box(21,18,398,65,14,Pane);
        Label(TEXT("車両展示室"),40,26,Teal,1.1f);
        Label(FString::Printf(TEXT("%s     %s"),Models[Series],Items[FMath::Clamp(D.Gallery/3,0,9)]),40,46,Paper,1.49f);
        Box(Width*.5f-357,Height-61,714,41,20,Pane);
        Center(TEXT("← →  系列     ↑ ↓  車両・客室     M  すれ違い車両     ドラッグ  回転     ホイール  拡縮     G  戻る"),Width*.5f,Height-41,Paper,1.16f);
        return;
    }
    if (!D.Home.active() && !S.detachBlackout && !D.HideHud) {
        const float X=D.HudPref.position(Width,348,22,D.SettingsOpen), Y=19;
        Box(X,Y,348,72,Pill?36.f:14.f,Pane);
        if(!D.SettingsOpen && !D.PauseOpen && !D.ShowHelp && (D.Rate.factor>1 || D.Rate.noticeSeconds>0.)){
            const bool Approach=D.Rate.factor==1 && D.Rate.notice==ot::game::TravelRate::Notice::Approach;
            const float Half=Approach?128.f:78.f;
            Box(Width*.5f-Half,101,Half*2,32,10,Pane);
            const FString Feedback=D.Rate.factor>1?FString::Printf(TEXT("早送り  ×%d     F7"),D.Rate.factor):
                Approach?FString(TEXT("停車駅に接近　等速で運転")):FString(TEXT("等速  ×1"));
            Center(Feedback,Width*.5f,117,D.Rate.factor>1?Gold:Teal,1.18f);
        }
        const bool Over=Hud.limitKmh && Hud.speedKmh>*Hud.limitKmh;
        // Fixed-width digit cells preserve the optical centre when speed
        // changes. Every digit is a native-size Inter Bold outline.
        const FString Speed=FString::FromInt(FMath::Clamp(Hud.speedKmh,0,999));
        const auto Info=Face(3.47f,Mode->SpeedFont);
        const auto Digits=Measure->Measure(TEXT("0"),Info,Dpi);
        for (int i=0;i<Speed.Len();++i) {
            const FString Glyph=Speed.Mid(i,1);
            const float Pos=(X+57.f)*Scale+(i-.5f*(Speed.Len()-1))*Digits.X;
            WriteGlyphs(Glyph,Pos-Measure->Measure(Glyph,Info,Dpi).X*.5f,(Y+36.f)*Scale-Digits.Y*.5f,Over?Red:Paper,Info);
        }
        Label(TEXT("km/h"),X+102,Y+34,Muted,1.1f);
        Rect(X+145,Y+14,1,44,Muted*.44f);
        Center(D.LimitBrake?TEXT("制動中"):TEXT("制限"),X+183,Y+19,D.LimitBrake?Gold:Muted,1.04f);
        Center(Value(Hud.limitKmh),X+183,Y+45,Over?Red:Paper,1.96f);
        Rect(X+219,Y+14,1,44,Muted*.44f);
        Center(TEXT("到着予定"),X+278,Y+19,Teal,1.02f);
        Center(Arrival,X+278,Y+45,Paper,1.5f);
        // Left guide stays independent of the two speed cluster positions.
        // Guide points can never select a transfer, brake target or arrival time.
        const int Now=ot::game::scheduledSeconds(Service.calls.front().depS+int64(S.tick/60),Service.calls.front().depS,int(D.TimeOfDay));
        const bool Arrived=!Hud.nextStationName;
        const auto& Station=Arrived?(EndName==Sim.nodeNames().end()?End:EndName->second):*Hud.nextStationName;
        const FString Line=NewLine && NewLine->route!=ot::game::expansion::Route::Airport?FString(UTF8_TO_TCHAR(NewLine->name)):ot::game::hapi::active(Service.id)?FString(TEXT("ハピラインふくい")):ot::game::sotetsu::active(Service.id)?FString(TEXT("相鉄本線")):D.Index<0?FString(TEXT("BVE")):FString(UTF8_TO_TCHAR(ot::game::stationLine(Station,End)));
        const bool Navigator=D.ShowNavigation && !D.PauseOpen && !D.SettingsOpen && !D.ShowHelp &&
            D.TimetablePage<0 && D.Gallery<0 && !S.joinPrompt && !Service.calls.empty() && S.callIndex<Service.calls.size();
        if(Navigator) {
#include "CabNavigationView.inl"
#include "LegDiagramView.inl"
        } else {
        Box(22,19,322,79,13,Pane);
        Box(36,28,49,19,5,Teal);
        Center(Arrived?TEXT("終着"):TEXT("停車"),60,37,Ink,1.01f);
        const float LineEnd=94.f+FitField(Line,94,37,1.06f,Arrived?156.f:96.f,Teal,Mode->CaptionFont);
        Center(Clock(Now),298,37,Muted,1.08f);
        FitName(U(Station),36.f,68,1.86f,194.f);
        if (Hud.remainingM)Center(RemainingText(*Hud.remainingM),288,68,Paper,1.39f);
        if (!Arrived) FitName(Destination+TEXT(" 行"),LineEnd+10.f,37,1.02f,245.f-LineEnd);
        Rect(37,90,292,2,Muted*.33f);
        Rect(37,90,float(Hud.legRatio)*292,2,Teal);
        }
        if (const auto* Point=D.Guide.next(S.displayPathM)) {
            if (Point->kind!=ot::game::GuideKind::Stop && Hud.remainingM && Point->atM<S.displayPathM+*Hud.remainingM-.5) {
                const bool Parallel=Point->kind==ot::game::GuideKind::Parallel;
                const FString PassLine=Parallel && !Point->line.empty()?U(Point->line):ot::game::hapi::active(Service.id)?FString(TEXT("ハピラインふくい")):ot::game::sotetsu::active(Service.id)?FString(TEXT("相鉄本線")):D.Index<0?FString(TEXT("BVE")):FString(UTF8_TO_TCHAR(ot::game::stationLine(Point->name,End)));
                // Give the line its own row. A long Japanese line name must
                // never run underneath the station or its distance.
                FString Alongside;
                if(Parallel && !D.World.Platforms.Misaligned &&
                   !(D.Timing.last>=0 && S.tick>=D.Timing.shown && S.tick-D.Timing.shown<360)){
                    const auto* Later=D.Guide.next(Point->atM);
                    for(int i=0;i<2 && Later && Later->kind==ot::game::GuideKind::Parallel &&
                        Later->atM<S.displayPathM+*Hud.remainingM-.5;++i){
                        Alongside+=(i?TEXT("   →   "):TEXT("この先    "));
                        Alongside+=U(Later->name);
                        Later=D.Guide.next(Later->atM);
                    }
                }
                Box(22,105,322,Alongside.IsEmpty()?61.f:89.f,11,Pane);
                if(!Alongside.IsEmpty()){
                    Rect(37,164,292,1,Muted*.26f);
                    FitField(Alongside,36,178,1.05f,292.f,Muted,Mode->CaptionFont);
                }
                const float TagWidth=Parallel?72.f:46.f;
                Box(36,113,TagWidth,19,5,Parallel?Blue:Gold);
                Center(Parallel?TEXT("並走駅"):TEXT("通過"),36.f+.5f*TagWidth,122.f,Ink,1.02f);
                const auto* TimingPoint=Parallel?nullptr:D.Timing.target(Point->atM);
                FitField(PassLine,47.f+TagWidth,122.f,1.02f,(TimingPoint?157.f:278.f)-TagWidth,Muted,Mode->CaptionFont);
                if(TimingPoint)FitField(FString(TEXT("参考目標 "))+Clock(ot::game::scheduledSeconds(TimingPoint->seconds,Service.calls.front().depS,int(D.TimeOfDay))),206,122,1.04f,125.f,Teal,Mode->CaptionFont);
                FitName(U(Point->name),36.f,147.f,1.49f,193.f);
                Center(RemainingText(Point->atM-S.displayPathM),286.f,147.f,Muted,1.19f);
            }
        }
        if(D.Timing.last>=0 && S.tick>=D.Timing.shown && S.tick-D.Timing.shown<360 &&
           !D.World.Platforms.Misaligned && S.pathM>=D.Timing.points[D.Timing.last].m && S.pathM-D.Timing.points[D.Timing.last].m<300.){
            const bool OnTime=FMath::Abs(D.Timing.delta)<=1;
            Box(22,172,322,36,9,Pane);
            FitName(U(D.Timing.points[D.Timing.last].name),36,190,1.23f,103.f);
            FitField(FString::Printf(TEXT("%s  %+d 秒    定通 %d / %d"),OnTime?TEXT("定通"):D.Timing.delta<0?TEXT("早通"):TEXT("遅通"),
                     D.Timing.delta,D.Timing.perfect,D.Timing.count),147,190,1.13f,184.f,OnTime?Teal:Paper,Mode->CaptionFont);
        }else if (D.World.Platforms.Misaligned) {
            Box(22,172,322,33,9,Pane);
            Center(TEXT("停止位置ずれ　ホームドア閉鎖中"),183,188,Gold,1.18f);
        }
        if (Hud.showAtcBadge || Hud.showPreview) {
            Box(X+6,99,336,32,10,Pane);
            if (Hud.showAtcBadge) Label(TEXT("◆ ATC  ")+Value(Hud.commandKmh),X+23,105,Blue,1.18f);
            if (Hud.showPreview) Label(FString::Printf(TEXT("予告  %d km/h   %s"),*Hud.previewLimitKmh,*RemainingText(*Hud.previewRemainingM)),X+133,105,Gold,1.14f);
        }
        const float B=Height-62;
        // Both positions remain visible together. A percentage denotes a
        // continuous controller command between two physical game detents.
        using HandleModel=ot::game::MasterController;
        const auto Readout=D.CurrentHandles();
        const float TopHandle=B-18;
        Box(22,TopHandle,322,60,13,Pane);
        Rect(182,TopHandle+11,1,38,Muted*.35f);
        auto ShowAxis=[&](float Left,const TCHAR* Name,const TCHAR* Prefix,const TCHAR* Zero,
                          const HandleModel::Axis& Axis,int Count,FLinearColor Accent) {
            const bool Active=Axis.fraction>0.;
            const FString Number=Axis.step==0?FString(Zero):Axis.step>0?
                FString::Printf(TEXT("%s%d"),Prefix,Axis.step):FString::Printf(TEXT("%d%%"),Axis.percent);
            Center(Name,Left+29,TopHandle+23,Active?Paper:Muted,1.12f);
            Center(Number,Left+104,TopHandle+22,Active?Accent:Paper,Axis.step>0?2.00f:1.51f);
            constexpr float Total=132.f,Gap=3.f;
            const float Pitch=(Total+Gap)/Count;
            for(int i=0;i<Count;++i) {
                const float Amount=FMath::Clamp(float(Axis.fraction*Count)-i,0.f,1.f);
                const float WidthBar=Pitch-Gap;
                const float Start=Left+i*Pitch;
                if(Amount<1.f)Rect(Start,TopHandle+42,WidthBar,5,FLinearColor(.052f,.092f,.128f,.98f));
                if(Amount>0.f)Rect(Start,TopHandle+42,FMath::Max(1.f,WidthBar*Amount),5,Accent);
            }
        };
        ShowAxis(36,TEXT("マスコン"),TEXT("P"),TEXT("N"),Readout.power,HandleModel::PowerSteps,Teal);
        ShowAxis(197,TEXT("ブレーキ"),TEXT("B"),TEXT("緩解"),Readout.brake,HandleModel::BrakeSteps,Gold);
        if (!Navigator && (D.Run->automatic() || D.Run->replaying())) {
            Box(22,TopHandle-37,112,30,9,FLinearColor(.006f,.12f,.14f,.95f));
            Center(D.Run->replaying()?TEXT("リプレイ"):TEXT("自動運転"),78,TopHandle-22,Teal,1.22f);
        }
        const int Task=D.StationTask();
        if(Task>=0){
            Box(358,B,316,42,11,Pane);
            Center(Task==0?TEXT("J    国府津で連結ゲーム"):TEXT("J    御殿場で連結ゲーム"),516,B+21,Teal,1.28f);
        }else if (!D.Status.IsEmpty() || D.Run->finished()) {
            Box(358,B,316,42,11,Pane);Label(D.Run->finished()?TEXT("再生終了"):D.Status,373,B+11,Paper,1.07f);
        }
        ot::game::Interchange ChangeAt;
        if (!D.PauseOpen && !D.SettingsOpen && !D.ShowHelp && S.callIndex+1<Service.calls.size() &&
            ot::game::connectsSoon(D.Index>=0,S.phase==ot::sim::RunPhase::Running,Hud.remainingM.value_or(-1.))) {
            ChangeAt=ot::game::connections(Service.calls[S.callIndex+1].nodeId,End);
        }
        if (ChangeAt.count>0) {
            const uint64 Elapsed=Mode->Drive->TransferTime.elapsed(D.Generation,S.generation,S.callIndex,S.tick);
            const auto Page=ot::game::transferPage(ChangeAt.count,Elapsed);
            constexpr float Cell=253.f,PanelWidth=Cell+20.f;
            const float Left=Width-22-PanelWidth;
            const float PanelHeight=53.f+36.f*Page.capacity;
            const float Top=Height-20-PanelHeight;
            Box(Left,Top,PanelWidth,PanelHeight,13,FLinearColor(.005f,.014f,.029f,.94f));
            Label(TEXT("乗換案内"),Left+14,Top+10,Teal,1.14f);
            FitName(U(Station),Left+94,Top+19,1.21f,Page.total>1?116.f:154.f);
            if (Page.total>1) {
                Center(FString::Printf(TEXT("%d/%d"),Page.number,Page.total),Left+PanelWidth-33.f,Top+18,Muted,1.12f);
                for (int i=0;i<Page.total;++i)
                    Rect(Left+PanelWidth-48+16*i,Top+30,13,2,i==Page.number-1?Teal:Muted*.37f);
            }
            Rect(Left+14,Top+37,PanelWidth-28,1,Muted*.32f);
            for (int i=Page.first;i<Page.limit;++i) {
                const auto& Link=ChangeAt.lines[i];
                const float LX=Left+14;
                const float LY=Top+60+36*(i-Page.first);
                const auto Tint=FLinearColor::FromSRGBColor(FColor(uint8(Link.rgb>>16),uint8(Link.rgb>>8),uint8(Link.rgb)));
                Box(LX+2,LY-10,5,20,2,Tint);
                constexpr float Gap=17.f;
                FitName(UTF8_TO_TCHAR(Link.name),LX+Gap,LY,1.19f,Cell-Gap-9.f);
            }
        } else if (D.World.Nearby().family>=0 && D.World.Seen.allow(D.World.Nearby().family) && !D.ShowTelemetry && S.phase==ot::sim::RunPhase::Running) {
            const auto& Other=ot::traffic::Types[D.World.Nearby().family];
            Box(Width-357,B,335,42,11,Pane);
            Center(FString::Printf(TEXT("%s    %d両"),UTF8_TO_TCHAR(Other.name),Other.count),Width-190,B+21,Muted,1.07f);
        }
        if (S.phase==ot::sim::RunPhase::Ready) {
            Box(Width-318,B,296,42,11,Pane);
            Center(TEXT("D   自動運転     H   操作案内    Enter ポーズ"),Width-170,B+21,Paper,1.05f);
        }
        Rect(0,Height-2,Width*float(Hud.routeRatio),2,Teal);
    }
    using ot::sim::RunPhase;
    FString Prompt;
    if (S.phase==RunPhase::Failed) Prompt=D.PadNow.connected?(D.PadNow.nintendo?TEXT("停止位置超過    A で再試行"):TEXT("停止位置超過    × で再試行")):TEXT("停止位置超過    R で再試行");
    else if (D.Run->coupling().score() && !S.joinPrompt &&
             (S.phase==RunPhase::Completed || S.phase==RunPhase::Stopped) &&
             !Sim.stopRecords().empty() && Sim.stopRecords().back().tick==D.Run->coupling().startTick) {
        const auto& Contact=D.Run->coupling();
        Prompt=FString::Printf(TEXT("連結成功    %.2f km/h    %d 点"),Contact.kmh(),Contact.score());
    }
    else if (S.phase==RunPhase::Completed) Prompt=TEXT("運転終了");
    else if (S.joinPrompt) {
        if (D.Run->automatic() || (D.Run->replaying() && !D.Run->distanceMode())) {
            Prompt=D.Run->replaying()?TEXT("連結リプレイ"):TEXT("自動連結中");
        } else if (!D.PauseOpen && !D.SettingsOpen && !D.ShowHelp && D.Gallery<0) {
            using Approach=ot::sim::CouplingApproach;
            const auto& A=D.Run->coupling();
            const float X=Width*.5f,Y=Height*.5f;
            const auto Accent=A.failed() || A.tooFast()?Red:A.speed?Teal:Gold;
            Box(X-246,Y-101,492,202,16,FLinearColor(.005f,.015f,.032f,.96f));
            Center(TEXT("連結距離"),X-165,Y-61,Paper,1.32f);
            Center(FString::Printf(TEXT("%.2f m"),A.metres()),X,Y-61,Paper,2.25f);
            Center(FString::Printf(TEXT("残り %.1f 秒"),(Approach::duration-A.ticks)/60.),X+158,Y-61,Gold,1.23f);
            const float Gap=198.f*float(A.gap)/Approach::initialGap;
            Rect(X-210,Y-3,420,6,Muted*.37f);
            Rect(X-2,Y-15,4,30,Teal);
            for (int K=-8;K<=8;++K)
                Rect(X+K*24.75f-1,Y+9,2,K%4==0?10:5,Muted);
            Rect(X-210,Y-3,210-Gap,6,Accent);
            Rect(X+Gap,Y-3,210-Gap,6,Accent);
            for (int Side:{-1,1}) Rect(X+Side*Gap-3,Y-11,6,22,Paper);
            Center(FString::Printf(TEXT("接近 %.2f km/h    接触は %d km/h 以下"),A.kmh(),Approach::limitKmh),X,Y+40,Accent,1.32f);
            const auto Hint=D.Run->replaying()?TEXT("リプレイ"):
                A.result==Approach::Result::Timeout?TEXT("時間切れ    ↑ で再挑戦"):
                A.result==Approach::Result::TooFast?TEXT("衝撃過大    ↑ で再挑戦"):
                A.failed()?TEXT("編成エラー    ↑ で再挑戦"):
                TEXT("↑ 力行    ↓ 制動     ゆっくり接触で高得点");
            Center(Hint,X,Y+74,Paper,1.23f);
        }
    }
    else if (S.activeDoorCut) Prompt=S.carCount>11?TEXT("田浦    ホーム外の扉は開きません"):TEXT("田浦    先頭車・2両目の一番前は開きません");
    else if (S.phase==RunPhase::Stopped) Prompt=ot::game::DoorCycle::closing(Sim)?TEXT("戸閉め    発車できます"):TEXT("停車完了");
    // Marks for the last stop, then a sheet for the whole run at the terminus.
    const auto& Review=D.Run->review();
    const auto* Leg=Review.latest();
    const bool Clear=!D.PauseOpen && !D.SettingsOpen && !D.ShowHelp && D.TimetablePage<0 && D.Gallery<0 && !S.joinPrompt;
    const auto Late=[](int Seconds) {
        return FMath::Abs(Seconds)<=15?FString(TEXT("定時")):
            FString::Printf(TEXT("%d秒%s"),FMath::Abs(Seconds),Seconds>0?TEXT("遅れ"):TEXT("早着"));
    };
    using EAts=ot::game::AtsConfirm::State;
    if (Clear && D.Ats.state!=EAts::Clear) {
        const bool Trip=D.Ats.emergency(),Alarm=D.Ats.state==EAts::Alarm;
        const TCHAR* Button=!D.PadNow.connected?TEXT("X"):D.PadNow.nintendo?TEXT("A"):TEXT("×");
        const float X=Width*.5f-215;
        Box(X,163,430,66,14,Pane);
        Box(X+14,176,82,40,8,Alarm || Trip?Red:Teal);
        Center(TEXT("ATS"),X+55,196,Paper,1.6f);
        const FString Line=Trip?(S.speedMps<.05?FString::Printf(TEXT("非常制動    %s で復帰"),Button):FString(TEXT("非常制動    停止まで待機"))):
            Alarm?FString::Printf(TEXT("%s で確認    あと %.1f 秒"),Button,D.Ats.secondsLeft()):FString(TEXT("確認しました"));
        Center(Line,X+262,Alarm && D.Ats.cutPower?186:196,Trip?Red:Paper,1.4f);
        if (Alarm && D.Ats.cutPower) Center(TEXT("力行を切ってから確認"),X+262,212,Gold,1.05f);
    }
    if (Clear && Leg && !Leg->assisted && S.phase==RunPhase::Stopped && !Sim.stopRecords().empty() &&
        S.tick-Sim.stopRecords().back().tick<60*7) {
        const float X=Width*.5f-250;
        Box(X,163,500,76,14,Pane);
        Label(FString::Printf(TEXT("%d"),Leg->total()),X+20,172,Leg->total()>=80?Teal:Gold,2.9f);
        Label(TEXT("点"),X+91,196,Muted,1.2f);
        const FString Names[]={FString::Printf(TEXT("停止 %+.0f cm"),Leg->errorM*100.),Late(Leg->lateS),
            Leg->overKmh>0.?FString::Printf(TEXT("超過 %.0f km/h"),Leg->overKmh):FString(TEXT("速度")),TEXT("乗り心地")};
        const int Points[]={Leg->stop,Leg->time,Leg->speed,Leg->comfort},Full[]={40,20,20,20};
        for (int I=0;I<4;++I) {
            const float Px=X+172+I*86;
            Center(Names[I],Px,184,Muted,1.02f);
            Center(FString::Printf(TEXT("%d / %d"),Points[I],Full[I]),Px,211,Points[I]*5>=Full[I]*4?Paper:Gold,1.22f);
        }
    }
    if (Clear && S.phase==RunPhase::Completed && !Review.legs().empty()) {
        const auto& Legs=Review.legs();
        const int Shown=FMath::Min(8,int(Legs.size())),First=int(Legs.size())-Shown;
        const float Tall=132+Shown*27,X=Width*.5f-300,Y=170;
        Box(X,Y,600,Tall,18,FLinearColor(.005f,.015f,.032f,.95f));
        Label(TEXT("運転成績"),X+26,Y+18,Paper,1.7f);
        const int Mean=Review.average();
        if (Mean>=0) {
            Center(UTF8_TO_TCHAR(ot::game::DriveReview::grade(Mean)),X+448,Y+37,Mean>=80?Teal:Gold,2.7f);
            Center(FString::Printf(TEXT("平均 %d 点"),Mean),X+530,Y+37,Paper,1.3f);
        } else Center(TEXT("自動運転のため採点なし"),X+470,Y+35,Muted,1.2f);
        const TCHAR* Heads[]={TEXT("停止位置"),TEXT("時刻"),TEXT("速度超過"),TEXT("点")};
        const float Cols[]={264,362,460,552};
        for (int I=0;I<4;++I) Center(Heads[I],X+Cols[I],Y+77,Muted,1.04f);
        for (int I=0;I<Shown;++I) {
            const auto& Row=Legs[First+I];
            const float Py=Y+103+I*27;
            const auto Name=Sim.nodeNames().find(Service.calls[Row.call].nodeId);
            Label(U(Name==Sim.nodeNames().end()?Service.calls[Row.call].nodeId:Name->second),X+26,Py-10,Paper,1.2f);
            const FString Cells[]={FString::Printf(TEXT("%+.0f cm"),Row.errorM*100.),Late(Row.lateS),
                Row.overKmh>0.?FString::Printf(TEXT("%.0f km/h"),Row.overKmh):FString(TEXT("なし")),
                Row.assisted?FString(TEXT("自動")):FString::FromInt(Row.total())};
            for (int J=0;J<4;++J)
                Center(Cells[J],X+Cols[J],Py,J==3 && !Row.assisted?(Row.total()>=80?Teal:Gold):Row.assisted?Muted:Paper,1.12f);
        }
        if (First) Center(FString::Printf(TEXT("最後の %d 駅を表示    全 %d 駅"),Shown,int(Legs.size())),X+300,Y+Tall-13,Muted,1.f);
    }
    if (S.phase==RunPhase::Stopped && D.Run->automatic()) {
        Prompt+=FString::Printf(TEXT("    発車まで %d 秒"),int(std::ceil(ot::game::waitForDeparture(Sim))));
    }
    if (!Prompt.IsEmpty() && !D.PauseOpen && !D.SettingsOpen) {
        Box(Width*.5f-190,110,380,45,18,Pane); Center(Prompt,Width*.5f,132,Gold,1.36f);
    }
    if (D.ShowTelemetry && !D.SettingsOpen && !D.PauseOpen) {
        const float X=Width-354;
        Box(X,144,332,177,12,Pane);
        Label(FString::Printf(TEXT("%s   %s   %s"),GDynamicRHI?GDynamicRHI->GetName():TEXT("—"),BuildConfigName(),*QualityName(D.Graphics.Preset)),X+16,154,Blue);
        Label(FString::Printf(TEXT("更新 %.1f Hz   1%% %.1f   %.1f ms   p95 %.1f"),D.Fps,D.LowFps,D.FrameMs,D.P95Ms),X+16,180,Paper,1.06f);
        Label(FString::Printf(TEXT("GT %.1f    RT %.1f    GPU %.1f ms"),D.LastGtMs,D.LastRtMs,D.LastGpuMs),X+16,201,Paper,1.1f);
        Label(FString::Printf(TEXT("Draw %d    Tris %d    %.0f MiB"),D.LastDrawCalls,D.LastPrimitives,double(D.PeakPhysicalBytes)/1048576.),X+16,222,Paper,1.1f);
        Label(FString::Printf(TEXT("区間 %d    %.2f ms    最大 %.2f ms"),D.World.ActiveCell(),D.World.LastTileSwapMs(),D.World.MaxTileSwapMs()),X+16,243,Gold,1.1f);
        Label(FString::Printf(TEXT("読込 %.1f ms    距離 %.1f m"),D.LoadMs,S.pathM),X+16,264,Muted,1.1f);
        Label(D.ResourceText,X+16,285,Muted,1.12f);
    }
    if (D.TimetablePage>=0) {
#include "Timetable.inl"
        return;
    }
    if (D.SettingsOpen || D.PauseOpen || D.ShowHelp) {
        if (D.Home.active())Rect(0,0,Width,Height,FLinearColor(.002f,.006f,.016f,.68f));
        const bool Settings=D.SettingsOpen;
        const float X=Width*.5f-253;
        const float Y=(Height-(Settings?626.f:D.PauseOpen?506.f:514.f))*.5f;
        const float Size=Settings?626:D.PauseOpen?506:514;
        Box(X,Y,506,Size,21,Ink);
        Label(Settings?TEXT("システム設定"):D.PauseOpen?TEXT("一時停止"):TEXT("操作案内"),X+25,Y+16,Paper,1.77f);
        if (D.Home.active())Label(TEXT("OPENTRAIN    /    SYSTEM"),X+282,Y+25,Teal,1.04f);
        else FitField(FString::Printf(TEXT("%s   %d 両    %s / %s"),*RunModel,int(S.carCount),Hours[int(D.TimeOfDay)],*WeatherName),X+200,Y+33,1.08f,284.f,Teal,Mode->CaptionFont);
        Rect(X+24,Y+59,458,1,Muted*.37f);
        auto Row=[&](int I,FString Name,FString V,bool On) {
            const float Pos=Y+69+I*(Settings?28:41);
            if (On) Box(X+17,Pos,472,Settings?27:38,7,FLinearColor(.035f,.185f,.213f,.98f));
            const float T=Pos+(Settings?3:8);
            Label(Name,X+33,T,On?Paper:Muted,1.27f);
            if (!V.IsEmpty()) Center((On?TEXT("‹   "):TEXT(""))+V+(On?TEXT("   ›"):TEXT("")),X+377,T+10.5f,On?Teal:Paper,1.23f);
        };
        if (Settings) {
            const auto& G=D.DraftGraphics;
            const TCHAR* AAs[]={TEXT("オフ"),TEXT("FXAA"),TEXT("TAA")};
            const TCHAR* Ref[]={TEXT("オフ"),TEXT("環境"),TEXT("高精細")};
            auto Yes=[](bool B){return B?TEXT("オン"):TEXT("オフ");};
            const TCHAR* Names[]={TEXT("運転情報の配置"),TEXT("クオリティモード"),TEXT("解像度"),TEXT("内部解像度"),TEXT("描画距離"),
                TEXT("影"),TEXT("反射"),TEXT("アンチエイリアス"),TEXT("テクスチャ"),TEXT("雨粒・雪片"),TEXT("植生"),TEXT("垂直同期"),TEXT("フレーム上限")};
            FString Values[]={Location,QualityName(G.Preset),D.ResolutionName(G.Resolution),
                FString::FromInt(G.ScreenPercentage)+TEXT("%"),FString::FromInt(G.ViewDistanceTiles*500)+TEXT(" m"),D.World.UsesBakedShadows()?TEXT("固定陰影"):Yes(G.Shadows),Ref[G.Reflections],
                G.TemporalUpsampling && ot::settings::temporalPair(G)?TEXT("TAAU"):AAs[G.AntiAliasing],Textures[G.TextureQuality],Yes(G.RainDrops),G.Foliage==2?TEXT("高密度"):G.Foliage?TEXT("標準"):TEXT("オフ"),Yes(G.VSync),G.MaxFps==0?FString(TEXT("無制限")):FString::FromInt(G.MaxFps)+TEXT(" fps")};
            for (int i=0;i<13;++i) Row(i,Names[i],Values[i],D.SettingsRow==i);
            const TCHAR* Styles[]={TEXT("ナイト"),TEXT("モノクロ"),TEXT("航空写真")};
            Row(13,TEXT("ナビの地図"),Styles[D.DraftMapStyle],D.SettingsRow==13);
            const TCHAR* DistanceUnits[]={TEXT("標準（自動）"),TEXT("km 固定"),TEXT("m 固定")};
            const TCHAR* PaModes[]={TEXT("自動＋車掌"),TEXT("自動放送"),TEXT("車掌"),TEXT("オフ")};
            Row(14,TEXT("残距離の単位"),DistanceUnits[D.DraftDistanceUnit],D.SettingsRow==14);
            Row(15,TEXT("車内放送"),PaModes[D.DraftAnnouncementMode],D.SettingsRow==15);
            Row(16,TEXT("走行ベンチマーク"),TEXT("F8    武蔵小杉 → 西大井"),D.SettingsRow==16);
            const TCHAR* WheelModes[]={TEXT("オフ"),TEXT("上で力行"),TEXT("下で力行")};
            Row(17,TEXT("マスコンのホイール操作"),WheelModes[D.DraftWheel],D.SettingsRow==17);
            Center(TEXT("↑ ↓ 選択     ← → 変更     Enter 決定     Esc 取消     BS 画質リセット"),Width*.5f,Y+590,Muted,1.08f);
        } else if (D.PauseOpen) {
            Row(0,TEXT("運転に戻る"),TEXT(""),D.PauseRow==0);
            Row(1,TEXT("運転情報の配置"),Location,D.PauseRow==1);
            Row(2,TEXT("システム設定"),TEXT(""),D.PauseRow==2);
            Row(3,TEXT("自動運転"),D.Run->replaying()?TEXT("再生中"):D.Run->automatic()?TEXT("オン"):TEXT("オフ"),D.PauseRow==3);
            Row(4,TEXT("運転時刻表"),TEXT("F1"),D.PauseRow==4);
            Row(5,D.Index<0?TEXT("路線図"):TEXT("広域路線図"),TEXT("M    移動"),D.PauseRow==5);
            const bool AtApproach=ot::game::TravelRate::approach(Sim) || ot::game::TravelRate::terminal(S);
            Row(6,TEXT("走行速度　F7"),AtApproach?FString(TEXT("等速のみ")):D.Rate.factor==1?FString(TEXT("等速")):FString::Printf(TEXT("%d 倍"),D.Rate.factor),D.PauseRow==6);
            Row(7,TEXT("タイトルへ戻る"),TEXT(""),D.PauseRow==7);
            Row(8,TEXT("終了"),TEXT(""),D.PauseRow==8);
            Center(TEXT("← → 変更     Enter 決定     Esc 再開"),Width*.5f,Y+470,Muted,1.17f);
        } else {
            const TCHAR* Rows[]={TEXT("↑ ↓   ノッチ  同時押しで中立     W / S   力行・制動"),
                TEXT("D / X・□    自動運転     力行・制動で手動に戻る"),
                TEXT("C / R3 / 右スティック上下     運転台の表示切り替え"),
                TEXT("V   視点    G   車両展示室    Tab   次の便    F7   等速・2倍・4倍"),
                D.World.Quiet?TEXT("U   音を出す    X   ATS確認    A   ATC    Space   警笛"):
                              TEXT("U   消音する    X   ATS確認    A   ATC    Space   警笛"),
                D.WheelMode==1?TEXT("ホイール   上で力行・下で制動    手動運転中のみ"):
                D.WheelMode==2?TEXT("ホイール   下で力行・上で制動    手動運転中のみ"):
                TEXT("連結時   ↑ 力行   ↓ 制動   15秒以内に低速で接触"),
                TEXT("Enter ポーズ    M   広域路線図    N   ナビ    O   設定    F2   HUD"),
#if PLATFORM_MAC
                TEXT("T / Y   時間帯・天候     F3   計測     Touch Bar / F4   画質"),
#else
                TEXT("T / Y     時間帯・天候       F3     計測       F4     画質"),
#endif
                TEXT("F5 / F9 / F6     保存・復帰・再生       B     BVE取込"),
                TEXT("F1   運転時刻表      H   案内を閉じる      Esc   ポーズ")};
            for (int i=0;i<int(UE_ARRAY_COUNT(Rows));++i) Label(Rows[i],X+29,Y+73+i*30,Paper,1.21f);
            Rect(X+24,Y+398,458,1,Muted*.37f);
            Center(TEXT("VOICEVOX:四国めたん   /   VOICEVOX:玄野武宏"),Width*.5f,Y+417,Muted,1.02f);
            Center(TEXT("地図    © OpenStreetMap contributors    ODbL 1.0"),Width*.5f,Y+440,Muted,1.08f);
            Center(TEXT("openstreetmap.org/copyright    ·    OpenFreeMap    ·    © OpenMapTiles"),Width*.5f,Y+460,Muted,1.00f);
            Center(TEXT("航空写真    国土地理院「全国最新写真」を加工して使用"),Width*.5f,Y+484,Muted,1.06f);
            Center(FString::Printf(TEXT("%s   %s    %s"),Views[FMath::Clamp(D.View,0,4)],*QualityName(D.Graphics.Preset),
                *(Destination+TEXT(" 行"))),Width*.5f,Y+379,Teal,1.1f);
        }
    }
