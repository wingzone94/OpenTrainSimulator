            const int HPIndex=int(v);
            const auto HPLayout=ot::rail::hokuriku::layout(HPIndex);
            const float HPHead=float(Rel),HPLeft=float(HPLayout.left()),HPRight=float(HPLayout.outer());
            const bool HPLarge=HPIndex==0 || HPIndex==12;
            const int Bays=ot::rail::hokuriku::sections(HPIndex);
            const int RoofBays=HPLarge?Bays-1:HPLayout.roads>2?6:HPIndex==6?3:2;
            for(int isle=0;isle<HPLayout.platforms;++isle){
                const float Y=float(HPLayout.slabs[isle]);
                const bool Outside=Y<0 || Y>HPLayout.tracks[HPLayout.roads-1];
                // Shikibu's directional platforms are offset along the line.
                const float Offset=HPIndex==6 && isle?63.f:0.f;
                for(int j=0;j<Bays;++j){
                    const float X=HPHead+10.f-20.f*j+Offset;
                    const double A=TileStartM+X-10.;
                    const bool Covered=j>=1 && j<=RoofBays;
                    Chord(TC_Platform,A,A+20.,Y,Y,20.,.119,0.f,true);
                    if(Covered){
                        Chord(TC_Shelter,A,A+20.,Y,Y,20.,.12,0.f,true);
                        if(j%4==2)Place(TC_Bench,X-4.24f,Y+.41f);
                    }
                    if(Outside){
                        const float Back=Y+(Y<0?-2.96f:2.96f);
                        Place(TC_Viaduct,X,Back,1.87f,0,20.13f,.102f,1.18f);
                        Place(TC_Viaduct,X,Back,2.49f,0,20.13f,.142f,.097f);
                    }
                    namespace Boards=ot::game::nameboard;
                    if(!Boards::hasBoard(j,Bays))continue;
                    int Faces=0;
                    for(int idx=0;idx<HPLayout.roads;++idx){
                        const float Towards=float(HPLayout.tracks[idx])-Y;
                        if(FMath::Abs(Towards)<=4.86f)Faces+=Towards>0.f?1:-1;
                    }
                    StationPlate(X,Y+Boards::spot(Faces,Covered).across,HPIndex,
                        Covered?TC_SubBracket:TC_SubStanding);
                }
            }
            const bool StopsHere=std::any_of(Sim.service().calls.begin(),Sim.service().calls.end(),
                [&](const auto& c){return c.nodeId==Id;});
            if(StopsHere)Place(TC_Target,HPHead+1.64f,HPLayout.right?1.912f:-1.912f);
            if(HPLarge){
                // The platforms, tracks and outer hall all follow local curvature.
                for(int j=0;j<Bays;++j){
                    const float X=HPHead+10.f-20.f*j,Mid=.5f*(HPLeft+HPRight);
                    const float Width=HPRight-HPLeft+3.14f;
                    if(HPIndex==12){
                        Place(TC_Viaduct,X,Mid,10.97f,0,20.88f,Width,.426f);
                        Place(TC_Viaduct,X,Mid,10.59f,0,.438f,Width,.58f);
                        for(float side:{-1.f,1.f}){
                            const float Y=Mid+side*(.5f*Width-.12f);
                            Place(TC_Viaduct,X,Y,5.14f,0,.54f,.556f,10.25f);
                            Place(TC_Viaduct,X,Y,2.278f,0,20.61f,.327f,4.32f);
                            Place(TC_Viaduct,X,Y,8.775f,0,20.61f,.199f,3.95f);
                        }
                    }
                    if(j==5){
                        Place(TC_Viaduct,X,Mid,8.38f,0,8.47f,Width+.67f,.55f);
                        Place(TC_Viaduct,X,Mid,11.92f,0,9.1f,Width+.85f,.288f);
                        for(float Side:{-1.f,1.f})
                            Place(TC_Viaduct,X+Side*4.f,Mid,8.93f,0,.22f,Width+.16f,1.23f);
                    }
                }
            }else if(HPLayout.platforms==2 && HPIndex!=6){
                const float Mid=float(HPLayout.slabs[0]+HPLayout.slabs[1])*.5f;
                Place(TC_Bridge,HPHead-74.f,Mid,0,0,1.f,float(HPLayout.slabs[1]-HPLayout.slabs[0])/15.88f,1.f);
            }
