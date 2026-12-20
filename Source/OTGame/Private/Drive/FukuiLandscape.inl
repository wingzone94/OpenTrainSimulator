        // Dedicated Hokuriku landscape. Distances below are art direction,
        // not GIS boundaries. Layout does not depend on the current service.
        for(int SideHP:{-1,1}) {
            const float TurnHP=SideHP>0?0.f:180.f;
            const float CentreHP=SideHP>0?4.f:0.f;
            auto OffsetHP=[&](float y){return CentreHP+SideHP*y;};
            const double MidHP=TileStartM+250.;
            const bool HillsHP=MidHP<26200. || MidHP>73500.;
            const bool PortHP=MidHP<1500.;
            for(int j=0;j<20;++j) {
                const float X=12.5f+j*25;
                const double M=TileStartM+X;
                if(Line.regionalCovered(M))continue;
                const bool CityHP=std::abs(M-54000.)<920.;
                const bool DeckHP=SideHP>0 && M>=49500. && M<54000.;
                const bool VillageHP=std::any_of(std::begin(ot::game::hapi::Stops),std::end(ot::game::hapi::Stops),
                    [&](const auto& stop){return std::abs(M-stop.m)<(stop.m==35100 || stop.m==40300?850.:325.);});
                const bool FactoryHP=(M>=35800. && M<39400.);
                const bool YardHP=PortHP && SideHP>0;
                const bool StreetHP=CityHP || (VillageHP && M>=25400.) || FactoryHP;
                const float SetbackHP=DeckHP?33.f:YardHP?37.f:20.f;
                const float FacingHP=TurnHP+Rng.FRandRange(-6.f,6.f);
                if(StreetHP && !YardHP && !DeckHP) {
                    Place(TC_Margin,X,OffsetHP(7.23f),0,TurnHP);
                    for(float DX:{-6.25f,6.25f})Place(TC_Fence,X+DX,OffsetHP(8.97f));
                } else {
                    for(float DX:{-6.25f,6.25f})
                        Place(TC_WayVerge,X+DX,OffsetHP(5.6f),-.035f,TurnHP);
                }
                if(ActiveQuality.Foliage) {
                    Place(j%3?TC_LeafGrass:TC_LeafSedge,X,OffsetHP(7.41f),-.03f,TurnHP,1.8f,1.f,.85f);
                    if(j%3==1 && !YardHP)Place(TC_LeafBush,X-6,OffsetHP(8.1f),-.26f,TurnHP);
                }
                // Keep the eastern tracks visible through the first open curve.
                if(YardHP && M>=-250. && M<525.) {
                    for(float Y:{8.7f,13.3f,17.9f})for(int k=0;k<4;++k){
                        const double A=M-12.5+6.25*k;
                        Chord(TC_WayTrack,A,A+6.25,Y,Y,6.25,.044);
                    }
                    if(!(j%2))Place(TC_Gantry,X,11.2f,0,0,1.f,1.31f,1.f);
                }
                const float LotHP=SetbackHP+Rng.FRandRange(-.5f,7.f);
                if(CityHP && j%5!=1) {
                    Place(j%4?TC_Apart:TC_Office,X,OffsetHP(LotHP+6),0,FacingHP,
                        .96f,1.f,Rng.FRandRange(.61f,1.03f));
                    if(j%3==0)Place(TC_Apart,X-6,OffsetHP(58.f),0,TurnHP,1.081f,.91f,1.12f);
                } else if((FactoryHP || PortHP) && j%3==1) {
                    Place(TC_Shed,X,OffsetHP(LotHP+6),0,TurnHP,1.23f,1.38f,1.17f);
                } else if((StreetHP && j%4!=3) || (!StreetHP && j%11==1)) {
                    Place(TC_HomeA+Rng.RandRange(0,2),X+3,OffsetHP(LotHP),0,FacingHP,
                        Rng.FRandRange(.91f,1.13f),1.12f,Rng.FRandRange(.82f,1.03f));
                    if(StreetHP && j%2==0)Place(TC_HomeB,X-6,OffsetHP(LotHP+15),0,FacingHP+90.f);
                }
                if(!StreetHP && !YardHP) {
                    // Separate strips, irrigation margins and low banks leave
                    // open views from the cab across the plain.
                    const float StripHP=DeckHP?37.f:22.f;
                    for(int h=0;h<3;++h) {
                        Place(TC_WayLawn,X,OffsetHP(StripHP+25.f*h),-.209f+.018f*((j/3+h)%3),TurnHP,.988f,.958f,1.f);
                        if(!(j%4) && h<2)Place(TC_WayVerge,X-11.7f,OffsetHP(StripHP+25.f*h),-.115f,90,2.01f,.24f,.44f);
                    }
                }
                if(j%2==0 && !YardHP && !DeckHP)
                    Place(TC_Pole,X,OffsetHP(StreetHP?13.75f:9.8f),0,TurnHP);
                if(ActiveQuality.Foliage && (j%4==0 || (HillsHP && j%3==1))) {
                    const float H=Rng.FRandRange(.78f,1.5f);
                    Place(j%2?TC_LeafElm:TC_LeafOak,X-6,OffsetHP(LotHP+13.f),-.28f,FacingHP,H,H,H);
                }
            }
            for(int h=0;h<4;++h) {
                const float X=62.5f+125.f*h;
                const float NearHP=HillsHP?Rng.FRandRange(112.f,139.f):195.f;
                const float HighHP=HillsHP?Rng.FRandRange(2.1f,3.11f):Rng.FRandRange(.72f,1.54f);
                Place(TC_Hill,X,OffsetHP(NearHP),-1.27f,TurnHP,1.16f,1.04f,HighHP);
                if(h%2==0)Place(TC_Hill,X+43.f,OffsetHP(NearHP+77.f),-1.2f,TurnHP+183.f,2.08f,1.35f,HighHP*1.56f);
            }
        }
