#pragma once
#include "NavTheme.h"
#include "Math/Color.h"

// Canvas colours of one navigator theme.
struct NavPalette {
    FLinearColor A,B,Panel,Sea,Lane,Passed,Under,River,Label;
    explicit NavPalette(const ot::nav::Theme& Theme){
        if(Theme.kind==ot::nav::Theme::Vice){
            A=FLinearColor(1.f,.022f,.40f);B=FLinearColor(1.f,.50f,.045f);
            Panel=FLinearColor(.042f,.006f,.075f,.94f);Sea=FLinearColor(.026f,.005f,.054f);Lane=FLinearColor(.21f,.045f,.27f);
            Passed=FLinearColor(.40f,.13f,.52f);Under=FLinearColor(.30f,.02f,.17f);River=FLinearColor(.007f,.17f,.31f);
            Label=FLinearColor(1.f,.10f,.52f);
        }else if(Theme.kind==ot::nav::Theme::Custom){
            const auto Tone=[&](float Turn,float S,float V){
                const auto C=ot::nav::hsv(Theme.hue+Turn,S*Theme.sat/100.f,V);
                return FLinearColor(FColor(uint8(255*C.r+.5f),uint8(255*C.g+.5f),uint8(255*C.b+.5f)));};
            const float V=Theme.val/100.f;
            A=Tone(0,1.f,V);B=Tone(32,.92f,FMath::Min(1.f,V*1.08f));
            Panel=Tone(0,.75f,.15f);Panel.A=.93f;Sea=Tone(0,.70f,.12f);Lane=Tone(0,.45f,.38f);
            Passed=Tone(0,.40f,.55f);Under=Tone(0,.85f,.34f);River=Tone(-14,.80f,.42f);
            Label=Tone(0,.85f,FMath::Max(V,.8f));
        }else{
            A=FLinearColor(.94f,.09f,.36f);B=FLinearColor(1.f,.42f,.075f);
            Panel=FLinearColor(.013f,.009f,.034f,.93f);Sea=FLinearColor(.011f,.009f,.027f);Lane=FLinearColor(.115f,.09f,.17f);
            Passed=FLinearColor(.28f,.23f,.42f);Under=FLinearColor(.20f,.026f,.105f);River=FLinearColor(.028f,.124f,.228f);
            Label=A*1.25f;Label.A=1.f;
        }
    }
    FLinearColor Glow(float T)const{return FLinearColor::LerpUsingHSV(A,B,FMath::Clamp(T,0.f,1.f));}
};
