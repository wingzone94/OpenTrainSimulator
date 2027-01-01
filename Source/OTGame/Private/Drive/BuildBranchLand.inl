        // Work in 25 m sections. Adjacent tile instances use the same graded
        // endpoints as the rails. Land use is taken separately on each side.
        const bool UseNewRows=!FParse::Param(FCommandLine::Get(),TEXT("OTPriorContentProbe"));
        const auto& Land=ot::rail::cover(BranchLine.info->key);
        if(Slot.Channels.IsValidIndex(TC_Ground))Slot.Channels[TC_Ground]->SetMaterial(0,Materials[MatLand]);
        // Metres from Ueno on either service across Usui Pass, else negative.
        const auto PassM=[&](double At){return ot::rail::ground::usuiPass(BranchLine,At);};
        const auto InGorge=[&](double At){return ot::rail::ground::gorge(BranchLine,At);};
#include "BuildUsui.inl"
#include "BuildUsuiSites.inl"
#include "BuildNegishiTown.inl"
        const double HallAt=BranchLine.crossHall();
        for(int Strip=0;Strip<20;++Strip) {
            const double A=TileStartM+Strip*25.,B=A+25.,M=A+12.5;
            const bool FujiYard=FujiTerminal && FujiDepth(M)>-165. && FujiDepth(M)<FujiLength+330.;
            const double Along=BranchLine.local(M);
            const float X=OffsetX(M);
            const int NearStop=BranchLine.nearest(M);
            const double Distance=BranchLine.mark(NearStop)-M;
            const bool NearPlatform=Distance>=-35. && Distance<BranchLine.cars()*20.+35.;
            const bool AtStation=Distance>=-195. && Distance<BranchLine.cars()*20.+195.;
            const bool IsBore=Line.regionalCovered(M);
            const auto CorridorId=BranchLine.kind();
            const auto SpanJM=ot::rail::musashino::span(CorridorId,BranchLine.info->length(),Along);
            const double FromNagoyaCJ=ot::rail::kansai::chain(CorridorId,BranchLine.info->length(),Along);
            const double FromTakao=CorridorId==BranchKind::ChuoEast?Along:
                CorridorId==BranchKind::TokyoOtsuki?Along-53100.:
                CorridorId==BranchKind::OtsukiTokyo?34700.-Along:-1.;
            const bool KatsuraSpan=FromTakao>=28600. && FromTakao<28875.;
            const bool TsurumiPort=CorridorId==BranchKind::TsurumiMain || CorridorId==BranchKind::TsurumiSea;
            const bool TsurumiEntry=TsurumiPort && Along>=-100. && Along<850.;
            const bool TsurumiRiver=TsurumiPort && Along>=1050. && Along<1275.;
            // Musashino-go cab reference, 16:47 and 44:03. Cut walls are outside
            // the track envelope. Both directions share the same physical locations.
            if((CorridorId==BranchKind::PilotZA || CorridorId==BranchKind::PilotZB) && !IsBore && !NearPlatform){
                const double ReferenceM=CorridorId==BranchKind::PilotZA?Along:BranchLine.info->length()-Along;
                const bool KunitachiCut=ReferenceM>=13525. && ReferenceM<14025.;
                const bool OmiyaCut=ReferenceM>=42125. && ReferenceM<42825.;
                if(KunitachiCut || OmiyaCut){
                    const float Depth=KunitachiCut?float(ReferenceM-13525.)/500.f:float(42825.-ReferenceM)/700.f;
                    const float CutHeight=1.f+5.2f*FMath::Clamp(Depth,0.f,1.f);
                    for(bool IsRight:{false,true}){
                        const float WallY=float(BranchLine.edge(M,IsRight))+(IsRight?2.45f:-2.45f);
                        Place(TC_Viaduct,X,WallY,CutHeight*.5f-.4f,0,25.25f,.55f,CutHeight+.8f);
                        if(KunitachiCut){
                            Place(TC_PaleGreen,X,WallY,CutHeight+.57f,0,25.25f,.14f,1.14f);
                            for(int Upright=-2;Upright<=2;++Upright)
                                Place(TC_Viaduct,X+Upright*5.f,WallY,CutHeight+.61f,0,.11f,.19f,1.22f);
                        }
                    }
                }
            }
            const bool TozaiEast=ot::rail::tozai::line(BranchLine.info->key) &&
                                 ot::rail::tozai::viaduct(Along);
            const bool TozaiBridge=TozaiEast && ot::rail::tozai::bridge(Along);
            // Open ramp east of Minami-sunamachi. The upper panels step down
            // towards the viaduct, leaving both tracks clear of the walls.
            if(TozaiEast && Along<27325. && !IsBore){
                const float H=1.1f+5.2f*FMath::Clamp(float((27325.-M)/375.),0.f,1.f);
                for(bool RHS:{false,true}){
                    const float Face=float(BranchLine.edge(M,RHS))+(RHS?2.1f:-2.1f);
                    Place(TC_Viaduct,X,Face,H*.5f-.4f,0,25.3f,.54f,H+.8f);
                    Place(TC_PaleBlue,X,Face,H+.72f,0,25.2f,.18f,1.44f);
                    for(int Post=-2;Post<=2;++Post)
                        Place(TC_Viaduct,X+Post*5.f,Face,H+.72f,0,.14f,.26f,1.52f);
                }
            }
            // Apartment blocks flank the approach, ending at the west bank.
            if(TozaiEast && Along<27325. && !IsBore){
                if(M<27250. && Strip%3==0)
                    Place(TC_TownFlat11,X,39.f,-float(ot::rail::tozai::depth(Along)),183.f,1.62f,1.4f,1.f);
                if(M>=27250. && Strip%3==1)
                    Place(Strip%2?TC_TownFlat15:TC_TownFlat11,X,-31.f,-float(ot::rail::tozai::depth(Along)),4.f,1.8f,1.1f,1.f);
            }
            const bool Water=!IsBore && (TsurumiRiver || KatsuraSpan || Land.wet(Along));
            const auto* GradePoint=ot::rail::nearestGrade(BranchLine.info->key,Along);
            const bool AtGradePoint=!IsBore && GradePoint && GradePoint->inStrip(Along);
            const bool SpanRoad=!IsBore && !Water && (GradePoint?
                (AtGradePoint && !GradePoint->above()):Land.deck(Along));
            const bool Street=SpanRoad && (Negishi || AtGradePoint || ot::rail::ground::street(Land,Along));
            const double UnoM=ot::game::expansion::fromOkayama(BranchLine.kind(),M);
            const bool Gorge=InGorge(M);
            const bool Pass=PassM(M)>131800. && PassM(M)<141950.;
            const bool JRKosugi=BranchLine.jrKosugi(NearStop);
            const bool ReverseJR=BranchLine.jrKosugiDown();
            const double StationK=ReverseJR?Distance-280.:-Distance;
            const bool StationDeck=JRKosugi && StationK>=-355. && StationK<110.;
            const bool ShitteDeck=CorridorId==BranchKind::NambuBranch && Along>=-500. && Along<500.;
            const bool Elevated=!IsBore && (TokyoJC.raised(M) || ShitteDeck || StationDeck || TsurumiEntry || TozaiEast || Gorge || SpanRoad || Water || Land.raised(Along) ||
                (Negishi && ot::rail::town::within(ot::rail::town::Raised,Along)) ||
                (Uno && ((UnoM>545. && UnoM<4870.) || (UnoM>14100. && UnoM<16100.))));
            const bool Johoku=ot::game::expansion::johoku(BranchLine.kind());
            const bool Wharf=(Negishi && M>10900. && M<15340.) || (Uno && UnoM>31200.);
            const bool Downtown=(TozaiEast && AtStation) || (Negishi && M>17900.) || (Uno && UnoM<1410.) || (Airport && Along<1240.) ||
                ot::game::expansion::downtown(BranchLine.kind(),Along);
            const bool Mountain=Gotemba && M>13850. && M<33800.;
            const bool LocalField=Uno || Abiko || Airport || Gotemba;
            const float RoadWidth=float(BranchLine.opposite(M));
            const bool Kozu=Gotemba && M>=-500. && M<800.;
            float LeftSide=FujiYard?FujiDeckCentre(FujiDepth(M))-14.f:Kozu?-22.f-float(BranchLine.ramp(M-120.,680.)*60.):float(BranchLine.edge(M,false));
            float RightSide=FujiYard?FujiDeckCentre(FujiDepth(M))+14.f:Kozu?23.f+float(BranchLine.ramp(M-120.,680.)*60.):float(BranchLine.edge(M,true));
            if(ShitteDeck){
                namespace nb=ot::rail::industrial;
                if(M<150.)LeftSide=FMath::Min(LeftSide,M<0.?-22.5f:float(nb::shitteMain(M,1))-2.2f);
                RightSide=FMath::Max(RightSide,float(nb::shitteGoods(M,1))+2.2f);
            }
            const bool TsurumiGoods=CorridorId==BranchKind::TsurumiMain && M>=5000. && M<7250.;
            if(TsurumiGoods){
                const float Goods=float(ot::rail::industrial::hamakawasakiSiding(M));
                LeftSide=FMath::Min(LeftSide,Goods-2.f);
                RightSide=FMath::Max(RightSide,Goods+2.f);
            }
            const bool AnzenTracks=CorridorId==BranchKind::TsurumiMain && M>=2662.5 && M<5000.;
            if(TsurumiPort && M>=2700. && M<3300.){
                const float ArmTR=float(ot::rail::industrial::asanoSplit(M));
                if(CorridorId==BranchKind::TsurumiMain)RightSide=FMath::Max(RightSide,ArmTR+12.6f);
                else LeftSide=FMath::Min(LeftSide,-ArmTR-3.f);
            }
            if(AnzenTracks){
                const float YardEdgeTR=float(ot::rail::industrial::anzenFreight(M,BranchLine.opposite(M),2));
                RightSide=FMath::Max(RightSide,YardEdgeTR+((M>3400. && M<3775.)?11.5f:2.35f));
            }
            const float Centre=(LeftSide+RightSide)*.5f;
            const float Span=RightSide-LeftSide+2.12f;
            // Shallow streams and streets are not cut as deep as a viaduct.
            const auto DropAt=[&](double At){
                if(CorridorId==BranchKind::NambuBranch && At>=-500. && At<500.)return 7.6;
                const double Chainage=FromTakao+(CorridorId==BranchKind::OtsukiTokyo?M-At:At-M);
                if(FromTakao>=0. && Chainage>=28600. && Chainage<28875.)return 36.;
                if(TsurumiPort && At>=-100. && At<850.)return 8.2;
                return Negishi || Line.regionalCovered(At)?0.:InGorge(At)?27.:ot::rail::ground::drop(BranchLine,At);
            };
            const float Dug=float(DropAt(M));
            const float Low=StationDeck?-7.6f:!Elevated?-.24f:Negishi || Dug<=0.f?-7.6f:-Dug;
            const auto LowAt=[&](double At){const double Deep=DropAt(At);return Deep>0.?-float(Deep):-.24f;};
            const float LowBefore=Negishi?Low:LowAt(M-25.),LowAfter=Negishi?Low:LowAt(M+25.);
            const bool Banked=LowBefore>Low+.5f || LowAfter>Low+.5f;
            // The outer skirts absorb the angular mismatch of wide plains.
            auto Floor=[&](int Channel,float Lateral,float Z,float W,float H,float Extra,
                           double ShiftA=0.,double ShiftB=0.){
                const auto U=Line.point(A,Lateral+ShiftA),V=Line.point(B,Lateral+ShiftB);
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
            // Skirts never overhang lower land: grass banks lead down instead
            // of a sheer face, which received no light and looked black.
            const auto LayLand=[&](float Lateral,float Skin,float Wide,float Extra,int32 Cover=TC_Ground){
                const auto U=Line.point(A,Lateral),V=Line.point(B,Lateral);
                const auto Axis=V-U;const auto Heading3=Axis.unit();
                const auto RailAbove=[&](double m){
                    double shift=TokyoJC.lift(m)-ToyosunaJE.ownDrop(m);
                    if(ot::rail::kansai::namba(CorridorId) && !IsBore)
                        shift+=std::max(-7.36,ot::rail::kansai::correction(CorridorId,BranchLine.info->length(),BranchLine.local(m)));
                    if(BranchLine.keiyoTokyo() && !IsBore){
                        const double distanceJE=ot::rail::keiyo::chain(CorridorId,BranchLine.info->length(),BranchLine.local(m));
                        shift+=std::max(-7.36,ot::rail::keiyo::correction(CorridorId,distanceJE));
                    }
                    return shift;
                };
                const double Rise=Line.height(B)-Line.height(A)+RailAbove(A)-RailAbove(B),Run=Axis.length();
                const float Head=LowBefore<Low-.5f?.02f:.5f*Extra,Tail=LowAfter<Low-.5f?.02f:.5f*Extra;
                const auto P=(U+V)*.5+Heading3*(.5*(Tail-Head))-TileOrigin;
                const float Pitch=float(std::atan2(Rise,Run)/ot::rail::Rad);
                const float CorrectionJC=float(RailAbove(M)-.5*(RailAbove(A)+RailAbove(B)));
                Slot.Instances[Cover].Emplace(FRotator(Pitch,float(Axis.degrees()),0),
                    FVector(float(P.x),float(P.y),Low+CorrectionJC-Skin-5.f+float(.5*(Line.height(A)+Line.height(B))+.5*(Tail-Head)*Rise/Run))*100.f,
                    FVector(float(std::hypot(Run,Rise))+Head+Tail,Wide,10.f));
                for(int End:{0,1}){
                    const float High=End?LowAfter:LowBefore;
                    if(High<=Low+.5f)continue;
                    const double Length=ot::rail::ground::bank(High-Low);
                    const double Top=End?B:A,Foot=End?B-Length:A+Length;
                    const auto T=Line.point(Top,Lateral),F=Line.point(Foot,Lateral);
                    const auto Down=F-T;
                    const double Fall=Line.height(Top)+High-(Line.height(Foot)+Low),Flat=Down.length();
                    const double Slope=std::atan2(Fall,Flat),Thick=.8;
                    const auto Mid=(T+F)*.5-Down.unit()*(.5*Thick*std::sin(Slope))-TileOrigin;
                    // Concrete revetment. A lawn on the shaded side of a cutting
                    // reflects next to nothing and read as a black band.
                    Slot.Instances[TC_Viaduct].Emplace(FRotator(float(-Slope/ot::rail::Rad),float(Down.degrees()),0),
                        FVector(float(Mid.x),float(Mid.y),float(.5*(Line.height(Top)+High+Line.height(Foot)+Low)-Skin+.01-.5*Thick*std::cos(Slope)))*100.f,
                        FVector(float(std::hypot(Flat,Fall))+.12f,Wide+(Wide>100.f?6.f:0.f),float(Thick)));
                }
            };
            const float Shore=IsBore?0.f:float(ot::rail::lakeside::shore(BranchLine,M));
            const bool Quay=ot::rail::lakeside::quay(BranchLine,M);
            // The middle of a city has hardly any soil to show: yards, lanes and
            // car parks run up to the railway fence. Usui paints this channel brick.
            const bool Paved=!Negishi && Downtown && !(PassM(M)>128500. && PassM(M)<144500.);
            const bool NakanoPaving=(CorridorId==BranchKind::TozaiThrough || CorridorId==BranchKind::ToyoThrough) && Along>=9150. && Along<9750.;
            if(!Negishi)LayLand(Centre,.005f,78.f,4.27f,(Paved || NakanoPaving)?TC_Pave:TC_Ground);
            if(!Negishi)for(int Side:{-1,1}) {
                // Land ends at the water of Lake Biwa and of the Asahi canal.
                const float End=Side>0 && Shore>0.f?Shore:Side<0 && Quay?0.f:1000.f;
                const auto Out=[&](float From,float To,float Skin,float Extra){
                    To=FMath::Min(To,End);
                    if(To>From+2.f)LayLand(Centre+Side*(From+To)*.5f,Skin,To-From,Extra,Paved && From<100.f?TC_Pave:TC_Ground);
                };
                Out(35.5f,158.5f,.245f,17.76f);
                Out(150.5f,327.5f,.625f,38.f);
            }
            if(OdSide!=0. && OdDepth(M)>-440. && OdDepth(M)<630.)
                Floor(TC_Gravel,Centre,-.152f,Span,.19f,.42f);
            // Keep the generic roadside fences and houses clear of the three roads.
            if(FujiYard){
                Floor(TC_Pave,float(-FujiDir*32.),-.61f,156.f,1.f,1.5f);
                if(FujiDepth(M)>0.)Floor(TC_Gravel,FujiDeckCentre(FujiDepth(M)),-.136f,25.f,.2f,.24f);
                for(float Side:{-1.f,1.f}){
                    const bool jrEdge=Side*FujiDir<0.;
                    Floor(TC_Viaduct,FujiDeckCentre(FujiDepth(M))+Side*14.f,jrEdge?.09f:.68f,.24f,jrEdge?.33f:1.5f,.26f);
                    const int Block=int(std::abs(FujiDepth(M))/25.)+(Side*FujiDir>0.?1:0);
                    const float H=8.f+3.1f*((Block*7)%5),Y=Side*(jrEdge?float(65.+.00085*std::pow(std::max(0.,FujiDepth(M)-FujiLength-82.),2.)):44.f);
                    const float facingF=Side<0?0.f:180.f;
                    if(Block%3!=1){
                        Place(Block%3==2?TC_TownFlat8B:TC_TownOffice6,X,Y,-.12f,facingF,.78f,.8f,.67f+.09f*(Block%5));
                        if(Block%2==0)Place(TC_TownFlat15,X,Y+Side*32.f,-.3f,facingF,.83f,.89f,.6f+.08f*(Block%6));
                        continue;
                    }
                    Place(TC_Render,X,Y,H*.5f-.12f,0,20.f,14.f,H);
                    for(float Z=2.4f;Z<H;Z+=3.f)Place(TC_Glass,X,Y-Side*7.f,Z,0,18.f,.13f,1.38f);
                }
                continue;
            }
            // Extend the banks down to the riverbed across the entire valley.
            if(FromTakao>=28400. && FromTakao<29075. && !KatsuraSpan)
                Floor(TC_Ground,Centre,Low-24.f,660.f,45.f,1.2f);
            if(Shore>0.f){
                // One level for the lake: the land beside the line, averaged so
                // that a viaduct end leaves no step in the water.
                double Level=0.;
                for(int n=-8;n<=8;++n)Level+=(Line.height(M+50.*n)+LowAt(M+50.*n))/17.;
                const float From=FMath::Min(Shore,326.f)-3.f;
                Place(TC_TamaWater,X,From+460.f,float(Level-Line.height(M))-.42f,0,.72f,1.f,1.f);
                if(Shore<326.f && Strip%2)Place(TC_LeafSedge,X,From+1.f,Low-.3f,0,2.9f,1.5f,1.3f);
            }
            if(const double Up=IsBore?0.:ot::rail::lakeside::range(BranchLine,M);Up>0. && Strip%2){
                Place(TC_Hill,X,-268.f,Low-1.8f,180.f,1.9f,1.7f,1.f);
                Slot.Instances[TC_Hill].Last().SetScale3D(FVector(1.9f,1.7f,
                    float(268.*std::tan(Up*ot::rail::Rad)/14.*(.86+.2*std::sin(M*.0047)+.1*std::sin(M*.0131)))));
            }
            // Remnants of the former double track in the Sakawa valley.
            // Stone caps span both beds. The outer strip carries no live rail.
            if(Gotemba && M>16400. && M<24400. && !IsBore && !AtStation){
                if(Water){
                    Place(TC_Viaduct,X,2.7f,Low*.5f-.65f,0,2.45f,10.4f,-Low-1.1f);
                    Place(TC_Render,X,2.7f,-1.27f,0,2.96f,10.83f,.46f);
                    for(float Face:{-1.76f,1.76f})
                        Place(TC_RedRoof,X,Face,-.71f,0,25.4f,.29f,1.14f);
                }else if(!SpanRoad && !Elevated){
                    Place(TC_Gravel,X,5.23f,-.23f,0,25.26f,4.2f,.16f);
                    if(Strip%3)Place(TC_LeafBush,X,6.18f,-.2f,0,.79f,.91f,.66f);
                }
            }
            if(ToyosunaJE.rise(M)>0.){
                // Split the formation down the centre. Each rail, ballast bed
                // and platform edge follows its own grade through the throat.
                for(bool OtherJE:{false,true}){
                    const bool HighJE=OtherJE!=ToyosunaJE.up;
                    const auto OffsetJE=[&](double at){return OtherJE?ToyosunaJE.otherOffset(at):0.;};
                    const auto CentreJE=[&](double at){
                        const double gap=BranchLine.opposite(at);
                        return OtherJE?.75*gap+1.35:.25*gap-1.35;
                    };
                    const float WidthJE=2.7f+.5f*RoadWidth;
                    const auto DeckJE=[&](int channel,float y,float z,float width,float h){
                        Chord(channel,A,B,CentreJE(A)+y,CentreJE(B)+y,1.,.74,z+float(OffsetJE(A)),true,false,h,
                            OffsetJE(B)-OffsetJE(A));
                        auto& slab=Slot.Instances[channel].Last();
                        slab.SetScale3D(FVector(slab.GetScale3D().X,width,h));
                    };
                    DeckJE(TC_Viaduct,0,-.73f,WidthJE+.15f,1.27f);
                    DeckJE(TC_Gravel,0,-.11f,WidthJE,.1f);
                    DeckJE(TC_Viaduct,(OtherJE?1.f:-1.f)*(.5f*WidthJE-.14f),.39f,.22f,1.f);
                    const float ZJE=float(OffsetJE(M));
                    const float DepthJE=HighJE?7.6f:7.6f-float(ToyosunaJE.rise(M));
                    if(DepthJE>1.4f)Place(TC_TokyoPier,X,float(CentreJE(M)),ZJE-.16f,0,1.f,WidthJE/12.f,.87f*DepthJE/7.6f);
                    if(Strip%2==0){
                        // Cantilevers stand on the outer verge, clear of both platforms.
                        Place(TC_WayMast,X,OtherJE?RoadWidth:0.f,ZJE,OtherJE?180.f:0.f);
                    }
                }
            }else if(Elevated && !TokyoJC.separate(M)) {
                const bool SeparateNB=CorridorId==BranchKind::NambuBranch && M>=675. && M<1100.;
                const float SlabRight=SeparateNB?float(BranchLine.deckEdge(M,true)):RightSide;
                const float SlabCentre=(LeftSide+SlabRight)*.5f;
                if(SeparateNB){
                    namespace nb=ot::rail::industrial;
                    const float PairY=float(nb::freightUp(M)+2.16);
                    const double DX0=nb::freightUp(A)-nb::freightUp(M),DX1=nb::freightUp(B)-nb::freightUp(M);
                    Floor(TC_Viaduct,PairY,-.72f,10.2f,1.28f,1.15f,DX0,DX1);
                    Floor(TC_Gravel,PairY,-.105f,9.65f,.1f,.35f,DX0,DX1);
                    Floor(TC_Viaduct,PairY+4.89f,.32f,.25f,.905f,.41f,DX0,DX1);
                    if(M<1000.)Floor(TC_Viaduct,PairY-4.89f,.32f,.25f,.905f,.41f,DX0,DX1);
                    if(!nb::underpass(M) && !Street && !Water)
                        Place(TC_TokyoPier,X,PairY,-.163f,0,1.f,.85f,.87f*FMath::Max(.2f,-Low/7.6f));
                }
                // Follow the same centre chord as the two parapets. Cover
                // the wider end of the slab even on a station approach.
                const auto RimAt=[&](bool RHS,float Mid){
                    const double Custom=Mid-BranchLine.deckEdge(M,RHS);
                    return ot::rail::wayside::rim(Mid,BranchLine.deckEdge(A,RHS)+Custom,BranchLine.deckEdge(B,RHS)+Custom);
                };
                const auto RimL=RimAt(false,LeftSide),RimR=RimAt(true,SlabRight);
                const double OffsetA=(RimL.a+RimR.a)*.5-SlabCentre,OffsetB=(RimL.b+RimR.b)*.5-SlabCentre;
                const float SlabWidth=FMath::Max(SlabRight-LeftSide+2.12f,float(2.12+std::max(RimR.a-RimL.a,RimR.b-RimL.b)));
                Floor(TC_Viaduct,SlabCentre,-.72f,SlabWidth,1.28f,1.37f,OffsetA,OffsetB);
                if(!Water)Floor(TC_Gravel,SlabCentre,-.105f,SlabWidth-.62f,.1f,.3f,OffsetA,OffsetB);
                for(float Face:{-1.f,1.f}){
                    const float EdgeY=Face<0.f?LeftSide-.857f:SlabRight+.857f;
                    const double MidEdge=Face<0.f?LeftSide:SlabRight;
                    const auto& Lip=Face<0.f?RimL:RimR;
                    const auto RimPanel=[&](float Z,float Width,float Height,float Extra){
                        Floor(TC_Viaduct,EdgeY,Z,Width,Height,Extra,Lip.a-MidEdge,Lip.b-MidEdge);
                    };
                    if(SeparateNB && M>=1000. && Face>0.f)continue;
                    RimPanel(-1.04f,.543f,.82f,.22f);
                    // The exercise owns these short spans. A low kerb marks
                    // the edge without occluding either drawbar from the side.
                    if(LinkScene && Uno && !UnoUp && Face<0.f && std::abs(M-ot::game::UnoCoupling::stationM)<33.){
                        RimPanel(.135f,.25f,.486f,.41f);
                        RimPanel(.391f,.302f,.032f,.43f);
                        continue;
                    }
                    if(Negishi && ot::rail::town::within(ot::rail::town::Plate,Along)){
                        Place(TC_TownGirder,X-12.5f,EdgeY,0.f);
                        continue;
                    }
                    RimPanel(.32f,.25f,.905f,.41f);
                    if(NearPlatform && !TsurumiEntry)RimPanel(1.82f,.16f,2.21f,.31f);
                }
                // TamaTruss is modelled from its near running rail (local Y=0),
                // with the twin-track span midpoint at +2, not the origin.
                if(TsurumiRiver || SpanJM.truss || ot::rail::kansai::largeSpan(FromNagoyaCJ) ||
                   ot::rail::mountain_sites::truss(*BranchLine.info,Along))
                    Chord(TC_TamaTruss,A,B,Centre-2.,Centre-2.,25.,.112);
                else if(ot::rail::throughTruss(BranchLine.info->key,Along))Chord(TC_TamaTruss,A,B,Centre,Centre,25.,.112);
                if(KatsuraSpan){
                    for(float Rim:{-1.f,1.f}){
                        Floor(TC_Trim,Centre+Rim*3.3f,-8.f,.55f,.65f,.18f);
                        for(int Bay=0;Bay<4;++Bay)
                            Place(TC_Trim,X-9.375f+Bay*6.25f,Centre+Rim*3.3f,-4.62f,0,.42f,.43f,6.7f);
                    }
                    if(std::abs(FromTakao-28662.5)<1. || std::abs(FromTakao-28812.5)<1.)
                        Place(TC_Viaduct,X,Centre,-22.f,0,4.f,9.f,28.f);
                }else if(TozaiEast && ot::rail::tozai::arch(Along)){
                    // No intermediate piers under the single span.
                }else if(Gorge){if(Strip%4==1)Place(TC_Viaduct,X,Centre,-14.3f,0,2.6f,Span*.74f,26.f);}
                else if((Strip%2==0 || !Water) && !(Street && !Negishi) &&
                        !(CorridorId==BranchKind::NambuBranch && ot::rail::industrial::underpass(M))){
                    // The pier mesh fits a drop of 7.6 m; the Johoku deck stands higher.
                    const float PierStretch=(Johoku || TozaiEast)?FMath::Max(.2f,-Low/7.6f):1.f;
                    Place(TC_TokyoPier,X,SlabCentre,-.163f,0,1.f,FMath::Max(.62f,SlabWidth/12.f),.87f*PierStretch);
                }
                if(TozaiEast && ot::rail::tozai::arakawa(Along)){
                    // Kiyosuna road bridge, downstream on the right. A dry
                    // divider separates the two channels under the expressway.
                    Floor(TC_Pave,37.f,-2.1f,21.f,.62f,.18f);
                    for(float Y:{26.7f,47.3f})Floor(TC_Trim,Y,-1.42f,.18f,.89f,.18f);
                    if(Strip%3==1)Place(TC_Viaduct,X,37.f,-5.f,0,1.8f,13.f,5.4f);
                    if(Along>=28000. && Along<28100.){
                        Floor(TC_Ground,2.f,Low+.06f,196.f,.12f,.14f);
                        if(Along<28025.){
                            Place(TC_Viaduct,X,2.f,10.6f,0,19.f,300.f,1.52f);
                            for(float Y:{-104.f,-57.f,-14.f,15.f,68.f,115.f})
                                Place(TC_Viaduct,X,Y,1.14f,0,5.f,2.1f,17.5f);
                        }
                    }
                }
                if(Water)Place(TC_TamaWater,X,Centre,Low+.71f,0,.532f,.415f,1.f);
                else if(Street) {
                    const float Shift=AtGradePoint?(Negishi?float(GradePoint->m-Along):float(ot::rail::ground::shift(*GradePoint,Along))):0.f;
                    const float Skew=AtGradePoint?GradePoint->skew:0.f;
                    const float Width=AtGradePoint && GradePoint->expressway?2.05f:.96f;
                    Place(TC_WayRoad,X+Shift,0.f,Low+.36f,90.f+Skew,4.3f,Width,1.f);
                }
            }
            if(IsBore)continue;
#include "BuildKansaiLand.inl"
            if(SpanJM.bridge && !SpanJM.urban){
                // Do not fill the floodplain with generic houses. Grass
                // and riverside scrub sit on the same datum as the banks.
                if(!Water && Strip%2)for(float BankJM:{-1.f,1.f})
                    Place(TC_LeafSedge,X,Centre+BankJM*(19.f+3.f*(Strip%5)),Low-.23f,0,1.73f,1.4f,1.19f);
                continue;
            }
#include "BuildKeiyoLand.inl"
            if(ParkJE || MallJE)continue;
            if(Line.ebinaThrough() && Along<1000.)continue;
            if(ShitteDeck || (CorridorId==BranchKind::NambuBranch &&
               (std::abs(Along-ot::rail::industrial::TokaidoUnder)<50. || std::abs(Along-ot::rail::industrial::KeikyuUnder)<50.))){
                if(ShitteDeck && Strip%3==0)Place(TC_TownOffice6,X,36.f,Low,180.f,.82f,.87f,.8f);
                continue;
            }
            if(TsurumiPort && Along>=2700. && Along<3300.){
                if(Strip%3==1)Place(TC_TownWorks,X,CorridorId==BranchKind::TsurumiMain?-45.f:50.f,Low,0,.89f,.93f,.86f);
                continue;
            }
            if(BranchLine.sagamiOrigin() && Along<780.){
                if(Strip%3==0)Place(TC_TownOffice6,X,-30.f,Low,0,.93f,.9f,.84f);
                if(Along>475. && Strip%3==1)Place(TC_Apart,X,34.f,Low,180.f,.88f,.86f,.85f);
                continue;
            }
            if(CorridorId==BranchKind::NambuBranch && Along>3925.){
                if(Strip%3==0)Place(TC_TownWorks,X,110.f,Low,180.f,1.f,1.f,1.f);
                continue;
            }
            if(CorridorId==BranchKind::TsurumiMain && Along>=5000. && Along<5800.){
                if(Strip%3==0)Place(TC_TownWorks,X,48.f,Low,180.f,1.f,1.f,1.f);
                continue;
            }
            if(AnzenTracks && Along>=3375. && Along<4500.){
                if(Strip%3==0)Place(TC_TownWorks,X,-41.f,Low,0,.85f,.88f,.84f);
                continue;
            }
            if(JRKosugi && StationK>=-600. && StationK<900.){
                // The same west-side Tokaido deck on both views, clear of
                // the interlocking. Use the actual opposite road on exit.
                const auto DeckK=[&](double P){return ReverseJR?Line.opposite(P)+14.:-14.;};
                const auto HeightK=[&](double P){
                    return ot::traffic::City::deckZ(StationK+(P-M)*(ReverseJR?-1.:1.));};
                Chord(TC_TokyoDeck,A,B,DeckK(A),DeckK(B),25.,.18,float(HeightK(A)),false,false,1.f,HeightK(B)-HeightK(A));
                if(Strip%2==0)Place(TC_TokyoPier,X,float(DeckK(M)),float(HeightK(M)));
                if(StationDeck){
                    const float Frontage=ReverseJR?-27.f:36.f;
                    if(Strip%3==1)Place(TC_TownOffice6,X,Frontage,Low,ReverseJR?0.f:180.f,1.f,1.f,1.24f);
                }
                continue;
            }
            if((CorridorId==BranchKind::TozaiThrough || CorridorId==BranchKind::ToyoThrough) && Along>=9450. && Along<9750.){
                const float StreetZ=float((Along-9450.)*.024);
                for(float Side:{-1.f,1.f}){
                    const float Y=2.f+Side*32.f,Facing=Side>0.f?180.f:0.f;
                    Place(TC_Pave,X,Y,StreetZ-4.24f,0,25.45f,39.f,8.f);
                    const int Row=int((Along-9450.)/25.)+(Side>0.f?3:0);
                    Place(Row%3?TC_Apart:TC_Office,X,Y+Side*(Row%4),StreetZ-.3f,Facing,.83f,.85f,.52f+.13f*(Row%5));
                    if(Row%3==0)Place(TC_TownFlat11,X,Y+Side*36.f,StreetZ-1.f,Facing,.95f,1.f,.84f);
                }
                continue;
            }
#include "BuildTsurumi.inl"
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
            const bool OpenGrade=!GradePoint && !NearPlatform && !AtStation && !Elevated && Land.crossing(Along) && !ot::rail::ground::newUsui(BranchLine,M);
            const bool NambuThroat=CorridorId==BranchKind::NambuBranch && Along>=3375.;
            if(OpenGrade && !AnzenTracks && !TsurumiGoods && !NambuThroat) {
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
            // Solid approach ramps bring a road bridge down to the ground.
            auto Approach=[&](float AtX,float AtY,float Half,float Yaw,float Deck,float Wide){
                const float C=FMath::Cos(FMath::DegreesToRadians(Yaw)),N=FMath::Sin(FMath::DegreesToRadians(Yaw));
                const float Drop=Deck+.24f,Run=Drop*10.f;
                for(int End:{-1,1}){
                    // Stepped solid fill under one inclined slab.
                    constexpr int Steps=6;
                    for(int j=0;j<Steps;++j){
                        const float Y=End*(Half+Run*(j+.5f)/Steps),Top=Deck-.75f-Drop*(j+1.f)/Steps;
                        if(Top>.1f)Place(TC_Viaduct,AtX-Y*N,AtY+Y*C,.5f*(Top-.3f),Yaw,Wide-.7f,Run/Steps+.1f,Top+.3f);
                    }
                    const float Y=End*(Half+.5f*Run);
                    const auto P=Line.point(TileStartM+AtX-Y*N,AtY+Y*C)-TileOrigin;
                    const float Turn=float((Line.point(TileStartM+AtX+1.,0.)-Line.point(TileStartM+AtX,0.)).degrees())+Yaw+90.f;
                    Slot.Instances[TC_WayRoad].Emplace(FRotator(-End*5.711f,Turn,0),
                        FVector(float(P.x),float(P.y),float(Line.height(TileStartM+AtX))+Deck-.5f*Drop+.13f)*100.f,
                        FVector(Run*1.00499f/25.56f,Wide/9.25f,1.f));
                }
            };
            if(AtGradePoint && GradePoint->above() && GradePoint->kind!=ot::rail::Grade::RailOver){
                const float Tan=FMath::Tan(FMath::DegreesToRadians(GradePoint->skew));
                const float Cos=FMath::Cos(FMath::DegreesToRadians(GradePoint->skew));
                Approach(X+float(GradePoint->m-Along)-Centre*Tan,Centre,
                    23.5f*FMath::Max(1.55f,(.5f*Span+11.15f)/(9.9f*Cos)),GradePoint->skew,
                    9.28f+(NearPlatform?1.89f:0.f),GradePoint->expressway?21.f:10.9f);
            }
            for(int Side:{-1,1}){
                if(Side*OdSide>0. && OdDepth(M)>-87.5 && OdDepth(M)<562.5){
                    const double odD=OdDepth(M);
                    const float odBase=float(OdAxis),odShift=float(OdBend(odD));
                    const float odFront=odBase+Side*odShift;
                    // Continuous pavement below ballast. Carry the apron from
                    // the JR margin through the forecourt and around the bend.
                    const float odReach=FMath::Abs(odFront)+47.f;
                    Floor(TC_Pave,Side*odReach*.5f,-.68f,odReach,1.15f,2.1f);
                    if(odD>0. && odD<355.){
                        Floor(TC_Viaduct,odBase-Side*14.f,.36f,.26f,.95f,.3f);
                        Floor(TC_Trim,odBase-Side*14.f,.92f,.19f,.11f,.28f);
                    }
                    // Beyond the throat a second row screens the empty wedge
                    // on the inside of the diverging alignment. Keep it behind
                    // the surveyed JR track envelope and clear of the gantries.
                    const float odEdge=Side>0?RightSide:LeftSide;
                    const int odBlock=int(std::abs(odD+100.)/25.);
                    if(odD>235. && odD<530. && (odFront-odEdge)*Side>39.){
                        const float odY=odEdge+Side*15.f;
                        const float odH=7.6f+3.25f*((odBlock*3)%5);
                        Place(TC_Render,X,odY,odH*.5f-.12f,0,20.f,12.f,odH);
                        Place(TC_Viaduct,X,odY,odH,0,21.f,13.f,.44f);
                        for(float z=2.55f;z<odH-1.f;z+=3.25f)
                            Place(TC_Glass,X,odY-Side*6.07f,z,0,17.8f,.17f,1.66f);
                        Place(TC_PaleBlue,X,odY-Side*6.09f,4.01f,0,19.9f,.18f,.36f);
                    }
                    // Low commercial frontage and a staggered skyline beyond
                    // the platforms. Leave increasing clearance on the curve.
                    const float odYaw=Side>0?180.f:0.f;
                    const float odOuter=odFront+Side*(odD>325. || odD<0.?49.f:33.f);
                    if(odBlock%4!=1)
                        Place(odBlock%3?TC_Apart:TC_Office,X,odOuter,-.17f,odYaw,.74f,.69f,.53f+.12f*(odBlock%5));
                    if(odBlock%2==0)
                        Place(TC_TownFlat11,X,odOuter+Side*35.f,-.37f,odYaw,1.f,.91f,.74f+.12f*(odBlock%4));
                    continue;
                }
                const float Edge=Side<0?LeftSide:RightSide;
                float Push=YardPush(M,Side)+SitePush(M,Side);
                if(BranchLine.jobanRapid()){
                    const double AtRapid=BranchLine.jobanM(M);
                    if(AtRapid>=7100. && AtRapid<9610.){
                        const double TxOffset=11.+18.*BranchLine.ramp(7900.-AtRapid,600.)-94.*BranchLine.ramp(AtRapid-8660.,950.);
                        const double TxY=2.+(BranchLine.kind()==BranchKind::JobanUp?-1.:1.)*TxOffset;
                        Push+=float(std::max(0.,Side*(TxY-Edge)+7.));
                    }
                }
                if(HazawaLine && M>HazawaM+55. && M<HazawaM+(HazawaJR?1120.:155.))
                    Push+=Side>0?29.f:10.f;
                if(NaganoLine && Side>0 && std::abs(M-NaganoOrigin-2550.)<1030.)Push+=60.f;
                if(Gotemba){
                    if((Side>0 && M>=1050. && M<3300.) || (Side>0 && M>9525. && M<10150.))Push+=53.f;
                    if(M>=59000.)Push+=Side<0?34.f+64.f*float(BranchLine.ramp(59700.-M,700.)):38.f;
                    if(M>34900. && M<35900.)Push+=22.f;
                    if((M>15400. && M<16100.) || (M>24100. && M<24800.) || (M>55100. && M<55800.))Push+=6.f;
                }
                const auto* Old=OldAt(M);
                const auto Y=[&](float Back){return Edge+Side*(Back+Push);};
                const float Facing=Side<0?180.f:0.f;
                const float HouseAngle=Facing+Rng.FRandRange(-4.f,4.f);
                // The old resort station: open grassland beyond its yard, a low town opposite.
                char Close=Old && Old->Karuizawa?(Side==-Old->West?'p':'r'):Land.side(Along,Side);
                // Keep generated towers, trees and duplicate water away
                // from the river, floodplain and the adjacent road crossing.
                if(TozaiBridge)continue;
                if(TsurumiEntry && Side<0 && Along<425.){
                    if(Strip%3!=1)Place(TC_TownFlat11,X,Y(91.f),Low,Facing,1.f,1.f,.47f+.11f*(Strip%4));
                    Place(TC_TownHomeW,X,Y(71.f),Low,Facing,1.f,1.f,1.3f);
                    if(Strip%3==1)Place(TC_TownFlat11,X,Y(134.f),Low,Facing,1.35f,1.3f,1.06f);
                }
                if(TsurumiEntry && (Side<0 || Along<525.))continue;
                if(FromTakao>58975. && FromTakao<76500.){
                    if(Strip%4==0){
                        Place(TC_Hill,X,Y(296.f),Low-6.f,Facing,1.f,1.f,1.f);
                        Slot.Instances[TC_Hill].Last().SetScale3D(FVector(2.65f,1.4f,3.4f+.7f*std::cos(M*.003)));
                    }
                    if(!Elevated && !OpenGrade && !AtStation && !AtGradePoint &&
                       FromTakao<68300. && Close!='w' && Strip%7!=0){
                        const int VineyardPlot=FMath::Max(0,int(FromTakao/25.));
                        const auto LeafNoise=[&](int n){return ot::scenery::review::detail(VineyardPlot,Side,n);};
                        const bool FullGarden=ActiveQuality.Foliage && !NearPlatform && !Banked &&
                            !Paved && !Quay && Shore==0.f && !Water;
                        if(FullGarden){
                            for(int j=0;j<3;++j){
                                const float Tuft=.72f+.47f*LeafNoise(43+j);
                                Place(j==1?TC_LeafSedge:TC_LeafGrass,X-8.f+8.f*j+.5f*(LeafNoise(55+j)-.5f),
                                    Y(4.8f+2.6f*LeafNoise(50+j)),Low+.022f,Facing+16.f*(LeafNoise(70+j)-.5f),
                                    .53f+.08f*LeafNoise(65+j),1.f,Tuft);
                            }
                            if(Strip%3!=0 && LeafNoise(89)>(ActiveQuality.Foliage==1?.75f:.39f))
                                Place(UseNewRows?TC_Grove:TC_LeafElm,X,Y(36.f+4.f*LeafNoise(90)),Low-.13f,Facing+32.f*LeafNoise(91),.78f,.78f,.84f);
                        }
                        for(int Trellis=0;Trellis<4;++Trellis){
                            const float VineY=Y(11.f+5.f*Trellis);
                            // Use the full vines on the near row only. Keep the cheaper distant canopy.
                            if(UseNewRows && FullGarden && Trellis==0 && (ActiveQuality.Foliage>1 || Strip%2==0)){
                                for(int j=0;j<4;++j)
                                    Place(TC_VineRow,X+6.25f*j-9.375f,VineY,Low-.14f,Facing+(j%2?180.f:0.f),
                                          .965f,.94f+.05f*LeafNoise(10+j),.92f+.08f*LeafNoise(16+j));
                                continue;
                            }
                            Floor(TC_Inox,VineY,1.74f,.074f,.07f,.08f);
                            for(int Vine=0;Vine<4;++Vine){
                                const float VineX=X+6.25f*Vine-9.375f;
                                Place(TC_Viaduct,VineX,VineY,.78f,0,.092f,.092f,2.04f);
                                Place(TC_LeafBush,VineX,VineY,1.49f,Facing,1.21f,.81f,
                                    FullGarden?.32f+.12f*LeafNoise(100+4*Trellis+Vine):.37f);
                            }
                        }
                        if(Strip%3==0){
                            if(UseNewRows && FullGarden && LeafNoise(27)>.42f)Place(TC_VillageHouse,X,Y(47.f),Low-.18f,Facing);
                            else Place(TC_TownHomeW,X,Y(47.f),Low,Facing);
                        }
                        continue;
                    }
                }
                if(FromTakao>=28250. && FromTakao<29150. && !AtStation){
                    const float BankRise=KatsuraSpan?0.f:Low;
                    if(Strip%2==0){
                        Place(TC_Hill,X,Y(90.f),BankRise-7.f,Facing,1.f,1.f,1.f);
                        Slot.Instances[TC_Hill].Last().SetScale3D(FVector(1.3f,.84f,2.6f));
                    }
                    if(KatsuraSpan){
                        Floor(TC_Ground,Side*142.f,-21.f,129.f,37.f,5.f);
                        Floor(TC_Ground,Side*245.f,-16.f,93.f,37.f,6.f);
                    }
                    for(int Stand=0;Stand<6;++Stand)
                        Place(TC_LeafOak,X-11.f+Stand*4.f,Y((KatsuraSpan?83.f:12.f)+4.f*(Stand%3)),
                            BankRise-(KatsuraSpan?3.f:0.f),Facing,1.5f,1.4f,1.6f);
                    continue;
                }
                if(FromTakao>1300. && FromTakao<62500. && !AtStation){
                    const bool TakaoRidge=FromTakao<8400. || (FromTakao>36300. && FromTakao<53600.);
                    if(Strip%2==0)Place(TC_Hill,X,Y(TakaoRidge?72.f:119.f),Low-3.f,Facing,1.17f,.88f,TakaoRidge?2.9f:1.8f);

                    if(TakaoRidge && !Elevated && !OpenGrade){
                        const int GrovePlot=FMath::Max(0,int(FromTakao/25.));
                        const auto RidgeNoise=[&](int n){return ot::scenery::review::detail(GrovePlot,Side,n);};
                        for(int j=0;j<3;++j){
                            const float Offset=-8.f+8.25f*j+1.4f*(RidgeNoise(j)-.5f);
                            const float Radius=.84f+.16f*RidgeNoise(10+j);
                            Place(RidgeNoise(20+j)>.71f?TC_LeafElm:TC_LeafOak,X+Offset,
                                Y(9.4f+3.5f*RidgeNoise(30+j)),Low,Facing+360.f*RidgeNoise(40+j),
                                Radius,Radius,.97f+.48f*RidgeNoise(50+j));
                        }
                        if(ActiveQuality.Foliage && !NearPlatform && !Paved && !Water && !Quay &&
                           !Banked && !AtGradePoint && Close!='w'){
                            Place(TC_LeafBush,X-4.f,Y(7.2f),Low-.07f,Facing,.83f,.84f,.67f+.37f*RidgeNoise(60));
                            if(RidgeNoise(61)>(ActiveQuality.Foliage==1?.77f:.38f))Place(UseNewRows?TC_Grove:TC_LeafElm,X+3.f,Y(18.f+5.f*RidgeNoise(62)),
                                Low-.13f,Facing+46.f*RidgeNoise(63),.91f,.91f,1.04f);
                        }
                        Close='g';
                    }
                }
                const bool Sakawa=Gotemba && M>=16300. && M<29200.;
                const bool FujiFields=Gotemba && Side>0 && !AtStation &&
                    ((M>=29300. && M<34200.) || (M>36500. && M<40200.) ||
                     (M>41000. && M<44400.) || (M>46100. && M<49700.));
                if(FujiFields && Close!='w' && !Water){
                    if(Strip%5==1)Place(TC_LeafBush,X,Y(8.f),Low,Facing,1.f,1.f,.7f);
                    for(int Row=0;Row<4;++Row)Place(TC_WayLawn,X,Y(15.f+Row*14.f),Low-.13f,Facing,1.f,.53f,1.f);
                    if(Strip==4 || Strip==15)Place(TC_TownHomeW,X,Y(71.f),Low,Facing,.8f,.8f,.68f);
                    continue;
                }
                if(Sakawa && !Water){
                    if(!NearPlatform && Close!='w'){
                        Close='g';
                        const float Rock=FMath::Clamp(float(BranchLine.relief(M,Side))*.22f,1.2f,8.f);
                        if(Rock>2.f){
                            Place(TC_Viaduct,X,Y(5.f),Low+Rock*.5f-.2f,Facing,25.5f,.62f,Rock+.35f);
                            for(float Shift:{-9.f,-3.f,3.f,9.f})
                                Place(TC_LeafBush,X+Shift,Y(5.62f),Low+Rock-.45f,Facing,1.45f,1.16f,1.2f);
                        }
                        if(M>24700. && M<29000. && Side<0)Place(TC_LeafOak,X,Y(9.f),Low,Facing,1.19f,1.f,1.3f);
                    }
                    if(Strip%2==0){
                        Place(TC_Hill,X,Y(62.f),Low-2.f,Facing,.91f,.76f,2.3f);
                        Slot.Instances[TC_Hill].Last().SetScale3D(FVector(.93f,.79f,2.2f+.54f*std::sin(M*.006)));
                    }
                }
                // Nihongi: the chemical works beside the station, no office blocks.
                const bool WorksDistrict=BranchLine.refugeStop()>0. && std::abs(M-BranchLine.refugeStop())<1100.;
                if(Close=='c' && WorksDistrict)Close='i';
                const char Farther=Old && Old->Karuizawa?'.':Land.side(Along,Side,true);
                const float Elevation=float(BranchLine.relief(M,Side));
                const bool Wood=Close=='g' || (Close=='.' && (Mountain || Elevation>17.f));
                const bool Fields=Close=='f' || (LocalField && !NearPlatform && !Wood && Close=='.' && !Downtown);
                const bool Workshop=Close=='i' || (Wharf && Side>0 && Close!='w');
                const bool Apart=!Old && !WorksDistrict && (Close=='c' || Downtown || (Negishi && Close=='r' && Strip%3==1));
                const bool Homes=(Old && (Close=='r' || Close=='c')) || !Wood && !Workshop && !Fields && (Close=='r' || (AtStation && Close=='.'));
                const int Plot=FMath::Max(0,int(M/25.));
                const auto Vary=[&](int Salt){return float((Plot*7919+Salt*104729+(Side>0?3571:0))%997)/997.f;};
                if(Quay && Side<0){
                    Place(TC_TamaWater,X,Edge-.4f-460.f,-.17f,0,.58f,1.f,1.f);
                    continue;
                }
                if(!Elevated && !OpenGrade){
                    // Beside the ballast comes a walkway of fine stone. In towns it
                    // reaches the fence, in the country grass takes over after it.
                    const bool Built=AtStation || NearPlatform || Homes || Apart || Workshop;
                    const float Walk=Built?2.62f:1.02f+.24f*Vary(151);
                    // The sloped Gotemba scenery needs a chord-following walkway.
                    // Horizontal half strips form stair-step seams on grades.
                    if(Gotemba)Floor(TC_Gravel,Y(.5f*Walk-.06f),-.035f,Walk+.12f,.1f,.24f);
                    else for(float Dx:{-6.25f,6.25f})Place(TC_Gravel,X+Dx,Y(.5f*Walk-.06f),-.035f,0,12.62f,Walk+.12f,.1f);
                    if(!Built)for(int j=0;j<4;++j)Place(TC_WayVerge,X-12.5f+6.25f*j,Y(1.86f),0.f,Facing,1.035f,.63f,1.f);
                    if(!Old && !Negishi && !(PassM(M)>128500. && PassM(M)<144500.) && Close!='w'){
                        // Outside the fence: a lane by the houses, whole yards of
                        // concrete by shops and works.
                        if(Homes)Place(TC_Pave,X,Y(4.75f),Low+.0f,0,25.3f,4.1f,.12f);
                        else if(Apart || Workshop)Place(TC_Pave,X,Y(17.f),Low+.0f,0,25.3f,28.8f,.12f);
                    }
                    if(AtStation || Homes || Apart || Workshop){
                        for(float Dx:{-6.25f,6.25f})Place(TC_Fence,X+Dx,Y(2.3f),0,Facing,1.081f,1.f,1.f);
                    }else{
                        Place(TC_LeafGrass,X-5.8f,Y(2.22f),-.16f,Facing,1.23f,1.26f,1.f);
                        if(Strip%2)Place(TC_LeafSedge,X+5.81f,Y(3.03f),-.19f,Facing);
                    }
                    // Uneven growth hides the straight seam between the verge and
                    // the flat land. Strip arithmetic leaves the shared random
                    // sequence, hence every existing building, where it was.
                    if(!AtStation && !NearPlatform && Close!='w'){
                        const bool Tame=Homes || Apart || Workshop;
                        for(int n=0;n<(Tame?1:3);++n){
                            const float Size=.74f+.62f*Vary(n+11);
                            Place((Plot+n)%3?TC_LeafGrass:TC_LeafSedge,X-8.2f+7.9f*n+2.8f*(Vary(n)-.5f),
                                  Y(Tame?1.72f:3.35f+1.05f*n+.85f*Vary(n+5)),-.2f,
                                  Facing+34.f*(Vary(n+23)-.5f),1.04f*Size,1.1f,Size);
                        }
                    }
                    // Signal cable trough with lid joints, and a relay case at intervals.
                    if(Side<0 && !NearPlatform && !AtStation){
                        Place(TC_Viaduct,X,Y(.47f),-.215f,0,25.6f,.31f,.15f);
                        for(int j=0;j<5;++j)Place(TC_Viaduct,X-10.2f+5.1f*j,Y(.47f),-.133f,0,.055f,.335f,.026f);
                    }
                    if(!NearPlatform && !AtStation && Plot%14==(Side<0?5:11)){
                        Place(TC_Viaduct,X+2.1f,Y(1.05f),-.18f,0,1.16f,.72f,.2f);
                        Place(TC_Viaduct,X+2.1f,Y(1.05f),.47f,0,.94f,.5f,1.13f);
                        Place(TC_Viaduct,X+2.1f,Y(1.05f),1.055f,0,1.05f,.61f,.05f);
                    }
                }
                float Beside=0.f,BesideEnd=0.f;
                const bool NgDeck=NaganoLine && Side<0 && M-NaganoOrigin>=850. && M-NaganoOrigin<3675.;
                const bool RapidPair=BranchLine.jobanRapid() && BranchLine.jobanM(M)>=5600. && BranchLine.jobanM(M)<16500.;
                // Decorative scenery is not the driven network. Preserve old
                // suppression except on the scoped visual review corridors,
                // and only accept an existing independent, clear deck request.
                const bool VisualScope=ot::game::expansion::keihin(CorridorId) || CorridorId==BranchKind::TokaidoKansai;
                const bool WideOwn=BranchLine.quad(M)>0.;
                const bool HasDecor=!RapidPair && !Old && (!WideOwn || VisualScope) &&
                    ot::rail::besideDeck(BranchLine.info->key,Along,Side,Beside);
                const auto Detail=[&](int Channel){
                    return (VisualScope || CorridorId==BranchKind::SagamiLine) && !Old
                        ? ot::scenery::review::detail(Plot,Side,Channel) : Vary(Channel);
                };
                if(NgDeck || ot::scenery::review::showDeck(VisualScope,WideOwn,HasDecor,Side*Beside>=Side*Edge+6.f)){
                    // Share endpoints even across 500 m tile boundaries.
                    // Preserve the dedicated Nagano alignment outside the survey.
                    const float Fallback=NgDeck?-36.f:Beside;
                    const double AddedEdge=Edge-BranchLine.edge(M,Side>0);
                    const auto YDeck=[&](double At){
                        return ot::rail::wayside::deckY(BranchLine.info->key,BranchLine.local(At),Side,Fallback,BranchLine.edge(At,Side>0)+AddedEdge);
                    };
                    Beside=YDeck(A);
                    BesideEnd=YDeck(B);
                    if(Johoku){
                        // Nagoya Second Ring Expressway, a little above the rails.
                        Chord(TC_TownHighway,A,B,Beside,BesideEnd,25.,.1,Low,false,false,(1.4f-Low)/9.6f);
                        Push=FMath::Clamp(Side*(Beside-Edge)+11.5f,0.f,62.f);
                    }else{
                    const double ZA=NgDeck?11.38:ot::rail::wayside::deckZ(Land,BranchLine.local(A));
                    const double ZB=NgDeck?11.38:ot::rail::wayside::deckZ(Land,BranchLine.local(B));
                    Chord(TC_TokyoDeck,A,B,Beside,BesideEnd,25.,.172,float(ZA),false,false,1.f,ZB-ZA);
                    if(!Water && !AtGradePoint){
                        const float Deck=float(.5*(ZA+ZB+Line.height(A)+Line.height(B))-Line.height(M));
                        Place(TC_TokyoPier,X,.5f*(Beside+BesideEnd),Deck,0,1.f,1.f,(Deck-Low)/7.6f);
                    }
                    Push=FMath::Clamp(Side*(Beside-Edge)+2.f,0.f,62.f);
                    }
                }
                if(Negishi || Water || OpenGrade || AtGradePoint || (Elevated && Dug<7.f) || Banked || ot::rail::underRamp(BranchLine.info->key,Along,Side) ||
                   (GradePoint && GradePoint->above() && FMath::Abs(float(Along-GradePoint->m))<32.f) ||
                   (HallAt>0. && std::abs(M-HallAt)<48.))continue;
                const float Room=Side>0 && Shore>0.f?Shore:1000.f;
                if(Close=='w' && Shore>0.f && Side>0){
                    // The lake itself is already there.
                }else if(Close=='w') {
                    Place(TC_TamaWater,X,Y(48.f),Low+.092f,0,.58f,.085f,1.f);
                    Place(TC_LeafSedge,X,Y(6.03f),Low,0,2.7f,1.6f,1.42f);
                }else if(Pass && Wood){
                    PassWood(X,M,A,B,Side,Edge,Low,Gorge?0.f:Elevation,Facing,Vary);
                }else if(Wood || Close=='p'){
                    for(int n=0;n<(Wood?4:2);++n){
                        const float H=Rng.FRandRange(.79f,Wood?1.64f:1.05f);
                        Place((n+Strip)%3?TC_LeafOak:TC_LeafElm,X-9.36f+6.29f*n+Rng.FRandRange(-2.1f,2.1f),
                              Y(Rng.FRandRange(6.14f,16.53f)),Low-.06f,Rng.FRandRange(0.f,360.f),H*(.81f+.38f*Vary(n+104)),H*(.82f+.33f*Vary(n+112)),H+.13f);
                    }
                    Place(TC_LeafBush,X,Y(4.72f),Low+.02f,Facing,1.89f,1.16f,1.11f);
                }else if(Fields && !Workshop){
                    Place(TC_WayLawn,X,Y(23.3f),Low+.055f,Facing,1.06f,1.61f,1.f);
                    if(Strip%4==0) {
                        Place(TC_LeafSedge,X,Y(4.91f),Low,Facing,1.35f,1.14f,1.21f);
                        Place(TC_Viaduct,X,Y(24.63f),Low+.16f,0,.22f,39.46f,.273f);
                    }
                    if(Strip%5==2 && !Elevated)Place(TC_Pole,X+6.32f,Y(7.46f),0,Facing);
                    // Field margins, a farmhouse in its grove, and a broken
                    // tree line so that the plain ends in something.
                    for(int n=0;n<3;++n)Place((Plot+n)%4?TC_LeafGrass:TC_LeafSedge,X-8.3f+8.2f*n+2.f*(Vary(n+61)-.5f),
                        Y(6.2f+13.5f*Vary(n+64)),Low-.12f,Facing+50.f*(Vary(n+67)-.5f),1.12f,1.5f,.62f+.4f*Vary(n+70));
                    if(Plot%9==(Side<0?3:7)){
                        Place(TC_HomeA+int(2.99f*Vary(81)),X,Y(49.f+9.f*Vary(82)),Low,Facing+24.f*(Vary(83)-.5f),1.05f,1.02f,1.f);
                        for(int n:{-1,1})Place(TC_LeafOak,X+10.4f*n,Y(56.f+5.f*Vary(n+85)),Low-.06f,300.f*Vary(n+88),.95f,.95f,1.03f);
                        Place(TC_LeafBush,X-3.f,Y(43.6f),Low,Facing,1.5f,.8f,.8f);
                    }
                    for(int n=0;n<3;++n)if(Room>118.f && Vary(n+91)>.44f){
                        const float Size=.86f+.62f*Vary(n+94);
                        Place((Plot+n)%3?TC_LeafOak:TC_LeafElm,X-8.4f+8.3f*n+3.f*Vary(n+97),
                            Y(76.f+15.f*Vary(n+100)),Low-.1f,360.f*Vary(n+103),Size,Size,Size+.1f);
                    }
                }else if(Workshop){
                    if(Strip%2==0){
                        // Re-use the existing generic industrial building in a
                        // subset of already allocated fictional scenery plots.
                        // Smaller scale preserves the prior approximate envelope.
                        const bool Plant=ot::scenery::review::usePlant(CorridorId==BranchKind::TokaidoKansai,Vary(162));
                        if(Plant)Place(TC_TownWorks,X,Y(22.3f),Low+.091f,Facing,.72f,.79f,.71f);
                        else Place(TC_Shed,X,Y(22.3f),Low+.091f,Facing,1.44f,1.61f,1.58f);
                    }
                    Place(TC_Viaduct,X,Y(6.75f),Low+1.14f,0,25.97f,.19f,2.35f);
                    if(Strip%5==3){
                        Place(TC_Pole,X,Y(9.77f),Low,0,1.09f,1.09f,1.89f);
                        // Opt-in fictional industrial scenery vignette.
                        // An existing visual plot is re-used; this is neither
                        // a connected track nor a named real railway.
                        const bool Fictional=ot::scenery::backdrop::eligible(
                            FParse::Param(FCommandLine::Get(),TEXT("OTFictionalRailBackdrop")),
                            CorridorId==BranchKind::SagamiLine,
                            !HasDecor && !NgDeck,!NearPlatform && !AtStation && !Elevated && !Banked,
                            Room>100.f && std::abs(Line.height(B)-Line.height(A))<.3,
                            BranchLine.lane(M,Side>0,0)<=0.,Vary(164));
                        if(Fictional){
                            const float Yd=Y(42.89f), Z=Low+6.44f;
                            Chord(TC_TokyoDeck,A,B,Yd,Yd,25.,.02,Z,false,false,.65f);
                            Place(TC_TokyoPier,X,Yd,Z,0,1.f,1.f,.65f);
                        }else Place(TC_Shed,X,Y(42.89f),Low,Facing+88.f,2.04f,1.21f,2.08f);
                    }
                }else if(Apart || Homes){
                    if(!NearPlatform && (Strip%3!=0 || Apart))Place(TC_Margin,X,Y(5.9f),Low+.19f,Facing);
                    const float Back=NearPlatform?32.f:18.f;
                    // Keep the same instance budget and RNG stream. Vary the setback
                    // and footprint independently of the roof height.
                    if(Apart)Place(Vary(126)>.38f?TC_Office:TC_Apart,X+1.6f*(Vary(167)-.5f),Y(Back+2.1f+4.4f*Vary(111)),Low,HouseAngle,
                        Rng.FRandRange(.86f,1.27f),.89f+.3f*Detail(188),Rng.FRandRange(.72f,Downtown?2.66f:1.43f)*
                            ot::scenery::review::roofFactor(CorridorId==BranchKind::TokaidoKansai,Detail(163)));
                    else for(int n:{-1,1}) {
                        const float H=Rng.FRandRange(.83f,1.076f);
                        Place(TC_HomeA+Rng.RandRange(0,2),X+5.95f*n,Y(Back+Rng.FRandRange(-2.f,2.8f)),Low,HouseAngle+(Detail(189+n)-.5f)*6.f,H,.83f+.26f*Detail(124+n),H);
                    }
                    if(Strip%3==1){
                        const float CrownScale=.59f+.38f*Detail(120);
                        Place(Detail(165)>.46f?TC_LeafElm:TC_LeafOak,X-6.83f+2.6f*(Vary(121)-.5f),Y(11.21f),Low,
                              Facing+360.f*Detail(150),CrownScale,.66f+.22f*Detail(140),.70f+.42f*Detail(162));
                    }
                    // A town has depth: hedges at the plots, a second and a
                    // third row behind, garden trees between them. Positions
                    // come from Vary, so the shared sequence is untouched.
                    if(!NearPlatform && !Apart){
                        for(int n:{-1,1})if(Vary(n+61)>.38f)
                            Place(TC_LeafBush,X+6.1f*n,Y(9.1f+.7f*Vary(n+71)),Low-.12f,Facing,.84f,.52f,.46f+.21f*Detail(n+75));
                        if(Vary(41)>.52f)Place(TC_LeafOak,X+5.f*(Vary(42)-.5f),Y(24.6f+1.8f*Vary(43)),Low-.05f,360.f*Detail(44),.55f+.2f*Detail(45),.55f+.2f*Detail(45),.58f+.24f*Detail(46));
                    }
                    if(Close=='r' || Close=='.'){
                        for(int Row=0;Row<(Room<80.f?1:2);++Row)for(int n:{-1,1}){
                            const int Seed=80+7*Row+n;
                            if(Vary(Seed)<.17f)continue;
                            const float Size=.86f+.2f*Detail(Seed+20);
                            Place(TC_HomeA+int(2.99f*Detail(Seed+30)),X+6.05f*n+1.4f*(Vary(Seed+40)-.5f),
                                Y(Back+14.6f+13.9f*Row+1.9f*Vary(Seed+50)),Low,
                                Facing+(Row%2?180.f:0.f)+7.f*(Detail(Seed+60)-.5f),Size,.98f,Size);
                        }
                        if(Strip%3==0)Place(TC_Pole,X-11.2f,Y(8.05f),Low,Facing,.9f,.9f,.96f);
                    }
                }
                if(!Sakawa && !FujiFields && !Old && Room>100.f && Strip%2==0 && (Farther=='r' || Farther=='c' || Downtown)){
                    const float Floors=Rng.FRandRange(.86f,Downtown?2.11f:1.34f);
                    if(WorksDistrict)Place(TC_Shed,X,Y(59.f),Low,Facing,1.86f,1.32f,1.12f);
                    else if(Downtown)Place(TC_TamaBlock,X,Y(68.f),Low,Facing,1.19f,1.15f,Floors);
                    else if(Farther=='c')Place(TC_Office,X,Y(62.f),Low,Facing,1.39f,1.01f,Floors);
                    else Place(TC_TamaRow,X,Y(54.4f),Low,Facing,1.17f,1.f,Floors);
                }
                if(!Gorge && !TozaiEast && Room>260.f && (Wood || Farther=='g' || Elevation>6.f) && Strip%3==1){
                    Place(TC_Hill,X,Y(101.f),Low-.86f,Facing,1.08f,1.19f,1.f);
                    if(Pass)Ridge(1.5f+.9f*Vary(140));
                    if(Elevation>15.f || Pass)Place(TC_Hill,X+18.f,Y(183.f),Low-1.57f,Facing,1.66f,1.76f,1.f);
                    if(Pass)Ridge(3.1f+1.7f*Vary(141));
                }
            }
        }
