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

// Player/local meshes are enumerated in Regional.json. These additional
// conventional meshes use the earlier importer and a separate swatch atlas.
static constexpr const TCHAR* OTEastCabs[]={
    TEXT("205Y"), TEXT("2090K"), TEXT("209500K"),
    TEXT("E2331000"), TEXT("E2336000"), TEXT("E2337000")
};

static bool OTAuditOnImport(const FString& Name){
    if(Name.StartsWith(TEXT("RSO_")) || Name.StartsWith(TEXT("MeetT")) ||
       Name.StartsWith(TEXT("MeetS")) || Name.StartsWith(TEXT("R521_")) ||
       Name.StartsWith(TEXT("HF_")) || Name.StartsWith(TEXT("JR521_")) ||
       Name.StartsWith(TEXT("IR521_")) || Name==TEXT("Cab521"))return true;
    // A conventional car, bogie cover, or moving leaf carries three full
    // source levels. Bitmap indicators and legacy cab controls are single-LOD.
    if(Name.StartsWith(TEXT("Opp")))return true;
    if(Name.StartsWith(TEXT("R113_")) || Name.StartsWith(TEXT("RE217_")) || Name.StartsWith(TEXT("RE235_")))
        return !Name.EndsWith(TEXT("_Head")) && !Name.EndsWith(TEXT("_Tail")) &&
               !Name.EndsWith(TEXT("_Signs")) && !Name.EndsWith(TEXT("_Side"));
    return false;
}

static int32 OTAuditFleetBasis(const FString& Params) {
    const bool Repair=FParse::Param(*Params,TEXT("OTFixBasis"));
    auto Folder=FPaths::ProjectContentDir()/TEXT("OT/Fleet");
    TArray<FString> Keys;
    const bool Regional=FParse::Param(*Params,TEXT("OTRegionalBasis"));
    const bool Bodies=FParse::Param(*Params,TEXT("OTEastBodies"));
    if(Bodies){
        if(Regional)return 1;
        const FString Export=FPaths::ProjectDir()/TEXT("Art/Export");
        TArray<FString> Sources;
        IFileManager::Get().FindFiles(Sources,*(Export/TEXT("*_L0.fbx")),true,false);
        for(const auto& File:Sources){
            const FString Id=FPaths::GetBaseFilename(File).LeftChop(3);
            if(!Id.StartsWith(TEXT("Opp")) && !Id.StartsWith(TEXT("R113_")) &&
               !Id.StartsWith(TEXT("RE217_")) && !Id.StartsWith(TEXT("RE235_")))continue;
            if(!OTAuditOnImport(Id))continue;
            for(const TCHAR C:Id)if(C!='_' && !FChar::IsAlnum(C))return 1;
            if(!FPaths::FileExists(Export/(Id+TEXT("_L1.fbx"))) ||
               !FPaths::FileExists(Export/(Id+TEXT("_L2.fbx"))))return 1;
            Keys.Add(TEXT("SM_OT_")+Id+TEXT(".uasset"));
        }
    }else if(Regional){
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
    if(Keys.Num()!=(Bodies?120:Regional?230:84))return 1;
    if(FParse::Param(*Params,TEXT("OTEastCabs"))){
        if(!Regional)return 1;
        for(const auto* Code:OTEastCabs){
            Keys.Add(FString::Printf(TEXT("SM_OT_Opp%s_Front.uasset"),Code));
            Keys.Add(FString::Printf(TEXT("SM_OT_Opp%s_Rear.uasset"),Code));
        }
        if(Keys.Num()!=242)return 1;
    }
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
