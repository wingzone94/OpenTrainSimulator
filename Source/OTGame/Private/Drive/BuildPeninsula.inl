        // Place in chainage, never in a per-tile approximation of the heading.
        // Segment endpoints on both sides of a boundary use the same table.
        using namespace ot::rail;
        const double Offset=Line.chainage(0.),Begin=TileStartM+Offset,End=Begin+500.;
        const bool OfunaPair=!bGallery && Begin>=18000. && Begin<20000. &&
            ot::traffic::KanagawaTraffic(Path,Line.down).ofuna>=0.;
        const auto OfunaOffset=[](double M){
            const double t=std::max(0.,19000.-M);
            return t>0.?11.58+.000155*t*t:ofunaParallelShift(M);
        };
        auto Own=[&](double M){return M>=Begin && M<End;};
        auto Rel=[&](double M){return float(M-Begin);};
        auto Put=[&](int32 Id,double M,double Y,float Z=0.f,float Yaw=0.f,
                     float A=1.f,float B=1.f,float H=1.f) {
            Place(Id,Rel(M),float(Y),Z,Yaw,A,B,H);
        };
        auto Span=[&](int32 Ch,double A,double B,double Y0,double Y1,double Length,
                      double Overlap,float Z=0.f,bool Center=false,float Reverse=0.f) {
            const auto U=Line.point(A-Offset,Y0),V=Line.point(B-Offset,Y1);
            const auto Delta=V-U;
            const auto P=(Center?(U+V)*.5:U-Delta.unit()*(Overlap*.5))-TileOrigin;
            const double Rise=Line.height(B-Offset)-Line.height(A-Offset), Plan=Delta.length();
            const float Pitch=float(std::atan2(Rise,Plan)/Rad)*(Reverse==180.f?-1.f:1.f);
            Z+=float(Line.height(A-Offset)+Rise*(Center?.5:-.5*Overlap/Plan));
            Slot.Instances[Ch].Emplace(FRotator(Pitch,float(Delta.degrees())+Reverse,0),
                FVector(float(P.x),float(P.y),Z)*100.f,FVector(float((std::hypot(Plan,Rise)+Overlap)/Length),1.f,1.f));
        };
        // A single ground sheet beneath the chords, plus local embankments.
        Place(TC_Ground,250,1,-.755f,0,763.f,824.f,1.f);
        auto Yard=[&](double M,int Lane) {
            if (M<=125)return kurihamaYard(M,Lane);
            if (M>=5225 && M<=5650 && Lane==1)return mix(M,5525,5650,-4.3,0);
            if (M>=10900 && M<=11575 && Lane<=3)
                return mix(M,11250.+85.*(3-Lane),11575.-65.*(Lane-1),-4.3*Lane,0.);
            if (M>=11575 && M<=12375 && Lane==4)
                return M<12175?mix(M,11575,11700,4.,13.72):mix(M,12175,12375,13.72,4.);
            if (M>=18162.5 && M<=19087.5 && Lane<=3) {
                const double Start=18162.5+(Lane-1)*100.;
                if (M<Start)return 0.;
                return mix(M,Start,Start+137.5,-4.35*(Lane-1),-4.35*Lane);
            }
            if (M>19087.5 && M<20000 && Lane<=3)return -4.35*Lane;
            return 0.;
        };
        auto ParallelYard=[&](double M) {
            return M<125. || (M>=5225 && M<5650) || (M>=10900 && M<11575) || M>=18162.5;
        };
        for (int n=0;n<80;++n) {
            const double A=Begin+n*6.25,B=A+6.25;
            const double Elevation=Line.height((A+B)*.5-Offset);
            if (Elevation>.002) {
                // Keep the elevated permanent way supported down to the original datum.
                // A thin graded crown covers the steps in the lower earth fill.
                const double Outside=road2((A+B)*.5);
                const double L=A<18162.5?-3.12:-16.2;
                const double R=OfunaPair?17.62+OfunaOffset((A+B)*.5):Outside+3.12;
                const float Mid=float((L+R)*.5);
                Span(TC_WayBed,A,B,Mid,Mid,6.25,.048,-.078f);
                Slot.Instances[TC_WayBed].Last().SetScale3D(FVector(
                    Slot.Instances[TC_WayBed].Last().GetScale3D().X,R-L,1.f));
                Put(TC_Ground,(A+B)*.5,Mid,float(Elevation*.5-.537),0,6.73f,float(R-L-.3),float(Elevation+.18));
            }
            Span(TC_WayTrack,A,B,0,0,6.25,.036);
            if(OfunaPair)for(double Road:{10.5,14.5})
                Span(TC_WayTrack,A,B,Road+OfunaOffset(A),Road+OfunaOffset(B),6.25,.047);
            if(Line.down && A>=5525. && A<5675.)
                Span(TC_WayTrack,A,B,Line.southTrack(A),Line.southTrack(B),6.25,.041,-.001f);
            const double YA=road2(A),YB=road2(B);
            if ((YA || YB) && B!=YokosukaBuffer) {
                Span(TC_WayTrack,A,B,YA,YB,6.25,.04,-.003f);
                const double Gap=.5*std::abs(YA+YB);
                if (Gap>3.84 && !nearBore(A,6.25) && !nearBore(B,6.25)) {
                    Span(TC_WayBed,A,B,YA*.5,YB*.5,6.25,.058);
                    auto& Bed=Slot.Instances[TC_WayBed].Last();
                    auto Scale=Bed.GetScale3D();
                    Scale.Y=float(std::max(.257,Gap-3.71));
                    Bed.SetScale3D(Scale);
                }
            }
            for (int Lane=1;Lane<=4;++Lane) {
                const auto U=Yard(A,Lane),V=Yard(B,Lane);
                if ((U && V) || (A==18162.5 && Lane==1))Span(TC_WayTrack,A,B,U,V,6.25,.047,-.009f);
            }
        }
        for(int Lane=1;Lane<=2;++Lane){
            const double EndM=Lane==1?125.:50.;
            if(Own(EndM))Put(TC_WayStop,EndM,kurihamaYard(EndM,Lane),0.f,180.f);
        }
        if (Own(YokosukaBuffer)) {
            Put(TC_WayStop,YokosukaBuffer,road2(YokosukaBuffer));
            Put(TC_WayStop,5225,-4.3);
        }
        if(Own(10900))for(int i=1;i<=3;++i)Put(TC_WayStop,10900,-4.3*i);
        for (int n=0;n<40;++n) {
            const double A=Begin+n*12.5,B=A+12.5;
            const double YA=road2(A),YB=road2(B);
            Span(TC_WayWire,A,B,0,0,12.5,.022);
            if(OfunaPair) {
                for(double Road:{10.5,14.5})
                    Span(TC_WayWire,A,B,Road+OfunaOffset(A),Road+OfunaOffset(B),12.5,.03);
            }
            if(Line.down && A>=5525. && A<5675.)
                Span(TC_WayWire,A,B,Line.southTrack(A),Line.southTrack(B),12.5,.023);
            if ((YA || YB) && B!=YokosukaBuffer)Span(TC_WayWire,A,B,YA,YB,12.5,.023);
            for(int Lane=1;Lane<=4;++Lane) {
                const auto U=Yard(A,Lane),V=Yard(B,Lane);
                if((U && V) || (A==18162.5 && Lane==1))Span(TC_WayWire,A,B,U,V,12.5,.039);
            }
            if (n%3==1 && !nearBore(A,3) && !crossing(A,9) &&
                std::abs(A-6948.)>8. && std::abs(A-9830.)>7. && std::abs(A-11900.)>7.) {
                if (A<58. && A>=0) {
                    Put(TC_WayMast,A,0);
                } else if (YA>=3.7 && YA<=4.15 && !platform(A) && !ParallelYard(A) && (A<11575 || A>12375)) {
                    Put(TC_Gantry,A,0);
                } else if (YA<0. || ParallelYard(A) || (A>=11575. && A<=12375.) || (A>=12400. && platform(A))) {
                    // Truss spans the whole ladder, with no legs on the island.
                    const double L=A>=18162.?-16.4:A>=12400.?-8.88:A<0?-21.84:A<126?-17.5:A<5700?-7.76:A<11575?-16.13:-8.59;
                    const double R=OfunaPair?17.84+OfunaOffset(A):A>=18162.?17.84:A>=12400.?13.4:A<126.?3.46:A<5700.?13.11:A<11575?7.41:17.32;
                    const double Scale=(R-L)/10.652;
                    Put(TC_Gantry,A,L+3.326*Scale,0,0,1,float(Scale),1);
                } else {
                    const bool Left=YA>0 || (A>890 && A<1410) || (A>2920 && A<3780);
                    Put(TC_WayMast,A,0,0,Left?180:0);
                    if (YA>3.48)Put(TC_WayMast,A,YA);
                }
            }
        }
        auto PlaceTunnel=[&](const ot::rail::Tunnel& T) {
            if (T.b<Begin || T.a>End)return;
            const bool Pair=doubleBore(T);
            const int Count=int(std::ceil((T.b-T.a)/12.5));
            for (int i=0;i<Count;++i) {
                const double A=T.a+(T.b-T.a)*i/Count,B=T.a+(T.b-T.a)*(i+1)/Count;
                if (!Own(A))continue;
                Span(TC_WayShaft,A,B,0,0,12.5,.154);
                if (Pair)Span(TC_WayShaft,A,B,road2(A),road2(B),12.5,.156);
            }
            for (int k=0;k<2;++k) {
                const double M=k?T.b:T.a;
                if (!Own(M))continue;
                const int Side=k?-1:1;
                Put(T.lining==Lining::Brick?TC_WayBrick:TC_WayStone,M,0,0,k?180:0);
                if (Pair)Put(TC_WayStone,M,road2(M),0,k?180:0);
                const bool Third=T.a==6680;
                if (Third) {
                    Put(TC_WayStone,M,road2(M)+8.46,0,k?180:0);
                    if (!k)for(int j=0;j<8;++j)
                        Span(TC_WayShaft,T.a+j*12.5,T.a+(j+1)*12.5,18.18,18.18,12.5,.17);
                }
                Put(TC_WayCrest,M,0,0,k?180.f:0.f);
                if (Pair)Put(TC_WayCrest,M,road2(M),.18f,k?180.f:0.f);
                if (Third)Put(TC_WayCrest,M,18.18,.47f,k?180.f:0.f);
                // Crowns sit on top of the retaining wall. Keep all boughs
                // and the lower points of hill meshes clear of the bore.
                const float Far=Third?18.18f:Pair?float(road2(M)):0.f;
                if (ActiveQuality.Foliage) {
                    // Creepers hang above the arch, clear of its overhead line.
                    Put(TC_LeafVine,M-Side*.42,-2.72,7.466f,k?180.f:0.f,.89f,.931f,.689f);
                    if (Pair) Put(TC_LeafVine,M-Side*.41,Far+2.61,7.483f,k?180.f:0.f,.9f,.972f,.848f);
                    if (Pair) Put(TC_LeafVine,M-Side*.39,4.64,7.413f,k?180.f:0.f,.91f,.897f,.763f);
                }
                for (int i=-2;i<=2+int(Far/3);++i) {
                    const float Y=i*3.21f+Rng.FRandRange(-.61f,.61f);
                    Put(i%2?TC_LeafOak:TC_LeafElm,M+Side*Rng.FRandRange(3.5f,9.f),Y,8.87f,
                        float(i*49),1.58f,1.47f,Rng.FRandRange(.88f,1.68f));
                    Put(TC_LeafBush,M+Side*Rng.FRandRange(.25f,1.19f),Y,7.206f,
                        float(i*33),1.38f,1.f,Rng.FRandRange(.79f,1.81f));
                }
                for (int e:{-1,1}) {
                    const float Y=(e>0?Far:0.f)+e*6.325f;
                    Put(TC_WayWing,M,(e>0?Far:0.f)+e*4.03,0,k?180.f:0.f,1.f,float(e*Side),1.f);
                    Put(TC_LeafElm,M-Side*2.47,Y,-.025f,123.f,1.06f,1.01f,1.61f);
                    Put(TC_LeafBush,M-5.11*Side,Y,-.16f,76,1.47f,1.56f,2.51f);
                    Put(TC_WayBank,M+Side*12.5,Y-e*2.41f,-.174f,e>0?0.f:180.f,1.13f,.74f,2.25f);
                    if (ActiveQuality.Foliage)
                        Put(TC_LeafBank,M+Side*12.5,Y-e*2.41f,-.174f,e>0?0.f:180.f,1.13f,.74f,2.25f);
                }
            }
        };
        for (const auto& T:Tunnels)PlaceTunnel(T);
        for (const auto& T:NorthTunnels)PlaceTunnel(T);
        for (double M:Crossings) if (Own(M)) {
            const double D=std::max(0.,road2(M));
            Put(TC_WayDeck,M,0);
            if (D>3.7) {
                Put(TC_WayDeck,M,D);
                if (D>4.1)Put(TC_WayDeck,M,.5*D,-.024f,0,1,float((D-3.85)/3.95),1);
            }
            Put(TC_WayGate,M,-1.985,0,180);
            Put(TC_WayGate,M,D+1.985);
        }
        for (double M:Overpasses) if(Own(M))Put(TC_WayFlyover,M,0,0,M==935?-8.f:6.f);
        for (double M:{68.,320.,1134.,2054.,2440.,3052.,3455.,4260.,4790.,5120.,5557.,6310.,6645.,7117.,
                        7650.,8400.,9320.,10037.,10774.,11517.,12038.,12666.,13411.,14022.,14822.,15563.,16242.,16777.,17265.,17953.,18666.,19148.,19545.}) if(Own(M)) {
            if(Line.down && M==12038.)continue;
            const bool Dark=bore(M)!=nullptr;
            const bool Right=M==68 || M==6310 || M==6645 || M==12038 || M==15563 || M==19545;
            if(Line.down) {
                const double S=Line.southTrack(M);
                Put(TC_Signal,M,S+(S<-1.?-2.317:Dark?2.04:2.317),0,180.f,1,1,Dark?.74f:1.f);
            } else Put(TC_Signal,M,Right?2.357:Dark?-2.04:-2.317,0,0,1,1,Dark?.74f:1.f);
        }

        if(Line.down && Own(11717.)) {
            Put(TC_Signal,11717.,Line.southTrack(11717.)+2.317,0,180.f);
            Put(TC_Signal,11717.,-2.317,0,180.f);
        }
        // Individual sight lines instead of one neighbourhood per 500 m.
        const bool Dense=ActiveQuality.Foliage==2;
        for (int Side:{-1,1}) {
            const float Turn=Side<0?180.f:0.f;
            for(int j=0;j<20;++j) {
                const double M=Begin+12.5+25*j;
                if (nearBore(M,8.))continue;
                const bool Right=Side>0;
                const bool Station=platform(M);
                const bool YardSide=(!Right && ParallelYard(M)) || (Right && M>11550 && M<12388);
                const bool Meadow=(Right && M<224) || (M>332 && M<716) ||
                    (Right && M>5740 && M<6610) || (M>=7030 && M<7460) ||
                    (M>12705 && M<13080) || (M>17300 && M<17655) || (M>18135 && M<18505 && !Right);
                const bool Cut=(!Right && M>2380 && M<3170) || (M>3540 && M<3738 && !Right) ||
                    (M>6625 && M<7140 && !Right) || (M>7730 && M<9150) ||
                    (M>10100 && M<10950 && Right) || (M>13280 && M<14263) ||
                    (M>16170 && M<16712) || (Right && M>17320 && M<17600);
                const bool Asphalt=(Right && ((M>=225 && M<350) || (M>1480 && M<2125) ||
                    (M>3335 && M<3615) || (M>10120 && M<10500))) || (!Right && ((M>7100 && M<7610) || (M>15820 && M<16192)));
                const bool TownSide=(M>295 && M<440) || (M>1875 && M<2520) ||
                    (M>3150 && M<3560) || (M>5180 && M<5600) || (M>11425 && M<12300) ||
                    (M>14720 && M<15526) || (M>18644 && M<19540);
                const bool Island=rightPlatform(M);
                double Outer=Right?std::max(0.,road2(M)):std::min(0.,road2(M));
                if (YardSide)Outer=Right?13.72:M<128?-18.45:M<5650?-4.3:-12.9;
                if (Station && !Island && !Right)Outer=std::min(Outer,-6.);
                if (Station && ((M>=9700 && M<10025) || (M>=16910 && M<=17230)) && Right)Outer=10.;
                if (M>19140 && M<19600)Outer=Right?20.5:-20.7;
                if(OfunaPair && Right)Outer=14.5+OfunaOffset(M);
                auto Lat=[&](double D){return Outer+Side*D;};
                const float Near=Cut?3.09f:Meadow?3.56f:Asphalt?3.92f:Station?4.47f:4.68f;
                const bool RoadGap=crossing(M,13.);
                if (Meadow || TownSide || Cut || YardSide || Station || M<250.)
                    Put(TC_WayLawn,M,Lat(19.239),-.236f,Turn,1.147f,1.512f,1.f);
                if (!RoadGap && !nearBore(M,16.)) {
                    for (int k:{-1,1})
                        Put(TC_WayVerge,M+k*6.25,Lat(2.407),0,Turn,1.044f,1.f,1.f);
                    if (Cut) {
                        const float Rise=1.093f+.12f*FMath::Sin(float(M)*.0071f);
                        const float Run=1.071f+.094f*FMath::Cos(float(M)*.0064f);
                        Put(TC_WayBank,M,Lat(Near),-.02f,Turn,1.f,Run,Rise);
                        if (ActiveQuality.Foliage)
                            Put(TC_LeafBank,M,Lat(Near),-.02f,Turn,1.f,Run,Rise);
                    } else if(Asphalt) {
                        Span(TC_WayRoad,M-12.5,M+12.5,Lat(7.884),Lat(7.884),25.56,.54,-.05f,true,Turn);
                        if (j%4==1 || (Dense && j%3==1))
                            Put(TC_WayMotor,M+Rng.FRandRange(-7.f,7.f),Lat(7.884+(j%2?1.36:-1.36)),
                                -.184f,Turn+(j%2?0.f:180.f));
                    }
                    for(int i:{-1,1}) {
                        const double A=M+i*6.25;
                        if (!Cut && (!Meadow || M<227 || j%4==0) && !crossing(A,10.)) {
                            Span(TC_Fence,A-6.25,A+6.25,Lat(Near),Lat(Near),12.5,.051,-.067f,true);
                        }
                        if(ActiveQuality.Foliage && !YardSide && !crossing(A,10.5)) {
                            const bool Moist=Cut || (Meadow && (j+i)%3==0);
                            const float WeedsH=Rng.FRandRange(.832f,Moist?1.238f:1.169f);
                            // Keep the nearest tuft outside the sleeper ends.
                            Put(Moist?TC_LeafSedge:TC_LeafGrass,A,Lat(2.407),-.26f+.252f*WeedsH,
                                Turn+(i<0?180.f:0.f),1.029f,.379f,WeedsH);
                            if (Meadow && M<250.) {
                                Put(TC_LeafSedge,A+1.16,Lat(4.941),-.01f,Turn,1.078f,.999f,1.313f);
                                Put(TC_LeafGrass,A-.13,Lat(6.89),-.016f,Turn+180.f,1.108f,1.179f,1.467f);
                                Put(TC_LeafBush,A,Lat(12.547),-.157f,31.f*j,2.229f,1.984f,Rng.FRandRange(.947f,1.156f));
                            }
                            if (!Asphalt && (Meadow || !Station) && (Dense || i==1 || j%3==0))
                                Put(TC_LeafBush,A+Rng.FRandRange(-1.4f,1.4f),Lat(Meadow?5.64:4.147),
                                    -.178f,Turn,Rng.FRandRange(.84f,1.38f),.484f,Rng.FRandRange(.366f,Meadow?.912f:.581f));
                        }
                    }
                }
                // Keep the 25 m service cables in contiguous runs. End
                // sections without another mast would leave wires in mid-air.
                if (Asphalt && !RoadGap && !Station && !YardSide && !nearBore(M,27.))
                    Span(TC_Pole,M-12.5,M+12.5,Lat(12.33),Lat(12.33),25,0);
                if (ActiveQuality.Foliage && (!TownSide || j%3==0) && !(Meadow && M<225)) {
                    int N=Cut?(Dense?4:2):Meadow?1:Dense?2:1;
                    for (int i=0;i<N;++i) {
                        if ((Asphalt || Station) && i)continue;
                        const float X=Rng.FRandRange(-9.7f,9.7f);
                        const float H=Rng.FRandRange(.601f,Cut?1.56f:1.03f);
                        const double Y=Asphalt?15.19:Meadow?Rng.FRandRange(9.7f,23.7f):
                            Cut?Rng.FRandRange(7.5f,14.7f):7.839;
                        if (!nearBore(M+X,4.) && !crossing(M+X,5.))
                            Put(Rng.FRand()<.484f?TC_LeafOak:TC_LeafElm,M+X,Lat(Y),Cut?2.462f:-.171f,
                                Rng.FRandRange(-180.f,180.f),H,H,H);
                    }
                }
                if (nearBore(M,21) || crossing(M,11) || (Cut && j%3) || (Meadow && M>=225 && j%2))continue;
                const float Centre=Cut?26.65f:Asphalt?19.57f:Meadow?Rng.FRandRange(37.8f,59.1f):
                    TownSide?Rng.FRandRange(15.71f,23.04f):Rng.FRandRange(11.17f,15.92f);
                if (TownSide && (j%3!=2 || Station)) {
                    Put(j%4?TC_Apart:TC_Office,M,Lat(Centre+4.26),0,Turn+Rng.FRandRange(-5.f,4.f),
                        Rng.FRandRange(.83f,1.158f),.931f,Rng.FRandRange(.48f,1.492f));
                } else if (YardSide || (j%4==0 && !Meadow && !Station)) {
                    Put(TC_Shed,M,Lat(Centre+4.63f),0,Turn,1.f,1.14f,Rng.FRandRange(.827f,1.229f));
                } else if (Meadow && M<225) {
                    if (j==4)Put(TC_Apart,M,Lat(74.),0,Turn-7.f,1.643f,1.123f,1.287f);
                } else for(int i=0;i<(Cut || Meadow?1:2);++i) {
                    const float S=Rng.FRandRange(.841f,1.089f);
                    Put(TC_HomeA+Rng.RandRange(0,2),M+(i?6.18:-6.18),Lat(Centre+Rng.FRandRange(-.722f,2.148f)),
                        0,Turn+Rng.FRandRange(-14.f,10.f),S,S,Rng.FRandRange(.911f,1.175f));
                }
            }
            for (int j=0;j<5;++j) {
                const double M=Begin+100*j+Rng.FRandRange(26.f,69.f);
                if (nearBore(M,-65.))continue;
                const float Distance=Rng.FRandRange(76.f,122.f);
                const float H=Rng.FRandRange(1.097f,M<255.f && Side==1?1.38f:3.03f);
                Put(TC_Hill,M,Side*Distance,-.38f,Turn+Rng.FRandRange(-14.f,13.f),
                    Rng.FRandRange(1.17f,1.573f),1.148f,H);
                if(ActiveQuality.Foliage) {
                    const float BaseY=Side*Rng.FRandRange(45.f,62.f);
                    const float StandBias=ot::scenery::review::detail(int(M/100.),Side,371);
                    for(int k=-2;k<=2;++k) {
                        const float Scale=Rng.FRandRange(1.56f,2.74f);
                        // Vary each distant stand as a group, then break up its skyline.
                        const float CrownMix=ot::scenery::review::detail(int(M/25.),Side,382+k);
                        Put(CrownMix<.24f+.50f*StandBias?TC_LeafElm:TC_LeafOak,M+19.*k,BaseY+Rng.FRandRange(-6.f,6.f),-.57f,
                            Rng.FRandRange(0.f,360.f),Scale*1.432f,Scale*1.538f,Scale*(.745f+.086f*StandBias));
                    }
                }
                if (ActiveQuality.Preset!=EOTQualityPreset::Low || (j%2==0 && !nearBore(M,24.)))
                    Put(TC_Hill,M+17,Side*183.,-.915f,Turn+177.f,2.18f,1.484f,3.5f-H*.212f);
            }
        }

        for (size_t v=0;v<Path.vertexNodeIds.size() && v<Path.cumulativeM.size();++v) {
            const double Mark=Line.chainage(Path.cumulativeM[v]);
            if (!Own(Mark))continue;
            const auto& Id=Path.vertexNodeIds[v];
            const bool Short=Id=="taura";
            const int Side=platformRightOfTravel(Id)?1:-1;
            const float Y=Side*4.86f;
            const int Length=Short?10:(Id=="kurihama"?18:16);
            const double Last=Mark+(Short?ot::game::tauraEnd:Id=="kurihama"?55.:20.);
            const double PanelLength=Short?(ot::game::tauraEnd-ot::game::tauraBegin)/Length:20.;
            const double Footbridge=Short?6948.:Id=="higashi_zushi"?9830.:Id=="zushi"?11900.:Last-130;
            const bool HasBridge=Id!="yokosuka" && Id!="kita_kamakura";
            const auto Roofed=[&](int I){
                return (I>=2 || (Id=="kinugasa" && I>=1)) && (Id!="kita_kamakura" || (I>4 && I<11)) &&
                    I<Length-1 && (!HasBridge || std::abs(Last-(I+.5)*PanelLength-Footbridge)>=14);
            };
            for (int j=0;j<Length;++j) {
                const double M=Last-(.5+j)*PanelLength;
                auto PlatformPart=[&](float Lateral) {
                    Span(TC_Platform,M-PanelLength*.5,M+PanelLength*.5,Lateral,Lateral,20,.212f,0,true);
                    if (Roofed(j)) {
                        Span(TC_Shelter,M-PanelLength*.5,M+PanelLength*.5,Lateral,Lateral,20,.205f,0,true);
                        if (j%3==1) Put(TC_Bench,M,Lateral-Side*.424,0,Side>0?180.f:0.f);
                    }
                };
                PlatformPart(Y);
                if(Id=="higashi_zushi" || Id=="zushi" || Id=="kita_kamakura")PlatformPart(8.86f);
                if(Id=="ofuna") {
                    PlatformPart(-17.91f);
                    PlatformPart(17.22f);
                    if (j==8 || j==10)Put(TC_WayFlyover,M,0,.87f);
                }
            }
            if(HasBridge && Id!="ofuna")Put(TC_Bridge,Footbridge,-Side*1.953,0,Side>0?180.f:0.f);
            const double DownStart=Mark-245.;
            const double DownSide=Line.rightAtStop(Path.totalLengthM-Mark)?-1.:1.;
            const double DownY=Line.southTrack(DownStart);
            if(Line.down)Put(TC_Target,DownStart-1.641,DownY+DownSide*1.944,0,180.f);
            else Put(TC_Target,Mark+1.641,Side*1.944);
            const FString Name=UTF8_TO_TCHAR(Id.c_str());
            const auto Label=Name.Replace(TEXT("_"),TEXT(" ")).ToUpper();
            if (Id=="kita_kamakura") {
                // The platform tail beyond the thin canopy has a low fence,
                // trees along the railway boundary and an open view ahead.
                for (int j=0;j<24;++j)Put(TC_Fence,Last-6.25-12.5*j,-7.65);
            }
            const auto Found=Sim.nodeNames().find(Id);
            const int StationIndex=Found==Sim.nodeNames().end()?-1:ot::game::stationIndex(Found->second);
            if(Line.down && !Short && StationIndex>=0 && StationIndex<28) {
                // Down trains only get their own boards off the shared island.
                const double DownMid=DownY+DownSide*4.86;
                const bool Apart=std::abs(DownMid-Y)>2.;
                const bool Long=Id=="higashi_zushi" || Id=="zushi" || Id=="kita_kamakura" || Id=="ofuna";
                if(Apart)for(int j:{3,8,11,14})if(Long || j==14)
                    StationPlate(Rel(Last-(j+.5)*PanelLength),float(DownMid),StationIndex,
                        Long && Roofed(j)?TC_SubBracket:TC_SubStanding);
            }
            for(int n=Short?1:0;n<5;++n) {
                int I=Short?std::array<int,5>{0,1,3,6,8}[n]:std::array<int,5>{0,3,8,11,14}[n];
                if(HasBridge && std::abs(Last-(I+.5)*PanelLength-Footbridge)<14.)++I;
                const double M=Last-(I+.5)*PanelLength;
                const bool Covered=Roofed(I);
                if(StationIndex>=0 && StationIndex<28)
                    StationPlate(Rel(M),Y,StationIndex,Covered?TC_SubBracket:TC_SubStanding);
                else {
                    Put(TC_Board,M,Side*5.95f,0,Side>0?180.f:0.f);
                    Sign(Rel(M),Label,Side);
                }
            }
        }
