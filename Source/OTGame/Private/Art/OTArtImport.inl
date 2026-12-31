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
    if (Name==TEXT("M_OT_River")) {
        if(!SkyTexture) return nullptr;
        auto* Sky=NewObject<UMaterialExpressionTextureObjectParameter>(Mat);
        Sky->Texture=SkyTexture;
        Sky->ParameterName=TEXT("Sky");
        Sky->SamplerType=SAMPLERTYPE_Color;
        auto* Surface=NewObject<UMaterialExpressionCustom>(Mat);
        Surface->Inputs.Reset();
        auto Pin=[&](const TCHAR* Key,UMaterialExpression* Expression) {
            FCustomInput E;
            E.InputName=Key;
            E.Input.Expression=Expression;
            Surface->Inputs.Add(E);
            Mat->Expressions.Add(Expression);
        };
        Pin(TEXT("Dome"),Sky);
        Pin(TEXT("RayDir"),NewObject<UMaterialExpressionReflectionVectorWS>(Mat));
        Pin(TEXT("LocalUV"),NewObject<UMaterialExpressionTextureCoordinate>(Mat));
        Pin(TEXT("Seconds"),NewObject<UMaterialExpressionTime>(Mat));
        FCustomInput Colour;
        Colour.InputName=TEXT("DayLight");
        Colour.Input.Expression=Tint;
        Surface->Inputs.Add(Colour);
        Surface->OutputType=CMOT_Float3;
        // Sample the same spherical sky UVs as make.py. The waves are fixed
        // to bridge-local metres and cannot jump when the map origin moves.
        Surface->Code=TEXT("float2 p=(LocalUV-0.5)*float2(52.,-920.);")
            TEXT("float2 footprint=fwidth(p);")
            TEXT("float attenuation=rcp(1.0+dot(footprint,footprint)*3.);")
            TEXT("float a=sin(1.31*p.x+0.95*p.y-Seconds*0.78);")
            TEXT("float b=sin(6.1*p.x-1.27*p.y+Seconds*2.04+a*0.9);")
            TEXT("float c=sin(13.4*p.x+4.16*p.y+Seconds*1.73+1.1*a);")
            TEXT("float2 n=(float2(a*0.31,0.)+attenuation*float2(b*0.58+c*0.52,b*0.31-c*0.23))*0.044;")
            TEXT("float3 r=normalize(RayDir+float3(n.x*0.41,n.y*0.67,n.x));")
            TEXT("float2 st=float2(atan2(r.y,r.x)*0.159154943+1.,(1.57-asin(clamp(r.z,0.,0.9999)))/1.76);")
            TEXT("float3 reflected=Texture2DSample(Dome,DomeSampler,st).rgb;")
            TEXT("float f=0.095+0.71*pow(1.-saturate(r.z),4.);")
            TEXT("float occlusion=0.52+0.48*smoothstep(4.,8.1,abs(p.y-1.));")
            TEXT("occlusion*=0.65+0.35*smoothstep(5.,8.5,abs(p.y+16.));")
            TEXT("float3 stream=float3(0.024,0.061,0.053)+0.008*n.x;")
            TEXT("return DayLight.rgb*occlusion*lerp(stream,reflected*float3(0.82,0.92,0.94),f);");
        Mat->Expressions.Add(Surface);
        Mat->EmissiveColor.Expression=Surface;
    } else if (SkyTexture) {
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
        if(Name==TEXT("M_OT_StationPanel")) {
            auto* UV=NewObject<UMaterialExpressionTextureCoordinate>(Mat);
            auto* Index=NewObject<UMaterialExpressionScalarParameter>(Mat);
            Index->ParameterName=TEXT("StationIndex");
            auto* Crop=NewObject<UMaterialExpressionCustom>(Mat);
            Crop->Inputs.Reset();
            FCustomInput Local;Local.InputName=TEXT("LocalUV");Local.Input.Expression=UV;
            FCustomInput Id;Id.InputName=TEXT("Station");Id.Input.Expression=Index;
            Crop->Inputs.Add(Local);Crop->Inputs.Add(Id);
            Crop->OutputType=CMOT_Float2;
            // The opposite face uses the second set of destination arrows.
            // Its authored U range is [2,3]. Neither face mirrors lettering.
            Crop->Code=TEXT("float backFaceIndex=step(1.5,LocalUV.x);")
                TEXT("float slot=Station+32.0*backFaceIndex;")
                TEXT("float2 i=float2(fmod(slot,4.0),floor(slot*0.25));")
                TEXT("float2 face=saturate(LocalUV-float2(2.0*backFaceIndex,0.0));")
                TEXT("return (float2(16.,8.)+float2(1024.,256.)*i+face*float2(992.,240.))/4096.;");
            Mat->Expressions.Add(UV); Mat->Expressions.Add(Index); Mat->Expressions.Add(Crop);
            Sky->Coordinates.Expression=Crop;
            Tint->DefaultValue=FLinearColor(.79f,.81f,.81f);
        } else Mat->bIsSky = true;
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
        Sky->Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/OT/Textures/T_OT_Fleet_Refl.T_OT_Fleet_Refl"));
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
        // Windscreen surfaces have their own thickness/height metadata.
        // Stock imported before the side-profile pass uses white vertices.
        // TwoSidedSign keeps the view through the driving eye unobstructed.
        auto* Laminated=NewObject<UMaterialExpressionVertexColor>(Mat);
        Mat->Expressions.Add(Laminated);
        auto* Alpha=NewObject<UMaterialExpressionCustom>(Mat);
        Alpha->Inputs.Reset();
        Input(Alpha,TEXT("Pane"),Laminated);
        Input(Alpha,TEXT("Outward"),Side);
        Input(Alpha,TEXT("Edge"),F);
        // Some cabs have the bulkhead ahead of the driving eye. A pane that near
        // the eye is not in the picture.
        auto* Near=NewObject<UMaterialExpressionPixelDepth>(Mat);
        Mat->Expressions.Add(Near);
        Input(Alpha,TEXT("DepthCm"),Near);
        Alpha->OutputType=CMOT_Float1;
        Alpha->Code=TEXT("float front=1.-step(0.07,Pane.b);")
            TEXT("float top=smoothstep(0.72,0.95,Pane.r*Pane.r);")
            TEXT("float outside=lerp(0.44,0.700+0.200*top,front);")
            TEXT("return smoothstep(60.,95.,DepthCm)*(Outward>0.0?lerp(outside,0.955,Edge):lerp(.025,.11,Edge));");
        Mat->Expressions.Add(Alpha);
        Mat->Opacity.Expression=Alpha;
        // The sin-elevation mapping preserves thin overhead wires near the
        // horizon. Interior glass avoids projecting a second bright sky onto
        // the track ahead of the driver.
        auto* Surface=NewObject<UMaterialExpressionCustom>(Mat);
        Surface->Inputs.Reset();
        Input(Surface,TEXT("ReflDir"),Ray);
        Input(Surface,TEXT("EnvMap"),Sky);
        Input(Surface,TEXT("Edge"),F);
        Input(Surface,TEXT("ProbeLight"),Tint);
        Input(Surface,TEXT("Outward"),Side);
        Input(Surface,TEXT("Pane"),Laminated);
        Surface->OutputType=CMOT_Float3;
        Surface->Code=TEXT("float2 uv=float2(atan2(ReflDir.y,ReflDir.x)*0.159154943,0.5-0.499*ReflDir.z);")
            TEXT("float3 reflected=Texture2DSample(EnvMap,EnvMapSampler,uv).rgb;")
            TEXT("float front=(1.-step(0.07,Pane.b))*step(0.,Outward);")
            TEXT("float top=front*smoothstep(.72,.95,Pane.r*Pane.r);")
            TEXT("float3 tint=lerp(float3(.010,.026,.031),float3(.006,.016,.020),front);")
            TEXT("float3 coat=reflected*float3(.84,.95,1.)*(.101+.47*Edge+.035*front);")
            TEXT("return ProbeLight.rgb*(tint+coat*(Outward>0.0?1.0:.14))*(1.-.36*top);");
        Tint->ParameterName=TEXT("ProbeLight");
        Tint->DefaultValue=FLinearColor::White;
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

#include "OTFleetBasis.inl"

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
    if(OTAuditOnImport(Name)){
        bool Changed=false;
        if(!OTCheckBasis(Mesh,true,Changed))return false;
    }
    const FBox Box = Mesh->GetBoundingBox();
    UE_LOG(LogTemp, Display, TEXT("OTArt built %s min=%s max=%s lods=%d glass=%d"),
        *Name, *Box.Min.ToString(), *Box.Max.ToString(), Mesh->GetNumSourceModels(), HasGlass ? 1 : 0);
    if (Name == TEXT("Gauge") && (!Box.Min.Equals(FVector(0,0,0), .1f) || !Box.Max.Equals(FVector(100,60,35), .1f))) {
        UE_LOG(LogTemp, Error, TEXT("OTArt coordinate conversion failed"));
        return false;
    }
    return SaveAssetPackage(Pkg, Mesh);
}

