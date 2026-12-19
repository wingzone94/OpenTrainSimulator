// Small optional atlas of individually attributed Commons station numbers.
// A fixed header and a code in each slot make a partial installation safe:
// missing codes still render as text and cannot inherit a neighbour's icon.
static UTexture2D* LoadTransferSheet(TMap<FString,int32>& Slots) {
    Slots.Reset();
    constexpr int32 Edge=512,Count=64,CodeBytes=8,Header=8+Count*CodeBytes;
    constexpr int32 Size=Header+Edge*Edge*4;
    const auto Path=FPaths::Combine(FPaths::ProjectDir(),TEXT("Data/Transit/transfer.oticons"));
    if (IFileManager::Get().FileSize(*Path)!=Size)return nullptr;
    TArray<uint8> BytesIn;
    if (!FFileHelper::LoadFileToArray(BytesIn,*Path) || BytesIn.Num()!=Size ||
        FMemory::Memcmp(BytesIn.GetData(),"OTTR0001",8)!=0)return nullptr;
    TMap<FString,int32> Read;
    for(int32 i=0;i<Count;++i) {
        const auto* Id=BytesIn.GetData()+8+i*CodeBytes;
        if (!Id[0])continue;
        FString Key;
        for (int32 j=0;j<CodeBytes && Id[j];++j) {
            if (!(Id[j]>='A' && Id[j]<='Z') && !(Id[j]>='0' && Id[j]<='9'))return nullptr;
            Key.AppendChar(TCHAR(Id[j]));
        }
        if (Key.Len()<3 || Key.Len()>6 || Read.Contains(Key))return nullptr;
        Read.Add(Key,i);
    }
    if (Read.Num()==0)return nullptr;
    auto* Sheet=UTexture2D::CreateTransient(Edge,Edge,PF_B8G8R8A8);
    if(!Sheet || !Sheet->PlatformData || !Sheet->PlatformData->Mips.Num())return nullptr;
    Sheet->NeverStream=true;Sheet->SRGB=true;Sheet->Filter=TF_Bilinear;
    Sheet->AddressX=TA_Clamp;Sheet->AddressY=TA_Clamp;
    auto& Pixels=Sheet->PlatformData->Mips[0].BulkData;
    if (Pixels.GetBulkDataSize()!=Size-Header)return nullptr;
    void* Destination=Pixels.Lock(LOCK_READ_WRITE);
    FMemory::Memcpy(Destination,BytesIn.GetData()+Header,Size-Header);
    Pixels.Unlock();
    Sheet->UpdateResource();
    Slots=MoveTemp(Read);
    return Sheet;
}
