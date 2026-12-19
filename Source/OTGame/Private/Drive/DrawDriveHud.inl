    const float Scale=FMath::Max(.4f,FMath::Min(W/1280.f,H/720.f));
    const float Width=W/Scale, Height=H/Scale;
    const FLinearColor Muted(.47f,.61f,.69f), Teal(.105f,.86f,.75f), Pane(.005f,.015f,.032f,.89f);
    auto Rect=[&](float X,float Y,float A,float B,FLinearColor C) {
        DrawRect(C,X*Scale,Y*Scale,A*Scale,B*Scale);
    };
    auto Label=[&](const FString& T,float X,float Y,FLinearColor C,float Z=1.24f) {
        DrawText(T,C,X*Scale,Y*Scale,nullptr,Z*Scale);
    };
    auto Center=[&](const FString& T,float X,float Y,FLinearColor C,float Z=1.24f) {
        float TX=0,TY=0; GetTextSize(T,TX,TY,nullptr,Z);
        Label(T,X-TX*.5f,Y-TY*.5f,C,Z);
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
    if (!D.Run) {Box(20,20,420,56,12,Pane); Label(D.Status,40,36,Gold); return;}
    const auto& Sim=D.Run->state();
    const auto& S=Sim.currentSnapshot();
    const auto& Service=Sim.service();
    if (S.detachBlackout) {
        DrawRect(FLinearColor::Black,0,0,W,H);
        if (!D.PauseOpen && !D.SettingsOpen) return;
    }
    if (D.HideHud && !D.SettingsOpen && !D.PauseOpen && !D.ShowHelp && !D.ShowTelemetry && !S.joinPrompt &&
        S.phase!=ot::sim::RunPhase::Failed && !S.activeDoorCut && S.phase!=ot::sim::RunPhase::Completed) return;
    const auto Hud=ot::sim::buildHudDisplay(S,Service,Sim.resolvedPath(),Sim.nodeNames());
    const auto& End=Service.calls.back().nodeId;
    const auto EndName=Sim.nodeNames().find(End);
    const auto Destination=U(EndName==Sim.nodeNames().end()?End:EndName->second);
    const bool Legacy=Service.era.find("legacy")!=std::string::npos;
    const TCHAR* Models[]={TEXT("113系"),TEXT("E217系"),TEXT("E235系1000番台")};
    const TCHAR* Ranks[]={TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Ultra")};
    const TCHAR* Views[]={TEXT("運転台"),TEXT("車外"),TEXT("普通車"),TEXT("グリーン車  2階"),TEXT("グリーン車  1階")};
    const TCHAR* WeatherNames[]={TEXT("晴"),TEXT("曇"),TEXT("雨")};
    const TCHAR* Hours[]={TEXT("朝"),TEXT("昼"),TEXT("夕方"),TEXT("夜")};
    const auto Where=D.SettingsOpen?D.HudPref.draft:D.HudPref.active;
    const bool Pill=Where==ot::game::HudLocation::CenterPill;
    const FString Location=Pill?TEXT("中央ピル"):TEXT("右上");
    auto Value=[](std::optional<int32> N){return N?FString::FromInt(*N):FString(TEXT("—"));};
    auto Clock=[](int T){return FString::Printf(TEXT("%02d:%02d:%02d"),T/3600,T/60%60,T%60);};
    const FString Arrival=Hud.nextArrivalS?Clock(ot::game::scheduledSeconds(*Hud.nextArrivalS,Service.calls.front().depS,int(D.TimeOfDay))):FString(TEXT("--:--:--"));
    const int Series=FMath::Clamp(D.World.Fleet.Series,0,2);
    if (D.Gallery>=0 && !D.PauseOpen && !D.SettingsOpen) {
        if (D.World.Traffic.Inspect>=0) {
            const auto& Type=ot::traffic::Types[D.World.Traffic.Inspect];
            const bool Loaded=D.World.Traffic.Current.family==D.World.Traffic.Inspect;
            Box(21,18,435,65,14,Pane);
            Label(FString::Printf(TEXT("すれ違い車両    %02d / %d     %d両    架空ダイヤ"),D.World.Traffic.Inspect+1,ot::traffic::Count,Type.count),40,26,Teal,1.1f);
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
    if (!S.detachBlackout && !D.HideHud) {
        const float X=D.HudPref.position(Width,348,22,D.SettingsOpen), Y=19;
        Box(X,Y,348,72,Pill?36.f:14.f,Pane);
        const bool Over=Hud.limitKmh && Hud.speedKmh>*Hud.limitKmh;
        // Independent high-contrast seven-segment display for the current speed.
        const uint8 Masks[]={63,6,91,79,102,109,125,7,127,111};
        auto Digit=[&](int N,float DX){
            const uint8 Mask=Masks[FMath::Clamp(N,0,9)];
            const float DY=Y+16;
            const FLinearColor Color=Over?Red:Paper;
            for (int i=0;i<7;++i) {
                if (!(Mask&(1<<i))) continue;
                const bool Horizontal=i==0 || i==3 || i==6;
                if (Horizontal) Rect(DX+3,DY+(i==0?0:i==6?18:36),16,4,Color);
                else Rect(DX+((i==1 || i==2)?18:0),DY+((i==1 || i==5)?3:21),4,16,Color);
            }
        };
        const int Speed=FMath::Clamp(Hud.speedKmh,0,999);
        if (Speed>=100) Digit(Speed/100,X+17);
        if (Speed>=10) Digit(Speed/10%10,X+(Speed<100?33:43));
        Digit(Speed%10,X+(Speed<10?41:Speed<100?59:69));
        Label(TEXT("km/h"),X+102,Y+34,Muted,1.1f);
        Rect(X+145,Y+14,1,44,Muted*.44f);
        Center(TEXT("制限"),X+183,Y+19,Muted,1.04f);
        Center(Value(Hud.limitKmh),X+183,Y+45,Over?Red:Paper,1.96f);
        Rect(X+219,Y+14,1,44,Muted*.44f);
        Center(TEXT("到着予定"),X+278,Y+19,Teal,1.02f);
        Center(Arrival,X+278,Y+45,Paper,1.5f);
        Box(22,19,266,72,14,Pane);
        Box(38,32,40,20,6,Teal);
        Center(TEXT("停車"),58,42,Ink,1.05f);
        Label(Hud.nextStationName?U(*Hud.nextStationName):TEXT("終着"),88,25,Paper,1.66f);
        if (Hud.remainingM) Center(FString::Printf(TEXT("%.0f m"),*Hud.remainingM),237,43,Paper,1.18f);
        const int Now=ot::game::scheduledSeconds(Service.calls.front().depS+int64(S.tick/60),Service.calls.front().depS,int(D.TimeOfDay));
        Label(Destination+TEXT(" 行"),39,59,Muted,1.07f);
        Label(Clock(Now),202,59,Muted,1.06f);
        Rect(37,84,236,2,Muted*.33f); Rect(37,84,float(Hud.legRatio)*236,2,Teal);
        if (const auto* Point=D.Guide.next(S.displayPathM)) {
            if (Point->kind!=ot::game::GuideKind::Stop && Hud.remainingM && Point->atM<S.displayPathM+*Hud.remainingM-.5) {
                const bool Parallel=Point->kind==ot::game::GuideKind::Parallel;
                Box(22,98,266,47,10,Pane);
                Label(Parallel?TEXT("通過案内"):TEXT("通過"),36,103,Parallel?Blue:Gold,1.04f);
                Label(U(Point->name),102,108,Paper,1.42f);
                Label(FString::Printf(TEXT("%.0f m"),Point->atM-S.displayPathM),214,111,Muted,1.06f);
                Label(Parallel?U(Point->line):Point->line.empty()?FString(TEXT("停車なし")):U(Point->line),36,123,Muted,.84f);
            }
        }
        if (Hud.showAtcBadge || Hud.showPreview) {
            Box(X+6,99,336,32,10,Pane);
            if (Hud.showAtcBadge) Label(TEXT("◆ ATC  ")+Value(Hud.commandKmh),X+23,105,Blue,1.18f);
            if (Hud.showPreview) Label(FString::Printf(TEXT("予告  %d km/h   %.0f m"),*Hud.previewLimitKmh,*Hud.previewRemainingM),X+133,105,Gold,1.14f);
        }
        const float B=Height-62;
        Box(21,B,112,42,12,Pane);
        const auto Active=D.LastBrake>.01f?Gold:D.LastThrottle>.01f?Teal:Muted;
        const auto Text=D.LastBrake>.01f?TEXT("制動"):D.LastThrottle>.01f?TEXT("力行"):TEXT("惰行");
        const float Effort=FMath::Max(D.LastThrottle,D.LastBrake);
        Label(Text,35,B+9,Active,1.16f);
        Label(FString::Printf(TEXT("%.0f%%"),Effort*100),80,B+9,Paper,1.18f);
        Rect(35,B+33,83.f*Effort,2,Active);
        if (!D.Status.IsEmpty() || D.Run->finished()) {
            Box(147,B,316,42,11,Pane);Label(D.Run->finished()?TEXT("再生終了"):D.Status,162,B+11,Paper,1.07f);
        }
        if (D.World.Traffic.Current.family>=0 && !D.ShowTelemetry && S.phase==ot::sim::RunPhase::Running) {
            const auto& Other=ot::traffic::Types[D.World.Traffic.Current.family];
            Box(Width-357,B,335,42,11,Pane);
            Center(FString::Printf(TEXT("架空    %s    %d両"),UTF8_TO_TCHAR(Other.name),Other.count),Width-190,B+21,Muted,1.07f);
        }
        if (S.phase==ot::sim::RunPhase::Ready) {
            Box(Width-197,B,175,42,11,Pane);
            Center(TEXT("H   操作案内    P   ポーズ"),Width-109,B+21,Muted,1.05f);
        }
        Rect(0,Height-2,Width*float(Hud.routeRatio),2,Teal);
    }
    using ot::sim::RunPhase;
    FString Prompt;
    if (S.phase==RunPhase::Failed) Prompt=TEXT("停止位置超過    R で再試行");
    else if (S.phase==RunPhase::Completed) Prompt=TEXT("運転終了");
    else if (S.joinPrompt) Prompt=FString::Printf(TEXT("%s連結   Space   %d / %d   R で再試行"),
        S.joinPrompt->lastAttemptFailed?TEXT("再挑戦   "):TEXT(""),int(S.tick-S.joinPrompt->startTick),int(S.joinPrompt->targetTick));
    else if (S.activeDoorCut) Prompt=TEXT("田浦    先頭車ドアカット");
    else if (S.phase==RunPhase::Stopped) Prompt=TEXT("停車完了");
    if (!Prompt.IsEmpty() && !D.PauseOpen && !D.SettingsOpen) {
        Box(Width*.5f-190,110,380,45,18,Pane); Center(Prompt,Width*.5f,132,Gold,1.36f);
    }
    if (D.ShowTelemetry && !D.SettingsOpen && !D.PauseOpen) {
        const float X=Width-354;
        Box(X,144,332,177,12,Pane);
        Label(FString::Printf(TEXT("%s   %s   %s"),GDynamicRHI?GDynamicRHI->GetName():TEXT("—"),BuildConfigName(),Ranks[int(D.Graphics.Preset)]),X+16,154,Blue);
        Label(FString::Printf(TEXT("%.1f FPS   1%% %.1f   %.1f ms   p95 %.1f"),D.Fps,D.LowFps,D.FrameMs,D.P95Ms),X+16,180,Paper,1.06f);
        Label(FString::Printf(TEXT("GT %.1f    RT %.1f    GPU %.1f ms"),D.LastGtMs,D.LastRtMs,D.LastGpuMs),X+16,201,Paper,1.1f);
        Label(FString::Printf(TEXT("Draw %d    Tris %d    %.0f MiB"),D.LastDrawCalls,D.LastPrimitives,double(D.PeakPhysicalBytes)/1048576.),X+16,222,Paper,1.1f);
        Label(FString::Printf(TEXT("区間 %d    %.2f ms    最大 %.2f ms"),D.World.ActiveCell(),D.World.LastTileSwapMs(),D.World.MaxTileSwapMs()),X+16,243,Gold,1.1f);
        Label(FString::Printf(TEXT("読込 %.1f ms    距離 %.1f m"),D.LoadMs,S.pathM),X+16,264,Muted,1.1f);
        Label(D.ResourceText,X+16,285,Muted,1.12f);
    }
    if (D.SettingsOpen || D.PauseOpen || D.ShowHelp) {
        const bool Settings=D.SettingsOpen;
        const float X=Width*.5f-253;
        const float Y=Settings?110:D.PauseOpen?194:145;
        const float Size=Settings?510:D.PauseOpen?298:409;
        Box(X,Y,506,Size,21,Ink);
        Label(Settings?TEXT("システム設定"):D.PauseOpen?TEXT("一時停止"):TEXT("操作案内"),X+25,Y+16,Paper,1.77f);
        Label(FString::Printf(TEXT("%s   %d 両    %s / %s"),Models[Series],int(S.carCount),Hours[int(D.TimeOfDay)],WeatherNames[int(D.Weather)]),X+251,Y+23,Teal,1.08f);
        Rect(X+24,Y+59,458,1,Muted*.37f);
        auto Row=[&](int I,FString Name,FString V,bool On) {
            const float Pos=Y+69+I*(Settings?29:41);
            if (On) Box(X+17,Pos,472,Settings?28:38,7,FLinearColor(.035f,.185f,.213f,.98f));
            const float T=Pos+(Settings?3:8);
            Label(Name,X+33,T,On?Paper:Muted,1.27f);
            if (!V.IsEmpty()) Center((On?TEXT("‹   "):TEXT(""))+V+(On?TEXT("   ›"):TEXT("")),X+377,T+10.5f,On?Teal:Paper,1.23f);
        };
        if (Settings) {
            const auto& G=D.DraftGraphics;
            const TCHAR* AAs[]={TEXT("オフ"),TEXT("FXAA"),TEXT("TAA")};
            const TCHAR* Ref[]={TEXT("オフ"),TEXT("環境"),TEXT("高精細")};
            auto Yes=[](bool B){return B?TEXT("オン"):TEXT("オフ");};
            const TCHAR* Names[]={TEXT("運転情報の配置"),TEXT("画質"),TEXT("解像度"),TEXT("内部解像度"),TEXT("描画距離"),
                TEXT("影"),TEXT("反射"),TEXT("アンチエイリアス"),TEXT("テクスチャ"),TEXT("雨粒"),TEXT("植生"),TEXT("垂直同期"),TEXT("フレーム上限")};
            FString Values[]={Location,Ranks[int(G.Preset)],D.ResolutionName(G.Resolution),
                FString::FromInt(G.ScreenPercentage)+TEXT("%"),FString::FromInt(G.ViewDistanceTiles*500)+TEXT(" m"),Yes(G.Shadows),Ref[G.Reflections],
                AAs[G.AntiAliasing],Ranks[G.TextureQuality],Yes(G.RainDrops),Yes(G.Foliage),Yes(G.VSync),G.MaxFps==0?FString(TEXT("無制限")):FString::FromInt(G.MaxFps)+TEXT(" fps")};
            for (int i=0;i<13;++i) Row(i,Names[i],Values[i],D.SettingsRow==i);
            Center(TEXT("↑ ↓ 選択     ← → 変更     Enter 保存     O 取消     BS 画質リセット"),Width*.5f,Y+474,Muted,1.08f);
        } else if (D.PauseOpen) {
            Row(0,TEXT("運転に戻る"),TEXT(""),D.PauseRow==0);
            Row(1,TEXT("運転情報の配置"),Location,D.PauseRow==1);
            Row(2,TEXT("システム設定"),TEXT(""),D.PauseRow==2);
            Row(3,TEXT("終了"),TEXT(""),D.PauseRow==3);
            Center(TEXT("← → 配置を変更・保存     Enter 決定     P 再開"),Width*.5f,Y+264,Muted,1.17f);
        } else {
            const TCHAR* Rows[]={TEXT("W / S     力行・制動          RT / LT     アナログ操作"),
                TEXT("C / R3 / 右スティック上下     運転台の表示切り替え"),
                TEXT("V     車内・車外視点       G     車両展示室       Tab     便"),
                TEXT("A     ATC       Space     連結       R     再試行"),
                TEXT("P     ポーズ       O     システム設定       F2     HUD"),
                TEXT("T / Y     時間帯・天候       F3     計測       F4     画質"),
                TEXT("F5 / F9 / F6     保存・復帰・再生       B     BVE取込"),
                TEXT("H     案内を閉じる       Esc     終了")};
            for (int i=0;i<8;++i) Label(Rows[i],X+29,Y+76+i*32,Paper,1.21f);
            Center(FString::Printf(TEXT("%s   %s    %s"),Views[FMath::Clamp(D.View,0,4)],Ranks[int(D.Graphics.Preset)],
                Legacy?TEXT("架空運行・史料未照合"):TEXT("非公式・架空運行")),Width*.5f,Y+368,Teal,1.18f);
        }
    }
