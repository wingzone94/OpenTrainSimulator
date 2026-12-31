    // Work in local metres until submission. AddInstances avoids a render-state
    // rebuild after every item. The rolling origin moves one parent per slot.
    const double TileStartM=double(Cell)*500.;
    for (auto& List: Slot.Instances) List.Reset();
    Slot.Heads.Reset();
    Slot.LastRelease=-1;
    const auto TileOrigin=Line.point(TileStartM);
    const ot::traffic::City Town(Line.geography(Sim.resolvedPath()));
    const bool Lowered=!bGallery && !Line.Branch.at(TileStartM+250.) && Town.active() &&
        TileStartM>=Town.kosugi-461. && TileStartM<Town.kosugi+172.;
    auto Place=[&](int32 Ch,float X,float Y,float Z=0.f,float Yaw=0.f,
                   float Sx=1.f,float Sy=1.f,float Sz=1.f) {
        const auto Frame=Line.at(TileStartM+X);
        const auto P=Frame.lateral(Y)-TileOrigin;
        const bool Follow=Ch!=TC_Ground && Ch!=TC_Hill && Ch!=TC_HomeA && Ch!=TC_HomeB &&
            Ch!=TC_HomeC && Ch!=TC_Office && Ch!=TC_Apart && Ch!=TC_Shed;
        const double M=TileStartM+X;
        const bool Street=(Line.sotetsuRoute() || Line.fukuiRoute()) && (Ch==TC_Fence || Ch==TC_Margin || Ch==TC_Pole ||
            Ch==TC_Oak || Ch==TC_Elm || Ch==TC_Shrub || Ch>=TC_LeafOak ||
            (Line.fukuiRoute() && (Ch==TC_WayVerge || Ch==TC_WayLawn || Ch==TC_TamaWater)));
        if (Follow && !Street)Z+=float(Line.height(M));
        else if(!Follow && Line.Branch.at(M))Z+=float(Line.height(M));
        if (Ch==TC_Hill && !bGallery) {
            const float H=float(Line.slopeRelief(M,Y));
            if(H>=0.f) {
                // One wood ridge model rises approx. 14 m before scaling.
                // Keep a low tree line even on level floodplains.
                const float Prominence=FMath::Abs(Y)>136.f?H:H*.741f;
                Sz=FMath::Clamp((Prominence+3.4f)/14.f,.22f,5.9f)*
                   FMath::Clamp(.794f+Sz*.116f,.87f,1.18f);
            }
        }
        if(Lowered && Z>-5.f && (Ch==TC_Ground || Ch==TC_HomeA || Ch==TC_HomeB || Ch==TC_HomeC || Ch==TC_Office ||
            Ch==TC_Apart || Ch==TC_Shed || Ch==TC_Fence || Ch==TC_Margin || Ch==TC_Pole || Ch==TC_Oak || Ch==TC_Elm ||
            Ch==TC_Shrub || Ch==TC_LeafOak || Ch==TC_LeafElm || Ch==TC_LeafBush || Ch==TC_LeafGrass || Ch==TC_LeafSedge ||
            Ch==TC_TamaBlock || Ch==TC_TamaRow || Ch==TC_TamaTower))
            Z-=float(ot::rail::RiverSpan::drop(M-Town.kosugi));
        // Vary existing tree silhouettes on tile construction only. Use route
        // metres, not the rolling origin, instance order or shared random stream.
        if(!bGallery && (Ch==TC_LeafOak || Ch==TC_LeafElm || Ch==TC_Oak || Ch==TC_Elm) &&
           FMath::Abs(Y)>=12.f) {
            uint32 TreeBits=uint32(int32(M*4.))*0x9e3779b1u;
            TreeBits^=uint32(int32(Y*4.f))*0x85ebca77u;
            TreeBits^=uint32(Ch)*0xc2b2ae3du;
            TreeBits^=TreeBits>>16;
            TreeBits*=0x7feb352du;
            TreeBits^=TreeBits>>15;
            TreeBits*=0x846ca68bu;
            TreeBits^=TreeBits>>16;
            // Ease in away from the centreline. Do not expand either horizontal
            // scale or lift the buried trunk base. Keep the planting point fixed.
            const float GroveWeight=FMath::Clamp((FMath::Abs(Y)-12.f)/36.f,0.f,1.f);
            Yaw+=(float(TreeBits&255u)-127.5f)*(.18f+1.22f*GroveWeight);
            const float CrownTrim=(.045f+.095f*GroveWeight)/255.f;
            Sx*=1.f-CrownTrim*float((TreeBits>>8)&255u);
            Sy*=1.f-CrownTrim*float((TreeBits>>16)&255u);
            Sz*=1.f+GroveWeight*(.085f/255.f)*float(TreeBits>>24);
        }
        const bool Rigid=Ch==TC_WayVerge || Ch==TC_WayLawn || Ch==TC_WayBank || Ch==TC_LeafBank || Ch==TC_Fence;
        const float Pitch=Rigid && !Street?float(Line.pitch(M)*std::cos(Yaw*ot::rail::Rad)):0.f;
        Slot.Instances[Ch].Emplace(FRotator(Pitch,float(Frame.axis.degrees())+Yaw,0),
            FVector(float(P.x),float(P.y),Z)*100.f,FVector(Sx,Sy,Sz));
        if(Ch==TC_Signal && !bGallery && !Line.Branch.at(M)) {
            const double Mark=Line.chainage(M);
            if((Line.down && (Mark==11717. || Mark==12666.)) ||
               (!Line.down && (Mark==12038. || Mark==11517.)) ||
               ((Sim.service().pathId=="p_kurihama_chiba" || Line.Branch.kind()==ot::rail::BranchRoute::Airport) && Yaw==0.f && (Mark==59568. || Mark==60068.)))
                Slot.Heads.Add(FTileSlot::FHead{Slot.Instances[Ch].Last(),Mark,Line.down && Y<0});
        }
    };
    // Slots are reused: only the tile with the old Usui viaduct turns the
    // paving cubes, which no open line uses, into brickwork.
    if(Slot.Channels.IsValidIndex(TC_Pave))Slot.Channels[TC_Pave]->SetMaterial(0,Materials[MatPave]);
    const auto& Path=Line.geography(Sim.resolvedPath());
    const bool InFukui=!bGallery && ot::game::hapi::active(Sim.service().id);
    const bool EbinaEnd=!bGallery && Line.sotetsuRoute() && Line.ebinaSceneM(TileStartM+250.)<850.;
    const FString TileAsset=ResolveTileAssetId(Cell,Sim,Bundle);
    const bool Underground=TileAsset.Contains(TEXT("tokyo")) || TileAsset.Contains(TEXT("airport"));
    const bool Urban=TileAsset.Contains(TEXT("urban")) || TileAsset.Contains(TEXT("chiba")) ||
        TileAsset.Contains(TEXT("industrial")) || TileAsset.Contains(TEXT("yokohama"));
    const bool Rural=TileAsset.Contains(TEXT("rural")) || TileAsset.Contains(TEXT("hills"));
    const bool Coast=TileAsset.Contains(TEXT("coast")) || TileAsset.Contains(TEXT("river"));
    const bool Kurihama=!bGallery && TileAsset.Contains(TEXT("kurihama"));
    const bool Regional=!bGallery && (InFukui || Line.sotetsuRoute());
    bool BoreCell=false;
    if(Regional)Line.regionalBores([&](const auto& t){BoreCell|=t.overlaps(TileStartM,TileStartM+500.);});
    const bool YamatoApproach=Regional && Line.sotetsuRoute() && std::abs(TileStartM+250.-Line.yamatoM())<1250.;
    const bool Tunnel=!bGallery && !Regional && !Line.Metro.corridor(TileStartM) && IsTileTube(TileAsset);
    const bool Entrance=Tunnel && !IsTileTube(ResolveTileAssetId(Cell-1,Sim,Bundle));
    const bool ExitTunnel=Tunnel && !IsTileTube(ResolveTileAssetId(Cell+1,Sim,Bundle));
    const bool Taura=TileAsset.Contains(TEXT("slice_tunnel_04"));
    const bool Valley=!Urban && (!Coast || Rural);
    FRandomStream Rng((Cell+int(Line.chainage(0.)/500.))*13567+107711);
    int32 SignsUsed=0;
    auto Sign=[&](float X,const FString& Label,float Side=-1.f){
        if (!Slot.Signs.IsValidIndex(SignsUsed)) {
            auto* Text=NewObject<UTextRenderComponent>(Scene);
            Text->SetupAttachment(Slot.Root);
            Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Text->SetHorizontalAlignment(EHTA_Center);
            Text->SetVerticalAlignment(EVRTA_TextCenter);
            Text->SetTextRenderColor(FColor(14,32,53));
            Text->SetCastShadow(false);
            Text->SetCullDistance(12000.f);
            Text->RegisterComponent();
            Slot.Signs.Add(Text);
        }
        auto* Text=Slot.Signs[SignsUsed++];
        Text->SetText(FText::FromString(Label));
        Text->SetWorldSize(FMath::Min(30.f,397.f/FMath::Max(1,Label.Len())));
        const auto Frame=Line.at(TileStartM+X);
        const auto P=Frame.lateral(Side*5.87)-TileOrigin;
        Text->SetRelativeLocationAndRotation(FVector(P.x*100.,P.y*100.,352.f+float(Line.height(TileStartM+X)*100.)),
                                            FRotator(0,float(Frame.axis.degrees())-90.f*Side,0));
        Text->SetVisibility(Slot.Visible);
        Text->SetHiddenInGame(false);
    };
    // A rigid section follows the chord between the SAME two sampled
    // endpoints on either side of a cell boundary. No per-cell yaw resets.
    auto Chord=[&](int Ch,double A,double B,double Y0,double Y1,double Len,double Overlap,
                   float Z=0.f,bool Center=false,bool Reverse=false,float Height=1.f,double GradeRise=0.) {
        const auto U=Line.point(A,Y0),V=Line.point(B,Y1),D=V-U;
        const auto P=(Center?(U+V)*.5:Reverse?V+D.unit()*(Overlap*.5):U-D.unit()*(Overlap*.5))-TileOrigin;
        const double Rise=Line.height(B)-Line.height(A)+GradeRise,Plan=D.length();
        const float Pitch=float(std::atan2(Rise,Plan)/ot::rail::Rad)*(Reverse?-1.f:1.f);
        Z+=float(Line.height(A)+Rise*(Center?.5:Reverse?1.+.5*Overlap/Plan:-.5*Overlap/Plan));
        Slot.Instances[Ch].Emplace(FRotator(Pitch,float(D.degrees())+(Reverse?180.f:0.f),0),
            FVector(float(P.x),float(P.y),Z)*100.f,FVector(float((std::hypot(Plan,Rise)+Overlap)/Len),1.f,Height));
    };
    auto StationPlate=[&](float X,float Y,int Id,int Mount,float Yaw=0.f) {
        // The board is read from the train and from across the tracks, so it
        // hangs parallel to the rails. Under a canopy two rods carry it.
        namespace Boards=ot::game::nameboard;
        Yaw+=Boards::AlongTrack;
        const float Z=Mount==TC_SubStanding?Boards::StandingZ:Mount==TC_SubCeiling?Boards::CeilingZ:Boards::HungZ;
        Id=(InFukui || Line.sotetsuRoute())?Id:ot::game::platformSlot(Id);
        if(!Slot.StationPanel || Id<0)return;
        Slot.StationPanel->SetScalarParameterValue(TEXT("StationIndex"),float(Id));
        Place(TC_StationName,X,Y,Z,Yaw);
        Place(Mount,X,Y,Z,Yaw);
    };
