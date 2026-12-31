            // Seven-car Hibiya trains on the inner roads at Nakameguro.
            // Local rigid coordinates prevent body panels bending away from doors.
            if(BranchLine.hibiyaPlatforms(StationNo) && Layout.other==3){
                for(int Road=1;Road<=2;++Road){
                    const bool TowardShibuya=BranchLine.kind()==BranchKind::ToyokoUp || StopId=="sk_nakameguro";
                    const bool Tobu=(Road==1)==TowardShibuya;
                    const float Y=float(Layout.tracks[Road]);
                    const int Band=Tobu?TC_Tobu:TC_Trim;
                    for(int Car=0;Car<7;++Car){
                        const double At=Marker-19.-20.*Car;
                        const auto CabAxis=Line.at(At);
                        const auto CabPoint=CabAxis.lateral(Y)-TileOrigin;
                        const FTransform CoachPose(FRotator(float(Line.pitch(At)),float(CabAxis.axis.degrees()),0),
                            FVector(float(CabPoint.x),float(CabPoint.y),float(Line.height(At)))*100.f);
                        const auto Detail=[&](int Channel,float X,float AcrossY,float H,float L,float W,float V,float Tilt=0.f,float Roll=0.f,float Turn=0.f){
                            Slot.Instances[Channel].Add(FTransform(FRotator(Tilt,Turn,Roll),FVector(X,AcrossY,H)*100.f,FVector(L,W,V))*CoachPose);
                        };
                        const float End=Car==0?1.f:Car==6?-1.f:0.f;
                        Detail(TC_Inox,-End*.2f,0,2.46f,19.52f-FMath::Abs(End)*.4f,2.77f,2.66f);
                        Detail(TC_Trim,0,0,1.12f,19.4f,2.76f,.15f);
                        Detail(TC_Inox,0,0,3.91f,19.41f,2.45f,.22f);
                        Detail(TC_Rubber,0,0,.94f,18.6f,2.24f,.22f);
                        if(Car<6)Detail(TC_Rubber,-9.99f,0,2.37f,.55f,1.36f,2.38f);
                        for(int Unit=0;Unit<4;++Unit){
                            const float UX=-4.35f+2.87f*Unit;
                            Detail(Unit%2?TC_Trim:TC_Rubber,UX,0,.66f,2.57f,2.13f,.56f);
                            for(float S:{-1.f,1.f})Detail(TC_Rubber,UX,S*1.079f,.67f,1.94f,.05f,.32f);
                        }
                        for(float S:{-1.f,1.f}){
                            Detail(TC_Trim,0,S*1.304f,3.848f,19.38f,.27f,.14f,0,-S*39.f);
                            Detail(TC_Rubber,S*6.9f,0,.56f,3.01f,2.27f,.48f);
                            for(float Wheel:{-1.f,1.f}){
                                const float Axle=S*6.9f+Wheel*1.05f;
                                for(int Arc=0;Arc<4;++Arc)Detail(TC_Rubber,Axle,0,.42f,.78f,1.51f,.32f,Arc*45.f);
                                for(float Face:{-1.f,1.f})Detail(TC_Trim,Axle,Face*1.15f,.46f,.43f,.19f,.28f);
                            }
                            const float Face=S*1.391f;
                            for(float Bay:{-6.75f,-2.25f,2.25f,6.75f}){
                                Detail(TC_Rubber,Bay,Face,2.26f,1.42f,.038f,2.22f);
                                for(float Leaf:{-1.f,1.f}){
                                    Detail(TC_Inox,Bay+Leaf*.338f,Face+S*.021f,2.26f,.655f,.038f,2.16f);
                                    Detail(TC_Rubber,Bay+Leaf*.338f,Face+S*.047f,2.69f,.49f,.026f,.97f);
                                    Detail(TC_Glass,Bay+Leaf*.338f,Face+S*.065f,2.69f,.44f,.021f,.91f);
                                }
                                Detail(TC_Trim,Bay,Face+S*.04f,1.16f,1.44f,.11f,.055f);
                            }
                            for(float Bay:{-4.5f,0.f,4.5f}){
                                Detail(TC_Rubber,Bay,Face,2.65f,2.64f,.06f,.99f);
                                for(float Lite:{-.65f,.65f})Detail(TC_Glass,Bay+Lite,Face+S*.042f,2.65f,1.25f,.04f,.92f);
                            }
                            for(float Tip:{-1.f,1.f}){
                                if(Tip==End){
                                    Detail(TC_Trim,8.07f*Tip,Face,2.35f,.78f,.08f,2.45f);
                                    Detail(TC_Glass,8.07f*Tip,Face+S*.054f,2.79f,.56f,.044f,.88f);
                                    Detail(TC_Glass,8.91f*Tip,Face,2.95f,.74f,.07f,1.27f);
                                }else Detail(TC_Glass,8.46f*Tip,Face,2.65f,1.63f,.05f,.94f);
                            }
                            Detail(Band,0,S*1.463f,1.915f,18.93f,.022f,Tobu?.22f:.045f);
                            Detail(Tobu?TC_Rubber:TC_Render,0,S*1.462f,1.79f,18.93f,.024f,Tobu?.048f:.16f);
                            Detail(Band,0,S*1.403f,3.68f,19.22f,.039f,Tobu?.095f:.046f);
                            Detail(TC_Rubber,-2.25f,Face+S*.025f,3.49f,1.14f,.043f,.206f);
                            Detail(TC_Trim,S*3.6f,0,4.135f,3.72f,1.81f,.27f);
                            for(int Slat=0;Slat<6;++Slat)Detail(TC_Rubber,S*3.6f,Slat*.24f-.6f,4.278f,2.54f,.082f,.025f);
                        }
                        if(Car==1 || Car==3 || Car==5){
                            Detail(TC_Trim,-7.18f,0,4.09f,2.05f,1.22f,.15f);
                            for(float Arm:{-.21f,.21f}){
                                Detail(TC_Rubber,-7.19f,Arm,4.33f,1.35f,.06f,.07f,15.f);
                                Detail(TC_Rubber,-7.19f,Arm,4.69f,1.35f,.054f,.07f,-15.f);
                            }
                            Detail(TC_Trim,-7.84f,0,4.91f,.15f,1.74f,.07f);
                        }
                        if(!End)continue;
                        const auto Front=[&](int Channel,float Out,float Side,float Z,float Depth,float WidthM,float H,float Roll=0.f){
                            Detail(Channel,End*Out,End*Side,Z,Depth,WidthM,H,0,Roll*End);
                        };
                        Front(Tobu?TC_Tobu:TC_Inox,9.52f,0,2.4f,.45f,2.54f,2.64f);
                        Front(TC_Rubber,9.755f,0,3.02f,.07f,2.46f,Tobu?1.78f:1.54f);
                        Front(TC_Rubber,9.61f,0,3.89f,.37f,2.21f,.16f);
                        for(float S:{-1.f,1.f}){
                            Detail(Tobu?TC_Tobu:TC_Inox,End*9.53f,S*1.275f,2.47f,.46f,.245f,2.63f,0,0,-S*End*22.f);
                            Front(TC_Inox,9.64f,S*.985f,.715f,.42f,.69f,.68f);
                            Front(TC_Rubber,9.815f,S*1.035f,1.806f,.102f,.49f,.315f,-S*6.f);
                            for(int Diode=0;Diode<5;++Diode){
                                Front(TC_LED,9.876f,S*(.86f+Diode*.061f),Tobu?1.762f:1.91f,.021f,.043f,.042f);
                                if(!Tobu)Front(TC_LED,9.878f,S*1.211f,1.90f-.047f*Diode,.02f,.034f,.033f);
                            }
                            Front(TC_Tobu,9.875f,S*.997f,1.689f,.022f,.27f,.044f);
                            Front(TC_Trim,9.824f,S*.56f,2.54f,.025f,.02f,.655f,-33.f);
                        }
                        Front(TC_Inox,9.796f,0,1.26f,.18f,2.62f,.31f);
                        Front(TC_Rubber,9.765f,0,.824f,.14f,1.28f,.581f);
                        Front(TC_Inox,9.70f,0,.419f,.37f,1.43f,.18f);
                        Front(TC_Trim,9.872f,0,.936f,.37f,.305f,.27f);
                        Front(TC_Rubber,10.068f,0,.93f,.045f,.178f,.155f);
                        Front(Tobu?TC_Rubber:TC_Render,9.882f,0,Tobu?1.57f:1.81f,.034f,Tobu?2.54f:2.15f,Tobu?.067f:.119f);
                        Front(TC_Trim,9.799f,-.348f,2.984f,.035f,.664f,1.54f);
                        Front(TC_Glass,9.825f,-.348f,2.991f,.023f,.605f,1.46f);
                        Front(TC_Glass,9.808f,.612f,2.91f,.03f,1.153f,1.096f);
                        Front(TC_Glass,9.808f,-.967f,2.91f,.03f,.477f,1.096f);
                        // Pixel lettering on the run box and fleet number.
                        const auto Digit=[&](int Value,float Left,float HighZ,float Dot,int Colour){
                            constexpr int Glyph[]={31599,11415,29671,29647,23497,31183,31215,29257,31727,31695};
                            for(int CellNo=0;CellNo<15;++CellNo)if(Glyph[Value]&(1<<(14-CellNo)))
                                Front(Colour,9.842f,Left+Dot*(CellNo%3),HighZ-Dot*(CellNo/3),.019f,Dot*.95f,Dot*.95f);
                        };
                        int FleetNo=Tobu?71701:13101;
                        for(int Column=4;Column>=0;--Column){
                            Digit(FleetNo%10,-.56f+.088f*Column,Tobu?1.89f:2.065f,.022f,Tobu?TC_Render:TC_Rubber);
                            FleetNo/=10;
                        }
                        Digit(1,-1.114f,3.69f,.031f,TC_LED);
                        Digit(Tobu?7:3,-.978f,3.69f,.031f,TC_LED);
                    }
                }
            }
