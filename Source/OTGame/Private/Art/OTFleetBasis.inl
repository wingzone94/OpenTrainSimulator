// Inspect the same packed render vertices that the Mac build reads. Tiny
// rounded seams can collapse a tangent across two opposing UV derivatives.
// Never change positions, triangle indices, material slots, paint UVs or LODs.
static bool OTBadBasis(const FVector& X,const FVector& Y,const FVector& Z) {
    return X.ContainsNaN() || Y.ContainsNaN() || Z.ContainsNaN() ||
           X.SizeSquared()<.75f || Y.SizeSquared()<.75f || Z.SizeSquared()<.75f ||
           FMath::Abs(FVector::DotProduct(X,Z))>.05f;
}

static bool OTReframeLod(FStaticMeshSourceModel& Source) {
    FRawMesh Raw;
    Source.LoadRawMesh(Raw);
    const int N=Raw.WedgeIndices.Num();
    if(N<3 || N%3 || Raw.WedgeTangentZ.Num()!=N || Raw.WedgeTexCoords[0].Num()!=N)return false;
    const bool HasFrames=Raw.WedgeTangentX.Num()==N && Raw.WedgeTangentY.Num()==N;
    if(!HasFrames){
        Raw.WedgeTangentX.SetNumZeroed(N);
        Raw.WedgeTangentY.SetNumZeroed(N);
    }
    for(int I=0;I<N;I+=3){
        const auto& P=Raw.VertexPositions[Raw.WedgeIndices[I]];
        const auto A=Raw.VertexPositions[Raw.WedgeIndices[I+1]]-P;
        const auto B=Raw.VertexPositions[Raw.WedgeIndices[I+2]]-P;
        const auto S=Raw.WedgeTexCoords[0][I+1]-Raw.WedgeTexCoords[0][I];
        const auto T=Raw.WedgeTexCoords[0][I+2]-Raw.WedgeTexCoords[0][I];
        const float Hand=(S.X*T.Y-S.Y*T.X)<0.f?-1.f:1.f;
        const auto Du=(A*T.Y-B*S.Y)*Hand;
        const auto Dv=(B*S.X-A*T.X)*Hand;
        for(int K=I;K<I+3;++K){
            auto& X=Raw.WedgeTangentX[K];
            auto& Y=Raw.WedgeTangentY[K];
            auto& Z=Raw.WedgeTangentZ[K];
            if(HasFrames && !OTBadBasis(X,Y,Z))continue;
            if(!Z.Normalize())Z=FVector::CrossProduct(B,A).GetSafeNormal();
            if(Z.IsNearlyZero())return false;
            X=FVector::VectorPlaneProject(Du,Z).GetSafeNormal();
            if(X.IsNearlyZero())X=FVector::VectorPlaneProject(A,Z).GetSafeNormal();
            if(X.IsNearlyZero())Z.FindBestAxisVectors(X,Y);
            Y=FVector::CrossProduct(Z,X);
            if(FVector::DotProduct(Y,Dv)<0.f)Y=-Y;
            if(OTBadBasis(X,Y,Z))return false;
        }
    }
    Source.BuildSettings.bRecomputeTangents=false;
    Source.BuildSettings.bRecomputeNormals=false;
    Source.BuildSettings.bUseMikkTSpace=false;
    Source.SaveRawMesh(Raw);
    return true;
}

static bool OTCheckBasis(UStaticMesh* Mesh,bool Repair,bool& Changed) {
    if(!Mesh || !Mesh->GetRenderData() || Mesh->GetNumLODs()!=3 || Mesh->GetNumSourceModels()!=3)return false;
    for(int Round=0;Round<2;++Round){
        bool Updated=false;
        for(int Lod=0;Lod<3;++Lod){
            const auto& Resource=Mesh->GetRenderData()->LODResources[Lod];
            const auto& Buffer=Resource.VertexBuffers.StaticMeshVertexBuffer;
            const auto& Locations=Resource.VertexBuffers.PositionVertexBuffer;
            if(!Buffer.GetNumVertices() || Locations.GetNumVertices()!=Buffer.GetNumVertices())return false;
            int Bad=0;
            FVector First=FVector::ZeroVector;
            for(uint32 V=0;V<Buffer.GetNumVertices();++V){
                if(OTBadBasis(Buffer.VertexTangentX(V),Buffer.VertexTangentY(V),Buffer.VertexTangentZ(V))){
                    if(!Bad)First=Locations.VertexPosition(V);
                    ++Bad;
                }
            }
            UE_LOG(LogTemp,Display,TEXT("OTBasis %s L%d pass=%d vertices=%u bad=%d first=%s"),
                *Mesh->GetName(),Lod,Round,Buffer.GetNumVertices(),Bad,*First.ToString());
            if(!Bad)continue;
            if(!Repair || Round || !OTReframeLod(Mesh->GetSourceModel(Lod)))return false;
            Updated=true;
        }
        if(!Updated)return true;
        Mesh->Build(false);
        Mesh->PostEditChange();
        Changed=true;
    }
    return false;
}

static int32 OTAuditFleetBasis(const FString& Params) {
    const bool Repair=FParse::Param(*Params,TEXT("OTFixBasis"));
    auto Folder=FPaths::ProjectContentDir()/TEXT("OT/Fleet");
    TArray<FString> Keys;
    const bool Regional=FParse::Param(*Params,TEXT("OTRegionalBasis"));
    if(Regional){
        // Read the same model keys used by the offline exporter. Finding
        // existing packages alone would silently miss a deleted mesh.
        FString Text;
        if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectDir()/TEXT("Art/Regional.json"))))return 1;
        TSharedPtr<FJsonObject> Root;
        const TSharedPtr<FJsonObject>* Models=nullptr;
        if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) ||
           !Root.IsValid() || !Root->TryGetObjectField(TEXT("meshes"),Models) || !Models || !Models->IsValid())return 1;
        for(const auto& Pair:(*Models)->Values){
            if(Pair.Key.IsEmpty())return 1;
            for(const TCHAR C:Pair.Key)if(C!='_' && !FChar::IsAlnum(C))return 1;
            Keys.Add(TEXT("SM_OT_")+Pair.Key+TEXT(".uasset"));
        }
    }else{
        IFileManager::Get().FindFiles(Keys,*(Folder/TEXT("SM_OT_RSO_B3*.uasset")),true,false);
    }
    if(Keys.Num()!=(Regional?224:78))return 1;
    Keys.Sort();
    int Count=0,Failures=0,Fixes=0;
    for(const auto& File:Keys){
        const auto Key=FPaths::GetBaseFilename(File);
        const auto Ref=FString::Printf(TEXT("/Game/OT/Fleet/%s.%s"),*Key,*Key);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Ref);
        bool Changed=false;
        bool Good=OTCheckBasis(Mesh,Repair,Changed);
        if(Good && Changed && Repair){
            auto* Package=Mesh->GetOutermost();
            Mesh->MarkPackageDirty();
            Good=UPackage::SavePackage(Package,Mesh,RF_Public|RF_Standalone,*(Folder/File),GError,nullptr,false,true,SAVE_NoError);
            if(Good)++Fixes;
        }
        if(!Good){
            ++Failures;
            UE_LOG(LogTemp,Error,TEXT("OTBasis could not verify %s"),*Key);
        }
        if(++Count%6==0)CollectGarbage(RF_NoFlags);
    }
    UE_LOG(LogTemp,Display,TEXT("OTBasis vehicles=%d repaired=%d failures=%d"),Count,Fixes,Failures);
    return Count==Keys.Num() && !Failures?0:1;
}
