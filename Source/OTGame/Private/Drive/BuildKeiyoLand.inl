// At Makuhari-Toyosuna the platform ramps pass below the usual elevated
// scenery cutoff. Anchor the yard and station frontage to ground instead.
const bool ParkJE=BranchLine.keiyoTokyo() && !IsBore && !Water &&
    std::abs(ot::rail::keiyo::chain(CorridorId,BranchLine.info->length(),Along)-10450.)<900.;
const bool MallJE=ToyosunaJE.active && std::abs(M-ToyosunaJE.centre)<725.;
if(ParkJE || MallJE){
    const bool UpJE=MallJE?ToyosunaJE.up:BranchLine.keiyoInbound();
    const float SouthJE=UpJE?-1.f:1.f;
    const double SiteJE=MallJE?(M-ToyosunaJE.centre)*SouthJE:
        ot::rail::keiyo::chain(CorridorId,BranchLine.info->length(),Along)-10450.;
    const int ParcelJE=int(std::floor((SiteJE+1000.)/25.));
    const auto LateralJE=[&](float south){return .5f*RoadWidth+SouthJE*south;};
    const auto SlabJE=[&](int channel,float south,float z,float width,float height){
        const float zA=LowAt(A)+z,zB=LowAt(B)+z;
        Chord(channel,A,B,.5*BranchLine.opposite(A)+SouthJE*south,.5*BranchLine.opposite(B)+SouthJE*south,
            1.,.32,zA,true,false,height,zB-zA);
        auto& item=Slot.Instances[channel].Last();
        item.SetScale3D(FVector(item.GetScale3D().X,width,height));
    };
    const auto PlantJE=[&](float dx,float south,float scale){
        // Use the same local ground datum as nearby plantings in BuildBranchLand.
        // The renderer already accounts for the route elevation.
        const float base=LowAt(M+dx)-.24f;
        Place(ParcelJE%3?TC_LeafOak:TC_LeafElm,X+dx,LateralJE(south),base,ParcelJE*27.f,scale,scale,scale);
    };
    if(MallJE){
        // Four static depot roads with buffer stops. No operational switches
        // are implied. Correct the chord pitch as the down line changes level.
        SlabJE(TC_Pave,53.f,-.32f,76.f,.76f);
        SlabJE(TC_Gravel,-46.f,-.38f,61.f,.86f);
        SlabJE(TC_Inox,-17.f,.68f,.13f,1.36f);
        const double depotStart=ToyosunaJE.centre-575.,depotEnd=ToyosunaJE.centre+575.;
        if(A>=depotStart && B<=depotEnd){
            for(int r=0;r<4;++r){
                const float offset=SouthJE*(-23.f-5.f*r);
                const auto YardPieceJE=[&](int channel,double first,double last,double length,double overlap){
                    const float zA=LowAt(first)+.19f,zB=LowAt(last)+.19f;
                    Chord(channel,first,last,.5*BranchLine.opposite(first)+offset,.5*BranchLine.opposite(last)+offset,
                          length,overlap,zA,false,false,1.f,zB-zA);
                };
                for(int piece=0;piece<4;++piece)YardPieceJE(TC_WayTrack,A+piece*6.25,A+(piece+1)*6.25,6.25,.05);
                YardPieceJE(TC_WayWire,A,M,12.5,.03);
                YardPieceJE(TC_WayWire,M,B,12.5,.03);
                if(A==depotStart || B==depotEnd)
                    Place(TC_WayStop,X,LateralJE(-23.f-5.f*r),Low+.19f,A==depotStart?180.f:0.f);
            }
            if(ParcelJE%2==0){
                for(float lateral:{-20.f,-41.f})
                    Place(TC_Inox,X,LateralJE(lateral),Low+3.93f,0,.24f,.24f,7.86f);
                Place(TC_Inox,X,LateralJE(-30.5f),Low+7.66f,0,.31f,21.5f,.38f);
            }
        }
        if(ParcelJE%3==1)Place(TC_TownWorks,X,LateralJE(-65.f),Low-.25f,UpJE?180.f:0.f,1.15f,1.23f,.81f);
        if(ParcelJE%5==0)Place(TC_TownFlat8,X,LateralJE(-102.f),Low-.7f,0,1.26f,1.f,1.16f);
        SlabJE(TC_Gravel,28.f,.105f,9.f,.08f);
        for(float edgeJE:{23.8f,32.2f})SlabJE(TC_Render,edgeJE,.16f,.15f,.04f);
        if(std::abs(SiteJE)>54.)PlantJE(-5.f,36.f,.68f+.12f*(ParcelJE%4));
        if(SiteJE>-480. && SiteJE<520.){
            // Recessed entrance, glazed lower floors, varying parapets and roof plant.
            const bool EntryJE=std::abs(SiteJE)<65.;
            const float front=EntryJE?55.f:46.f;
            const float h=EntryJE?18.f:14.f+2.f*((ParcelJE/5)%3);
            Place(TC_Render,X,LateralJE(front+17.f),Low+h*.5f-.45f,0,25.56f,34.f,h+1.f);
            for(float z:{2.7f,7.8f})
                Place(TC_Glass,X,LateralJE(front-.35f),Low+z,0,25.42f,.59f,3.5f);
            Place(EntryJE?TC_PaleBlue:TC_Timber,X,LateralJE(front-.5f),Low+11.9f,0,25.42f,.8f,2.f);
            Place(TC_Sheet,X,LateralJE(front-.75f),Low+4.93f,0,25.5f,4.f,.44f);
            for(float dx:{-9.f,0.f,9.f})
                Place(TC_Trim,X+dx,LateralJE(front-.83f),Low+5.f,0,.32f,.38f,10.f);
            if(ParcelJE%3==0)Place(TC_Inox,X,LateralJE(front+6.f),Low+h+.84f,0,6.f,3.f,1.61f);
        }else if(ParcelJE%2==0)Place(TC_TownOffice6,X,LateralJE(62.f),Low-.36f,0,1.,1.,.82f);
    }else{
        // Kasai-Rinkai-Koen: the bay road and warehouses are north. Leave
        // an opening at the plaza in the trees on the park (south) side.
        SlabJE(TC_Pave,-41.f,-.32f,43.f,.82f);
        for(float lane:{-24.f,-28.f,-32.f,-36.f})SlabJE(TC_Render,lane,.11f,.16f,.025f);
        SlabJE(TC_Viaduct,-51.f,4.35f,19.f,1.48f);
        for(float rail:{-60.f,-51.f,-42.f})SlabJE(TC_Render,rail,5.49f,.27f,.94f);
        if(ParcelJE%2)Place(TC_Viaduct,X,LateralJE(-51.f),Low+1.9f,0,2.1f,3.7f,4.2f);
        if(ParcelJE%3==1)Place(TC_TownWorks,X,LateralJE(-89.f),Low-.5f,0,1.36f,1.41f,1.1f);
        if(std::abs(SiteJE)<110.)SlabJE(TC_Pave,42.f,-.28f,43.f,.7f);
        else{
            PlantJE(-7.f,26.f,.92f+.1f*(ParcelJE%4));
            PlantJE(5.f,34.f,1.33f);
        }
        PlantJE(3.f,69.f,1.12f+.15f*(ParcelJE%3));
        PlantJE(-6.f,87.f,1.45f);
        if(SiteJE>=-300. && SiteJE<-275.){
            // Static skyline silhouette, 111 m wheel, 117 m overall.
            const auto BeamJE=[&](int channel,float x0,float z0,float x1,float z1,float width,float depth){
                const float midX=(x0+x1)*.5f;
                const auto frameJE=Line.at(M);
                const auto posJE=frameJE.lateral(LateralJE(168.f))-TileOrigin+frameJE.axis*double(midX);
                const float pitch=float(std::atan2(z1-z0,x1-x0)/ot::rail::Rad);
                Slot.Instances[channel].Emplace(FRotator(pitch,float(frameJE.axis.degrees()),0),
                    FVector(float(posJE.x),float(posJE.y),float(Line.height(M))+Low+(z0+z1)*.5f)*100.f,
                    FVector(float(std::hypot(x1-x0,z1-z0))+.12f,depth,width));
            };
            for(int n=0;n<68;++n){
                const float a=n*2.f*PI/68.f,b=(n+1)*2.f*PI/68.f;
                const float x0=55.5f*FMath::Cos(a),z0=61.5f+55.5f*FMath::Sin(a);
                BeamJE(TC_Render,x0,z0,55.5f*FMath::Cos(b),61.5f+55.5f*FMath::Sin(b),1.37f,1.6f);
                if(n%2==0)BeamJE(TC_Inox,0.f,61.5f,x0,z0,.44f,.57f);
                BeamJE(TC_RedRoof,x0-1.22f,z0-1.4f,x0+1.22f,z0-1.4f,2.26f,2.2f);
            }
            for(float foot:{-26.f,26.f})BeamJE(TC_Render,foot,-1.f,0,61.5f,3.2f,4.8f);
        }
    }
}
