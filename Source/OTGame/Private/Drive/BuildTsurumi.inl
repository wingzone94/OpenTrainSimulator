            if(TsurumiEntry){
                // JR and Keikyu keep their heading while the upper line swings east.
                const auto LowerAxis=Line.at(300.);
                const auto LowerXY=LowerAxis.lateral(0.)-TileOrigin;
                const FTransform LowerPose(FRotator(0,float(LowerAxis.axis.degrees()),0),
                    FVector(float(LowerXY.x),float(LowerXY.y),float(Line.height(300.))-7.45f)*100.f);
                auto YardPart=[&](int MeshId,float Dx,float Lat,float Zed,float Len,float Wide,float Tall){
                    Slot.Instances[MeshId].Add(FTransform(FRotator::ZeroRotator,
                        FVector(float(M)-300.f+Dx,Lat,Zed)*100.f,FVector(Len,Wide,Tall))*LowerPose);
                };
                for(int LaneId=0;LaneId<10;++LaneId){
                    const float Across=-10.f-4.35f*LaneId-(LaneId>=8?9.f:0.f);
                    YardPart(TC_Gravel,0,Across,-.44f,25.02f,4.32f,.78f);
                    for(int Tie=0;Tie<4;++Tie)YardPart(TC_WayTrack,-12.5f+Tie*6.25f,Across,0,1,1,1);
                    for(float Lead:{-12.5f,0.f})YardPart(TC_WayWire,Lead,Across,0,1,1,1);
                }
                if(Strip%2==0){
                    for(float PoleY:{-7.f,-43.f,-61.f})YardPart(TC_Inox,0,PoleY,2.55f,.24f,.24f,6.3f);
                    YardPart(TC_Inox,0,-34.f,5.58f,.29f,54.f,.32f);
                }
                if(Along<475.){
                    for(float GroveX:{-9.f,-2.f,6.f,11.f})
                        Place(TC_LeafOak,X+GroveX,17.f+4.f*std::sin(GroveX+X),Low,0,1.25f,1.22f,1.65f);
                    if(Strip==6 || Strip==11){
                        Place(TC_Viaduct,X,36.f,Low+4.f,0,18.f,12.f,8.f);
                        for(int Eave=0;Eave<6;++Eave)
                            Place(TC_Rubber,X,36.f,Low+8.2f+Eave*.65f,0,23.f-Eave*2.f,17.f-Eave*2.6f,.7f);
                    }
                }
                if(Along>=350. && Along<450.){
                    for(float Outer:{LeftSide-2.4f,RightSide+2.4f}){
                        Floor(TC_Viaduct,Outer,.24f,4.1f,1.54f,.18f);
                        Place(TC_LeafBush,X,Outer,1.f,0,.84f,.71f,.58f);
                    }
                }
                if(Along>=475. && Along<725.)for(float Rim:{-1.f,1.f}){
                    const float BeamY=Centre+Rim*Span*.5f;
                    Floor(TC_Trim,BeamY,.33f,.33f,1.7f,.22f);
                    Floor(TC_Inox,BeamY,1.21f,.47f,.09f,.22f);
                    for(int Rib=0;Rib<5;++Rib)Place(TC_Trim,X-10.f+5.f*Rib,BeamY,.33f,0,.14f,.52f,1.79f);
                }
            }
