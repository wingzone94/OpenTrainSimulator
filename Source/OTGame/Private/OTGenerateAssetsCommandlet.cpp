#include "OTGenerateAssetsCommandlet.h"

#if WITH_EDITOR
#include "AssetRegistryModule.h"
#include "AssetImportTask.h"
#include "Factories/FbxFactory.h"
#include "Factories/FbxImportUI.h"
#include "Factories/FbxStaticMeshImportData.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "Materials/MaterialExpressionPixelDepth.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionReflectionVectorWS.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionTwoSidedSign.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionPreSkinnedPosition.h"
#include "Materials/MaterialExpressionPreSkinnedNormal.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "StaticMeshResources.h"
#include "Sound/SoundWave.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAppendVector.h"
#include "Materials/MaterialExpressionClamp.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Modules/ModuleManager.h"
#include "RawMesh.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include <cmath>

namespace {

bool SaveAssetPackage(UPackage* Pkg, UObject* Asset) {
	if (!Pkg || !Asset) return false;
	FAssetRegistryModule::AssetCreated(Asset);
	Asset->MarkPackageDirty();
	const FString Filename = FPackageName::LongPackageNameToFilename(Pkg->GetName(), FPackageName::GetAssetPackageExtension());
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename), true);
	return UPackage::SavePackage(Pkg, Asset, RF_Public | RF_Standalone, *Filename, GError, nullptr, false, true, SAVE_NoError);
}

UTexture2D* ImportPngTexture(const FString& PngPath, const FString& AssetName, bool bNormal, bool bMask) {
	TArray<uint8> Compressed;
	if (!FFileHelper::LoadFileToArray(Compressed, *PngPath)) {
		UE_LOG(LogTemp, Error, TEXT("OTGen: Failed to read %s"), *PngPath);
		return nullptr;
	}
	IImageWrapperModule& ImgMod = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
	TSharedPtr<IImageWrapper> Wrapper = ImgMod.CreateImageWrapper(EImageFormat::PNG);
	if (!Wrapper.IsValid() || !Wrapper->SetCompressed(Compressed.GetData(), Compressed.Num())) {
		UE_LOG(LogTemp, Error, TEXT("OTGen: Invalid PNG %s"), *PngPath);
		return nullptr;
	}
	TArray<uint8> RawBGRA;
	if (!Wrapper->GetRaw(ERGBFormat::BGRA, 8, RawBGRA)) {
		UE_LOG(LogTemp, Error, TEXT("OTGen: Failed decode PNG %s"), *PngPath);
		return nullptr;
	}

	const FString PkgName = FString::Printf(TEXT("/Game/OT/Textures/%s"), *AssetName);
	UPackage* Pkg = CreatePackage(*PkgName);
	UTexture2D* Tex = NewObject<UTexture2D>(Pkg, *AssetName, RF_Public | RF_Standalone);
	Tex->Source.Init(Wrapper->GetWidth(), Wrapper->GetHeight(), 1, 1, TSF_BGRA8, RawBGRA.GetData());
	Tex->MipGenSettings = TMGS_FromTextureGroup;
    // One shared 2k colour atlas contains the instruments. Avoid blurry gauges at spawn.
    if (AssetName == TEXT("T_OT_Fleet_BC")) {
        Tex->NeverStream = true;
        Tex->MipGenSettings = TMGS_Sharpen2;
    }
	if (bNormal) {
		Tex->SRGB = false;
		Tex->CompressionSettings = TC_Normalmap;
		Tex->LODGroup = TEXTUREGROUP_WorldNormalMap;
	} else if (bMask) {
		Tex->SRGB = false;
		Tex->CompressionSettings = TC_Masks;
		Tex->LODGroup = TEXTUREGROUP_World;
	} else {
		Tex->SRGB = true;
		Tex->CompressionSettings = TC_Default;
		Tex->LODGroup = TEXTUREGROUP_World;
	}
    if (AssetName==TEXT("T_OT_CarSigns") || AssetName==TEXT("T_OT_SobuBoards") || AssetName==TEXT("T_OT_PlatformPanels")
        || AssetName==TEXT("T_OT_SotetsuPanels") || AssetName==TEXT("T_OT_HapiPanels")
        || AssetName==TEXT("T_OT_EastPanels") || AssetName==TEXT("T_OT_WestPanels")
        || AssetName.StartsWith(TEXT("T_OT_Shinetsu"))) {
        // One block-compressed atlas per sign family. Each is shared by all instances.
        // Retain all mips so distant headboards resolve to stable strokes.
        Tex->MaxTextureSize=4096;
        Tex->MipGenSettings=TMGS_Sharpen1;
        Tex->NeverStream=true;
        Tex->CompressionNoAlpha=true;
        Tex->AddressX=TA_Clamp;
        Tex->AddressY=TA_Clamp;
    }
    if (AssetName==TEXT("T_OT_RailwayFlora")) {
        // Preserve the fraction of visible pixels when mips are built. The
        // artist's atlas already contains padding around each branch.
        Tex->AlphaCoverageThresholds=FVector4(0,0,0,.358f);
        Tex->MipGenSettings=TMGS_Sharpen1;
    }
	Tex->UpdateResource();
	Tex->PostEditChange();
	if (!SaveAssetPackage(Pkg, Tex)) {
		UE_LOG(LogTemp, Error, TEXT("OTGen: Failed to save texture %s"), *PkgName);
		return nullptr;
	}
	UE_LOG(LogTemp, Display, TEXT("OTGen: Saved texture %s (%dx%d)"), *PkgName, Wrapper->GetWidth(), Wrapper->GetHeight());
	return Tex;
}

// The weathering is kept in Tools/RailArt/railway_*.hlsl, so that it can be tuned
// without building the editor.
static FString RailwayCode(const TCHAR* Part) {
	FString Text;
	FFileHelper::LoadFileToString(Text,*(FPaths::ProjectDir()/TEXT("Tools/RailArt")/FString::Printf(TEXT("railway_%s.hlsl"),Part)));
	return Text;
}

