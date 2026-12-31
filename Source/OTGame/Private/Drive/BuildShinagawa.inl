        // Yokosuka platforms, parallel tracks and the glazed concourse at Shinagawa.
        // The platforms in use are built by the standard station pass.
        if(Id=="shinagawa" && Main){
            for(int bay=0;bay<16;++bay){
                const float X=End-10.f-20.f*bay;
                const double A=TileStartM+X-10.;
                for(float Y:{-10.f,-14.f,-24.f,-28.f,-38.f}){
                    Chord(TC_Track,A,A+20.,Y,Y,25.,.06);
                    if(!(bay%2) && (Y==-14.f || Y==-28.f))Place(TC_Gantry,X,Y);
                }
                for(float Y:{-19.f,-33.f}){
                    Chord(TC_Platform,A,A+20.,Y,Y,20.,.14,0,true);
                    if(bay && bay<15)Chord(TC_Shelter,A,A+20.,Y,Y,20.,.11,0,true);
                }
                if(!Line.down){
                    Chord(TC_Platform,A,A+20.,7.25,7.25,20.,.16,0,true);
                    auto& Edge=Slot.Instances[TC_Platform].Last();
                    const auto Scale=Edge.GetScale3D();
                    Edge.SetScale3D(FVector(Scale.X,.497f,Scale.Z));
                    if(bay && bay<15)Place(TC_Shelter,X,7.25f,0,0,1,.49f,1);
                }
            }
            for(int bay:{5,6,7,8}){
                const float X=End-10.f-20.f*bay;
                for(float Y:{-33.f,-19.f,-5.8f,7.25f,19.f})
                    Place(TC_Viaduct,X,Y,4.75f,0,1.12f,.85f,9.5f);
                Place(TC_Viaduct,X,-10.f,9.58f,0,20.45f,72.f,.85f);
                Place(TC_Sheet,X,-10.f,15.52f,0,20.6f,73.f,.48f);
                for(float Y:{-45.f,25.f})Place(TC_Glass,X,Y,12.66f,0,20.4f,.24f,5.4f);
                if(bay==5 || bay==8){
                    const float Face=X+(bay==5?9.9f:-9.9f);
                    Place(TC_Glass,Face,-10.f,12.66f,0,.23f,70.f,5.4f);
                    for(int j=-11;j<=11;++j)Place(TC_Sheet,Face,-10.f+j*3.f,12.66f,0,.56f,.18f,5.5f);
                }
            }
            for(int j=0;j<5;++j){
                Place(j%2?TC_TownOffice10:TC_TownOffice22,End-70.f*j,64.f+9.f*(j%2),0,0,1.3f,1.1f,1.05f);
                Place(TC_TownOffice6,End-70.f*j,-72.f,0,0,1.4f,1.2f,1.35f);
            }
        }
