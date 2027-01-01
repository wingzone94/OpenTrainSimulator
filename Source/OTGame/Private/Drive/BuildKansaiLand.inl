// Single-track Kizu River bridge east of Kasagi. Two short pony
// trusses flank the high central span; the last strips are girders.
// Do not place the generic twin-track truss on this single railway.
if(ot::rail::kansai::kizu(FromNagoyaCJ)){
    const float HeightCJ=float(ot::rail::kansai::kizuHeight(FromNagoyaCJ));
    const bool MiddleCJ=HeightCJ>7.f;
    const bool StartsCJ=ot::rail::kansai::kizuHeight(FromNagoyaCJ-25.)<=HeightCJ;
    const bool EndsCJ=ot::rail::kansai::kizuHeight(FromNagoyaCJ+25.)<HeightCJ;
    const float FacingCJ=ot::rail::kansai::towardsNagoya(CorridorId)?-1.f:1.f;
    for(float SideCJ:{-2.86f,2.86f}){
        Floor(TC_Trim,SideCJ,-.48f,.46f,1.24f,.14f);
        if(HeightCJ<=0.f)continue;
        Floor(TC_Trim,SideCJ,HeightCJ,.29f,.32f,.16f);
        // Anchor both ends of each span. The former diagonals left the
        // top chords unsupported at the portal and the height changes.
        for(int PostCJ=0;PostCJ<=4;++PostCJ){
            if((PostCJ==0 && !StartsCJ) || (PostCJ==4 && !EndsCJ))continue;
            const float AlongCJ=FacingCJ*(-12.5f+6.25f*PostCJ);
            Place(TC_Trim,X+AlongCJ,SideCJ,HeightCJ*.5f,0,.28f,.26f,HeightCJ+.14f);
        }
        for(int PanelCJ=0;PanelCJ<4;++PanelCJ){
            const float DXCJ=-9.375f+6.25f*PanelCJ;
            const float PitchCJ=(PanelCJ%2?-1.f:1.f)*float(std::atan2(HeightCJ,6.25f)/ot::rail::Rad);
            const auto FrameCJ=Line.at(M+DXCJ);
            const auto OffsetCJ=FrameCJ.lateral(SideCJ)-TileOrigin;
            Slot.Instances[TC_Trim].Emplace(FRotator(PitchCJ,float(FrameCJ.axis.degrees()),0),
                FVector(float(OffsetCJ.x),float(OffsetCJ.y),float(Line.height(M+DXCJ))+.5f*HeightCJ)*100.f,
                FVector(float(std::hypot(6.25f,HeightCJ))+.13f,.22f,.23f));
        }
    }
    if(MiddleCJ)for(float DXCJ:{-12.5f,0.f,12.5f}){
        if(DXCJ>0.f && !EndsCJ)continue;
        Place(TC_Trim,X+DXCJ*FacingCJ,0.f,HeightCJ,0,.25f,5.95f,.28f);
    }
    continue;
}
if(ot::rail::kansai::largeSpan(FromNagoyaCJ))continue;