int32 ImportAudio(const FString& Folder,const FString& Params) {
    TArray<FString> Files;
    IFileManager::Get().FindFiles(Files,*(Folder/TEXT("*.wav")),true,false);
    FString AudioPrefix;
    if(FParse::Value(*Params,TEXT("OTAudioPrefix="),AudioPrefix) && !AudioPrefix.IsEmpty())
        Files.RemoveAll([&](const FString& Item){return !Item.StartsWith(AudioPrefix);});
    Files.Sort();
    if (Files.Num()==0){
        UE_LOG(LogTemp,Error,TEXT("OTArt no audio sources matched '%s'"),*AudioPrefix);
        return 1;
    }
    // Continue an interrupted import: keep every asset newer than its recording.
    const bool Resume=FParse::Param(*Params,TEXT("OTAudioResume"));
    int32 Kept=0;
    for (const auto& File:Files) {
        if(Resume){
            const FString Done=FPaths::ProjectContentDir()/TEXT("OT/Audio/S_OT_")+FPaths::GetBaseFilename(File)+TEXT(".uasset");
            auto& Disk=IFileManager::Get();
            if(Disk.FileSize(*Done)>0 && Disk.GetTimeStamp(*Done)>Disk.GetTimeStamp(*(Folder/File))){++Kept;continue;}
        }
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
        Wave->bLooping=!Id.Contains(TEXT("Once")) && !Id.StartsWith(TEXT("S_OT_Say")) &&
            !Id.StartsWith(TEXT("S_OT_Radio_"));
        Wave->CompressionQuality=58;
        Wave->InvalidateCompressedData();
        Wave->PostEditChange();
        if (!SaveAssetPackage(Pkg,Wave)) return 1;
        UE_LOG(LogTemp,Display,TEXT("OTArt sound %s %.2f s loop %d"),*Id,Wave->Duration,int(Wave->bLooping));
    }
    if(Resume)UE_LOG(LogTemp,Display,TEXT("OTArt sounds kept %d of %d"),Kept,Files.Num());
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

// Shared 4096x2048 headboard texture. Pages select real destination IDs,
// never a service list index. Fixed marker plates use the last quarter.
UMaterial* MakeHeadboard(UTexture2D* Sheet) {
    if (!Sheet || Sheet->Source.GetSizeX()!=4096 || Sheet->Source.GetSizeY()!=2048)return nullptr;
    const FString Name=TEXT("M_OT_Headboard");
    auto* Pkg=CreatePackage(*(TEXT("/Game/OT/Materials/")+Name));
    auto* Mat=NewObject<UMaterial>(Pkg,*Name,RF_Public|RF_Standalone);
    Mat->bUsedWithInstancedStaticMeshes=true;
    Mat->bUsedWithStaticLighting=true;
    Mat->SetShadingModel(MSM_Unlit);
    auto* Coords=NewObject<UMaterialExpressionTextureCoordinate>(Mat);
    auto* Page=NewObject<UMaterialExpressionScalarParameter>(Mat);
    Page->ParameterName=TEXT("Page");
    Page->DefaultValue=0.f;
    Mat->Expressions.Add(Coords);
    Mat->Expressions.Add(Page);
    auto* Lookup=NewObject<UMaterialExpressionCustom>(Mat);
    Lookup->Inputs.Reset();
    auto Input=[](UMaterialExpressionCustom* Node,const TCHAR* Key,UMaterialExpression* Expr) {
        FCustomInput Field;
        Field.InputName=FName(Key);
        Field.Input.Connect(0,Expr);
        Node->Inputs.Add(Field);
    };
    auto* ExtraUnit=NewObject<UMaterialExpressionScalarParameter>(Mat);
    ExtraUnit->ParameterName=TEXT("UseAuxiliaryId");
    ExtraUnit->DefaultValue=0.f;
    Mat->Expressions.Add(ExtraUnit);
    Input(Lookup,TEXT("ExtraPlate"),ExtraUnit);
    Input(Lookup,TEXT("BoardUV"),Coords);
    Input(Lookup,TEXT("SheetRow"),Page);
    Lookup->OutputType=CMOT_Float2;
    // Fixed 113 line plate on the nose. The two sides independently
    // select the current destination or the Zushi exhibit / local.
    Lookup->Code=TEXT("float2 q=BoardUV; float row=floor(SheetRow+0.5);")
        TEXT("bool side=q.x>0.75 && q.y>0.50 && q.y<0.625;")
        TEXT("if(ExtraPlate>0.5 && q.x>0.75 && q.y>0.125 && q.y<0.234){float2 v=q*float2(4096.0,2048.0);")
        TEXT("float2 dst=v.x<3488.0 ? float2(3590.0,503.0)+(v-float2(3100.0,274.0))*float2(434.0/372.0,98.0/184.0) : ")
        TEXT("float2(3590.0,616.0)+(v-float2(3504.0,272.0))*float2(434.0/560.0,142.0/200.0);")
        TEXT("return dst/float2(4096.0,2048.0);}")
        TEXT("if(q.x>0.75 && !side) return q;")
        TEXT("if(row==11.0 || row==12.0)return q+float2(0.0,(row-11.0)*0.125);")
        TEXT("if(row==9.0 || row==10.0){float2 pix=q*float2(4096.0,2048.0);")
        TEXT("if(q.x<0.313)return (float2(3084.0,row==10.0?1810.0:1548.0)+(pix-float2(12.0,20.0))*(2.0/3.0))/float2(4096.0,2048.0);")
        TEXT("if(pix.x>=2760.0)return (float2(row==10.0?3450.0:3084.0,1712.0)+pix-float2(2768.0,164.0))/float2(4096.0,2048.0);return q;}")
        TEXT("if(row<0.0 || row>8.0) return float2(0.94,0.94);")
        TEXT("if(row==8.0 || row==0.0)return q;")
        TEXT("if(side)q-=float2(0.4375,0.5);")
        TEXT("return q+float2(0.0,row*0.125);");
    Mat->Expressions.Add(Lookup);
    auto* Tex=NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat);
    Tex->ParameterName=TEXT("Headboard");
    Tex->Texture=Sheet;
    Tex->SamplerType=SAMPLERTYPE_Color;
    Tex->Coordinates.Expression=Lookup;
    Mat->Expressions.Add(Tex);
    auto* Light=NewObject<UMaterialExpressionCustom>(Mat);
    Light->Inputs.Reset();
    Input(Light,TEXT("SourceRGB"),Tex);
    Input(Light,TEXT("BoardUV"),Coords);
    Light->OutputType=CMOT_Float3;
    // The printed blinds and fixed ID plates should stay visible with the
    // vehicle lights on, while the two LED groups have a brighter diode core.
    Light->Code=TEXT("float u=BoardUV.x;return SourceRGB*((u<0.313 || (u>0.516 && u<0.75)) ? 1.49 : 0.97);");
    Mat->Expressions.Add(Light);
    Mat->EmissiveColor.Expression=Light;
    Mat->PreEditChange(nullptr);
    Mat->PostEditChange();
    return SaveAssetPackage(Pkg,Mat)?Mat:nullptr;
}

