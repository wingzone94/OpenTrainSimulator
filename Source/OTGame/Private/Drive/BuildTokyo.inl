    // The 25 m sections meet at a shared datum, independent of the 500 m origin.
    // x is route distance. The Tsurumi bridge crosses the whole track fan.
    if (!bGallery && City.active() && !Tunnel) {
        for (int n=0;n<20;++n) {
            const float X=n*25.f;
            const double M=TileStartM+X;
            const double Y=M-City.yokohama,K=M-City.kosugi;
            if (Y>=-600. && Y<2350.) {
                for (float Side:{18.f,22.6f}) {
                    Chord(TC_Track,M,M+25.,Line.Surface.track(M,Side),Line.Surface.track(M+25.,Side),25.,.081);
                    auto& Section=Slot.Instances[TC_Track].Last();
                    const auto Scale=Section.GetScale3D();
                    Section.SetScale3D(FVector(Scale.X,1.31f,1.f));
                }
                if (!(n%2)) {
                    for(double YK:{18.,22.6})for(int j=0;j<4;++j){
                        const double A=M+12.5*j;
                        Chord(TC_WayWire,A,A+12.5,Line.Surface.track(A,YK),Line.Surface.track(A+12.5,YK),12.5,.028);
                    }
                    if(!Line.Surface.at(M+5.))Place(TC_Gantry,X+5,18.f,0,0,1,1.15f);
                }
            }
            if (Y>=3000 && Y<4400) {
                for (float Side:{19.f,23.f,27.f,31.f})Chord(TC_Track,M,M+25.,Line.Surface.track(M,Side),Line.Surface.track(M+25.,Side),25.,.088);
                if (n%4==0) Place(TC_Shed,X,43.f,0,180.f,1.05f,1.12f,1.24f);
            }
            if (K>=-600 && K<(Line.longKosugi?7060.:2250.)) {
                using CityAxis=ot::traffic::City;
                const double U=CityAxis::deckY(K),V=CityAxis::deckY(K+25.);
                const double Z=CityAxis::deckZ(K);
                const double WorldZ=Line.height(M)+Z;
                const double Rise=Line.height(M+25.)+CityAxis::deckZ(K+25.)-WorldZ;
                const auto FirstPoint=Line.point(M,U);
                const auto Delta=Line.point(M+25.,V)-FirstPoint;
                const float Yaw=float(Delta.degrees()-Line.at(M).axis.degrees());
                const float Pitch=float(std::atan2(Rise,Delta.length())/ot::rail::Rad);
                const auto P=FirstPoint-TileOrigin;
                Slot.Instances[TC_TokyoDeck].Emplace(FRotator(Pitch,float(Delta.degrees()),0),
                    FVector(float(P.x),float(P.y),float(WorldZ))*100.f,
                    FVector(float((std::hypot(Delta.length(),Rise)+.18)/25.),1,1));
                if(U< -11.) {
                    if(!(n%2))Place(TC_TokyoPier,X,float(U),float(Z),Yaw);
                } else {
                    // Portal frames straddle both roads, or the platforms.
                    const bool Behind=K>=1262.;
                    const float L=Behind?-9.4f:-5.1f,R=Behind?18.4f:9.1f,Top=float(Z)-2.6f;
                    for(float C:{L,R})Place(TC_Viaduct,X,C,Top*.5f,0,1.55f,1.35f,Top);
                    const float Reach=FMath::Min(L,float(U)-5.6f);
                    Place(TC_Viaduct,X,(Reach+R)*.5f,Top+.55f,0,1.62f,R-Reach+1.4f,1.1f);
                }
            }
        }
        // The joining pair comes out of a short covered way, not from a lawn.
        const float JoinX=float(City.kosugi+ot::rail::RiverSpan::join-TileStartM);
        if(JoinX>=0 && JoinX<500) {
            const float Pair=12.5f+float(ot::rail::RiverSpan::siding(ot::rail::RiverSpan::join));
            Place(TC_Portal,JoinX+1.f,Pair,0,180.f);
            for(float Y:{-9.f,9.f})Place(TC_Viaduct,JoinX-9.f,Pair+Y,3.6f,0,19.f,9.f,7.4f);
            Place(TC_Viaduct,JoinX-9.f,Pair,8.1f,0,19.f,27.f,1.8f);
            for(int n:{-1,0,1})Place(TC_Office,JoinX-31.f,Pair+17.f*n,0,90.f,1.f,1.1f,1.2f);
        }
        const float CrossX=float(City.yokohama+2350.-TileStartM);
        if (CrossX>=0 && CrossX<500) {
            for (int j=-9;j<=8;++j) {
                Place(TC_TokyoDeck,CrossX,j*25.f,9.f,90.f);
                if (j!=0 && j!=1)Place(TC_TokyoPier,CrossX,j*25.f,9.f,90.f);
            }
        }
    }
