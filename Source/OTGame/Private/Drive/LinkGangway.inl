// At Okayama the moving and waiting cabs face one another. Keep the
// exercise's coupler setback separate from the through train's pitch.
if(Link->atOkayama() && Link->hasPassage()){
    const FVector Inset=Forward.RotateVector(FVector(100.f*ot::game::sunriseInset,0,0));
    const FVector RailOffset(0,0,FOTFleet::RailZ);
    ShowSunrisePassage(Moving+RailOffset-Inset,Fixed+RailOffset+Inset,Link->passage());
}else if(Link->hasPassage()){
    const float P=Link->passage();
    const int Step=FMath::RoundToInt(P*1000.f);
    const FTransform Plane(Forward,FrontCm+FVector(0,0,FOTFleet::RailZ));
    for(auto* B:Passage)B->SetRelativeTransform(Plane);
    if(Step!=PassageStep){
        PassageStep=Step;
        TArray<FTransform> Parts[2];
        auto Piece=[&](int Id,float X,float Y,float Z,float L,float W,float H,float Roll=0.f){
            Parts[Id].Emplace(FRotator(0,0,Roll),FVector(X,Y,Z)*100.f,FVector(L,W,H));
        };
        // U113/U115: upper frame at 3.159 m, toe at 1.136 m. Allow
        // overlap into each folded surround, avoiding any floating edges.
        const float From=Link->movingModel()==ot::game::expansion::Uno113?-.117f:-.136f;
        const float To=Link->waitingModel()==ot::game::expansion::Uno113?.117f:.136f;
        const float Face=From+.012f+(To-From-.012f)*P;
        const float Span=Face-From;
        auto Hoop=[&](int Id,float X,float Depth,float Radius,float Gauge){
            for(int Sign:{-1,1}){
                Piece(Id,X,Sign*Radius,2.129f,Depth,Gauge,1.944f);
                Piece(Id,X,Sign*(Radius-.021f),3.119f,Depth,Gauge,.078f,-45.f*Sign);
            }
            Piece(Id,X,0,3.145f,Depth,Radius*2-.081f,Gauge);
        };
        Hoop(0,(From+Face)*.5f,Span,.462f,.023f);
        for(int i=0;i<5;++i)Hoop(0,From+(i+.5f)*Span*.2f,Span*.11f,.477f,.021f);
        Hoop(1,Face,.013f,.479f,.025f);
        for(int Sign:{-1,1})for(float Z:{1.37f,2.72f})
            Piece(1,Face-.011f,Sign*.49f,Z,.039f,.036f,.046f);
        if(P>.62f){
            const float Foot=(To-From)*FMath::Min(1.f,(P-.62f)/.38f);
            Piece(1,From+.5f*Foot,0.f,1.157f,Foot,.796f,.024f);
        }
        for(int n=0;n<2;++n){
            auto* B=Passage[n];
            if(B->GetInstanceCount()!=Parts[n].Num()){
                B->ClearInstances();B->AddInstances(Parts[n],false);
            }else B->BatchUpdateInstancesTransforms(0,Parts[n],false,true,true);
            B->SetVisibility(true);
        }
    }
}else HidePassage();
