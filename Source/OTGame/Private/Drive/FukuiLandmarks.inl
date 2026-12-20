            // Scene distances follow the northbound chainage. Primary and
            // parallel decks are separate batches, never a second set of physics.
            namespace hpPlace=ot::rail::hokuriku;
            if(TileStartM>=-500. && TileStartM<1500.){
                auto OverY=[](double s) {
                    const double t=std::clamp((s-60.)/635.,0.,1.);
                    return 44.-105.*t*t*(3.-2.*t);
                };
                for(int n=0;n<20;++n){
                    const double A=TileStartM+25.*n;
                    if(A<-375. || A>=1225.)continue;
                    Chord(TC_TokyoDeck,A,A+25.,OverY(A),OverY(A+25.),25.,.169,12.63f);
                    const float X=float(A-TileStartM),Y=float(OverY(A));
                    const auto Fan=hpPlace::at(A);
                    if(Y<=Fan.bound(false)-6. || Y>=Fan.bound(true)+6.){
                            Place(TC_TokyoPier,X,Y,12.63f);
                            Place(TC_Viaduct,X,Y,1.65f,0,1.58f,1.04f,3.39f);
                        }
                    else if(n%2==0){
                        const float L=float(Fan.bound(false))-4.82f,R=float(Fan.bound(true))+4.82f;
                        Place(TC_Viaduct,X,.5f*(L+R),10.41f,0,2.22f,R-L+1.44f,1.32f);
                        for(const float P:{L,R})Place(TC_Viaduct,X,P,4.885f,0,1.92f,1.57f,9.97f);
                    }
                    if(A>=125. && A<475. && n%3==0)
                        Place(TC_Shed,X,float(Fan.bound(false))-14.95f,0.f,180.f,1.21f,1.05f,.927f);
                }
            }
            auto OwnMarkHP=[&](double m){return TileStartM<=m && m<TileStartM+500.;};
            for(double m:{928.,1447.})if(OwnMarkHP(m)){
                const float X=float(m-TileStartM);
                for(float side:{-1.f,1.f}){
                    const float y=side>0.f?4.f:0.f;
                    Place(TC_WayDeck,X,y);
                    Place(TC_WayGate,X,y+side*1.985f,0,side<0.f?180.f:0.f);
                    Place(TC_WayRoad,X,y+side*16.4f,.123f,90.f,1.16f,.89f,1.f);
                }
            }
            if(OwnMarkHP(1000.))Place(TC_WayFlyover,float(1000.-TileStartM),2.f,0.f,4.3f,1.21f,1.23f,1.f);
            if(OwnMarkHP(1900.))Place(TC_WayFlyover,float(1900.-TileStartM),2.f,.57f,-8.f,1.72f,1.08f,1.066f);
            for(double m:{1650.,1736.,1774.,1810.,1853.,1985.})if(OwnMarkHP(m))
                Place(TC_HomeB,float(m-TileStartM),29.4f,0,15.f,1.05f,.9f,.927f);

            // Open snow shed, separated by daylight from the 13,870 m bore.
            // A high centre and two eaves leave the contact wires visible.
            if(OwnMarkHP(16000.))for(int n=0;n<6;++n){
                const float X=float(16000.-TileStartM)+6.25f+12.5f*n;
                Place(TC_Viaduct,X,2.f,8.47f,0,12.79f,7.24f,.382f);
                for(float side:{-1.f,1.f}){
                    Place(TC_Viaduct,X,2.f+side*4.554f,8.10f,0,12.77f,2.21f,.544f);
                    Place(TC_Viaduct,X,2.f+side*5.27f,7.52f,0,12.78f,.75f,.742f);
                    for(float dx:{-3.125f,3.125f})
                        Place(TC_Viaduct,X+dx,2.f+side*5.24f,3.65f,0,.397f,.514f,7.34f);
                }
            }
            if(TileStartM>=49500. && TileStartM<56000.){
                // Offset the Shinkansen behind the entire station, including
                // its outside platform. Do not run through the station hall.
                auto ParallelHP=[](double m){
                    const double t=std::clamp((m-53100.)/645.,0.,1.);
                    return 14.95+23.*t*t*(3.-2.*t);
                };
                for(int n=0;n<20;++n){
                    const double A=TileStartM+25.*n;
                    if(A>=54800.)break;
                    Chord(TC_TokyoDeck,A,A+25.,ParallelHP(A),ParallelHP(A+25.),25.,.172,11.38f);
                    if(n%2==0){
                        const float X=float(A-TileStartM),Y=float(ParallelHP(A));
                        const float Z=float(Line.height(A));
                        Place(TC_TokyoPier,X,Y,11.38f);
                        Place(TC_Viaduct,X,Y,1.f-.5f*Z,0,1.58f,1.04f,Z+2.26f);
                    }
                }
                for(int n=0;n<40;++n){
                    const double A=TileStartM+12.5*n,M=A+6.25;
                    const float Z=float(Line.viaduct(M));
                    if(Z<.002f)continue;
                    const float X=float(M-TileStartM);
                    if(hpPlace::river(M)){
                        if(n%2==0){
                            Chord(TC_TamaTruss,A,A+25.,0.,0.,25.,.112);
                            if((n-12)%4==0)Place(TC_TamaPier,X-6.25f,0.f);
                            Place(TC_TamaWater,X+6.25f,2.f,-.171f,0,.492f,.37f,1.f);
                        }
                        Place(TC_Viaduct,X,2.f,-.725f,0,12.79f,9.25f,1.334f);
                        continue;
                    }
                    const auto Fan=hpPlace::at(M);
                    const float L=float(Fan.bound(false))-.64f,R=float(Fan.bound(true))+.64f;
                    const float Mid=.5f*(L+R);
                    Place(TC_Viaduct,X,Mid,-.734f,0,12.82f,R-L,1.253f);
                    for(float Edge:{L,R}){
                        Place(TC_Viaduct,X,Edge,.46f,0,12.86f,.214f,1.475f);
                        Place(TC_Viaduct,X,Edge,1.247f,0,12.88f,.291f,.127f);
                    }
                    if(n%2==0 && Z>1.45f)
                        Place(TC_TokyoPier,X,Mid,0,0,1.f,(R-L)*.105f,Z/9.f);
                }
            }
