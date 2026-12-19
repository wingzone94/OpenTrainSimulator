// Editor-only, included in the commandlet with its texture and package helpers.
// Use the engine's FBX reader, then combine explicitly authored LODs in one package.
UMaterial* BuildSurface(const FString& Name, UTexture2D* SkyTexture) {
    auto* Pkg = CreatePackage(*(FString(TEXT("/Game/OT/Materials/")) + Name));
    auto* Mat = NewObject<UMaterial>(Pkg, *Name, RF_Public | RF_Standalone);
    Mat->bUsedWithInstancedStaticMeshes = true;
    Mat->SetShadingModel(MSM_Unlit);
    auto* Tint = NewObject<UMaterialExpressionVectorParameter>(Mat);
    Tint->ParameterName = TEXT("Tint");
    Tint->DefaultValue = FLinearColor::White;
    Mat->Expressions.Add(Tint);
    if (SkyTexture) {
        // Inward-facing UV sphere, visible even with forward rendering.
        auto* Sky = NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat);
        Sky->Texture = SkyTexture;
        Sky->SamplerType = SAMPLERTYPE_Color;
        Sky->ParameterName = TEXT("Sky");
        Mat->Expressions.Add(Sky);
        auto* Color = NewObject<UMaterialExpressionMultiply>(Mat);
        Color->A.Expression = Sky;
        Color->B.Expression = Tint;
        Mat->Expressions.Add(Color);
        Mat->EmissiveColor.Expression = Color;
        Mat->bIsSky = true;
    } else {
        Mat->BlendMode = BLEND_Translucent;
        Mat->TwoSided = true;
        auto* F = NewObject<UMaterialExpressionFresnel>(Mat);
        F->Exponent = 3.4f;
        F->BaseReflectFraction = .08f;
        Mat->Expressions.Add(F);
        auto* Side=NewObject<UMaterialExpressionTwoSidedSign>(Mat);
        auto* Ray=NewObject<UMaterialExpressionReflectionVectorWS>(Mat);
        auto* Sky=NewObject<UMaterialExpressionTextureObjectParameter>(Mat);
        Sky->Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/OT/Textures/T_OT_SkyClear.T_OT_SkyClear"));
        if (!Sky->Texture) return nullptr;
        Sky->ParameterName=TEXT("Environment");
        Sky->SamplerType=SAMPLERTYPE_Color;
        Mat->Expressions.Add(Side);
        Mat->Expressions.Add(Ray);
        Mat->Expressions.Add(Sky);
        auto Input=[](UMaterialExpressionCustom* C, const TCHAR* N, UMaterialExpression* E) {
            FCustomInput Entry;
            Entry.InputName=N;
            Entry.Input.Expression=E;
            C->Inputs.Add(Entry);
        };
        auto* Alpha=NewObject<UMaterialExpressionCustom>(Mat);
        Alpha->Inputs.Reset();
        Input(Alpha,TEXT("Outward"),Side);
        Input(Alpha,TEXT("Edge"),F);
        Alpha->OutputType=CMOT_Float1;
        Alpha->Code=TEXT("return lerp(Outward>0.0?0.68:0.05,Outward>0.0?0.95:0.30,Edge);");
        Mat->Expressions.Add(Alpha);
        Mat->Opacity.Expression=Alpha;
        // Reflect the same original panorama as the sky. Use subdued ground bounce below
        // the horizon, and a different transmission from the driver's side of the window.
        auto* Surface=NewObject<UMaterialExpressionCustom>(Mat);
        Surface->Inputs.Reset();
        Input(Surface,TEXT("ReflDir"),Ray);
        Input(Surface,TEXT("EnvMap"),Sky);
        Input(Surface,TEXT("Edge"),F);
        Input(Surface,TEXT("GlassTint"),Tint);
        Surface->OutputType=CMOT_Float3;
        Surface->Code=TEXT("float2 uv=float2(atan2(ReflDir.y,ReflDir.x)*0.15915494,")
            TEXT("clamp((1.57-asin(clamp(ReflDir.z,-0.99,0.99)))/1.76,0.005,0.999));")
            TEXT("float3 skyRGB=Texture2DSample(EnvMap,EnvMapSampler,uv).rgb;")
            TEXT("float skyWeight=smoothstep(-0.08,0.18,ReflDir.z);")
            TEXT("return GlassTint.rgb*(0.65+lerp(float3(0.12,0.15,0.13),skyRGB,skyWeight)*(1.15+5.0*Edge));");
        Tint->DefaultValue=FLinearColor(.015f,.041f,.052f);
        Mat->Expressions.Add(Surface);
        Mat->EmissiveColor.Expression=Surface;
    }
    Mat->PreEditChange(nullptr);
    Mat->PostEditChange();
    return SaveAssetPackage(Pkg, Mat) ? Mat : nullptr;
}

