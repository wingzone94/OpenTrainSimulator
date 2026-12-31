        // Tokyo 1/2 are above the level of 3-6. Keep the lower tracks
        // running south beyond the terminal stops, even on the through run.
        if(TokyoJC.active)for(int BayJC=0;BayJC<40;++BayJC){
            const double A=TileStartM+12.5*BayJC,B=A+12.5,M=(A+B)*.5;
            if(!TokyoJC.separate(M))continue;
            const bool East=!TokyoJC.inbound;
            const double SignJC=East?1.:-1.;
            const auto Lower=[&](double m,int road){return BranchLine.neighbour(m,East,road);};
            const auto LowerChord=[&](int channel,double a,double b,int road,double length,double overlap){
                Chord(channel,a,b,Lower(a,road),Lower(b,road),length,overlap,
                    -float(TokyoJC.lift(a)),false,false,1.f,TokyoJC.lift(a)-TokyoJC.lift(b));
            };
            for(int k=0;k<4;++k){
                LowerChord(TC_WayTrack,A,M,k,6.25,.058);
                LowerChord(TC_WayTrack,M,B,k,6.25,.058);
                LowerChord(TC_WayWire,A,B,k,12.5,.025);
            }
            // Independent chords prevent an upper ballast sheet spanning
            // the lower tracks, or a lower deck inheriting the upper grade.
            for(bool Above:{false,true}){
                if(Above && TokyoJC.along(M)<-272.)continue;
                const auto Mid=[&](double m){return Above?.5*BranchLine.opposite(m):.5*(Lower(m,0)+Lower(m,3));};
                const auto Drop=[&](double m){return Above?0.:TokyoJC.lift(m);};
                const double Spread=Above?BranchLine.opposite(M):std::abs(Lower(M,3)-Lower(M,0));
                const float Rim=2.f+float(TokyoJC.fraction(M));
                const float Width=float(Spread)+2.f*Rim;
                const auto Beam=[&](int channel,float y,float z,float width,float thick){
                    Chord(channel,A,B,Mid(A)+y,Mid(B)+y,1.,.43,z-float(Drop(A)),true,false,thick,Drop(A)-Drop(B));
                    auto& item=Slot.Instances[channel].Last();
                    item.SetScale3D(FVector(item.GetScale3D().X,width,thick));
                };
                Beam(TC_Viaduct,0,-.74f,Width+.36f,1.28f);
                Beam(TC_Gravel,0,-.112f,Width,.1f);
                for(float face:{-1.f,1.f}){
                    const bool Inside=face==(Above?SignJC:-SignJC);
                    if(Inside && Rim<2.6f)continue;
                    const float edge=face*(Width*.5f-.06f);
                    Beam(TC_Viaduct,edge,.38f,.23f,1.f);
                    if(Above && TokyoJC.along(M)<45.)Beam(TC_Glass,edge,1.65f,.12f,1.54f);
                }
                if(BayJC%2==1){
                    const float depth=float(7.6+TokyoJC.lift(M)-Drop(M));
                    Place(TC_TokyoPier,OffsetX(M),float(Mid(M)),-float(Drop(M))-.16f,0,1.f,Width/12.f,.87f*depth/7.6f);
                }
                if(BayJC%4==1){
                    const float stretch=(Width-.34f)/10.652f;
                    Place(TC_Gantry,OffsetX(M),float(Mid(M))-(5.326f-3.326f)*stretch,-float(Drop(M)),0,1.f,stretch,1.f);
                }
            }
        }
