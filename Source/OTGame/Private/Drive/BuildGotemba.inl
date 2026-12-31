            // Measured along the existing N02 axis. Yard clearances and turnout
            // lengths are visual estimates, never a second route for the player.
            if(Gotemba){
                auto Spur=[&](double StartM,double EndM,double Offset,double Entry,double Exit){
                    if(M<StartM || M>=EndM)return;
                    const auto SideAt=[&](double m){
                        return Offset*(Entry>0.?BranchLine.ramp(m-StartM,Entry):1.)*
                               (Exit>0.?BranchLine.ramp(EndM-m,Exit):1.);
                    };
                    RunRail(SideAt);
                    if((!Entry && A<=StartM) || (!Exit && B>=EndM))
                        Place(TC_WayStop,OffsetX(M),float(SideAt(M)),0,Entry?0.f:180.f);
                };
                // The fan of the Kozu depot lies on the right going to Shimo-Soga.
                if(M>=1050. && M<3300.){
                    for(int Road=0;Road<9;++Road){
                        const double EndM=3187.5-Road*25.;
                        Spur(1200.+Road*62.5,EndM,6.+Road*4.45,465.,0.);
                    }
                    if(M>1850. && M<2925.){
                        Place(TC_Gravel,OffsetX(M),22.f,-.19f,0,12.75f,43.f,.26f);
                        if(Segment%4==0)Place(TC_Gantry,OffsetX(M),12.f,0,0,1.f,4.25f,1.f);
                    }
                    if(M>2300. && M<2562.5){
                        Place(TC_Render,OffsetX(M),34.9f,7.4f,0,12.7f,14.2f,.4f);
                        for(float Wall:{28.f,41.8f})Place(TC_Viaduct,OffsetX(M),Wall,3.5f,0,12.7f,.21f,7.3f);
                    }
                }
                if(M>=9575. && M<10125.){
                    // The Odakyu link leaves the south side of Matsuda.
                    RunRail([&](double m){return 53.*BranchLine.ramp(10125.-m,550.)+BranchLine.opposite(m);});
                }
                Spur(15500.,16075.,-4.6,0.,130.);
                Spur(24225.,24700.,-4.55,140.,0.);
                Spur(35025.,35737.5,-10.7,0.,165.);
                Spur(35087.5,35800.,-15.1,0.,175.);
                Spur(35150.,35862.5,-19.5,0.,160.);
                Spur(35575.,35987.5,18.3,125.,0.);
                Spur(55275.,55700.,-4.6,120.,0.);
                // Short remnants of the old switchback beds on the descent.
                for(double Datum:{40600.,45300.,50700.})if(M>Datum-435. && M<Datum-70.){
                    Place(TC_Gravel,OffsetX(M),-5.f,-.18f,0,12.8f,4.1f,.14f);
                    if(Segment%2)Place(TC_LeafBush,OffsetX(M),-5.f,-.1f,0,.75f,.66f,.47f);
                }
                if(M>=59000. && M<60800.){
                    const auto Spread=[&](double m){return 64.*BranchLine.ramp(59700.-m,700.);};
                    for(double Road:{-4.,-13.68,-17.68,-27.36})
                        RunRail([&](double m){return Road-Spread(m);});
                    for(int Road=0;Road<5;++Road)Spur(59200.+Road*50.,60375.-Road*37.5,15.+Road*4.4,395.,0.);
                    if(M>=59937.5 && M<60262.5)for(double Y:{-8.84,-22.52}){
                        Chord(TC_Platform,A,B,Y,Y,20.,.13,0,true);
                        if(M>=59987.5 && M<60212.5)Chord(TC_Shelter,A,B,Y,Y,20.,.13,0,true);
                    }
                }
                if(M>16300. && M<24500. && !Line.regionalCovered(M)){
                    const float X=OffsetX(M);
                    // Old masonry abutments, girder spans and near-bank foliage.
                    for(double StartM:{16725.,18100.,18475.,18750.,20900.,22100.}){
                        if(M<StartM || M>=StartM+50.)continue;
                        for(float Side:{-1.f,1.f}){
                            Place(TC_PaleGreen,X,Side*2.18f,.44f,0,12.65f,.19f,1.08f);
                            for(int Bay=0;Bay<5;++Bay)
                                Place(TC_Viaduct,X-5.f+Bay*2.5f,Side*2.17f,.42f,0,.12f,.27f,1.24f);
                        }
                    }
                    if(M>=21825. && M<21900. && Segment%2==0)
                        Chord(TC_TamaTruss,A,A+25.,-1.9,-1.9,25.,.08);
                }
            }
