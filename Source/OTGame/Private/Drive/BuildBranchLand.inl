        // Work in 25 m sections. Adjacent tile instances use the same graded
        // endpoints as the rails. Land use is taken separately on each side.
        const auto& Land=ot::rail::cover(BranchLine.info->key);
        for(int Strip=0;Strip<20;++Strip) {
            const double A=TileStartM+Strip*25.,B=A+25.,M=A+12.5;
            const double Along=BranchLine.local(M);
            const float X=OffsetX(M);
            const int NearStop=BranchLine.nearest(M);
            const double Distance=BranchLine.mark(NearStop)-M;
            const bool NearPlatform=Distance>=-35. && Distance<BranchLine.cars()*20.+35.;
            const bool AtStation=Distance>=-195. && Distance<BranchLine.cars()*20.+195.;
            const bool IsBore=Line.regionalCovered(M);
            const bool Water=!IsBore && Land.wet(Along);
            const auto* GradePoint=ot::rail::nearestGrade(BranchLine.info->key,Along);
            const bool AtGradePoint=!IsBore && GradePoint && GradePoint->inStrip(Along);
            const bool SpanRoad=!IsBore && !Water && (GradePoint?
                (AtGradePoint && !GradePoint->above()):Land.deck(Along));
            const bool Elevated=!IsBore && (SpanRoad || Water ||
                (Negishi && ((M>10250. && M<13750.) || M>18150.)) ||
                (Uno && ((M>545. && M<4870.) || (M>14100. && M<16100.))));
            const bool Wharf=(Negishi && M>10900. && M<15340.) || (Uno && M>31200.);
            const bool Downtown=(Negishi && M>17900.) || (Uno && M<1410.) || (Airport && Along<1240.);
            const bool Mountain=Gotemba && M>13850. && M<33800.;
            const bool LocalField=Uno || Abiko || Airport || Gotemba;
            const float RoadWidth=float(BranchLine.opposite(M));
            const float LeftSide=float(BranchLine.edge(M,false));
            const float RightSide=float(BranchLine.edge(M,true));
            const float Centre=(LeftSide+RightSide)*.5f;
            const float Span=RightSide-LeftSide+2.12f;
            const float Low=Elevated?-7.6f:-.24f;
            // The outer skirts absorb the angular mismatch of wide plains.
            auto Floor=[&](int Channel,float Lateral,float Z,float W,float H,float Extra){
                const auto U=Line.point(A,Lateral),V=Line.point(B,Lateral);
                const auto Axis=V-U,OriginXY=(U+V)*.5-TileOrigin;
                const double Rise=Line.height(B)-Line.height(A);
                const float Pitch=float(std::atan2(Rise,Axis.length())/ot::rail::Rad);
                const float HeightZ=Z+float(.5*(Line.height(A)+Line.height(B)));
                Slot.Instances[Channel].Emplace(FRotator(Pitch,float(Axis.degrees()),0),
                    FVector(float(OriginXY.x),float(OriginXY.y),HeightZ)*100.f,
                    FVector(float(std::hypot(Axis.length(),Rise))+Extra,W,H));
            };
            // Fill the entire retaining face next to lowered spans. A thin
            // horizontal slab exposed the underside of the sky at their ends.
            Floor(TC_Ground,Centre,Low-5.005f,78.f,10.f,4.27f);
            for(int Side:{-1,1}) {
                Floor(TC_Ground,Centre+Side*97.f,Low-5.245f,123.f,10.f,17.76f);
                Floor(TC_Ground,Centre+Side*239.f,Low-5.625f,177.f,10.f,38.f);
            }
            if(Elevated) {
                Floor(TC_Viaduct,Centre,-.72f,Span,1.28f,1.37f);
                for(float Face:{-1.f,1.f}){
                    const float EdgeY=Centre+Face*(Span*.5f-.203f);
                    Floor(TC_Viaduct,EdgeY,-1.04f,.543f,.82f,.22f);
                    // The exercise owns these short spans. A low kerb marks
                    // the edge without occluding either drawbar from the side.
                    if(LinkScene && Uno && Face<0.f && std::abs(M-ot::game::UnoCoupling::stationM)<33.){
                        Floor(TC_Viaduct,EdgeY,.135f,.25f,.486f,.41f);
                        Floor(TC_Viaduct,EdgeY,.391f,.302f,.032f,.43f);
                        continue;
                    }
                    Floor(TC_Viaduct,EdgeY,.32f,.25f,.905f,.41f);
                    if(NearPlatform)Floor(TC_Viaduct,EdgeY,1.82f,.16f,2.21f,.31f);
                }
                if(Strip%2==0 || !Water)Place(TC_TokyoPier,X,Centre,-.163f,0,1.f,FMath::Max(.62f,Span/12.f),.87f);
                if(Water)Place(TC_TamaWater,X,Centre,Low+.71f,0,.532f,.415f,1.f);
                else if(SpanRoad) {
                    const float Shift=AtGradePoint?float(GradePoint->m-Along):0.f;
                    const float Skew=AtGradePoint?GradePoint->skew:0.f;
                    const float Width=AtGradePoint && GradePoint->expressway?2.05f:.96f;
                    Place(TC_WayRoad,X+Shift,0.f,Low+.36f,90.f+Skew,4.3f,Width,1.f);
                }
            }
            if(IsBore)continue;
            if(AtGradePoint && GradePoint->above()){
                // Orient the bridge in the measured crossing direction. It
                // crosses the driver's track at the same coordinate as the HUD.
                const float Yaw=GradePoint->skew;
                const float Cos=FMath::Cos(FMath::DegreesToRadians(Yaw));
                const float Sin=FMath::Sin(FMath::DegreesToRadians(Yaw));
                const float SpanX=X+float(GradePoint->m-Along)-Centre*Sin/Cos;
                const float Across=FMath::Max(1.55f,(.5f*Span+11.15f)/(9.9f*Cos));
                const float Wide=GradePoint->expressway?1.93f:1.f;
                const float Rise=NearPlatform?1.89f:0.f;
                Place(TC_WayFlyover,SpanX,Centre,Rise,Yaw,Wide,Across,1.f);
                if(GradePoint->kind==ot::rail::Grade::RailOver){
                    // Two electrified tracks cross above, e.g. west of Kozu.
                    for(float Side:{-1.f,1.f})for(int j=-4;j<4;++j){
                        const float Y=6.25f*j,S=Side*2.125f;
                        Place(TC_WayTrack,SpanX+S*Cos-Y*Sin,Centre+S*Sin+Y*Cos,
                              Rise+9.3f,Yaw+90.f,1.013f,1.f,1.f);
                        if(j%2==0)Place(TC_WayWire,SpanX+S*Cos-Y*Sin,Centre+S*Sin+Y*Cos,
                              Rise+9.3f,Yaw+90.f,1.008f,1.f,1.f);
                    }
                    for(float Y:{-23.f,0.f,23.f}){
                        for(float S:{-4.722f,4.722f})
                            Place(TC_Viaduct,SpanX+S*Cos-Y*Sin,Centre+S*Sin+Y*Cos,
                                  Rise+12.55f,Yaw,.23f,.26f,6.67f);
                        Place(TC_Viaduct,SpanX-Y*Sin,Centre+Y*Cos,Rise+15.89f,Yaw,9.79f,.254f,.28f);
                    }
                }
            }
            const bool OpenGrade=!GradePoint && !NearPlatform && !AtStation && !Elevated && Land.crossing(Along);
            if(OpenGrade) {
                if(Negishi || Downtown || (Airport && Along<7700.)){
                    Place(TC_WayFlyover,X,RoadWidth*.5f,0,3.7f,1.f,1.05f,1.f);
                } else {
                    Place(TC_WayDeck,X,0.f);
                    if(RoadWidth>3.4f)Place(TC_WayDeck,X,RoadWidth);
                    Place(TC_WayGate,X,-1.985f,0,180.f);
                    Place(TC_WayGate,X,RoadWidth+1.985f);
                    for(int Side:{-1,1})Place(TC_WayRoad,X,(Side>0?RoadWidth:0.f)+Side*16.4f,.123f,90.f,1.16f,.89f,1.f);
                }
            }
            for(int Side:{-1,1}){
                const float Edge=Side<0?LeftSide:RightSide;
                const auto Y=[&](float Back){return Edge+Side*Back;};
                const float Facing=Side<0?180.f:0.f;
                const float HouseAngle=Facing+Rng.FRandRange(-4.f,4.f);
                const char Close=Land.side(Along,Side),Farther=Land.side(Along,Side,true);
                const float Elevation=float(BranchLine.relief(M,Side));
                const bool Wood=Close=='g' || (Close=='.' && (Mountain || Elevation>17.f));
                const bool Fields=Close=='f' || (LocalField && !NearPlatform && !Wood && Close=='.' && !Downtown);
                const bool Workshop=Close=='i' || (Wharf && Side>0 && Close!='w');
                const bool Apart=Close=='c' || Downtown || (Negishi && Close=='r' && Strip%3==1);
                const bool Homes=!Wood && !Workshop && !Fields && (Close=='r' || (AtStation && Close=='.'));
                if(!Elevated && !OpenGrade){
                    for(int j=0;j<4;++j)Place(TC_WayVerge,X-12.5f+6.25f*j,Y(1.24f),0.f,Facing,1.035f,1.242f,1.f);
                    if(AtStation || Homes || Apart || Workshop){
                        for(float Dx:{-6.25f,6.25f})Place(TC_Fence,X+Dx,Y(2.3f),0,Facing,1.081f,1.f,1.f);
                    }else{
                        Place(TC_LeafGrass,X-5.8f,Y(2.22f),-.16f,Facing,1.23f,1.26f,1.f);
                        if(Strip%2)Place(TC_LeafSedge,X+5.81f,Y(3.03f),-.19f,Facing);
                    }
                }
                if(Water || OpenGrade || AtGradePoint ||
                   (GradePoint && GradePoint->above() && FMath::Abs(float(Along-GradePoint->m))<32.f))continue;
                if(Close=='w') {
                    Place(TC_TamaWater,X,Y(48.f),Low+.092f,0,.58f,.085f,1.f);
                    Place(TC_LeafSedge,X,Y(6.03f),Low,0,2.7f,1.6f,1.42f);
                }else if(Wood || Close=='p'){
                    for(int n=0;n<(Wood?4:2);++n){
                        const float H=Rng.FRandRange(.79f,Wood?1.64f:1.05f);
                        Place((n+Strip)%3?TC_LeafOak:TC_LeafElm,X-9.36f+6.29f*n+Rng.FRandRange(-2.1f,2.1f),
                              Y(Rng.FRandRange(6.14f,16.53f)),Low-.06f,Rng.FRandRange(0.f,360.f),H,H,H+.13f);
                    }
                    Place(TC_LeafBush,X,Y(4.72f),Low+.02f,Facing,1.89f,1.16f,1.11f);
                }else if(Fields && !Workshop){
                    Place(TC_WayLawn,X,Y(23.3f),Low+.055f,Facing,1.06f,1.61f,1.f);
                    if(Strip%4==0) {
                        Place(TC_LeafSedge,X,Y(4.91f),Low,Facing,1.35f,1.14f,1.21f);
                        Place(TC_Viaduct,X,Y(24.63f),Low+.16f,0,.22f,39.46f,.273f);
                    }
                    if(Strip%5==2 && !Elevated)Place(TC_Pole,X+6.32f,Y(7.46f),0,Facing);
                }else if(Workshop){
                    if(Strip%2==0)Place(TC_Shed,X,Y(22.3f),Low+.091f,Facing,1.44f,1.61f,1.58f);
                    Place(TC_Viaduct,X,Y(6.75f),Low+1.14f,0,25.97f,.19f,2.35f);
                    if(Strip%5==3){
                        Place(TC_Pole,X,Y(9.77f),Low,0,1.09f,1.09f,1.89f);
                        Place(TC_Shed,X,Y(42.89f),Low,Facing+88.f,2.04f,1.21f,2.08f);
                    }
                }else if(Apart || Homes){
                    if(!NearPlatform && (Strip%3!=0 || Apart))Place(TC_Margin,X,Y(5.9f),Low+.19f,Facing);
                    const float Back=NearPlatform?32.f:18.f;
                    if(Apart)Place(Strip%3?TC_Office:TC_Apart,X,Y(Back+3.73f),Low,HouseAngle,
                        Rng.FRandRange(.86f,1.27f),1.09f,Rng.FRandRange(.72f,Downtown?2.66f:1.43f));
                    else for(int n:{-1,1}) {
                        const float H=Rng.FRandRange(.83f,1.076f);
                        Place(TC_HomeA+Rng.RandRange(0,2),X+5.95f*n,Y(Back+Rng.FRandRange(-2.f,2.8f)),Low,HouseAngle,H,.99f,H);
                    }
                    if(Strip%3==1)Place(TC_LeafElm,X-6.83f,Y(11.21f),Low,Facing,.75f,.78f,.83f);
                }
                if(Strip%2==0 && (Farther=='r' || Farther=='c' || Downtown)){
                    const float Floors=Rng.FRandRange(.86f,Downtown?2.11f:1.34f);
                    if(Downtown)Place(TC_TamaBlock,X,Y(68.f),Low,Facing,1.19f,1.15f,Floors);
                    else if(Farther=='c')Place(TC_Office,X,Y(62.f),Low,Facing,1.39f,1.01f,Floors);
                    else Place(TC_TamaRow,X,Y(54.4f),Low,Facing,1.17f,1.f,Floors);
                }
                if((Wood || Farther=='g' || Elevation>6.f) && Strip%3==1){
                    Place(TC_Hill,X,Y(101.f),Low-.86f,Facing,1.08f,1.19f,1.f);
                    if(Elevation>15.f)Place(TC_Hill,X+18.f,Y(183.f),Low-1.57f,Facing,1.66f,1.76f,1.f);
                }
            }
        }
