// Higashi-Totsuka and Hodogaya. An island between the Yokosuka roads, the
// Tokaido pair to the east without platforms, the freight pair to the west.
// Blocks around the station are measured on the GSI aerial photograph; the
// distance to Hodogaya, and hence the hill, is compressed like the rest.
if(Line.Gates.totsuka.kind){
    const double Mark=Line.Gates.totsuka.mark;
    const auto Mine=[&](double M){return M>=TileStartM && M<TileStartM+500.;};
    const auto WestRoad=[&](double M,int k){return -(k?11.2:7.2)*Line.Gates.freight(M);};
    for(int n=0;n<40;++n){
        const double A=TileStartM+12.5*n,B=A+12.5,M=A+6.25;
        if(Line.Gates.freight(A)<=0. && Line.Gates.freight(B)<=0.)continue;
        for(int k:{0,1}){
            if(std::abs(WestRoad(M,k))<.4)continue;
            Chord(TC_WayTrack,A,M,WestRoad(A,k),WestRoad(M,k),6.25,.05);
            Chord(TC_WayTrack,M,B,WestRoad(M,k),WestRoad(B,k),6.25,.05);
            Chord(TC_WayWire,A,B,WestRoad(A,k),WestRoad(B,k),12.5,.025);
        }
        if(n%4==3 && Line.Gates.freight(M)>.95)Place(TC_Gantry,float(M-TileStartM),-11.2f,0,0,1.f,1.f,1.f);
    }
    // Wooded cut on both sides rising to the hill, then the hill itself.
    const double From=Mark+ot::rail::PlatformSites::HillFrom,To=Mark+ot::rail::PlatformSites::HillTo;
    const double Freight=Mark+ot::rail::PlatformSites::FreightPortal;
    for(int n=0;n<40;++n){
        const double A=std::max(From,TileStartM+12.5*n),B=std::min(To,TileStartM+12.5*(n+1));
        if(B-A<.01)continue;
        for(double Y:{2.,12.5})Chord(TC_Bore,A,B,Y,Y,25.,.108);
    }
    // The stock portal carries wing walls 10 m to either side, which would
    // stand on the neighbouring track. Here the mouths share one plain face.
    const auto Face=[&](float X,float In,float Y){
        constexpr int Parts=64;
        constexpr float Half=5.19f,Pitch=2.f*Half/Parts;
        for(int k=0;k<Parts;++k){
            const float Mid=-Half+Pitch*(k+.5f),Far=FMath::Min(1.f,(FMath::Abs(Mid)+.5f*Pitch)/Half);
            const float Low=2.304f+4.815f*FMath::Sqrt(1.f-Far*Far);
            Place(TC_Viaduct,X+In*.45f,Y+Mid,.5f*(Low+7.7f),0,.9f,Pitch+.004f,7.7f-Low);
        }
    };
    for(int End:{0,1}){
        const double P=End?To:From;
        if(End?(P<=TileStartM || P>TileStartM+500.):!Mine(P))continue;
        const float X=float(P-TileStartM);
        // One headwall over both mouths, up to the foot of the wood.
        const float In=End?-1.f:1.f;
        for(float Y:{2.f,12.5f})Face(X,In,Y);
        Place(TC_Viaduct,X+In*.45f,7.25f,3.7f,0,.9f,.5f,8.2f);
        Place(TC_Viaduct,X+In*.45f,-5.8f,3.7f,0,.9f,5.f,8.2f);
        Place(TC_Viaduct,X+In*.45f,20.1f,3.7f,0,.9f,4.6f,8.2f);
        Place(TC_Viaduct,X+In*.7f,7.f,9.7f,0,.9f,31.f,4.4f);
        Place(TC_Viaduct,X+In*.5f,7.f,11.95f,0,1.5f,31.6f,.4f);
    }
    if(Mine(Freight)){
        const float X=float(Freight-TileStartM);
        Face(X,1.f,-9.2f);
        Place(TC_Viaduct,X+.45f,-3.9f,3.7f,0,.9f,.4f,8.2f);
        Place(TC_Viaduct,X+.45f,-16.f,3.7f,0,.9f,3.1f,8.2f);
        Place(TC_Viaduct,float(Freight-TileStartM)+.7f,-9.6f,9.3f,0,.9f,11.6f,3.8f);
    }
    if(Freight+24.>TileStartM && Freight<TileStartM+500.)
        Chord(TC_Bore,std::max(Freight,TileStartM),std::min(Freight+24.,TileStartM+500.),-9.2,-9.2,25.,.05);
    for(int n=0;n<20;++n){
        const double M=TileStartM+12.5+25.*n,D=M-Mark;
        if(D<330. || D>1060.)continue;
        const float X=float(M-TileStartM);
        const auto Vary=[&](int Salt){return float((int(M/25.)*7919+Salt*104729)%997)/997.f;};
        const bool Over=Line.Gates.hill(M);
        const float High=14.f*float(ot::rail::Metropolitan::smooth(std::min((D-330.)/250.,(1060.-D)/220.)));
        const auto Bank=[&](float Y0,float Z0,float Y1,float Z1){
            // A sloped slab between two edges, grass on top.
            const float Tilt=FMath::Atan2(Z1-Z0,Y1-Y0),Wide=FMath::Sqrt(FMath::Square(Y1-Y0)+FMath::Square(Z1-Z0));
            const float Y=.5f*(Y0+Y1)+FMath::Sin(Tilt)*3.f,Z=.5f*(Z0+Z1)-FMath::Cos(Tilt)*3.f;
            const auto Frame=Line.at(M);const auto P=Frame.lateral(Y)-TileOrigin;
            Slot.Instances[TC_Ground].Emplace(FRotator(0,float(Frame.axis.degrees()),-FMath::RadiansToDegrees(Tilt)),
                FVector(float(P.x),float(P.y),Z+float(Line.height(M)))*100.f,FVector(26.2f,Wide+.2f,6.f));
        };
        if(Over){
            Bank(-60.f,High+3.f,-8.f,11.4f);Bank(-8.f,11.4f,22.f,11.4f);Bank(22.f,11.4f,74.f,High+3.f);
        }
        const bool Dived=M>=Freight;
        for(int Side:{-1,1}){
            const float Foot=Side<0?(Dived?(Over?-60.f:-3.9f):-16.2f):Over?74.f:20.1f;
            if(!Over){
                // Concrete retaining wall to the west, grass bank to the east.
                const float Wall=Side<0?FMath::Min(High,5.4f):FMath::Min(High,1.6f);
                if(Wall>.4f)Place(TC_Viaduct,X,Foot,.5f*Wall-.2f,0,25.1f,.6f,Wall+.4f);
                if(High>Wall+.6f){
                    if(Side<0)Bank(Foot-26.f,High,Foot,Wall);
                    else Bank(Foot,Wall,Foot+26.f,High);
                }
            }
            for(int t=0;t<7;++t){
                const float Out=3.f+5.6f*t+3.f*Vary(t+20*(Side+2)),Size=.7f+.6f*Vary(t+60*(Side+2));
                Place(t%3==2?TC_LeafBush:t%2?TC_LeafElm:TC_LeafOak,X-11.f+22.f*Vary(t+90*(Side+2)),Foot+Side*Out,
                    FMath::Max(-.3f,High*FMath::Min(1.f,Out/26.f)-.6f),360.f*Vary(t+7),Size,Size,Size*1.1f);
            }
            if(Over && Side<0)for(int t=0;t<9;++t)
                Place(t%2?TC_LeafElm:TC_LeafOak,X-11.f+22.f*Vary(t+300),-54.f+13.5f*t,12.f,360.f*Vary(t+330),1.f,1.f,1.1f);
        }
    }
    // Road and foot bridges in the pale green and blue of this stretch.
    for(const auto& Span:{std::pair<double,int>{-455.,0},{255.,1},{452.,0},{905.,1}}){
        const double M=Mark+Span.first;if(!Mine(M))continue;
        const float X=float(M-TileStartM),L=Span.second?3.2f:9.f;
        const int Paint=Span.second?TC_PaleBlue:TC_PaleGreen;
        Place(TC_Viaduct,X,4.f,7.55f,0,L,50.f,.5f);
        for(int e:{-1,1}){
            Place(Paint,X+e*(L*.5f+.08f),4.f,7.5f,0,.22f,50.f,1.3f);
            Place(Paint,X+e*(L*.5f+.05f),4.f,9.3f,0,.06f,50.f,.09f);
            for(int p=0;p<26;++p)Place(Paint,X+e*(L*.5f+.05f),-21.f+2.f*p,8.7f,0,.06f,.06f,1.3f);
            Place(TC_Viaduct,X,4.f+e*24.f,3.5f,0,L*.7f,1.4f,8.f);
        }
        Place(TC_Viaduct,X,6.9f+float(Line.Gates.widening(M)),3.5f,0,L*.6f,.8f,8.f);
    }
    // Concourse over all six roads, and the covered deck to the shopping
    // blocks 126 m to the east. One frame, so nothing bends with the rails.
    const double Hall=Mark-32.;
    if(Mine(Hall)){
        const auto Base=Line.at(Hall);const float Ground=float(Line.height(Hall));
        const auto Block=[&](int Ch,float Along,float East,float Z,float L,float W,float H,float Yaw=0.f){
            const auto P=Base.lateral(East)+Base.axis*Along-TileOrigin;
            Slot.Instances[Ch].Emplace(FRotator(0,float(Base.axis.degrees())+Yaw,0),
                FVector(float(P.x),float(P.y),Ground+Z)*100.f,FVector(L,W,H));
        };
        Block(TC_Viaduct,0,4.5f,7.f,27.f,46.f,.8f);
        Block(TC_Render,0,4.5f,11.9f,27.6f,46.6f,.5f);
        for(int e:{-1,1}){
            Block(TC_Render,e*13.3f,4.5f,8.f,.3f,46.f,1.5f);
            Block(TC_Glass,e*13.35f,4.5f,9.9f,.16f,45.4f,2.4f);
            for(int p=0;p<12;++p)Block(TC_Render,e*13.42f,-17.8f+4.05f*p,9.8f,.24f,.28f,3.2f);
            Block(TC_Render,0,4.5f+e*23.f,9.4f,27.f,.4f,4.4f);
            for(float Y:{-15.5f,4.84f,13.1f,24.6f})Block(TC_Viaduct,e*10.f,Y,3.4f,1.f,.9f,7.f);
        }
        // Stairs down to the island.
        for(int e:{-1,1})for(int t=0;t<20;++t)
            Block(TC_Viaduct,e*(13.6f+.34f*(19-t)),4.84f,1.05f+.15f*(t+1),.36f,2.3f,.3f*(t+1));
        // Deck, roof on slender posts, piers.
        Block(TC_Viaduct,0,77.f,6.9f,9.f,99.f,.8f);
        Block(TC_Render,0,77.f,11.1f,7.f,97.f,.25f);
        for(int p=0;p<13;++p)for(int e:{-1,1}){
            Block(TC_PaleGreen,e*3.f,31.f+7.8f*p,9.1f,.2f,.2f,4.f);
            Block(TC_PaleGreen,e*4.4f,31.f+7.8f*p,7.9f,.1f,7.8f,1.1f);
            if(p%3==1)Block(TC_Viaduct,e*2.6f,31.f+7.8f*p,3.3f,.9f,.9f,7.f);
        }
        // Shopping blocks with their towers.
        struct FMass {float Along,East,L,W,H;};
        for(const auto& b:{FMass{-7.f,190.f,100.f,126.f,31.f},{-7.f,304.f,100.f,53.f,29.f},{-7.f,387.f,100.f,58.f,29.f}}){
            Block(TC_Render,b.Along,b.East,.5f*b.H,b.L,b.W,b.H);
            for(int f=1;f<6;++f){
                Block(TC_Glass,b.Along,b.East,f*b.H/6.f+1.3f,b.L+.3f,b.W+.3f,1.5f);
                Block(TC_Viaduct,b.Along,b.East,f*b.H/6.f,b.L+.7f,b.W+.7f,.35f);
            }
            Block(TC_Viaduct,b.Along+22.f,b.East,b.H+2.2f,24.f,b.W*.4f,4.6f);
        }
        const auto Tower=[&](float Along,float East,float High,float Side){
            for(int a:{0,1})for(int e:{0,1})
                Block(TC_TownFlat28,Along+(a-.5f)*Side*.5f,East+(e-.5f)*Side*.5f,29.f,Side*.5f/28.f,Side*.5f/22.f,(High-29.f)/84.7f,0.f);
        };
        Tower(-42.f,214.f,113.f,46.f);Tower(5.f,302.f,109.f,44.f);Tower(-47.f,385.f,111.f,46.f);
        // Nearer streets, east then west of the line.
        struct FHouse {float Along,East,Yaw;int Mesh;float L,W,H;};
        for(const auto& b:{FHouse{-86.f,63.f,38.f,TC_TownOffice6,2.4f,1.2f,1.05f},{-52.f,58.f,20.f,TC_TownOffice6,1.1f,1.f,.8f},
            {48.f,66.f,0.f,TC_TownOffice3,1.6f,1.3f,1.3f},{78.f,84.f,0.f,TC_TownOffice6,1.4f,1.7f,1.f},{84.f,48.f,0.f,TC_TownOffice3,1.3f,1.1f,1.1f},
            {120.f,54.f,0.f,TC_TownFlat8,1.2f,1.f,1.f},{128.f,96.f,0.f,TC_TownOffice6,1.6f,2.f,.9f},{-140.f,66.f,28.f,TC_TownFlat11,1.6f,1.2f,1.f},
            {-190.f,54.f,30.f,TC_TownFlat11,1.9f,1.2f,1.f},{-238.f,42.f,32.f,TC_TownFlat11,1.9f,1.2f,1.f},{-286.f,34.f,34.f,TC_TownFlat11,1.8f,1.2f,1.f},
            {-150.f,122.f,0.f,TC_TownFlat15,3.2f,1.2f,.9f},{-240.f,100.f,4.f,TC_TownFlat8,2.6f,1.1f,1.f},
            {-48.f,-88.f,0.f,TC_TownOffice6,2.6f,6.2f,.95f},{-46.f,-206.f,0.f,TC_TownOffice3,3.f,4.f,1.3f},{76.f,-48.f,0.f,TC_TownOffice6,1.4f,1.3f,.8f},
            {76.f,-88.f,0.f,TC_TownOffice6,1.4f,2.2f,.8f},{112.f,-92.f,0.f,TC_TownFlat8,3.f,1.6f,1.f},{170.f,-54.f,4.f,TC_TownOffice10,4.6f,2.2f,.84f},
            {110.f,-166.f,0.f,TC_TownWorks,3.f,2.2f,1.7f},{-108.f,-42.f,0.f,TC_TownOffice3,1.6f,1.8f,1.1f},{-130.f,-90.f,0.f,TC_TownFlat5,2.f,2.6f,1.2f},
            {-190.f,-100.f,0.f,TC_TownFlat8,2.2f,3.4f,.9f},{-300.f,-130.f,8.f,TC_TownWorks,2.6f,6.f,1.5f}})
            Block(b.Mesh,b.Along,b.East,-.2f,b.L,b.W,b.H,b.Yaw);
        // Streets and car parks between the blocks, lanes along the line.
        for(int e:{-1,1})Block(TC_Pave,-65.f,e<0?-112.f:86.f,-.44f,510.f,e<0?186.f:122.f,.3f);
        for(int k=0;k<26;++k){
            const float A=-300.f+19.f*k,V=float((k*7919)%997)/997.f,U=float((k*104729)%991)/991.f;
            Block(k%3?TC_LeafOak:TC_LeafElm,A,27.f+3.f*V,-.3f,.6f+.3f*U,.6f+.3f*U,.7f+.3f*V,360.f*V);
            Block(k%3==1?TC_LeafElm:TC_LeafOak,A+6.f,-24.f-3.f*U,-.3f,.6f+.3f*V,.6f+.3f*V,.7f+.3f*U,360.f*U);
            // Parked cars would be lost at this distance; low shops are not.
            if(k%2==0 && (A<-70.f || A>95.f))Block(TC_HomeA+k%3,A,-34.f-5.f*V,-.3f,1.25f,1.1f,1.25f,180.f);
            if(k%2 && A<-90.f)Block(TC_HomeA+k%3,A,94.f+10.f*U,-.3f,1.2f,1.1f,1.2f);
        }
        // Paved squares on both sides, with rows of trees.
        Block(TC_Pave,34.f,-52.f,-.32f,62.f,58.f,.3f);Block(TC_Pave,0.f,56.f,-.32f,70.f,58.f,.3f);
        for(int t=0;t<12;++t){
            Block(TC_LeafElm,14.f+7.f*(t%6),t<6?-34.f:-66.f,-.2f,.7f,.7f,.75f,40.f*t);
            Block(TC_LeafOak,-28.f+11.f*(t%6),t<6?34.f:80.f,-.2f,.62f,.62f,.7f,50.f*t);
        }
    }
}
