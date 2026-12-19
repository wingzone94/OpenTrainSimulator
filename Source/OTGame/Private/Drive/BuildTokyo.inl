    // The 25 m sections meet at a shared datum, independent of the 500 m origin.
    // x is route distance. The Tsurumi bridge crosses the whole track fan.
    if (!bGallery && City.active() && !Tunnel) {
        for (int n=0;n<20;++n) {
            const float X=n*25.f;
            const double M=TileStartM+X;
            const double Y=M-City.yokohama,K=M-City.kosugi;
            if (Y>=0 && Y<2350.) {
                for (float Side:{18.f,22.6f}) {
                    Chord(TC_Track,M,M+25.,Side,Side,25.,.081);
                    auto& Section=Slot.Instances[TC_Track].Last();
                    const auto Scale=Section.GetScale3D();
                    Section.SetScale3D(FVector(Scale.X,1.31f,1.f));
                }
                if (!(n%2)) {
                    Place(TC_Line,X,18.f,0,0,1,1.15f);
                    Place(TC_Gantry,X+5,18.f,0,0,1,1.15f);
                }
            }
            if (Y>=3000 && Y<4400) {
                for (float Side:{19.f,23.f,27.f,31.f})Chord(TC_Track,M,M+25.,Side,Side,25.,.088);
                if (n%4==0) Place(TC_Shed,X,43.f,0,180.f,1.05f,1.12f,1.24f);
            }
            if (K>=-600 && K<2250.) {
                using CityAxis=ot::traffic::City;
                const double U=CityAxis::deckY(K),V=CityAxis::deckY(K+25.);
                const double Z=CityAxis::deckZ(K),Rise=CityAxis::deckZ(K+25.)-Z;
                const auto FirstPoint=Line.point(M,U);
                const auto Delta=Line.point(M+25.,V)-FirstPoint;
                const float Yaw=float(Delta.degrees()-Line.at(M).axis.degrees());
                const float Pitch=float(std::atan2(Rise,Delta.length())/ot::rail::Rad);
                const auto P=FirstPoint-TileOrigin;
                Slot.Instances[TC_TokyoDeck].Emplace(FRotator(Pitch,float(Delta.degrees()),0),
                    FVector(float(P.x),float(P.y),float(Z))*100.f,
                    FVector(float((std::hypot(Delta.length(),Rise)+.036)/25.),1,1));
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
