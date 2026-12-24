        // Rapid services have no call, braking target or score event here.
        // Both local tracks, including the AI train pose, follow LocalRoads.
        for(int Local=0;Local<Line.Locals.count;++Local){
            const auto& SiteLocal=Line.Locals.stations[Local];
            const double LocalM=SiteLocal.centre;
            if(SiteLocal.middle()){
                auto Middle=[&](double Along){
                    const double t=SiteLocal.opening(Along);
                    return Along<LocalM?10.5+9.68*t:14.5+5.68*t;
                };
                for(int j=0;j<80;++j){
                    const double A=TileStartM+6.25*j;
                    const double B=A+6.25;
                    if(A>LocalM+356. || B<LocalM-356.)continue;
                    Chord(TC_WayTrack,A,B,Middle(A),Middle(B),6.25,.05);
                    if(!(j%2))Chord(TC_WayWire,A,A+12.5,Middle(A),Middle(A+12.5),12.5,.025);
                }
            }
            if(LocalM<TileStartM || LocalM>=TileStartM+500.)continue;
            const float LocalX=float(LocalM-TileStartM);
            if(Slot.LocalPanel)Slot.LocalPanel->SetScalarParameterValue(TEXT("StationIndex"),float(ot::rail::Board_lc[SiteLocal.station]));
            for(int Isle=0;Isle<(SiteLocal.middle()?2:1);++Isle){
                const float Y=15.34f+9.68f*Isle;
                for(int j=0;j<11;++j){
                    const double A=LocalM-110.+20.*j;
                    Chord(TC_Platform,A,A+20.,Y,Y,20.,.10,0,true);
                    const bool Roof=j>=SiteLocal.station%3 && j<=(SiteLocal.station==2?8:10);
                    if(Roof)Chord(TC_Shelter,A,A+20.,Y,Y,20.,.11,0,true);
                    const float X=float(A+10.-TileStartM);
                    if(Roof && (j==3 || j==7))Place(TC_Bench,X,Y+.63f,0,Isle?180.f:0.f);
                    if(j==1 || j==4 || j==8){
                        const float Z=Roof?3.72f:2.415f;
                        for(int Side:{-1,1}){
                            const float SideY=Y+Side*1.42f;
                            const float Yaw=Side>0?90.f:270.f;
                            Place(TC_LocalName,X,SideY,Z,Yaw);
                            Place(Roof?TC_SubBracket:TC_SubStanding,X,SideY,Z,Yaw);
                        }
                    }
                }
            }
            if(SiteLocal.station==3){ // Nishichiba, lower concourse
                for(int j=0;j<11;++j)Place(TC_Viaduct,LocalX-100.f+20.f*j,15.34f,-.67f,0,20.1f,14.87f,1.13f);
                Place(TC_Viaduct,LocalX+4.f,24.f,2.35f,0,16.4f,3.2f,4.8f);
            }else{
                const float CrossX=LocalX+(SiteLocal.station==0?41.f:SiteLocal.station==1?-18.f:-44.f);
                const float CrossWidth=SiteLocal.middle()?35.4f:25.8f;
                const float Mid=CrossWidth*.5f+6.7f;
                Place(TC_Viaduct,CrossX,Mid,7.35f,0,8.2f,CrossWidth,.74f);
                Place(TC_Viaduct,CrossX,Mid,10.37f,0,9.f,CrossWidth+.52f,.54f);
                for(int Side:{-1,1})Place(TC_Viaduct,CrossX+Side*3.92f,Mid,8.24f,0,.25f,CrossWidth,1.45f);
                for(float Y:{7.25f,15.34f,CrossWidth+6.12f})Place(TC_Viaduct,CrossX,Y,3.6f,0,1.16f,1.11f,7.6f);
            }
        }
