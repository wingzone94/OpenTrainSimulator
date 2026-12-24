            // Leg map for the first seconds after departure. An alarm, a page
            // or a very wide font never competes with it for the same space.
            const double LegAge=D.Leg.age(int64(D.Generation)*4096+int64(S.generation),int64(S.callIndex),uint64(S.tick),
                S.phase==ot::sim::RunPhase::Running && !Arrived);
            if(LegAge>=0. && D.Ats.state==ot::game::AtsConfirm::State::Clear){
                using Strip=ot::nav::LegDiagram;
                if(!D.Leg.ready)D.Leg.build(MapView,D.Guide,PrevM,NextM);
                const float In=1.f-FMath::Pow(1.f-FMath::Clamp(float(LegAge/Strip::EnterS),0.f,1.f),3.f);
                const float Out=FMath::Clamp(float((Strip::ShowS-LegAge)/Strip::LeaveS),0.f,1.f);
                const float Seen=In*Out;
                const float Wide=FMath::Min(600.f,Width-2.f*358.f+36.f),Tall=138.f;
                const float Lx=(Width-Wide)*.5f,Ly=Height-216.f+26.f*(1.f-In);
                const auto Dim=[&](FLinearColor C){C.A*=Seen;return C;};
                Box(Lx,Ly,Wide,Tall,16,Dim(Dusk));
                const auto NameAt=[&](size_t I){
                    const auto& Node=Service.calls[I].nodeId;
                    const auto It=Sim.nodeNames().find(Node);
                    return U(It==Sim.nodeNames().end()?Node:It->second);
                };
                const FString Start=NameAt(size_t(S.callIndex)),Finish=NameAt(size_t(S.callIndex)+1);
                FitField(Start,Lx+22,Ly+23,1.32f,120.f,Dim(Muted),Mode->BodyFont);
                const FString LegKm=RemainingText(NextM-PrevM);
                const int LegSeconds=int(Service.calls[S.callIndex+1].arrS-Service.calls[S.callIndex].depS);
                Center(LegKm+(LegSeconds>0?FString::Printf(TEXT("    約 %d 分"),FMath::Max(1,FMath::RoundToInt(LegSeconds/60.f))):FString()),
                    Lx+Wide*.5f,Ly+23,Dim(Paper),1.16f);
                {
                    auto Name=Face(1.62f,Mode->BodyFont);
                    auto Size=Measure->Measure(Finish,Name,Dpi);
                    while(Size.X>150.f*Scale && Name.Size>5){--Name.Size;Size=Measure->Measure(Finish,Name,Dpi);}
                    WriteGlyphs(Finish,(Lx+Wide-22)*Scale-Size.X,(Ly+23)*Scale-Size.Y*.5f,Dim(Paper),Name);
                }
                const float X0=Lx+34,X1=Lx+Wide-34,Mid=Ly+83,Swing=13.f;
                const auto At=[&](double T){return FVector2D(X0+(X1-X0)*float(T),Mid+Swing*float(D.Leg.height(T)));};
                const auto Stroke=[&](FVector2D A,FVector2D B,FLinearColor C,float Thick){
                    DrawLine(A.X*Scale,A.Y*Scale,B.X*Scale,B.Y*Scale,C,FMath::Max(1.f,Thick*Scale));
                };
                // Lines are opaque in the canvas batch, so they wait for the panel.
                if(In>.55f && Out>.55f){
                    const float Drawn=1.f-FMath::Pow(1.f-FMath::Clamp(float((LegAge-.25)/Strip::DrawS),0.f,1.f),2.f);
                    constexpr int N=64;
                    for(int Pass=0;Pass<2;++Pass)for(int i=0;i<N;++i){
                        const float A=float(i)/N,B=FMath::Min(float(i+1)/N,Drawn);
                        if(A>=Drawn)break;
                        Stroke(At(A),At(B),Pass?Glow(A):FLinearColor(.16f,.022f,.09f,1.f),Pass?4.f:8.f);
                    }
                    for(const auto& Row:D.Leg.passes){
                        if(Row.at>Drawn)continue;
                        const auto P=At(Row.at);
                        const float R=Row.parallel?3.f:4.2f;
                        Box(P.X-R,P.Y-R,2*R,2*R,R,Row.parallel?Muted:Paper);
                        if(Row.row<0)continue;
                        const FString Text=U(Row.name);
                        auto Small=Face(1.f,Mode->CaptionFont);
                        auto Size=Measure->Measure(Text,Small,Dpi);
                        while(Size.X>.155f*(X1-X0)*Scale && Small.Size>5){--Small.Size;Size=Measure->Measure(Text,Small,Dpi);}
                        const float Ty=Row.row?Mid+Swing+17.f:Mid-Swing-15.f;
                        const float Tx=FMath::Clamp(P.X*Scale-Size.X*.5f,(Lx+14)*Scale,(Lx+Wide-14)*Scale-Size.X);
                        WriteGlyphs(Text,Tx,Ty*Scale-Size.Y*.5f,Row.parallel?Muted:Paper,Small);
                    }
                    const auto Ring=[&](FVector2D P,FLinearColor C){
                        Box(P.X-8,P.Y-8,16,16,8,C);Box(P.X-4.5f,P.Y-4.5f,9,9,4.5f,Dusk);
                    };
                    Ring(At(0.),Rose);
                    if(Drawn>.98f)Ring(At(1.),Amber);
                    const auto Train=At(FMath::Clamp((NavM-PrevM)/FMath::Max(1.,NextM-PrevM),0.,1.));
                    Box(Train.X-6,Train.Y-6,12,12,6,Paper);
                }
            }
