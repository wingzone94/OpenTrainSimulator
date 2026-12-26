    if (const auto* Said=Clear?D.Talk.at(double(S.tick)/60.):nullptr) {
        // The incident talk as captions. The dispatcher stands out.
        const bool Desk=Said->who==ot::incident::Speaker::Dispatcher,Two=!Said->second.empty();
        const float Wide=780,High=Two?58.f:38.f,X=FMath::Max(Width*.5f-Wide*.5f,362.f),Y=Height-82-High;
        Box(X,Y,Wide,High,10,FLinearColor(.002f,.006f,.014f,.93f));
        Box(X+10,Y+High*.5f-13,86,26,7,Desk?Gold:FLinearColor(.06f,.12f,.16f,1.f));
        Center(U(ot::incident::speaker(Said->who)),X+53,Y+High*.5f,Desk?FLinearColor(.02f,.015f,.005f):Paper,1.16f);
        FitField(U(Said->first),X+112,Y+(Two?18.f:19.f),1.42f,Wide-126,Paper,Mode->BodyFont);
        if(Two)FitField(U(Said->second),X+112,Y+41,1.42f,Wide-126,Paper,Mode->BodyFont);
    }
