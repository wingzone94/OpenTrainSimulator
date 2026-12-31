        // Measured town and terrain beside the Negishi Line. Positions, sizes,
        // angles and heights come from Project PLATEAU; the ground from GSI.
        if(Negishi){
            namespace Town=ot::rail::town;
            const auto Ch=[](int Model){return int32(TC_TownFlat3)+Model;};
            const double Start=BranchLine.local(TileStartM);
            const auto Middle=[&](double M){return float(BranchLine.opposite(M)*.5);};
            const auto YardWidth=[&](double Along,int Side){
                if(Side<0 && Along<2525.)return float(36.+std::max(0.,Along-1200.)*.11);
                for(const auto& y:Town::Yards)if(y.side==Side && Along>=y.from && Along<y.to)return y.value*4.1f+1.f;
                return 0.f;
            };
            // Clear width on one side of the centre between the two roads.
            const auto Clear=[&](double M,int Side){
                const float Edge=float(BranchLine.edge(M,Side>0))-Middle(M);
                return FMath::Abs(Edge)+YardWidth(BranchLine.local(M),Side)+2.7f;
            };
            const auto Raised=[&](double Along){return Town::within(Town::Raised,Along);};
            const auto CutHeight=[&](double M,int Side){
                const double Along=BranchLine.local(M);
                if(Raised(Along))return 0.f;
                const float H=FMath::Max(Town::ground(Along,Side*14.f),.9f*Town::ground(Along,Side*28.f));
                return H>1.6f?FMath::Min(H,9.6f):0.f;
            };
            const auto Slab=[&](double A,double B,float Y0,float Z0,float Y1,float Z1,float Thick,float Extra,int32 Channel=TC_Ground){
                if(FMath::Abs(Y1-Y0)<.2f)return;
                if(Y1<Y0){Swap(Y0,Y1);Swap(Z0,Z1);}
                const double M=.5*(A+B);
                const float C=Middle(M),Tilt=FMath::Atan2(Z1-Z0,Y1-Y0),Half=.5f*Thick;
                const float Y=C+.5f*(Y0+Y1)+FMath::Sin(Tilt)*Half,Z=.5f*(Z0+Z1)-FMath::Cos(Tilt)*Half;
                const auto U=Line.point(A,Y),V=Line.point(B,Y),Axis=V-U,Mid=(U+V)*.5-TileOrigin;
                const double Rise=Line.height(B)-Line.height(A);
                Slot.Instances[Channel].Emplace(
                    FRotator(float(std::atan2(Rise,Axis.length())/ot::rail::Rad),float(Axis.degrees()),-FMath::RadiansToDegrees(Tilt)),
                    FVector(float(Mid.x),float(Mid.y),Z+float(.5*(Line.height(A)+Line.height(B))))*100.f,
                    FVector(float(std::hypot(Axis.length(),Rise))+Extra,FMath::Sqrt(FMath::Square(Y1-Y0)+FMath::Square(Z1-Z0))+.12f,Thick));
            };
            struct FFoot {float X,Y,C,S,L,W;};
            TArray<FFoot> Feet;
            const auto* Last=Town::first(Start+500.);
            for(const auto* b=Town::first(Start);b!=Last;++b){
                const float X=float(b->m*.1-Start);
                const double M=TileStartM+X,Along=Start+X;
                float L=b->length*.1f,W=b->depth*.1f,H=b->height*.1f,Yaw=b->yaw*.1f,Y=b->lateral*.1f;
                const int Side=Y<0.f?-1:1;
                const float Turned=FMath::DegreesToRadians(Yaw);
                const float Reach=.5f*(L*FMath::Abs(FMath::Sin(Turned))+W*FMath::Cos(Turned));
                const float Cut=CutHeight(M,Side);
                const float Near=FMath::Abs(Y)-Reach,Need=Clear(M,Side)+(Cut>0.f?2.4f:.4f);
                const bool Bore=Line.regionalCovered(M);
                if(!Bore && Near<Need){
                    if(Need-Near>7.f)continue;
                    Y+=Side*(Need-Near);
                }
                const float Soil=Town::ground(Along,Y);
                float Z=b->base*.1f;
                if(Bore && FMath::Abs(Y)<14.f+Reach)Z=FMath::Max(Z,10.6f);
                Z=FMath::Max(Z,FMath::Abs(Y)-Reach<16.f && Cut>0.f?Cut-.3f:Soil-.4f);
                const auto& Model=Town::Models[b->kind];
                if((L<W)!=(Model.length<Model.depth) && FMath::Abs(L-W)>.8f){Swap(L,W);Yaw+=90.f;}
                const float C=FMath::Cos(FMath::DegreesToRadians(Yaw)),S=FMath::Sin(FMath::DegreesToRadians(Yaw));
                const float Mid=Middle(M);
                Feet.Add({X,Y,C,S,L*.5f,W*.5f});
                // Terraced plots: a retaining base carries a house on the slope.
                if(Z-Soil>.7f && !Bore)Place(TC_Viaduct,X,Mid+Y,.5f*(Z+Soil)-.4f,Yaw,L+.7f,W+.7f,Z-Soil+.9f);
                const int Parts=FMath::Clamp(FMath::RoundToInt(L/Model.length),1,8);
                const bool Turn=((b->m+b->lateral)&1)!=0;
                for(int i=0;i<Parts;++i){
                    const float D=L*((i+.5f)/Parts-.5f);
                    Place(Ch(b->kind),X+D*C,Mid+Y+D*S,Z,Yaw+(Turn?180.f:0.f),L/(Parts*Model.length),W/Model.depth,H/Model.height);
                }
            }
            for(int Strip=0;Strip<20;++Strip){
                const double A=TileStartM+Strip*25.,B=A+25.,M=A+12.5,Along=BranchLine.local(M);
                if(Along<-13. || Along>22113.)continue;
                const float X=OffsetX(M),Mid=Middle(M);
                const bool Bore=Line.regionalCovered(M),Span=!Bore && [&]{
                    const auto* Road=ot::rail::nearestGrade(BranchLine.info->key,Along);
                    return Road?Road->inStrip(Along) && !Road->above():Land.deck(Along);
                }();
                const bool High=Span || Raised(Along);
                // A street below the bridge stays open through the bank.
                const auto G=[&](float Y){
                    const float Soil=Town::ground(Along,Y);
                    return Span && FMath::Abs(Y)<61.f?FMath::Min(Soil,-7.6f):Soil;
                };
                const int Plot=FMath::Max(0,int(Along/25.));
                const auto Vary=[&](int Salt){return float((Plot*7919+Salt*104729)%997)/997.f;};
                if(Bore){
                    const float Roof=FMath::Max(10.3f,G(0.f));
                    Slab(A,B,-14.f,FMath::Max(10.3f,G(-14.f)),0.f,Roof,1.3f,1.6f);
                    Slab(A,B,0.f,Roof,14.f,FMath::Max(10.3f,G(14.f)),1.3f,1.6f);
                }else if(High)Slab(A,B,-Clear(M,-1),G(-8.f),Clear(M,1),G(8.f),6.f,1.4f);
                else Slab(A,B,-Clear(M,-1)-.4f,-.24f,Clear(M,1)+.4f,-.24f,10.f,1.1f);
                for(int Side:{-1,1}){
                    float Y=Bore?14.f:Clear(M,Side),Z=Bore?FMath::Max(10.3f,G(Side*14.f)):High?G(Side*FMath::Min(Y,14.f)):-.24f;
                    const float Cut=Bore || Span?0.f:CutHeight(M,Side);
                    if(Cut>0.f){
                        for(float Dx:{Side>0?-12.5f:12.5f,0.f})
                            Place(Ch(Town::Wall),X+Dx,Mid+Side*Y,-.3f,Side>0?0.f:180.f,1.012f,1.f,(Cut+.3f)/6.f);
                        Y+=1.55f;Z=Cut;
                    }else if(!Bore && !High && G(Side*(Y+4.f))<-1.2f){
                        const float Foot=G(Side*(Y+5.f));
                        Slab(A,B,Side*Y,Z,Side*(Y-1.65f*Foot),Foot,6.f,1.2f);
                        Y-=1.65f*Foot;Z=Foot;
                    }
                    // Lanes, yards and car parks fill the town between buildings;
                    // slopes, parks and the odd plot stay green.
                    const char Cover=Along>22000.?'c':Land.side(Along,Side);
                    const bool Green=Bore || Cover=='g' || Cover=='f' || FMath::Abs(G(Side*60.f)-G(Side*14.f))>6.f;
                    int Ring=0;
                    for(float Next:{14.f,28.f,60.f,120.f,230.f}){
                        ++Ring;
                        if(Next<Y+3.f)continue;
                        const float End=G(Side*Next);
                        const bool Grass=Green || (Next<15.f && Cut<=0.f) || Vary(211+Ring*7+Side)<(Along>17950.?.04f:.17f);
                        Slab(A,B,Side*Y,Z,Side*Next,End,10.f,Next>100.f?26.f:Next>50.f?11.f:3.4f,Grass?TC_Ground:TC_Pave);
                        Y=Next;Z=End;
                    }
                    if(Along>22000.)continue;
                    const float Edge=Bore?6.f:Clear(M,Side)+(Cut>0.f?2.f:0.f);
                    const char Close=Land.side(Along,Side);
                    const bool Steep=FMath::Abs(G(Side*60.f)-G(Side*14.f))>6.f;
                    const bool Wood=Close=='g' || Steep || Bore;
                    // Kannai to Yokohama is wall to wall offices with the odd street tree.
                    const bool Downtown=Along>17950. && !Wood;
                    const int Trees=Wood?7:Downtown?(Vary(305+Side)<.36f?1:0):Close=='c' || Close=='i'?1:2;
                    for(int n=0;n<Trees;++n){
                        const float Tx=X-12.f+24.f*Vary(n*3+Side+11),Ty=Side*(Edge+1.6f+(Wood?52.f:34.f)*FMath::Square(Vary(n*5+Side+37)));
                        bool Free=true;
                        for(const auto& f:Feet){
                            const float Dx=Tx-f.X,Dy=Ty-f.Y;
                            if(FMath::Abs(Dx*f.C+Dy*f.S)<f.L+1.7f && FMath::Abs(Dy*f.C-Dx*f.S)<f.W+1.7f){Free=false;break;}
                        }
                        if(!Free)continue;
                        const float Size=Downtown?.42f+.26f*Vary(n+71+Side):(High?.7f:.62f)+.62f*Vary(n+71+Side);
                        float Tz=Bore && FMath::Abs(Ty)<14.f?FMath::Max(10.3f,G(Ty)):G(Ty);
                        if(Cut>0.f && FMath::Abs(Ty)<16.f)Tz=FMath::Max(Tz,Cut);
                        // Keep footprint checks and low shrubs. Use slimmer street trees
                        // by the offices and a mixed canopy on the wooded slopes.
                        const float MixNG=ot::scenery::review::detail(Plot,Side,401+n);
                        const bool ElmNG=MixNG<(Downtown?.83f:Wood?.31f:.56f);
                        const int32 KindNG=n%4==3?TC_LeafBush:ElmNG?TC_LeafElm:TC_LeafOak;
                        Place(KindNG,Tx,Mid+Ty,Tz-.15f,360.f*Vary(n+91),Size,Size,Size);
                    }
                    if(Bore)continue;
                    // Ivy and grass over the rim and the foot of a cutting.
                    if(Cut>0.f){
                        if(Vary(131+Side)>.35f)Place(TC_LeafBush,X+8.f*(Vary(133+Side)-.5f),Mid+Side*(Edge+.7f),Cut-.5f,Side>0?0.f:180.f,1.7f,.62f,.55f);
                        Place(TC_LeafGrass,X,Mid+Side*(Edge-2.8f),-.2f,Side>0?0.f:180.f,1.4f,.7f,.8f);
                    }
                    for(const auto& r:Town::Reeds)if(r.side==Side && Along>=r.from && Along<r.to)
                        for(int n=0;n<4;++n)Place(TC_LeafSedge,X-10.f+6.6f*n+2.f*Vary(n+151),
                            Mid+Side*(FMath::Abs(float(BranchLine.edge(M,Side>0))-Mid)+1.9f+1.2f*Vary(n+157)),-.2f,360.f*Vary(n+163),1.5f,1.3f,1.45f+.5f*Vary(n+167));
                    for(const auto& r:Town::Express)if(r.side==Side && Along>=r.from && Along<r.to)
                        Place(Ch(Town::Highway),X-12.5f,Mid+Side*r.value,G(Side*r.value),0.f,1.03f);
                }
                // Across the station throat: Yokosuka, Tokaido and freight pairs.
                // Endpoints are evaluated in route metres, including tile seams.
                if(Along>=700. && Along<2525.){
                    const auto Turn=[](double u){
                        const double t=std::max(0.,u-1200.);
                        return .00011*t*t;
                    };
                    const auto BranchY=[&](double u,int k){
                        return -12.-4.5*k-(k>=4?4.*std::clamp((u-300.)/100.,0.,1.):0.)-Turn(u);
                    };
                    const auto TrackNG=[&](double u,double v,double l,double r,double z,double endZ,bool bridge){
                        Chord(TC_WayTrack,u,v,l,r,6.25,.055,float(z),false,false,1.f,endZ-z);
                        Chord(TC_WayWire,u,v,l,r,12.5,.025,float(z),false,false,1.f,endZ-z);
                        if(bridge || Span){
                            Place(TC_Viaduct,OffsetX((u+v)*.5),float((l+r)*.5),float((z+endZ)*.5)-.68f,
                                float(std::atan2(r-l,v-u)/ot::rail::Rad),float(std::hypot(v-u,r-l)+.15),4.3f,1.f);
                        }else Place(TC_Gravel,OffsetX((u+v)*.5),float((l+r)*.5),-.18f,
                            float(std::atan2(r-l,v-u)/ot::rail::Rad),float(std::hypot(v-u,r-l)+.15),4.6f,.25f);
                    };
                    for(int h=0;h<4;++h){
                        const double u=A+h*6.25,v=u+6.25;
                        for(int k=0;k<6;++k)TrackNG(u,v,BranchY(u,k),BranchY(v,k),0.,0.,false);
                        if(u>=400. && u<2400.){
                            const auto FlyY=[](double m){
                                double t=std::clamp((m-980.)/730.,0.,1.);
                                return -34.+5.*std::clamp((m-400.)/140.,0.,1.)+23.*t*t*(3.-2.*t)+6.*std::clamp((m-2250.)/150.,0.,1.);
                            };
                            const auto FlyZ=[](double m){return std::clamp(std::min(m-400.,2250.-m)/620.,0.,1.)*10.5;};
                            const double z=FlyZ(u);
                            TrackNG(u,v,FlyY(u),FlyY(v),z,FlyZ(v),z>.01 || FlyZ(v)>.01);
                            if(h==0 && z>2. && (u<950. || u>1640.) && !Span)
                                Place(TC_Viaduct,OffsetX(u),float(FlyY(u)),float(z*.5-.65),0,1.55f,1.65f,float(z-1.1));
                        }
                    }
                    if(Strip%2==0)for(int k:{0,2,4})Place(TC_Gantry,OffsetX(A),float(BranchY(A,k)-4.5),0,0,1.f,1.f,1.f);
                }
                if(!Bore && Along>=4000.)for(const auto& y:Town::Yards)if(Along>=y.from && Along<y.to)for(int n=0;n<int(y.value);++n){
                    const auto Lateral=[&](double At){return (y.side>0?BranchLine.opposite(At):0.)+y.side*4.1*(n+1);};
                    for(int h=0;h<2;++h){
                        const double U=A+12.5*h;
                        if(BranchLine.edge(U,y.side>0)*y.side>BranchLine.opposite(U)*(y.side>0)+2.3)continue;
                        Chord(TC_WayTrack,U,U+6.25,Lateral(U),Lateral(U+6.25),6.25,.058);
                        Chord(TC_WayTrack,U+6.25,U+12.5,Lateral(U+6.25),Lateral(U+12.5),6.25,.058);
                    }
                }
            }
        }
