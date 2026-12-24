        // Each physical platform is owned by the stop's tile. Its running
        // rails, overhead supply and bridge deck are split across 500 m tiles.
        const int StationSO=Line.fromEbina()?17-int(v):int(v);
        const auto LayoutSO=Line.stationPlan(StationSO);
        const auto& PatternSO=ot::rail::sagami::Patterns[StationSO];
        const float DatumSO=float(Rel);
        const float BoardAngleSO=Line.fromEbina()?180.f:0.f;
        const bool TerminusSO=StationSO==0 || StationSO==17;
        const bool EndSO=v+1==Path.vertexNodeIds.size();
        const float EndXSO=DatumSO+(TerminusSO?9.f:10.f);
        const float LeftSO=float(LayoutSO.left()),RightSO=float(LayoutSO.outer());
        const float MidSO=(LeftSO+RightSO)*.5f;
        const float WidthSO=RightSO-LeftSO;
        for(int PlatformSO=0;PlatformSO<LayoutSO.platforms;++PlatformSO){
            const float YSO=float(LayoutSO.slabs[PlatformSO]);
            const bool OutsideSO=LayoutSO.slabs[PlatformSO]<LayoutSO.tracks[0] ||
                LayoutSO.slabs[PlatformSO]>LayoutSO.tracks[LayoutSO.roads-1];
            for(int j=0;j<11;++j){
                const float X=EndXSO-10-20*j;
                const double A=TileStartM+X-10;
                const int Bay=Line.fromEbina()?j:10-j;
                const bool Shelter=Bay>=PatternSO.canopyStart && Bay<PatternSO.canopyEnd;
                Chord(TC_Platform,A,A+20,YSO,YSO,20.,.13,0.f,true);
                if(Shelter) {
                    Chord(TC_Shelter,A,A+20,YSO,YSO,20.,.12,0.f,true);
                    if((j==2 || j==8) && StationSO!=0)Place(TC_Bench,X-3.7f,YSO+.46f,0,0);
                }
                if(OutsideSO && !TerminusSO){
                    const float Back=YSO+(PlatformSO?2.99f:-2.99f);
                    Place(TC_Viaduct,X,Back,2.07f,0,20.04f,.104f,1.37f);
                }
                // The footbridge or concourse occupies one whole bay.
                const int StairsSO=!TerminusSO && PatternSO.level==ot::rail::sagami::Level::Surface?3+(StationSO*7)%5:-1;
                namespace Boards=ot::game::nameboard;
                if(Boards::hasBoard(j,11,StairsSO)){
                    int Faces=0;
                    for(int FaceSO=0;FaceSO<LayoutSO.roads;++FaceSO) {
                        const float Toward=float(LayoutSO.tracks[FaceSO])-YSO;
                        if(FMath::Abs(Toward)<=5.81f)Faces+=Toward>0.f?1:-1;
                    }
                    StationPlate(X+Boards::along(j,Shelter),YSO+Boards::spot(Faces,Shelter).across,StationSO,
                        Shelter?TC_SubBracket:TC_SubStanding,BoardAngleSO);
                }
            }
        }
        if(TerminusSO){
            const float Limit=DatumSO+(EndSO?6.f:-206.f);
            for(int r=0;r<LayoutSO.roads;++r)Place(TC_WayStop,Limit,float(LayoutSO.tracks[r]),0,EndSO?180.f:0.f);
            const float Gate=Limit+(EndSO?9.f:-9.f);
            Place(TC_Viaduct,Gate,MidSO,.61f,0,14.f,WidthSO,1.51f);
            Place(TC_Viaduct,Gate,MidSO,7.88f,0,15.f,WidthSO+.54f,.61f);
            for(int r=0;r<LayoutSO.platforms;++r)
                Place(TC_Viaduct,Gate,float(LayoutSO.slabs[r]),4.44f,0,.68f,.7f,6.9f);
            if(StationSO==0)for(int j=0;j<11;++j){
                const float X=EndXSO-10-20*j;
                Place(TC_Viaduct,X,MidSO,8.37f,0,20.05f,WidthSO+.74f,.78f);
                for(float Edge:{LeftSO,RightSO}){
                    Place(TC_Viaduct,X,Edge,4.32f,0,.75f,.88f,8.73f);
                    Place(TC_Viaduct,X,Edge,2.44f,0,20.05f,.29f,3.22f);
                }
            }
        }else if(PatternSO.level==ot::rail::sagami::Level::Surface) {
            const float X=EndXSO-70.f-20.f*((StationSO*7)%5);
            if(LayoutSO.platforms==2){
                Place(TC_Bridge,X,MidSO,0,0,1.f,float(LayoutSO.slabs[1]-LayoutSO.slabs[0])/15.88f,1.f);
            }else{
                Place(TC_Viaduct,X,MidSO,7.36f,0,7.1f,WidthSO+9.2f,.8f);
                Place(TC_Viaduct,X,MidSO,9.77f,0,7.3f,WidthSO+9.38f,.54f);
                for(float Edge:{LeftSO-2.5f,MidSO,RightSO+2.5f})
                    Place(TC_Viaduct,X,Edge,4.73f,0,1.32f,.97f,9.55f);
            }
        }
        const float OpenSide=LayoutSO.right?1.f:-1.f;
        Place(TC_Target,DatumSO+1.64f,OpenSide*1.894f);