#include "KosugiStation.inl"
    if (Line.coastal(TileStartM)) {
#include "BuildPeninsula.inl"
    } else if(Line.Gates.airportBore(TileStartM)) {
#include "BuildAirport.inl"
    } else if(Line.Metro.below(TileStartM)) {
#include "BuildUnderground.inl"
    } else if(!bGallery && Line.Branch.at(TileStartM+250.)) {
#include "BuildBranch.inl"
    } else {
    const bool Cutting=Line.Metro.corridor(TileStartM);
    const auto* SurfaceCell=Line.Surface.at(TileStartM+250.,250.);
    const bool Spread=Line.Gates.nearShin(TileStartM+250.) || SurfaceCell;
    using Span=ot::rail::RiverSpan;
    const auto Area=ot::traffic::area(Path,TileStartM+250.);
    const ot::traffic::City City(Path);
    const double Yoko=TileStartM-City.yokohama,Kosugi=TileStartM-City.kosugi;
    const bool Main=!bGallery && City.active();
    const double RiverM=City.kosugi+Span::center;
    const bool RiverCell=Main && RiverM>=TileStartM && RiverM<TileStartM+500.;
    const bool BankCell=Main && Span::near(Kosugi+250.);
    const double UrbanM=Line.surveyM(Line.chainage(TileStartM));
    const bool Skyline=Main && ((UrbanM>=24500. && UrbanM<27100.) ||
        (UrbanM>=29500. && UrbanM<34000.) || (UrbanM>=42000. && UrbanM<43900.) ||
        (UrbanM>=49100. && UrbanM<50900.) || (UrbanM>=59300. && UrbanM<=60500.));
    ot::rail::SobuRivers Sobu;
    // Path is already in the increasing geographic frame in both directions.
    if(!bGallery && !Tunnel && !Cutting)Sobu.find(Path,[](double M){return M;});
    const auto* Stream=Sobu.near(TileStartM,TileStartM+500.);
    const auto OnTruss=[&](double M){return Stream && Stream->truss && Stream->crossing(M);};
#include "BuildRiver.inl"
#include "BuildSobuRiver.inl"
    // Attach these seven skyline silhouettes once to the station tile.
    // They share a fixed frame even where the compressed track bends.
    if(Main && Kosugi<=0. && Kosugi+500.>0.) {
        struct FKosugiSite { double X,Y; float Length,Width,Height,Yaw; };
        static constexpr FKosugiSite Sites[]={
#include "KosugiBlocks.inl"
        };
        const auto Base=Line.at(City.kosugi);
        for(const auto& Site:Sites) {
            const auto Pos=Base.lateral(Site.Y)+Base.axis*Site.X-TileOrigin;
            Slot.Instances[TC_TamaTower].Emplace(
                FRotator(0.f,float(Base.axis.degrees())+Site.Yaw,0.f),
                FVector(float(Pos.x),float(Pos.y),-.127f-float(Span::drop(Site.X)))*100.f,
                FVector(Site.Length/34.774f,Site.Width/32.297f,Site.Height/141.952f));
        }
    }
    if(Lowered)for(int n=0;n<40;++n){
        const float X=6.25f+12.5f*n;
        const double K=Kosugi+X;
        const float Deep=float(Span::drop(K));
        if(Deep<.05f || K>Span::start)continue;
        // Platforms reach from 300 m behind the stopping mark to 20 m ahead.
        const bool Stop=K>-318. && K<32.;
        const float L=-4.1f,R=Stop?18.7f:float(Line.opposite(TileStartM+X))+4.1f,Mid=(L+R)*.5f,W=R-L;
        const float Top=-.26f;
        Place(TC_Viaduct,X,Mid,Top-.5f,0,12.62f,W,1.f);
        for(float Edge:{L,R}){
            const float In=Edge<0.f?.12f:-.12f;
            Place(TC_Viaduct,X,Edge+In,Top+(Stop?1.7f:.62f),0,12.62f,.2f,Stop?3.5f:1.3f);
            Place(TC_Viaduct,X,Edge+4.f*In,Top-1.2f,0,12.62f,.7f,.7f);
        }
        if(Deep<3.4f){
            Place(TC_Viaduct,X,Mid,Top-1.f-Deep*.5f,0,12.56f,W-.6f,Deep);
        }else if(n%2==0 && (K<40. || K>61.)){
            Place(TC_Viaduct,X,Mid,Top-1.45f,0,1.5f,W-.9f,1.1f);
            for(float C:{L+1.7f,R-1.7f})Place(TC_Viaduct,X,C,Top-1.f-Deep*.5f,0,1.3f,1.3f,Deep);
        }
        // Shops and the ticket hall below the platforms.
        if(K>-200. && K<-80.)Place(TC_Viaduct,X,Mid,Top-Deep+1.9f,0,12.58f,W-2.6f,4.2f);
    }
    if(!Cutting && !BankCell && !Stream)Place(TC_Ground,250.f,0.f,-.748f,0,500.f,720.f,1.f);
    else if(Cutting) {
        for(int n=0;n<40;++n) {
            const double A=TileStartM+n*12.5,B=A+12.5;
            const double Y0=Line.opposite(A),Y1=Line.opposite(B);
            const float H=(1.26f-float(Line.height((A+B)*.5)))/8.93f;
            Chord(TC_SubCut,A,B,0,0,12.5,.176,0,false,false,H);
            Chord(TC_SubCut,A,B,Y0,Y1,12.5,.176,0,false,true,H);
            // The two roads part on the way down: a floor between them, or the
            // sky shows through from below.
            const float Between=float((Y0+Y1)*.5);
            Place(TC_Viaduct,float(A+6.25-TileStartM),Between*.5f,-.36f,0,12.7f,Between,.3f);
            Place(TC_Ground,float(A+6.25-TileStartM),-48.75f,-.748f,0,18.f,90.f,1.f);
            Place(TC_Ground,float(A+6.25-TileStartM),48.75f+float((Y0+Y1)*.5),-.748f,0,18.f,90.f,1.f);
        }
    }
    // Stop running rails and their contact wires at the terminal buffers.
    const bool SOTracks=Line.sotetsuRoute() && !bGallery;
    const bool LocalTracks=!bGallery && Line.Locals.intersects(TileStartM+250.);
    auto Tracks=[&](float Y,int Count=20) {
        for (int n=0;n<Count;++n) {
            const double A=TileStartM+25.*n,B=A+25.;
            const bool East=Main && Y>5.f && Kosugi>=-460 && Kosugi<Span::joined;
            if(East && A-City.kosugi<Span::join)continue;
            auto Lane=[&](double M){
                if(East)return double(Y)+Span::siding(M-City.kosugi);
                if((Cutting || Spread || SOTracks || InFukui) && Y==4.f)return Line.opposite(M);
                return Line.Surface.track(M,Y)+(Y>5.f?Line.Gates.widening(M)+Line.Locals.shift(M,Y):0.);
            };
            if(East || SOTracks || InFukui || LocalTracks || RiverCell || Stream || Cutting || Spread || (Line.at(A).axis-Line.at(B).axis).length()>.0025) {
                for(int k=0;k<4;++k) {
                    const double P=SOTracks?std::max(-206.,A+6.25*k):A+6.25*k;
                    const double Qend=SOTracks?std::min(24606.,A+6.25*(k+1)):P+6.25;
                    if(Qend<=P)continue;
                    if(RiverCell && Y<5 && Span::crossing(P-City.kosugi))continue;
                    if(OnTruss(P))continue;
                    const double ZA=Y==4.f?Line.Surface.flyover(P):0.;
                    const double ZB=Y==4.f?Line.Surface.flyover(Qend):0.;
                    Chord(TC_WayTrack,P,Qend,Lane(P),Lane(Qend),6.25,.06,float(ZA),false,false,1.f,ZB-ZA);
                    if(ZA>0. || ZB>0.){
                        // Separate girder for the outer Yokosuka road. The
                        // Tokaido pair runs through the clear span below.
                        Chord(TC_Viaduct,P,Qend,Lane(P),Lane(Qend),1.,.06,float(ZA-.67),true,false,.93f,ZB-ZA);
                        auto& Girder=Slot.Instances[TC_Viaduct].Last();
                        auto Dimensions=Girder.GetScale3D();
                        Dimensions.Y=4.35f;
                        Girder.SetScale3D(Dimensions);
                        if(k==1){
                            const double M=.5*(P+Qend),Z=.5*(ZA+ZB),AtY=Lane(M);
                            if(Z>1.16 && std::abs(AtY-Line.Surface.track(M,10.5))>3.85 &&
                                         std::abs(AtY-Line.Surface.track(M,14.5))>3.85)
                                Place(TC_Viaduct,float(M-TileStartM),float(AtY),float((Z-1.2)*.5),0,1.2f,1.64f,float(Z-1.04));
                        }
                    }
                }
            } else Chord(TC_Track,A,B,Y,Y,25.,.036);
        }
    };
    Tracks(0.f);Tracks(4.f);
    if(InFukui)for(int n=0;n<40;++n){
        const double A=TileStartM+12.5*n,C=A+6.25,B=A+12.5;
        const auto R=ot::rail::hokuriku::at(C);
        if(R.influence<=0.)continue;
        for(int i=0;i<R.plan.other;++i){
            if(i==R.plan.own)continue;
            const double U=ot::rail::hokuriku::at(A).lateral(i);
            const double V=R.lateral(i),W=ot::rail::hokuriku::at(B).lateral(i);
            Chord(TC_WayTrack,A,C,U,V,6.25,.048);
            Chord(TC_WayTrack,C,B,V,W,6.25,.048);
            Chord(TC_WayWire,A,B,U,W,12.5,.027);
        }
    }
    if(SOTracks)for(int n=0;n<40;++n){
        const double at=TileStartM+6.25+12.5*n;
        const auto Turnout=Line.stationThroat(at);
        const double Start=std::max(-206.,at-6.25);
        const double EndRail=std::min(24606.,at+6.25);
        if(EndRail<=Start)continue;
        if(Turnout.amount>0. || ot::rail::sagami::spread(Turnout.rel-6.25)>0. ||
            ot::rail::sagami::spread(Turnout.rel+6.25)>0.){
            for(int road=0;road<Turnout.plan.roads;++road){
                if(road==Turnout.plan.own || road==Turnout.plan.other)continue;
                const double StartY=Turnout.extra(Start-at,road),EndY=Turnout.extra(EndRail-at,road);
                const double MiddleY=Turnout.y(road);
                if(Start<at)Chord(TC_WayTrack,Start,at,StartY,MiddleY,6.25,.048);
                if(at<EndRail)Chord(TC_WayTrack,at,EndRail,MiddleY,EndY,6.25,.048);
                Chord(TC_WayWire,Start,EndRail,StartY,EndY,12.5,.027);
            }
        }
        const float z=float(Line.viaduct(at));
        if(z<.005f)continue;
        const bool stopDeck=Turnout.rel>=-214. && Turnout.rel<=15.;
        const float MidDeck=float((Turnout.left()+Turnout.right())*.5);
        const float DeckWidth=float(Turnout.right()-Turnout.left())+2.55f;
        auto PlaceDeck=[&](float y,float height,float width,float thick){
            const auto uv=Line.point(at,y)-TileOrigin;
            Slot.Instances[TC_Viaduct].Emplace(FRotator(float(Line.pitch(at)),float(Line.at(at).axis.degrees()),0),
                FVector(float(uv.x),float(uv.y),height)*100.f,FVector(12.62f,width,thick));
        };
        PlaceDeck(MidDeck,z-.65f,DeckWidth,1.13f);
        for(float side:{-1.f,1.f}){
            const float outer=MidDeck+side*(DeckWidth*.5f-.255f);
            PlaceDeck(outer,z+.62f,.24f,1.53f);
            PlaceDeck(outer,z+1.412f,.32f,.096f);
            PlaceDeck(outer,z-.94f,.58f,.74f);
            if(stopDeck)PlaceDeck(outer-side*.215f,z+1.95f,.198f,2.31f);
        }
        if(n%2==0 && z>2.f)Place(TC_TokyoPier,float(at-TileStartM),MidDeck,0,0,1,FMath::Max(1.f,DeckWidth/12.f),z/9.f);
    }
    if(BoreCell){
#include "BuildRegionalBores.inl"
    }
    if (Tunnel) {
        const float Offset=Taura?-9.f:0.f;
        for (int j=0;j<20;++j) {
            Place(TC_Bore,25.f*j+Offset,2.f,0.f,0.f,Taura?1.018f:1.f);
        }
        if (Entrance) Place(TC_Portal,Offset,2.f);
        if (ExitTunnel) Place(TC_Portal,500.f,2.f,0,180.f);
        if (Entrance || ExitTunnel) for (int i=0;i<8;++i) {
            const float X=Entrance?2.f:498.f,Y= -12.f+i*4.f;
            Place(i%2?TC_LeafOak:TC_LeafElm,X+Rng.FRandRange(-1.f,1.f),Y,8.16f,Rng.FRand()*360.f,1.27f,1.27f,.98f);
            if (i<2 || i>5) Place(TC_LeafOak,X,Y,-.24f,124.f,1.25f,1.24f,1.58f);
        }
    }
    const bool JR=City.active() && Yoko>=0 && Kosugi<2200.;
    const bool Commuter=ot::traffic::KanagawaTraffic(Path,Line.down).usesTrack(TileStartM);
    const bool Parallel=!bGallery && !Tunnel && (ot::traffic::parallel(Area) || JR || Commuter || LocalTracks || SurfaceCell);
#include "BuildTokyo.inl"
    if (Parallel) {
        Tracks(10.5f);Tracks(14.5f);
        for (int n=0;n<10;++n) {
            const double EndM=TileStartM+n*50.;
            const bool East=Main && Kosugi>=-460 && Kosugi<Span::joined;
            if(East && EndM-City.kosugi<Span::join)continue;
            auto Extra=[&](double M){return East?Span::siding(M-City.kosugi):Line.Gates.widening(M);};
            auto ParallelY=[&](double M,double Y){return Line.Surface.track(M,Y)+Extra(M)+Line.Locals.shift(M,Y);};
            const float InnerY=float(ParallelY(EndM+37.,10.5));
            const float WireScale=1.f+(float(ParallelY(EndM+37.,14.5))-InnerY-4.f)/10.652f;
            if(!Line.Surface.at(EndM+37.) && !Line.Gates.hill(EndM+37.) && !OnTruss(EndM+37.))Place(TC_Gantry,n*50.f+37.f,InnerY+3.326f*(WireScale-1.f),0,0,1.f,WireScale,1.f);
            if(East || Spread || LocalTracks || (Line.at(EndM).axis-Line.at(EndM+50.).axis).length()>.0025) {
                for(int k=0;k<4;++k)for(double Y:{10.5,14.5}) {
                    const double Begin=EndM+k*12.5;
                    Chord(TC_WayWire,Begin,Begin+12.5,ParallelY(Begin,Y),ParallelY(Begin+12.5,Y),12.5,.028);
                }
            } else Place(TC_Line,n*50.f,10.5f);
        }
    }
    // Each tile owns only its own lengths of a relief or turnback road.
    if(SurfaceCell)for(int Spur=0;Spur<SurfaceCell->extra();++Spur){
        for(int n=0;n<80;++n){
            const double A=TileStartM+6.25*n,B=A+6.25;
            if(SurfaceCell->turnout(A,Spur)<=0. && SurfaceCell->turnout(B,Spur)<=0.)continue;
            const double U=SurfaceCell->siding(A,Spur),V=SurfaceCell->siding(B,Spur);
            Chord(TC_WayTrack,A,B,U,V,6.25,.036);
            Chord(TC_WayWire,A,B,U,V,12.5,.02);
        }
    }
    if(LocalTracks){
#include "BuildSobuLocal.inl"
    }
    if (Kurihama) {
        Tracks(10.5f,20);Tracks(14.5f,20);
        Place(TC_Shed,43,27,0,180);
        Place(TC_Shed,112,26,0,180);
        Place(TC_Bridge,129,2.1f);
    }
    if (!bGallery) for (int n=0;n<10;++n) {
        const float X=n*50.f;
        const bool OnBridge=(RiverCell && Span::crossing(Kosugi+X+14.)) || OnTruss(TileStartM+X+14.) ||
            (InFukui && (ot::rail::hokuriku::river(TileStartM+X+14.) || ot::rail::hokuriku::snowRoof(TileStartM+X+14.)));
        const bool CoveredWire=(Regional && Line.regionalCovered(TileStartM+X+14.)) || Line.Gates.hill(TileStartM+X+14.);
        if(OnBridge || SOTracks || InFukui || BoreCell || Cutting || Spread || CoveredWire || (Line.at(TileStartM+X).axis-Line.at(TileStartM+X+50.).axis).length()>.0025) {
            for(int k=0;k<4;++k) {
                const double StartWire=TileStartM+X+12.5*k;
                const double A=SOTracks?std::max(-206.,StartWire):StartWire;
                const double B=SOTracks?std::min(24606.,StartWire+12.5):StartWire+12.5;
                if(B<=A)continue;
                Chord(TC_WayWire,A,B,0,0,12.5,.025);
                const double LiftA=Line.Surface.flyover(A),LiftB=Line.Surface.flyover(B);
                Chord(TC_WayWire,A,B,Line.opposite(A),Line.opposite(B),12.5,.025,float(LiftA),false,false,1.f,LiftB-LiftA);
            }
            if(!Tunnel && !OnBridge && !CoveredWire){
                const float Separation=float(Line.opposite(TileStartM+X+14));
                float PostLeft=-3.326f,PostRight=Separation+3.326f;
                if(const auto* Banks=Line.Surface.at(TileStartM+X+14.)){
                    // A post between adjacent roads would foul the next train.
                    const double AtPost=TileStartM+X+14.;
                    const float Deck=float(Banks->flyover(AtPost));
                    if(Deck>0.f){
                        // The raised contact wire has its own mast. A low
                        // crossbar here would cut through the deck.
                        const float Out=Separation<12.f?-1.f:1.f;
                        Place(TC_Viaduct,X+14,Separation+Out*2.f,Deck+3.2f,0,.17f,.17f,6.66f);
                        Place(TC_Viaduct,X+14,Separation+Out*.85f,Deck+6.35f,0,.13f,2.44f,.13f);
                        continue;
                    }
                    PostLeft=float(Banks->outer(AtPost,false))-3.326f;
                    PostRight=float(Banks->outer(AtPost,true))+3.326f;
                }
                if(SOTracks){
                    const double GantryAt=TileStartM+X+14.;
                    if(GantryAt<-206. || GantryAt>24606.)continue;
                    const auto Over=Line.stationThroat(GantryAt);
                    PostLeft=float(Over.left())-1.326f;
                    PostRight=FMath::Max(PostRight,float(Over.right())+1.326f);
                }
                if(InFukui){
                    const auto Over=ot::rail::hokuriku::at(TileStartM+X+14.);
                    PostLeft=float(Over.bound(false))-1.326f;
                    PostRight=float(Over.bound(true))+1.326f;
                }
                const float FrameScale=(PostRight-PostLeft)/10.652f;
                Place(TC_Gantry,X+14,PostLeft+3.326f*FrameScale,0,0,1.f,FrameScale,1.f);
            }
        } else {
            if (!Tunnel) Place(TC_Gantry,X+14,0);
            Place(TC_Line,X,0);
        }
    }
    if (!bGallery) {
        if(ot::game::hapi::active(Sim.service().id)){
            // Visual anchors only. No assumption that a parallel red applies to our track.
#include "FukuiLandmarks.inl"
            if(TileStartM>=37000 && TileStartM<39500)
                for(int i=0;i<4;++i)Place(TC_Shed,80.f+i*110.f,75.f,0,0,2,2,2);
            for(double Marker:{23200.,44300.,50400.,52500.})
                if(Marker>=TileStartM && Marker<TileStartM+500.)
                    Place(TC_Signal,float(Marker-TileStartM),-2.331f,0);
        }
        if((Sim.service().id.rfind("svc_so_",0)==0 || Sim.service().id.rfind("svc_hp_",0)==0)) {
            // Trial station protection. Only scheduled calls hold an exit.
            // Passage through a skipped station must not require a stop.
            const auto& Calls=Sim.service().calls;
            for(size_t c=0;c<Calls.size();++c) {
                const double StopM=Path.cumulativeM[size_t(Calls[c].vertex)];
                for(int h=0;h<2;++h) {
                    if(c==0 && h==1)continue;
                    const double Location=StopM+(h==0?36.:-390.);
                    if(Location<TileStartM || Location>=TileStartM+500.)continue;
                    Place(TC_Signal,float(Location-TileStartM),-2.331f,0);
                    Slot.Heads.Add(FTileSlot::FHead{Slot.Instances[TC_Signal].Last(),Location,false,int(c),h==1});
                }
            }
        } else if(!OnTruss(TileStartM+68.)){
            const double SignalM=TileStartM+68.;
            const auto* Site=Line.Surface.at(SignalM);
            // Keep the two Chiba approach signals linked to Slot.Heads.
            if(!Site || Site->kind==ot::rail::SurfaceStation::Chiba)
                Place(TC_Signal,68,Site?float(Site->outer(SignalM,false))-2.331f:-2.331f,0);
        }
        if (!Tunnel && !Line.Surface.at(TileStartM+382.) && !OnTruss(TileStartM+382.) && !Line.regionalCovered(TileStartM+382.) && !(InFukui && ot::rail::hokuriku::river(TileStartM+382.)))
            Place(TC_Signal,382,2.371f+float(Regional || SurfaceCell?Line.opposite(TileStartM+382.):4.+Line.Gates.widening(TileStartM+382.)),0,180);
    }
    if (bGallery) {
        // Keep the full 54.4 m photographic orbit clear. A double track on a
        // maintenance apron replaces the suburban lots next to the exhibit.
        for (int side:{-1,1}) {
            for (int j=0;j<20;++j) {
                const float X=12.5f+j*25.f;
                Place(TC_Margin,X,2.f+side*6.71f,-.034f,side>0?0:180);
                Place(TC_Margin,X,2.f+side*18.74f,-.038f,side>0?0:180);
                if (j%3==1) Place(TC_Shed,X,2.f+side*85.4f,-.174f,side>0?0:180,1.84f,1.41f,1.12f);
                Place(TC_LeafElm,X+Rng.FRandRange(-8.f,8.f),2.f+side*68.4f,-.22f,Rng.FRandRange(0.f,360.f));
                Place(TC_Fence,X-6.25f,2.f+side*61.4f);Place(TC_Fence,X+6.25f,2.f+side*61.4f);
            }
            for (int j=0;j<4;++j)
                Place(TC_Hill,62.5f+125*j,2.f+side*149.f,-.7f,side>0?0:180,1.34f,1.47f,1.29f);
        }
    } else if(!Tunnel && InFukui) {
#include "FukuiLandscape.inl"
    } else if(!Tunnel && EbinaEnd) {
#include "EbinaLandscape.inl"
    } else if (YamatoApproach || (Regional && BoreCell)) {
        for(int k=0;k<20;++k){
            const float X=k*25.f+12.5f;
            const double M=TileStartM+X;
            if(Line.regionalCovered(M))continue;
            for(int Side:{-1,1}){
                float Base=Side<0?0.f:float(Line.opposite(M));
                if(SOTracks){
                    const auto ThroatSO=Line.stationThroat(M);
                    Base=Side<0?float(ThroatSO.left()+2.):float(ThroatSO.right()-2.);
                }
                const float Turn=Side>0?0.f:180.f;
                Place(TC_WayBank,X,Base+Side*4.68f,-.13f,Turn,1.f,1.01f,.89f);
                if(k%3==1)Place(TC_HomeA+(k%3),X,Base+Side*23.f,4.64f,Turn);
                if(ActiveQuality.Foliage)Place(TC_LeafBush,X,Base+Side*4.2f,-.05f,Turn);
            }
        }
    } else if(SOTracks){
#include "BuildSagamiLand.inl"
    } else if (!Tunnel) {
        const bool Dense=ActiveQuality.Preset!=EOTQualityPreset::Low;
        for (int Side:{-1,1}) {
            const float Turn=Side>0?0.f:180.f;
            const float Origin=Side>0?(JR?(Yoko<2500.?22.6f:Yoko<4500.?44.f:Kosugi>=Span::joined?23.f:Kosugi>=-460.?4.f:14.5f):
                Kurihama || Parallel?14.5f:4.f):City.active() && Kosugi>=-1100. && Kosugi<2300.?-19.5f:0.f;
            const float Clearance=Spread && Side>0?5.68f:0.f;
            float MarginSO=0.f;
            auto Lateral=[&](float Distance) {return Origin+Side*Distance+Clearance+MarginSO;};
            for (int j=0;j<20;++j) {
                const float X=12.5f+j*25;
                if(LocalTracks && Side>0)MarginSO=float(Line.Locals.shift(TileStartM+X,14.5));
                if(SurfaceCell){
                    const double M=TileStartM+X;
                    const double Edge=SurfaceCell->outer(M,Side>0);
                    MarginSO=float(Side>0?std::max(0.,Edge-Origin):std::min(0.,Edge-Origin));
                }
                if (Line.Gates.totsuka.kind) {
                    // BuildTotsuka.inl owns the station quarter and the hill.
                    const double At=TileStartM+X-Line.Gates.totsuka.mark;
                    if(At>330. && At<1060.)continue;
                    if(Side<0)MarginSO=FMath::Min(MarginSO,-11.2f*float(Line.Gates.freight(TileStartM+X)));
                    if(At>-330. && At<205.){
                        Place(TC_Fence,X-6.25f,Lateral(4.6f));Place(TC_Fence,X+6.25f,Lateral(4.6f));
                        if(j%2)Place(TC_Pole,j*25.f,Lateral(6.f),0,Turn);
                        continue;
                    }
                }
                if (JR && FMath::Abs(float(Yoko+X-2350.))<28.f)continue;
                if (Main && Span::open(Kosugi+X))continue;
                if (Stream && Stream->open(TileStartM+X))continue;
                if (Side>0 && Main && Kosugi+X>=Span::join-60. && Kosugi+X<Span::joined)continue;
                const float FenceY=Lateral(9.04f);
                Place(TC_Fence,X-6.25f,FenceY);
                Place(TC_Fence,X+6.25f,FenceY);
                Place(TC_Margin,X,Lateral(7.25f),0,Turn);
                if (!bGallery || Side>0) Place(TC_Pole,j*25.f,Lateral(13.64f),0,Turn);
                // Low foreground, layered lots, and a single grouped distant stand.
                if (ActiveQuality.Foliage) {
                    for (int h:{-1,1}) {
                        Place(!Urban && j%3==1?TC_LeafSedge:TC_LeafGrass,X+6.25f*h,Lateral(7.73f),-.017f,
                              Turn,1.034f,.91f,Urban?.613f:1.079f);
                    }
                    if (Rng.FRand()<.88f) Place(TC_LeafBush,X-5,Lateral(8.265f),-.249f,Turn,1.09f,.549f,Rng.FRandRange(.497f,1.319f));
                    if (j%2==0 || ActiveQuality.Foliage==2) {
                        const float H=Rng.FRandRange(.74f,1.63f);
                        Place(Rng.FRand()<.5f?TC_LeafOak:TC_LeafElm,X+Rng.FRandRange(-7.f,6.f),
                            Lateral(Rng.FRandRange(9.7f,13.77f)),-.261f,Rng.FRandRange(0,359),H,H,H);
                    }
                    if (ActiveQuality.Foliage==2 && !Urban) Place(TC_LeafOak,X+9,Lateral(37.5f),-.25f,15.f,1.4f,1.2f,1.48f);
                }
                if (Kurihama && Side>0 && j<6) continue;
                if (Skyline) {
                    // Near lots vary by street, setback and eave height. Medium
                    // and far buildings share a single HLOD mesh per block.
                    const float Front=Lateral(Rng.FRandRange(24.35f,29.f));
                    const int Type=(j+Cell*37+Side*3+4)%8;
                    if(Type==1 || Type==3) {
                        for(int h:{-1,1})Place(TC_HomeA+Rng.RandRange(0,2),X+h*5.619f,Front,0,Turn,
                            1.f,1.17f,1.037f);
                    } else if(Type==2 || Type==7) {
                        Place(TC_Shed,X,Front,0,Turn+2.f,1.36f,.96f,1.42f);
                    } else {
                        Place(Type==4?TC_Office:TC_Apart,X,Front,0,Turn+Rng.FRandRange(-4.1f,4.1f),
                              Rng.FRandRange(.937f,1.16f),1.02f,Rng.FRandRange(.569f,1.351f));
                    }
                } else if (Urban || (!Rural && j%6==3)) {
                    const float Floors=Rng.FRandRange(.617f,Urban?1.668f:1.091f);
                    Place(Urban && j%3!=1?TC_Office:TC_Apart,X,Lateral(25.48f),0,Turn,1.19f,.976f,Floors);
                    if (Urban && j%2) Place(j%3?TC_Apart:TC_Office,X+5,Lateral(48.f),0,Turn+4.f,
                        1.389f,1.449f,Rng.FRandRange(1.079f,2.221f));
                } else if (Coast && Side>0) {
                    if (j%5==0) Place(TC_Shed,X,Lateral(24.59f),0,Turn);
                } else if (!Rural || j%3!=1) {
                    for (int k=0;k<2;++k) {
                        const int House=TC_HomeA+Rng.RandRange(0,2);
                        const float Scale=Rng.FRandRange(.904f,1.14f);
                        Place(House,X+(k?6.201f:-6.201f),Lateral(Rng.FRandRange(19.226f,23.301f)),0,
                            Turn+Rng.FRandRange(-6.f,6.f),Scale,Scale,Rng.FRandRange(.847f,1.118f));
                    }
                    if (j%2==0 && !Rural) Place(TC_Shed,X-3,Lateral(37),-.07f,Turn,1.f,1.332f,1.252f);
                }
            }
            MarginSO=0.f;
            if(Skyline) {
#include "BuildDistrict.inl"
            }
            if (!Skyline && !BankCell && (Valley || bGallery)) for (int j=0;j<5;++j) {
                const float X=j*100.f+Rng.FRandRange(19.f,72.f);
                if(Line.Gates.totsuka.kind && std::abs(TileStartM+X-Line.Gates.totsuka.mark)<520.)continue;
                Place(TC_Hill,X,Lateral(Rng.FRandRange(85.f,107.f)),-.42f,Turn,1.18f,1.2f,Rng.FRandRange(.84f,1.49f));
                if (Dense) Place(TC_Hill,X+27,Lateral(175),-1.59f,Turn+179.f,1.85f,1.482f,Rng.FRandRange(1.86f,2.95f));
            }
        }
    }
    if(!bGallery) {
#include "BuildTotsuka.inl"
    }
    const struct {ot::rail::GateSite Site;const char* Name;} OpenSites[]={{Line.Gates.shin,nullptr},
        {Line.Gates.totsuka,"東戸塚"},{Line.Gates.hodogaya,"保土ケ谷"},{Line.Gates.kosugi,"武蔵小杉"}};
    if(!bGallery)for(const auto& Isle:OpenSites) {
        const auto& Gate=Isle.Site;
        if(!Gate.kind || Gate.mark<TileStartM || Gate.mark>=TileStartM+500.)continue;
        // The island is owned by a single tile even on legacy through services.
        // The platforms themselves stay put when the player changes direction.
        const float Stop=float(Gate.mark-TileStartM);
        const bool Twin=Gate.kind==ot::rail::GateSite::FencedTwin;
        const float Mid=float(Gate.spacing()*.5);
        const bool Totsuka=Isle.Name && Isle.Site.mark==Line.Gates.totsuka.mark;
        const int Board=Isle.Name?ot::game::stationIndex(Isle.Name):22;
        if(Twin){
            DrawKosugi(Gate.mark,false,Board);
            Place(TC_Target,Stop+1.64f,-1.93f);
            Place(TC_Target,Stop-246.64f,float(Gate.spacing())+1.93f,0.f,180.f);
            continue;
        }
        if(Isle.Name && !Totsuka)Place(TC_Bridge,Stop-150.f,8.f,0,0,1.f,1.35f,1.f);
        for(int j=0;j<16;++j) {
            const float X=Stop+10.f-20.f*j;
            const double A=TileStartM+X-10.;
            Chord(TC_Platform,A,A+20.,Mid,Mid,20.,.052,0,true);
            const bool Hall=Totsuka && (j==1 || j==2);
            if(j>=1 && j<15 && !Hall) {
                Chord(TC_Shelter,A,A+20.,Mid,Mid,20.,.05,0,true);
                if(j%3==2)Place(TC_Bench,X+4.38f,Mid-.42f);
            }
            if(ot::game::nameboard::hasBoard(j,16))
                StationPlate(X,Mid,Board,j>=1 && j<15 && !Hall?TC_SubBracket:TC_SubStanding);
        }
        Place(TC_Target,Stop+1.64f,-1.93f);
        Place(TC_Target,Stop-246.64f,2.f*Mid+1.93f,0.f,180.f);
    }
    if(!bGallery)for(int s=0;s<Line.Surface.count;++s){
        const auto* SurfaceStop=&Line.Surface.sites[s];
        const double Rel=SurfaceStop->mark-TileStartM;
        if(!SurfaceStop->inheritedName || Rel<0. || Rel>=500.)continue;
        const int StationIndex=ot::game::stationIndex(SurfaceStop->inheritedName);
#include "BuildSurfaceStation.inl"
    }
    if (!bGallery) for (size_t v=0;v<Path.vertexNodeIds.size() && v<Path.cumulativeM.size();++v) {
        const double Rel=Path.cumulativeM[v]-TileStartM;
        if (Rel<0. || Rel>=500.) continue;
        const auto& Id=Path.vertexNodeIds[v];
        if((Id=="shin_koiwa" && Line.Gates.shin.kind) || Id=="so_yamato" ||
            (Id=="musashi_kosugi" && Line.Gates.kosugi.kind) ||
            ((Id=="higashi_totsuka" || Id=="hodogaya") && Line.Gates.totsuka.kind))continue;
        if(SOTracks && Id.rfind("so_",0)==0 && v<size_t(ot::rail::sagami::Count)){
#include "BuildSotetsuPlatforms.inl"
            continue;
        }
        if(InFukui && Id.rfind("hp_",0)==0 && v<size_t(ot::rail::hokuriku::Count)){
#include "BuildFukuiStations.inl"
            continue;
        }
        const bool Short=Id=="taura",Terminal=Id=="kurihama",Central=Id=="tokyo";
        const auto StationName=Sim.nodeNames().find(Id);
        const int StationIndex=StationName==Sim.nodeNames().end()?-1:ot::game::stationIndex(StationName->second);
        if(const auto* SurfaceStop=Line.Surface.at(Path.cumulativeM[v]);SurfaceStop && SurfaceStop->mark==Path.cumulativeM[v]){
#include "BuildSurfaceStation.inl"
            continue;
        }
        const float PlatformY=-4.836f;
        // Nishi-Oi has two side platforms facing the pair, both walled off at
        // the back. There is no footbridge; the passage runs underneath.
        const bool Facing=Id=="nishi_oi" && Main;
        const float End=float(Rel)+(Short?ot::game::tauraEnd:Terminal?55.f:20.f);
        const int Length=Short?10:Terminal?18:16;
        // Avoid a canopy over a tunnel mouth. Station meshes are owned exactly
        // once even where the platform extends into the previous cell.
        for (int j=0;j<Length;++j) {
            const float PanelLength=Short?(ot::game::tauraEnd-ot::game::tauraBegin)/Length:20.f;
            const float X=End-(.5f+j)*PanelLength;
            Chord(TC_Platform,TileStartM+X-PanelLength*.5,TileStartM+X+PanelLength*.5,PlatformY,PlatformY,20,.19,0,true);
            if ((j>=2 && j<Length-1 && (j!=Length/2 || Facing))) {
                Chord(TC_Shelter,TileStartM+X-PanelLength*.5,TileStartM+X+PanelLength*.5,PlatformY,PlatformY,20,.18,0,true);
                if (j%3==0 && j!=Length/2-1) Place(TC_Bench,X,PlatformY+.419f);
            }
            if(Facing) {
                const double A=TileStartM+X-10.,B=A+20.;
                constexpr float Down=8.836f;
                Chord(TC_Platform,A,B,Down,Down,20,.19,0,true);
                if(j>=2 && j<Length-1) {
                    Chord(TC_Shelter,A,B,Down,Down,20,.18,0,true);
                    if(j%3==0)Place(TC_Bench,X,Down-.419f,0,180.f);
                }
                for(float Back:{PlatformY-2.97f,Down+2.97f}) {
                    Place(TC_Viaduct,X,Back,2.51f,0,20.19f,.11f,2.72f);
                    Place(TC_Viaduct,X,Back,3.91f,0,20.23f,.16f,.1f);
                }
            } else if (Line.down) {
                // The opposite island must also clear the passing line at
                // y=10.5. Keep both platform edges 1.68 m off track centre.
                auto SouthIsland=[&](int Channel) {
                    Chord(Channel,TileStartM+X-PanelLength*.5,TileStartM+X+PanelLength*.5,7.25,7.25,20,.19,0,true);
                    auto& Item=Slot.Instances[Channel].Last();
                    auto Scale=Item.GetScale3D();Scale.Y=.497f;Item.SetScale3D(Scale);
                };
                SouthIsland(TC_Platform);
                if(j>=2 && j<Length-1 && j!=Length/2)SouthIsland(TC_Shelter);
            }
        }
#include "BuildShinagawa.inl"
        if (!Underground && !Central && !Facing && Id!="shinagawa") Place(TC_Bridge,End-10-20*(Length/2),2.1f);
        if(Facing && !Line.down)
            for(int j:{4,7,11,14})StationPlate(End-(j+.5f)*20.f,8.836f,StationIndex,TC_SubBracket);
        if(Line.down) {
            Place(TC_Target,float(Rel)-246.64f,5.894f,0.f,180.f);
            if(ot::game::platformSlot(StationIndex)>=0) {
                for(int j:{4,7,11,14})StationPlate(End-(j+.5f)*20.f,Facing?8.836f:7.25f,StationIndex,
                    j<Length-1 && j!=Length/2?TC_SubBracket:TC_SubStanding);
            }
        } else Place(TC_Target,float(Rel)+1.64f,-1.894f);
        FString Label=UTF8_TO_TCHAR(Id.c_str());
        Label=Label.Replace(TEXT("_"),TEXT(" ")).ToUpper();
        // Boards hang mid-bay, clear of the columns and of the footbridge.
        for (int n=0;n<5;++n) {
            const int Panel=Short?(n<4?1+n*2+n/2:-1):(n?std::array<int,4>{4,7,11,14}[n-1]:Terminal?2:0);
            if(Panel<0)continue;
            const float X=End-(Panel+.5f)*(Short?(ot::game::tauraEnd-ot::game::tauraBegin)/Length:20.f);
            const bool Covered=(Panel>=2 && Panel<Length-1 && (Panel!=Length/2 || Facing));
            if(ot::game::platformSlot(StationIndex)>=0)
                StationPlate(X,PlatformY,StationIndex,Covered?TC_SubBracket:TC_SubStanding);
            else {
                Place(TC_Board,X,-5.95f);
                Sign(X,Label);
            }
        }
    }
    }
    for (int i=SignsUsed;i<Slot.Signs.Num();++i) Slot.Signs[i]->SetHiddenInGame(true);
    if (bGallery && ShowRuler && Cell==0) Place(TC_Calib1m,14.812f,6.5f,.091f);
