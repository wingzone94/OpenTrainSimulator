            // Read-only vector map. Travel destinations and train state are
            // owned by the timetable. Geographic data only changes drawing.
            const auto& NavPath=Sim.resolvedPath();
            const double NavM=S.displayPathM;
            const double PrevM=NavPath.cumulativeM[size_t(Service.calls[S.callIndex].vertex)];
            const double NextM=Arrived?NavPath.totalLengthM:NavPath.cumulativeM[size_t(Service.calls[S.callIndex+1].vertex)];
            const ot::nav::View MapView(D.World.DisplayAlignment(),NavM,NavPath.totalLengthM,NextM,
                D.Index>=0 && ot::nav::supported(NavPath),PrevM,D.Index>=0?&NavPath:nullptr);
            // Beyond Karuizawa the present operator stands below, in brackets.
            const FString Operator=NewLine?FString(UTF8_TO_TCHAR(ot::game::expansion::operatorAt(NewLine->route,NavM))):FString();
            Box(22,19,322,Operator.IsEmpty()?40.f:58.f,12,Pane);
            if(!Operator.IsEmpty())FitField(Latin?TEXT("(")+Tongue(Operator)+TEXT(")"):TEXT("（")+Operator+TEXT("）"),Latin?36:30,61,1.05f,300.f,Teal,Mode->CaptionFont);
            const float DestinationX=48.f+FitField(Tongue(Line),36,39,1.08f,115.f,Teal,Mode->CaptionFont);
            FitName(Arrived?Tongue(Destination):Latin?TEXT("for ")+Tongue(Destination):Destination+TEXT(" 行"),DestinationX,39,1.20f,254.f-DestinationX);
            Center(Clock(Now),298,39,Muted,1.07f);
            // Dusk accents run from rose to amber along the line ahead.
            const NavPalette Look(D.NavTheme);
            const FLinearColor Amber=Look.B;
            const auto Glow=[&](float T){return Look.Glow(T);};
            const auto Sweep=[&](float X0,float Y0,float Wide,float Tall,float Part=1.f){
                constexpr int N=24;
                for(int i=0;i<N;++i){
                    const float A=float(i)/N,E=FMath::Min(float(i+1)/N,Part);
                    if(A>=Part)break;
                    Rect(X0+Wide*A,Y0,Wide*(E-A)+.6f,Tall,Glow((A+E)*.5f));
                }
            };
            const float MapTop=Height-224,NavX=30,NavY=MapTop+8;
            const FLinearColor Sea=Look.Sea,Lane=Look.Lane;
            Box(22,MapTop,322,136,13,Look.Panel);
            Box(NavX,NavY,162,120,8,Sea);
            auto* TileMap=D.CabMap.Render(MapView,D.MapStyle,D.NavTheme);
            if(TileMap)DrawTexture(TileMap,NavX*Scale,NavY*Scale,162.f*Scale,120.f*Scale,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            auto Trace=[&](ot::nav::Point A,ot::nav::Point B,FLinearColor C,float Thickness) {
                DrawLine((NavX+float(A.x))*Scale,(NavY+float(A.y))*Scale,
                         (NavX+float(B.x))*Scale,(NavY+float(B.y))*Scale,C,
                         FMath::Max(1.f,Thickness*Scale));
            };
            MapView.lines([&](ot::nav::Point A,ot::nav::Point B,ot::nav::Stroke Kind) {
                using KindOfLine=ot::nav::Stroke;
                if(Kind==KindOfLine::Ahead){
                    Trace(A,B,FLinearColor(.055f,.012f,.052f,1.f),9.2f);
                    Trace(A,B,Look.Under,6.6f);
                }else if(TileMap && (Kind==KindOfLine::Passed || Kind==KindOfLine::Beyond))
                    Trace(A,B,FLinearColor(.014f,.01f,.03f,1.f),4.8f);
                switch(Kind) {
                    case KindOfLine::Other:Trace(A,B,Lane,1.25f);break;
                    case KindOfLine::River:Trace(A,B,Look.River,13.f);break;
                    case KindOfLine::Passed:Trace(A,B,Look.Passed,2.8f);break;
                    case KindOfLine::Ahead:Trace(A,B,Glow(1.f-float((A.y+B.y)*.5-6.)/78.f),3.7f);break;
                    case KindOfLine::Beyond:Trace(A,B,Muted,2.f);break;
                }
            });
            auto Pin=[&](double At,bool Target) {
                const auto P=MapView.marker(At);
                if(!ot::nav::inside(P,9.) || (P-ot::nav::Point{81.,84.}).length()<13.)return;
                const float QX=NavX+float(P.x),QY=NavY+float(P.y);
                const float R=Target?6.f:4.f;
                if(Target && !Arrived && NextM-NavM<700.){
                    const float Beat=FMath::Frac(float(S.tick%72)/72.f),Halo=R+2.f+9.f*Beat;
                    Box(QX-Halo,QY-Halo,2*Halo,2*Halo,Halo,FLinearColor(Amber.R,Amber.G,Amber.B,.34f*(1.f-Beat)));
                }
                Box(QX-R-1,QY-R-1,2*R+2,2*R+2,R+1,Ink);
                Box(QX-R,QY-R,2*R,2*R,R,Target?Amber:Muted);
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
            // The new name settles from the right as the train starts away.
            const bool Near=!Arrived && NextM-NavM<700. && S.speedMps>.1;
            const float Moved=Arrived?1.f:FMath::Clamp(float((NavM-PrevM)/9.),0.f,1.f);
            const float Settle=S.phase==ot::sim::RunPhase::Running?1.f-FMath::Pow(1.f-Moved,3.f):1.f;
            Label(Latin?(Arrived?TEXT("Terminus"):Near?TEXT("Arriving at"):TEXT("Next")):Arrived?TEXT("終着駅"):Near?TEXT("まもなく"):TEXT("次は"),205,MapTop+11,Near?Amber:Look.Label,1.12f);
            FitField(Tongue(U(Station)),205+15*(1.f-Settle),MapTop+45,2.05f,127.f,FLinearColor(Paper.R,Paper.G,Paper.B,.25f+.75f*Settle),Mode->BodyFont);
            const FString RangeText=Arrived?TEXT("到着"):RemainingText(Hud.remainingM.value_or(0.));
            Label(RangeText,205,MapTop+63,Paper,1.39f);
            Box(205,MapTop+92,125,5,2.5f,Lane);
            if(Hud.legRatio>0.){
                const float Part=FMath::Clamp(float(Hud.legRatio),0.f,1.f);
                Sweep(205,MapTop+92,125,5,Part);
                Box(205+125*Part-5,MapTop+89.5f,10,10,5,Paper);
            }
            const bool Powered=D.Run->automatic() || D.Run->replaying();
            Label(D.Run->replaying()?TEXT("リプレイ"):Powered?TEXT("自動運転"):TEXT("手動運転"),
                205,MapTop+107,Powered?Amber:Muted,1.00f);
            Label(TEXT("N 切替"),290,MapTop+107,Muted,.97f);
            if(D.Index>=0){
                const auto Landmarks=ot::nav::context(D.World.DisplayAlignment(),NavPath,NavM);
                float LandmarkY=MapTop-6;
#include "TrackSideView.inl"
                // Too brief to take turns: with English on, both stand together.
                const auto Named=[&](const FString& Name,const FString& Roman,float Top,float Size,float Room){
                    if(!D.NavEnglish || Roman.IsEmpty()){FitName(Name,85,Top+20,Size,Room);return;}
                    FitName(Name,85,Top+14,Size*.96f,Room);
                    FitField(Roman,85,Top+30,1.f,Room,Muted,Mode->CaptionFont);
                };
                if(Landmarks.boreShown(S.speedMps)){
                    const auto& Portal=Landmarks.bore;
                    LandmarkY-=48;
                    Box(22,LandmarkY,322,48,11,Pane);
                    // Tunnel pictogram with a flat sill and a rounded crown.
                    Box(35,LandmarkY+10,23,22,11,Teal);
                    Rect(35,LandmarkY+21,23,11,Teal);
                    Box(39,LandmarkY+14,15,16,7,Sea);
                    Rect(39,LandmarkY+21,15,11,Sea);
                    Rect(42,LandmarkY+26,9,2,Teal);
                    FitName(Tongue(UTF8_TO_TCHAR(Portal.name)),69,LandmarkY+21,1.26f,143);
                    const FString LeftBore=RemainingText(Portal.remaining);
                    const FString ToBoreEnd=FString(Portal.terminus?TEXT("終点まで  "):TEXT("出口まで  "))+LeftBore;
                    FitField(ToBoreEnd,219,LandmarkY+21,1.10f,112,Teal,Mode->CaptionFont);
                    Rect(36,LandmarkY+38,294,3,Lane);
                    Rect(36,LandmarkY+38,float(294.*Portal.fraction),3,Teal);
                    LandmarkY-=5;
                }
                if(Landmarks.markShown(NavM,S.speedMps)){
                    LandmarkY-=41;
                    Box(22,LandmarkY,322,41,10,Pane);
                    for(int r=-12;r<=12;++r)Rect(55-(12-FMath::Abs(r)),LandmarkY+20+r,2*(12-FMath::Abs(r)),1.08f,Teal);
                    Named(UTF8_TO_TCHAR(Landmarks.mark->label),UTF8_TO_TCHAR(Landmarks.mark->english),LandmarkY,1.26f,180.f);
                    FitField(Latin?TEXT("Pass"):TEXT("通過"),288,LandmarkY+20,1.06f,46,Muted,Mode->CaptionFont);
                    LandmarkY-=4;
                }
                for(int Badge=0;Badge<2;++Badge){
                    const auto Crossed=Landmarks.passing(Badge,NavM,S.speedMps);
                    if(!Crossed.road)break;
                    if(Landmarks.markShown(NavM,S.speedMps) && FCStringAnsi::Strcmp(Crossed.road->label,Landmarks.mark->label)==0)continue;
                    const auto& RoadEvent=*Crossed.road;
                    const FLinearColor BadgeColor=RoadEvent.motorway?
                        FLinearColor(.021f,.25f,.126f):FLinearColor(.022f,.143f,.373f);
                    LandmarkY-=41;
                    Box(22,LandmarkY,322,41,10,Pane);
                    if(RoadEvent.number){
                        // Scanline shields remain legible at the native 720p HUD resolution.
                        for(int r=-15;r<=15;++r){
                            const float v=float(r);
                            const float span=RoadEvent.prefectural?19.5f-.565f*FMath::Abs(v):
                                r<-10?18.f-.95f*(-10.f-v):r>11?8.55f-1.25f*(v-11.f):18.f-.45f*(v+10.f);
                            Rect(55-span,LandmarkY+20+v,2*span,1.08f,Paper);
                            if(FMath::Abs(r)<14)Rect(56.6f-span,LandmarkY+20+v,2*span-3.2f,1.08f,BadgeColor);
                        }
                        Center(FString::FromInt(RoadEvent.number),55,LandmarkY+(RoadEvent.prefectural?20:17),Paper,1.05f);
                    }else{
                        Box(33,LandmarkY+9,44,23,6,BadgeColor);
                        Center(RoadEvent.motorway?TEXT("高速"):TEXT("国道"),55,LandmarkY+20,Paper,1.06f);
                    }
                    Named(UTF8_TO_TCHAR(RoadEvent.label),U(ot::nav::english(RoadEvent.label)),LandmarkY,1.20f,142.f);
                    FitField(Latin?(Crossed.underground?TEXT("Pass above"):TEXT("Pass")):Crossed.underground?TEXT("地上交差を通過"):TEXT("通過"),235,LandmarkY+20,1.06f,99,Muted,Mode->CaptionFont);
                    LandmarkY-=4;
                }
            }
