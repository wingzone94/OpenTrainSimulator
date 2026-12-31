        // Near and far cover sampled on each side every 25 m. Town limits,
        // structures and setbacks are estimates. The two runs share the scenery.
        for(int SideHP:{-1,1}) {
            const float TurnHP=SideHP>0?0.f:180.f;
            float CentreHP=SideHP>0?4.f:0.f;
            auto OffsetHP=[&](float y){return CentreHP+SideHP*y;};
            const double MidHP=TileStartM+250.;
            const bool HillsHP=MidHP<26200. || MidHP>73500.;
            const bool PortHP=MidHP<1500.;
            for(int j=0;j<20;++j) {
                const float X=12.5f+j*25;
                const double M=TileStartM+X;
                if(Line.regionalCovered(M) || ot::rail::hokuriku::river(M))continue;
                const auto ApproachHP=ot::rail::hokuriku::at(M);
                CentreHP=float(ApproachHP.bound(SideHP>0))-2.f*SideHP;
                const auto ParcelHP=ot::rail::lots::hokuriku(M,SideHP);
                const bool ForestHP=ParcelHP.woods() && M>1420.;
                const bool FieldHP=ParcelHP.meadow() || ParcelHP.far=='f';
                const bool CityHP=std::abs(M-54000.)<695. && !FieldHP && !ForestHP;
                const bool DeckHP=SideHP>0 && M>=49500. && M<54800.;
                const bool VillageHP=std::any_of(std::begin(ot::game::hapi::Stops),std::end(ot::game::hapi::Stops),
                    [&](const auto& stop){return std::abs(M-stop.m)<(stop.m==35100 || stop.m==40300?850.:325.);});
                const bool FactoryHP=ParcelHP.factory() || ((M>=35800. && M<39400.) && !ForestHP && !FieldHP);
                const bool YardHP=PortHP && SideHP>0;
                const bool StreetHP=CityHP || FactoryHP || (ParcelHP.occupied() && !ForestHP) ||
                    (VillageHP && !FieldHP && !ForestHP && M>16250.);
                const float SetbackHP=DeckHP?33.f:YardHP?37.f:20.f;
                const float FacingHP=TurnHP+Rng.FRandRange(-6.f,6.f);
                if(ParcelHP.water && !VillageHP && !YardHP) {
                    if(SideHP<0){
                        Place(TC_TamaWater,X,2.f,-.167f,0,.494f,.247f,1.f);
                        for(float SideRail:{-1.f,1.f})
                            Place(TC_Viaduct,X,2.f+SideRail*4.02f,.105f,0,25.25f,.413f,.574f);
                    }
                    continue;
                }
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
                // Station spread and leads are built with the running tracks.
                const float LotHP=SetbackHP+Rng.FRandRange(-.5f,7.f);
                bool RearHouseHP=false;
                if(ForestHP && !YardHP && !DeckHP){
                    if(ActiveQuality.Foliage)for(int h=0;h<3;++h){
                        const float SizeHP=Rng.FRandRange(.85f,1.6f);
                        const bool ElmHP=((ParcelHP.seed()>>(h*4))&7u)<(h==0?2u:4u);
                        Place(ElmHP?TC_LeafElm:TC_LeafOak,X-7.f+6.3f*h,OffsetHP(14.5f+9.3f*h),-.37f,
                            FacingHP+53.f*h,SizeHP,SizeHP,SizeHP);
                    }
                    if(j%4==1)Place(TC_Hill,X,OffsetHP(99.24f),-1.9f,TurnHP,1.17f,.884f,1.79f);
                }else if(ParcelHP.waterSide()){
                    Place(TC_TamaWater,X,OffsetHP(28.f),-.167f,0,.49f,.028f,1.f);
                }else if(CityHP && j%5!=1) {
                    Place(j%4?TC_Apart:TC_Office,X,OffsetHP(LotHP+6),0,FacingHP,
                        .96f,1.f,Rng.FRandRange(.61f,1.03f));
                    if(j%3==0)Place(TC_Apart,X-6,OffsetHP(58.f),0,TurnHP,1.081f,.91f,1.12f);
                } else if((FactoryHP || PortHP) && j%3==1) {
                    Place(TC_Shed,X,OffsetHP(LotHP+6),0,TurnHP,1.23f,1.38f,1.17f);
                } else if((StreetHP && j%4!=3) || (!StreetHP && !FieldHP && !ForestHP && ParcelHP.seed()%29==1)) {
                    Place(TC_HomeA+Rng.RandRange(0,2),X+3,OffsetHP(LotHP),0,FacingHP,
                        Rng.FRandRange(.91f,1.13f),1.12f,Rng.FRandRange(.82f,1.03f));
                    if(StreetHP && j%2==0){
                        RearHouseHP=true;
                        const uint32 RoofHP=ParcelHP.seed();
                        Place(TC_HomeA+int32((RoofHP>>8)%3u),X-6,OffsetHP(LotHP+15),0,FacingHP+90.f,
                              1.f,1.f,.91f+.16f*float((RoofHP>>16)&255u)/255.f);
                    }
                }
                if(!StreetHP && !YardHP && !ParcelHP.waterSide() && !ForestHP) {
                    // Separate strips, irrigation margins and low banks leave
                    // open views from the cab across the plain.
                    const float StripHP=DeckHP?37.f:22.f;
                    for(int h=0;h<3;++h) {
                        Place(TC_WayLawn,X,OffsetHP(StripHP+25.f*h),-.209f+.018f*((j/3+h)%3),TurnHP,.988f,.958f,1.f);
                        if(!(j%4) && h<2)Place(TC_WayVerge,X-11.7f,OffsetHP(StripHP+25.f*h),-.115f,90,2.01f,.24f,.44f);
                    }
                }
                if(j%2==0 && !YardHP && !DeckHP && !ForestHP)
                    Place(TC_Pole,X,OffsetHP(StreetHP?13.75f:9.8f),0,TurnHP);
                if(ActiveQuality.Foliage && (j%4==0 || (HillsHP && j%3==1))) {
                    const float H=Rng.FRandRange(.78f,1.5f);
                    // The old 13 m row shared the rear house footprint at 15 m.
                    Place((ParcelHP.seed()&1u)?TC_LeafElm:TC_LeafOak,X-6,
                          OffsetHP(LotHP+(RearHouseHP?29.f:13.f)),-.28f,FacingHP,H,H,H);
                }
            }
            CentreHP=SideHP>0?4.f:0.f;
            for(int h=0;h<4;++h) {
                const float X=62.5f+125.f*h;
                const float NearHP=HillsHP?Rng.FRandRange(112.f,139.f):195.f;
                const float HighHP=HillsHP?Rng.FRandRange(2.1f,3.11f):Rng.FRandRange(.72f,1.54f);
                Place(TC_Hill,X,OffsetHP(NearHP),-1.27f,TurnHP,1.16f,1.04f,HighHP);
                if(h%2==0)Place(TC_Hill,X+43.f,OffsetHP(NearHP+77.f),-1.2f,TurnHP+183.f,2.08f,1.35f,HighHP*1.56f);
            }
        }
