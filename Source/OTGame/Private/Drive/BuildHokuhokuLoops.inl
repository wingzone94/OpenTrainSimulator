            for(const auto& LoopHH:ot::rail::hokuhoku::loops){
                if(LoopHH.route!=BranchLine.kind())continue;
                // Each approach and departure head is owned by exactly one
                // tile. Keep it clear of the siding and its diverging wire.
                for(double DeltaHH:{-410.,130.}){
                    const double M=LoopHH.centre+DeltaHH;
                    if(!Within(M))continue;
                    const float MastY=LoopHH.offset(M)<-2.?2.08f:-2.08f;
                    Place(TC_Signal,OffsetX(M),MastY,0,0,1.f,1.f,.73f);
                    int PreviousCallHH=0;
                    while(PreviousCallHH+1<int(Stops.size()) &&
                          Path.cumulativeM[size_t(Stops[PreviousCallHH+1].vertex)]<M)++PreviousCallHH;
                    Slot.Heads.Add(FTileSlot::FHead{Slot.Instances[TC_Signal].Last(),M,false,PreviousCallHH,DeltaHH<0.});
                }
                if(!Within(LoopHH.centre))continue;
                const float X=OffsetX(LoopHH.centre),Side=float(LoopHH.side);
                const float BoardY=Side*float(LoopHH.Separation+2.64);
                Place(TC_Render,X,BoardY,3.5f,0.f,5.36f,.09f,.78f);
                Sign(X,FString(UTF8_TO_TCHAR(LoopHH.board())),Side);
                const auto BoardP=Line.at(LoopHH.centre).lateral(BoardY-Side*.08)-TileOrigin;
                Slot.Signs[SignsUsed-1]->SetRelativeLocation(FVector(
                    float(BoardP.x)*100.f,float(BoardP.y)*100.f,350.f+100.f*float(Line.height(LoopHH.centre))));
            }
