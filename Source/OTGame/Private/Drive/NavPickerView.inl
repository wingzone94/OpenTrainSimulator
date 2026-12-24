            // A sample of the navigator beside the list, and the colour field for a custom set.
            {
                using ColourField=ot::nav::Picker;
                const auto& Tone=D.DraftNavTheme;
                const bool Pick=Tone.kind==ot::nav::Theme::Custom;
                const float PX=X+Panel::SideX,YY=Y+Panel::SideY,Tail=Pick?ColourField::High:0.f;
                const auto Shown=[](ot::nav::Rgb C){
                    return FLinearColor(FColor(uint8(255*C.r+.5f),uint8(255*C.g+.5f),uint8(255*C.b+.5f)));};
                {
                    const NavPalette Look(Tone);
                    Box(PX,YY+Tail+(Pick?6.f:0.f),ColourField::Wide,82,14,Look.Panel);
                    const float SY=YY+Tail+(Pick?6.f:0.f);
                    Box(PX+12,SY+9,92,64,8,Look.Sea);
                    for(int i=0;i<16;++i)Rect(PX+55,SY+13+i*3.5f,7,3.7f,Look.Glow(1.f-i/15.f));
                    Rect(PX+29,SY+13,2,56,Look.Lane);Rect(PX+20,SY+38,76,2,Look.Lane);
                    Label(TEXT("次は"),PX+118,SY+7,Look.A,1.12f);
                    Label(TEXT("軽井沢"),PX+118,SY+23,Paper,1.8f);
                    Box(PX+118,SY+62,200,6,3,Look.Lane);
                    for(int i=0;i<20;++i)Rect(PX+118+i*6.f,SY+62,6.4f,6,Look.Glow(i/19.f));
                }
                if(Pick){
                    Box(PX,YY,ColourField::Wide,ColourField::High,16,Ink);
                    Label(TEXT("ナビの色を選ぶ"),PX+22,YY+16,Paper,1.35f);
                    constexpr int NX=42,NY=25;
                    const float CW=ColourField::SquareW/NX,CH=ColourField::SquareH/NY;
                    for(int j=0;j<NY;++j)for(int i=0;i<NX;++i)
                        Rect(PX+ColourField::SquareX+i*CW,YY+ColourField::SquareY+j*CH,CW+.6f,CH+.6f,
                            Shown(ot::nav::hsv(float(Tone.hue),float(i)/(NX-1),1.f-.8f*j/(NY-1))));
                    for(int i=0;i<72;++i)
                        Rect(PX+ColourField::SquareX+i*ColourField::SquareW/72.f,YY+ColourField::HueY,ColourField::SquareW/72.f+.6f,ColourField::HueH,
                            Shown(ot::nav::hsv(i*5.f,1.f,1.f)));
                    const float DotX=PX+ColourField::SquareX+ColourField::SquareW*Tone.sat/100.f,DotY=YY+ColourField::SquareYY+ColourField::SquareH*(100-Tone.val)/80.f;
                    Box(DotX-9,DotY-9,18,18,9,Paper);Box(DotX-6,DotY-6,12,12,6,Shown(Tone.picked()));
                    const float Mark=PX+ColourField::SquareX+ColourField::SquareW*Tone.hue/360.f;
                    Box(Mark-4,YY+ColourField::HueY-4,8,ColourField::HueH+8,4,Paper);
                    auto Slide=[&](int I,const TCHAR* Name,const FString& V){
                        const float T=YY+250+(I-22)*32.f;
                        const bool On=D.SettingsRow==I;
                        if(On)Box(PX+14,T,ColourField::Wide-28,29,7,FLinearColor(.035f,.185f,.213f,.98f));
                        Label(Name,PX+26,T+4,On?Paper:Muted,1.27f);
                        Center((On?TEXT("‹   "):TEXT(""))+V+(On?TEXT("   ›"):TEXT("")),PX+240,T+14.5f,On?Teal:Paper,1.23f);
                    };
                    Slide(22,TEXT("色相"),FString::Printf(TEXT("%d°"),Tone.hue));
                    Slide(23,TEXT("鮮やかさ"),FString::Printf(TEXT("%d%%"),Tone.sat));
                    Slide(24,TEXT("明るさ"),FString::Printf(TEXT("%d%%"),Tone.val));
                    const auto P=Tone.picked();
                    Box(PX+26,YY+355,44,22,6,Shown(P));
                    Label(FString::Printf(TEXT("#%02X%02X%02X"),int(255*P.r+.5f),int(255*P.g+.5f),int(255*P.b+.5f)),PX+82,YY+357,Paper,1.2f);
                    Label(TEXT("ドラッグでも選べます"),PX+180,YY+359,Muted,1.f);
                }
            }
