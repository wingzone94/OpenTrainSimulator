// Yokokawa and Karuizawa as they stood until 1997. Sides, yard width, engine
// shed and station buildings follow the GSI aerial photographs of the 1970s;
// platforms (one side, a middle road, one island) follow the station history.
// Facing west the station building is on the right and the yard on the left.
struct FOldStation {double Middle=0.;int West=1;bool Yard=false,Karuizawa=false;};
TArray<FOldStation> OldStations;
if(ot::game::expansion::shinetsu(BranchLine.kind()) || BranchLine.kind()==BranchKind::AsamaUp)
    for(int n=0;n<BranchLine.info->count;++n){
        const std::string_view Id=BranchLine.info->stops[n].id;
        if(Id!="se_yokokawa" && Id!="se_karuizawa")continue;
        const double P=BranchLine.mark(n)-100.;
        if(std::abs(P-TileStartM-250.)<1300.)
            OldStations.Add({P,BranchLine.kind()==BranchKind::AsamaUp?-1:1,true,Id=="se_karuizawa"});
    }
const auto OldAt=[&](double At)->const FOldStation*{
    for(const auto& s:OldStations)if(std::abs(At-s.Middle)<650.)return &s;
    return nullptr;
};
// One ladder at each end; every siding leaves it at its own distance.
constexpr double YardEast=-345.,YardWest=315.;
const auto Sidings=[](const FOldStation& s){return s.Karuizawa?5:9;};
const auto YardReach=[&](const FOldStation& s,double At){
    const double W=(At-s.Middle)*s.West;
    return std::min(5.6+4.9*(Sidings(s)-1),std::max(0.,std::min(W-YardEast,YardWest-W)*.2));
};
const auto SidingAt=[&](const FOldStation& s,double At,int k){return std::min(5.6+4.9*k,YardReach(s,At));};
// Outermost running road on the yard side, and the direction away from it.
const auto YardLine=[&](const FOldStation& s,double At){return float(BranchLine.edge(At,s.West<0)-(s.West<0?2.:-2.));};
const auto YardPush=[&](double At,int Side)->float{
    const auto* s=OldAt(At);
    if(!s || Side!=-s->West)return 0.f;
    const float Reach=float(YardReach(*s,At));
    const double W=(At-s->Middle)*s->West;
    // Shed and turntable lead at Yokokawa, the Shinkansen site at Karuizawa.
    const float Beyond=s->Karuizawa?(W>-300. && W<330.?26.f:0.f):(W>185. && W<395.?34.f:0.f);
    return Reach+Beyond;
};
const auto OldRoof=[&](double A,double B,double Y,bool Single){
    // Timber canopy: posts, tie beams and two low slopes under dark boards.
    const double M=.5*(A+B);const float X=OffsetX(M),L=float(B-A);
    for(int n:{-1,1}){
        const float Px=X+n*L*.25f;
        Place(TC_Timber,Px,float(Y),2.8f,0,.2f,.2f,3.6f);
        Place(TC_Timber,Px,float(Y),4.36f,0,.18f,Single?4.7f:5.3f,.2f);
        for(int e:{-1,1})Place(TC_Timber,Px,float(Y)+e*.62f,4.02f,0,.12f,.86f,.12f);
    }
    for(int e:{-1,1}){
        Place(TC_Timber,X,float(Y)+e*1.4f,4.5f,0,L+.1f,2.72f,.1f);
        Place(TC_Timber,X,float(Y)+e*.7f,4.62f,0,L+.1f,1.4f,.12f);
        Place(TC_Timber,X,float(Y)+e*2.74f,4.42f,0,L+.1f,.08f,.3f);
    }
};
// Latticed steel portals, brown with age, over the station and the yard alike.
for(int n=0;n<10;++n){
    const double M=TileStartM+18.75+50.*n;
    const auto* s=OldAt(M);
    if(!s || Line.regionalCovered(M) || Line.regionalCovered(M-20.) || Line.regionalCovered(M+20.))continue;
    const float X=OffsetX(M),Low0=float(BranchLine.edge(M,false))-1.45f,High0=float(BranchLine.edge(M,true))+1.45f;
    const float Yard=float(YardReach(*s,M));
    const auto Post=[&](float Y){
        for(int e:{-1,1})Place(TC_Timber,X+e*.24f,Y,3.7f,0,.09f,.12f,7.8f);
        for(int r=0;r<9;++r)Place(TC_Timber,X,Y,.5f+.85f*r,0,.5f,.06f,.06f);
    };
    float From=Low0,To=High0;
    if(Yard>4.f)(s->West>0?From:To)+=(s->West>0?-1.f:1.f)*(Yard+1.2f);
    Post(From);Post(To);
    if(Yard>4.f)Post(s->West>0?Low0:High0);
    const int Bays=FMath::Max(3,int((To-From)/1.5f));
    for(float Z:{6.85f,7.6f})Place(TC_Timber,X,.5f*(From+To),Z,0,.13f,To-From,.1f);
    for(int k=0;k<=Bays;++k)Place(TC_Timber,X,FMath::Lerp(From,To,float(k)/Bays),7.22f,0,.07f,.07f,.75f);
}
const auto Tall=[&](float Least){
    auto Size=Slot.Instances[TC_Hill].Last().GetScale3D();
    Size.Z=FMath::Max(Size.Z,Least);Slot.Instances[TC_Hill].Last().SetScale3D(Size);
};
for(const auto& s:OldStations){
    const float Out=s.West>0?-1.f:1.f;
    const auto At=[&](double W){return s.Middle+W*s.West;};
    const auto Mine=[&](double W){const double M=At(W);return M>=TileStartM && M<TileStartM+500.;};
    const int Count=Sidings(s);
    for(int n=0;n<40;++n){
        const double A=TileStartM+12.5*n,B=A+12.5,M=A+6.25,W=(M-s.Middle)*s.West;
        const double Wide=YardReach(s,M);
        if(Wide<=0. || W<YardEast || W>YardWest)continue;
        const float Zero=YardLine(s,M);
        Place(TC_Gravel,OffsetX(M),Zero+Out*float(.5*Wide+1.6),-.16f,0,12.9f,float(Wide)+3.6f,.2f);
        for(int k=0;k<Count;++k){
            const double U=SidingAt(s,A,k),V=SidingAt(s,B,k);
            const double Inner=k?5.6+4.9*(k-1):0.;
            // Behind its own switch a siding is only the ladder.
            if(std::max(U,V)<=Inner+.02)continue;
            const double U0=std::max(U,Inner),V0=std::max(V,Inner);
            Chord(TC_WayTrack,A,B,YardLine(s,A)+Out*U0,YardLine(s,B)+Out*V0,6.25,.05);
            if(k<(s.Karuizawa?3:6))Chord(TC_WayWire,A,B,YardLine(s,A)+Out*U0,YardLine(s,B)+Out*V0,12.5,.025);
        }
    }
    // EF63 pairs wait for the next train. Same models as the banking engines.
    if(!s.Karuizawa)for(const auto& P:{std::pair<double,int>{-52.,2},{34.,3},{-118.,4},{96.,5}}){
        for(int e:{0,1}){
            const double W=P.first+(e?-18.44:0.);
            if(!Mine(P.first))continue;
            const double M=At(W);
            Place(e?TC_ParkRear:TC_ParkEnd,OffsetX(M),YardLine(s,M)+Out*float(5.6+4.9*P.second),0.f,s.West>0?0.f:180.f);
        }
    }
    if(!s.Karuizawa){
        // Engine depot west of the platforms, beside the last sidings.
        const struct {double W;float Off,L,D,H;int Mesh;} Shed[]={{240.,16.f,1.6f,1.5f,1.25f,TC_Shed},{290.,17.f,1.5f,1.4f,1.35f,TC_Shed},
            {338.,14.f,1.3f,1.f,1.1f,TC_Shed},{372.,13.f,1.f,.9f,.95f,TC_Shed}};
        for(const auto& b:Shed)if(Mine(b.W)){
            const double M=At(b.W);
            Place(b.Mesh,OffsetX(M),YardLine(s,M)+Out*(float(YardReach(s,M))+b.Off),-.1f,s.West>0?180.f:0.f,b.L,b.D,b.H);
        }
        // Water tower and fuel stand beside the shed road.
        if(Mine(205.)){
            const double M=At(205.);const float Y=YardLine(s,M)+Out*(float(YardReach(s,M))+8.f);
            for(float Dx:{-1.6f,1.6f})for(float Dy:{-1.6f,1.6f})Place(TC_Viaduct,OffsetX(M)+Dx,Y+Dy,3.6f,0,.36f,.36f,7.4f);
            Place(TC_Viaduct,OffsetX(M),Y,8.9f,0,4.6f,4.6f,3.3f);
        }
    } else {
        // Work on the Hokuriku Shinkansen: frames, scaffolding, blue sheets.
        for(int n=0;n<24;++n){
            const double W=-276.+25.*n;if(!Mine(W))continue;
            const double M=At(W);const float X=OffsetX(M),Y=YardLine(s,M)+Out*(float(YardReach(s,M))+9.f);
            Place(TC_Sheet,X,Y,1.35f,0,25.05f,.07f,2.9f);
            for(int p=0;p<5;++p)Place(TC_Viaduct,X-10.f+5.f*p,Y+Out*.12f,1.5f,0,.07f,.07f,3.2f);
            const float Z=8.4f;
            for(float Dy:{5.f,17.f})Place(TC_Viaduct,X,Y+Out*Dy,.5f*Z,0,1.1f,1.1f,Z);
            Place(TC_Viaduct,X,Y+Out*11.f,Z-.5f,0,1.3f,14.f,1.1f);
            if(n>5 && n<20){
                Place(TC_Viaduct,X,Y+Out*11.f,Z+.35f,0,25.05f,15.f,.6f);
                if(n%3!=1)Place(TC_Sheet,X,Y+Out*3.2f,Z+3.1f,0,24.6f,.08f,5.6f);
                for(int p=0;p<5;++p)Place(TC_Viaduct,X-10.f+5.f*p,Y+Out*3.f,Z*.5f+3.f,0,.08f,.08f,Z+6.f);
                for(int r=0;r<4;++r)Place(TC_Viaduct,X,Y+Out*3.f,2.f+3.4f*r,0,25.f,.07f,.07f);
            }
        }
    }
    // Station building, forecourt shops and lamps on the town side.
    const auto TownSide=[&](double M,float Off){return float(BranchLine.edge(M,s.West>0))-Out*Off;};
    if(Mine(-6.)){
        const double M=At(-6.);const float X=OffsetX(M),Y=TownSide(M,7.6f);
        const float L=s.Karuizawa?34.f:25.f;
        Place(TC_Viaduct,X,Y,.25f,0,L+1.4f,8.6f,.9f);
        Place(TC_Render,X,Y,2.6f,0,L,7.4f,4.1f);
        for(int e:{-1,1})Place(TC_Timber,X,Y+e*3.74f,1.25f,0,L+.05f,.06f,1.3f);
        for(int k=0;k<7;++k)for(int e:{-1,1}){
            Place(TC_Timber,X+(k-3)*L/7.6f,Y+e*3.75f,2.95f,0,1.9f,.05f,1.5f);
            Place(TC_Viaduct,X+(k-3)*L/7.6f,Y+e*3.77f,2.95f,0,1.6f,.05f,1.2f);
        }
        const int Roof=s.Karuizawa?TC_RedRoof:TC_Timber;
        for(int r=0;r<6;++r)Place(Roof,X,Y,4.8f+.36f*r,0,L+1.5f-1.1f*r,9.6f-1.55f*r,.4f);
        if(s.Karuizawa){
            // Two gables over the entrance of the old white station.
            for(int e:{-1,1})for(int r=0;r<5;++r)Place(r<4?TC_Render:TC_RedRoof,X+e*8.4f,Y,5.1f+.6f*r,0,5.6f-1.1f*r,8.2f,.62f);
        }
        for(int e:{-1,1})Place(TC_Timber,X,Y+e*5.3f,3.55f,0,L-2.f,2.9f,.14f);
    }
    if(!s.Karuizawa){
        // Shops by the station, and the wooded hills close behind the town.
        for(int k=0;k<5;++k)if(const double W=-62.-17.*k;Mine(W)){
            const double M=At(W);
            Place(TC_HomeA+k%3,OffsetX(M),TownSide(M,11.f+1.3f*(k%2)),-.1f,s.West>0?0.f:180.f,1.2f,1.05f,.9f+.06f*k);
        }
        for(int k=0;k<6;++k)if(const double W=-420.+165.*k;Mine(W)){
            const double M=At(W);
            Place(TC_Hill,OffsetX(M),TownSide(M,132.f),-1.f,s.West>0?0.f:180.f,1.7f,1.5f,1.f);Tall(3.3f+.7f*((k*3)%4));
        }
    } else {
        for(int k=0;k<7;++k)if(const double W=-190.+58.*k;Mine(W) && std::abs(W+6.)>30.){
            const double M=At(W);
            for(int t:{0,1,2})Place(t%2?TC_LeafOak:TC_LeafElm,OffsetX(M)+9.f*t-9.f,TownSide(M,9.f+4.f*(t%2)),-.2f,71.f*k+40.f*t,1.1f,1.1f,1.35f);
        }
        // Woods behind the villas and the hills around the plateau. Heights and
        // distances are drawn in, as the view beyond 400 m is not modelled.
        for(int k=0;k<30;++k)if(const double W=-580.+40.*k;Mine(W)){
            const double M=At(W);
            for(int t=0;t<4;++t){
                const float V=float((k*7919+t*104729)%997)/997.f,Size=1.f+.5f*V;
                Place((k+t)%3?TC_LeafElm:TC_LeafOak,OffsetX(M)-15.f+10.f*t,TownSide(M,74.f+13.f*t+9.f*V),-.3f,360.f*V,Size,Size,Size*1.25f);
                if(t<3)Place((k+t)%3?TC_LeafOak:TC_LeafElm,OffsetX(M)-15.f+10.f*t,
                    YardLine(s,M)+Out*(float(YardReach(s,M))+42.f+12.f*t+9.f*V),-.3f,300.f*V,Size,Size,Size*1.2f);
            }
        }
        for(int k=0;k<7;++k)if(const double W=-500.+165.*k;Mine(W)){
            const double M=At(W);
            Place(TC_Hill,OffsetX(M),TownSide(M,235.f),-1.f,s.West>0?0.f:180.f,1.7f,1.8f,1.f);Tall(1.5f+.8f*float((k*3)%4));
            Place(TC_Hill,OffsetX(M),YardLine(s,M)+Out*(float(YardReach(s,M))+190.f),-1.f,s.West>0?180.f:0.f,1.7f,1.8f,1.f);Tall(1.2f+.5f*float((k*5)%4));
        }
    }
}
