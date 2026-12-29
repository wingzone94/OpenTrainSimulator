        // Read the driver's actual call list. Never infer a stop from a nearby
        // parallel station. Time offsets are shared with the speed cluster.
        const auto& Calls=Service.calls;
        const int Count=int(Calls.size()), First=9*D.TimetablePage, Pages=(Count+8)/9;
        const float X=Width*.5f-308.f, Y=Height*.5f-287.f;
        auto At=[&](int64 Offset) {
            return Clock(ot::game::scheduledSeconds(Offset,Calls.front().depS,int(D.TimeOfDay)));
        };
        Rect(0,0,Width,Height,FLinearColor(0.f,.004f,.013f,.47f));
        Box(X,Y,616,574,18,Ink);
        Box(X+23,Y+22,81,28,7,Teal);
        const bool Local=Service.serviceClass=="local_yokosuka";
        const FString ClassLabel=D.Index<0?FString(TEXT("BVE")):
            FString(UTF8_TO_TCHAR(ot::game::passengerClass(D.Index,Service.id,Service.serviceClass)));
        // Every station on the Sotetsu line, an express from Shin-Yokohama on.
        FString Now=ClassLabel;
        if(const auto* Job=ot::game::expansion::working(Service.id))
            if(ot::game::expansion::sotokyu(Job->route) && !ot::game::expansion::sotokyuJr(Job->route))
                for(int n=0;n<=int(S.callIndex) && n<Count;++n)if(Calls[n].nodeId=="sk_shinyokohama")Now=TEXT("急行");
        const FString& TrainLabel=RunModel;
        Center(Now,X+63,Y+36,Ink,1.03f);
        FitName(Destination+TEXT(" 行"),X+120,Y+35,1.73f,181.f);
        FitName(FString::Printf(TEXT("%s   %d 両"),*TrainLabel,int(S.carCount)),X+315,Y+35,1.13f,201.f);
        Center(FString::Printf(TEXT("%d / %d"),D.TimetablePage+1,Pages),X+563,Y+35,Teal,1.22f);
        Rect(X+24,Y+66,568,1,Muted*.35f);
        Label(TEXT("停車駅"),X+56,Y+79,Muted,1.05f);
        Center(TEXT("到着予定"),X+314,Y+90,Muted,1.06f);
        Center(TEXT("発車予定"),X+429,Y+90,Muted,1.06f);
        Center(TEXT("停車時間"),X+544,Y+90,Muted,1.06f);
        for (int n=First;n<FMath::Min(First+9,Count);++n) {
            const auto& Entry=Calls[n];
            const auto Name=Sim.nodeNames().find(Entry.nodeId);
            const auto& Text=Name==Sim.nodeNames().end()?Entry.nodeId:Name->second;
            const float Cy=Y+130.f+44.f*(n-First);
            const bool Here=n==int(S.callIndex);
            const auto Tint=Here?Teal:n<int(S.callIndex)?Muted:Paper;
            if (Here)Box(X+15,Cy-21,586,42,8,FLinearColor(.018f,.127f,.162f));
            else if (n>First)Rect(X+26,Cy-22,564,1,Muted*.15f);
            Box(X+34,Cy-4,8,8,4,Here?Teal:Muted);
            FitName(U(Text),X+56,Cy,1.38f,189.f);
            Center(n==0?FString(TEXT("始発")):At(Entry.arrS),X+314,Cy,Tint,1.36f);
            Center(n==Count-1?FString(TEXT("終着")):At(Entry.depS),X+429,Cy,Tint,1.36f);
            const int Hold=int(Entry.depS-Entry.arrS);
            const auto WaitText=(n>0 && n<Count-1)?FString::Printf(TEXT("%d分%02d秒"),Hold/60,Hold%60):FString(TEXT("—"));
            Center(WaitText,X+544,Cy,Here?Teal:Muted,1.10f);
        }
        Rect(X+24,Y+516,568,1,Muted*.35f);
        Label(D.Index<0?TEXT("ローカル運転"):Local?FString::Printf(TEXT("横須賀線    %d駅"),Count):FString::Printf(TEXT("%d駅"),Count),X+27,Y+533,Teal,1.09f);
        if(Service.id=="svc_hp_1023m")Label(TEXT("1023M"),X+102,Y+533,Teal,1.09f);
        FitField(WeatherName,X+202,Y+544,1.15f,74.f,Teal,Mode->BodyFont);
        Center(Pages==1?TEXT("F1 / 決定   戻る"):TEXT("← →   ページ      F1 / 決定   戻る"),X+458,Y+545,Muted,1.08f);
