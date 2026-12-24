        // A single slot owns the entire platform and both faces of its boards.
        // Never infer a train stop from the presence of a physical platform.
        for(int StationNo=0;StationNo<BranchLine.info->count;++StationNo) {
            const double Marker=BranchLine.mark(StationNo);
            if(!Within(Marker) || Line.Gates.airportBore(Marker))continue;
            const auto Layout=BranchLine.station(StationNo);
            const int SheetSlot=BranchLine.board(StationNo);
            const int BoardChannel=SheetSlot>=0 && SheetSlot<32?TC_LocalName:TC_StationName;
            const int BoardId=SheetSlot<0?-1-SheetSlot:SheetSlot%32;
            auto* Panel=BoardChannel==TC_LocalName?Slot.LocalPanel:Slot.StationPanel;
            if(Panel)Panel->SetScalarParameterValue(TEXT("StationIndex"),float(BoardId));
            const int Sections=BranchLine.cars()+1;
            const float StopX=float(Marker-TileStartM);
            const float Central=float(Layout.outer()+Layout.left())*.5f;
            const float Width=float(Layout.outer()-Layout.left());
            const bool Big=StationNo==0 || StationNo+1==BranchLine.info->count || Layout.roads>2 ||
                (Negishi && StationNo>=7) || (Airport && StationNo==2);
            const bool Halt=!Big && Layout.roads==1;
            const int StartRoof=Big?1:Halt?2:(StationNo%2)+1;
            const int FinishRoof=Big?Sections:Halt?4:std::max(StartRoof+2,Sections-2-StationNo%2);
            const bool Terminus=Uno && StationNo+1==BranchLine.info->count;
            const int StairsAt=std::min(Sections-2,(Sections/2)+(StationNo%3)-1);
            const auto Nameplate=[&](float X,float Y,bool Roof,float Yaw){
                const float Z=Roof?3.72f:2.415f;
                Yaw+=90.f;
                Place(BoardChannel,X,Y,Z,Yaw);
                Place(Roof?TC_SubBracket:TC_SubStanding,X,Y,Z,Yaw);
            };
            for(int Isle=0;Isle<Layout.platforms;++Isle){
                const float Y=float(Layout.slabs[Isle]);
                const bool Outside=Y<0.f || Y>Layout.tracks[Layout.roads-1];
                for(int j=0;j<Sections;++j){
                    const float X=StopX-float(j*20);
                    const double A=Marker-10.-j*20.;
                    const bool Roof=j>=StartRoof && j<FinishRoof && (j!=StairsAt || Halt || Terminus);
                    Chord(TC_Platform,A,A+20.,Y,Y,20.,.17,0,true);
                    if(Roof) {
                        Chord(TC_Shelter,A,A+20.,Y,Y,20.,.13,0,true);
                        if(j%4==2 && j!=StairsAt)Place(TC_Bench,X-4.34f,Y+.36f,0,Isle?180.f:0.f);
                    }
                    const bool ShutEdge=!Isle && BranchLine.pattern(StationNo)==ot::rail::BranchTrack::FencedTwin;
                    if((Outside || ShutEdge) && !Terminus){
                        const float Back=Y+(Y<0.f?-2.97f:2.97f);
                        Place(TC_Viaduct,X,Back,1.86f,0,20.19f,.084f,1.21f);
                        Place(TC_Viaduct,X,Back,2.49f,0,20.23f,.124f,.091f);
                    }
                    if(j%3!=1 && j!=Sections-1)continue;
                    for(int Road=0;Road<Layout.roads;++Road){
                        const float Towards=float(Layout.tracks[Road])-Y;
                        if(FMath::Abs(Towards)>4.86f)continue;
                        Nameplate(X+4.1f,Y+(Towards>0?1.49f:-1.49f),Roof,0.f);
                    }
                }
            }
            const float F=Layout.right?1.f:-1.f;
            if(BranchLine.info->stops[StationNo].arrive>=0)Place(TC_Target,StopX+1.64f,F*1.912f);
            Nameplate(StopX+5.2f,3.872f*F,false,0.f);
            if(Terminus){
                for(int r=0;r<Layout.roads;++r)Place(TC_WayStop,StopX+8.5f,float(Layout.tracks[r]),0,180.f);
                Place(TC_Viaduct,StopX+17.f,Central,.54f,0,14.f,Width,.92f);
                Place(TC_Shed,StopX+29.f,Central,0,90.f,1.27f,1.57f,.9f);
            } else if(Line.regionalCovered(Marker-StairsAt*20.-4.5)) {
                // The station already sits under a covered cutting.
            } else if(!Halt) {
                const float X=StopX-StairsAt*20.f-4.5f;
                if(Layout.platforms==2 && !Big){
                    Place(TC_Bridge,X,Central,0,0,1.f,float(Layout.slabs[1]-Layout.slabs[0])/15.88f,1.f);
                }else if(Big || StationNo%3 || Negishi){
                    const float W=Width+(Big?16.1f:8.7f);
                    const float L=Big?13.6f:5.74f;
                    Place(TC_Viaduct,X,Central,8.07f,0,L,W,.67f);
                    Place(TC_Viaduct,X,Central,11.63f,0,L+.67f,W+.95f,.37f);
                    for(float Face:{-1.f,1.f}){
                        const float FrontX=X+Face*(L*.5f-.06f);
                        Place(TC_Viaduct,FrontX,Central,8.77f,0,.19f,W,.86f);
                        Place(TC_Viaduct,FrontX,Central,11.08f,0,.21f,W,.88f);
                        for(int Post=1;Post<=8;++Post)
                            Place(TC_Viaduct,FrontX,Central+(Post/9.f-.5f)*W,9.92f,0,.22f,.14f,1.47f);
                        Place(TC_Viaduct,X,Central+Face*(W*.5f-.88f),4.15f,0,1.06f,1.28f,8.33f);
                        if(Big)Place(TC_Office,X+Face*3.58f,Central+Face*(W*.5f+8.73f),0,Face<0?180.f:0.f,1.05f,.81f,.665f);
                    }
                    for(int Isle=0;Isle<Layout.platforms;++Isle){
                        const float SideY=float(Layout.slabs[Isle]);
                        Place(TC_Viaduct,X,SideY,4.61f,0,1.35f,1.12f,6.74f);
                        for(int StepNo=0;StepNo<22;++StepNo){
                            const float StairHeight=(StepNo+1)*.312f;
                            Place(TC_Viaduct,X+8.5f-.35f*StepNo,SideY,1.21f+.5f*StairHeight,
                                0,.373f,1.63f,StairHeight);
                        }
                    }
                }
            } else {
                Place(TC_HomeB,StopX-21.f,12.08f*F,-.04f,F<0?180.f:0.f,.81f,.96f,.66f);
            }
        }
