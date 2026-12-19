    // The 25 m sections meet at a shared datum, independent of the 500 m origin.
    // x is route distance. The Tsurumi bridge crosses the whole track fan.
    if (!bGallery && City.active() && !Tunnel) {
        for (int n=0;n<20;++n) {
            const float X=n*25.f;
            const double M=TileStartM+X;
            const double Y=M-City.yokohama,K=M-City.kosugi;
            if (Y>=0 && Y<2350.) {
                for (float Side:{18.f,22.6f})Place(TC_Track,X,Side,0,0,1,1.31f);
                if (!(n%2)) {
                    Place(TC_Line,X,18.f,0,0,1,1.15f);
                    Place(TC_Gantry,X+5,18.f,0,0,1,1.15f);
                }
            }
            if (Y>=3000 && Y<4400) {
                for (float Side:{19.f,23.f,27.f,31.f})Place(TC_Track,X,Side);
                if (n%4==0) Place(TC_Shed,X,43.f,0,180.f,1.05f,1.12f,1.24f);
            }
            if (K>=-600 && K<2250.) {
                using CityAxis=ot::traffic::City;
                const double U=CityAxis::deckY(K),V=CityAxis::deckY(K+25.);
                const double Z=CityAxis::deckZ(K),Rise=CityAxis::deckZ(K+25.)-Z;
                const float Yaw=FMath::RadiansToDegrees(float(std::atan2(V-U,25.)));
                const float Pitch=FMath::RadiansToDegrees(float(std::atan2(Rise,25.)));
                const auto Frame=Line.at(M);
                const auto P=Frame.lateral(U)-TileOrigin;
                Slot.Instances[TC_TokyoDeck].Emplace(FRotator(Pitch,float(Frame.axis.degrees())+Yaw,0),
                    FVector(float(P.x),float(P.y),float(Z))*100.f,
                    FVector(float(std::sqrt(625.+(V-U)*(V-U)+Rise*Rise)/25.),1,1));
                if ((U< -7. || U>20.) && !(n%2))Place(TC_TokyoPier,X,float(U),float(Z),Yaw);
            }
        }
        const float CrossX=float(City.yokohama+2350.-TileStartM);
        if (CrossX>=0 && CrossX<500) {
            for (int j=-9;j<=8;++j) {
                Place(TC_TokyoDeck,CrossX,j*25.f,9.f,90.f);
                if (j!=0 && j!=1)Place(TC_TokyoPier,CrossX,j*25.f,9.f,90.f);
            }
        }
    }