UMaterial* CreatePbrMasterMaterial(UTexture2D* DefaultBC, UTexture2D* DefaultN, UTexture2D* DefaultORM, bool bFleet = false, bool bBed = false, UTexture2D* Reflection = nullptr, bool bRegional = false) {
	const FString Name = bRegional ? TEXT("M_OT_Regional") : Reflection ? TEXT("M_OT_Coachwork") : bBed ? TEXT("M_OT_TrackBed") : bFleet ? TEXT("M_OT_Enamel") : TEXT("M_OT_PBR_Master");
    const FString PkgName = TEXT("/Game/OT/Materials/") + Name;
	UPackage* Pkg = CreatePackage(*PkgName);
	UMaterial* Mat = NewObject<UMaterial>(Pkg, *Name, RF_Public | RF_Standalone);
	Mat->bUsedWithInstancedStaticMeshes = true;
	Mat->bUsedWithStaticLighting = true;
	Mat->MaterialDomain = MD_Surface;
	Mat->BlendMode = BLEND_Opaque;
	Mat->SetShadingModel(MSM_DefaultLit);

	auto AddExpr = [&](auto* Expr) {
		Mat->Expressions.Add(Expr);
		return Expr;
	};

	// UV Tiling: TexCoord * Append(UVScaleU, UVScaleV)
	auto* UVCoord = AddExpr(NewObject<UMaterialExpressionTextureCoordinate>(Mat));
	auto* ScaleU = AddExpr(NewObject<UMaterialExpressionScalarParameter>(Mat));
	ScaleU->ParameterName = TEXT("UVScaleU");
	ScaleU->DefaultValue = 1.0f;
	auto* ScaleV = AddExpr(NewObject<UMaterialExpressionScalarParameter>(Mat));
	ScaleV->ParameterName = TEXT("UVScaleV");
	ScaleV->DefaultValue = 1.0f;
	auto* ScaleVec = AddExpr(NewObject<UMaterialExpressionAppendVector>(Mat));
	ScaleVec->A.Expression = ScaleU;
	ScaleVec->B.Expression = ScaleV;
	auto* TiledUV = AddExpr(NewObject<UMaterialExpressionMultiply>(Mat));
	TiledUV->A.Expression = UVCoord;
	TiledUV->B.Expression = ScaleVec;

	// Wetness parameter (0=dry, 1=rain-soaked)
	auto* Wetness = AddExpr(NewObject<UMaterialExpressionScalarParameter>(Mat));
	Wetness->ParameterName = TEXT("Wetness");
	Wetness->DefaultValue = 0.0f;

	// BaseColor: BaseColorTex * Tint * Lerp(1.0, 0.72, Wetness)
	auto* BCTex = AddExpr(NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat));
	BCTex->ParameterName = TEXT("BaseColorTex");
	BCTex->Texture = DefaultBC;
	BCTex->SamplerType = SAMPLERTYPE_Color;
	BCTex->Coordinates.Expression = TiledUV;

	auto* Tint = AddExpr(NewObject<UMaterialExpressionVectorParameter>(Mat));
	Tint->ParameterName = TEXT("Tint");
	Tint->DefaultValue = FLinearColor::White;

	auto* BCWithTint = AddExpr(NewObject<UMaterialExpressionMultiply>(Mat));
	BCWithTint->A.Expression = BCTex;
	BCWithTint->B.Expression = Tint;

	auto* ConstOne = AddExpr(NewObject<UMaterialExpressionConstant>(Mat));
	ConstOne->R = 1.0f;
	auto* ConstWetDark = AddExpr(NewObject<UMaterialExpressionConstant>(Mat));
	ConstWetDark->R = 0.72f;
	auto* WetDarkLerp = AddExpr(NewObject<UMaterialExpressionLinearInterpolate>(Mat));
	WetDarkLerp->A.Expression = ConstOne;
	WetDarkLerp->B.Expression = ConstWetDark;
	WetDarkLerp->Alpha.Expression = Wetness;

	auto* FinalBC = AddExpr(NewObject<UMaterialExpressionMultiply>(Mat));
	FinalBC->A.Expression = BCWithTint;
	FinalBC->B.Expression = WetDarkLerp;
	Mat->BaseColor.Expression = FinalBC;

	// Normal map (tangent space)
	auto* NTex = AddExpr(NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat));
	NTex->ParameterName = TEXT("NormalTex");
	NTex->Texture = DefaultN;
	NTex->SamplerType = SAMPLERTYPE_Normal;
	NTex->Coordinates.Expression = TiledUV;
	Mat->Normal.Expression = NTex;

	// ORM packed mask (R=AO, G=Roughness, B=Metallic)
	auto* ORMTex = AddExpr(NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat));
	ORMTex->ParameterName = TEXT("ORMTex");
	ORMTex->Texture = DefaultORM;
	ORMTex->SamplerType = SAMPLERTYPE_Masks;
	ORMTex->Coordinates.Expression = TiledUV;

	// Ambient Occlusion <- R (output index 1 in MaterialExpressionTextureSample: 0=RGB, 1=R, 2=G, 3=B)
	Mat->AmbientOcclusion.Connect(1, ORMTex);

	// Roughness <- Clamp(Lerp(ORM.G * RoughnessScale, 0.22, Wetness), 0.18, 1.0)
	auto* RoughScale = AddExpr(NewObject<UMaterialExpressionScalarParameter>(Mat));
	RoughScale->ParameterName = TEXT("RoughnessScale");
	RoughScale->DefaultValue = 1.0f;
	auto* RoughMul = AddExpr(NewObject<UMaterialExpressionMultiply>(Mat));
	RoughMul->A.Connect(2, ORMTex);
	RoughMul->B.Expression = RoughScale;

	auto* ConstWetRough = AddExpr(NewObject<UMaterialExpressionConstant>(Mat));
	ConstWetRough->R = 0.22f;
	auto* RoughWetLerp = AddExpr(NewObject<UMaterialExpressionLinearInterpolate>(Mat));
	RoughWetLerp->A.Expression = RoughMul;
	RoughWetLerp->B.Expression = ConstWetRough;
	RoughWetLerp->Alpha.Expression = Wetness;

	auto* RoughClamp = AddExpr(NewObject<UMaterialExpressionClamp>(Mat));
	RoughClamp->MinDefault = 0.18f;
	RoughClamp->MaxDefault = 1.0f;
	RoughClamp->Input.Expression = RoughWetLerp;
	Mat->Roughness.Expression = RoughClamp;

	// Metallic <- Clamp(ORM.B * MetallicScale, 0.0, 1.0)
	auto* MetalScale = AddExpr(NewObject<UMaterialExpressionScalarParameter>(Mat));
	MetalScale->ParameterName = TEXT("MetallicScale");
	MetalScale->DefaultValue = 1.0f;
	auto* MetalMul = AddExpr(NewObject<UMaterialExpressionMultiply>(Mat));
	MetalMul->A.Connect(3, ORMTex);
	MetalMul->B.Expression = MetalScale;
	auto* MetalClamp = AddExpr(NewObject<UMaterialExpressionClamp>(Mat));
	MetalClamp->MinDefault = 0.0f;
	MetalClamp->MaxDefault = 1.0f;
	MetalClamp->Input.Expression = MetalMul;
	Mat->Metallic.Expression = MetalClamp;

	// Emissive <- EmissiveColor * EmissiveStrength
	auto* EmissiveCol = AddExpr(NewObject<UMaterialExpressionVectorParameter>(Mat));
	EmissiveCol->ParameterName = TEXT("EmissiveColor");
	EmissiveCol->DefaultValue = FLinearColor::Black;
	auto* EmissiveStr = AddExpr(NewObject<UMaterialExpressionScalarParameter>(Mat));
	EmissiveStr->ParameterName = TEXT("EmissiveStrength");
	EmissiveStr->DefaultValue = 0.0f;
	auto* EmissiveMul = AddExpr(NewObject<UMaterialExpressionMultiply>(Mat));
	EmissiveMul->A.Expression = EmissiveCol;
	EmissiveMul->B.Expression = EmissiveStr;
	Mat->EmissiveColor.Expression = EmissiveMul;
    if (bFleet) {
        // A single draw per opaque LOD. BC alpha identifies illuminated pixels only.
        auto* V = AddExpr(NewObject<UMaterialExpressionVertexColor>(Mat));
        auto* Shade = AddExpr(NewObject<UMaterialExpressionMultiply>(Mat));
        Shade->A.Expression = FinalBC;
        Shade->B.Expression = V;
        if(bRegional){
            // Blender exports the fleet's corner colours as sRGB. UE4.27's
            // mesh builder serialises the sRGB bytes and passes them through
            // the vertex factory. Decode chromatic paint once. Keep greyscale
            // contact shadows and the separate emissive mask unchanged.
            auto* Dye=AddExpr(NewObject<UMaterialExpressionCustom>(Mat));
            Dye->Inputs.Reset();
            FCustomInput In;In.InputName=TEXT("Corner");In.Input.Expression=V;
            Dye->Inputs.Add(In);
            // FinalBC and UE4's VertexColor are both float4. Preserve alpha.
            Dye->OutputType=CMOT_Float4;
            Dye->Code=TEXT("float3 c=saturate(Corner.rgb);")
                TEXT("float chroma=max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b));")
                TEXT("float3 paint=lerp(c/12.92,pow((c+0.055)/1.055,2.4),step(0.04045,c));")
                TEXT("return float4(lerp(c,paint*0.78,smoothstep(0.015,0.075,chroma)),Corner.a);");
            Shade->B.Expression=Dye;
        }
        UMaterialExpression* Coat=Shade;
        UMaterialExpression* CoatRough=RoughClamp;
        if (Reflection) {
            // Dust, rain marks and soot, worked out for each pixel from the place
            // on the car. docs/design/車両の質感.md has the measures. The local
            // position of an instance is known to the vertex shader only.
            auto Carry=[&](UMaterialExpression* E){
                AddExpr(E);
                auto* Across=AddExpr(NewObject<UMaterialExpressionVertexInterpolator>(Mat));
                Across->Input.Expression=E;
                return Across;
            };
            auto Node=[&](const FString& Code,ECustomMaterialOutputType Type){
                auto* C=AddExpr(NewObject<UMaterialExpressionCustom>(Mat));
                C->Inputs.Reset();C->Code=Code;C->OutputType=Type;
                return C;
            };
            auto Take=[](UMaterialExpressionCustom* C,const TCHAR* Key,UMaterialExpression* E){
                FCustomInput In;In.InputName=Key;In.Input.Expression=E;C->Inputs.Add(In);
            };
            auto* Place=Carry(NewObject<UMaterialExpressionPreSkinnedPosition>(Mat));
            auto* Facing=Carry(NewObject<UMaterialExpressionPreSkinnedNormal>(Mat));
            auto* Soil=Node(RailwayCode(TEXT("soil")),CMOT_Float4);
            Take(Soil,TEXT("PlaceCm"),Place);Take(Soil,TEXT("Facing"),Facing);
            auto* Soiled=Node(RailwayCode(TEXT("paint")),CMOT_Float4);
            Take(Soiled,TEXT("Paint"),Shade);Take(Soiled,TEXT("Soil"),Soil);
            Take(Soiled,TEXT("PlaceCm"),Place);Take(Soiled,TEXT("Steel"),MetalClamp);
            auto* Out=Node(TEXT("return saturate((-Facing.y-.3)*2.5);"),CMOT_Float1);
            Take(Out,TEXT("Facing"),Facing);Take(Soiled,TEXT("Face"),Out);
            for(auto* C:{Soil,Soiled})if(C->Code.IsEmpty()){UE_LOG(LogTemp,Error,TEXT("OTGen: railway_*.hlsl not found"));return nullptr;}
            Coat=Soiled;
            auto* Duller=Node(TEXT("return clamp(Gloss+Soil.z*(1.-Wet),.18,1.);"),CMOT_Float1);
            Take(Duller,TEXT("Gloss"),RoughClamp);Take(Duller,TEXT("Soil"),Soil);Take(Duller,TEXT("Wet"),Wetness);
            CoatRough=Duller;
            Mat->Roughness.Expression=CoatRough;
            // Brushed steel scatters the sky as well as mirroring it. Taken as
            // pure metal it turns black on the side away from the sun.
            auto* Bare=Node(RailwayCode(TEXT("metal")),CMOT_Float1);
            if(Bare->Code.IsEmpty()){UE_LOG(LogTemp,Error,TEXT("OTGen: railway_metal.hlsl not found"));return nullptr;}
            Take(Bare,TEXT("PlaceCm"),Place);Take(Bare,TEXT("Face"),Out);
            Take(Bare,TEXT("Steel"),MetalClamp);Take(Bare,TEXT("Soil"),Soil);
            Mat->Metallic.Expression=Bare;
            // A steel panel is never quite flat, which bends what it mirrors.
            auto* Panel=Node(RailwayCode(TEXT("panel")),CMOT_Float3);
            Take(Panel,TEXT("Flat"),NTex);Take(Panel,TEXT("PlaceCm"),Place);
            Take(Panel,TEXT("Soil"),Soil);Take(Panel,TEXT("Steel"),MetalClamp);
            Mat->Normal.Expression=Panel;
        }
        Mat->BaseColor.Expression = Coat;
        if (bBed) {
            // Screen-independent contact shadow, only on the permanent way.
            // Coordinates are rebased with the 500 m tile pool. An analytic
            // penumbra softens away from the rails. No full-screen depth pass.
            auto* Pos=AddExpr(NewObject<UMaterialExpressionWorldPosition>(Mat));
            auto* Frame=AddExpr(NewObject<UMaterialExpressionVectorParameter>(Mat));
            Frame->ParameterName=TEXT("FrontCm");Frame->DefaultValue=FLinearColor::Black;
            auto* Bearing=AddExpr(NewObject<UMaterialExpressionVectorParameter>(Mat));
            Bearing->ParameterName=TEXT("Axis");Bearing->DefaultValue=FLinearColor::Black;
            auto* Shadow=AddExpr(NewObject<UMaterialExpressionCustom>(Mat));
            Shadow->Inputs.Reset();
            auto Feed=[&](const TCHAR* Key,UMaterialExpression* E){
                FCustomInput In;In.InputName=Key;In.Input.Expression=E;Shadow->Inputs.Add(In);
            };
            Feed(TEXT("Underpaint"),Shade);Feed(TEXT("WorldCm"),Pos);
            Feed(TEXT("Train"),Frame);Feed(TEXT("Fore"),Bearing);
            Shadow->OutputType=CMOT_Float3;
            Shadow->Code=TEXT("float2 p=(WorldCm.xy-Train.xy)*.01;")
                TEXT("float a=-dot(p,Fore.xy);float b=dot(p,float2(-Fore.y,Fore.x));")
                TEXT("float l=min(a-.23,Train.z-a-.23);")
                TEXT("float body=smoothstep(-.39,.85,l)*(1.-smoothstep(.91,1.91,abs(b)));")
                TEXT("float wheel=(1.-smoothstep(.7,1.64,abs(abs(frac((a+10.)*.05)*20.-10.)-2.95)));")
                TEXT("float soft=smoothstep(-1.1,1.25,l)*(1.-smoothstep(.46,2.28,abs(b-.29)));")
                TEXT("float occ=saturate((.58*body+.24*soft+.087*body*wheel)*Fore.z);")
                TEXT("return Underpaint.rgb*(1.-occ*float3(1.,.982,.933));");
            Mat->BaseColor.Expression=Shadow;
        }
        auto* Glow = AddExpr(NewObject<UMaterialExpressionMultiply>(Mat));
        Glow->A.Expression = BCTex;
        Glow->B.Connect(4, BCTex);
        auto* Power = AddExpr(NewObject<UMaterialExpressionMultiply>(Mat));
        Power->A.Expression = Glow;
        Power->B.Expression = EmissiveStr;
        Mat->EmissiveColor.Expression = Power;
        EmissiveStr->DefaultValue = 1.24f;
        if (!Reflection && !bBed) {
            // Bake direct and bounced fixture light on fixed infrastructure.
            // Untouched enamel meshes have opaque white alpha. No extra texture
            // samples or movable light lists in the forward pass.
            auto* Practical=AddExpr(NewObject<UMaterialExpressionCustom>(Mat));
            Practical->Inputs.Reset();
            FCustomInput P; P.InputName=TEXT("Lamp");P.Input.Expression=Power;
            Practical->Inputs.Add(P);
            FCustomInput B; B.InputName=TEXT("Paint");B.Input.Expression=Shade;
            Practical->Inputs.Add(B);
            FCustomInput A; A.InputName=TEXT("UnlitFraction");A.Input.Connect(4,V);
            Practical->Inputs.Add(A);
            Practical->OutputType=CMOT_Float3;
            Practical->Code=TEXT("return Lamp.rgb + Paint.rgb * float3(0.87,0.92,0.97) * (1.-saturate(UnlitFraction));");
            Mat->Expressions.AddUnique(Practical);
            Mat->EmissiveColor.Expression=Practical;
        }
        if (Reflection) {
            // Only the principal stock uses this lobe. Platform, scenery and
            // instruments still use the plain atlas without a probe fetch.
            auto* Ray=AddExpr(NewObject<UMaterialExpressionReflectionVectorWS>(Mat));
            auto* F=AddExpr(NewObject<UMaterialExpressionFresnel>(Mat));
            F->BaseReflectFraction=0.04f;
            F->Exponent=4.8f;
            auto* Env=AddExpr(NewObject<UMaterialExpressionTextureObjectParameter>(Mat));
            Env->Texture=Reflection;
            Env->SamplerType=SAMPLERTYPE_Color;
            Env->ParameterName=TEXT("Environment");
            auto* State=AddExpr(NewObject<UMaterialExpressionVectorParameter>(Mat));
            State->ParameterName=TEXT("ProbeLight");
            State->DefaultValue=FLinearColor::White;
            auto* Finish=AddExpr(NewObject<UMaterialExpressionCustom>(Mat));
            Finish->Inputs.Reset();
            auto Feed=[&](const TCHAR* Key,UMaterialExpression* E) {
                FCustomInput In; In.InputName=Key; In.Input.Expression=E; Finish->Inputs.Add(In);
            };
            Feed(TEXT("ReflDir"),Ray);Feed(TEXT("Edge"),F);Feed(TEXT("EnvMap"),Env);
            Feed(TEXT("SurfaceRough"),CoatRough);
            Feed(TEXT("MaskRGB"),ORMTex);Feed(TEXT("Coat"),Coat);
            Feed(TEXT("Lit"),State);Feed(TEXT("GlowRGB"),Power);
            Finish->OutputType=CMOT_Float3;
            // Lacquer over regional paint shows a clearer horizon at grazing angles.
            const FString Lobe=bRegional
                ? TEXT("float3 spec=lerp(float3(0.044,0.044,0.044),Coat.rgb*0.76,metal);float3 f=spec+(1.0-spec)*Edge*0.36;")
                : TEXT("float3 spec=lerp(float3(0.032,0.032,0.032),Coat.rgb*0.72,metal);float3 f=spec+(1.0-spec)*Edge*0.23;");
            Finish->Code=FString(TEXT("float2 uv=float2(atan2(ReflDir.y,ReflDir.x)*0.159154943,0.5-0.499*ReflDir.z);")
                TEXT("float metal=MaskRGB.b; float rough=max(SurfaceRough,0.21+0.11*metal);")
                TEXT("float3 bounce=Texture2DSampleBias(EnvMap,EnvMapSampler,uv,rough*6.0).rgb;")
                TEXT("float visible=saturate((0.60-rough)*3.15)*saturate((0.68-MaskRGB.g)*4.0);"))
                +Lobe+TEXT("return GlowRGB.rgb+Lit.rgb*f*bounce*visible*MaskRGB.r;");
            Mat->EmissiveColor.Expression=Finish;
        }
    }

	Mat->PreEditChange(nullptr);
	Mat->PostEditChange();
	if (!SaveAssetPackage(Pkg, Mat)) {
		UE_LOG(LogTemp, Error, TEXT("OTGen: Failed to save material %s"), *PkgName);
		return nullptr;
	}
	UE_LOG(LogTemp, Display, TEXT("OTGen: Saved PBR Master Material %s"), *PkgName);
	return Mat;
}

