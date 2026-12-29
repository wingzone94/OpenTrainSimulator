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
        // Nagano depot, right of the outbound line. Both services share the same datum.
        const bool NaganoLine=BranchLine.kind()==BranchKind::Myoko || BranchLine.kind()==BranchKind::Shinetsu;
        const double NaganoOrigin=BranchLine.info->offset()+217200.-ot::game::expansion::fromUeno(BranchLine.kind(),0.);
        if(NaganoLine && TileStartM+500.>NaganoOrigin+1550. && TileStartM<NaganoOrigin+3550.){
            const auto ReachNG=[&](double At){
                return std::clamp((1000.-std::abs(At-NaganoOrigin-2550.))*.12,0.,51.);
            };
            const auto BaseNG=[&](double At){return BranchLine.edge(At,true)-2.;};
            for(int n=0;n<40;++n){
                const double A=TileStartM+n*12.5,B=A+12.5,M=A+6.25;
                const double U=ReachNG(A),V=ReachNG(B);
                if(U+V<=0.)continue;
                const float Y=float(BaseNG(M)),W=float(ReachNG(M));
                Place(TC_Gravel,OffsetX(M),Y+W*.5f+1.5f,-.16f,0,12.9f,W+3.4f,.2f);
                for(int k=0;k<10;++k){
                    const double Outer=6.+5.*k,Inner=k?Outer-5.:0.;
                    if(std::max(U,V)<=Inner)break;
                    const double L=BaseNG(A)+std::clamp(U,Inner,Outer),R=BaseNG(B)+std::clamp(V,Inner,Outer);
                    Chord(TC_WayTrack,A,B,L,R,6.25,.05);
                    if(k<8)Chord(TC_WayWire,A,B,L,R,12.5,.025);
                }
                if(n%4==0 && W>=46.f)Place(TC_Gantry,OffsetX(A),Y+15.43f,0,0,1.f,4.23f,1.f);
            }
            // Inspection halls, clerestories and workshop windows.
            for(int n=0;n<7;++n){
                const double M=NaganoOrigin+2040.+n*50.;
                if(!Within(M))continue;
                const float X=OffsetX(M),Y=float(BaseNG(M))+41.f;
                Place(TC_Render,X,Y,4.4f,0,50.f,25.f,8.8f);
                Place(TC_Glass,X,Y-12.55f,6.f,0,48.f,.12f,2.f);
                Place(TC_Viaduct,X,Y,8.9f,0,50.f,26.f,.3f);
                for(int j=-1;j<=1;++j)Place(TC_PaleBlue,X,Y+j*8.f,9.5f,0,49.f,4.f,1.f);
            }
            // Stationary stock, with bogies, window bands and roof units.
            for(int row=0;row<6;++row)for(int car=0;car<3+row%4;++car){
                const double M=NaganoOrigin+2390.+row*104.+car*20.;
                if(!Within(M))continue;
                const float X=OffsetX(M),Y=float(BaseNG(M))+11.f+5.f*row;
                Place(TC_Render,X,Y,2.25f,0,19.65f,2.9f,2.85f);
                Place(TC_Glass,X,Y,2.63f,0,19.7f,2.94f,1.03f);
                Place(row%2?TC_PaleBlue:TC_PaleGreen,X,Y,1.87f,0,19.72f,2.96f,.39f);
                Place(TC_Viaduct,X,Y,3.83f,0,5.6f,1.8f,.34f);
                for(int j:{-1,1})Place(TC_Gravel,X+j*6.9f,Y,.51f,0,2.8f,2.55f,.85f);
                for(int j=-4;j<=4;++j)Place(TC_Render,X+j*2.15f,Y,2.63f,0,j%3?.15f:1.18f,2.98f,1.08f);
            }
        }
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
            const bool Refuge=BranchLine.nearRefuge(M);
            const double RefugeAt=Refuge?BranchLine.refugeStop():0.;
            const bool Beyond=Refuge && M>RefugeAt+ot::rail::BranchTrack::StubEnd;
            if(Refuge){
                if(M>RefugeAt-ot::rail::BranchTrack::Diamond)RunRail([&](double m){return BranchLine.bypass(m);});
                else if(M>RefugeAt-ot::rail::BranchTrack::RefugeEnd)RunRail([&](double m){return BranchLine.refuge(m);});
            }
            if(!Beyond)RunRail([](double){return 0.;});
            const double Far=BranchLine.opposite(M);
            if(!Beyond && (Far>0. || BranchLine.opposite(A)>0. || BranchLine.opposite(B)>0.))
                RunRail([&](double m){return BranchLine.opposite(m);});
            for(int Inner=1;Inner<=2;++Inner)
                if(BranchLine.hasSiding(M,Inner) || BranchLine.hasSiding(A,Inner) || BranchLine.hasSiding(B,Inner))
                    RunRail([&](double m){return BranchLine.siding(m,Inner);});
            for(bool OnRight:{false,true})for(int Beside=0;Beside<ot::rail::BranchTrack::Lanes;++Beside)
                if(BranchLine.lane(M,OnRight,Beside)>0. && !Line.regionalCovered(M))
                    RunRail([&](double m){return BranchLine.neighbour(m,OnRight,Beside);});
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
        // Nihongi: buffers of the platform roads and of the siding, and its shed.
        if(BranchLine.refugeStop()>0.){
            const double Stop=BranchLine.refugeStop(),Tail=Stop-ot::rail::BranchTrack::RefugeEnd;
            const double Heads=Stop+ot::rail::BranchTrack::StubEnd;
            if(Within(Heads))for(double Y:{0.,9.68})Place(TC_WayStop,OffsetX(Heads),float(Y),0,180.f);
            if(Within(Tail))Place(TC_WayStop,OffsetX(Tail),float(BranchLine.refuge(Tail)),0,0.f);
            for(int n=0;n<9;++n){
                const double M=Tail+12.+12.*n;
                if(!Within(M))continue;
                const float X=OffsetX(M),Y=float(BranchLine.refuge(M));
                Place(TC_Viaduct,X,Y,6.55f,0,12.1f,5.7f,.17f);
                for(float Side:{-1.f,1.f}){
                    const float Wall=Y+Side*2.62f;
                    Place(TC_Render,X,Wall,4.9f,0,12.05f,.12f,3.1f);
                    for(int j=0;j<3;++j)Place(TC_Viaduct,X-4.5f+4.5f*j,Wall,3.2f,0,.24f,.2f,6.7f);
                }
            }
        }
        // Looking towards Tokyo from Hazawa. The JR pair climbs outside
        // the two central roads which dive towards Shin-Yokohama.
        const bool HazawaLine=ot::game::expansion::sotokyu(BranchLine.kind());
        const bool HazawaJR=ot::game::expansion::sotokyuJr(BranchLine.kind());
        const double HazawaM=BranchLine.kind()==BranchKind::EbinaOgawa || BranchLine.kind()==BranchKind::EbinaKawagoe?19800.:17000.;
        if(HazawaLine && TileStartM+500.>HazawaM+55. && TileStartM<HazawaM+1100.){
            for(int i=0;i<80;++i){
                const double A=TileStartM+6.25*i,B=A+6.25,M=(A+B)*.5,u=M-HazawaM;
                if(u<62.5 || u>=1100.)continue;
                const float X=OffsetX(M);
                const auto SpreadHZ=[&](double x){return 7.*BranchLine.ramp(x-HazawaM-62.5,87.5);};
                if(u<150.){
                    for(int side:{-1,1}){
                        const auto LaneHZ=[&](double x){
                            const double spread=SpreadHZ(x);
                            return HazawaJR?(side<0?spread:4.+spread):(side<0?-spread:4.+spread);
                        };
                        Chord(TC_WayTrack,A,B,LaneHZ(A),LaneHZ(B),6.25,.045);
                        Chord(TC_WayWire,A,B,LaneHZ(A),LaneHZ(B),12.5,.02);
                    }
                }
                if(HazawaJR && u>=150. && u<300.){
                    for(float y:{7.f,11.f})Chord(TC_WayTrack,A,B,y,y,6.25,.045);
                    Place(TC_Viaduct,X,9.f,7.95f,0,6.42f,10.2f,.8f);
                    for(float y:{4.f,14.f})Place(TC_Viaduct,X,y,3.9f,0,6.42f,.55f,8.35f);
                }
                if(u<150. || (HazawaJR && u<545.)){
                    const float HZ=float(8.2-4.8*BranchLine.ramp(u-185.,310.));
                    const float Left=HazawaJR?-3.65f:-11.f;
                    const float Right=15.f;
                    for(float y:{Left,Right}){
                        Place(TC_Viaduct,X,y,HZ*.5f-.2f,0,6.48f,.52f,HZ+.45f);
                        Place(TC_Render,X,y,HZ,0,6.48f,.68f,.18f);
                        for(int k=0;k<3;k++)Place(TC_Gravel,X,y+(y<0?.33f:-.33f),2.15f+.19f*k,0,6.4f,.105f,.092f);
                    }
                }
                if(HazawaJR && u>=300.){
                    const float Barrier=float(3.6*(1.-BranchLine.ramp(u-650.,100.)));
                    if(Barrier>.05f)Place(TC_Viaduct,X,-3.25f,Barrier*.5f,0,6.41f,.2f,Barrier);
                    const auto OuterHZ=[&](double x){return 8.+4.*BranchLine.ramp(x-HazawaM-300.,400.);};
                    for(int j=0;j<4;++j)
                        Chord(TC_WayTrack,A,B,OuterHZ(A)+j*4.,OuterHZ(B)+j*4.,6.25,.045);
                }
            }
        }
        BranchLine.tunnels([&](const ot::rail::RegionBore& TunnelPiece){
            if(!TunnelPiece.overlaps(TileStartM,TileStartM+500.))return;
            const double Mid=(TunnelPiece.start+TunnelPiece.end)*.5;
            // Only the northbound line dives below the other tracks at Tabata.
            // Do not build a hillside across the adjacent surface tracks.
            if(BranchLine.kind()==BranchKind::KeihinNorth && TunnelPiece.contains(58460.)){
                for(int Part=0;Part<40;++Part){
                    const double A=std::max(TunnelPiece.start,TileStartM+12.5*Part);
                    const double B=std::min(TunnelPiece.end,TileStartM+12.5*(Part+1));
                    if(B>A+.001)Chord(TC_WayShaft,A,B,0.,0.,12.5,.132);
                }
                for(int FaceIndex=0;FaceIndex<2;++FaceIndex){
                    const double PortalM=FaceIndex?TunnelPiece.end:TunnelPiece.start;
                    if(!Within(PortalM))continue;
                    const float X=OffsetX(PortalM);
                    Place(TC_WayStone,X,0.f,0.f,FaceIndex?180.f:0.f);
                    Place(TC_Viaduct,X,0.f,7.26f,0,1.7f,7.1f,.62f);
                }
                return;
            }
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
                    if(HazawaLine && PortalM>HazawaM && PortalM<HazawaM+160.)continue;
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
                if(HazawaLine && PortalM>HazawaM && PortalM<HazawaM+160.)continue;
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
                // The starting signal of a dead-end road would stand past the buffers.
                if(!Approach && At==BranchLine.refugeStop())continue;
                Place(TC_Signal,OffsetX(M),Under?-2.04f:-2.33f,0,0,1,1,Under?.73f:1.f);
                Slot.Heads.Add(FTileSlot::FHead{Slot.Instances[TC_Signal].Last(),M,false,int(i),bool(Approach)});
            }
        }
#include "BuildBranchStations.inl"
#include "BuildBranchLand.inl"
        }
