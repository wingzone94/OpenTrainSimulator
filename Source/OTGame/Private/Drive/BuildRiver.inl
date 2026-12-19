    // One cell owns all the bearings, open bridge floor and river sheet. Each
    // 6.25 m end is evaluated on the same arc as the approach running rails.
    if(RiverCell) {
        const float X=float(RiverM-TileStartM);
        Place(TC_TamaWater,X,2.f,-8.60f);
        Place(TC_TamaShore,X,2.f,0,0);
        Place(TC_TamaShore,X,2.f,0,180,1.056f);
        for(int j=0;j<Span::sections;++j) {
            const double A=City.kosugi+Span::at(j);
            Chord(TC_TamaBed,A,A+Span::deck,0.,0.,Span::deck,.022);
            if(Span::girder(j))Chord(TC_TamaGirder,A,A+Span::deck,0.,0.,Span::deck,.042);
            if(Span::truss(j))Chord(TC_TamaTruss,A,A+25.,0.,0.,25.,.11);
            if(Span::support(j))Place(TC_TamaPier,float(A-TileStartM),0);
        }
        Place(TC_TamaPier,float(City.kosugi+Span::finish-TileStartM),0);
        // Low watercourse with a skyline behind both banks. No alpha surface,
        // reflection capture or repeated building placement in the channel.
        for(int sign:{-1,1}) for(int side:{-1,1}) {
            const auto M=Line.at(RiverM);
            const auto P=M.lateral(side*222.)+M.axis*(sign*126.)-TileOrigin;
            Slot.Instances[TC_TamaBlock].Emplace(FRotator(0,float(M.axis.degrees())+90,0),
                FVector(float(P.x),float(P.y),-.2f)*100.f,FVector(2.27f,1.18f,sign<0?1.25f:.769f));
        }
    }
    if(BankCell) {
        // Split the ground at the actual joint, keeping the large rotated
        // 500 m slabs clear of the river. Extend only below the channel bed.
        Place(TC_Ground,250.f,0.f,-11.54f,0,538.f,900.f,1.f);
        for(int b=0;b<40;++b) {
            const float X=b*12.5f+6.25f;
            if(RiverCell && Kosugi+X==Span::finish) {
                Place(TC_Ground,X+3.125f,2.f,-.751f,0,6.37f,66.f,1.f);
                continue;
            }
            if(Span::crossing(Kosugi+X))continue;
            const bool EndLake=FMath::Abs(float(Kosugi+X-Span::center))<142.f;
            Place(TC_Ground,X,2.f,-.751f,0,EndLake?12.79f:16.7f,EndLake?66.f:122.f,1.f);
            if(!EndLake)for(float Side:{-1.f,1.f})
                Place(TC_Ground,X,Side*211.f,-.87f,0,35.f,320.f,1.f);
        }
    }