// Simple procedural mesh builder writing into UE4 FRawMesh (all coords in cm)
struct FMeshBuilder {
	FRawMesh Raw;

	int32 AddVert(const FVector& P) {
		return Raw.VertexPositions.Add(P);
	}

	void AddTri(int32 A, int32 B, int32 C, const FVector2D& UA, const FVector2D& UB, const FVector2D& UC) {
		Raw.WedgeIndices.Add(A);
		Raw.WedgeIndices.Add(B);
		Raw.WedgeIndices.Add(C);
		Raw.WedgeTexCoords[0].Add(UA);
		Raw.WedgeTexCoords[0].Add(UB);
		Raw.WedgeTexCoords[0].Add(UC);
		Raw.FaceMaterialIndices.Add(0);
		Raw.FaceSmoothingMasks.Add(0);
	}

	void AddQuad(const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3, float URepeat = 1.f, float VRepeat = 1.f) {
		const int32 V0 = AddVert(P0);
		const int32 V1 = AddVert(P1);
		const int32 V2 = AddVert(P2);
		const int32 V3 = AddVert(P3);
		AddTri(V0, V1, V2, FVector2D(0, 0), FVector2D(URepeat, 0), FVector2D(URepeat, VRepeat));
		AddTri(V0, V2, V3, FVector2D(0, 0), FVector2D(URepeat, VRepeat), FVector2D(0, VRepeat));
	}

