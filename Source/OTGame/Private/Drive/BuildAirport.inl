        // JR side of the airport branch. The distance zero is the existing
        // terminal board. Terminal 2 remains a pass point in the current timetable.
        // A separate end wall closes off the far side of this single platform.
        const auto& Sites=Line.Gates;
        for(int n=0;n<40;++n) {
            const double A=TileStartM+n*12.5,B=A+12.5,C=A+6.25;
            const float X=float(A-TileStartM);
            if(A>=Sites.airport.mark+50.)break;
            const auto H=Sites.airportHall(C),Last=Sites.airportHall(C-12.5);
            if(H.kind!=Last.kind || A==Sites.airport.mark-2000.)Place(TC_SubGate,X,0);
            if(A==Sites.airport.mark+37.5) {
                Place(TC_SubEnd,X+12.f,2.f);
                Place(TC_SubEnd,X+12.f,10.37f);
            }
            Chord(TC_SubSlab,A,C,0,0,6.25,.062);
            Chord(TC_SubSlab,C,B,0,0,6.25,.062);
            if(!H.kind) {
                Chord(TC_SubTube,A,B,0,0,12.5,.216);
                if(n==14)Place(TC_Signal,X,-1.96f);
                continue;
            }
            Chord(TC_SubHall,A,B,0,0,12.5,.235);
            if(H.kind==ot::rail::GateSite::RopeIsland) {
                Chord(TC_SubSlab,A,C,11.6,11.6,6.25,.062);
                Chord(TC_SubSlab,C,B,11.6,11.6,6.25,.062);
                if(A==H.mark) {
                    Place(TC_Target,X+1.64f,-1.92f);
                    Place(TC_WayStop,X+15.f,0);
                    Place(TC_WayStop,X+15.f,11.6f);
                }
            } else {
                // Wall along the back of the JR platform. No invented
                // second JR stopping track or duplicate bank of ropes.
                Place(TC_SubEnd,X+5.675f,9.92f,0,-90.f,1.f,1.025f,1.f);
            }
            if(C<H.mark-302. || C>=H.mark+25.)continue;
            Chord(TC_SubIsland,A,B,5.8,5.8,12.5,.072);
            const int Phase=int(std::floor((C-H.mark+305.)/12.5));
            if(Phase==6 || Phase==18)Place(TC_SubStair,X+3.84f,5.8f);
            if(Phase%3==1) {
                StationPlate(X+6.25f,3.63f,ot::game::stationIndex(H.kind==ot::rail::GateSite::RopeIsland?"成田空港":"空港第２ビル"),TC_SubCeiling);
                if(H.kind==ot::rail::GateSite::RopeIsland)StationPlate(X+6.25f,7.97f,ot::game::stationIndex(H.kind==ot::rail::GateSite::RopeIsland?"成田空港":"空港第２ビル"),TC_SubCeiling);
            }
            if(Phase%5==3)Place(TC_Bench,X+4.96f,6.78f,0,180);
        }
