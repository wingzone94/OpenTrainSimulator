// Shared by the JR Yokosuka, Shin-Shinjuku and Sotetsu through views.
// E is measured northward from the up stopping mark even on a down run.
// The new down platform is 311 x ~5 m (JR East, 2022-09-16). Bay
// positions, clearances, stairs and glazing are an interpretation.
auto DrawKosugi=[&](double StopAt,bool ReverseK,int BoardK){
    const auto Km=[&](double E){return StopAt+(ReverseK?-280.-E:E);};
    const auto Ky=[&](float y){return ReverseK?10.34f-y:y;};
    const float SignK=ReverseK?-1.f:1.f;
    constexpr double BayK=311./16.;
    for(int i=0;i<16;++i){
        const double E=15.-(i+.5)*BayK;
        const double MidK=Km(E);
        const float Xk=float(MidK-TileStartM);
        for(bool DownK:{false,true}){
            const float WidthK=DownK?5.f:5.74f;
            const float Yk=Ky((DownK?10.34f:0.f)+1.97f+WidthK*.5f);
            const float BackK=Yk+SignK*(WidthK*.5f-.12f);
            Chord(TC_Platform,MidK-BayK*.5,MidK+BayK*.5,Yk,Yk,20.,.045,0,true);
            if(DownK){
                auto& PlatformK=Slot.Instances[TC_Platform].Last();
                auto SizeK=PlatformK.GetScale3D();
                SizeK.Y*=5.f/5.74f;
                PlatformK.SetScale3D(SizeK);
            }
            // Only the live edge serves a train. Fence the disused edge
            // of the old island, screen the outside of the new platform.
            Place(TC_Viaduct,Xk,BackK,1.71f,0,float(BayK+.08),.11f,.97f);
            Place(TC_Trim,Xk,BackK,2.26f,0,float(BayK+.07),.12f,.12f);
            if(DownK)Place(TC_Glass,Xk,BackK,3.28f,0,float(BayK+.06),.08f,1.99f);
            if(!DownK){
                Chord(TC_Shelter,MidK-BayK*.5,MidK+BayK*.5,Yk,Yk,20.,.055,0,true);
            }else{
                // Translucent canopy with transverse ribs and longitudinal beams.
                Place(TC_Glass,Xk,Yk,5.48f,0,float(BayK+.05),5.24f,.14f);
                for(float SideK:{-1.f,1.f})
                    Place(TC_Render,Xk,Yk+SideK*2.48f,5.26f,0,float(BayK+.05),.18f,.32f);
                for(int n=0;n<4;++n){
                    const float DxK=float((n-1.5)*BayK/4.);
                    Place(TC_Viaduct,Xk+DxK,BackK,3.21f,0,.17f,.16f,4.05f);
                    Place(TC_Render,Xk+DxK,Yk,5.16f,0,.16f,5.22f,.27f);
                }
            }
            if(i==2 || i==8 || i==13 || (DownK && i==5)){
                // Recessed stair/escalator headhouses. Do not place a
                // generic footbridge across the running lines.
                const float AccessY=Yk+.72f*SignK;
                for(float SideK:{-1.f,1.f}){
                    Place(TC_Render,Xk,AccessY+SideK,1.75f,0,8.4f,.14f,.94f);
                    Place(TC_Trim,Xk,AccessY+SideK,2.32f,0,8.46f,.10f,.10f);
                }
                if(i==5)Place(TC_Trim,Xk,AccessY,1.4f,0,8.4f,.16f,.28f);
            }else if(i==6){
                Place(TC_Glass,Xk,Yk+.55f*SignK,2.88f,0,2.44f,2.11f,3.35f);
                Place(TC_Render,Xk,Yk+.55f*SignK,4.63f,0,2.59f,2.22f,.2f);
            }else if(i==3 || i==9 || i==14){
                Place(TC_Bench,Xk+3.f,Yk+.65f*SignK,0,ReverseK?180.f:0.f);
            }
            if(ot::game::nameboard::hasBoard(i,16)){
                if(BoardK>=0)StationPlate(Xk,Yk,BoardK,TC_SubBracket);
                else{
                    Place(TC_StationName,Xk,Yk,ot::game::nameboard::HungZ,ot::game::nameboard::AlongTrack);
                    Place(TC_SubBracket,Xk,Yk,ot::game::nameboard::HungZ,ot::game::nameboard::AlongTrack);
                }
            }
        }
    }
    // Nambu line underpass at the north end. Both roads use a single
    // local tangent rather than the yaw of successive curving tiles.
    if(!ReverseK && !Line.Branch.active()){
        for(float Dx:{48.f,52.f})for(int j=-4;j<4;++j)
            Place(TC_Track,float(Km(Dx)-TileStartM)-j*4.34f,j*24.62f,-7.42f,100.f);
    }
};
