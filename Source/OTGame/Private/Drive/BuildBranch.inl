        // FOTWorld selects the service pattern once for both scenery and traffic.
        const auto& BranchLine=Line.Branch;
        using BranchKind=ot::rail::BranchRoute;
        const bool Gotemba=BranchLine.kind()==BranchKind::Gotemba;
        const bool Negishi=BranchLine.kind()==BranchKind::Negishi;
        const bool Airport=BranchLine.kind()==BranchKind::Airport;
        const bool Uno=ot::game::expansion::uno(BranchLine.kind()),UnoUp=BranchLine.kind()==BranchKind::UnoUp;
        const bool Abiko=BranchLine.kind()==BranchKind::Abiko;
        const bool HasSupply=!ot::game::expansion::johoku(BranchLine.kind());
        const auto Within=[&](double M){return M>=TileStartM && M<TileStartM+500.;};
        const auto OffsetX=[&](double M){return float(M-TileStartM);};
        // Depth is measured from the buffer-side cab towards the throat in either chart.
        const auto FujiKind=BranchLine.kind();
        const bool FujiLeaves=Line.fuji.outbound || FujiKind==BranchKind::EnoshimaUp ||
            FujiKind==BranchKind::EnoshimaSea || FujiKind==BranchKind::FujisawaShinjuku;
        const bool FujiTerminal=Line.fuji.active || FujiLeaves || FujiKind==BranchKind::EnoshimaDown ||
            FujiKind==BranchKind::EnoshimaBack || FujiKind==BranchKind::ShinjukuFujisawa;
        const double FujiMark=Line.fuji.active?Line.fuji.stopM:BranchLine.mark(FujiLeaves?0:BranchLine.info->count-1);
        const double FujiLength=Line.fuji.active?Line.fuji.lengthM:
            (Sim.currentSnapshot().totalLengthM>0.?double(Sim.currentSnapshot().totalLengthM):20.*BranchLine.cars());
        const int FujiRoad=FujiLength>150.?0:(FujiKind==BranchKind::EnoshimaSea || FujiKind==BranchKind::EnoshimaBack?2:1);
        const double FujiEnd=FujiMark-(FujiLeaves?FujiLength:0.),FujiDir=FujiLeaves?-1.:1.;
        const double FujiCentre=FujiDir*9.68*(1-FujiRoad);
        const auto FujiDepth=[&](double m){return (FujiEnd-m)*FujiDir;};
        const auto FujiDeckCentre=[&](double depth){
            const double u=std::clamp((depth-FujiLength-45.)/125.,0.,1.);
            return float(FujiCentre*(1.-u*u*(3.-2.*u)));
        };
        // Industrial.inl owns the goods tracks that continue past these buffers.
        const auto TokyoJC=BranchLine.chuoTokyo();
        const auto ToyosunaJE=BranchLine.toyosuna();
        const bool NambaEnd=ot::rail::kansai::namba(BranchLine.kind());
        const bool FromNamba=NambaEnd && ot::rail::kansai::towardsNagoya(BranchLine.kind());
        const double NambaBuffer=ot::rail::kansai::buffer(BranchLine.kind(),BranchLine.info->length());
        const double LastRail=NambaEnd && !FromNamba?NambaBuffer:BranchLine.keiyoInbound()?BranchLine.keiyoBuffer():TokyoJC.inbound?TokyoJC.bufferM():BranchLine.kind()==BranchKind::NambuBranch?ot::rail::industrial::HamaStop+ot::rail::industrial::BufferGap:
            BranchLine.kind()==BranchKind::TsurumiMain?ot::rail::industrial::OgimachiStop+ot::rail::industrial::BufferGap:
            FujiTerminal && !FujiLeaves?FujiEnd+8.5:Uno && !UnoUp?BranchLine.mark(BranchLine.info->count-1)+8.5:1.e10;
        // The buffers at Uno stand behind the longest train of the other direction.
        const double FirstRail=FromNamba?NambaBuffer:BranchLine.keiyoTokyo() && !BranchLine.keiyoInbound()?BranchLine.keiyoBuffer():TokyoJC.active && !TokyoJC.inbound?TokyoJC.bufferM():BranchLine.kind()==BranchKind::NambuBranch?ot::rail::industrial::ShitteBuffer:
            Line.ebinaThrough()?-206.:FujiLeaves?FujiEnd-8.5:UnoUp?BranchLine.mark(0)-20.*BranchLine.cars()-8.5:-1.e10;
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
        if(FujiTerminal && HasSupply){
            for(double Depth=6.;Depth<FujiLength+190.;Depth+=50.){
                const double MastM=FujiEnd-FujiDir*Depth;
                if(Within(MastM))Place(TC_Gantry,OffsetX(MastM),FujiDeckCentre(Depth)-52.f/10.652f,0,0,1.f,26.f/10.652f,1.f);
            }
        }
        // Reciprocal view from the JR lines. The terminal lies south of JR.
        double OdBayM=0.,OdSide=0.,OdAxis=0.;
        if(!FujiTerminal)for(int j=0;j<BranchLine.info->count;++j){
            const std::string_view KeyF=BranchLine.info->stops[j].id;
            if(KeyF!="tm_fujisawa" && KeyF!="ssl_fujisawa" && KeyF!="ln_fujisawa" &&
               KeyF!="lt_fujisawa" && KeyF!="lb_fujisawa")continue;
            const double AtF=BranchLine.mark(j);
            if(std::abs(AtF-TileStartM-250.)>1100.)break;
            const std::string_view PrevF=j?BranchLine.info->stops[j-1].id:"";
            OdSide=PrevF.find("tsujido")!=std::string_view::npos || PrevF.find("chigasaki")!=std::string_view::npos?1.:-1.;
            OdBayM=AtF-BranchLine.cars()*10.+OdSide*100.;
            // Allow space for the JR footbridge support and the access passage.
            OdAxis=BranchLine.edge(AtF,OdSide>0.)+OdSide*21.5;
            break;
        }
        const auto OdDepth=[&](double m){return (OdBayM-m)*OdSide;};
        const auto OdBend=[](double d){const double x=std::max(0.,d-325.);return .0016*x*x;};
        if(OdSide!=0.){
            // Positive transverse offsets point away from JR in either direction.
            const auto OdY=[&](double y){return float(OdAxis+OdSide*y);};
            const auto OdX=[&](double depth){return OffsetX(OdBayM-OdSide*depth);};
            const auto OdLabel=[&](double depth,double across,float z,float size,const TCHAR* label){
                const double pos=OdBayM-OdSide*depth;
                if(!Within(pos))return;
                // Reuse the tile's text pool. Do not change its station panel atlas.
                Sign(OffsetX(pos),label,float(OdSide));
                auto* odText=Slot.Signs[SignsUsed-1];
                const auto odFrame=Line.at(pos);
                const auto odPoint=odFrame.lateral(OdY(across))-TileOrigin;
                odText->SetWorldSize(size);
                odText->SetRelativeLocationAndRotation(
                    FVector(odPoint.x,odPoint.y,Line.height(pos)+z)*100.f,
                    FRotator(0,float(odFrame.axis.degrees()-90.*OdSide),0));
            };
            // An open transverse concourse leads to a two-storey station building.
            // Keep all pillars on the concourse side of the three buffer stops.
            if(Within(OdBayM)){
                Place(TC_Viaduct,OdX(-6.),OdY(0.),.49f,0,11.5f,26.f,1.1f);
                Place(TC_Viaduct,OdX(-6.),OdY(0.),6.47f,0,13.2f,27.f,.46f);
                for(double y:{-12.,-4.84,4.84,12.})
                    Place(TC_Render,OdX(-2.2),OdY(y),3.6f,0,.44f,.44f,5.32f);
                Place(TC_Render,OdX(-19.),OdY(8.),5.66f,0,15.f,44.f,11.65f);
                Place(TC_Viaduct,OdX(-19.),OdY(8.),11.56f,0,16.4f,45.4f,.48f);
                Place(TC_Glass,OdX(-11.36),OdY(8.),8.67f,0,.24f,41.f,2.85f);
                Place(TC_PaleBlue,OdX(-11.29),OdY(8.),6.12f,0,.27f,43.f,.58f);
                for(int n=-3;n<=3;++n){
                    const float y=OdY(8.+n*5.75);
                    Place(TC_Glass,OdX(-11.37),y,2.97f,0,.21f,5.32f,3.86f);
                    Place(TC_Trim,OdX(-11.2),y,2.98f,0,.18f,.13f,3.86f);
                    Place(TC_Render,OdX(-11.19),y,8.67f,0,.17f,.24f,2.91f);
                }
                // The Tokyo approach sees the end elevation before the long facade.
                Place(TC_PaleBlue,OdX(-26.62),OdY(8.),6.12f,0,.25f,43.8f,.56f);
                Place(TC_Viaduct,OdX(-27.62),OdY(8.),4.1f,0,2.45f,43.6f,.24f);
                for(int pane=0;pane<11;++pane){
                    const float yy=OdY(-12.+pane*4.);
                    Place(TC_Glass,OdX(-26.61),yy,8.69f,0,.18f,3.68f,2.81f);
                    Place(TC_Trim,OdX(-26.72),yy,8.69f,0,.12f,.07f,2.83f);
                    Place(TC_Glass,OdX(-26.61),yy,2.15f,0,.19f,3.64f,3.54f);
                    Place(TC_Trim,OdX(-26.73),yy,2.15f,0,.1f,.09f,3.54f);
                    Place(TC_PaleBlue,OdX(-26.79),yy,1.31f,0,.06f,3.65f,.15f);
                    if(pane%2==0)Place(TC_Viaduct,OdX(-28.35),yy,2.f,0,.32f,.32f,4.f);
                }
                for(double y:{-6.,6.,18.}){
                    Place(TC_Sheet,OdX(-19.),OdY(y),12.48f,0,5.5f,3.2f,1.5f);
                    Place(TC_Trim,OdX(-21.8),OdY(y),12.51f,0,.18f,2.6f,.85f);
                }
                // Glazed street entrance faces the passing train.
                Place(TC_Glass,OdX(-19.),OdY(-14.13),8.67f,0,14.f,.21f,2.85f);
                Place(TC_PaleBlue,OdX(-19.),OdY(-14.16),6.12f,0,15.f,.21f,.58f);
                Place(TC_Render,OdX(-19.),OdY(-14.21),5.06f,0,14.8f,.25f,1.49f);
                Place(TC_Viaduct,OdX(-19.),OdY(-15.5),4.02f,0,15.2f,3.5f,.24f);
                for(int n=-2;n<=2;++n){
                    const float x=OdX(-19.+2.72*n);
                    Place(TC_Glass,x,OdY(-14.12),1.87f,0,2.51f,.18f,3.88f);
                    Place(TC_Trim,x,OdY(-14.26),1.87f,0,.09f,.12f,3.88f);
                    Place(TC_PaleBlue,x,OdY(-14.33),1.25f,0,2.48f,.06f,.14f);
                }
            }
            OdLabel(-19.,-14.42,5.06f,76.f,TEXT("ODAKYU   FUJISAWA"));
            for(int bay=0;bay<5;++bay){
                const double d=18.+37.5*bay;
                if(!Within(OdBayM-OdSide*d))continue;
                for(int face:{-1,1}){
                    const double y=face*4.84;
                    const float x=OdX(d);
                    Place(TC_Bench,OdX(d+6.),OdY(y),0,OdSide>0.?0.f:180.f);
                    Place(TC_Render,x,OdY(y),3.41f,0,5.4f,.19f,.97f);
                    Place(TC_PaleBlue,x,OdY(y-.11),3.03f,0,5.41f,.06f,.19f);
                    for(float off:{-1.8f,1.8f})
                        Place(TC_Trim,x+off,OdY(y),4.24f,0,.07f,.1f,.74f);
                    if(face<0 || bay%2==0)
                        OdLabel(d,y-.18,3.49f,39.f,face<0?TEXT("1  FUJISAWA  2"):TEXT("3  FUJISAWA  4"));
                }
            }
            for(int k=0;k<40;++k){
                const double startM=TileStartM+12.5*k;
                const double A=OdSide>0.?startM:std::max(startM,OdBayM);
                const double B=OdSide>0.?std::min(startM+12.5,OdBayM):startM+12.5;
                if(B-A<.001)continue;
                const double M=.5*(A+B),DistF=OdDepth(M);
                if(DistF>520.)continue;
                const auto RoadF=[&](double m,int r){
                    const double d=OdDepth(m);
                    const double u=std::clamp((d-235.)/120.,0.,1.);
                    const double f=u*u*(3.-2.*u);
                    return OdAxis+OdSide*(9.68*r*(1.-f)+(r>0?4.:0.)*f+
                        OdBend(d));
                };
                for(int r=-1;r<=1;++r){
                    if(r<0 && DistF>355.)continue;
                    const double Y0=RoadF(A,r),Y1=RoadF(B,r);
                    Chord(TC_WayTrack,A,M,Y0,RoadF(M,r),6.25,.058);
                    Chord(TC_WayTrack,M,B,RoadF(M,r),Y1,6.25,.058);
                    Chord(TC_WayWire,A,B,Y0,Y1,12.5,.025);
                }
                if(DistF<210.)for(double t:{-4.84,4.84}){
                    Chord(TC_Platform,A,B,OdAxis+t,OdAxis+t,20.,.14,0,true);
                    if(DistF<185.)Chord(TC_Shelter,A,B,OdAxis+t,OdAxis+t,20.,.14,0,true);
                }
                const double bedStart=RoadF(A,0),bedEnd=RoadF(B,0);
                Chord(TC_Gravel,A,B,bedStart,bedEnd,1.,.5,-.145f,true);
                auto& odBed=Slot.Instances[TC_Gravel].Last();
                odBed.SetScale3D(FVector(odBed.GetScale3D().X,24.4f,.22f));
                if(k%4==1)Place(TC_Gantry,OffsetX(M),float(RoadF(M,0))-52.f/10.652f,0,0,1.f,26.f/10.652f,1.f);
            }
            if(Within(OdBayM))for(double t:{-9.68,0.,9.68})
                Place(TC_WayStop,OffsetX(OdBayM),float(OdAxis+t),0,OdSide>0.?180.f:0.f);
        }
        // JR tracks continue past Odakyu buffers and fan out west of the platforms.
        if(FujiTerminal){
            const auto JrSide=[&](double m){
                const double d=std::max(0.,FujiDepth(m)-FujiLength-82.);
                return FujiCentre-FujiDir*(18.68+.00085*d*d);
            };
            for(int n=0;n<40;++n){
                const double A=TileStartM+12.5*n,B=A+12.5,M=.5*(A+B);
                if(FujiDepth(M)<-160. || FujiDepth(M)>FujiLength+310.)continue;
                for(double Road:{0.,4.2,14.2,18.4}){
                    const double U=JrSide(A)-FujiDir*Road,V=JrSide(B)-FujiDir*Road;
                    Chord(TC_WayTrack,A,M,U,(U+V)*.5,6.25,.058);
                    Chord(TC_WayTrack,M,B,(U+V)*.5,V,6.25,.058);
                    Chord(TC_WayWire,A,B,U,V,12.5,.025);
                }
                const double Y=JrSide(M)-FujiDir*9.2;
                Chord(TC_Gravel,A,B,JrSide(A)-FujiDir*9.2,JrSide(B)-FujiDir*9.2,1.,.52,-.14f,true);
                auto& jrBed=Slot.Instances[TC_Gravel].Last();
                jrBed.SetScale3D(FVector(jrBed.GetScale3D().X,24.f,.22f));
                if(n%4==1)Place(TC_Gantry,OffsetX(M),float(Y)-46.f/10.652f,0,0,1.f,23.f/10.652f,1.f);
                if(FujiDepth(M)>-90. && FujiDepth(M)<FujiLength+35.){
                    Chord(TC_Platform,A,B,Y,Y,20.,.14,0,true);
                    Chord(TC_Shelter,A,B,Y,Y,20.,.14,0,true);
                    if(n%3==1){
                        const float x=OffsetX(M),y=float(Y);
                        Place(TC_Bench,x+4.f,y,0,FujiLeaves?180.f:0.f);
                        Place(TC_Render,x,y,3.35f,0,5.4f,.21f,1.05f);
                        Place(TC_PaleGreen,x,y+float(FujiDir)*.12f,3.1f,0,5.42f,.055f,.22f);
                        for(float off:{-1.76f,1.76f})Place(TC_Trim,x+off,y,4.23f,0,.08f,.1f,.8f);
                        Sign(x,TEXT("JR   FUJISAWA"),float(-FujiDir));
                        auto* jrText=Slot.Signs[SignsUsed-1];
                        const auto frameJR=Line.at(M);
                        const auto signJR=frameJR.lateral(Y+FujiDir*.15)-TileOrigin;
                        jrText->SetWorldSize(38.f);
                        jrText->SetRelativeLocationAndRotation(FVector(signJR.x,signJR.y,Line.height(M)+3.57)*100.f,
                            FRotator(0,float(frameJR.axis.degrees()+90.*FujiDir),0));
                    }
                }
            }
        }
