// Nishi-Funabashi: concourse over the ground tracks and, above it, the four
// tracks and two platforms of the Musashino and Keiyo lines. Positions after
// OpenStreetMap (ODbL); heights are estimates, the slight skew is left out.
const auto Middle=Line.at(Hall);
const float Datum=float(Line.height(Hall));
// U along our line, V to the right, both measured in one frame at the hall.
const auto Over=[&](int32 Ch,double U,double V,float Z,float Yaw=0.f,float Sx=1.f,float Sy=1.f,float Sz=1.f){
    const auto P=Middle.lateral(V)+Middle.axis*U-TileOrigin;
    Slot.Instances[Ch].Emplace(FRotator(0,float(Middle.axis.degrees())+Yaw,0),
        FVector(float(P.x),float(P.y),Z+Datum)*100.f,FVector(Sx,Sy,Sz));
};
constexpr float Floor2=7.4f,RailZ3=12.9f;
const float HallW=Width+24.f;
Over(TC_Viaduct,0,Central,Floor2,0,46.f,HallW,.6f);
for(float Face:{-1.f,1.f}){
    Over(TC_Viaduct,Face*22.9f,Central,8.2f,0,.2f,HallW,1.1f);
    Over(TC_Viaduct,Face*22.9f,Central,11.f,0,.2f,HallW,.8f);
    const int Posts=int(HallW/4.f);
    for(int n=0;n<=Posts;++n)Over(TC_Viaduct,Face*22.9f,Central+HallW*(n/float(Posts)-.5f),9.7f,0,.2f,.16f,2.f);
    Over(TC_Viaduct,0,Central+Face*(HallW*.5f-.1f),9.4f,0,46.f,.2f,4.f);
    Over(TC_Viaduct,Face*19.f,Central,11.45f,0,8.6f,HallW+.8f,.3f);
    // Entrances on either side of the railway.
    Over(TC_Office,-9.f,Central+Face*(HallW*.5f+7.6f),0,Face<0?180.f:0.f,1.3f,.8f,.58f);
}
for(int n=-20;n<20;++n){
    const float V=Central+20.f*n+10.f;
    Over(TC_Viaduct,0,V,RailZ3-.65f,0,30.f,20.06f,1.13f);
    for(float Face:{-1.f,1.f}){
        Over(TC_Viaduct,Face*14.9f,V,RailZ3+.62f,0,.24f,20.06f,1.53f);
        Over(TC_Viaduct,Face*14.9f,V,RailZ3-1.f,0,.6f,20.06f,.74f);
    }
    if(V<Layout.left()-3.f || V>Layout.outer()+3.f)for(float U:{-10.f,10.f})
        Over(TC_Viaduct,U,V,5.8f,0,1.7f,1.7f,11.8f);
}
for(int Isle=0;Isle<Layout.platforms;++Isle)for(float U:{-14.f,0.f,14.f})
    Over(TC_Viaduct,U,Layout.slabs[Isle],5.8f,0,.95f,.95f,11.8f);
for(double Road:{-11.68,-2.,2.,11.68}){
    for(int n=-28;n<28;++n)Over(TC_WayTrack,Road,Central+6.25*n,RailZ3,90.f,1.01f);
    for(int n=-14;n<14;++n)Over(TC_WayWire,Road,Central+12.5*n,RailZ3,90.f,1.003f);
}
for(int n=-3;n<=3;++n)Over(TC_Gantry,8.6,Central+50.*n+8.,RailZ3,90.f,1.f,2.75f,1.f);
for(double Side:{-6.84,6.84})for(int n=-4;n<4;++n){
    Over(TC_Platform,Side,Central+20.*n+10.,RailZ3,90.f,1.009f);
    if(n>-4 && n<3)Over(TC_Shelter,Side,Central+20.*n+10.,RailZ3,90.f,1.006f);
}
// Stairs from each of the ground platforms.
for(int Isle=0;Isle<Layout.platforms;++Isle)for(int StepNo=0;StepNo<22;++StepNo){
    const float StairHeight=(StepNo+1)*.29f;
    Over(TC_Viaduct,-30.9f+.36f*StepNo,Layout.slabs[Isle],1.21f+.5f*StairHeight,0,.38f,1.9f,StairHeight);
}