bool ReadFbxLod(const FString& Filename, FRawMesh& Raw, TArray<FString>& Materials) {
    UFbxFactory* Factory = NewObject<UFbxFactory>();
    UAssetImportTask* Task = NewObject<UAssetImportTask>();
    Task->bAutomated = true;
    Task->Filename = Filename;
    Task->bReplaceExisting = true;
    auto* UI = Factory->ImportUI;
    Task->Options = UI;
    Factory->SetAssetImportTask(Task);
    Factory->SetDetectImportTypeOnImport(false);
    UI->bAutomatedImportShouldDetectType = false;
    UI->MeshTypeToImport = FBXIT_StaticMesh;
    UI->OriginalImportType = FBXIT_StaticMesh;
    UI->bImportAsSkeletal = false;
    UI->bImportMesh = true;
    UI->bImportTextures = false;
    UI->bImportMaterials = false;
    UI->bImportAnimations = false;
    UI->bCreatePhysicsAsset = false;
    auto* Settings = UI->StaticMeshImportData;
    Settings->bConvertScene = true;
    Settings->bConvertSceneUnit = true;
    Settings->bForceFrontXAxis = false;
    Settings->bCombineMeshes = true;
    Settings->bGenerateLightmapUVs = false;
    Settings->bAutoGenerateCollision = false;
    Settings->bBuildReversedIndexBuffer = false;
    Settings->bBuildAdjacencyBuffer = false;
    Settings->NormalImportMethod = FBXNIM_ImportNormals;
    Settings->VertexColorImportOption = EVertexColorImportOption::Replace;
    const FString Id = TEXT("OTSource_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
    auto* Scratch = CreatePackage(*(TEXT("/Temp/") + Id));
    bool Canceled = false;
    auto* Source = Cast<UStaticMesh>(Factory->ImportObject(UStaticMesh::StaticClass(), Scratch, *Id,
        RF_Public | RF_Standalone, Filename, nullptr, Canceled));
    Factory->CleanUp();
    if (Canceled || !Source || Source->GetNumSourceModels() == 0) return false;
    for (const auto& M : Source->StaticMaterials) Materials.Add(M.ImportedMaterialSlotName.ToString());
    Source->GetSourceModel(0).LoadRawMesh(Raw);
    if (!Raw.IsValidOrFixable() || Raw.WedgeTexCoords[0].Num() != Raw.WedgeIndices.Num()) return false;
    for (auto& Idx : Raw.FaceMaterialIndices) {
        if (!Materials.IsValidIndex(Idx)) return false;
        Idx = Materials[Idx].Contains(TEXT("Glass")) ? 1 : 0;
    }
    return Raw.FaceMaterialIndices.Num() > 0;
}

bool ImportMesh(const FString& Folder, const FString& Name, UMaterialInterface* Opaque, UMaterialInterface* Glass) {
    const FString Key = TEXT("SM_OT_") + Name;
    auto* Pkg = CreatePackage(*(TEXT("/Game/OT/Fleet/") + Key));
    auto* Mesh = NewObject<UStaticMesh>(Pkg, *Key, RF_Public|RF_Standalone);
    Mesh->StaticMaterials.Add(FStaticMaterial(Opaque, TEXT("Body"), TEXT("Body")));
    Mesh->bAutoComputeLODScreenSize = false;
    bool HasGlass = false;
    for (int32 Lod = 0; Lod != 3; ++Lod) {
        const FString File = FPaths::Combine(Folder, Name + FString::Printf(TEXT("_L%d.fbx"), Lod));
        if (Lod && !FPaths::FileExists(File)) break;
        FRawMesh Raw;
        TArray<FString> Names;
        if (!ReadFbxLod(File, Raw, Names)) {
            UE_LOG(LogTemp, Error, TEXT("OTArt invalid FBX: %s"), *File);
            return false;
        }
        if (Raw.FaceMaterialIndices.Contains(1) && !HasGlass) {
            HasGlass = true;
            Mesh->StaticMaterials.Add(FStaticMaterial(Glass, TEXT("Glass"), TEXT("Glass")));
        }
        FStaticMeshSourceModel& Src = Mesh->AddSourceModel();
        Src.BuildSettings.bRecomputeNormals = Raw.WedgeTangentZ.Num() != Raw.WedgeIndices.Num();
        Src.BuildSettings.bRecomputeTangents = true;
        Src.BuildSettings.bUseMikkTSpace = true;
        Src.BuildSettings.bBuildReversedIndexBuffer = false;
        Src.BuildSettings.bBuildAdjacencyBuffer = false;
        Src.BuildSettings.bGenerateLightmapUVs = false;
        Src.BuildSettings.bUseFullPrecisionUVs = false;
        Src.ScreenSize.Default = Lod == 0 ? 1.0f : (Lod == 1 ? .38f : .105f);
        // Distant copies use compact canopies, while the foreground has
        // folded leaves, tapered stems, and separate blades. HISM also
        // applies the user-selected foliage.LODDistanceScale.
        if (Lod && Name.StartsWith(TEXT("LandLeaf"))) {
            const bool Border=Name.Contains(TEXT("Grass")) || Name.Contains(TEXT("Sedge"));
            Src.ScreenSize.Default = Lod==1 ? (Border?.224f:.281f) : (Border?.079f:.089f);
        }
        Src.SaveRawMesh(Raw);
        UE_LOG(LogTemp, Display, TEXT("OTArt FBX %s L%d faces=%d colors=%d materials=%s"),
            *Name, Lod, Raw.FaceMaterialIndices.Num(), Raw.WedgeColors.Num(), *FString::Join(Names, TEXT("|")));
    }
    Mesh->Build(false);
    Mesh->PostEditChange();
    const FBox Box = Mesh->GetBoundingBox();
    UE_LOG(LogTemp, Display, TEXT("OTArt built %s min=%s max=%s lods=%d glass=%d"),
        *Name, *Box.Min.ToString(), *Box.Max.ToString(), Mesh->GetNumSourceModels(), HasGlass ? 1 : 0);
    if (Name == TEXT("Gauge") && (!Box.Min.Equals(FVector(0,0,0), .1f) || !Box.Max.Equals(FVector(100,60,35), .1f))) {
        UE_LOG(LogTemp, Error, TEXT("OTArt coordinate conversion failed"));
        return false;
    }
    return SaveAssetPackage(Pkg, Mesh);
}

int32 ImportAudio(const FString& Folder) {
    TArray<FString> Files;
    IFileManager::Get().FindFiles(Files,*(Folder/TEXT("*.wav")),true,false);
    if (Files.Num()==0) return 1;
    for (const auto& File:Files) {
        TArray<uint8> Data;
        if (!FFileHelper::LoadFileToArray(Data,*(Folder/File)) || Data.Num()<48) return 1;
        // The generator writes packed stereo PCM16 44.1 kHz with the canonical 44-byte header.
        auto U32=[&](int N) { uint32 V; FMemory::Memcpy(&V,Data.GetData()+N,4); return V; };
        if (U32(0)!=0x46464952 || U32(8)!=0x45564157 || U32(12)!=0x20746d66 || U32(16)!=16 ||
            U32(20)!=0x00020001 || U32(24)!=44100 || U32(32)!=0x00100004 ||
            U32(36)!=0x61746164 || U32(40)!=uint32(Data.Num()-44)) return 1;
        const FString Id=TEXT("S_OT_")+FPaths::GetBaseFilename(File);
        auto* Pkg=CreatePackage(*(TEXT("/Game/OT/Audio/")+Id));
        auto* Wave=NewObject<USoundWave>(Pkg,*Id,RF_Public|RF_Standalone);
        Wave->RawData.Lock(LOCK_READ_WRITE);
        FMemory::Memcpy(Wave->RawData.Realloc(Data.Num()),Data.GetData(),Data.Num());
        Wave->RawData.Unlock();
        Wave->SetSampleRate(44100);
        Wave->NumChannels=2;
        Wave->Duration=float(Data.Num()-44)/(4.f*44100.f);
        Wave->bStreaming=false;
        Wave->bLooping=!Id.Contains(TEXT("Once"));
        Wave->CompressionQuality=58;
        Wave->InvalidateCompressedData();
        Wave->PostEditChange();
        if (!SaveAssetPackage(Pkg,Wave)) return 1;
        UE_LOG(LogTemp,Display,TEXT("OTArt sound %s %.2f s loop %d"),*Id,Wave->Duration,int(Wave->bLooping));
    }
    return 0;
}

// Separate, cut-out vegetation cards. Their procedurally lit canopy texture
// uses the alpha channel for coverage, not the train atlas's lamp mask.
UMaterial* MakeLeafMaterial(UTexture2D* Map) {
    if (!Map)return nullptr;
    const FString Name=TEXT("M_OT_Leaf");
    UPackage* Pkg=CreatePackage(*(TEXT("/Game/OT/Materials/")+Name));
    auto* Mat=NewObject<UMaterial>(Pkg,*Name,RF_Public|RF_Standalone);
    Mat->bUsedWithInstancedStaticMeshes=true;
    Mat->bUsedWithStaticLighting=true;
    Mat->MaterialDomain=MD_Surface;
    Mat->SetShadingModel(MSM_TwoSidedFoliage);
    Mat->BlendMode=BLEND_Masked;
    Mat->TwoSided=true;
    Mat->OpacityMaskClipValue=.358f;
    auto* Tex=NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat);
    Tex->ParameterName=TEXT("Coverage");Tex->Texture=Map;Tex->SamplerType=SAMPLERTYPE_Color;
    Mat->Expressions.Add(Tex);
    auto* Occlusion=NewObject<UMaterialExpressionVertexColor>(Mat);
    Mat->Expressions.Add(Occlusion);
    auto* Shade=NewObject<UMaterialExpressionMultiply>(Mat);
    Shade->A.Expression=Tex; Shade->B.Expression=Occlusion;
    Mat->Expressions.Add(Shade);
    Mat->BaseColor.Expression=Shade;
    Mat->OpacityMask.Connect(4,Tex);
    // Keep the hue of the leaf in transmitted light, including the warm
    // edge of backlit grass. The vertex alpha marks flexible shoots only.
    auto* Transmission=NewObject<UMaterialExpressionMultiply>(Mat);
    Transmission->A.Expression=Shade;Transmission->ConstB=.61f;
    Mat->Expressions.Add(Transmission);
    Mat->SubsurfaceColor.Expression=Transmission;
    // This expression is registered but has no exported StaticClass
    // symbol in the installed 4.27 Mac editor.
    auto* RandomClass=FindObject<UClass>(nullptr,TEXT("/Script/Engine.MaterialExpressionPerInstanceRandom"));
    if (!RandomClass || !RandomClass->IsChildOf(UMaterialExpression::StaticClass())) {
        UE_LOG(LogTemp,Error,TEXT("Missing per-instance material expression"));
        return nullptr;
    }
    auto* Random=NewObject<UMaterialExpression>(Mat,RandomClass);
    auto* Clock=NewObject<UMaterialExpressionTime>(Mat);
    auto* Motion=NewObject<UMaterialExpressionCustom>(Mat);
    Mat->Expressions.Add(Random);
    Mat->Expressions.Add(Clock);
    Mat->Expressions.Add(Motion);
    Motion->Inputs.Reset();
    auto Input=[&](const TCHAR* Pin,UMaterialExpression* E,int32 Index) {
        FCustomInput Entry;
        Entry.InputName=FName(Pin);
        Entry.Input.Connect(Index,E);
        Motion->Inputs.Add(Entry);
    };
    Input(TEXT("Seconds"),Clock,0);
    Input(TEXT("Phase"),Random,0);
    Input(TEXT("Bend"),Occlusion,4);
    // Centimetres. Instance phase survives the 500 m world rebase.
    Motion->OutputType=CMOT_Float3;
    Motion->Code=TEXT("float a=Phase*6.283185; float p=Seconds*2.21+a;")
        TEXT("float w=sin(p)*1.61+sin(Seconds*4.17+a*1.7)*0.62;")
        TEXT("return Bend*Bend*float3(w,w*0.54+0.43*cos(p),-0.083*w*w);");
    Mat->WorldPositionOffset.Expression=Motion;
    Mat->Roughness.UseConstant=true;Mat->Roughness.Constant=.83f;
    Mat->Specular.UseConstant=true;Mat->Specular.Constant=.11f;
    Mat->PreEditChange(nullptr);
    Mat->PostEditChange();
    return SaveAssetPackage(Pkg,Mat)?Mat:nullptr;
}

