        // The tunnel, the platform and the driver's eye all use the same
        // right-of-way datum. Open station boxes replace the individual rings.
        const auto& Metro=Line.Metro;
        const auto Gate=[&](double A,const ot::rail::Hall* H){
            const float X=float(A-TileStartM);
            Place(TC_SubGate,X,0);
            Place(TC_SubGate,X,11.6f);
            if (H && H->wide())Place(TC_SubEnd,X,21.9f);
        };
        for(int n=0;n<40;++n) {
            const double A=TileStartM+n*12.5,B=A+12.5,C=A+6.25;
            const auto* H=Metro.hall(C);
            const auto* Prev=Metro.hall(C-12.5);
            if(H!=Prev)Gate(A,H?H:Prev);
            if(!n && A-Metro.tokyo==ot::rail::Metropolitan::entry)Gate(A,nullptr);
            if(n==39 && B-Metro.tokyo==ot::rail::Metropolitan::exit)Gate(B,nullptr);
            for(double Y:{0.,11.6,16.2,27.8}) {
                if(Y>11.6 && !(H && H->wide()))continue;
                Chord(TC_SubSlab,A,C,Y,Y,6.25,.064);
                Chord(TC_SubSlab,C,B,Y,Y,6.25,.064);
            }
            if(!H) {
                for(double Y:{0.,11.6})Chord(TC_SubTube,A,B,Y,Y,12.5,.214);
                if(n==16)Place(TC_Signal,float(A-TileStartM),Line.down?13.55f:-1.95f,0,Line.down?180.f:0.f,.89f,.89f,.87f);
                continue;
            }
            Chord(H->wide()?TC_SubTokyo:TC_SubHall,A,B,0,0,12.5,.283);
            const double Stop=Metro.tokyo+H->stop;
            if(A<=Stop && Stop<B) {
                if(Line.down) {
                    Place(TC_Target,float(Stop-TileStartM)-246.641f,9.653f,0.f,180.f);
                    Place(TC_Signal,float(Stop-TileStartM)-269.f,13.69f,0.f,180.f);
                } else {
                    Place(TC_Target,float(Stop-TileStartM)+1.641f,1.947f);
                    Place(TC_Signal,float(Stop-TileStartM)+24.f,-2.09f);
                }
            }
            if(!H->platform(C-Metro.tokyo))continue;
            const int Phase=int((C-Stop+300.)/12.5);
            for(int ii=0;ii<(H->wide()?2:1);++ii) {
                const float Axis=5.8f+16.2f*ii;
                Chord(TC_SubIsland,A,B,Axis,Axis,12.5,.074);
                if(Phase==5 || Phase==12 || Phase==20) {
                    Place(TC_SubStair,float(A-TileStartM+4.39),Axis-1.836f);
                } else if(Phase%4==2)Place(TC_Bench,float(C-TileStartM),Axis+.94f,0.f,180);
                if(Phase%2==1 || Phase==24) {
                    StationPlate(float(C-TileStartM),Axis-2.236f,H->station,TC_SubCeiling);
                    StationPlate(float(C-TileStartM),Axis+2.236f,H->station,TC_SubCeiling);
                }
            }
        }
