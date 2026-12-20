// The three 521 liveries share the same motor car, trailer and door datums.
if(StyleHP>=0 && StyleHP<3){
    const int Band=StyleHP==1?3:StyleHP==0?7:9;
    const auto& G=ot::game::HFGeometry;
    for(int car=0;car<HapiCars;++car){
        const FTransform Chord=PoseHP(TrainM+(car+.5)*G.pitch);
        const bool TowardUs=(car%2)==0;
        const FTransform Body=FTransform(FRotator(0,TowardUs?180:0,0),FVector::ZeroVector)*Chord;
        PlaceHP(TowardUs?1:0,Body);
        PlaceHP(Band,Body);
        if(!car || car==HapiCars-1)PlaceHP(11,Body);
        if(!car)PlaceHP(5,Body);
        if(car==HapiCars-1)PlaceHP(6,Body);
        for(int k=0;k<G.portals;++k)for(int side:{-1,1})for(int half:{-1,1}){
            const float X=ot::game::leafCenter(G,k,half,0);
            const FTransform Leaf=FTransform(FRotator(0,side>0?180.f:0.f,0),FVector(X*100,144*side,0))*Body;
            PlaceHP(2,Leaf);
            PlaceHP(Band+1,Leaf);
        }
    }
}
