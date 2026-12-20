    if (D.MapRow>=0 && D.PauseOpen) {
        const auto& Stops=Service.calls;
        const auto& Path=Sim.resolvedPath();
        const int Last=int(Stops.size())-1,Here=int(S.callIndex),Pick=D.MapRow;
        const int Start=FMath::Clamp(Pick-4,0,FMath::Max(0,Last-8));
        const auto M=[&](int I){return Path.cumulativeM[size_t(Stops[I].vertex)];};
        const auto Station=[&](int I) {
            const auto& Node=Stops[I].nodeId;
            auto Found=Sim.nodeNames().find(Node);
            return Found==Sim.nodeNames().end()?Node:Found->second;
        };
        const auto TimeText=[&](int64 Seconds) {
            return Clock(ot::game::scheduledSeconds(Seconds,Stops.front().depS,int(D.TimeOfDay)));
        };
        const ot::game::area::Projection Network(Stops);
        const ot::game::area::Region CurrentRegion(Service.id);
        const bool RegionalSheet=CurrentRegion.covers(Stops);
        if(D.Index>=0 && (RegionalSheet || Network.supports())) {
#include "AreaDisplay.inl"
        }
        // A user-imported service can have stops outside the built-in map.
        const float X=(Width-894)*.5f,Y=(Height-594)*.5f;
        const FLinearColor Dark(.005f,.014f,.029f,.99f),Track(.033f,.36f,.64f);
        Rect(0,0,Width,Height,FLinearColor(.002f,.005f,.011f,1.f));
        Box(X,Y,894,594,20,Dark);
        Label(TEXT("路線図"),X+33,Y+19,Paper,2.12f);
        FitName(U(Station(0))+TEXT("  →  ")+Destination,X+157,Y+39,1.42f,399.f);
        Center(FString::Printf(TEXT("全 %d 駅     %.1f km"),Last+1,M(Last)/1000.),X+761,Y+40,Muted,1.27f);
        Rect(X+30,Y+74,834,1,Muted*.31f);
        Rect(X+467,Y+92,1,426,Muted*.19f);
        const float NodeX=X+57;
        for(int i=Start;i<=FMath::Min(Last,Start+8);++i) {
            const float Cy=Y+113+(i-Start)*47;
            const bool Selected=i==Pick;
            if (Selected) Box(X+23,Cy-22,422,44,9,FLinearColor(.021f,.134f,.19f));
            if (i>0)Rect(NodeX-3,Cy-24,6,24,i<=Here?Teal:Track);
            if (i<Last)Rect(NodeX-3,Cy,6,24,i<Here?Teal:Track);
            Box(NodeX-9,Cy-9,18,18,9,Selected?Gold:i==Here?Teal:Paper);
            if (!Selected)Box(NodeX-5,Cy-5,10,10,5,i==Here?Teal:Dark);
            const auto St=Station(i);
            FitName(U(St),X+86,Cy,Selected?1.54f:1.34f,201);
            if (i==Here)Center(TEXT("現在"),X+310,Cy,Teal,1.08f);
            Center(i==0?TEXT("始発"):TimeText(Stops[i].arrS),X+387,Cy,Selected?Gold:Muted,1.18f);
        }
        const float A=X+503;
        Label(TEXT("移動"),A,Y+103,Teal,1.31f);
        FitName(U(Station(Pick)),A,Y+171,2.63f,329.f);
        const auto Rail=ot::game::stationLine(Station(Pick),End);
        Label(ot::game::hapi::active(Service.id)?TEXT("ハピラインふくい"):ot::game::sotetsu::active(Service.id)?TEXT("相鉄本線"):D.Index<0?TEXT("ローカル運転"):UTF8_TO_TCHAR(Rail),A,Y+207,Muted,1.25f);
        if (Pick>0) {
            FitName(U(Station(Pick-1))+TEXT("  →  ")+U(Station(Pick)),A,Y+266,1.28f,340);
            Label(FString::Printf(TEXT("駅間  %.2f km     始発から  %.2f km"),(M(Pick)-M(Pick-1))*.001,M(Pick)*.001),
                A,Y+291,Muted,1.18f);
        } else Label(TEXT("始発駅から運転をやり直します"),A,Y+267,Muted,1.23f);
        const double Gap=M(Pick)-S.displayPathM;
        Label(FString::Printf(TEXT("%s  %.2f km"),Gap<0?TEXT("戻る"):TEXT("進む"),FMath::Abs(Gap)*.001),A,Y+340,Paper,1.48f);
        Center(Pick==Last?TEXT("終着"):TimeText(Stops[Pick].depS)+TEXT(" 発"),A+261,Y+356,Muted,1.17f);
        if (D.Travel.busy()) {
            const float Progress=float(D.Travel.progress());
            Label(FString::Printf(TEXT("移動中    %d%%"),int(Progress*100)),A,Y+413,Teal,1.34f);
            Box(A,Y+461,331,7,3,Track*.51f);
            if (Progress>0)Box(A,Y+461,331*Progress,7,3,Teal);
        } else {
            Box(A,Y+403,338,52,10,D.MapConfirm?Gold:FLinearColor(.019f,.159f,.174f));
            Center(D.MapConfirm?TEXT("この駅に移動しますか？"):TEXT("移動する駅を選択"),A+169,Y+429,D.MapConfirm?Dark:Teal,1.38f);
            Label(D.MapError?TEXT("移動できません。元の運転を保持しました"):
                D.Run->replaying()?TEXT("移動後は再生を終了し、運転に切り替えます"):
                Pick<=Here?TEXT("到着後の操作は取り消されます。保存はそのままです"):
                TEXT("停車駅を順にたどります。保存はそのままです"),A,Y+476,D.MapError?Red:Muted,1.01f);
        }
        Rect(X+30,Y+530,834,1,Muted*.31f);
        Center(D.Travel.busy()?TEXT("Esc / 戻る   移動を中止"):D.MapConfirm?
            TEXT("Enter / 決定   移動する          Esc / 戻る   取消"):
            TEXT("↑ ↓ / ← →   1駅ずつ      PageUp / PageDown   ページ      Enter   確認      Esc   戻る"),Width*.5f,Y+561,Paper,1.19f);
        return;
    }
