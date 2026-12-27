    if (Clear && D.Incidents.active() && D.Incidents.event() && !D.Incidents.choosing()) {
        // The order, its reason and what remains of it.
        using EStage=ot::game::Disruption::Stage;
        const auto Stage=D.Incidents.stage();
        const bool Held=Stage==EStage::Hold;
        if(Stage==EStage::Caution && S.commandMps){
            Box(Width*.5f-173,236,346,34,10,Pane);
            Center(FString::Printf(TEXT("%s   徐行 %.0f km/h 以下"),UTF8_TO_TCHAR(ot::game::Disruption::text(D.Incidents.event()->kind).title),*S.commandMps*3.6),Width*.5f,253,Gold,1.1f);
        }else{
        if(Stage==EStage::Caution && S.commandMps){
            Box(Width*.5f-173,236,346,34,10,Pane);
            Center(FString::Printf(TEXT("%s   徐行 %.0f km/h 以下"),UTF8_TO_TCHAR(ot::game::Disruption::text(D.Incidents.event()->kind).title),*S.commandMps*3.6),Width*.5f,253,Gold,1.1f);
        }else{
        if(Stage==EStage::Caution && S.commandMps){
            Box(Width*.5f-173,236,346,34,10,Pane);
            Center(FString::Printf(TEXT("%s   徐行 %.0f km/h 以下"),UTF8_TO_TCHAR(ot::game::Disruption::text(D.Incidents.event()->kind).title),*S.commandMps*3.6),Width*.5f,253,Gold,1.1f);
        }else{
        const float Broad=Held?592.f:500.f,X=Width*.5f-Broad*.5f;
        Box(X,238,Broad,Held?84.f:72.f,14,Pane);
        Sign(int(D.Incidents.event()->kind),X+13,249,50,Stage==EStage::Order?Red:Gold);
        Label(UTF8_TO_TCHAR(ot::game::Disruption::text(D.Incidents.event()->kind).title),X+76,247,Stage==EStage::Order?Red:Gold,1.5f);
        FString Line=UTF8_TO_TCHAR(D.Incidents.instruction());
        if(Held){
            const auto Down=ot::incident::countdown(D.Incidents.left(S.tick),D.Incidents.event()->holdS);
            const FLinearColor DownTint=Down.last?FLinearColor(1.f,.16f,.1f):Gold;
            Center(TEXT("運転再開まで"),X+Broad-70,253,Muted,1.f);
            Center(U(Down.clock),X+Broad-70,282,Down.last?DownTint:Paper,2.7f);
            Rect(X+14,310,(Broad-28),4,FLinearColor(.052f,.092f,.128f,.98f));
            Rect(X+14,310,(Broad-28)*Down.share,4,DownTint);
        }
        if(Stage==EStage::Caution && S.commandMps)Line+=FString::Printf(TEXT("    %.0f km/h 以下"),*S.commandMps*3.6);
        if(D.Incidents.agreed().act==ot::incident::Option::Act::End || D.Incidents.agreed().act==ot::incident::Option::Act::Change)
            Line+=TEXT("    ")+Destination+TEXT("止まり");
        FitField(Line,X+76,287,1.25f,Held?370.f:408.f,Paper,Mode->BodyFont);
        }
        }
        }
    }
