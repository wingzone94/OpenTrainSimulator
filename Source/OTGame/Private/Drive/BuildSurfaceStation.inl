            // The same islands are visible for both directions, including
            // passing trains. Only the stopping target depends on the cab.
            const auto& Layout=*SurfaceStop;
            const double HallM=Layout.mark-140.;
            float LeftY=0.f,RightY=0.f;
            for(int Isle=0;Isle<Layout.islands();++Isle){
                const float Y=float(Layout.slab(Isle));
                LeftY=FMath::Min(LeftY,Y-6.9f);
                RightY=FMath::Max(RightY,Y+6.9f);
                const int Panels=Layout.panels(Isle);
                for(int Bay=0;Bay<Panels;++Bay){
                    const double A=HallM+20.*Bay-10.*Panels;
                    const float X=float(A+10.-TileStartM);
                    Chord(TC_Platform,A,A+20.,Y,Y,20.,.12,0,true);
                    const bool Covered=Bay>0 && Bay+1<Panels;
                    if(Covered){
                        Chord(TC_Shelter,A,A+20.,Y,Y,20.,.09,0,true);
                        if(Bay%4==1 && std::abs(A+10.-HallM)>17.f)Place(TC_Bench,X,Y+.45f);
                    }
                    if(ot::game::nameboard::hasBoard(Bay,Panels))
                        StationPlate(X,Y,StationIndex,Covered?TC_SubBracket:TC_SubStanding);
                }
                Place(TC_Viaduct,float(HallM-TileStartM),Y,3.74f,0,7.2f,1.9f,7.48f);
            }
            const float HallX=float(HallM-TileStartM),MidY=(LeftY+RightY)*.5f;
            const float Width=RightY-LeftY;
            Place(TC_Viaduct,HallX,MidY,7.72f,0,9.4f,Width,.53f);
            Place(TC_Viaduct,HallX,MidY,10.8f,0,10.2f,Width+.72f,.4f);
            for(float Edge:{-4.55f,4.55f})Place(TC_Viaduct,HallX+Edge,MidY,9.35f,0,.22f,Width,2.9f);
            if(!Layout.inheritedName){
                const float StopX=float(Rel)+(Line.down?-246.64f:1.64f);
                const float Axis=Line.down?float(Line.opposite(Layout.mark-245.)):0.f;
                const float TargetY=Axis+(Layout.activeSlab(Line.down)>Axis?1.894f:-1.894f);
                Place(TC_Target,StopX,TargetY,0.f,Line.down?180.f:0.f);
            }