#include "BuildChuoTokyo.inl"
        // Generate entry and exit turnout tracks from the very same offsets
        // used by vehicle poses. No long parallel road on a single line.
        for(int Segment=0;Segment<40;++Segment){
            const double A=std::max(TileStartM+12.5*Segment,FirstRail),B=std::min(TileStartM+12.5*(Segment+1),LastRail);
            if(B<=A)continue;
            const double M=.5*(A+B);
            const bool Wired=HasSupply && (!ot::game::expansion::pilot(BranchLine.kind()) ||
                ot::game::expansion::pilotLeg(BranchLine.kind(),std::max(0.,BranchLine.local(M))).wired);
            const auto RunRail=[&](auto Lateral){
                const double V=Lateral(A),C=Lateral(M),W=Lateral(B);
                Chord(TC_WayTrack,A,M,V,C,6.25,.058);
                Chord(TC_WayTrack,M,B,C,W,6.25,.058);
                if(Wired)Chord(TC_WayWire,A,B,V,W,12.5,.025);
            };
            if(ot::rail::hokuhoku::active(BranchLine.kind())){
                // Stay on the straight main. The siding is a physical
                // crossing opportunity, not a passenger platform.
                const auto RefugeY=[&](double at){
                    return ot::rail::hokuhoku::refuge(BranchLine.kind(),BranchLine.local(at));
                };
                if(RefugeY(A)!=0. || RefugeY(B)!=0.)RunRail(RefugeY);
            }
            const bool Refuge=BranchLine.nearRefuge(M);
            const double RefugeAt=Refuge?BranchLine.refugeStop():0.;
            const bool Beyond=Refuge && M>RefugeAt+ot::rail::BranchTrack::StubEnd;
            if(Refuge){
                if(M>RefugeAt-ot::rail::BranchTrack::Diamond)RunRail([&](double m){return BranchLine.bypass(m);});
                else if(M>RefugeAt-ot::rail::BranchTrack::RefugeEnd)RunRail([&](double m){return BranchLine.refuge(m);});
            }
            if(!Beyond)RunRail([](double){return 0.;});
            // Fujisawa: sort adjacent roads in the current cab frame. Never
            // send a negative offset through the player road to reach the mate.
            if(FujiTerminal && FujiDepth(M)<FujiLength+190.){
                const auto Throat=[&](double m){return FujiDepth(m)-FujiLength;};
                const auto Ease=[](double u){u=std::clamp(u,0.,1.);return u*u*(3.-2.*u);};
                const auto Spur=[&](double Begin,double End,auto SideAt){
                    const double U=FujiEnd-FujiDir*(FujiLength+Begin),V=FujiEnd-FujiDir*(FujiLength+End);
                    const double P=std::max(A,std::min(U,V)),Q=std::min(B,std::max(U,V));
                    if(Q-P<.001)return;
                    const double MidM=.5*(P+Q),Y0=SideAt(P),Y1=SideAt(Q),MidY=SideAt(MidM);
                    Chord(TC_WayTrack,P,MidM,Y0,MidY,6.25,.058);
                    Chord(TC_WayTrack,MidM,Q,MidY,Y1,6.25,.058);
                    if(Wired)Chord(TC_WayWire,P,Q,Y0,Y1,12.5,.025);
                };
                const auto LeftRoad=[&](double m){return -9.68*(1.-Ease((Throat(m)-74.)/96.));};
                const auto RightRoad=[&](double m){
                    return 9.68+(BranchLine.opposite(m)-9.68)*Ease((Throat(m)-60.)/110.);
                };
                if(FujiCentre< -1.){
                    Spur(-FujiLength-8.5,170.,LeftRoad);
                    Spur(-FujiLength-8.5,82.,[&](double m){
                        return LeftRoad(m)-9.68*(1.-Ease((Throat(m)-8.)/74.));
                    });
                    Spur(18.,220.,[&](double m){return BranchLine.opposite(m)*Ease((Throat(m)-18.)/102.);});
                }else{
                    RunRail(RightRoad);
                    if(FujiCentre>1.)Spur(-FujiLength-8.5,82.,[&](double m){
                        return RightRoad(m)+9.68*(1.-Ease((Throat(m)-8.)/74.));
                    });
                    else Spur(-FujiLength-8.5,170.,LeftRoad);
                    Spur(55.,146.,[&](double m){return RightRoad(m)*Ease((Throat(m)-55.)/91.);});
                }
                continue;
            }
            // Kozu: the Gotemba train departs on track 3 between the two Tokaido pairs.
            const bool KozuStation=Gotemba && M>=-500. && M<800.;
            if(KozuStation){
                for(double TrackY:{-4.,-13.68,9.68,13.68}){
                    RunRail([&](double m){return TrackY+(TrackY<0.?-1.:1.)*60.*BranchLine.ramp(m-120.,680.);});
                }
                for(double DeckY:{-8.84,18.52})if(M>=-225. && M<100.){
                    Chord(TC_Platform,A,B,DeckY,DeckY,20.,.14,0,true);
                    if(M>=-175. && M<62.5)Chord(TC_Shelter,A,B,DeckY,DeckY,20.,.14,0,true);
                }
            }
#include "BuildGotemba.inl"
            const int LoopStop=BranchLine.nearest(M);
            if(BranchLine.motosumiyoshi(LoopStop) &&
               (BranchLine.extension(A,LoopStop)>0. || BranchLine.extension(B,LoopStop)>0.)){
                for(bool FarRoad:{false,true})
                    RunRail([&](double m){return BranchLine.motosumiyoshiSpur(m,LoopStop,FarRoad);});
            }
            if(BranchLine.yutenji(LoopStop)){
                const double EndDistance=BranchLine.yutenjiDistance(M,LoopStop);
                if(EndDistance>=37.5 && EndDistance<125.)
                    RunRail([&](double m){return BranchLine.yutenjiCrossover(m,LoopStop);});
            }
            if(BranchLine.outsideLoops(LoopStop) && BranchLine.info->stops[LoopStop].arrive<0 &&
                (BranchLine.extension(A,LoopStop)>0. || BranchLine.extension(B,LoopStop)>0.)){
                RunRail([&](double m){return -4.*BranchLine.extension(m,LoopStop);});
                RunRail([&](double m){return 4.+4.*BranchLine.extension(m,LoopStop);});
            }
            const double Far=BranchLine.opposite(M);
            if(ToyosunaJE.rise(M)>0.){
                const auto ReturnJE=[&](int channel,double a,double b,double length,double overlap){
                    Chord(channel,a,b,BranchLine.opposite(a),BranchLine.opposite(b),length,overlap,
                        float(ToyosunaJE.otherOffset(a)),false,false,1.f,ToyosunaJE.otherOffset(b)-ToyosunaJE.otherOffset(a));
                };
                ReturnJE(TC_WayTrack,A,M,6.25,.058);
                ReturnJE(TC_WayTrack,M,B,6.25,.058);
                ReturnJE(TC_WayWire,A,B,12.5,.025);
            }else if(BranchLine.upperRail(M)>0.){
                const double YA=BranchLine.returnRoad(A),YB=BranchLine.returnRoad(B);
                const float ZA=float(BranchLine.upperRail(A));
                const double DZ=BranchLine.upperRail(B)-ZA;
                Chord(TC_WayTrack,A,B,YA,YB,6.25,.058,ZA,false,false,1.f,DZ);
                Chord(TC_WayWire,A,B,YA,YB,12.5,.025,ZA,false,false,1.f,DZ);
            }else if(!KozuStation && !Beyond && (Far>0. || BranchLine.opposite(A)>0. || BranchLine.opposite(B)>0.))
                RunRail([&](double m){return BranchLine.opposite(m);});
            // Five and six road pilot stations have up to four inner tracks.
            const int InnerLimit=ot::game::expansion::pilot(BranchLine.kind())?4:2;
            for(int Inner=1;Inner<=InnerLimit;++Inner)
                if(BranchLine.hasSiding(M,Inner) || BranchLine.hasSiding(A,Inner) || BranchLine.hasSiding(B,Inner))
                    RunRail([&](double m){return BranchLine.siding(m,Inner);});
            if(BranchLine.omiyaParallel(M)){
                // Six independent roads beside the freight pair. Omiya's
                // existing platform siding is drawn by the inner loop above.
                for(int RoadJM=2;RoadJM<8;++RoadJM)
                    RunRail([&](double m){return BranchLine.omiyaRoad(m,RoadJM);});
            }else if(BranchLine.kind()>=BranchKind::PilotZ0 && BranchLine.kind()<=BranchKind::PilotZR){
                const int StopJE=BranchLine.nearest(M);
                const auto PlanJE=BranchLine.station(StopJE);
                if(BranchLine.extension(A,StopJE)>0. || BranchLine.extension(B,StopJE)>0.)
                    for(int RoadJE=PlanJE.other+1;RoadJE<PlanJE.roads;++RoadJE)
                        RunRail([&](double m){return BranchLine.outsidePilotRoad(m,StopJE,PlanJE,RoadJE);});
            }
            const bool NakanoDive=(BranchLine.kind()==BranchKind::TozaiThrough || BranchLine.kind()==BranchKind::ToyoThrough)
                && BranchLine.local(M)>=9450. && BranchLine.local(M)<9750.;
            if(!NakanoDive && !TokyoJC.separate(M))for(bool OnRight:{false,true})for(int Beside=0;Beside<ot::rail::BranchTrack::Lanes;++Beside)
                if(BranchLine.lane(M,OnRight,Beside)>0. && !Line.regionalCovered(M) &&
                   !(BranchLine.jobanRapid() && BranchLine.jobanM(M)<7975. && BranchLine.jobanM(M)>7000.))
                    RunRail([&](double m){return BranchLine.neighbour(m,OnRight,Beside);});
            // Hongodai: three freight loops and three stabling tracks south
            // of the island. Approximate turnout positions, mirrored on return.
            if(BranchLine.negishiEnd() && BranchLine.ofunaM(M)>2950. && BranchLine.ofunaM(M)<4000.){
                const bool Southbound=BranchLine.toOfuna();
                for(int Road=0;Road<6;++Road){
                    const double EntryM=2950.+Road*37.5,ExitM=4000.-Road*37.5;
                    if(BranchLine.ofunaM(M)<EntryM || BranchLine.ofunaM(M)>ExitM)continue;
                    const auto YardAt=[&](double m){
                        const double u=BranchLine.ofunaM(m);
                        double gap=0.;
                        for(int n=0;n<=Road;++n)
                            gap+=4.3*BranchLine.ramp(u-2950.-37.5*n,85.)*(n>=3?1.:BranchLine.ramp(4000.-37.5*n-u,85.));
                        return Southbound?-gap:BranchLine.opposite(m)+gap;
                    };
                    RunRail(YardAt);
                    Place(TC_Gravel,OffsetX(M),float(YardAt(M)),-.2f,0,12.8f,4.35f,.24f);
                    if(Road>=3 && std::abs(BranchLine.ofunaM(M)-ExitM)<7.)
                        Place(TC_WayStop,OffsetX(M),float(YardAt(M)),0,Southbound?180.f:0.f);
                }
            }
            const bool Rapid=BranchLine.jobanRapid();
            const double J=Rapid?BranchLine.jobanM(M):0.;
            const bool Across=J>=7975. && J<8550.;
            if(Rapid){
                const bool Reverse=BranchLine.kind()==BranchKind::JobanUp;
                const float JobanSign=Reverse?-1.f:1.f;
                const float X=OffsetX(M);
                // Kita-Senju is below grade. Only expose the last part of the rise
                // as the pair reaches the southern abutment of the Arakawa bridge.
                if(J>=7750. && J<7975.){
                    const auto Sunken=[&](double m){return -5.9*BranchLine.ramp(7975.-BranchLine.jobanM(m),310.);};
                    for(int TrackNo=0;TrackNo<2;++TrackNo){
                        const auto LowY=[&](double m){return BranchLine.neighbour(m,Reverse,TrackNo);};
                        for(double From:{A,M}){
                            const double To=From+6.25;
                            Chord(TC_WayTrack,From,To,LowY(From),LowY(To),6.25,.08,Sunken(From),false,false,1.,Sunken(To)-Sunken(From));
                        }
                        Chord(TC_WayWire,A,B,LowY(A),LowY(B),12.5,.05,Sunken(A),false,false,1.,Sunken(B)-Sunken(A));
                    }
                    Place(TC_Viaduct,X,2.f-JobanSign*4.73f,float(Sunken(M))*.5f,0,12.85f,.28f,1.8f-float(Sunken(M)));
                }
                if(std::abs(J-9900.)<325.){
                    const auto Third=[&](double m){return BranchLine.neighbour(m,Reverse,1)-JobanSign*9.68*BranchLine.localSpread(BranchLine.jobanM(m));};
                    RunRail(Third);
                    if(std::abs(J-9900.)<100.){
                        const double Outer=Third(M)+JobanSign*4.84;
                        Chord(TC_Platform,A,B,Outer,Outer,20.,.13,0,true);
                        Chord(TC_Shelter,A,B,Outer,Outer,20.,.13,0,true);
                        Place(TC_Glass,X,float(Outer),2.8f,0,12.55f,.2f,3.1f);
                    }
                }
                // TX on a separate deck, then diverging to the crossing north of the river.
                if(J>=7100. && J<9610.){
                    const auto Tx=[&](double m){
                        const double x=BranchLine.jobanM(m);
                        return 2.+JobanSign*(11.+18.*BranchLine.ramp(7900.-x,600.)-94.*BranchLine.ramp(x-8660.,950.));
                    };
                    const auto Height=[&](double m){
                        const double x=BranchLine.jobanM(m);
                        return 8.6*(BranchLine.ramp(7975.-x,650.)+BranchLine.ramp(x-8550.,300.));
                    };
                    const double Rise=Height(B)-Height(A);
                    Chord(TC_Viaduct,A,B,Tx(A),Tx(B),1.,.28,Height(A)-.8,true,false,1.,Rise);
                    Slot.Instances[TC_Viaduct].Last().SetScale3D(FVector(std::hypot(B-A,Tx(B)-Tx(A))+.3,9.,1.2));
                    for(double Side:{-2.,2.}){
                        for(double From:{A,M}){
                            const double To=From+6.25;
                            Chord(TC_WayTrack,From,To,Tx(From)+Side,Tx(To)+Side,6.25,.08,Height(From),false,false,1.,Height(To)-Height(From));
                        }
                        Chord(TC_WayWire,A,B,Tx(A)+Side,Tx(B)+Side,12.5,.05,Height(A),false,false,1.,Rise);
                    }
                    if(!Across && Segment%2==0 && std::abs(Tx(M)-2.)>9. && (J<8550. || std::abs(Tx(M)-2.)>17.))
                        Place(TC_Viaduct,X,float(Tx(M)),float(Height(M))*.5f-4.f,0,2.f,3.f,float(Height(M))+5.5f);
                }
                if(Across && Segment%2==0)for(double Shift:{0.,-9.5,11.})
                    Chord(TC_TamaTruss,A,A+25.,Shift*JobanSign,Shift*JobanSign,25.,.12);
                if(J>=8700. && J<9800.)for(float Side:{-1.f,1.f})
                    Place(TC_Viaduct,X,2.f+Side*4.65f,.56f,0,12.8f,.24f,1.45f);
                for(const auto& LocalStop:ot::game::joban::stations){
                    const double CentreM=LocalStop.centre;
                    if(std::abs(J-CentreM)>=100.)continue;
                    const bool Side=(CentreM>17000.)!=Reverse;
                    const double Y=.5*(BranchLine.neighbour(M,Side,0)+BranchLine.neighbour(M,Side,1));
                    Chord(TC_Platform,A,B,Y,Y,20.,.13,0,true);
                    if(std::abs(J-CentreM)<88.)Chord(TC_Shelter,A,B,Y,Y,20.,.13,0,true);
                    if(Slot.StationPanel && Segment%4==1){
                        const int SheetNo=ot::game::expansion::cityPart(BranchKind::ChiyodaJoban).board+LocalStop.index;
                        const FString LocalSheet=FString::Printf(TEXT("T_OT_Tokaido%dPanels"),(SheetNo-256)/32);
                        if(auto* LocalTexture=LoadObject<UTexture2D>(nullptr,*(TEXT("/Game/OT/Textures/")+LocalSheet+TEXT(".")+LocalSheet))){
                            Slot.StationPanel->SetTextureParameterValue(TEXT("Sky"),LocalTexture);
                            Slot.StationPanel->SetScalarParameterValue(TEXT("StationIndex"),float(SheetNo%32));
                            Place(TC_StationName,X,float(Y)+(Side?-1.6f:1.6f),3.2f,ot::game::nameboard::AlongTrack);
                        }
                    }
                    if(Segment%3==1)Place(TC_Bench,X,float(Y),0,Side?180.f:0.f);
                    for(float Edge:{-2.7f,2.7f})Place(TC_PaleGreen,X,float(Y)+Edge,.86f,0,12.54f,.12f,.28f);
                }
            }
            // Nakano departure. The street level rises around the cab.
            // Visual approximation in route metres, shared by both destinations.
            if(NakanoDive){
                const auto Street=[&](double At){return (BranchLine.local(At)-9450.)*.024;};
                const float H=float(Street(M)),PanelX=OffsetX(M);
                for(float Side:{-1.f,1.f}){
                    const auto Outside=[&](double At){
                        return Side<0.f?-2.68:BranchLine.opposite(At)+2.8;
                    };
                    const float WallY=float(Outside(M));
                    Place(TC_Viaduct,PanelX,WallY,H*.5f-.28f,0,12.68f,.55f,H+.72f);
                    Place(TC_PaleBlue,PanelX,WallY,H+.48f,0,12.66f,.26f,1.06f);
                    Place(TC_Render,PanelX,WallY,H+1.07f,0,12.68f,.39f,.13f);
                    for(float Dx:{-4.68f,-1.56f,1.56f,4.68f})
                        Place(TC_Render,PanelX+Dx,WallY,H+.5f,0,.09f,.32f,1.12f);
                    if(Side>0.f)continue;
                    // Preserve the two JR roads from the previous strip. They stay above
                    // the cutting instead of ending against the underground floor.
                    for(int Road=0;Road<2;++Road){
                        const auto Parallel=[&](double At){
                            const double From=At-BranchLine.local(At)+9450.;
                            const double Y0=BranchLine.neighbour(From,false,Road);
                            return Y0+(-5.65-4.12*Road-Y0)*BranchLine.ramp(At-From,148.);
                        };
                        Place(TC_Gravel,PanelX,float(Parallel(M)),H*.5f-.34f,0,12.84f,4.28f,H+.4f);
                        for(double Start:{A,M})
                            Chord(TC_WayTrack,Start,Start+6.25,Parallel(Start),Parallel(Start+6.25),6.25,.055,float(Street(Start)),false,false,1.,.15);
                        Chord(TC_WayWire,A,B,Parallel(A),Parallel(B),12.5,.03,float(Street(A)),false,false,1.,.3);
                    }
                }
            }
            const double TozaiM=BranchLine.local(A);
            const bool TozaiSpan=ot::rail::tozai::line(BranchLine.info->key) &&
                                 ot::rail::tozai::bridge(TozaiM);
            if(TozaiSpan && ot::rail::tozai::warren(TozaiM) && Segment%2==0)
                Chord(TC_TamaTruss,A,A+25.,0.,0.,25.,.12);
            if(TozaiSpan && ot::rail::tozai::arch(TozaiM)){
                // Kyu-Edogawa: one tied arch. Keep the hangers outboard of
                // both wire paths. Segments meet in world space across tiles.
                const double H0=ot::rail::tozai::archZ(TozaiM);
                const double MidRise=ot::rail::tozai::archZ(BranchLine.local(M));
                const float X=OffsetX(M);
                for(double Side:{-1.,1.}){
                    const double Y=2.+Side*4.55;
                    for(int Half=0;Half<2;++Half){
                        const double Start=Half?M:A,End=Half?B:M;
                        const auto U=Line.point(Start,Y),V=Line.point(End,Y),Axis=V-U,Q=(U+V)*.5-TileOrigin;
                        const double Z0=Line.height(Start)+(Half?MidRise:H0);
                        const double Z1=Line.height(End)+(Half?ot::rail::tozai::archZ(BranchLine.local(B)):MidRise);
                        Slot.Instances[TC_PaleBlue].Emplace(
                            FRotator(float(std::atan2(Z1-Z0,Axis.length())/ot::rail::Rad),float(Axis.degrees()),0),
                            FVector(float(Q.x),float(Q.y),float((Z0+Z1)*.5))*100.f,
                            FVector(float(std::hypot(Axis.length(),Z1-Z0))+.16f,.78f,.91f));
                    }
                    Place(TC_PaleBlue,X,float(Y),.25f,0,12.65f,.68f,1.02f);
                    Place(TC_PaleBlue,X,float(Y),float(MidRise*.5),0,.24f,.26f,float(MidRise));
                    for(float Height:{.91f,1.29f})
                        Place(TC_Trim,X,float(Y-Side*.32),Height,0,12.6f,.062f,.062f);
                    for(int Post=0;Post<5;++Post)
                        Place(TC_Trim,X-5.f+Post*2.5f,float(Y-Side*.32),.95f,0,.065f,.065f,.71f);
                }
                if(H0>8.)Place(TC_PaleBlue,OffsetX(A),2.f,float(H0),0,.38f,9.1f,.47f);
            }
            if(KozuStation && Segment%4==1){
                const float Gap=float(60.*BranchLine.ramp(A-120.,680.));
                if(Gap<8.f)Place(TC_Gantry,OffsetX(A),-6.f,0,0,1.f,4.9f,1.f);
                else {
                    Place(TC_WayMast,OffsetX(A),0.f);
                    Place(TC_WayMast,OffsetX(A),-13.68f-Gap);
                    Place(TC_WayMast,OffsetX(A),9.68f+Gap);
                }
            }
            if(Wired && ToyosunaJE.rise(M)==0. && !TokyoJC.separate(M) && !KozuStation && !Across && !TozaiSpan && !Line.regionalCovered(A) && Segment%4==1 && !OldAt(A)){
                double LeftSide=BranchLine.edge(A,false)-1.32;
                double RightSide=BranchLine.edge(A,true)+1.32;
                if(BranchLine.kind()==BranchKind::NambuBranch && A<312.5){
                    namespace nb=ot::rail::industrial;
                    if(A<=225.)LeftSide=std::min(LeftSide,A<0.?-23.:nb::shitteMain(A,1)-3.5);
                    RightSide=std::max(RightSide,nb::shitteGoods(A,1)+3.32);
                }
                if(BranchLine.kind()==BranchKind::TsurumiMain && A>=2662.5 && A<5000.){
                    const double FringeTR=ot::rail::industrial::anzenFreight(A,BranchLine.opposite(A),2);
                    RightSide=std::max(RightSide,FringeTR+((A>3400. && A<3775.)?12.5:3.35));
                    if(A>=4000. && A<4150.)
                        RightSide=std::max(RightSide,ot::rail::industrial::okawaBranch(A,BranchLine.opposite(A))+3.35);
                    if(A>3487.5 && A<3537.5)LeftSide=-17.;
                }
                if(BranchLine.kind()==BranchKind::TsurumiMain && A>=5000.){
                    const double Goods=ot::rail::industrial::hamakawasakiSiding(A);
                    LeftSide=std::min(LeftSide,Goods-3.32);
                    RightSide=std::max(RightSide,Goods+3.32);
                    if(A>=5650. && A<5775.){
                        const double LinkTR=ot::rail::industrial::yard(A-ot::rail::industrial::HamaDelta,4)-ot::rail::industrial::HamaSpacing;
                        LeftSide=std::min(LeftSide,LinkTR-3.35);
                    }
                }
                if(A>=2700. && A<3050.){
                    const double ArmTR=ot::rail::industrial::asanoSplit(A);
                    if(BranchLine.kind()==BranchKind::TsurumiMain)RightSide=std::max(RightSide,ArmTR+13.4);
                    if(BranchLine.kind()==BranchKind::TsurumiSea)LeftSide=std::min(LeftSide,-ArmTR-3.45);
                }
                // A single portal spans the Sagami throat and the parallel
                // Tokaido roads until the northern curve clears the sidings.
                if(BranchLine.sagamiOrigin() && A>=-125. && A<350.)RightSide=42.+15.*ot::rail::industrial::ease((A-225.)/100.);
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
            const bool TozaiBox=(BranchLine.kind()==BranchKind::TozaiThrough || BranchLine.kind()==BranchKind::ToyoThrough) && Mid<27000.;
            // Underground terminals need the full platform envelope.
            // Keep the urban ramp clear of generic hillside portals.
            const bool CityTerminalBox=NambaEnd || (BranchLine.keiyoTokyo() &&
                TunnelPiece.contains(BranchLine.keiyoInbound()?BranchLine.info->length():0.));
            bool Wide=TozaiBox || CityTerminalBox;
            if(ot::rail::hokuhoku::active(BranchLine.kind()))
                for(const auto& LoopHH:ot::rail::hokuhoku::loops)
                    if(LoopHH.route==BranchLine.kind() && TunnelPiece.contains(LoopHH.centre))Wide=true;
            for(double CheckM=TunnelPiece.start;!Wide && CheckM<TunnelPiece.end+10.;CheckM+=10.){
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
                    const float L=TozaiBox && BranchLine.local(M)<10000.?-3.13f:float(std::min(BranchLine.edge(A,false),BranchLine.edge(B,false)))-1.13f;
                    const float Lift=float(BranchLine.upperRail(M));
                    const float R=Lift>0.f?(Lift<8.5f?2.f:3.13f):float(std::max(BranchLine.edge(A,true),BranchLine.edge(B,true)))+1.13f;
                    if(Lift>0.f){
                        const float Y=float(BranchLine.returnRoad(M));
                        const float Back=Lift<8.5f?2.22f:Y-(M>=15975. && M<16225.?8.35f:2.91f);
                        const float Outer=Y+3.05f;
                        for(float Face:{Back,Outer})if(Face==Outer || Lift>=8.5f)
                            Place(TC_Viaduct,X,Face,Lift+3.6f,0,Length,.43f,8.15f);
                        for(float Z:{Lift-.4f,Lift+7.52f})
                            Place(TC_Viaduct,X,(Back+Outer)*.5f,Z,0,Length,Outer-Back+.42f,.5f);
                        if(M>=15975. && M<16225.)
                            Place(TC_Timber,X,Y-3.5f,Lift+4.51f,0,Length-.65f,.19f,.1f);
                    }
                    Place(TC_Viaduct,X,(L+R)*.5f,8.04f,0,Length,R-L+1.73f,.77f);
                    for(float Face:{L,R}){
                        if(Lift>0.f && Lift<8.5f && Face==R){
                            Place(TC_Viaduct,X,Face,3.94f,0,Length,.24f,8.5f);
                            continue;
                        }
                        Place(TC_Viaduct,X,Face,3.94f,0,Length,.67f,8.5f);
                        Place(TC_Viaduct,X,Face,6.88f,0,Length,1.12f,.5f);
                    }
                    if(TozaiBox){
                        if(j%2==0)Place(TC_Timber,X,L+.49f,2.52f,0,1.5f,.19f,.11f);
                        if(j%2==1 && R>3.f)Place(TC_Timber,X,R-.49f,2.52f,0,1.5f,.19f,.11f);
                        // Split entrance at Nakano. Keep the divider out of turnouts.
                        const float Between=float(BranchLine.opposite(M));
                        if(M<TunnelPiece.start+75. && Between>=3.98f && Between<4.6f)
                            Place(TC_Viaduct,OffsetX(A)+.3f,Between*.5f,3.72f,0,.56f,.27f,7.9f);
                        for(float Face:{L+.53f,R-.53f}){
                            if(R<=3.f && Face>0.f)continue;
                            for(float H:{1.25f,1.5f,2.85f})Place(TC_Viaduct,X,Face,H,0,Length,.14f,.09f);
                            Place(TC_Viaduct,X,Face,3.75f,0,.21f,.42f,7.52f);
                        }
                        Place(TC_Viaduct,X,(L+R)*.5f,7.48f,0,.38f,R-L,.42f);
                    }
                    // Close the step to the next length where the box widens,
                    // or daylight shows between the two walls.
                    if(B<TunnelPiece.end-.01){
                        const double C=std::min(TunnelPiece.end,B+12.5);
                        const float NextL=TozaiBox && BranchLine.local(B)<10000.?-3.13f:float(std::min(BranchLine.edge(B,false),BranchLine.edge(C,false)))-1.13f;
                        const float NextR=float(std::max(BranchLine.edge(B,true),BranchLine.edge(C,true)))+1.13f;
                        for(const auto& Step:{std::make_pair(L,NextL),std::make_pair(R,NextR)}){
                            if(Step.first==R && (Lift>0.f || BranchLine.upperRail(C)>0.))continue;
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
                        if(TozaiBox && !FaceIndex && Side<0.f)return -3.13f;
                        return Side<0.f?float(BranchLine.edge(At,false))-1.75f:float(BranchLine.edge(At,true))+1.75f;
                    };
                    for(int n=0;n<7 && !(TozaiBox && !FaceIndex);++n){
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
                        if(TozaiBox || CityTerminalBox)continue;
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
                if(Gotemba && !Paired && PortalM>=16973. && PortalM<=19514.){
                    const float Back=FaceIndex?-1.f:1.f;
                    Place(TC_WayBrick,X+Back*1.5f,7.8f,0,FaceIndex?180.f:0.f);
                    Place(TC_Glass,X+Back*2.f,7.8f,3.1f,0,.4f,5.3f,6.7f);
                    Place(TC_LeafBush,X-Back*1.4f,7.9f,0,0,1.f,1.2f,.8f);
                }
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
        if(ot::rail::hokuhoku::active(BranchLine.kind())){
#include "BuildHokuhokuLoops.inl"
        }
        for(size_t i=0;i<Stops.size();++i){
            const double At=Path.cumulativeM[size_t(Stops[i].vertex)];
            if(!BranchLine.at(At))continue;
            for(int Approach=0;Approach<2;++Approach){
                if(!i && Approach)continue;
                if(FujiTerminal && std::abs(At-FujiMark)<.5 && bool(Approach)==FujiLeaves)continue;
                const double M=At+(Approach?-390.:36.);
                if(!Within(M) || M>LastRail || M<FirstRail || Line.Gates.airportBore(M))continue;
                const bool Under=Line.regionalCovered(M);
                // The starting signal of a dead-end road would stand past the buffers.
                if(!Approach && At==BranchLine.refugeStop())continue;
                Place(TC_Signal,OffsetX(M),Under?-2.04f:-2.33f,0,0,1,1,Under?.73f:1.f);
                Slot.Heads.Add(FTileSlot::FHead{Slot.Instances[TC_Signal].Last(),M,false,int(i),bool(Approach)});
            }
        }
#include "Industrial.inl"
#include "BuildBranchStations.inl"
#include "BuildBranchLand.inl"
        if(Line.ebinaThrough() && TileStartM>=-500. && TileStartM<1000.){
#include "EbinaLandscape.inl"
        }
        }
