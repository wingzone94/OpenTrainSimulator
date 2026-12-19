            // Read-only vector map. Travel destinations and train state are
            // owned by the timetable. Geographic data only changes drawing.
            const auto& NavPath=Sim.resolvedPath();
            const double NavM=S.displayPathM;
            const double PrevM=NavPath.cumulativeM[size_t(Service.calls[S.callIndex].vertex)];
            const double NextM=Arrived?NavPath.totalLengthM:NavPath.cumulativeM[size_t(Service.calls[S.callIndex+1].vertex)];
            const ot::nav::View MapView(D.World.DisplayAlignment(),NavM,NavPath.totalLengthM,NextM,
                D.Index>=0 && ot::nav::supported(NavPath),PrevM);
            Box(22,19,322,40,12,Pane);
            Label(Line,36,30,Teal,1.08f);
            FitName(Arrived?Destination:Destination+TEXT(" 行"),132,39,1.20f,121.f);
            Center(Clock(Now),298,39,Muted,1.07f);
            const float MapTop=Height-224,NavX=30,NavY=MapTop+8;
            const FLinearColor Sea(.012f,.042f,.074f,1.f),Lane(.116f,.196f,.241f,1.f);
            Box(22,MapTop,322,136,13,Pane);
            Box(NavX,NavY,162,120,8,Sea);
            auto Trace=[&](ot::nav::Point A,ot::nav::Point B,FLinearColor C,float Thickness) {
                DrawLine((NavX+float(A.x))*Scale,(NavY+float(A.y))*Scale,
                         (NavX+float(B.x))*Scale,(NavY+float(B.y))*Scale,C,
                         FMath::Max(1.f,Thickness*Scale));
            };
            MapView.lines([&](ot::nav::Point A,ot::nav::Point B,ot::nav::Stroke Kind) {
                using KindOfLine=ot::nav::Stroke;
                switch(Kind) {
                    case KindOfLine::Other:Trace(A,B,Lane,1.25f);break;
                    case KindOfLine::River:Trace(A,B,FLinearColor(.028f,.124f,.228f,1.f),13.f);break;
                    case KindOfLine::Passed:Trace(A,B,FLinearColor(.242f,.42f,.48f,1.f),3.1f);break;
                    case KindOfLine::Ahead:Trace(A,B,Teal,4.3f);break;
                    case KindOfLine::Beyond:Trace(A,B,Muted,2.f);break;
                }
            });
            auto Pin=[&](double At,bool Target) {
                const auto P=MapView.marker(At);
                if(!ot::nav::inside(P,9.) || (P-ot::nav::Point{81.,84.}).length()<13.)return;
                const float QX=NavX+float(P.x),QY=NavY+float(P.y);
                const float R=Target?6.f:4.f;
                Box(QX-R-1,QY-R-1,2*R+2,2*R+2,R+1,Ink);
                Box(QX-R,QY-R,2*R,2*R,R,Target?Gold:Muted);
                Box(QX-R+2,QY-R+2,2*R-4,2*R-4,R-2,Sea);
            };
            Pin(PrevM,false);
            if(!Arrived)Pin(NextM,true);
            // Upright centre mark capped at the same position in either direction.
            for(int Pass=0;Pass<2;++Pass) {
                const auto Tint=Pass?Paper:Ink;
                const float Thick=Pass?3.2f:6.5f;
                Trace({74.,90.},{81.,76.},Tint,Thick);
                Trace({81.,76.},{88.,90.},Tint,Thick);
                Trace({74.,90.},{81.,86.},Tint,Thick);
                Trace({81.,86.},{88.,90.},Tint,Thick);
            }
            Label(Arrived?TEXT("終着駅"):TEXT("次の停車駅"),205,MapTop+12,Teal,1.07f);
            FitName(U(Station),205,MapTop+46,1.72f,127.f);
            const FString RangeText=Arrived?TEXT("到着"):FString::Printf(TEXT("%.0f m"),Hud.remainingM.value_or(0.));
            Label(RangeText,205,MapTop+63,Paper,1.39f);
            Rect(205,MapTop+94,125,3,Lane);
            if(Hud.legRatio>0.)Rect(205,MapTop+94,125*float(Hud.legRatio),3,Teal);
            const bool Powered=D.Run->automatic() || D.Run->replaying();
            Label(D.Run->replaying()?TEXT("リプレイ"):Powered?TEXT("自動運転"):TEXT("手動運転"),
                205,MapTop+107,Powered?Teal:Muted,1.00f);
            Label(TEXT("N 切替"),290,MapTop+107,Muted,.97f);
