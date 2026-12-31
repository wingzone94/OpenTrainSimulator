        // Cab video 00:34–01:06. Work from the platform end in both
        // directions, outside a four metre running-way clearance envelope.
        const float OutSO=Line.fromEbina()?1.f:-1.f;
        auto EbinaRail=[&](float d){return 2.f+OutSO*(d-2.f);};
        auto EbinaX=[&](double x){return Line.ebinaM(x);};
        auto OwnEbina=[&](double x){return EbinaX(x)>=TileStartM && EbinaX(x)<TileStartM+500.;};
        for(int i=0;i<20;++i) {
            const float X=i*25.f+12.5f;
            const double M=TileStartM+X;
            const float E=float(Line.ebinaM(M));
            // Beyond the station throat the tracks turn into a cutting. The
            // yard lies to the driver's left on departures towards Yokohama.
            if(E<350.f) {
                for(int track=0;track<5;++track) {
                    for(int k=0;k<4;++k) {
                        const double A=M-12.5+6.25*k;
                        auto Spur=[&](double a){return Line.yardTrack(a,track);};
                        Chord(TC_WayTrack,A,A+6.25,Spur(A),Spur(A+6.25),6.25,.04);
                        if(k%2==0)Chord(TC_WayWire,A,A+12.5,Spur(A),Spur(A+12.5),12.5,.025);
                    }
                }
                if(!(i%2)) {
                    // TC_Gantry spans -3.326 to +7.326 m at its native width.
                    // Anchor both feet explicitly, never across a running road.
                    const double WestFoot=Line.yardTrack(M,4)-OutSO*3.1;
                    const double EastFoot=Line.yardTrack(M,0)+OutSO*3.1;
                    const float SpanY=float(std::abs(EastFoot-WestFoot)/10.652);
                    Place(TC_Gantry,X,float(WestFoot+3.326*SpanY*OutSO),0,
                        OutSO>0?0.f:180.f,1.f,SpanY,1.f);
                }
                for(float dx:{-6.25f,6.25f}){
                    const double At=M+dx;
                    Place(TC_Fence,X+dx,float(OutSO>0?-4.9:Line.opposite(At)+4.9));
                }
                if(i%3==1)Place(TC_Shed,X,EbinaRail(-57.f),0,0,1.23f,1.64f,1.37f);
            }
            if(E>=15.f && E<218.f) {
                const float RiseSO=FMath::Clamp((E-60.f)/151.f,0.f,1.f);
                Place(TC_WayBank,X,EbinaRail(9.55f),-.16f,OutSO>0?0.f:180.f,1.f,.84f,.077f+RiseSO*1.18f);
                // Interpolate along the actual ramp. Stepping the height once
                // per 25 m used to leave a gap between adjacent road slabs.
                for(int k=0;k<2;++k){
                    const double Start=M+k*12.5-12.5,Finish=Start+12.5;
                    const auto U=Line.point(Start,EbinaRail(17.4f)),V=Line.point(Finish,EbinaRail(17.4f));
                    const auto Centre=(U+V)*.5-TileOrigin;
                    auto Ramp=[&](double n){return .34+9.52*ot::rail::ramp(std::clamp((Line.ebinaM(n)-32.)/187.,0.,1.));};
                    const double Up=Ramp(Finish)-Ramp(Start),Run=(V-U).length();
                    Slot.Instances[TC_WayRoad].Emplace(
                        FRotator(float(std::atan2(Up,Run)/ot::rail::Rad)*OutSO,float((V-U).degrees())+(OutSO>0?0.f:180.f),0),
                        FVector(float(Centre.x),float(Centre.y),float((Ramp(Start)+Ramp(Finish))*.5))*100.f,
                        FVector(float((std::hypot(Run,Up)+.244)/25.56),1.04f,1.f));
                }
            }
            for(int side:{-1,1}) {
                const float Turn=OutSO*side>0?0.f:180.f;
                auto LatSO=[&](float d){return EbinaRail(side>0?4.f+d:-d);};
                if(side<0 && E<350.f)continue;
                const float RoofSO=ot::scenery::review::detail(int(E/25.f),side,351);
                if(E<115.f) {
                    Place(i%3==2?TC_Apart:TC_HomeA+int32(RoofSO*3.f),X,LatSO(E<12.f?27.f:29.f),0,Turn,
                          1.02f,1.07f,i%3==2?.77f:1.15f);
                } else if(E>240.f) {
                    const float Rise=(E<515.f?1.f:E<730.f?.64f:.35f);
                    Place(TC_WayBank,X,LatSO(4.8f),-.09f,Turn,1.015f,1.11f,Rise);
                    Place(TC_HomeA+Rng.RandRange(0,2),X-3,LatSO(16.4f),5.54f*Rise-.13f,Turn,1.f,.86f,.93f+.16f*RoofSO);
                    if(i%2==0)Place(TC_Shed,X,LatSO(34.f),0,Turn);
                }
                if(ActiveQuality.Foliage) {
                    Place(TC_LeafSedge,X,LatSO(4.77f),-.12f,Turn,1.5f,1.07f,.69f);
                    if(i%3==0 && E>250.f){
                        const float CrownSO=ot::scenery::review::detail(int(E/25.f),side,352);
                        Place(CrownSO<.43f?TC_LeafElm:TC_LeafOak,X+4,LatSO(21.f),.55f,Turn,
                              .91f,.91f,1.f+.08f*CrownSO);
                    }
                }
                if(E>=64.f && E<222.f && side>0){
                    Place(TC_Fence,X-6.25f,LatSO(5.28f));
                    Place(TC_Fence,X+6.25f,LatSO(5.28f));
                }
            }
        }
        for(double X:{66.,113.})if(OwnEbina(X)) {
            for(int k=0;k<8;++k) {
                const double A=Line.ebinaM(X)+6.25*(k-4);
                auto LinkSO=[&](double m) {
                    const double f=(Line.ebinaM(m)-X+25.)/50.;
                    return EbinaRail(float((X<90.?f:1.-f)*4.));
                };
                Chord(TC_WayTrack,A,A+6.25,LinkSO(A),LinkSO(A+6.25),6.25,.042);
            }
        }
        if(OwnEbina(220.))Place(TC_WayFlyover,float(EbinaX(220.)-TileStartM),2.f,.58f,-7.f);
        for(int side:{-1,1})for(int i=0;i<3;++i)
            Place(TC_Hill,75.f+168.f*i,EbinaRail(side*151.f),-1.f,side>0?0.f:180.f,1.6f,1.37f,1.11f);
