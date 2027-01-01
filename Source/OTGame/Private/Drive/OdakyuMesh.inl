// Run-time mesh for the 3268F vehicles. Geometry and grouped finishes are
// exported by Tools/Odakyu3000 from the original, metrically scaled cab.
#include "Components.h"
#include "StaticMeshResources.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
namespace {
// OTD3 supports either an all-opaque palette, or glass in slot 1.
UStaticMesh* BuildRuntimeTrainMesh(TArray<uint8>& Bytes,bool GlassSlot=false){
    if(Bytes.Num()<12 || Bytes.Num()>10000000)return nullptr;
    FMemoryReader Reader(Bytes);
    uint32 Magic=0,Count=0;
    Reader<<Magic<<Count;
    if(Magic!=0x3344544f || Count<1 || Count>128)return nullptr;
    // OTD3 is already triangulated, with each section contiguous. Upload
    // the authored corners once without constructing editing topology.
    const int32 Corners=(Bytes.Num()-8-int32(Count)*20)/12;
    if(Corners<3 || Corners%3 || 8+int32(Count)*20+Corners*12!=Bytes.Num())return nullptr;
    TArray<FStaticMeshBuildVertex> Verts;
    TArray<uint32> Indices;
    Verts.Reserve(Corners);
    Indices.Reserve(Corners);
    FBox Bounds(ForceInit);
    auto DataSet=MakeUnique<FStaticMeshRenderData>();
    DataSet->AllocateLODResources(1);
    auto& LOD=DataSet->LODResources[0];
    auto* Master=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_PBR_Master.M_OT_PBR_Master"));
    if(!Master)return nullptr;
    auto* Body=NewObject<UStaticMesh>(GetTransientPackage());
    for(uint32 I=0;I<Count;++I){
        uint32 RGB=0,Triangles=0;
        float Metal=0.f,Rough=0.f,Glow=0.f;
        Reader<<RGB<<Metal<<Rough<<Glow<<Triangles;
        if(Reader.IsError() || !Triangles || Triangles>180000 || Reader.TotalSize()-Reader.Tell()<int64(Triangles)*36 ||
           !FMath::IsFinite(Metal) || !FMath::IsFinite(Rough) || !FMath::IsFinite(Glow))return nullptr;
        const FName Name(*FString::Printf(TEXT("%s_%u"),GlassSlot?TEXT("Regional"):TEXT("O3"),I));
        if(int64(Verts.Num())+3*int64(Triangles)>Corners)return nullptr;
        auto& Section=LOD.Sections.AddDefaulted_GetRef();
        Section.FirstIndex=Indices.Num();
        Section.MaterialIndex=I;
        Section.NumTriangles=Triangles;
        Section.MinVertexIndex=Verts.Num();
        Section.MaxVertexIndex=Verts.Num()+3*Triangles-1;
        Section.bEnableCollision=false;
        Section.bCastShadow=true;
        if(I==1 && GlassSlot){
            auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_Glass.M_OT_Glass"));
            if(!Glass)return nullptr;
            Body->GetStaticMaterials().Add(FStaticMaterial(Glass,Name));
        }else{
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
        }
        for(uint32 J=0;J<Triangles;++J){
            for(int K=0;K<3;++K){
                int16 Data[6];
                Reader.Serialize(Data,sizeof(Data));
                const FVector P=FVector(Data[0],Data[1],Data[2])*.1f;
                const FVector N=FVector(Data[3],Data[4],Data[5]).GetSafeNormal();
                if(N.IsNearlyZero() || P.GetAbsMax()>1400.f)return nullptr;
                Bounds+=P;
                Indices.Add(Verts.Num());
                auto& Corner=Verts.AddDefaulted_GetRef();
                Corner.Position=P;
                Corner.TangentX=FVector::CrossProduct(FMath::Abs(N.Z)>.95f?FVector::RightVector:FVector::UpVector,N).GetSafeNormal();
                Corner.TangentY=FVector::CrossProduct(N,Corner.TangentX).GetSafeNormal();
                Corner.TangentZ=N;
                Corner.Color=FColor::White;
                Corner.UVs[0]=FVector2D((P.X+P.Y)*.002f,-P.Z*.002f);
            }
        }
    }
    if(Reader.IsError() || Reader.Tell()!=Reader.TotalSize() || Verts.Num()!=Corners)return nullptr;
    LOD.VertexBuffers.PositionVertexBuffer.Init(Verts);
    LOD.VertexBuffers.StaticMeshVertexBuffer.Init(Verts,1);
    LOD.VertexBuffers.ColorVertexBuffer.InitFromSingleColor(FColor::White,Corners);
    LOD.bHasColorVertexData=true;
    LOD.IndexBuffer.SetIndices(Indices,EIndexBufferStride::AutoDetect);
    LOD.DepthOnlyIndexBuffer.SetIndices(Indices,EIndexBufferStride::AutoDetect);
    LOD.bHasDepthOnlyIndices=true;
    LOD.DepthOnlyNumTriangles=Corners/3;
    DataSet->Bounds=FBoxSphereBounds(Bounds);
    DataSet->ScreenSize[0].Default=1.f;
    Body->SetIsBuiltAtRuntime(true);
    Body->NeverStream=true;
    Body->SetRenderData(MoveTemp(DataSet));
    Body->CalculateExtendedBounds();
    Body->CreateBodySetup();
    Body->InitResources();
    return Body;
}
UStaticMesh* OdakyuBody(const FString& Role){
    static TMap<FString,TWeakObjectPtr<UStaticMesh>> Cache;
    if(const auto* Cached=Cache.Find(Role))if(Cached->IsValid())return Cached->Get();
    if(Role!=TEXT("End") && Role!=TEXT("Rear") && Role!=TEXT("Mid") && Role!=TEXT("Pan") && Role!=TEXT("Leaf"))return nullptr;
    const FString Path=FPaths::Combine(FPaths::ProjectDir(),TEXT("Data/Od3000"),Role+TEXT(".otm"));
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*Path))return nullptr;
    auto* Body=BuildRuntimeTrainMesh(Bytes);
    if(!Body)return nullptr;
    Cache.Add(Role,Body);
    return Body;
}
}