	// Extrude a closed 2D cross-section (Y, Z) along X in [X0, X1] with world-metric UVs
	void AddExtrudedProfile(const TArray<FVector2D>& Profile, float X0, float X1, float UVScaleCm = 200.f) {
		const int32 N = Profile.Num();
		const float ULen = (X1 - X0) / UVScaleCm;
		float VAcc = 0.f;
		for (int32 i = 0; i < N; ++i) {
			const FVector2D& A = Profile[i];
			const FVector2D& B = Profile[(i + 1) % N];
			const float SegLen = FVector2D::Distance(A, B) / UVScaleCm;
			const FVector P0(X0, A.X, A.Y);
			const FVector P1(X1, A.X, A.Y);
			const FVector P2(X1, B.X, B.Y);
			const FVector P3(X0, B.X, B.Y);
			const int32 I0 = AddVert(P0), I1 = AddVert(P1), I2 = AddVert(P2), I3 = AddVert(P3);
			AddTri(I0, I1, I2, FVector2D(0, VAcc), FVector2D(ULen, VAcc), FVector2D(ULen, VAcc + SegLen));
			AddTri(I0, I2, I3, FVector2D(0, VAcc), FVector2D(ULen, VAcc + SegLen), FVector2D(0, VAcc + SegLen));
			VAcc += SegLen;
		}
		// Simple fan end caps
		FVector2D Center(0, 0);
		for (const auto& P : Profile) Center += P;
		Center /= float(N);
		for (int32 i = 0; i < N; ++i) {
			const FVector2D& A = Profile[i];
			const FVector2D& B = Profile[(i + 1) % N];
			int32 C0 = AddVert(FVector(X0, Center.X, Center.Y));
			int32 A0 = AddVert(FVector(X0, A.X, A.Y));
			int32 B0 = AddVert(FVector(X0, B.X, B.Y));
			AddTri(C0, B0, A0, FVector2D(0.5f, 0.5f), FVector2D(B.X / UVScaleCm, B.Y / UVScaleCm), FVector2D(A.X / UVScaleCm, A.Y / UVScaleCm));

			int32 C1 = AddVert(FVector(X1, Center.X, Center.Y));
			int32 A1 = AddVert(FVector(X1, A.X, A.Y));
			int32 B1 = AddVert(FVector(X1, B.X, B.Y));
			AddTri(C1, A1, B1, FVector2D(0.5f, 0.5f), FVector2D(A.X / UVScaleCm, A.Y / UVScaleCm), FVector2D(B.X / UVScaleCm, B.Y / UVScaleCm));
		}
	}

