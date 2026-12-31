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
        if(M>=675. && M<2412.5)ExtraTrack(nb::freightUp);
        if(M>=675. && M<1800.)ExtraTrack(nb::freightDown);
        if(M>=1550. && M<2300.)ExtraTrack(nb::bypass);
        if(M>=3375. && M<4350.){
            for(int r=0;r<2;++r)ExtraTrack([&](double m){return nb::way(m,r);});
        }
        if(M>=3900. && M<4500.){
            // Connection to the freight yard beyond the passenger buffer.
            ExtraTrack([](double m){return ot::rail::industrial::yard(m,0);});
            for(int r=1;r<5;++r)if(M>4025.+50.*(r-1))
                ExtraTrack([&](double m){return nb::yard(m,r);},false);
            if(q%4==0 && M>=4175.)Place(TC_Shed,OffsetX(M),-45.f,0,180.f,1.25f,1.44f,1.22f);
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
if(BranchLine.kind()==BranchKind::TsurumiMain){
    namespace tr=ot::rail::industrial;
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
        if(M<5325. || M>7250. || (M>6562.5 && M<6587.5))continue;
        for(double D:{A,M})Chord(TC_WayTrack,D,D+6.25,tr::tsurumiFreight(D),tr::tsurumiFreight(D+6.25),6.25,.052);
    }
    if(Within(tr::OgimachiStop))Place(TC_WayStop,OffsetX(tr::OgimachiStop+tr::BufferGap),0,0,180.f);
}
// Model both station entrances from either service. The running track and
// its own platform come from BuildBranch; the adjacent station is scenery.
if(BranchLine.kind()==BranchKind::NambuBranch || BranchLine.kind()==BranchKind::TsurumiMain){
    namespace nb=ot::rail::industrial;
    const bool FromNB=BranchLine.kind()==BranchKind::NambuBranch;
    const double Reference=FromNB?nb::HamaStop:5260.;
    if(Within(Reference)){
        const float StopX=OffsetX(Reference);
        const float NambuY=FromNB?0.f:-65.16f;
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
        Place(TC_WayRoad,StopX+45.f,NambuY+26.f,.04f,90.f,2.f,.85f,1.f);
        Place(TC_Viaduct,StopX+18.f,NambuY+6.f,8.31f,0,5.85f,102.f,1.16f);
        for(float Y:{-37.f,-8.6f,6.f,25.f,56.f})
            Place(TC_Viaduct,StopX+18.f,NambuY+Y,3.9f,0,1.28f,1.32f,7.8f);
        // Separate Tsurumi passenger island, south of the terminal.
        if(FromNB)for(int q=-6;q<7;++q){
            const double A=Reference+25.*q;
            for(float Y:{65.16f,74.84f}){
                Chord(TC_Track,A,A+25.,Y,Y,25.,.05);
                Chord(TC_WayWire,A,A+25.,Y,Y,12.5,.022);
            }
            if(q%2==0)Place(TC_Gantry,StopX+25.f*q,66.f,0,0,1.f,1.54f,1.f);
        }
        if(FromNB)for(int q=-1;q<=2;++q){
            const double A=Reference+20.*q-10.;
            Chord(TC_Platform,A,A+20.,70.,70.,20.,.17,0,true);
            Chord(TC_Shelter,A,A+20.,70.,70.,20.,.13,0,true);
        }
        Place(TC_Render,StopX+30.f,NambuY+54.f,2.04f,0,12.f,7.f,4.08f);
        Place(TC_Viaduct,StopX+30.f,NambuY+62.f,7.6f,0,4.8f,19.f,.54f);
        for(float Y:{54.f,70.f})Place(TC_Viaduct,StopX+30.f,NambuY+Y,4.18f,0,1.05f,1.04f,6.4f);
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
