        const auto& BranchLine=Line.Branch;
        using BranchKind=ot::rail::BranchRoute;
        const bool Gotemba=BranchLine.kind()==BranchKind::Gotemba;
        const bool Negishi=BranchLine.kind()==BranchKind::Negishi;
        const bool Airport=BranchLine.kind()==BranchKind::Airport;
        const bool Uno=ot::game::expansion::uno(BranchLine.kind()),UnoUp=BranchLine.kind()==BranchKind::UnoUp;
        const bool Abiko=BranchLine.kind()==BranchKind::Abiko;
        const bool Wired=!ot::game::expansion::johoku(BranchLine.kind());
        const auto Within=[&](double M){return M>=TileStartM && M<TileStartM+500.;};
        const auto OffsetX=[&](double M){return float(M-TileStartM);};
        const double LastRail=Uno && !UnoUp?BranchLine.mark(BranchLine.info->count-1)+8.5:1.e10;
        // The buffers at Uno stand behind the longest train of the other direction.
        const double FirstRail=UnoUp?BranchLine.mark(0)-20.*BranchLine.cars()-8.5:-1.e10;
        if(Airport && TileStartM>=Line.Gates.airport.mark+500.) {
            // The airport buffers terminate both running roads underground.
        } else {
#include "BuildUsuiStations.inl"
        // Generate entry and exit turnout tracks from the very same offsets
        // used by vehicle poses. No long parallel road on a single line.
        for(int Segment=0;Segment<40;++Segment){
            const double A=std::max(TileStartM+12.5*Segment,FirstRail),B=std::min(TileStartM+12.5*(Segment+1),LastRail);
            if(B<=A)break;
            const double M=.5*(A+B);
            const auto RunRail=[&](auto Lateral){
                const double V=Lateral(A),C=Lateral(M),W=Lateral(B);
                Chord(TC_WayTrack,A,M,V,C,6.25,.058);
                Chord(TC_WayTrack,M,B,C,W,6.25,.058);
                if(Wired)Chord(TC_WayWire,A,B,V,W,12.5,.025);
            };
            RunRail([](double){return 0.;});
            const double Far=BranchLine.opposite(M);
            if(Far>0. || BranchLine.opposite(A)>0. || BranchLine.opposite(B)>0.)
                RunRail([&](double m){return BranchLine.opposite(m);});
            for(int Inner=1;Inner<=2;++Inner)
                if(BranchLine.hasSiding(M,Inner) || BranchLine.hasSiding(A,Inner) || BranchLine.hasSiding(B,Inner))
                    RunRail([&](double m){return BranchLine.siding(m,Inner);});
            if(Wired && !Line.regionalCovered(A) && Segment%4==1 && !OldAt(A)){
                const double LeftSide=BranchLine.edge(A,false)-1.32;
                const double RightSide=BranchLine.edge(A,true)+1.32;
                if(RightSide-LeftSide<7.12)Place(TC_WayMast,OffsetX(A),0.f,0.f,(Segment%8==1)?180.f:0.f);
                else {
                    const float Stretch=float((RightSide-LeftSide)/10.652);
                    Place(Negishi && ot::rail::town::within(ot::rail::town::Blue,BranchLine.local(A))?TC_TownBlueGantry:TC_Gantry,
                          OffsetX(A),float(LeftSide)+3.326f*Stretch,0,0,1.f,Stretch,1.f);
                }
            }
        }
        BranchLine.tunnels([&](const ot::rail::RegionBore& TunnelPiece){
            if(!TunnelPiece.overlaps(TileStartM,TileStartM+500.))return;
            const double Mid=(TunnelPiece.start+TunnelPiece.end)*.5;
            // Near stations the island or a flaring second track can be
            // wider than a two-road bore. Form a covered box around the
            // measured platform envelope instead of intersecting the rails.
            bool Wide=false;
            for(double CheckM=TunnelPiece.start;CheckM<TunnelPiece.end+10.;CheckM+=10.){
                const double At=std::min(CheckM,TunnelPiece.end);
                if(BranchLine.opposite(At)>4.18 || BranchLine.edge(At,false)<-3.){Wide=true;break;}
            }
            if(Wide) {
                for(int j=0;j<40;++j){
                    const double A=std::max(TunnelPiece.start,TileStartM+12.5*j);
                    const double B=std::min(TunnelPiece.end,TileStartM+12.5*(j+1));
                    if(B-A<.001)continue;
                    const double M=(A+B)*.5;
                    const float X=OffsetX(M),Length=float(B-A)+.62f;
                    const float L=float(std::min(BranchLine.edge(A,false),BranchLine.edge(B,false)))-1.13f;
                    const float R=float(std::max(BranchLine.edge(A,true),BranchLine.edge(B,true)))+1.13f;
                    Place(TC_Viaduct,X,(L+R)*.5f,8.04f,0,Length,R-L+1.73f,.77f);
                    for(float Face:{L,R}){
                        Place(TC_Viaduct,X,Face,3.94f,0,Length,.67f,8.5f);
                        Place(TC_Viaduct,X,Face,6.88f,0,Length,1.12f,.5f);
                    }
                    // Close the step to the next length where the box widens,
                    // or daylight shows between the two walls.
                    if(B<TunnelPiece.end-.01){
                        const double C=std::min(TunnelPiece.end,B+12.5);
                        const float NextL=float(std::min(BranchLine.edge(B,false),BranchLine.edge(C,false)))-1.13f;
                        const float NextR=float(std::max(BranchLine.edge(B,true),BranchLine.edge(C,true)))+1.13f;
                        for(const auto& Step:{std::make_pair(L,NextL),std::make_pair(R,NextR)}){
                            const float Gap=FMath::Abs(Step.first-Step.second);
                            if(Gap>.3f)Place(TC_Viaduct,OffsetX(B),(Step.first+Step.second)*.5f,3.94f,0,.5f,Gap+.6f,8.5f);
                        }
                    }
                    // Concrete under the ballast; there is no lawn down here.
                    const auto FloorA=Line.point(A,.5*(L+R)),FloorB=Line.point(B,.5*(L+R)),Axis=FloorB-FloorA;
                    const auto FloorMid=(FloorA+FloorB)*.5-TileOrigin;
                    const double Rise=Line.height(B)-Line.height(A);
                    Slot.Instances[TC_Viaduct].Emplace(FRotator(float(std::atan2(Rise,Axis.length())/ot::rail::Rad),float(Axis.degrees()),0),
                        FVector(float(FloorMid.x),float(FloorMid.y),float(.5*(Line.height(A)+Line.height(B)))-.155f)*100.f,
                        FVector(float(std::hypot(Axis.length(),Rise))+.3f,R-L,.15f));
                }
                // The mouth sits at the end of a cutting: retaining walls that
                // grow towards it, wing walls, and a wooded bank behind.
                for(int FaceIndex=0;FaceIndex<2;++FaceIndex){
                    const double PortalM=FaceIndex?TunnelPiece.end:TunnelPiece.start;
                    const double Out=FaceIndex?1.:-1.;
                    if(Line.regionalCovered(PortalM+Out))continue;
                    const auto Reach=[&](double At,float Side){
                        return Side<0.f?float(BranchLine.edge(At,false))-1.75f:float(BranchLine.edge(At,true))+1.75f;
                    };
                    for(int n=0;n<7;++n){
                        const double At=PortalM+Out*(5.+10.*n);
                        if(!Within(At) || !BranchLine.at(At) || Line.regionalCovered(At))continue;
                        const float High=6.9f-.93f*n;
                        for(float Side:{-1.f,1.f}){
                            const float Y=Reach(At,Side);
                            Place(TC_Viaduct,OffsetX(At),Y,.5f*High-.35f,0,10.15f,.46f,High+.7f);
                            Place(TC_Viaduct,OffsetX(At),Y,High+.07f,0,10.18f,.64f,.16f);
                        }
                    }
                    if(!Within(PortalM))continue;
                    const float X=OffsetX(PortalM);
                    for(float Side:{-1.f,1.f}){
                        const float Y=Reach(PortalM,Side);
                        Place(TC_Viaduct,X-float(Out)*.4f,Y+Side*7.2f,3.4f,0,.8f,15.4f,8.2f);
                        for(int n=0;n<3;++n){
                            // The ridge is 148 by 82 m: keep its foot off the track and behind the face.
                            Place(TC_Hill,X-float(Out)*(30.f+17.f*n),Y+Side*(33.f+8.f*n),-1.3f,Side>0?0.f:180.f,.36f,.70f,1.35f);
                            Place(n==1?TC_LeafElm:TC_LeafOak,X-float(Out)*(5.2f+Rng.FRandRange(-1.5f,2.5f)),Y+Side*(4.6f+4.3f*n),
                                Rng.FRandRange(.6f,2.2f),Rng.FRandRange(0.f,360.f),.93f,.95f,1.f);
                        }
                    }
                }
                return;
            }
            const bool Paired=BranchLine.opposite(Mid)>1.95;
            const int Lining=Paired?TC_Bore:TC_WayShaft;
            const double CentreY=Paired?2.:0.;
            const int Portal=Paired?TC_Portal:Gotemba?TC_WayBrick:TC_WayStone;
            for(int FaceIndex=0;FaceIndex<2;++FaceIndex){
                const double PortalM=FaceIndex?TunnelPiece.end:TunnelPiece.start;
                if((FaceIndex && PortalM>TileStartM+500.) || (!FaceIndex && PortalM<TileStartM))continue;
                if(Line.regionalCovered(PortalM+(FaceIndex?1.:-1.)))continue; // the next bore carries on
                const float X=OffsetX(PortalM);
                Place(Portal,X,float(CentreY),0.f,FaceIndex?180.f:0.f);
                for(float Side:{-1.f,1.f}){
                    const float BaseY=float(CentreY)+Side*(Paired?6.13f:4.1f);
                    Place(TC_WayWing,X,BaseY,0.f,FaceIndex?180.f:0.f,1.f,FaceIndex?-Side:Side,1.f);
                    for(int n=0;n<3;++n){
                        // The ridge stays behind the portal face. On a curved
                        // approach a longer one would lie across the rails.
                        Place(TC_Hill,X+(FaceIndex?-1.f:1.f)*(36.f+18.2f*n),BaseY+Side*(32.f+n*9.74f),-1.52f,Side>0?0.f:180.f,.47f,.85f,1.4f);
                        // Crowns start clear of the mouth, behind the wing walls.
                        Place(n==1?TC_LeafElm:TC_LeafOak,X+(FaceIndex?-1.f:1.f)*(5.5f+Rng.FRandRange(-2.f,2.f)),BaseY+Side*(6.2f+3.1f*n),
                            Rng.FRandRange(.3f,2.03f),Rng.FRandRange(0.f,360.f),.96f,.98f,1.02f);
                    }
                }
            }
            for(int j=0;j<40;++j){
                const double A=std::max(TunnelPiece.start,TileStartM+12.5*j);
                const double B=std::min(TunnelPiece.end,TileStartM+12.5*(j+1));
                if(B>A+.001)Chord(Lining,A,B,CentreY,CentreY,Paired?25.:12.5,.132);
            }
        });
        const auto& Stops=Sim.service().calls;
        for(size_t i=0;i<Stops.size();++i){
            const double At=Path.cumulativeM[size_t(Stops[i].vertex)];
            if(!BranchLine.at(At))continue;
            for(int Approach=0;Approach<2;++Approach){
                if(!i && Approach)continue;
                const double M=At+(Approach?-390.:36.);
                if(!Within(M) || M>LastRail || M<FirstRail || Line.Gates.airportBore(M))continue;
                const bool Under=Line.regionalCovered(M);
                Place(TC_Signal,OffsetX(M),Under?-2.04f:-2.33f,0,0,1,1,Under?.73f:1.f);
                Slot.Heads.Add(FTileSlot::FHead{Slot.Instances[TC_Signal].Last(),M,false,int(i),bool(Approach)});
            }
        }
#include "BuildBranchStations.inl"
#include "BuildBranchLand.inl"
        }