	void AddBox(const FVector& Min, const FVector& Max, float UVScaleCm = 100.f) {
		const float LX = (Max.X - Min.X) / UVScaleCm;
		const float LY = (Max.Y - Min.Y) / UVScaleCm;
		const float LZ = (Max.Z - Min.Z) / UVScaleCm;
		// Top (+Z), Bottom (-Z)
		AddQuad({Min.X, Min.Y, Max.Z}, {Max.X, Min.Y, Max.Z}, {Max.X, Max.Y, Max.Z}, {Min.X, Max.Y, Max.Z}, LX, LY);
		AddQuad({Min.X, Max.Y, Min.Z}, {Max.X, Max.Y, Min.Z}, {Max.X, Min.Y, Min.Z}, {Min.X, Min.Y, Min.Z}, LX, LY);
		// Front (+X), Back (-X)
		AddQuad({Max.X, Min.Y, Min.Z}, {Max.X, Max.Y, Min.Z}, {Max.X, Max.Y, Max.Z}, {Max.X, Min.Y, Max.Z}, LY, LZ);
		AddQuad({Min.X, Max.Y, Min.Z}, {Min.X, Min.Y, Min.Z}, {Min.X, Min.Y, Max.Z}, {Min.X, Max.Y, Max.Z}, LY, LZ);
		// Right (+Y), Left (-Y)
		AddQuad({Max.X, Max.Y, Min.Z}, {Min.X, Max.Y, Min.Z}, {Min.X, Max.Y, Max.Z}, {Max.X, Max.Y, Max.Z}, LX, LZ);
		AddQuad({Min.X, Min.Y, Min.Z}, {Max.X, Min.Y, Min.Z}, {Max.X, Min.Y, Max.Z}, {Min.X, Min.Y, Max.Z}, LX, LZ);
	}

