        // Cab video 00:34–01:06. Work from the platform end in both
        // directions, outside a four metre running-way clearance envelope.
        const float OutSO=Line.ebinaOut()?1.f:-1.f;
        auto EbinaRail=[&](float d){return 2.f+OutSO*(d-2.f);};
        auto EbinaX=[&](double x){return Line.ebinaSceneM(x);};
        auto OwnEbina=[&](double x){return EbinaX(x)>=TileStartM && EbinaX(x)<TileStartM+500.;};
        for(int i=0;i<20;++i) {
            const float X=i*25.f+12.5f;
            const double M=TileStartM+X;
            const float E=float(Line.ebinaSceneM(M));
            // Outbound cab: Odakyu to the left, two island platforms,
            // a four-to-two throat, and the inspection yard beyond.
            if(E<575.f) {
                for(int track=0;track<7;++track) {
                    if(E>=ot::rail::sagami::yardEnd(track) || (track>=4 && E< -25.f))continue;
                    for(int k=0;k<4;++k) {
                        const double A=M-12.5+6.25*k;
                        auto Spur=[&](double a){
                            return ot::rail::sagami::yardRoad(Line.ebinaSceneM(a),track,
                                [&](int r){return Line.yardTrack(a,r);});
                        };
                        Chord(TC_WayTrack,A,A+6.25,Spur(A),Spur(A+6.25),6.25,.04);
                        if(k%2==0)Chord(TC_WayWire,A,A+12.5,Spur(A),Spur(A+12.5),12.5,.025);
                    }
                }
                if(!(i%2)) {
                    const int OutsideRoad=ot::rail::sagami::yardOutside(E);
                    const double WestFoot=ot::rail::sagami::yardRoad(E,OutsideRoad,
                        [&](int r){return Line.yardTrack(M,r);})-OutSO*3.6;
                    const double EastFoot=Line.yardTrack(M,0)+OutSO*3.5;
                    const float SpanY=float(std::abs(EastFoot-WestFoot)/10.652);
                    Place(TC_Gantry,X,float(WestFoot+3.326*SpanY*OutSO),0,
                        OutSO>0?0.f:180.f,1.f,SpanY,1.f);
                }
                for(float dx:{-6.25f,6.25f})
                    Place(TC_Fence,X+dx,float(Line.ebinaSide(M+dx,-4.9)));
                if(E>=0.f && E<325.f && i%3==1)
                    Place(TC_Shed,X,float(Line.yardTrack(M,6)-OutSO*16.),0,0,1.23f,1.64f,1.37f);
            }
            if(E>=15.f && E<218.f) {
                const float RiseSO=FMath::Clamp((E-60.f)/151.f,0.f,1.f);
                Place(TC_WayBank,X,EbinaRail(14.8f),-.16f,OutSO>0?0.f:180.f,1.f,.84f,.077f+RiseSO*1.18f);
                // Interpolate along the actual ramp. Stepping the height once
                // per 25 m used to leave a gap between adjacent road slabs.
                for(int k=0;k<2;++k){
                    const double Start=M+k*12.5-12.5,Finish=Start+12.5;
                    const auto U=Line.point(Start,EbinaRail(22.8f)),V=Line.point(Finish,EbinaRail(22.8f));
                    const auto Centre=(U+V)*.5-TileOrigin;
                    auto Ramp=[&](double n){return Line.height(n)+.34+9.52*ot::rail::ramp(std::clamp((Line.ebinaSceneM(n)-32.)/187.,0.,1.));};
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
                if(side<0 && E<600.f)continue;
                const float RoofSO=ot::scenery::review::detail(int(E/25.f),side,351);
                if(E<115.f) {
                    Place(i%3==2?TC_Apart:TC_HomeA+int32(RoofSO*3.f),X,LatSO(E<12.f?32.f:37.f),0,Turn,
                          1.02f,1.07f,i%3==2?.77f:1.15f);
                } else if(E>240.f) {
                    const float Rise=(E<515.f?1.f:E<730.f?.64f:.35f);
                    Place(TC_WayBank,X,LatSO(4.8f),-.09f,Turn,1.015f,1.11f,Rise);
                    Place(TC_HomeA+Rng.RandRange(0,2),X-3,LatSO(16.4f),5.54f*Rise-.13f,Turn,1.f,.86f,.93f+.16f*RoofSO);
                    if(i%2==0)Place(TC_Shed,X,LatSO(34.f),0,Turn);
                }
                if(ActiveQuality.Foliage && E>=230.f) {
                    Place(TC_LeafSedge,X,LatSO(4.77f),-.12f,Turn,1.5f,1.07f,.69f);
                    if(i%3==0 && E>250.f){
                        const float CrownSO=ot::scenery::review::detail(int(E/25.f),side,352);
                        Place(CrownSO<.43f?TC_LeafElm:TC_LeafOak,X+4,LatSO(21.f),.55f,Turn,
                              .91f,.91f,1.f+.08f*CrownSO);
                    }
                }
                if(E>=64.f && E<222.f && side>0){
                    Place(TC_Fence,X-6.25f,LatSO(9.75f));
                    Place(TC_Fence,X+6.25f,LatSO(9.75f));
                }
            }
        }
        // Three depot stubs face the fan. The Odakyu running roads
        // extend beyond the platform, so never add buffers on those four.
        if(OwnEbina(-25.))for(int TrackSO=4;TrackSO<=6;++TrackSO){
            const double AtSO=EbinaX(-25.);
            Place(TC_WayStop,float(AtSO-TileStartM),float(Line.yardTrack(AtSO,TrackSO)),0,OutSO>0?0.f:180.f);
        }
        // BuildSotetsuPlatforms handles only the Yokohama timetable.
        // Carry its same two platform-end buffers onto both through paths.
        if(Line.ebinaThrough() && OwnEbina(-206.)){
            const float EndSO=float(EbinaX(-206.)-TileStartM);
            for(float YSO:{0.f,9.68f})Place(TC_WayStop,EndSO,YSO,0,0.f);
            Place(TC_Viaduct,EndSO-9.f,4.84f,.61f,0,14.f,13.68f,1.51f);
            Place(TC_Viaduct,EndSO-9.f,4.84f,7.88f,0,15.f,14.22f,.61f);
            Place(TC_Viaduct,EndSO-9.f,4.84f,4.44f,0,.68f,.7f,6.9f);
        }
        // The Odakyu platform centre is offset towards Odawara from
        // the Sotetsu stop. Keep its bridge above the traction supply.
        if(OwnEbina(-150.)){
            for(float y:{-14.84f,-28.86f}){
                for(int bay=0;bay<11;++bay){
                    const double A=EbinaX(-260.+20.*bay),B=EbinaX(-240.+20.*bay);
                    const double L=FMath::Min(A,B),H=FMath::Max(A,B);
                    for(int ch:{int(TC_Platform),int(TC_Shelter)})
                        Chord(ch,L,H,Line.ebinaSide(L,y),Line.ebinaSide(H,y),20.,.09f,0,true);
                    if(bay%3==1)Place(TC_Bench,float((A+B)*.5-TileStartM),float(Line.ebinaSide((A+B)*.5,y)));
                }
            }
            const double Hub=EbinaX(-175.);
            const float LocalX=float(Hub-TileStartM);
            const float CentreY=float(Line.ebinaSide(Hub,-21.8));
            Place(TC_Viaduct,LocalX,CentreY,8.6f,0,27.f,35.f,.78f);
            Place(TC_Render,LocalX,CentreY,10.92f,0,26.f,34.f,3.9f);
            Place(TC_Viaduct,LocalX,CentreY,13.1f,0,29.f,36.f,.48f);
            for(float y:{-14.84f,-28.86f})for(float dx:{-9.f,9.f})
                Place(TC_Viaduct,LocalX+dx,float(Line.ebinaSide(Hub,y)),5.f,0,.72f,.72f,8.2f);
            for(float dx:{-13.12f,13.12f})Place(TC_Glass,LocalX+dx,CentreY,11.25f,0,.18f,32.f,1.94f);
        }
        // Connect the two actual running roads rather than cutting
        // diagonally through the island while the track spacing tapers.
        for(double X:{66.,113.})if(OwnEbina(X)) {
            for(int k=0;k<8;++k) {
                const double A=EbinaX(X)+6.25*(k-4);
                auto LinkSO=[&](double m) {
                    const double f=std::clamp((Line.ebinaSceneM(m)-X+25.)/50.,0.,1.);
                    return Line.ebinaSide(m,(X<90.?f:1.-f)*Line.opposite(m));
                };
                Chord(TC_WayTrack,A,A+6.25,LinkSO(A),LinkSO(A+6.25),6.25,.042);
            }
        }
        if(OwnEbina(220.))Place(TC_WayFlyover,float(EbinaX(220.)-TileStartM),2.f,.58f,-7.f);
        for(int side:{-1,1})for(int i=0;i<3;++i)
            Place(TC_Hill,75.f+168.f*i,EbinaRail(side*151.f),-1.f,side>0?0.f:180.f,1.6f,1.37f,1.11f);
