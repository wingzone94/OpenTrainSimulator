        // A single slot owns the entire platform and both faces of its boards.
        // Never infer a train stop from the presence of a physical platform.
        for(int StationNo=0;StationNo<BranchLine.info->count;++StationNo) {
            const double Marker=BranchLine.mark(StationNo);
            if(!Within(Marker) || Line.Gates.airportBore(Marker) ||
               (FujiTerminal && (Marker>LastRail || Marker<FirstRail)))continue;
            const bool FujiHere=FujiTerminal && std::abs(Marker-FujiMark)<.5;
            const bool MirrorFuji=FujiHere && FujiLeaves;
            const float BayDir=MirrorFuji?-1.f:1.f;
            auto Layout=BranchLine.station(StationNo);
            if(FujiHere){
                Layout.roads=3;Layout.platforms=2;
                for(int r=0;r<3;++r)Layout.tracks[r]=FujiCentre+(r-1)*9.68*BayDir;
                Layout.slabs[0]=FujiCentre-4.84*BayDir;Layout.slabs[1]=FujiCentre+4.84*BayDir;
                Layout.right=Line.rightAtStop(FujiMark);
            }
            const int SheetSlot=BranchLine.board(StationNo);
            const bool RegionalBoard=SheetSlot==ot::rail::BranchTrack::NoStationPanel &&
                ot::game::expansion::pilot(BranchLine.kind());
            const char* LatinBoard=RegionalBoard?ot::rail::regionalBoardName(BranchLine.info->stops[StationNo].name,
                BranchLine.info->stops[StationNo].id):nullptr;
            const int BoardChannel=SheetSlot>=0 && SheetSlot<32?TC_LocalName:TC_StationName;
            const int BoardId=SheetSlot<0?-1-SheetSlot:SheetSlot%32;
            auto* Panel=BoardChannel==TC_LocalName?Slot.LocalPanel:Slot.StationPanel;
            // Mixed atlas sources share a recycled tile. Restore the primary
            // or western atlas explicitly after using a corridor-specific one.
            if(Panel && ot::game::expansion::shonanTrialRoute(BranchLine.kind()) &&
               SheetSlot!=ot::rail::BranchTrack::NoStationPanel && (SheetSlot<0 || (SheetSlot>=32 && SheetSlot<64))){
                const TCHAR* Atlas=SheetSlot<0?TEXT("PlatformPanels"):TEXT("WestPanels");
                if(auto* Sheet=LoadObject<UTexture2D>(nullptr,*FString::Printf(
                   TEXT("/Game/OT/Textures/T_OT_%s.T_OT_%s"),Atlas,Atlas)))
                    Panel->SetTextureParameterValue(TEXT("Sky"),Sheet);
                else ++Fleet.Missing;
            }
            if(Panel && SheetSlot>=64){
                // Seventy stations need three sheets; a tile owns one station.
                const FString SheetName=SheetSlot>=256?FString::Printf(TEXT("T_OT_Tokaido%dPanels"),(SheetSlot-256)/32):
                    SheetSlot>=160?FString::Printf(TEXT("T_OT_Sotokyu%dPanels"),(SheetSlot-160)/32):
                    FString::Printf(TEXT("T_OT_Shinetsu%dPanels"),(SheetSlot-64)/32);
                if(auto* Sheet=LoadObject<UTexture2D>(nullptr,*(TEXT("/Game/OT/Textures/")+SheetName+TEXT(".")+SheetName)))
                    Panel->SetTextureParameterValue(TEXT("Sky"),Sheet);
                else ++Fleet.Missing;
            }
            if(Panel && SheetSlot!=ot::rail::BranchTrack::NoStationPanel)Panel->SetScalarParameterValue(TEXT("StationIndex"),float(BoardId));
            if(BranchLine.jrKosugi(StationNo)){
                DrawKosugi(Marker,BranchLine.jrKosugiDown(),-1);
                Place(TC_Target,OffsetX(Marker)+1.64f,Layout.right?1.912f:-1.912f);
                continue;
            }
            const bool LocalOnlyJB=BranchLine.chuoAdjacent(StationNo);
            const int Sections=LocalOnlyJB?11:FujiHere?int(std::ceil(FujiLength/20.))+1:BranchLine.cars()+1;
            const float StopX=float(Marker-TileStartM);
            const float Central=float(Layout.outer()+Layout.left())*.5f;
            const float Width=float(Layout.outer()-Layout.left());
            // Until 1997 these two kept timber canopies and a plain footbridge.
            const std::string_view StopId=BranchLine.info->stops[StationNo].id;
            const bool TozaiElevated=(BranchLine.kind()==BranchKind::TozaiThrough ||
                BranchLine.kind()==BranchKind::ToyoThrough) && Marker>=29100. && Marker<=38300.;
            const bool Old=StopId=="se_yokokawa" || StopId=="se_karuizawa";
            // One narrow platform on the canal, its back edge a railing over water.
            const bool ToyosunaStop=StopId=="rc4_z0_270";
            const bool TokyoTerminal=TokyoJC.active && StopId=="cc_tokyo";
            const bool Seaside=StopId=="tu_umishibaura";
            const bool ShinYokoSO=StopId=="sk_shinyokohama";
            const bool HiyoshiSO=StopId=="sk_hiyoshi" || StopId=="tq_hiyoshi" || StopId=="mg_hiyoshi" || StopId=="qs_hiyoshi";
            // The Sakuragicho alignment shares the station structure, but
            // predates the modern seven-car trains in BuildHibiya.
            const bool NakaSO=BranchLine.hibiyaPlatforms(StationNo) || StopId=="qs_nakameguro";
            const bool IzuminoSO=StopId=="sk_izumino";
            const bool MMUnderground=ShinYokoSO || BranchLine.mmStation(StationNo) || StopId=="tq_shibuya";
#include "BuildHibiya.inl"
#include "BuildTokyuStations.inl"
            const bool OfunaMain=BranchLine.negishiEnd() && BranchLine.ofunaM(Marker)==0.;
            const bool Big=!Old && !Seaside && (StationNo==0 || StationNo+1==BranchLine.info->count || Layout.roads>2 ||
                (Negishi && StationNo>=7) || (Airport && StationNo==2));
            const bool Halt=!Big && Layout.roads==1;
            const int StartRoof=(TokyoTerminal || FujiHere || TozaiElevated || NakaSO || HiyoshiSO || IzuminoSO)?0:Big?1:Halt?2:(StationNo%2)+1;
            const int FinishRoof=(Big || TozaiElevated || HiyoshiSO || NakaSO || IzuminoSO)?Sections:Halt?4:std::max(StartRoof+2,Sections-2-StationNo%2);
            const bool TokyoJE=BranchLine.keiyoTokyo() && StationNo==(BranchLine.keiyoInbound()?BranchLine.info->count-1:0);
            const bool AtNamba=NambaEnd && StopId=="rc4_zi_740";
            const bool Terminus=TokyoJE || AtNamba || TokyoTerminal || FujiHere || (Uno && StationNo==(UnoUp?0:BranchLine.info->count-1));
            // Buffers and concourse lie ahead of an arrival, behind a departure.
            const float EndFace=UnoUp?-1.f:BayDir,EndX=FujiHere?OffsetX(FujiEnd):UnoUp?StopX-20.f*BranchLine.cars():StopX;
            const double Hall=BranchLine.crossHall();
            const bool Crossed=Hall>0. && std::abs(Hall-Marker)<30.;
            const int StairsAt=Crossed?2:std::min(Sections-2,(Sections/2)+(StationNo%3)-1);
            namespace Boards=ot::game::nameboard;
            const bool StairBay=!Halt && !Terminus && !Line.regionalCovered(Marker-StairsAt*20.-4.5);
            const auto Nameplate=[&](float X,float Y,const Boards::Spot& At){
                Place(BoardChannel,X,Y+At.across,At.z,Boards::AlongTrack);
                Place(At.hung?TC_SubBracket:TC_SubStanding,X,Y+At.across,At.z,Boards::AlongTrack);
            };
            for(int Isle=0;Isle<Layout.platforms;++Isle){
                const float Y=float(Layout.slabs[Isle]);
                bool Lower=false,Upper=false;
                for(int Road=0;Road<Layout.roads;++Road){
                    const float Gap=float(Layout.tracks[Road])-Y;
                    Lower|=Gap<0.f && Gap>-4.86f;
                    Upper|=Gap>0.f && Gap<4.86f;
                }
                const bool Outside=Lower!=Upper;
                // The 15-car Tokaido and Yokosuka platforms continue beyond
                // the ten-car Negishi stopping position.
                const int Extra=OfunaMain && Isle>0?5:0;
                for(int j=BranchLine.toOfuna()?0:-Extra;j<Sections+(BranchLine.toOfuna()?Extra:0);++j){
                    // The Oda crossing separates the two short platforms.
                    // The down platform at Kawasaki-Shimmachi is also offset.
                    const double ShiftNB=Isle==1?(StopId=="nb_odasakae"?ot::rail::industrial::OdaStagger:StopId=="nb_kawasakishimmachi"?-35.:0.):0.;
                    const double BayM=(FujiHere?FujiEnd:Marker)-BayDir*20.*j+ShiftNB;
                    const float X=OffsetX(BayM);
                    const double A=BayM-10.;
                    const bool Roof=!MMUnderground && !Line.regionalCovered(A+10.) && j>=StartRoof-(BranchLine.toOfuna()?0:Extra) && j<FinishRoof+(BranchLine.toOfuna()?Extra:0) && (TozaiElevated || j!=StairsAt || Halt || Terminus);
                    if(ToyosunaStop){
                        const float HeightJE=Isle?float(ToyosunaJE.otherOffset(Marker)):0.f;
                        const float FaceJE=Isle?-1.f:1.f;
                        const bool UpperJE=(Isle==0)==ToyosunaJE.up;
                        Chord(TC_Platform,A,A+20.,Y,Y,20.,.17,HeightJE,true);
                        Chord(TC_Shelter,A,A+20.,Y,Y,20.,.13,HeightJE,true);
                        const float BackJE=Y+FaceJE*2.92f;
                        if(UpperJE || j<4 || j>6){
                            Place(TC_Glass,X,BackJE,HeightJE+2.72f,0,20.06f,.11f,3.12f);
                            for(float dx:{-9.f,-3.f,3.f,9.f})
                                Place(TC_Trim,X+dx,BackJE,HeightJE+2.7f,0,.15f,.17f,3.23f);
                        }
                        if(j==2 || j==8)Place(TC_Bench,X,Y+FaceJE*.75f,HeightJE,Isle?180.f:0.f);
                        if(Boards::hasBoard(j,Sections,-1) && SheetSlot!=ot::rail::BranchTrack::NoStationPanel){
                            const auto SpotJE=Boards::spot(Isle?1:-1,true);
                            Place(BoardChannel,X,Y+SpotJE.across,HeightJE+SpotJE.z,Boards::AlongTrack);
                            Place(TC_SubBracket,X,Y+SpotJE.across,HeightJE+SpotJE.z,Boards::AlongTrack);
                        }
                        continue;
                    }
                    if(TokyoTerminal && Isle>0){
                        const float LowerJC=-float(TokyoJC.lift(Marker));
                        Chord(TC_Platform,A,A+20.,Y,Y,20.,.17,LowerJC,true);
                        Chord(TC_Shelter,A,A+20.,Y,Y,20.,.13,LowerJC,true);
                        if(j%4==2)Place(TC_Bench,X-4.34f,Y+.36f,LowerJC);
                        continue;
                    }
                    Chord(TC_Platform,A,A+20.,Y,Y,20.,.17,0,true,MirrorFuji);
                    if(BranchLine.upperRail(Marker)>0. && Isle==0){
                        const float Level=float(BranchLine.upperRail(Marker));
                        Chord(TC_Platform,A,A+20.,Y,Y,20.,.17,Level,true);
                        for(float Delta:{-5.f,5.f})
                            Place(TC_Viaduct,X+Delta,Y,Level+4.2f,0,.55f,.55f,6.2f);
                    }
                    if((BranchLine.kind()==BranchKind::TozaiThrough || BranchLine.kind()==BranchKind::ToyoThrough)
                        && Line.regionalCovered(A+10.)){
                        for(float Delta:{-5.f,5.f})
                            Place(TC_Viaduct,X+Delta,Y,4.32f,0,.58f,.62f,6.84f);
                        Place(TC_Render,X,Y,4.74f,0,20.1f,3.33f,.16f);
                        for(float Side:{-1.f,1.f}){
                            Place(TC_Timber,X,Y+Side*1.5f,4.57f,0,19.76f,.19f,.095f);
                            for(float Delta:{-5.f,5.f})
                                Place(TC_PaleBlue,X+Delta,Y+Side*.32f,2.52f,0,.59f,.06f,.14f);
                        }
                    }
                    if(ShinYokoSO || HiyoshiSO || NakaSO || IzuminoSO){
                        // Distinguish the underground shared station, the
                        // over-track concourse and the elevated river stop.
                        if(ShinYokoSO){
                            Place(TC_Render,X,Y,6.48f,0,20.08f,6.22f,.32f);
                            for(float Dy:{-2.12f,2.12f})
                                Place(TC_LED,X,Y+Dy,6.26f,0,18.9f,.16f,.08f);
                            Place(TC_Glass,X,Y,2.38f,0,3.45f,.24f,2.27f);
                            Place(Isle?TC_PaleBlue:TC_Tobu,X,Y,3.56f,0,3.55f,.29f,.19f);
                        }else if(HiyoshiSO){
                            Place(TC_Render,X,Y,6.85f,0,20.08f,6.85f,.39f);
                            for(float Dy:{-2.51f,2.51f})
                                Place(TC_Trim,X,Y+Dy,6.45f,0,20.08f,.25f,.48f);
                            if(j%2==0)Place(TC_Viaduct,X+4.3f,Y,3.95f,0,.74f,.74f,5.46f);
                        }else if(NakaSO){
                            Place(TC_Trim,X,Y,5.93f,0,20.07f,.2f,.28f);
                            for(float Dy:{-2.33f,2.33f})
                                Place(TC_Render,X,Y+Dy,5.72f,0,20.06f,.19f,.29f);
                        }else{
                            Place(TC_PaleBlue,X,Y,5.95f,0,20.06f,.34f,.24f);
                        }
                    }
                    if(MMUnderground){
                        // Columns run to the tunnel vault. No free-standing canopy.
                        for(float Delta:{-5.f,5.f})Place(TC_Viaduct,X+Delta,Y,4.3f,0,.6f,.6f,6.9f);
                        for(float Side:{-1.f,1.f})Place(TC_Render,X,Y+Side*1.75f,7.14f,0,19.9f,.32f,.24f);
                    }
                    if(Roof) {
                        if(Old)OldRoof(A,A+20.,Y,Outside);
                        else Chord(TC_Shelter,A,A+20.,Y,Y,20.,.13,0,true,MirrorFuji);
                        if(j%4==2 && j!=StairsAt)Place(TC_Bench,X-BayDir*4.34f,Y+BayDir*.36f,0,(bool(Isle)!=MirrorFuji)?180.f:0.f);
                    }
                    const auto Pattern=BranchLine.pattern(StationNo);
                    const bool ShutDown=Pattern==ot::rail::BranchTrack::FencedTwinDown;
                    const bool ShutEdge=!Isle && (ShutDown || Pattern==ot::rail::BranchTrack::FencedTwin);
                    if(Seaside){
                        const float Back=Y+(Y<0.f?-2.97f:2.97f);
                        for(float H:{1.52f,1.86f,2.2f})Place(TC_Viaduct,X,Back,H,0,20.1f,.05f,.05f);
                        for(int n=0;n<10;++n)Place(TC_Viaduct,X-9.f+2.f*n,Back,1.66f,0,.055f,.055f,1.14f);
                    }else if((Outside || ShutEdge) && !Terminus && StopId!="nb_shitte"){
                        // Keep the screen on the unused back, including the
                        // second deck at Minami-sunamachi.
                        const bool Negative=Pattern==ot::rail::BranchTrack::SeparatedDecks?Upper:(Y<0.f || ShutDown);
                        const float Back=Y+(Negative?-2.97f:2.97f);
                        Place(TC_Viaduct,X,Back,1.86f,0,20.19f,.084f,1.21f);
                        Place(TC_Viaduct,X,Back,2.49f,0,20.23f,.124f,.091f);
                    }
                    if(j<0 || j>=Sections || !Boards::hasBoard(j,Sections,StairBay?StairsAt:-1))continue;
                    if(SheetSlot==ot::rail::BranchTrack::NoStationPanel){
                        if(Isle==0){
                            // A bypass has no adjacent platform. A sign fixed to
                            // the player's rail would be standing on a turnout.
                            if(RegionalBoard){
                                bool HasFace=false;
                                for(int EdgeNo=0;EdgeNo<Layout.faces;++EdgeNo)HasFace|=Layout.serves(EdgeNo);
                                if(!HasFace)continue;
                            }
                            const float SignSide=Layout.right?1.f:-1.f;
                            const char* BoardTextJM=LatinBoard?LatinBoard:BranchLine.info->stops[StationNo].id;
                            FString StopLabel=UTF8_TO_TCHAR(BoardTextJM);
                            StopLabel.RemoveFromStart(TEXT("ssl_"));
                            Place(TC_Board,X,SignSide*5.95f,0,SignSide>0?180.f:0.f);
                            Sign(X,StopLabel.Replace(TEXT("_"),TEXT(" ")).ToUpper(),SignSide);
                        }
                        continue;
                    }
                    int Faces=0;
                    for(int Road=0;Road<Layout.roads;++Road){
                        const float Towards=float(Layout.tracks[Road])-Y;
                        if(FMath::Abs(Towards)<=4.86f)Faces+=Towards>0.f?1:-1;
                    }
                    Nameplate(X+BayDir*Boards::along(j,Roof),Y,Boards::spot(Faces,Roof));
                }
            }
            const float F=Layout.right?1.f:-1.f;
            if(FujiHere){
                Place(TC_Target,EndX+BayDir*1.64f,F*1.912f,0,MirrorFuji?180.f:0.f);
                const float BoardX=EndX-BayDir*13.f;
                Place(TC_Board,BoardX,F*5.95f,0,F>0?180.f:0.f);
                Sign(BoardX,FujiRoad==0?TEXT("1   |   2"):TEXT("3   |   4"),F);
            }else if(!LocalOnlyJB && (BranchLine.info->stops[StationNo].arrive>=0 ||
                    ((BranchLine.kind()==BranchKind::PilotZ8 || BranchLine.kind()==BranchKind::PilotZ9) &&
                     Sim.service().calls.size()==size_t(BranchLine.info->count))))
                Place(TC_Target,StopX+1.64f,F*1.912f);
            if(ToyosunaStop){
                // The concourse is under the up line, at the level of the down platform.
                const float ZJE=ToyosunaJE.up?-float(ot::rail::KeiyoLevel::Difference):0.f;
                const float HallJE=ToyosunaJE.up?1.5f:14.5f;
                Place(TC_Viaduct,StopX-100.f,HallJE,ZJE+.54f,0,60.f,13.5f,1.02f);
                Place(TC_Render,StopX-100.f,HallJE,ZJE+5.42f,0,60.2f,13.7f,.33f);
                for(float WallJE:{-29.8f,29.8f})Place(TC_Glass,StopX-100.f+WallJE,HallJE,ZJE+3.2f,0,.18f,13.6f,4.4f);
            }else if(TokyoJE || AtNamba){
                const float EndJE=OffsetX(AtNamba?NambaBuffer:BranchLine.keiyoBuffer());
                const float DirJE=(AtNamba?!FromNamba:BranchLine.keiyoInbound())?1.f:-1.f;
                for(int RoadJE=0;RoadJE<Layout.roads;++RoadJE)
                    Place(TC_WayStop,EndJE,float(Layout.tracks[RoadJE]),0,DirJE>0?180.f:0.f);
                Place(TC_Viaduct,EndJE+DirJE*3.f,Central,2.9f,0,.8f,Width,6.4f);
            }else if(TokyoTerminal){
                const float StopJC=OffsetX(TokyoJC.bufferM()),FaceJC=TokyoJC.inbound?1.f:-1.f;
                for(float RailJC:{0.f,9.68f})Place(TC_WayStop,StopJC,RailJC,0,TokyoJC.inbound?180.f:0.f);
                Place(TC_Viaduct,StopJC+FaceJC*3.f,4.84f,.76f,0,1.f,15.4f,1.8f);
                Place(TC_Glass,StopJC+FaceJC*3.f,4.84f,2.48f,0,.15f,15.4f,1.69f);
            }else if(BranchLine.sagamiOrigin() && StationNo==0){
                // Industrial.inl supplies a single concourse spanning all
                // three islands. A generic station office lands on track 5.
            }else if(StopId=="tr_hamakawasaki" || StopId=="tr_musashishiraishi" || StopId=="tr_ogimachi" ||
                     StopId=="tr_anzen" || StopId=="tr_asano" || StopId=="tu_asano"){
                // Hama-Kawasaki has the shared exterior in Industrial.inl.
                // Musashi-Shiraishi uses a level crossing, Ogimachi a stub.
                if(StopId=="tr_ogimachi")Place(TC_Render,StopX+17.f,3.6f,1.98f,0,10.6f,9.14f,3.96f);
            }else if(BranchLine.kind()==BranchKind::NambuBranch){
                // No generic overhead station building at the short stops.
                if(StopId=="nb_kawasakishimmachi")Place(TC_Shed,StopX-78.f,float(Layout.outer())+6.f);
            }else if(HiyoshiSO){
                const float HallX=StopX-94.f;
                Place(TC_Viaduct,HallX,Central,8.34f,0,73.f,Width+9.f,.76f);
                Place(TC_Render,HallX,Central,11.84f,0,71.f,Width+8.f,6.28f);
                for(float Face:{-1.f,1.f}){
                    Place(TC_Glass,HallX+Face*35.58f,Central,11.9f,0,.22f,Width+7.f,2.95f);
                    for(int n=-3;n<=3;++n)
                        Place(TC_Viaduct,HallX+Face*35.77f,Central+4.f*n,11.89f,0,.21f,.25f,3.13f);
                }
                for(int n=0;n<Layout.platforms;++n)for(int q=-2;q<=2;++q)
                    Place(TC_Viaduct,HallX+q*14.f,float(Layout.slabs[n]),4.6f,0,.88f,.91f,6.91f);
            }else if(NakaSO){
                // The ticket gates are below the tracks, not on an overpass.
                for(float Edge:{float(Layout.left())-.62f,float(Layout.outer())+.62f}){
                    for(int j=0;j<Sections;++j){
                        Place(TC_Viaduct,StopX-j*20.f,Edge,1.01f,0,20.06f,.24f,2.41f);
                        Place(TC_Glass,StopX-j*20.f,Edge,2.95f,0,20.06f,.14f,1.49f);
                    }
                }
            }else if(Terminus){
                for(int r=0;r<Layout.roads;++r)Place(TC_WayStop,EndX+EndFace*8.5f,float(Layout.tracks[r]),0,EndFace<0.f?0.f:180.f);
                Place(TC_Viaduct,EndX+EndFace*17.f,FujiHere?float(FujiCentre):Central,.54f,0,14.f,FujiHere?26.f:Width,.92f);
                if(FujiHere){
                    Place(TC_Render,EndX+EndFace*29.f,float(FujiCentre),5.f,0,11.f,32.f,10.4f);
                    Place(TC_Glass,EndX+EndFace*23.41f,float(FujiCentre),3.33f,0,.18f,27.f,3.72f);
                    Place(TC_PaleBlue,EndX+EndFace*23.28f,float(FujiCentre),5.47f,0,.15f,29.f,.42f);
                    Place(TC_Viaduct,EndX+EndFace*16.8f,float(FujiCentre),6.2f,0,15.f,26.f,.46f);
                    for(float Y:{-11.f,-4.84f,4.84f,11.f})
                        Place(TC_Render,EndX+EndFace*11.f,Y+float(FujiCentre),3.5f,0,.46f,.46f,5.1f);
                }else Place(TC_Shed,EndX+EndFace*29.f,Central,0,UnoUp?-90.f:90.f,1.27f,1.57f,.9f);
            } else if(MMUnderground || Line.regionalCovered(Marker-StairsAt*20.-4.5)) {
                // The station already sits under a covered cutting.
            } else if(Seaside) {
                Place(TC_HomeB,StopX+13.f,8.6f,-.04f,0.f,.62f,.7f,.6f);
            } else if(Crossed) {
#include "BuildCrossHall.inl"
            } else if(TozaiElevated) {
                // These stations have a concourse below the rails. Generic
                // footbridges above the train obstructed the view down the line.
                const float X=StopX-100.f;
                const float W=Width+1.2f;
                Place(TC_Viaduct,X,Central,-4.62f,0,62.f,W,.47f);
                for(float Side:{-1.f,1.f}){
                    const float Face=Central+Side*W*.5f;
                    Place(TC_Render,X,Face,-3.22f,0,62.f,.33f,3.83f);
                    Place(TC_Glass,X,Face+Side*.19f,-2.77f,0,59.f,.09f,1.43f);
                    for(int n=-4;n<=4;++n)
                        Place(TC_Trim,X+n*6.5f,Face+Side*.26f,-2.77f,0,.18f,.14f,1.52f);
                }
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
                        if(Big && !(OdSide*Face>0. && std::abs(OdDepth(Marker))<360.))Place(TC_Office,X+Face*3.58f,Central+Face*(W*.5f+8.73f),0,Face<0?180.f:0.f,1.05f,.81f,.665f);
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
