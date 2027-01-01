// Single-track Kizu River bridge east of Kasagi. Two short pony
// trusses flank the high central span; the last strips are girders.
// Do not place the generic twin-track truss on this single railway.
if(ot::rail::kansai::kizu(FromNagoyaCJ)){
    const double AcrossCJ=FromNagoyaCJ-111825.;
    const bool MiddleCJ=AcrossCJ>=25. && AcrossCJ<100.;
    const float HeightCJ=MiddleCJ?7.7f:2.85f;
    for(float SideCJ:{-2.86f,2.86f}){
        Floor(TC_Trim,SideCJ,-.48f,.46f,1.24f,.14f);
        if(AcrossCJ>=125.)continue;
        Floor(TC_Trim,SideCJ,HeightCJ,.29f,.32f,.16f);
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
    if(MiddleCJ)for(float DXCJ:{-12.5f,0.f})
        Place(TC_Trim,X+DXCJ,0.f,HeightCJ,0,.25f,5.95f,.28f);
    continue;
}
if(ot::rail::kansai::largeSpan(FromNagoyaCJ))continue;
