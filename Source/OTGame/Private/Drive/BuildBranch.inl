        const auto& BranchLine=Line.Branch;
        using BranchKind=ot::rail::BranchRoute;
        const bool Gotemba=BranchLine.kind()==BranchKind::Gotemba;
        const bool Negishi=BranchLine.kind()==BranchKind::Negishi;
        const bool Airport=BranchLine.kind()==BranchKind::Airport;
        const bool Uno=ot::game::expansion::uno(BranchLine.kind()),UnoUp=BranchLine.kind()==BranchKind::UnoUp;
        const bool Abiko=BranchLine.kind()==BranchKind::Abiko;
        const auto Within=[&](double M){return M>=TileStartM && M<TileStartM+500.;};
        const auto OffsetX=[&](double M){return float(M-TileStartM);};
        const double LastRail=Uno && !UnoUp?BranchLine.mark(BranchLine.info->count-1)+8.5:1.e10;
        // The buffers at Uno stand behind the longest train of the other direction.
        const double FirstRail=UnoUp?BranchLine.mark(0)-20.*BranchLine.cars()-8.5:-1.e10;
        if(Airport && TileStartM>=Line.Gates.airport.mark+500.) {
            // The airport buffers terminate both running roads underground.
        } else {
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
                Chord(TC_WayWire,A,B,V,W,12.5,.025);
            };
            RunRail([](double){return 0.;});
            const double Far=BranchLine.opposite(M);
            if(Far>0. || BranchLine.opposite(A)>0. || BranchLine.opposite(B)>0.)
                RunRail([&](double m){return BranchLine.opposite(m);});
            for(int Inner=1;Inner<=2;++Inner)
                if(BranchLine.hasSiding(M,Inner) || BranchLine.hasSiding(A,Inner) || BranchLine.hasSiding(B,Inner))
                    RunRail([&](double m){return BranchLine.siding(m,Inner);});
            if(!Line.regionalCovered(A) && Segment%4==1){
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
                const float X=OffsetX(PortalM);
                Place(Portal,X,float(CentreY),0.f,FaceIndex?180.f:0.f);
                for(float Side:{-1.f,1.f}){
                    const float BaseY=float(CentreY)+Side*(Paired?6.13f:4.1f);
                    Place(TC_WayWing,X,BaseY,0.f,FaceIndex?180.f:0.f,1.f,FaceIndex?-Side:Side,1.f);
                    for(int n=0;n<3;++n){
                        // The ridge stays behind the portal face. On a curved
                        // approach a longer one would lie across the rails.
                        Place(TC_Hill,X+(FaceIndex?-1.f:1.f)*(36.f+18.2f*n),BaseY+Side*(32.f+n*9.74f),-1.52f,Side>0?0.f:180.f,.47f,.85f,1.4f);
                        Place(n==1?TC_LeafElm:TC_LeafOak,X+Rng.FRandRange(-2.7f,2.7f),BaseY+Side*(2.f+2.96f*n),
                            Rng.FRandRange(.3f,2.03f),Rng.FRandRange(0.f,360.f),1.28f,1.31f,1.08f);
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
