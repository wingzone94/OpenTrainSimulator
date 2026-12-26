                const auto Lane4=ot::nav::trackSide(Service.id,NavM);
                if(Lane4.shown){
                    // Four tracks seen from the cab, the train's own one lit.
                    // Before a junction an arrow shows the way it leads.
                    using EWay=ot::nav::TrackSide::Way;
                    LandmarkY-=52;
                    Box(22,LandmarkY,322,52,11,Pane);
                    for(int i=0;i<4;++i){
                        const bool Mine=Lane4.inside && i==Lane4.lit();
                        const float Lx=38.f+i*11.f+(Lane4.nested || i<2?0.f:4.f);
                        Rect(Lx,LandmarkY+9,Mine?5.f:2.f,34,Mine?Teal:Muted);
                        if(Mine)for(int r=0;r<9;++r)Rect(Lx+2.5f-r*.75f,LandmarkY+16+r,1.5f*r,1.08f,Paper);
                    }
                    const bool Turning=Lane4.arrow!=EWay::None;
                    if(Turning){
                        // A stem that bends to the side, with a filled head.
                        const float Side=Lane4.arrow==EWay::Left?-1.f:1.f,Ax=110.f,Ay=LandmarkY;
                        const auto Bar=[&](float X0,float Y0,float X1,float Y1){DrawLine((Ax+Side*X0)*Scale,(Ay+Y0)*Scale,(Ax+Side*X1)*Scale,(Ay+Y1)*Scale,Amber,FMath::Max(1.f,4.f*Scale));};
                        Bar(-6,43,-6,31);Bar(-6,31,4,21);Bar(4,21,4,16);
                        for(int r=0;r<9;++r)Rect(Ax+Side*4.f-r*.9f,Ay+8+r,1.8f*r,1.08f,Amber);
                    }
                    const FString Name=Tongue(UTF8_TO_TCHAR(Turning?ot::nav::joins(Lane4):Lane4.name()));
                    const float Tx=Turning?132.f:98.f;
                    const FString Head=Turning?(Latin?TEXT("To the ")+Name:Name+TEXT("へ")):(Latin?TEXT("On the ")+Name:Name+TEXT("を走行中"));
                    FitField(Head,Tx,LandmarkY+18,1.30f,332.f-Tx,Turning?Amber:Teal,Mode->BodyFont);
                    const FString Note=Turning || Lane4.ends?RemainingText(Lane4.aheadM)+(Lane4.ends?(Latin?TEXT(" to double track"):TEXT("先で複線になります")):(Latin?TEXT(" ahead"):TEXT("先"))):
                        FString(Latin?TEXT("Quadruple track"):TEXT("複々線  草津〜西明石"));
                    FitField(Note,Tx,LandmarkY+38,1.04f,332.f-Tx,Muted,Mode->CaptionFont);
                    LandmarkY-=5;
                }
