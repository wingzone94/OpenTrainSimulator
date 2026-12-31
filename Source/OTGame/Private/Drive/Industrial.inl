// Station-independent ownership of freight and passenger alignments. A
// freight pair is not a third/fourth track on the shared double-track section.
if(BranchLine.kind()==BranchKind::NambuBranch){
    namespace nb=ot::rail::industrial;
    for(int q=0;q<40;++q){
        const double A=TileStartM+q*12.5,B=A+12.5,M=A+6.25;
        auto ExtraTrack=[&](auto SideAt,bool Wire=true){
            Chord(TC_WayTrack,A,M,SideAt(A),SideAt(M),6.25,.052);
            Chord(TC_WayTrack,M,B,SideAt(M),SideAt(B),6.25,.052);
            if(Wire)Chord(TC_WayWire,A,B,SideAt(A),SideAt(B),12.5,.022);
        };
        if(M>=-500. && M<600.){
            for(int r=0;r<2;++r)ExtraTrack([&](double m){return nb::shitteMain(m,r);});
            if(M<312.5)ExtraTrack([](double m){return nb::shitteGoods(m,0);});
            if(M>=-287.5 && M<187.5)ExtraTrack([](double m){return nb::shitteGoods(m,1);});
            if(M>=25. && M<150.)ExtraTrack([](double m){
                return nb::shitteMain(m,0)*nb::ease((150.-m)/125.);
            });
            if(M>=150.){
                // The main line leaves on its own deck, not a widening
                // common viaduct under the full gap between both routes.
                const double U=nb::shitteMain(A,0)-2.16,V=nb::shitteMain(B,0)-2.16;
                Chord(TC_Viaduct,A,B,U,V,1.,.45,-.77f,true,false,1.26f);
                auto& DeckNB=Slot.Instances[TC_Viaduct].Last();
                DeckNB.SetScale3D(FVector(DeckNB.GetScale3D().X,11.34f,1.26f));
                if(q%2==0)Place(TC_Viaduct,OffsetX(M),float(nb::shitteMain(M,0)-2.16),-4.35f,0,1.65f,6.4f,6.36f);
            }
            if(q%4==0 && (M< -175. || M>225.))
                Place(TC_Gantry,OffsetX(M),float(nb::shitteMain(M,1)),0,0,1.f,1.08f,1.f);
            if(q%4==0 && M>=-175. && M<nb::ShitteBuffer)
                Place(TC_Gantry,OffsetX(M),-11.7f,0,0,1.f,3.43f,1.f);
        }
        if(M>=675. && M<2412.5)ExtraTrack(nb::freightUp);
        if(M>=675. && M<1800.)ExtraTrack(nb::freightDown);
        if(M>=1550. && M<2300.)ExtraTrack(nb::bypass);
        if(M>=3375. && M<4350.){
            for(int r=0;r<2;++r)ExtraTrack([&](double m){return nb::way(m,r);});
        }
    }
    if(Within(0.)){
        Place(TC_WayStop,OffsetX(nb::ShitteBuffer),0.f);
        // Main-line platforms are longer and platform 1 is staggered north.
        for(int n=0;n<7;++n){
            const double West=-50.-20.*n;
            Chord(TC_Platform,West,West+20.,nb::ShitteSide,nb::ShitteSide,20.,.14,0,true);
            if(n>=1 && n<=5)Chord(TC_Shelter,West,West+20.,nb::ShitteSide,nb::ShitteSide,20.,.1,0,true);
            if(n>=4){
                const double IslandM=-10.-20.*n;
                Chord(TC_Platform,IslandM,IslandM+20.,nb::ShitteIsland,nb::ShitteIsland,20.,.14,0,true);
                if(n<6)Chord(TC_Shelter,IslandM,IslandM+20.,nb::ShitteIsland,nb::ShitteIsland,20.,.1,0,true);
                Place(TC_Trim,OffsetX(IslandM+10.),-1.95f,1.93f,0,20.f,.08f,1.19f);
            }
        }
        Place(TC_Render,OffsetX(-68.),-26.f,-5.6f,0,19.f,11.f,4.13f);
    }
    // Independent lower railways. Keep one rigid world transform per
    // crossing so that their tracks do not follow the upper curve.
    for(double UnderM:{nb::TokaidoUnder,nb::KeikyuUnder})if(Within(UnderM)){
        const bool KeikyuNB=UnderM==nb::KeikyuUnder;
        const auto LowerNB=Line.at(UnderM);
        const auto LowerOriginNB=LowerNB.p-TileOrigin;
        const FTransform LowerPoseNB(FRotator(0,float(LowerNB.axis.degrees())+90.f,0),
            FVector(float(LowerOriginNB.x),float(LowerOriginNB.y),float(Line.height(UnderM))-7.5f)*100.f);
        auto UnderPartNB=[&](int mesh,float alongNB,float offsetNB,float riseNB,float lengthNB=1.f,float spanNB=1.f,float heightNB=1.f){
            Slot.Instances[mesh].Add(FTransform(FRotator::ZeroRotator,
                FVector(alongNB,offsetNB,riseNB)*100.f,FVector(lengthNB,spanNB,heightNB))*LowerPoseNB);
        };
        const int LowerCountNB=KeikyuNB?2:4;
        for(int n=0;n<LowerCountNB;++n){
            const float Y=(n-.5f*(LowerCountNB-1))*4.3f;
            for(int j=-5;j<5;++j){
                UnderPartNB(TC_Track,j*25.f,Y,0.f,1.003f);
                UnderPartNB(TC_WayWire,j*25.f,Y,0.f,2.004f);
            }
        }
        for(int j:{-2,-1,1,2}){
            for(float Y:{-11.f,11.f})UnderPartNB(TC_Trim,j*48.f,Y,3.1f,.24f,.24f,6.65f);
            UnderPartNB(TC_Trim,j*48.f,0,6.33f,.3f,22.5f,.36f);
        }
        if(KeikyuNB)for(float Y:{-6.99f,6.99f})for(int j=-4;j<4;++j){
            UnderPartNB(TC_Platform,j*20.f+10.f,Y,0.f);
            if(j<=-2 || j>=2)UnderPartNB(TC_Shelter,j*20.f+10.f,Y,0.f);
        }
    }
    if(Within(nb::OdaCrossing)){
        // The Hama-bound platform comes first. Only rail-compatible panels
        // cross the tracks; a street mesh has a continuous roadside barrier.
        const float X=OffsetX(nb::OdaCrossing);
        const float Gap=float(nb::returnRoad(nb::OdaCrossing));
        Place(TC_WayDeck,X,0.f);
        Place(TC_WayDeck,X,Gap);
        Place(TC_WayDeck,X,.5f*Gap,-.024f,0,1.f,(Gap-3.85f)/3.95f,1.f);
        Place(TC_WayGate,X,-1.985f,0,180.f);
        Place(TC_WayGate,X,Gap+1.985f);
    }
}
if(BranchLine.kind()==BranchKind::TsurumiMain || BranchLine.kind()==BranchKind::TsurumiSea){
    namespace asn=ot::rail::industrial;
    const bool SeaTR=BranchLine.kind()==BranchKind::TsurumiSea;
    const auto MainBaseTR=[&](double m){return SeaTR?-asn::asanoSplit(m):0.;};
    const auto SeaBaseTR=[&](double m){return SeaTR?0.:asn::asanoSplit(m);};
    for(int j=0;j<40;++j){
        const double A=TileStartM+j*12.5,B=A+12.5;
        if(A<2712.5 || A>=3287.5)continue;
        for(int r=0;r<2;++r){
            const auto OffsetTR=[&](double m){
                return SeaTR?MainBaseTR(m)+r*asn::asanoMainUp(m):SeaBaseTR(m)+r*4.;
            };
            for(double D:{A,A+6.25})Chord(TC_WayTrack,D,D+6.25,OffsetTR(D),OffsetTR(D+6.25),6.25,.052);
            Chord(TC_WayWire,A,B,OffsetTR(A),OffsetTR(B),12.5,.022);
        }
        if(SeaTR){
            const auto AsanoGoodsTR=[&](double m){return MainBaseTR(m)+asn::anzenFreight(m,asn::asanoMainUp(m),0);};
            for(double D:{A,A+6.25})Chord(TC_WayTrack,D,D+6.25,AsanoGoodsTR(D),AsanoGoodsTR(D+6.25),6.25,.052);
        }
    }
    if(Within(3000.)){
        for(int j=0;j<4;++j){
            const double A=2990.-j*20.,B=A+20.;
            for(int r=0;r<(SeaTR?1:2);++r){
                const auto SlabTR=[&](double m){return SeaTR?MainBaseTR(m)+4.84:SeaBaseTR(m)+(r?8.84:-4.84);};
                Chord(TC_Platform,A,B,SlabTR(A),SlabTR(B),20.,.17,0,true);
                if(j==1 || j==2)Chord(TC_Shelter,A,B,SlabTR(A),SlabTR(B),20.,.13,0,true);
            }
        }
        const float MainYTR=float(MainBaseTR(3000.));
        Place(TC_Render,OffsetX(3000.),MainYTR+21.7f,1.65f,0,12.f,7.4f,3.7f);
        Place(TC_RedRoof,OffsetX(3000.),MainYTR+21.7f,3.63f,0,13.f,8.7f,.33f);
        Place(TC_Glass,OffsetX(3000.)+6.07f,MainYTR+21.7f,1.77f,0,.12f,6.1f,1.54f);
        // Track 2 and the freight road lead to the island. The separate
        // west-end foot crossing links the two side platforms.
        for(float Y:{9.68f,14.28f})Place(TC_WayDeck,OffsetX(3017.5),float(MainBaseTR(3017.5))+Y,0,0,.42f);
        for(float Y:{0.f,4.f})Place(TC_WayDeck,OffsetX(2922.5),float(SeaBaseTR(2922.5))+Y,0,0,.42f);
    }
}
if(BranchLine.kind()==BranchKind::TsurumiMain){
    namespace tr=ot::rail::industrial;
    if(Within(tr::AnzenWalk)){
        // Only track 1 separates the north ticket office from the island.
        const float WalkX=OffsetX(tr::AnzenWalk);
        Place(TC_WayDeck,WalkX,0.f,0,0,.42f);
        Place(TC_Pave,WalkX,-4.41f,.09f,0,2.66f,4.87f,.26f);
        Place(TC_Pave,WalkX,3.88f,.09f,0,2.66f,3.86f,.26f);
        for(int n=0;n<7;++n){
            const float H=.16f*(n+1);
            Place(TC_Viaduct,WalkX+1.44f+.34f*n,4.84f,.22f+.5f*H,0,.35f,1.92f,H);
        }
        for(float Y:{-2.38f,2.38f}){
            Place(TC_Trim,WalkX-1.35f,Y,.8f,0,.17f,.17f,1.39f);
            Place(TC_Trim,WalkX+1.35f,Y,.8f,0,.17f,.17f,1.39f);
        }
        Place(TC_Render,WalkX,-10.64f,1.71f,0,13.8f,8.13f,3.65f);
        Place(TC_RedRoof,WalkX,-10.64f,3.68f,0,15.26f,9.21f,.33f);
        Place(TC_Glass,WalkX,-6.52f,1.82f,0,7.94f,.13f,1.83f);
        Place(TC_Shed,WalkX+76.f,44.f,0,180.f,.92f,1.f,1.f);
    }
    // Musashi-Shiraishi has an in-station foot crossing at the Anzen end.
    // At Showa the road crosses both single tracks before their junction.
    for(double CrossingM:{4115.,6430.})if(Within(CrossingM)){
        const bool Showa=CrossingM>6000.;
        const float LeftY=Showa?float(tr::tsurumiFreight(CrossingM)):0.f;
        const float RightY=Showa?0.f:float(BranchLine.opposite(CrossingM));
        const float X=OffsetX(CrossingM);
        const float Across=Showa?1.f:.42f;
        for(float Y:{LeftY,RightY})Place(TC_WayDeck,X,Y,0,0,Across);
        if(RightY-LeftY>4.1f)
            Place(TC_WayDeck,X,.5f*(LeftY+RightY),-.024f,0,Across,(RightY-LeftY-3.85f)/3.95f,1.f);
        if(Showa){
            Place(TC_WayGate,X,LeftY-1.985f,0,180.f);
            Place(TC_WayGate,X,RightY+1.985f);
        }
    }
    for(int j=0;j<40;++j){
        const double A=TileStartM+12.5*j,M=A+6.25,B=A+12.5;
        if(M>=2662.5 && M<5000.){
            auto FreightTR=[&](auto offsetTR,bool overheadTR){
                for(double D:{A,M})Chord(TC_WayTrack,D,D+6.25,offsetTR(D),offsetTR(D+6.25),6.25,.052);
                if(overheadTR)Chord(TC_WayWire,A,B,offsetTR(A),offsetTR(B),12.5,.022);
            };
            for(int r=0;r<3;++r)if(!r || (M>3225.+62.5*r && M<3975.-37.5*r))
                FreightTR([&](double m){return tr::anzenFreight(m,BranchLine.opposite(m),r);},false);
            if(M>=4000. && M<4475.)
                FreightTR([&](double m){return tr::okawaBranch(m,BranchLine.opposite(m));},true);
            // Dead-end yard south of the through freight roads.
            for(int r=1;r<=2;++r){
                const double StartTR=3375.+50.*r,EndTR=3775.-25.*r;
                const auto YardTR=[&](double m){
                    double y=tr::anzenFreight(m,BranchLine.opposite(m),2);
                    for(int n=1;n<=r;++n)y+=4.6*tr::ease((m-3375.-50.*n)/112.5);
                    return y;
                };
                if(M>StartTR && M<EndTR)FreightTR(YardTR,false);
                if(B==EndTR)Place(TC_WayStop,OffsetX(B),float(YardTR(B)),0,180.f);
            }
        }
        if(M<5000. || M>7250. || (M>6562.5 && M<6587.5))continue;
        for(double D:{A,M})Chord(TC_WayTrack,D,D+6.25,tr::tsurumiFreight(D),tr::tsurumiFreight(D+6.25),6.25,.052);
        if(M>5125. && M<5912.5)for(double D:{A,M})
            Chord(TC_WayTrack,D,D+6.25,tr::hamakawasakiSiding(D),tr::hamakawasakiSiding(D+6.25),6.25,.052);
    }
    if(Within(tr::OgimachiStop))Place(TC_WayStop,OffsetX(tr::OgimachiStop+tr::BufferGap),0,0,180.f);
}
// Model both station entrances from either service. The running track and
// its own platform come from BuildBranch; the adjacent station is scenery.
if(BranchLine.kind()==BranchKind::NambuBranch || BranchLine.kind()==BranchKind::TsurumiMain){
    namespace nb=ot::rail::industrial;
    const bool FromNB=BranchLine.kind()==BranchKind::NambuBranch;
    const double Reference=FromNB?nb::HamaStop:nb::TsurumiHama;
    const float NambuY=FromNB?0.f:-float(nb::HamaSpacing);
    // Render the same lead and freight ladder in both approach frames.
    for(int j=0;j<40;++j){
        const double A=TileStartM+j*12.5,B=A+12.5;
        const double OriginNB=FromNB?0.:nb::HamaDelta;
        const double YdM=A+6.25-OriginNB;
        if(YdM<nb::YardStart || YdM>=nb::YardEnd)continue;
        for(int r=0;r<=4;++r){
            if(r && (YdM<=nb::fanStart(r) || YdM>=nb::fanEnd(r)))continue;
            const auto RailNB=[&](double m){return NambuY+nb::yard(m-OriginNB,r);};
            for(double D:{A,A+6.25})Chord(TC_WayTrack,D,D+6.25,RailNB(D),RailNB(D+6.25),6.25,.052);
            if(!r){
                Chord(TC_WayWire,A,B,RailNB(A),RailNB(B),12.5,.022);
                if(j%4==0 && YdM>4125. && YdM<4500.)
                    Place(TC_WayMast,OffsetX(A),float(RailNB(A)));
            }
        }
        if(j%4==0 && YdM>=4175. && YdM<4425.)Place(TC_Shed,OffsetX(A),NambuY-49.f,0,180.f,1.25f,1.44f,1.22f);
        if(FromNB)for(double D:{A,A+6.25}){
            const double T=D+nb::HamaDelta;
            Chord(TC_WayTrack,D,D+6.25,nb::HamaSpacing+nb::tsurumiFreight(T),nb::HamaSpacing+nb::tsurumiFreight(T+6.25),6.25,.052);
            if(T>=5125.)Chord(TC_WayTrack,D,D+6.25,nb::HamaSpacing+nb::hamakawasakiSiding(T),nb::HamaSpacing+nb::hamakawasakiSiding(T+6.25),6.25,.052);
        }
    }
    if(Within(Reference)){
        const float StopX=OffsetX(Reference);
        // Non-running former platform 1. Keep the old bed behind the screen.
        Place(TC_Gravel,StopX-33.f,NambuY-9.68f,-.14f,0,72.f,3.47f,.2f);
        if(!FromNB){
            for(int j=-12;j<=0;++j){
                const double A=Reference+j*12.5,B=std::min(A+12.5,Reference+nb::BufferGap);
                Chord(TC_WayTrack,A,B,NambuY,NambuY,6.25,.052);
                Chord(TC_WayWire,A,B,NambuY,NambuY,12.5,.022);
            }
            for(int j=0;j<4;++j){
                const double A=Reference-10.-20.*j;
                Chord(TC_Platform,A,A+20.,NambuY-4.84,NambuY-4.84,20.,.17,0,true);
                if(j>0)Chord(TC_Shelter,A,A+20.,NambuY-4.84,NambuY-4.84,20.,.13,0,true);
            }
        }
        Place(TC_WayStop,StopX+float(nb::BufferGap),NambuY,0,180.f);
        for(int j=0;j<4;++j){
            Place(TC_PaleBlue,StopX-j*20.f,NambuY-7.64f,1.97f,0,20.1f,.13f,1.39f);
            Place(TC_Fence,StopX-j*12.5f,NambuY+3.04f);
        }
        Place(TC_Render,StopX+17.f,NambuY-2.f,2.f,0,11.8f,10.4f,4.f);
        Place(TC_Glass,StopX+10.99f,NambuY-2.f,2.09f,0,.13f,7.65f,1.55f);
        Place(TC_Viaduct,StopX+17.f,NambuY-2.f,4.22f,0,13.3f,11.58f,.38f);
        // The two entrances face a street. The disused elevated structure
        // crosses above the Nambu entrance. No platform connects the stations.
        Place(TC_WayRoad,StopX+45.f,NambuY+24.f,.04f,90.f,1.8f,.85f,1.f);
        Place(TC_Viaduct,StopX+18.f,NambuY+3.5f,8.31f,0,5.85f,97.f,1.16f);
        for(float Y:{-37.f,-8.6f,6.f,25.f,50.f})
            Place(TC_Viaduct,StopX+18.f,NambuY+Y,3.9f,0,1.28f,1.32f,7.8f);
        // Separate Tsurumi passenger island, south of the terminal.
        if(FromNB)for(int q=-6;q<7;++q){
            const double A=Reference+25.*q;
            for(float Y:{65.16f,74.84f}){
                Chord(TC_Track,A,A+25.,Y,Y,25.,.05);
                Chord(TC_WayWire,A,A+25.,Y,Y,12.5,.022);
            }
            if(q%2==0){
                const double LeftNB=nb::HamaSpacing+nb::hamakawasakiSiding(A+nb::HamaDelta)-3.45;
                const double SpanNB=(78.35-LeftNB)/10.652;
                Place(TC_Gantry,StopX+25.f*q,float(LeftNB+3.326*SpanNB),0,0,1.f,float(SpanNB),1.f);
            }
        }
        if(FromNB)for(int q=-1;q<=2;++q){
            const double A=Reference+20.*q-10.;
            Chord(TC_Platform,A,A+20.,70.,70.,20.,.17,0,true);
            Chord(TC_Shelter,A,A+20.,70.,70.,20.,.13,0,true);
        }
        Place(TC_Render,StopX+30.f,NambuY+47.f,2.04f,0,12.f,7.f,4.08f);
        Place(TC_Viaduct,StopX+30.f,NambuY+58.5f,8.5f,0,4.8f,26.f,.54f);
        for(float Y:{47.f,70.f})Place(TC_Viaduct,StopX+30.f,NambuY+Y,4.68f,0,1.05f,1.04f,7.4f);
    }
}
if(BranchLine.sagamiOrigin() && Within(0.)){
    // Anchor all four Tokaido roads in a common tangent. They run east
    // towards Tsujido instead of following the Sagami line's northward bend.
    namespace yard=ot::rail::industrial;
    const auto Basis=Line.at(0.);
    const auto Fixed=[&](int Ch,double x,double y,double z=0.,float sx=1,float sy=1,float sz=1){
        const auto P=Basis.local({x,y})-TileOrigin;
        Slot.Instances[Ch].Emplace(FRotator(0,float(Basis.axis.degrees()),0),
            FVector(float(P.x),float(P.y),float(Line.height(0.)+z))*100.f,FVector(sx,sy,sz));
    };
    for(int j=-17;j<36;++j){
        const double x=j*25.;
        for(double y:yard::ChigasakiTracks){
            Fixed(TC_Track,x,y,0,1.004f);
            Fixed(TC_WayWire,x,y,0,2.004f);
        }
        if(j%2==0 && (x< -125. || x>=350.)){
            const double Left=x>=350. && x<=675.?-3.1:10.65;
            const double Scale=(41.8-Left)/10.652;
            Fixed(TC_Gantry,x,Left+3.326*Scale,0,1.f,float(Scale),1.f);
        }
        if(j%3==0 && j>=14 && j<27)Fixed(TC_Shed,x,-15.,0,1.18f,1.28f,1.16f);
    }
    // Fan out from the freight side of the yard, with the last siding
    // opening only after both Sagami routes have turned north.
    for(int n=0;n<3;++n){
        const double Start=75.+150.*n,End=675.-25.*n;
        const double Target=9.7-4.43*n,SourceY=n?Target+4.43:yard::ChigasakiTracks[0];
        const auto Lane=[&](double x){return SourceY+(Target-SourceY)*yard::ease((x-Start)/125.);};
        for(double x=Start;x<End;x+=12.5){
            const auto U=Basis.local({x,Lane(x)}),D=Basis.local({x+12.5,Lane(x+12.5)})-U;
            const auto P=U-TileOrigin;
            Slot.Instances[TC_WayTrack].Emplace(FRotator(0,float(D.degrees()),0),
                FVector(float(P.x),float(P.y),float(Line.height(0.)))*100.f,FVector(float((D.length()+.045)/6.25),1.f,1.f));
        }
        const auto P=Basis.local({End,Target})-TileOrigin;
        Slot.Instances[TC_WayStop].Emplace(FRotator(0,float(Basis.axis.degrees())+180.f,0),
            FVector(float(P.x),float(P.y),float(Line.height(0.)))*100.f,FVector(1.f,1.f,1.f));
    }
    for(int r=0;r<2;++r)for(int j=0;j<(r?16:11);++j){
        const double x=(r?33.:4.)-20.*j;
        Fixed(TC_Platform,x,yard::ChigasakiPlatforms[r]);
        if(j>0 && j<(r?15:10))Fixed(TC_Shelter,x,yard::ChigasakiPlatforms[r]);
    }
    Fixed(TC_Viaduct,-62.,20.,8.4,23.f,46.f,.7f);
    Fixed(TC_Render,-62.,20.,10.9,22.f,45.f,4.3f);
    for(double y:{4.84,yard::ChigasakiPlatforms[0],yard::ChigasakiPlatforms[1]}){
        Fixed(TC_Viaduct,-62.,y,4.72,1.1f,.96f,7.f);
        Fixed(TC_Glass,-50.8,y,11.1,.2f,11.f,1.58f);
    }
}