int32 ImportArt(const FString& Params) {
    const auto Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Art"));
    if (FParse::Param(*Params,TEXT("OTAudio"))) return ImportAudio(Root/TEXT("Staging"));
    auto Tex = [&](const FString& N, bool bNormal = false, bool bMask = false) {
        return ImportPngTexture(Root / TEXT("Textures") / (N + TEXT(".png")), TEXT("T_OT_") + N, bNormal, bMask);
    };
    UMaterialInterface* Leaf=nullptr;
    if (FParse::Param(*Params,TEXT("OTLeaf"))) {
        Leaf=MakeLeafMaterial(Tex(TEXT("RailwayFlora")));
        if (!Leaf)return 1;
    }
    if (FParse::Param(*Params, TEXT("OTSurfaces"))) {
        UTexture2D* BC = Tex(TEXT("Fleet_BC"));
        UTexture2D* Normal = Tex(TEXT("Fleet_N"), true);
        UTexture2D* Mask = Tex(TEXT("Fleet_ORM"), false, true);
        UTexture2D* Clear = Tex(TEXT("SkyClear"));
        if (!BC || !Normal || !Mask || !Clear || !Tex(TEXT("SkyOvercast")) || !Tex(TEXT("SkySunset"))) return 1;
        if (!CreatePbrMasterMaterial(BC, Normal, Mask, true) ||
            !BuildSurface(TEXT("M_OT_Panorama"), Clear) || !BuildSurface(TEXT("M_OT_Glass"), nullptr)) return 1;
    }
    auto* Body = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OT/Materials/M_OT_Enamel.M_OT_Enamel"));
    auto* Glass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OT/Materials/M_OT_Glass.M_OT_Glass"));
    auto* Sky = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OT/Materials/M_OT_Panorama.M_OT_Panorama"));
    if (!Body || !Glass || !Sky) return 1;
    auto Folder = Root / TEXT("Export");
    FString Filter;
    FParse::Value(*Params, TEXT("OTFilter="), Filter);
    TArray<FString> MeshFiles;
    IFileManager::Get().FindFiles(MeshFiles, *(Folder / TEXT("*_L0.fbx")), true, false);
    MeshFiles.Sort();
    int32 Count = 0;
    for (const auto& File : MeshFiles) {
        const FString Name = File.LeftChop(7);
        if (Filter.Len() && !Name.StartsWith(Filter)) continue;
        auto* Parent=Name==TEXT("Sky")?Sky:Body;
        if (Name.StartsWith(TEXT("LandLeaf"))) {
            if(!Leaf) Leaf=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_Leaf.M_OT_Leaf"));
            if (!Leaf)return 1;
            Parent=Leaf;
        }
        if (!ImportMesh(Folder,Name,Parent,Glass))return 1;
        ++Count;
    }
    UE_LOG(LogTemp, Display, TEXT("OTArt imported %d meshes"), Count);
    return Count > 0 ? 0 : 1;
}
