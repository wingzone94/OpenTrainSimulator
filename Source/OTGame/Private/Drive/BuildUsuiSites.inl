// Maruyama and Kumanotaira, the two signal stations on Usui Pass, as filmed
// from the cab of an EF63 in June 1997 (see docs/UsuiPass.md). "West" runs up
// to Karuizawa; the hill side carries the up track, the valley the down track.
constexpr double MaruyamaG=132800.,KumanotairaG=137200.;
const int PassWest=BranchLine.kind()==BranchKind::AsamaUp?-1:1;
const auto SiteAt=[&](double G){return TileStartM+(G-PassM(TileStartM))*PassWest;};
const auto SiteHere=[&](double G){
    if(PassM(TileStartM)<0.)return false;
    const double M=SiteAt(G);return M>=TileStartM && M<TileStartM+500.;
};
// Extra width beside the formation: platforms, siding, buildings.
const auto SitePush=[&](double At,int Side)->float{
    const double G=PassM(At);
    const bool Hill=Side==PassWest;
    if(G>137030. && G<137370.)return Hill?6.4f:27.f;
    if(G>132735. && G<132890.)return Hill?23.f:0.f;
    return 0.f;
};
if(PassM(TileStartM)>0. && PassM(TileStartM)<ot::game::expansion::AsamaLength){
    const float HillOut=float(PassWest);
    const auto Rim=[&](double M,bool Hill){return float(BranchLine.edge(M,(PassWest>0)==Hill));};
    // Lateral place, metres beyond the edge of the formation.
    const auto Out=[&](double M,bool Hill,float Off){return Rim(M,Hill)+(Hill?HillOut:-HillOut)*Off;};
    // A straight piece along the line, following bends and the gradient.
    const auto Slab=[&](int Channel,double A,double B,bool Hill,float Off,float Z,float W,float H,float Lean=0.f){
        const auto U=Line.point(A,Out(A,Hill,Off)),V=Line.point(B,Out(B,Hill,Off));
        const auto Axis=V-U,P=(U+V)*.5-TileOrigin;
        const double Rise=Line.height(B)-Line.height(A);
        const float Side=Hill?HillOut:-HillOut;
        Slot.Instances[Channel].Emplace(
            FRotator(float(std::atan2(Rise,Axis.length())/ot::rail::Rad),float(Axis.degrees()),-Side*Lean),
            FVector(float(P.x),float(P.y),Z+float(.5*(Line.height(A)+Line.height(B))))*100.f,
            FVector(float(std::hypot(Axis.length(),Rise))+.12f,W,H));
    };
    // Latticed crossbeams of grey steel over both tracks.
    const auto Portal=[&](double G,float HillOff,float ValleyOff){
        if(!SiteHere(G))return;
        const double M=SiteAt(G);const float X=OffsetX(M);
        const float P=Out(M,true,HillOff),Q=Out(M,false,ValleyOff),Mid=.5f*(P+Q),Wide=FMath::Abs(P-Q);
        for(float Y:{P,Q}){
            for(int e:{-1,1})Place(TC_Viaduct,X+e*.23f,Y,3.8f,0,.1f,.13f,8.f);
            for(int r=0;r<9;++r)Place(TC_Viaduct,X,Y,.5f+.86f*r,0,.46f,.06f,.06f);
        }
        for(float Z:{6.75f,7.55f})Place(TC_Viaduct,X,Mid,Z,0,.14f,Wide,.1f);
        const int Bays=FMath::Max(3,int(Wide/1.4f));
        for(int k=0;k<=Bays;++k)Place(TC_Viaduct,X,FMath::Lerp(P,Q,float(k)/Bays),7.15f,0,.07f,.07f,.8f);
    };
    // Low platforms of the old stations: a stone face, a paler coping, grass.
    const auto OldPlatform=[&](double From,double To,bool Hill,float Off,float Wide,float High){
        for(double G=From;G<To-.1;G+=12.5){
            if(!SiteHere(G))continue;
            const double A=SiteAt(G),B=SiteAt(G+12.5),Lo=std::min(A,B),Hi=std::max(A,B);
            Slab(TC_Viaduct,Lo,Hi,Hill,Off,.5f*High-.2f,Wide,High+.4f);
            Slab(TC_Viaduct,Lo,Hi,Hill,Off-.5f*Wide+.16f,High+.03f,.42f,.12f);
            const double M=.5*(A+B);
            for(int n:{-1,1})Place(TC_LeafGrass,OffsetX(M)+3.4f*n,Out(M,Hill,Off+.24f*Wide),High-.12f,n*37.f,.95f,.6f,.34f);
        }
    };
    // Crossovers between the two running lines.
    const auto Crossover=[&](double G){
        for(int j=0;j<6;++j){
            const double Ga=G+6.25*j;if(!SiteHere(Ga))continue;
            const double A=SiteAt(Ga),B=SiteAt(Ga+6.25),Lo=std::min(A,B),Hi=std::max(A,B);
            const auto Y=[&](double M){
                const double T=(PassM(M)-G)/37.5,Q=T*T*(3.-2.*T);
                const double Up=Rim(M,true)-2.*HillOut,Down=Rim(M,false)+2.*HillOut;
                return Down+(Up-Down)*Q;
            };
            Chord(TC_WayTrack,Lo,Hi,Y(Lo),Y(Hi),6.25,.05);
        }
    };
    const auto Cabinet=[&](double G,bool Hill,float Off,bool Hut){
        if(!SiteHere(G))return;
        const double M=SiteAt(G);const float X=OffsetX(M),Y=Out(M,Hill,Off);
        if(!Hut){Place(TC_Render,X,Y,.62f,0,.9f,.7f,1.5f);Place(TC_Viaduct,X,Y,-.1f,0,1.2f,1.f,.3f);return;}
        Place(TC_Render,X,Y,1.2f,0,5.2f,3.2f,2.8f);
        Place(TC_Timber,X,Y,2.72f,0,6.f,4.f,.26f);
        Place(TC_Glass,X-1.2f,Y-(Hill?HillOut:-HillOut)*1.6f,1.55f,0,1.3f,.06f,.9f);
        Place(TC_Timber,X+1.4f,Y-(Hill?HillOut:-HillOut)*1.61f,.95f,0,.85f,.06f,1.95f);
    };
    // Building with its own straight axis; u along it, v away from the line.
    struct FFrame {FVector Base;float C,N,Yaw,Face;};
    const auto Frame=[&](double G,bool Hill,float Off){
        const double M=SiteAt(G);const auto P=Line.point(M,Out(M,Hill,Off))-TileOrigin;
        const float Yaw=float((Line.point(M+4.,0.)-Line.point(M-4.,0.)).degrees());
        return FFrame{FVector(float(P.x),float(P.y),float(Line.height(M))),FMath::Cos(FMath::DegreesToRadians(Yaw)),
            FMath::Sin(FMath::DegreesToRadians(Yaw)),Yaw,Hill?HillOut:-HillOut};
    };
    const auto Block=[&](const FFrame& F,int Channel,float U,float V,float Z,float Su,float Sv,float Sz,float Lean=0.f){
        const float W=V*F.Face;
        Slot.Instances[Channel].Emplace(FRotator(0,F.Yaw,-F.Face*Lean),
            (F.Base+FVector(U*F.C-W*F.N,U*F.N+W*F.C,Z))*100.f,FVector(Su,Sv,Sz));
    };
    // Maruyama: the battery and machine houses of the 1912 substation stand
    // end to end beside the up line, roofs already sinking under creepers.
    if(SiteHere(MaruyamaG-45.) || SiteHere(MaruyamaG+45.)){
        Slot.Channels[TC_Pave]->SetMaterial(0,Materials[MatBrick]);
        const struct {double G;float L;int Bays;} House[]={{MaruyamaG-20.,23.f,8},{MaruyamaG+12.,29.f,10}};
        for(const auto& h:House){
            if(!SiteHere(h.G))continue;
            constexpr float Deep=10.2f,Wall=5.9f,Pitch=27.f;
            const auto F=Frame(h.G,true,11.6f);
            Block(F,TC_Viaduct,0,0,.1f,h.L+.5f,Deep+.5f,.9f);
            Block(F,TC_Pave,0,0,.5f*Wall+.3f,h.L,Deep,Wall);
            Block(F,TC_Pave,0,0,Wall+.18f,h.L+.4f,Deep+.4f,.36f);
            const float Bay=h.L/h.Bays;
            for(int Face:{-1,1})for(int k=0;k<=h.Bays;++k){
                Block(F,TC_Pave,(k-.5f*h.Bays)*Bay,Face*(.5f*Deep+.09f),.5f*Wall+.3f,.5f,.26f,Wall);
                if(k==h.Bays)continue;
                const float U=(k+.5f-.5f*h.Bays)*Bay,V=Face*(.5f*Deep+.02f);
                const bool Door=k==h.Bays/2;
                const float Foot=Door?.5f:1.45f,Spring=4.05f,R=.62f;
                Block(F,Door?TC_Timber:TC_Glass,U,V,.5f*(Foot+Spring),2.f*R,.08f,Spring-Foot);
                for(int j=0;j<4;++j){
                    const float Z=R*(j+.5f)/4.f;
                    Block(F,TC_Glass,U,V,Spring+Z,2.f*FMath::Sqrt(R*R-Z*Z),.08f,R/4.f+.01f);
                }
                Block(F,TC_Viaduct,U,V+Face*.05f,Foot-.08f,1.6f,.2f,.16f);
                if(!Door){
                    Block(F,TC_Timber,U,V+Face*.03f,.5f*(Foot+Spring)+.2f,.07f,.07f,Spring-Foot+.6f);
                    for(int j=1;j<4;++j)Block(F,TC_Timber,U,V+Face*.03f,Foot+j*(Spring-Foot)/4.f+.2f,2.f*R,.07f,.06f);
                }
            }
            // Gables in brick courses under two slopes.
            const float Rise=.5f*Deep*FMath::Tan(FMath::DegreesToRadians(Pitch));
            for(int e:{-1,1})for(int j=0;j<7;++j)
                Block(F,TC_Pave,e*(.5f*h.L-.2f),0,Wall+.36f+Rise*(j+.5f)/7.f,.42f,Deep*(1.f-(j+.5f)/7.f),Rise/7.f+.01f);
            const float Slope=(.5f*Deep+.75f)/FMath::Cos(FMath::DegreesToRadians(Pitch));
            for(int e:{-1,1}){
                const float V=e*.5f*(.5f*Deep+.75f);
                Block(F,TC_Timber,0,V,Wall+.46f+Rise-FMath::Abs(V)*FMath::Tan(FMath::DegreesToRadians(Pitch)),h.L+1.2f,Slope,.16f,-e*Pitch);
            }
            // Ventilators on the ridge.
            for(int k=0;k<3;++k){
                const float U=(k-1)*h.L*.3f;
                Block(F,TC_Timber,U,0,Wall+Rise+.85f,1.7f,1.1f,1.1f);
                Block(F,TC_Timber,U,0,Wall+Rise+1.45f,2.1f,1.6f,.14f);
            }
            for(int k=0;k<9;++k){
                const float U=(k-4)*h.L/9.6f,V=(k%2?-1.f:1.f)*(1.1f+.33f*(k%4));
                const auto P=F.Base+FVector(U*F.C-V*F.Face*F.N,U*F.N+V*F.Face*F.C,Wall+.3f+Rise-FMath::Abs(V)*.5f);
                Slot.Instances[TC_LeafBush].Emplace(FRotator(0,47.f*k,0),P*100.f,FVector(.85f,.7f,.42f));
            }
        }
    }
    OldPlatform(MaruyamaG-37.5,MaruyamaG+37.5,true,3.1f,2.8f,.62f);
    for(double G:{132720.,132770.,132820.,132870.,132920.})Portal(G,1.2f,1.4f);
    Crossover(132885.);
    Cabinet(132902.,true,2.4f,false);Cabinet(132930.,false,4.4f,true);Cabinet(132738.,false,2.2f,false);
    // The white hut with a dark roof below the first tunnel.
    Cabinet(133700.,false,5.2f,true);

    // Kumanotaira: a shelf in the gorge, tunnels at both ends.
    OldPlatform(KumanotairaG-100.,KumanotairaG+75.,true,1.75f,3.1f,.74f);
    OldPlatform(KumanotairaG-112.5,KumanotairaG+87.5,false,1.75f,3.3f,.74f);
    for(double G=KumanotairaG-162.5;G<KumanotairaG+162.;G+=12.5){
        if(!SiteHere(G))continue;
        const double A=SiteAt(G),B=SiteAt(G+12.5),Lo=std::min(A,B),Hi=std::max(A,B),M=.5*(A+B);
        const double T=std::abs(G+6.25-KumanotairaG);
        // Sprayed and boarded concrete below the cliff, higher in the middle.
        const float High=float(11.5-4.5*std::min(1.,T/150.))+.9f*float((int(G)/12)%3);
        constexpr float Lean=62.f;
        const float Run=High/FMath::Tan(FMath::DegreesToRadians(Lean));
        Slab(TC_Viaduct,Lo,Hi,true,5.1f+.5f*Run+.35f,.5f*High-.5f,High/FMath::Sin(FMath::DegreesToRadians(Lean)),.8f,Lean);
        Slab(TC_Ground,Lo,Hi,true,5.1f+Run+3.f,High-3.3f,6.f,6.f);
        for(int n=0;n<3;++n){
            const float V=float((int(G)*31+n*7919)%997)/997.f;
            Place(n==1?TC_LeafBush:n?TC_LeafElm:TC_LeafOak,OffsetX(M)-4.f+4.f*n,Out(M,true,5.6f+Run+3.1f*V),High-.5f,330.f*V,.7f+.5f*V,.7f+.5f*V,.8f+.4f*V);
        }
        // The disused siding behind the valley platform, in cinders.
        Slab(TC_Gravel,Lo,Hi,false,11.6f,-.14f,17.f,.2f);
        const auto Y=[&](double At){return double(Out(At,false,7.1f));};
        for(int j=0;j<2;++j)Chord(TC_WayTrack,Lo+6.25*j,Lo+6.25*(j+1),Y(Lo+6.25*j),Y(Lo+6.25*(j+1)),6.25,.05);
        for(float D:{-3.1f,3.1f})Place(TC_Fence,OffsetX(M)+D,Out(M,false,24.6f),0,HillOut>0.f?180.f:0.f,1.05f,1.f,1.f);
    }
    for(int k=0;k<6;++k)Portal(KumanotairaG-142.+56.*k,4.2f,9.1f);
    Crossover(KumanotairaG-158.);Crossover(KumanotairaG+118.);
    Cabinet(KumanotairaG-128.,true,2.2f,false);Cabinet(KumanotairaG+104.,true,2.2f,false);
    Cabinet(KumanotairaG+30.,false,12.4f,true);Cabinet(KumanotairaG-150.,false,2.1f,false);
    if(SiteHere(KumanotairaG-92.)){
        // Substation: a plain white two-storey block, then its transformer yard.
        const auto F=Frame(KumanotairaG-92.,false,17.4f);
        Block(F,TC_Viaduct,0,0,.1f,24.6f,10.6f,.8f);
        Block(F,TC_Render,0,0,4.6f,24.f,10.f,8.6f);
        Block(F,TC_Viaduct,0,0,9.f,24.7f,10.7f,.36f);
        Block(F,TC_Render,-6.f,1.f,10.4f,8.f,6.f,2.6f);
        for(int Face:{-1,1})for(int k=0;k<7;++k)for(int r=0;r<2;++r){
            const float U=(k-3)*3.2f;
            if(!r && k==3){Block(F,TC_Timber,U,Face*5.03f,1.9f,2.3f,.08f,3.f);continue;}
            Block(F,TC_Glass,U,Face*5.03f,2.7f+3.9f*r,1.75f,.08f,1.55f);
            Block(F,TC_Viaduct,U,Face*5.07f,2.7f+3.9f*r,.06f,.08f,1.6f);
        }
        const auto Yard=[&](int Channel,float U,float V,float Z,float Su,float Sv,float Sz){Block(F,Channel,(U+26.f)*float(PassWest),V,Z,Su,Sv,Sz);};
        for(int k=0;k<3;++k){
            Yard(TC_Viaduct,-6.f+6.f*k,0,.15f,3.6f,3.f,.5f);
            Yard(TC_PaleGreen,-6.f+6.f*k,0,1.7f,2.5f,1.9f,2.6f);
            for(int n:{-1,0,1})Yard(TC_Render,-6.f+6.f*k+.7f*n,0,3.5f,.16f,.16f,1.f);
        }
        for(float U:{-10.f,0.f,10.f})for(float V:{-4.2f,4.2f})Yard(TC_Viaduct,U,V,3.7f,.22f,.22f,7.6f);
        for(float V:{-4.2f,4.2f})Yard(TC_Viaduct,0,V,7.4f,20.4f,.2f,.26f);
        for(float U:{-10.f,-5.f,0.f,5.f,10.f})Yard(TC_Viaduct,U,0,7.4f,.2f,8.6f,.22f);
    }
    // Brick mouths of the rack railway of 1893, left of the newer bores.
    for(int End:{0,1}){
        const double G=End?137370.:137030.;
        if(!SiteHere(G))continue;
        const double M=SiteAt(G);
        const bool Later=(End!=0)==(PassWest>0);   // bore ahead of the driver
        for(float Off:{12.6f,19.4f}){
            const float Y=Out(M,false,Off);
            const float Near=Later?-1.6f:1.6f;
            Place(TC_WayBrick,OffsetX(M)+Near,Y,0.f,Later?0.f:180.f);
            Place(TC_Timber,OffsetX(M)+(Later?4.f:-4.f),Y,2.6f,0,.3f,5.f,5.6f);
        }
    }
}
