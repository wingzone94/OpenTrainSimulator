        // Side-specific land use: west from Yokohama, reversed when running
        // east. Keep ten-car station approaches clear of every building.
        const bool EastboundSO=Line.fromEbina();
        for(int J=0;J<20;++J){
            const float X=12.5f+25.f*J;
            const double M=TileStartM+X;
            const double K=24600.-Line.ebinaM(M);
            const auto Section=Line.stationThroat(M);
            if(Line.regionalCovered(M))continue;
            const bool AtStation=std::abs(Section.rel+99.)<=147.;
            const bool High=Line.viaduct(M)>1.;
            const bool CentreSO=K<680. || std::abs(K-10500.)<302.;
            const bool ValleySO=K>3780. && K<9180.;
            const bool MarketSO=std::abs(K-3300.)<365. || std::abs(K-8500.)<260. ||
                std::abs(K-13600.)<243. || std::abs(K-15500.)<226. || std::abs(K-20500.)<180.;
            const bool Creek=ot::rail::cover("so").wet(K) && !AtStation;
            const float DeckHeight=float(Line.viaduct(M));
            if(Creek){
                Place(TC_TamaWater,X,2.f,-.178f-DeckHeight,0,.492f,.124f,1.f);
                if(!High)for(float Face:{-1.f,1.f})
                    Place(TC_Viaduct,X,2.f+Face*4.18f,.116f,0,25.5f,.32f,.63f);
            }
            for(int SideSO:{-1,1}){
                const auto Lot=ot::rail::lots::sagami(M,SideSO,EastboundSO);
                FRandomStream Local(int(Lot.seed()&0x7fffffffu));
                const float TurnSO=SideSO<0?180.f:0.f;
                const float Row=float(SideSO<0?Section.left():Section.right());
                const bool Depot=Lot.side>0 && K>21860. && K<22500.;
                const bool ParallelJR=Lot.side<0 && K>885. && K<1810.;
                auto Y=[&](float Dist){return Row+SideSO*Dist;};
                if(Creek)continue;
                for(float Dx:{-6.25f,6.25f})Place(TC_Fence,X+Dx,Y(3.56f));
                if(!Lot.waterSide())Place(TC_Margin,X,Y(5.83f),0,TurnSO);
                else Place(TC_TamaWater,X,Y(18.f),-.178f-DeckHeight,0,.495f,.027f,1.f);
                if(Depot || ParallelJR){
                    // The apron and outer storage roads occupy the first lots.
                    const int Roads=Depot?4:2;
                    for(int H=0;H<Roads;++H){
                        const float TrackY=Y(13.9f+4.5f*H);
                        for(int N=0;N<4;++N){
                            const double Begin=M-12.5+6.25*N;
                            Chord(TC_WayTrack,Begin,Begin+6.25,TrackY,TrackY,6.25,.044);
                        }
                    }
                    if(J%2==0)Place(TC_Gantry,X,Y(13.9f)+(SideSO<0?-4.5f*(Roads-1):0.f),0,
                                    0,1.f,Depot?1.95f:1.05f,1.f);
                } else if(!High && J%2==0)Place(TC_Pole,X,Y(12.8f),0,TurnSO);
                if(ActiveQuality.Foliage && !Lot.waterSide()){
                    Place(TC_LeafBush,X-5,Y(2.92f),-.23f,TurnSO,1.38f,1.f,.79f);
                    if(Lot.woods() || Local.FRand()<.34f){
                        const float Size=Local.FRandRange(.73f,1.33f);
                        // Favour broad crowns in woods and narrower ones by houses.
                        const bool ElmSO=(Lot.seed()&7u)<(Lot.woods()?2u:5u);
                        Place(ElmSO?TC_LeafElm:TC_LeafOak,X+6,Y(12.91f),-.21f,TurnSO,Size,Size,Size);
                    }
                }
                const float Front=Depot?48.f:ParallelJR?36.f:Lot.waterSide()?47.f:Local.FRandRange(19.65f,24.45f);
                const float BearingSO=TurnSO+Local.FRandRange(-5.f,5.f);
                const bool Workshop=Lot.factory() || Depot || (K>18180. && K<19920. && Lot.near=='.');
                if(Workshop){
                    if(J%3!=1)Place(TC_Shed,X,Y(Front+2.81f),0,BearingSO,1.21f,1.34f,Local.FRandRange(1.01f,1.52f));
                }else if(CentreSO || Lot.highStreet() || (MarketSO && Lot.seed()%3!=0)){
                    const float H=Local.FRandRange(.6f,CentreSO?1.54f:1.085f);
                    Place(CentreSO || Lot.highStreet()?TC_Office:TC_Apart,X,Y(Front+5.f),0,BearingSO,1.066f,.99f,H);
                }else if(!Lot.woods() && (Lot.occupied() || Lot.seed()%5>1)){
                    if(Lot.seed()%8==1)
                        Place(TC_Apart,X,Y(Front+5.f),0,BearingSO,.874f,.976f,Local.FRandRange(.452f,.893f));
                    else for(int H:{-1,1})
                        Place(TC_HomeA+Local.RandRange(0,2),X+H*6.05f,Y(Front+Local.FRandRange(-.9f,1.8f)),0,
                            BearingSO+(H==1 && J%4==0?90.f:0.f),.978f,1.125f,Local.FRandRange(.83f,1.09f));
                }else if(!High && !Lot.waterSide()){
                    Place(TC_WayLawn,X,Y(24.5f),-.19f-DeckHeight,TurnSO,.976f,.953f,1.f);
                }
                if(Lot.far=='i' || Lot.far=='c' || CentreSO){
                    if(J%2==0)Place(Lot.far=='i'?TC_Shed:TC_Office,X-6,Y(Front+35.f),0,
                                    TurnSO+4.f,1.34f,1.28f,Local.FRandRange(.82f,CentreSO?2.28f:1.39f));
                }else if(Lot.far=='r' && J%2==0){
                    const uint32 RearSO=Lot.seed();
                    const int32 StyleSO=J%4==0?TC_Apart:TC_HomeA+int32((RearSO>>8)%3u);
                    Place(StyleSO,X+6,Y(Front+31.f),0,TurnSO+90.f,1.01f,1.184f,
                          .79f+.16f*float((RearSO>>16)&255u)/255.f);
                }
                if(J%5==0 && (ValleySO || Lot.far=='g' || (K>11000. && K<16000.)))
                    Place(TC_Hill,X+36.f,Y(Local.FRandRange(112.f,157.f)),-1.17f,TurnSO,1.42f,1.16f,
                        Local.FRandRange(.48f,ValleySO?1.88f:.81f));
            }
        }