int32 ImportArt(const FString& Params) {
    const auto Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Art"));
    if (FParse::Param(*Params,TEXT("OTFleetBasis"))) return OTAuditFleetBasis(Params);
    if (FParse::Param(*Params,TEXT("OTAudio"))) return ImportAudio(Root/TEXT("Staging"),Params);
    auto Tex = [&](const FString& N, bool bNormal = false, bool bMask = false) {
        return ImportPngTexture(Root / TEXT("Textures") / (N + TEXT(".png")), TEXT("T_OT_") + N, bNormal, bMask);
    };
    if (FParse::Param(*Params,TEXT("OTBranchPanels"))) {
        if (!Tex(TEXT("EastPanels")) || !Tex(TEXT("WestPanels")) || !Tex(TEXT("PlatformPanels")))return 1;
        UE_LOG(LogTemp,Display,TEXT("OTArt imported new station atlases, including the Abiko junction at Narita"));
        return 0;
    }
    if (FParse::Param(*Params,TEXT("OTMeijiPanel"))) {
        if(!Tex(TEXT("Sotokyu0Panels")))return 1;
        UE_LOG(LogTemp,Display,TEXT("OTArt imported Sotokyu0Panels"));
        return 0;
    }
    if (FParse::Param(*Params,TEXT("OTShinetsuPanels"))) {
        for(int I=0;I<3;++I)if(!Tex(FString::Printf(TEXT("Shinetsu%dPanels"),I)) ||
            !Tex(FString::Printf(TEXT("Sotokyu%dPanels"),I)))return 1;
        for(int I=0;I<31;++I)if(!Tex(FString::Printf(TEXT("Tokaido%dPanels"),I)))return 1;
        return 0;
    }
    if(FParse::Param(*Params,TEXT("OTGlazing")))
        return BuildSurface(TEXT("M_OT_Glass"),nullptr)?0:1;
    if(FParse::Param(*Params,TEXT("OTRegionalPaint"))) {
        auto Existing=[](const TCHAR* Text){
            return LoadObject<UTexture2D>(nullptr,*FString::Printf(
                TEXT("/Game/OT/Textures/T_OT_%s.T_OT_%s"),Text,Text));
        };
        auto* Albedo=Existing(TEXT("Regional_BC"));
        auto* Normal=Existing(TEXT("Regional_N"));
        auto* Packed=Existing(TEXT("Regional_ORM"));
        auto* Sky=Existing(TEXT("Fleet_Refl"));
        if(!Albedo || !Normal || !Packed || !Sky)return 1;
        auto* Shell=Existing(TEXT("Fleet_BC"));
        auto* Dent=Existing(TEXT("Fleet_N"));
        auto* Finish=Existing(TEXT("Fleet_ORM"));
        if(!Shell || !Dent || !Finish)return 1;
        return CreatePbrMasterMaterial(Albedo,Normal,Packed,true,false,Sky,true) &&
            CreatePbrMasterMaterial(Shell,Dent,Finish,true,false,Sky)?0:1;
    }
    if (FParse::Param(*Params,TEXT("OTRegionalPanels"))) {
        if (!Tex(TEXT("SotetsuPanels")) || !Tex(TEXT("HapiPanels")))return 1;
        UE_LOG(LogTemp,Display,TEXT("OTArt imported two regional station atlases"));
        return 0;
    }
    UMaterialInterface* Leaf=nullptr;
    UMaterialInterface* Headboard=nullptr;
    UMaterialInterface* StationPanel=nullptr;
    UMaterialInterface* Regional=nullptr;
    if (FParse::Param(*Params,TEXT("OTRegional"))) {
        auto* Map=Tex(TEXT("Regional_BC"));
        auto* Normal=Tex(TEXT("Regional_N"),true);
        auto* Mask=Tex(TEXT("Regional_ORM"),false,true);
        auto* Env=LoadObject<UTexture2D>(nullptr,TEXT("/Game/OT/Textures/T_OT_Fleet_Refl.T_OT_Fleet_Refl"));
        if(!Map || !Normal || !Mask || !Env)return 1;
        Regional=CreatePbrMasterMaterial(Map,Normal,Mask,true,false,Env,true);
        if(!Regional)return 1;
    }
    if (FParse::Param(*Params,TEXT("OTLeaf"))) {
        Leaf=MakeLeafMaterial(Tex(TEXT("RailwayFlora")));
        if (!Leaf)return 1;
    }
    if (FParse::Param(*Params,TEXT("OTBoards")) || FParse::Param(*Params,TEXT("OTSurfaces"))) {
        Headboard=MakeHeadboard(Tex(TEXT("CarSigns")));
        auto* Sheet=Tex(TEXT("PlatformPanels"));
        if (!Sheet || !Headboard || !Tex(TEXT("SobuBoards")))return 1;
        StationPanel=BuildSurface(TEXT("M_OT_StationPanel"),Sheet);
        if(!StationPanel)return 1;
    }
    if (FParse::Param(*Params, TEXT("OTSurfaces"))) {
        UTexture2D* BC = Tex(TEXT("Fleet_BC"));
        UTexture2D* Normal = Tex(TEXT("Fleet_N"), true);
        UTexture2D* Mask = Tex(TEXT("Fleet_ORM"), false, true);
        UTexture2D* Clear = Tex(TEXT("SkyClear"));
        UTexture2D* Reflected = Tex(TEXT("Fleet_Refl"));
        if (!Reflected) return 1;
        if (!BC || !Normal || !Mask || !Clear || !Tex(TEXT("SkyOvercast")) || !Tex(TEXT("SkySunset"))) return 1;
        if (!CreatePbrMasterMaterial(BC, Normal, Mask, true) || !CreatePbrMasterMaterial(BC, Normal, Mask, true, true) ||
            !CreatePbrMasterMaterial(BC, Normal, Mask, true, false, Reflected) ||
            !BuildSurface(TEXT("M_OT_Panorama"), Clear) || !BuildSurface(TEXT("M_OT_Glass"), nullptr)) return 1;
    }
    if (FParse::Param(*Params,TEXT("OTCoat"))) {
        auto Existing=[](const TCHAR* Id) {
            return LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/OT/Textures/T_OT_Fleet_%s.T_OT_Fleet_%s"),Id,Id));
        };
        auto* BC=Existing(TEXT("BC"));
        auto* Normal=Existing(TEXT("N"));
        auto* Mask=Existing(TEXT("ORM"));
        auto* Reflection=Existing(TEXT("Refl"));
        if (!BC || !Normal || !Mask || !Reflection ||
            !CreatePbrMasterMaterial(BC,Normal,Mask,true,false,Reflection)) return 1;
    }
    auto* Body = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OT/Materials/M_OT_Enamel.M_OT_Enamel"));
    auto* Glass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OT/Materials/M_OT_Glass.M_OT_Glass"));
    auto* Sky = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OT/Materials/M_OT_Panorama.M_OT_Panorama"));
    auto* Coachwork=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_Coachwork.M_OT_Coachwork"));
    if (!Body || !Glass || !Sky || !Coachwork) return 1;
    auto Folder = Root / TEXT("Export");
    FString Filter;
    FParse::Value(*Params, TEXT("OTFilter="), Filter, false);
    TArray<FString> Prefixes;
    Filter.ParseIntoArray(Prefixes,TEXT(","),true);
    TArray<FString> MeshFiles;
    IFileManager::Get().FindFiles(MeshFiles, *(Folder / TEXT("*_L0.fbx")), true, false);
    MeshFiles.Sort();
    TSet<FString> Matched;
    int32 Count = 0;
    for (const auto& File : MeshFiles) {
        const FString Name = File.LeftChop(7);
        if (Prefixes.Num() && !Prefixes.ContainsByPredicate([&](const FString& P){return Name.StartsWith(P);})) continue;
        auto* Parent=Name==TEXT("Sky")?Sky:Body;
        if (Name.StartsWith(TEXT("R521_")) || Name.StartsWith(TEXT("R113_")) || Name.StartsWith(TEXT("RE217_")) || Name.StartsWith(TEXT("RE235_")))
            Parent=Coachwork;
        if (Name.StartsWith(TEXT("LandLeaf"))) {
            if(!Leaf) Leaf=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_Leaf.M_OT_Leaf"));
            if (!Leaf)return 1;
            Parent=Leaf;
        }
        if (Name.StartsWith(TEXT("R")) && (Name.EndsWith(TEXT("_Signs")) || Name.EndsWith(TEXT("_Side")))) {
            if (!Headboard)Headboard=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_Headboard.M_OT_Headboard"));
            if (!Headboard)return 1;
            Parent=Headboard;
        }
        if (Name==TEXT("LandTamaWater")) {
            auto* Dome=LoadObject<UTexture2D>(nullptr,TEXT("/Game/OT/Textures/T_OT_SkyClear.T_OT_SkyClear"));
            Parent=BuildSurface(TEXT("M_OT_River"),Dome);
            if(!Parent)return 1;
        }
        if (Name==TEXT("LandStationName")) {
            if(!StationPanel) StationPanel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_StationPanel.M_OT_StationPanel"));
            if(!StationPanel)return 1;
            Parent=StationPanel;
        }
        if(Name.StartsWith(TEXT("MeetT")) || Name.StartsWith(TEXT("MeetS")) ||
           Name.StartsWith(TEXT("R521_")) || Name.StartsWith(TEXT("HF_")) ||
           Name.StartsWith(TEXT("JR521_")) || Name.StartsWith(TEXT("IR521_")) ||
           Name.StartsWith(TEXT("RSO_")) || Name==TEXT("Cab521")) {
            if(!Regional)Regional=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_Regional.M_OT_Regional"));
            if(!Regional)return 1;
            Parent=Regional;
        }
        if (!ImportMesh(Folder,Name,Parent,Glass))return 1;
        for (const auto& Prefix:Prefixes) if (Name.StartsWith(Prefix)) Matched.Add(Prefix);
        ++Count;
    }
    if (Matched.Num()!=Prefixes.Num()) return 1;
    UE_LOG(LogTemp, Display, TEXT("OTArt imported %d meshes"), Count);
    return Count > 0 ? 0 : 1;
}
