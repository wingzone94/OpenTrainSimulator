// Usui Pass: hillsides from the edge of the formation, mixed woodland on the
// slope itself, and the brick viaduct seen from the gorge between two tunnels.
// Heights beside the line are the DEM relief of BranchGeography, capped.
const auto Ridge=[&](float Least){
    auto& Last=Slot.Instances[TC_Hill].Last();
    auto Size=Last.GetScale3D();
    Size.Z=FMath::Max(Size.Z,Least);
    Last.SetScale3D(Size);
};
const auto PassWood=[&](float X,double M,double A,double B,int Side,float Edge,float Low,float Rise,float Facing,const auto& Vary){
    const auto Tree=[&](int Salt,float Out,float Z,float Small){
        const float Size=Small+.92f*Vary(Salt)*Vary(Salt+1);
        const int Kind=int(9.99f*Vary(Salt+2));
        Place(Kind<5?TC_LeafElm:TC_LeafOak,X-12.f+24.f*Vary(Salt+3),Edge+Side*Out,Z,360.f*Vary(Salt+4),
            Size*(.86f+.3f*Vary(Salt+5)),Size*(.86f+.3f*Vary(Salt+6)),Size*(.95f+.42f*Vary(Salt+7)));
    };
    if(Rise<14.f){
        for(int n=0;n<8;++n)Tree(200+9*n,7.f+5.1f*n+4.f*Vary(300+n),Low-.08f,.66f);
        for(int n=0;n<4;++n)Place(TC_LeafBush,X-12.f+24.f*Vary(350+n),Edge+Side*(9.f+6.5f*n+3.f*Vary(354+n)),Low-.1f,360.f*Vary(358+n),
            1.4f+.9f*Vary(362+n),1.3f,1.f+.9f*Vary(366+n));
        for(int n=0;n<2;++n)Place(TC_LeafBush,X-6.f+12.f*n,Edge+Side*(5.f+2.4f*Vary(310+n)),Low-.1f,Facing+40.f*Vary(312+n),
            1.1f+.7f*Vary(314+n),1.1f,.8f+.7f*Vary(316+n));
        return;
    }
    // Come down in steps to a stream or a bridge instead of ending in a cliff.
    const auto Break=[&](double At){
        if(!BranchLine.at(At) || Line.regionalCovered(At))return false;
        const double L=BranchLine.local(At);
        return Land.wet(L) || Land.raised(L) || Land.deck(L) || ot::rail::nearestGrade(BranchLine.info->key,L)!=nullptr;
    };
    for(int n=3;n>0;--n)if(Break(M+25.*n) || Break(M-25.*n))Rise=FMath::Min(Rise,3.f+3.f*n*n);
    // Two planes: a steep cutting, then the hillside behind it.
    const auto Plane=[&](float From,float Width,float Z,float Angle){
        const double Turn=Angle*ot::rail::Rad,Thick=5.;
        const double Lateral=Edge+Side*(From+.5*Width+.5*Thick*std::sin(Turn));
        const auto U=Line.point(A,Lateral),V=Line.point(B,Lateral);
        const auto Axis=V-U,P=(U+V)*.5-TileOrigin;
        const double Climb=Line.height(B)-Line.height(A);
        const double Top=Z+.5*Width*std::tan(Turn)-.5*Thick*std::cos(Turn);
        Slot.Instances[TC_Ground].Emplace(
            FRotator(float(std::atan2(Climb,Axis.length())/ot::rail::Rad),float(Axis.degrees()),-Side*Angle),
            FVector(float(P.x),float(P.y),float(Top+.5*(Line.height(A)+Line.height(B))))*100.f,
            FVector(float(Axis.length())+5.5f,float(Width/std::cos(Turn))+.8f,float(Thick)));
    };
    constexpr float Toe=5.4f,First=21.f,Second=46.f;
    const float High1=FMath::Min(14.5f,Rise*.62f),High2=FMath::Clamp(Rise-High1,1.5f,31.f);
    const auto Slope=[](float High,float Wide){return float(std::atan2(High,Wide)/ot::rail::Rad);};
    Plane(Toe,First,Low-.15f,Slope(High1,First));
    Plane(Toe+First,Second,Low-.15f+High1,Slope(High2,Second));
    // Retaining walls appear in long runs, as at the foot of a real cutting.
    const int Run=int(PassM(M)/25.)%31;
    if(Run<(Side<0?17:9))Place(TC_Viaduct,X,Edge+Side*(Toe-.1f),Low+.9f,0,26.2f,.62f,2.4f);
    else for(int n=0;n<2;++n)Place(TC_LeafBush,X-6.2f+12.4f*n,Edge+Side*(4.9f+1.2f*Vary(320+n)),Low-.1f,Facing+50.f*Vary(322+n),
        1.3f+.7f*Vary(324+n),1.05f,.75f+.6f*Vary(326+n));
    for(int n=0;n<4;++n){
        const float Out=2.f+4.9f*n+3.6f*Vary(330+n);
        Tree(340+9*n,Toe+Out,Low-.4f+High1*Out/First,.55f);
    }
    for(int n=0;n<5;++n){
        const float Out=2.f+8.6f*n+6.f*Vary(400+n);
        Tree(410+9*n,Toe+First+Out,Low-.4f+High1+High2*Out/Second,.72f);
    }
};
// Portals facing the gorge: rocky, wooded walls down to the river, around and
// above the mouth. The usual ridge models would show their open backs here.
const auto GorgeWall=[&](double Mouth,float Inward){
    const auto Base=Line.point(Mouth)-TileOrigin;
    const float Yaw=float((Line.point(Mouth+2.,0.)-Line.point(Mouth-2.,0.)).degrees());
    const float C=FMath::Cos(FMath::DegreesToRadians(Yaw)),N=FMath::Sin(FMath::DegreesToRadians(Yaw));
    const float H=float(Line.height(Mouth));
    const auto At=[&](float U,float V,float Z){return FVector(float(Base.x)+U*C-V*N,float(Base.y)+U*N+V*C,H+Z)*100.f;};
    const auto Hash=[&](int Salt){return float((int(Mouth)*37+Salt*7919)%997)/997.f;};
    constexpr float Steep=56.f;
    const float Tan=FMath::Tan(FMath::DegreesToRadians(Steep)),Cs=FMath::Cos(FMath::DegreesToRadians(Steep)),Sn=FMath::Sin(FMath::DegreesToRadians(Steep));
    const auto Face=[&](float V,float Wide,float Bottom,float Top,int Salt){
        const float Mid=.5f*(Bottom+Top),U=2.2f+Mid/Tan;
        constexpr float Thick=9.f;
        Slot.Instances[TC_Ground].Emplace(FRotator(Inward*Steep,Yaw,0),
            At(Inward*(U+.5f*Thick*Sn),V,Mid-.5f*Thick*Cs),FVector((Top-Bottom)/Sn,Wide,Thick));
        const int Trees=int(Wide*(Top-Bottom)/34.f);
        for(int n=0;n<Trees;++n){
            const float Z=Bottom+2.f+(Top-Bottom-3.f)*Hash(Salt+5*n),Across=V+(Hash(Salt+5*n+1)-.5f)*(Wide-3.f);
            const float Size=.78f+.72f*Hash(Salt+5*n+2);
            Slot.Instances[n%4==3?TC_LeafBush:n%2?TC_LeafElm:TC_LeafOak].Emplace(FRotator(0,360.f*Hash(Salt+5*n+3),0),
                At(Inward*(2.2f+Z/Tan),Across,Z-.5f),FVector(Size,Size,Size*(n%4==3?1.7f:1.1f)));
        }
    };
    for(int Side:{-1,1})for(int n=0;n<3;++n)
        Face(2.f+Side*(8.6f+14.f+28.f*n),28.6f,-28.f,17.f+9.f*Hash(900+n+4*Side)+5.f*n,1000+300*n+(Side>0?1200:0));
    Face(2.f,17.6f,9.5f,24.f,3500);
};
Line.regionalBores([&](const ot::rail::RegionBore& Bore){
    if(Bore.end>=TileStartM && Bore.end<=TileStartM+500. && InGorge(Bore.end+6.))GorgeWall(Bore.end,-1.f);
    if(Bore.start>=TileStartM && Bore.start<=TileStartM+500. && InGorge(Bore.start-6.))GorgeWall(Bore.start,1.f);
});
// The third Usui River viaduct: four brick arches, 91 m long and 31 m high,
// right of the line. Its place follows the gap of the modelled tunnels.
for(double MarkM=std::ceil(TileStartM/25.)*25.;MarkM<TileStartM+500.;MarkM+=25.){
    if(std::abs(PassM(MarkM)-135800.)>.1)continue;
    Slot.Channels[TC_Pave]->SetMaterial(0,Materials[MatBrick]);
    const auto Middle=Line.point(MarkM,60.)-TileOrigin;
    const float Yaw=float((Line.point(MarkM+5.,0.)-Line.point(MarkM-5.,0.)).degrees())-13.f;
    const float C=FMath::Cos(FMath::DegreesToRadians(Yaw)),N=FMath::Sin(FMath::DegreesToRadians(Yaw));
    const float Bed=float(Line.height(MarkM))-27.f;
    const auto Brick=[&](float U,float Z,float Su,float Sv,float Sz,float Pitch=0.f){
        Slot.Instances[TC_Pave].Emplace(FRotator(Pitch,Yaw,0),
            FVector(float(Middle.x)+U*C,float(Middle.y)+U*N,Bed+Z)*100.f,FVector(Su,Sv,Sz));
    };
    constexpr float Clear=18.3f,Pier=3.9f,Radius=.5f*Clear,Spring=17.2f,Crown=31.f;
    const float Pitch4=Clear+Pier;
    for(int p=0;p<5;++p){
        const float U=(p-2)*Pitch4;
        const bool Abutment=p==0 || p==4;
        Brick(U+(p==0?-3.f:p==4?3.f:0.f),.5f*Crown-2.f,Abutment?Pier+6.f:Pier,5.05f,Crown+4.f);
        if(!Abutment){Brick(U,3.4f,Pier+1.1f,6.6f,10.8f);Brick(U,Spring-.2f,Pier+.7f,5.8f,.75f);}
    }
    for(int k=0;k<4;++k){
        const float U0=(k-1.5f)*Pitch4;
        constexpr int Rings=19,Cols=18;
        for(int j=0;j<Rings;++j){
            const float T=(j+.5f)*180.f/Rings,R=Radius+.42f;
            Brick(U0-R*FMath::Cos(FMath::DegreesToRadians(T)),Spring+R*FMath::Sin(FMath::DegreesToRadians(T)),
                .95f,5.5f,PI*R/Rings+.18f,-T);
        }
        for(int j=0;j<Cols;++j){
            const float Dx=(j+.5f)*Clear/Cols-Radius;
            const float Under=Spring+FMath::Sqrt(FMath::Max(0.f,Radius*Radius-Dx*Dx))+.55f;
            if(Crown-Under>.05f)Brick(U0+Dx,.5f*(Under+Crown),Clear/Cols+.03f,5.f,Crown-Under);
        }
    }
    Brick(0.f,Crown+.2f,4.f*Pitch4+13.f,6.f,.5f);
    // The stream in its bed below.
    Slot.Instances[TC_TamaWater].Emplace(FRotator(0,Yaw+90.f,0),
        FVector(float(Middle.x)+6.f*C,float(Middle.y)+6.f*N,Bed+.35f)*100.f,FVector(1.f,.10f,1.f));
}