	void AddCylinderY(const FVector& Center, float Radius, float HalfLenY, int32 Segs = 12) {
		for (int32 i = 0; i < Segs; ++i) {
			const float A0 = 2.f * PI * float(i) / float(Segs);
			const float A1 = 2.f * PI * float(i + 1) / float(Segs);
			const FVector P0(Center.X + Radius * FMath::Cos(A0), Center.Y - HalfLenY, Center.Z + Radius * FMath::Sin(A0));
			const FVector P1(Center.X + Radius * FMath::Cos(A1), Center.Y - HalfLenY, Center.Z + Radius * FMath::Sin(A1));
			const FVector P2(Center.X + Radius * FMath::Cos(A1), Center.Y + HalfLenY, Center.Z + Radius * FMath::Sin(A1));
			const FVector P3(Center.X + Radius * FMath::Cos(A0), Center.Y + HalfLenY, Center.Z + Radius * FMath::Sin(A0));
			AddQuad(P0, P1, P2, P3, 0.5f, 0.5f);
			int32 CL = AddVert(FVector(Center.X, Center.Y - HalfLenY, Center.Z));
			AddTri(CL, AddVert(P1), AddVert(P0), FVector2D(0.5f, 0.5f), FVector2D(1, 0), FVector2D(0, 0));
			int32 CR = AddVert(FVector(Center.X, Center.Y + HalfLenY, Center.Z));
			AddTri(CR, AddVert(P3), AddVert(P2), FVector2D(0.5f, 0.5f), FVector2D(0, 0), FVector2D(1, 0));
		}
	}

	UStaticMesh* BuildAndSave(const FString& AssetName, UMaterialInterface* Mat) {
		const FString PkgName = FString::Printf(TEXT("/Game/OT/Meshes/%s"), *AssetName);
		UPackage* Pkg = CreatePackage(*PkgName);
		UStaticMesh* Mesh = NewObject<UStaticMesh>(Pkg, *AssetName, RF_Public | RF_Standalone);
		Mesh->StaticMaterials.Add(FStaticMaterial(Mat, TEXT("OT_PBR_Slot")));

		FStaticMeshSourceModel& SrcModel = Mesh->AddSourceModel();
		SrcModel.BuildSettings.bRecomputeNormals = true;
		SrcModel.BuildSettings.bRecomputeTangents = true;
		SrcModel.BuildSettings.bGenerateLightmapUVs = false;
		SrcModel.BuildSettings.bUseMikkTSpace = true;
		SrcModel.SaveRawMesh(Raw);

		Mesh->Build(false);
		Mesh->PostEditChange();
		if (!SaveAssetPackage(Pkg, Mesh)) {
			UE_LOG(LogTemp, Error, TEXT("OTGen: Failed to save mesh %s"), *PkgName);
			return nullptr;
		}
		UE_LOG(LogTemp, Display, TEXT("OTGen: Saved StaticMesh %s (%d tris)"), *PkgName, Raw.FaceMaterialIndices.Num());
		return Mesh;
	}
};

