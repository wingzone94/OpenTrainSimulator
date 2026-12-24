// The five output sizes to scale, what the choice costs and what the display
// can show. Everything here follows the draft, before it is applied.
{
    const float GX=X+Panel::SideX,GY=Y+Panel::SideY;
    Box(GX,GY,Panel::SideW,480,14,FLinearColor(.010f,.036f,.052f,.97f));
    Label(TEXT("解像度ガイド"),GX+16,GY+10,Paper,1.32f);
    const FLinearColor InnerInk(.105f,.86f,.75f,.55f),OutInk(.105f,.86f,.75f,.17f),Mine(1.f,.72f,.22f,1.f);
    const auto Frame=[&](float FX,float FY,float FW,float FH,float T,FLinearColor C) {
        Rect(FX,FY,FW,T,C);Rect(FX,FY+FH-T,FW,T,C);Rect(FX,FY,T,FH,C);Rect(FX+FW-T,FY,T,FH,C);
    };
    // 3840 pixels make 288 units; every frame starts at the lower left corner.
    const float K=288.f/3840.f,LX=GX+16,Floor=GY+44+2160*K;
    const auto Out=outputPixels(G.Resolution,G.FullScreen,Screen.width,Screen.height);
    const float OW=FMath::Min(Out.x*K,306.f),OH=FMath::Min(Out.y*K,168.f);
    Rect(LX,Floor-OH,OW,OH,OutInk);
    const float IK=G.ScreenPercentage/100.f;
    Rect(LX,Floor-OH*IK,OW*IK,OH*IK,InnerInk);
    const TCHAR* Short[]={TEXT("720p"),TEXT("900p"),TEXT("1080p"),TEXT("1440p"),TEXT("4K")};
    for(int i=4;i>=0;--i) {
        const float RW=OTResolutions[i][0]*K,RH=OTResolutions[i][1]*K;
        const bool On=i==G.Resolution;
        Frame(LX,Floor-RH,RW,RH,On?2.f:1.f,On?Teal:Muted*.55f);
        Label(Short[i],LX+RW-(i>1 && i<4?39.f:i==4?22.f:32.f),Floor-RH+2,On?Paper:Muted,.92f);
    }
    const int NativeW=Screen.width*Screen.scale/100,NativeH=Screen.height*Screen.scale/100;
    if(Screen.known()) {
        const float DW=FMath::Min(NativeW*K,306.f),DH=FMath::Min(NativeH*K,168.f);
        for(float T=0;T<DW;T+=9)Rect(LX+T,Floor-DH,FMath::Min(5.f,DW-T),1.6f,Mine);
        for(float T=0;T<DH;T+=9)Rect(LX+DW-1.6f,Floor-DH+T,1.6f,FMath::Min(5.f,DH-T),Mine);
    }
    float Ty=Floor+8;
    Rect(LX,Ty+4,11,9,InnerInk);Label(TEXT("内部"),LX+16,Ty,Muted,1.f);
    Rect(LX+58,Ty+4,11,9,OutInk);Label(TEXT("出力"),LX+74,Ty,Muted,1.f);
    Rect(LX+116,Ty+8,11,2,Mine);
    Label(Screen.known()?FString::Printf(TEXT("この画面 %d×%d%s"),NativeW,NativeH,Screen.hertz?*FString::Printf(TEXT(" / %d Hz"),Screen.hertz):TEXT("")):FString(TEXT("この画面")),LX+132,Ty,Muted,1.f);
    Ty+=26;
    // Work of the ready-made targets as drawn inside, on one scale.
    Label(TEXT("1秒間に塗る画素（内部）"),LX,Ty,Muted,1.02f);
    Ty+=20;
    const double Most=1.05*load(2560,1440,50,120)+20.;
    const auto Bar=[&](const FString& Title,double Mega,bool On) {
        if(On)Box(LX-6,Ty-1,318,20,5,Lit);
        Label(Title,LX,Ty+1,On?Paper:Muted,1.04f);
        const float BW=FMath::Max(2.f,138.f*float(FMath::Min(1.,Mega/Most)));
        Rect(LX+112,Ty+6,138,7,Dim*.5f);Rect(LX+112,Ty+6,BW,7,On?Teal:Muted*.8f);
        Label(FString::Printf(TEXT("%.0f 百万"),Mega),LX+258,Ty+1,On?Paper:Muted,1.02f);
        Ty+=21;
    };
    const int T=targetOf(G);
    for(int i=0;i<TargetCount;++i)Bar(U(Targets[i].name),
        load(OTResolutions[Targets[i].resolution][0],OTResolutions[Targets[i].resolution][1],i==T?G.ScreenPercentage:Targets[i].inner,Targets[i].fps),i==T);
    if(T<0)Bar(TEXT("今の設定"),load(Out.x,Out.y,G.ScreenPercentage,G.MaxFps),true);
    Ty+=6;
    const auto Percent=[&](int V){return FMath::RoundToInt(V*IK);};
    Label(FString::Printf(TEXT("%d×%d で描き、%d×%d へ拡大"),Percent(Out.x),Percent(Out.y),Out.x,Out.y),LX,Ty,Paper,1.08f);
    Ty+=21;
    const auto Note=[&](const FString& Text) {
        if(Ty>GY+460)return;
        FitField(Text,LX,Ty+8,1.04f,308.f,Mine,Mode->CaptionFont);Ty+=20;
    };
    if(Screen.hertz && G.MaxFps>Screen.hertz)Note(FString::Printf(TEXT("この画面は %d Hz のため、%d fps は映りません"),Screen.hertz,G.MaxFps));
    if(Screen.known() && (Out.x>NativeW || Out.y>NativeH))Note(TEXT("画面の画素より大きいので、縮小して映ります"));
    if(G.ScreenPercentage<100 && G.AntiAliasing!=2)Note(TEXT("TAAがオフなので、拡大するとぼやけます"));
}
