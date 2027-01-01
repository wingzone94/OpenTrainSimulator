// Shared by the rolling stock hall, player and traffic. OTD3 remains a
// transient upload format. No loose files or editor module are required.
#include "RegionalBody.h"
#include <string>

namespace {
int RegionalTrainIndex(const FString& Id){
    if(!Id.StartsWith(TEXT("RSO_B3HK")) && !Id.StartsWith(TEXT("RSO_B3OT")) &&
       !Id.StartsWith(TEXT("RSO_B3KB")) && !Id.StartsWith(TEXT("RSO_B3HR")))return -1;
    namespace ex=ot::game::expansion;
    namespace art=ot::game::regional;
    const std::string key(TCHAR_TO_UTF8(*Id));
    const auto end=key.find('_',6);
    if(end==std::string::npos)return -1;
    const auto mesh=std::string_view(key).substr(6,end-6);
    if(art::identify(mesh)==art::Model::None)return -1;
    for(int i=0;i<ex::StockCount;++i)if(mesh==ex::Drivers[i].mesh)return i;
    return -1;
}
UStaticMesh* RegionalPiece(int index,const FString& Id){
    namespace art=ot::game::regional;
    static TMap<FString,TWeakObjectPtr<UStaticMesh>> Cache;
    if(const auto* Found=Cache.Find(Id))if(Found->IsValid())return Found->Get();
    const auto kind=art::identify(ot::game::expansion::Drivers[index].mesh);
    const std::string key(TCHAR_TO_UTF8(*Id));
    auto role=std::string_view(key).substr(key.find('_',6)+1);
    const bool twilight=kind==art::Model::Sleeper81 && role.substr(0,8)=="Twilight";
    const bool kame=kind==art::Model::Diesel120 && role.substr(0,8)=="Kameyama";
    if(twilight || kame)role.remove_prefix(8);
    const auto scheme=twilight?art::PaintScheme::Twilight:kame?art::PaintScheme::Kameyama:art::PaintScheme::Standard;
    if(role=="Desk"){
        // Use a cooked instrument board with matching driver datums.
        const TCHAR* desk=art::express(kind)?TEXT("C383"):art::diesel(kind)?TEXT("D11"):
            art::limited(kind)?TEXT("L183"):art::jnr(kind)?TEXT("N115"):
            kind==art::Model::Sleeper81?TEXT("F63"):kind==art::Model::Kasuga75?TEXT("G313"):TEXT("B127");
        return FOTFleet::Load(FString::Printf(TEXT("RSO_B3%s_Desk"),desk));
    }
    const bool cab=role=="End" || role=="Rear" || role=="EndPan" || role=="RearPan";
    if(!cab && role!="Leaf" && role!="Fold" && role!="Mid" && role!="Pan" &&
       role!="Idle" && role!="IdleBack")return nullptr;
    art::Car car(kind,ot::game::BranchGeometry[index][(kind==art::Model::Sleeper81?role=="End":cab)?0:1],scheme);
    car.build(role);
    const auto raw=car.bytes();
    if(raw.empty() || raw.size()>10000000u)return nullptr;
    TArray<uint8> bytes;
    bytes.Append(raw.data(),int32(raw.size()));
    UStaticMesh* mesh=BuildRuntimeTrainMesh(bytes,true);
    if(mesh)Cache.Add(Id,mesh);
    return mesh;
}
}
