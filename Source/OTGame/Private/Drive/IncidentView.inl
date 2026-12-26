    if (Clear && D.Incidents.choosing() && D.Incidents.event()) {
        // The choices for this line. The train stands until one is taken.
        using Sheet=ot::incident::Panel;
        const auto& Rows=D.Incidents.options();
        const int N=int(Rows.size());
        const auto Down=ot::incident::countdown(D.Incidents.left(S.tick),D.Incidents.event()->holdS);
        const FLinearColor DownTint=Down.last?FLinearColor(1.f,.16f,.1f):Gold;
        const float X=Width*.5f-Sheet::Wide*.5f,Y=Sheet::Top;
        Box(X,Y,Sheet::Wide,Sheet::high(N),18,FLinearColor(.005f,.015f,.032f,.95f));
        Sign(int(D.Incidents.event()->kind),X+18,Y+13,54,Gold);
        Label(UTF8_TO_TCHAR(ot::game::Disruption::text(D.Incidents.event()->kind).title),X+86,Y+14,Gold,1.6f);
        Label(TEXT("どのように運転しますか"),X+86,Y+47,Paper,1.24f);
        Center(TEXT("運転再開まで"),X+Sheet::Wide-178,Y+38,Muted,1.12f);
        Center(U(Down.clock),X+Sheet::Wide-78,Y+38,Down.last?DownTint:Paper,3.1f);
        Rect(X+Sheet::Side,Y+74,Sheet::Wide-2*Sheet::Side,4,FLinearColor(.052f,.092f,.128f,.98f));
        Rect(X+Sheet::Side,Y+74,(Sheet::Wide-2*Sheet::Side)*Down.share,4,DownTint);
        for(int I=0;I<N;++I){
            const bool On=I==D.Incidents.cursor;
            const float Ry=Y+Sheet::rowTop(I);
            const auto Text=ot::incident::words(D.Incidents,Rows[I]);
            Box(X+Sheet::Side,Ry,Sheet::Wide-2*Sheet::Side,Sheet::RowH,10,On?Teal:FLinearColor(.028f,.07f,.095f,.96f));
            const FLinearColor Dark(.004f,.02f,.03f);
            FitField(U(Text.name),X+Sheet::Side+18,Ry+20,1.45f,Sheet::Wide-2*Sheet::Side-36,On?Dark:Paper,Mode->BodyFont);
            FitField(U(Text.note),X+Sheet::Side+18,Ry+43,1.08f,Sheet::Wide-2*Sheet::Side-36,On?Dark:Muted,Mode->CaptionFont);
        }
        const TCHAR* Take=!D.PadNow.connected?TEXT("Enter / クリック"):D.PadNow.nintendo?TEXT("A"):TEXT("×");
        Center(FString::Printf(TEXT("↑↓  選ぶ      %s  決定      0:00 になると、いちばん上に決まります"),Take),X+Sheet::Wide*.5f,Y+Sheet::high(N)-19,Muted,1.05f);
    }
