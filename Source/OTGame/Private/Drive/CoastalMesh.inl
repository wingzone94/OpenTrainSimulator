// Eight self-contained OTD3 sets. Signs are opaque and must not receive the
// branch glass override. Desks are shared with their existing series.
namespace {
struct FCoastalSet { const char* Key; const TCHAR* Desk; };
constexpr FCoastalSet CoastalSets[]={
    {"K103",TEXT("B103")},{"K201",TEXT("C201")},{"K205",TEXT("Y205")},{"K209",TEXT("S2095")},
    {"U205",TEXT("Y205")},{"U209",TEXT("S2095")},{"U231",TEXT("S231")},{"W201",TEXT("C201")}
};
bool CoastalFamily(const char* Key){
    for(const auto& Set:CoastalSets)if(std::string_view(Set.Key)==Key)return true;
    return false;
}
const FCoastalSet* CoastalSet(const FString& Id){
    if(!Id.StartsWith(TEXT("RSO_B3")) || Id.Len()<12 || Id[10]!='_')return nullptr;
    for(const auto& Set:CoastalSets)if(Id.Mid(6,4)==UTF8_TO_TCHAR(Set.Key))return &Set;
    return nullptr;
}
UStaticMesh* CoastalPiece(const FString& Id,bool Board){
    static TMap<FString,TWeakObjectPtr<UStaticMesh>> Cache;
    if(const auto* Hit=Cache.Find(Id))if(Hit->IsValid())return Hit->Get();
    const FString Key=Id.Mid(6);
    if(Key.IsEmpty() || Key.Contains(TEXT("..")) || Key.Contains(TEXT("/")) || Key.Contains(TEXT("\\")))return nullptr;
    const FString File=FPaths::Combine(FPaths::ProjectDir(),TEXT("Data/Coastal"),Key+TEXT(".otm"));
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*File))return nullptr;
    auto* Body=BuildRuntimeTrainMesh(Bytes,!Board);
    if(Body)Cache.Add(Id,Body);
    return Body;
}
const TCHAR* CoastalTarget(ot::game::expansion::Route Line){
    using R=ot::game::expansion::Route;
    switch(Line){
    case R::PilotZ4:return TEXT("Soga");
    case R::PilotZ5:case R::PilotZ9:return TEXT("Tokyo");
    case R::PilotZ6:return TEXT("Nishi");
    case R::PilotZ7:case R::PilotZ8:case R::PilotZD:return TEXT("Fuchu");
    case R::PilotZA:return TEXT("Omiya");
    case R::PilotZB:return TEXT("Hachioji");
    case R::PilotZC:return TEXT("Makuhari");
    case R::PilotZI:return TEXT("Namba");
    case R::PilotZJ:return TEXT("Kamo");
    default:return nullptr;
    }
}
}
