    // Every tile draws its own share of the bridge; the tile with the middle
    // of the stream owns the water and the levees.
    if(Stream){
        const double Mid=Stream->centre;
        const float Pair=10.5f+float(Line.Gates.widening(Mid));
        Place(TC_Ground,250.f,0.f,-11.54f,0,538.f,980.f,1.f);
        for(int b=0;b<40;++b){
            const float X=b*12.5f+6.25f;
            if(TileStartM+X>Stream->from()+8. && TileStartM+X<Stream->to()-8.)continue;
            Place(TC_Ground,X,0.f,-.748f,0,13.2f,720.f,1.f);
        }
        if(Stream->truss && Mid>=TileStartM && Mid<TileStartM+500.){
            const float X=float(Mid-TileStartM);
            Place(TC_TamaWater,X,2.f,-8.60f);
            Place(TC_TamaShore,X,2.f);
            Place(TC_TamaShore,X,2.f,0,180,1.f);
        }
        if(Stream->truss)for(int j=0;j<=Span::sections;++j){
            const double A=Mid-Span::center+Span::at(j);
            if(A<TileStartM || A>=TileStartM+500.)continue;
            for(double Y:{0.,double(Pair)}){
                if(j==Span::sections){Place(TC_TamaPier,float(A-TileStartM),float(Y));continue;}
                Chord(TC_TamaBed,A,A+Span::deck,Y,Y,Span::deck,.022);
                if(Span::girder(j))Chord(TC_TamaGirder,A,A+Span::deck,Y,Y,Span::deck,.042);
                if(Span::truss(j))Chord(TC_TamaTruss,A,A+25.,Y,Y,25.,.11);
                if(Span::support(j))Place(TC_TamaPier,float(A-TileStartM),float(Y));
            }
        }else{
            using Twin=ot::rail::SobuRiver;
            // Chainage runs backwards on the trains from Chiba, but both
            // rivers keep their order as seen from Kinshicho.
            const double Way=Line.down?-1.:1.;
            const auto Within=[&](double M){return M>=TileStartM && M<TileStartM+500.;};
            const auto Water=[&](double From,double To){
                const double M=Mid+Way*(From+To)*.5;
                if(Within(M))Place(TC_TamaWater,float(M-TileStartM),2.f,-8.6f,0,float(To-From+5.)/52.f);
            };
            // The levee mesh starts 24 m from its origin at the water's edge.
            const auto Levee=[&](double Edge,double Side,float Scale){
                const double M=Mid+Way*(Edge-Side*24.*Scale);
                if(Within(M))Place(TC_TamaShore,float(M-TileStartM),2.f,0.f,Way*Side>0.?0.f:180.f,Scale);
            };
            Water(Twin::AraFrom,Twin::AraTo);
            Water(Twin::NakaFrom,Twin::NakaTo);
            Levee(Twin::AraFrom,-1.,.45f);Levee(Twin::AraTo,1.,.305f);
            Levee(Twin::NakaFrom,-1.,.305f);Levee(Twin::NakaTo,1.,.30f);
            // The Central Circular Route runs along the levee, above the wires.
            const double Ring=Mid+Way*Twin::Levee;
            if(Within(Ring))for(int j=-9;j<=8;++j){
                const float X=float(Ring-TileStartM),Y=j*25.f+11.f;
                Place(TC_TokyoDeck,X,Y,9.f,90.f);
                if(j!=0 && j!=-1)Place(TC_TokyoPier,X,Y,9.f,90.f);
            }
            for(int b=0;b<40;++b){
                const float X=b*12.5f+6.25f;
                const double M=TileStartM+X,Off=Way*(M-Mid);
                if(Off<Twin::DeckFrom || Off>Twin::DeckTo)continue;
                const float L=-3.4f,R=18.f+float(Line.Gates.widening(M));
                Place(TC_Viaduct,X,(L+R)*.5f,-.86f,0,12.9f,R-L,1.18f);
                for(float Side:{L,R}){
                    Place(TC_Viaduct,X,Side,.12f,0,12.9f,.24f,1.1f);
                    Place(TC_Viaduct,X,Side,-1.3f,0,12.9f,.5f,2.2f);
                }
                if(b%2)Place(TC_Viaduct,X,(L+R)*.5f,-6.1f,0,1.7f,(R-L)*.86f,9.6f);
            }
        }
    }
