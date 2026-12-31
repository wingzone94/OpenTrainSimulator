// Run-time mesh for the 3268F vehicles. Geometry and grouped finishes are
// exported by Tools/Odakyu3000 from the original, metrically scaled cab.
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
namespace {
UStaticMesh* OdakyuBody(const FString& Role){
    static TMap<FString,TWeakObjectPtr<UStaticMesh>> Cache;
    if(const auto* Cached=Cache.Find(Role))if(Cached->IsValid())return Cached->Get();
    if(Role!=TEXT("End") && Role!=TEXT("Rear") && Role!=TEXT("Mid") && Role!=TEXT("Pan") && Role!=TEXT("Leaf"))return nullptr;
    const FString Path=FPaths::Combine(FPaths::ProjectDir(),TEXT("Data/Od3000"),Role+TEXT(".otm"));
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<12 || Bytes.Num()>10000000)return nullptr;
    FMemoryReader Reader(Bytes);
    uint32 Magic=0,Count=0;
    Reader<<Magic<<Count;
    if(Magic!=0x3344544f || Count<1 || Count>128)return nullptr;
    FMeshDescription Description;
    FStaticMeshAttributes Attr(Description);
    Attr.Register();
    auto UV=Attr.GetVertexInstanceUVs();
    UV.SetNumIndices(1);
    auto Positions=Attr.GetVertexPositions();
    auto Normals=Attr.GetVertexInstanceNormals();
    auto Tangents=Attr.GetVertexInstanceTangents();
    auto Signs=Attr.GetVertexInstanceBinormalSigns();
    auto Slots=Attr.GetPolygonGroupMaterialSlotNames();
    auto* Master=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_PBR_Master.M_OT_PBR_Master"));
    if(!Master)return nullptr;
    auto* Body=NewObject<UStaticMesh>(GetTransientPackage());
    for(uint32 I=0;I<Count;++I){
        uint32 RGB=0,Triangles=0;
        float Metal=0.f,Rough=0.f,Glow=0.f;
        Reader<<RGB<<Metal<<Rough<<Glow<<Triangles;
        if(Reader.IsError() || !Triangles || Triangles>180000 || Reader.TotalSize()-Reader.Tell()<int64(Triangles)*36 ||
           !FMath::IsFinite(Metal) || !FMath::IsFinite(Rough) || !FMath::IsFinite(Glow))return nullptr;
        const FName Name(*FString::Printf(TEXT("O3_%u"),I));
        const auto Group=Description.CreatePolygonGroup();
        Slots[Group]=Name;
        auto* Material=UMaterialInstanceDynamic::Create(Master,Body);
        const auto Tint=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
        const TCHAR* Finish=Metal>.47f?TEXT("StainlessBody"):TEXT("PaintedBody");
        auto Bind=[&](const TCHAR* Parameter,const TCHAR* Suffix){
            const FString Texture=FString::Printf(TEXT("T_OT_%s_%s"),Finish,Suffix);
            const FString Ref=FString::Printf(TEXT("/Game/OT/Textures/%s.%s"),*Texture,*Texture);
            if(auto* Map=LoadObject<UTexture2D>(nullptr,*Ref))Material->SetTextureParameterValue(Parameter,Map);
        };
        Bind(TEXT("BaseColorTex"),TEXT("BC"));
        Bind(TEXT("NormalTex"),TEXT("N"));
        Bind(TEXT("ORMTex"),TEXT("ORM"));
        Material->SetVectorParameterValue(TEXT("Tint"),Tint);
        Material->SetScalarParameterValue(TEXT("MetallicScale"),Metal);
        Material->SetScalarParameterValue(TEXT("RoughnessScale"),Rough*1.7f);
        Material->SetVectorParameterValue(TEXT("EmissiveColor"),Tint);
        Material->SetScalarParameterValue(TEXT("EmissiveStrength"),Glow);
        Material->SetScalarParameterValue(TEXT("Wetness"),0.f);
        Body->GetStaticMaterials().Add(FStaticMaterial(Material,Name));
        for(uint32 J=0;J<Triangles;++J){
            FVertexInstanceID Corners[3];
            for(int K=0;K<3;++K){
                int16 Data[6];
                Reader.Serialize(Data,sizeof(Data));
                const FVector P=FVector(Data[0],Data[1],Data[2])*.1f;
                const FVector N=FVector(Data[3],Data[4],Data[5]).GetSafeNormal();
                if(N.IsNearlyZero() || P.GetAbsMax()>1400.f)return nullptr;
                const auto V=Description.CreateVertex();
                Positions[V]=P;
                const auto Corner=Description.CreateVertexInstance(V);
                Corners[K]=Corner;
                Normals[Corner]=N;
                Tangents[Corner]=FVector::CrossProduct(FMath::Abs(N.Z)>.95f?FVector::RightVector:FVector::UpVector,N).GetSafeNormal();
                Signs[Corner]=1.f;
                UV.Set(Corner,0,FVector2D((P.X+P.Y)*.002f,-P.Z*.002f));
            }
            Description.CreateTriangle(Group,MakeArrayView(Corners));
        }
    }
    if(Reader.IsError() || Reader.Tell()!=Reader.TotalSize())return nullptr;
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bCommitMeshDescription=false;
    if(!Body->BuildFromMeshDescriptions({&Description},Params))return nullptr;
    Cache.Add(Role,Body);
    return Body;
}
}