void GenerateAllMeshes(UMaterialInterface* MasterMat) {
	// 1. Trapezoidal gravel ballast embankment (10m long, centered at X=0, top Z=0)
	{
		FMeshBuilder M;
		TArray<FVector2D> Prof = {{-225.f, -28.f}, {225.f, -28.f}, {165.f, 0.f}, {-165.f, 0.f}};
		M.AddExtrudedProfile(Prof, -500.f, 500.f, 180.f);
		M.BuildAndSave(TEXT("SM_OT_BallastBed"), MasterMat);
	}
	// 2. True I-profile railway rail (10m long, base Z=0, head Z=16cm)
	{
		FMeshBuilder M;
		TArray<FVector2D> Prof = {
			{-7.0f, 0.f}, {7.0f, 0.f}, {7.0f, 2.2f}, {2.0f, 3.8f},
			{2.0f, 11.5f}, {3.8f, 12.6f}, {3.8f, 15.4f}, {2.4f, 16.2f},
			{-2.4f, 16.2f}, {-3.8f, 15.4f}, {-3.8f, 12.6f}, {-2.0f, 11.5f},
			{-2.0f, 3.8f}, {-7.0f, 2.2f}
		};
		M.AddExtrudedProfile(Prof, -500.f, 500.f, 60.f);
		M.BuildAndSave(TEXT("SM_OT_RailProfile"), MasterMat);
	}
	// 3. Beveled sleeper (24cm x 234cm x 14cm)
	{
		FMeshBuilder M;
		M.AddBox({-11.f, -117.f, 0.f}, {11.f, 117.f, 12.f}, 80.f);
		M.AddBox({-8.f, -112.f, 12.f}, {8.f, 112.f, 14.f}, 80.f);
		M.BuildAndSave(TEXT("SM_OT_Sleeper"), MasterMat);
	}
	// 4. Curved concrete horseshoe tunnel arch (25m long, Y center=200cm covering both tracks Y=0 and Y=400)
	{
		FMeshBuilder M;
		const int32 Segs = 12;
		const float InnerR = 540.f;
		const float OuterR = 610.f;
		const float CenterY = 200.f;
		const float SpringZ = 220.f;
		const float X0 = -1250.f, X1 = 1250.f;
		// Straight lower tunnel side walls
		M.AddBox({X0, CenterY - OuterR, -20.f}, {X1, CenterY - InnerR, SpringZ}, 250.f);
		M.AddBox({X0, CenterY + InnerR, -20.f}, {X1, CenterY + OuterR, SpringZ}, 250.f);
		// Curved upper arch vault
		for (int32 i = 0; i < Segs; ++i) {
			const float A0 = PI * float(i) / float(Segs);
			const float A1 = PI * float(i + 1) / float(Segs);
			const FVector I0(X0, CenterY - InnerR * FMath::Cos(A0), SpringZ + InnerR * 0.88f * FMath::Sin(A0));
			const FVector I1(X0, CenterY - InnerR * FMath::Cos(A1), SpringZ + InnerR * 0.88f * FMath::Sin(A1));
			const FVector I2(X1, CenterY - InnerR * FMath::Cos(A1), SpringZ + InnerR * 0.88f * FMath::Sin(A1));
			const FVector I3(X1, CenterY - InnerR * FMath::Cos(A0), SpringZ + InnerR * 0.88f * FMath::Sin(A0));
			// Interior ceiling (facing inward/downward)
			M.AddQuad(I0, I3, I2, I1, 8.f, 1.f);
			const FVector O0(X0, CenterY - OuterR * FMath::Cos(A0), SpringZ + OuterR * 0.90f * FMath::Sin(A0));
			const FVector O1(X0, CenterY - OuterR * FMath::Cos(A1), SpringZ + OuterR * 0.90f * FMath::Sin(A1));
			const FVector O2(X1, CenterY - OuterR * FMath::Cos(A1), SpringZ + OuterR * 0.90f * FMath::Sin(A1));
			const FVector O3(X1, CenterY - OuterR * FMath::Cos(A0), SpringZ + OuterR * 0.90f * FMath::Sin(A0));
			// Exterior crown & front/back portal faces
			M.AddQuad(O0, O1, O2, O3, 8.f, 1.f);
			M.AddQuad(I0, I1, O1, O0, 1.f, 1.f);
			M.AddQuad(O3, O2, I2, I3, 1.f, 1.f);
		}
		M.BuildAndSave(TEXT("SM_OT_TunnelArch"), MasterMat);
	}
	// 5. V-shaped butterfly station platform canopy (20m segment, 6.4m wide)
	{
		FMeshBuilder M;
		TArray<FVector2D> Prof = {
			{-320.f, 38.f}, {0.f, 0.f}, {320.f, 38.f},
			{320.f, 54.f}, {0.f, 18.f}, {-320.f, 54.f}
		};
		M.AddExtrudedProfile(Prof, -1000.f, 1000.f, 200.f);
		M.BuildAndSave(TEXT("SM_OT_StationCanopy"), MasterMat);
	}
	// 6. Japanese pitched-roof house (10m x 9m, walls 5.2m, gable ridge 7.6m)
	{
		FMeshBuilder M;
		M.AddBox({-500.f, -440.f, 0.f}, {500.f, 440.f, 520.f}, 260.f);
		TArray<FVector2D> Roof = {{-510.f, 515.f}, {510.f, 515.f}, {0.f, 765.f}};
		M.AddExtrudedProfile(Roof, -540.f, 540.f, 240.f);
		M.BuildAndSave(TEXT("SM_OT_HousePitched"), MasterMat);
	}
	// 7. Organic sloped mountain/hill ridge (80m x 60m x 28m)
	{
		FMeshBuilder M;
		const FVector B0(-4000, -3000, 0), B1(4000, -3000, 0), B2(4000, 3000, 0), B3(-4000, 3000, 0);
		const FVector T0(-1600, -500, 2600), T1(1900, 300, 2900);
		M.AddQuad(B0, B1, T1, T0, 8.f, 4.f);
		M.AddQuad(B2, B3, T0, T1, 8.f, 4.f);
		const int32 IB1 = M.AddVert(B1), IB2 = M.AddVert(B2), IT1 = M.AddVert(T1);
		M.AddTri(IB1, IB2, IT1, {0, 0}, {6, 0}, {3, 4});
		const int32 IB3 = M.AddVert(B3), IB0 = M.AddVert(B0), IT0 = M.AddVert(T0);
		M.AddTri(IB3, IB0, IT0, {0, 0}, {6, 0}, {3, 4});
		M.BuildAndSave(TEXT("SM_OT_HillRidge"), MasterMat);
	}
	// 8. Tapered multi-tier tree crown + trunk (4.6m wide x 7.2m tall)
	{
		FMeshBuilder M;
		M.AddBox({-28.f, -28.f, 0.f}, {28.f, 28.f, 220.f}, 100.f);
		auto AddPyramid = [&](float Z0, float Z1, float R) {
			const FVector Apex(0, 0, Z1);
			const FVector C[4] = {{-R, -R, Z0}, {R, -R, Z0}, {R, R, Z0}, {-R, R, Z0}};
			for (int32 i = 0; i < 4; ++i) {
				M.AddTri(M.AddVert(C[i]), M.AddVert(C[(i + 1) % 4]), M.AddVert(Apex), {0, 0}, {2, 0}, {1, 2});
			}
			M.AddQuad(C[3], C[2], C[1], C[0], 2.f, 2.f);
		};
		AddPyramid(180.f, 470.f, 230.f);
		AddPyramid(360.f, 640.f, 175.f);
		AddPyramid(510.f, 750.f, 115.f);
		M.BuildAndSave(TEXT("SM_OT_TreeCrown"), MasterMat);
	}
	// 9. Railway bogie with sideframes + 4 cylindrical steel wheels (2.85m x 2.55m x 0.82m)
	{
		FMeshBuilder M;
		M.AddBox({-135.f, -124.f, 34.f}, {135.f, -104.f, 68.f}, 100.f);
		M.AddBox({-135.f, 104.f, 34.f}, {135.f, 124.f, 68.f}, 100.f);
		M.AddBox({-42.f, -108.f, 42.f}, {42.f, 108.f, 76.f}, 100.f);
		for (float WX : {-92.f, 92.f}) {
			M.AddCylinderY({WX, -56.f, 43.f}, 43.f, 8.f, 12);
			M.AddCylinderY({WX, 56.f, 43.f}, 43.f, 8.f, 12);
			M.AddCylinderY({WX, 0.f, 43.f}, 10.f, 68.f, 8);
		}
		M.BuildAndSave(TEXT("SM_OT_Bogie"), MasterMat);
	}
	// 10. Aerodynamic sloped cab front prism (E217 nose, 75cm deep x 288cm wide x 240cm tall)
	{
		FMeshBuilder M;
		// Cross-section in (X, Z) extruded across Y=[-144, +144]
		const float Y0 = -144.f, Y1 = 144.f;
		// Lower vertical front bumper + sloped upper cab windshield brow
		M.AddQuad({0, Y0, 0}, {55, Y0, 0}, {55, Y1, 0}, {0, Y1, 0}, 1.f, 2.f);
		M.AddQuad({55, Y0, 0}, {55, Y0, 110}, {55, Y1, 110}, {55, Y1, 0}, 1.f, 2.f);
		M.AddQuad({55, Y0, 110}, {22, Y0, 235}, {22, Y1, 235}, {55, Y1, 110}, 1.f, 2.f);
		M.AddQuad({22, Y0, 235}, {0, Y0, 240}, {0, Y1, 240}, {22, Y1, 235}, 1.f, 2.f);
		// Side cheeks
		for (float SideY : {Y0, Y1}) {
			const bool Flip = (SideY == Y0);
			auto QuadS = [&](FVector A, FVector B, FVector C, FVector D) {
				if (Flip) M.AddQuad(D, C, B, A, 1.f, 1.f);
				else M.AddQuad(A, B, C, D, 1.f, 1.f);
			};
			QuadS({0, SideY, 0}, {55, SideY, 0}, {55, SideY, 110}, {0, SideY, 110});
			QuadS({0, SideY, 110}, {55, SideY, 110}, {22, SideY, 235}, {0, SideY, 240});
		}
		M.BuildAndSave(TEXT("SM_OT_CarNose_E217"), MasterMat);
	}
	// 11. Angled driver cab instrument console (sloped face mapped [0..1] UVs for T_OT_CabPanel!)
	{
		FMeshBuilder M;
		// Base console box
		M.AddBox({-34.f, -114.f, 0.f}, {34.f, 114.f, 38.f}, 100.f);
		// Sloped gauge face facing driver (-X) with exact 0..1 UVs
		const FVector G0(-34.f, -84.f, 38.f);
		const FVector G1(-34.f, -16.f, 38.f);
		const FVector G2(-14.f, -16.f, 64.f);
		const FVector G3(-14.f, -84.f, 64.f);
		const int32 I0 = M.AddVert(G0), I1 = M.AddVert(G1), I2 = M.AddVert(G2), I3 = M.AddVert(G3);
		M.AddTri(I0, I1, I2, {0.f, 1.f}, {1.f, 1.f}, {1.f, 0.f});
		M.AddTri(I0, I2, I3, {0.f, 1.f}, {1.f, 0.f}, {0.f, 0.f});
		// Sunhood top & back over gauge cluster
		M.AddBox({-14.f, -86.f, 38.f}, {22.f, -14.f, 66.f}, 100.f);
		M.BuildAndSave(TEXT("SM_OT_CabConsole"), MasterMat);
	}
	// 12. Exact 1.00 m (100 cm) calibration reference block
	{
		FMeshBuilder M;
		M.AddBox({-50.f, -50.f, 0.f}, {50.f, 50.f, 100.f}, 100.f);
		M.BuildAndSave(TEXT("SM_OT_Calibration1m"), MasterMat);
	}
}

