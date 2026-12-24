        // Partition by tile AND portal, including the first/last fractional
        // section. This keeps the visible mouth, light ramp and HUD in sync.
        Line.regionalBores([&](const ot::rail::RegionBore& Bore){
            if(!Bore.overlaps(TileStartM,TileStartM+500.))return;
            auto Mouth=[&](double M,bool Outward) {
                const float LocalX=float(M-TileStartM);
                if(Bore.island) {
                    for(float RoadY:{0.f,11.6f})Place(TC_SubGate,LocalX,RoadY,0.f,Outward?180.f:0.f);
                } else Place(TC_Portal,LocalX,2.f,0.f,Outward?180.f:0.f);
                if(ot::rail::ground::gorge(Line.Branch,M+(Outward?6.:-6.)))return;
                for(int SlopeSide:{-1,1})for(int n=0;n<3;++n){
                    const float Distance=float(Bore.island?34:29)+21.f*n;
                    Place(TC_Hill,LocalX+(Outward?-1.f:1.f)*(39.f+22.f*n),
                        (Bore.island?5.8f:2.f)+SlopeSide*Distance,-2.6f,SlopeSide<0?180.f:0.f,1.1f,.67f,1.31f);
                }
            };
            if(Bore.start>=TileStartM)Mouth(Bore.start,false);
            if(Bore.end<=TileStartM+500.)Mouth(Bore.end,true);
            for(int j=0;j<40;++j){
                const double A=std::max(Bore.start,TileStartM+j*12.5);
                const double B=std::min(Bore.end,TileStartM+(j+1)*12.5);
                if(B-A<.01)continue;
                if(!Bore.island){
                    Chord(TC_Bore,A,B,2.,2.,25.,.108);
                    continue;
                }
                const double C=(A+B)*.5,StopAt=Line.yamatoM();
                if(!Line.yamatoHall(C)){
                    for(double RoadY:{0.,11.6})Chord(TC_SubTube,A,B,RoadY,RoadY,12.5,.145);
                    continue;
                }
                if(A==StopAt-225. || B==StopAt+75.)
                    for(float RoadY:{0.f,11.6f})Place(TC_SubGate,float((A==StopAt-225.?A:B)-TileStartM),RoadY);
                Chord(TC_SubHall,A,B,0.,0.,12.5,.2);
                if(C<StopAt-200. || C>StopAt+12.5)continue;
                Chord(TC_SubIsland,A,B,5.8,5.8,12.5,.065);
                const int Section=int((C-StopAt+200.)/12.5);
                const float LocalX=float(C-TileStartM);
                if(Section==4 || Section==12)Place(TC_SubStair,LocalX-1.85f,4.08f);
                else if(Section%4==2)Place(TC_Bench,LocalX,6.65f,0.f,180.f);
                if(Section%3==1 || Section==16){
                    const float BoardYaw=Line.fromEbina()?180.f:0.f;
                    for(float Y:{3.564f,8.036f})StationPlate(LocalX,Y,13,TC_SubCeiling,BoardYaw);
                }
                if(A<=StopAt && StopAt<B)Place(TC_Target,float(StopAt-TileStartM+1.64),1.94f);
            }
        });