#include "Art/OTArtImport.inl"

} // namespace
#endif // WITH_EDITOR

UOTGenerateAssetsCommandlet::UOTGenerateAssetsCommandlet() {
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UOTGenerateAssetsCommandlet::Main(const FString& Params) {
#if WITH_EDITOR
	if (FParse::Param(*Params, TEXT("OTArt"))) return ImportArt(Params);
    const FString TexDir = FPaths::Combine(FPaths::ProjectIntermediateDir(), TEXT("GeneratedTextures"));
	const TCHAR* Families[] = {
		TEXT("Ballast"), TEXT("SteelRail"), TEXT("WoodSleeper"),
		TEXT("StainlessBody"), TEXT("PaintedBody"), TEXT("Concrete"),
		TEXT("TactileYellow"), TEXT("BuildingFacade"), TEXT("TunnelLining"),
		TEXT("RoofCorrugated"), TEXT("TerrainGrass"), TEXT("CabPanel")
	};

	UTexture2D* DefaultBC = nullptr;
	UTexture2D* DefaultN = nullptr;
	UTexture2D* DefaultORM = nullptr;

	for (const TCHAR* Fam : Families) {
		const FString BCName = FString::Printf(TEXT("T_OT_%s_BC"), Fam);
		const FString NName = FString::Printf(TEXT("T_OT_%s_N"), Fam);
		const FString ORMName = FString::Printf(TEXT("T_OT_%s_ORM"), Fam);
		UTexture2D* BC = ImportPngTexture(FPaths::Combine(TexDir, BCName + TEXT(".png")), BCName, false, false);
		UTexture2D* N = ImportPngTexture(FPaths::Combine(TexDir, NName + TEXT(".png")), NName, true, false);
		UTexture2D* ORM = ImportPngTexture(FPaths::Combine(TexDir, ORMName + TEXT(".png")), ORMName, false, true);
		if (!BC || !N || !ORM) {
			UE_LOG(LogTemp, Error, TEXT("OTGen: Failed importing PBR family %s"), Fam);
			return 1;
		}
		if (!DefaultBC) { DefaultBC = BC; DefaultN = N; DefaultORM = ORM; }
	}

	UMaterial* MasterMat = CreatePbrMasterMaterial(DefaultBC, DefaultN, DefaultORM);
	if (!MasterMat) {
		return 1;
	}
	GenerateAllMeshes(MasterMat);
	UE_LOG(LogTemp, Display, TEXT("OTGen: Successfully generated 36 PBR textures, 1 PBR Master Material, and 12 bespoke StaticMeshes."));
	return 0;
#else
	return 1;
#endif
}
