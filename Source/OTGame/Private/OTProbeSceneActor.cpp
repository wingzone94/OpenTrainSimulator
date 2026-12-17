#include "OTProbeSceneActor.h"

#include "Camera/CameraActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "UnrealClient.h"

AOTProbeSceneActor::AOTProbeSceneActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AOTProbeSceneActor::BeginPlay()
{
	Super::BeginPlay();

	FParse::Value(FCommandLine::Get(), TEXT("OTProbeFrames="), TargetFrames);
	TargetFrames = FMath::Clamp(TargetFrames, 300, 1000);

	if (!FParse::Value(FCommandLine::Get(), TEXT("OTProbeOut="), OutputDir) || OutputDir.IsEmpty())
	{
		OutputDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Probe"));
	}
	IFileManager::Get().MakeDirectory(*OutputDir, true);

	// Minimal directional light (no clouds, no sky atmosphere, no RT/Lumen)
	UDirectionalLightComponent* DirLight = NewObject<UDirectionalLightComponent>(this, TEXT("ProbeDirLight"));
	DirLight->RegisterComponent();
	DirLight->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
	DirLight->SetRelativeRotation(FRotator(-40.0f, -35.0f, 0.0f));
	DirLight->SetIntensity(3.0f);
	DirLight->SetCastShadows(false);

	// 3 differently colored cubes using built-in UE BasicShapes/Cube
	SpawnColoredCube(FVector(450.0f, -180.0f, 0.0f), FVector(1.0f, 1.0f, 1.0f), FLinearColor(0.85f, 0.20f, 0.20f));
	SpawnColoredCube(FVector(550.0f, 0.0f, 40.0f), FVector(1.2f, 1.2f, 1.6f), FLinearColor(0.20f, 0.75f, 0.30f));
	SpawnColoredCube(FVector(450.0f, 180.0f, -20.0f), FVector(1.0f, 1.4f, 0.8f), FLinearColor(0.15f, 0.45f, 0.90f));

	// Moving camera
	FActorSpawnParameters SpawnParams;
	ProbeCamera = GetWorld()->SpawnActor<ACameraActor>(FVector(0.0f, -120.0f, 90.0f), FRotator(-8.0f, 12.0f, 0.0f), SpawnParams);
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetViewTarget(ProbeCamera);
	}

	StartWallTime = FPlatformTime::Seconds();
	LastFrameWallTime = StartWallTime;

	UE_LOG(LogTemp, Display, TEXT("OTProbe: Started. GPU=%s RHI=%s TargetFrames=%d Out=%s"),
		*GRHIAdapterName,
		GDynamicRHI ? GDynamicRHI->GetName() : TEXT("None"),
		TargetFrames,
		*OutputDir);
}

void AOTProbeSceneActor::SpawnColoredCube(const FVector& Location, const FVector& Scale, const FLinearColor& Color)
{
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->RegisterComponent();
	Comp->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
	Comp->SetRelativeLocation(Location);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCastShadow(false);
	if (CubeMesh)
	{
		Comp->SetStaticMesh(CubeMesh);
	}
	if (BaseMat)
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			Comp->SetMaterial(0, MID);
		}
	}
}

void AOTProbeSceneActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bExitRequested)
	{
		return;
	}

	const double Now = FPlatformTime::Seconds();
	const double IntervalMs = (Now - LastFrameWallTime) * 1000.0;
	LastFrameWallTime = Now;

	if (PresentedFrames > 0)
	{
		FrameIntervalsMs.Add(IntervalMs);
	}
	++PresentedFrames;

	// Move camera smoothly across frames so 2 screenshots clearly show camera motion
	if (ProbeCamera)
	{
		const float Alpha = FMath::Clamp(static_cast<float>(PresentedFrames) / static_cast<float>(TargetFrames), 0.0f, 1.0f);
		const float CamY = FMath::Lerp(-160.0f, 160.0f, Alpha);
		const float CamZ = 80.0f + 40.0f * FMath::Sin(Alpha * PI);
		const FVector CamLoc(0.0f, CamY, CamZ);
		const FVector LookAt(500.0f, 0.0f, 10.0f);
		ProbeCamera->SetActorLocationAndRotation(CamLoc, (LookAt - CamLoc).Rotation());
	}

	if (!bShot1Requested && PresentedFrames == 30)
	{
		bShot1Requested = true;
		const FString Shot1 = FPaths::Combine(OutputDir, TEXT("shot1_frame30.png"));
		FScreenshotRequest::RequestScreenshot(Shot1, false, false);
		UE_LOG(LogTemp, Display, TEXT("OTProbe: Requested screenshot 1 at frame %d -> %s"), PresentedFrames, *Shot1);
	}
	else if (!bShot2Requested && PresentedFrames == 240)
	{
		bShot2Requested = true;
		const FString Shot2 = FPaths::Combine(OutputDir, TEXT("shot2_frame240.png"));
		FScreenshotRequest::RequestScreenshot(Shot2, false, false);
		UE_LOG(LogTemp, Display, TEXT("OTProbe: Requested screenshot 2 at frame %d -> %s"), PresentedFrames, *Shot2);
	}
	else if (PresentedFrames >= TargetFrames)
	{
		WriteReportAndExit();
	}
}

void AOTProbeSceneActor::WriteReportAndExit()
{
	bExitRequested = true;
	const double TotalSec = FMath::Max(0.001, FPlatformTime::Seconds() - StartWallTime);
	const double AvgFps = static_cast<double>(PresentedFrames) / TotalSec;

	TArray<double> Sorted = FrameIntervalsMs;
	Sorted.Sort();
	double P95Ms = 0.0;
	double P99Ms = 0.0;
	double MaxMs = 0.0;
	if (Sorted.Num() > 0)
	{
		const int32 Idx95 = FMath::Clamp(FMath::CeilToInt(0.95 * Sorted.Num()) - 1, 0, Sorted.Num() - 1);
		const int32 Idx99 = FMath::Clamp(FMath::CeilToInt(0.99 * Sorted.Num()) - 1, 0, Sorted.Num() - 1);
		P95Ms = Sorted[Idx95];
		P99Ms = Sorted[Idx99];
		MaxMs = Sorted.Last();
	}

	FString Csv = TEXT("frame,interval_ms\n");
	for (int32 i = 0; i < FrameIntervalsMs.Num(); ++i)
	{
		Csv += FString::Printf(TEXT("%d,%.3f\n"), i + 1, FrameIntervalsMs[i]);
	}
	FFileHelper::SaveStringToFile(Csv, *FPaths::Combine(OutputDir, TEXT("frames.csv")));

	const FString Summary = FString::Printf(
		TEXT("gpu=%s\nrhi=%s\nframes=%d\nelapsed_s=%.3f\navg_fps=%.2f\np95_ms=%.3f\np99_ms=%.3f\nmax_ms=%.3f\n"),
		*GRHIAdapterName,
		GDynamicRHI ? GDynamicRHI->GetName() : TEXT("None"),
		PresentedFrames,
		TotalSec,
		AvgFps,
		P95Ms,
		P99Ms,
		MaxMs);
	FFileHelper::SaveStringToFile(Summary, *FPaths::Combine(OutputDir, TEXT("summary.txt")));

	UE_LOG(LogTemp, Display, TEXT("OTProbe: Completed %d frames in %.2fs (avg=%.2f fps, p95=%.2f ms, p99=%.2f ms). Requesting clean exit."),
		PresentedFrames, TotalSec, AvgFps, P95Ms, P99Ms);

	FGenericPlatformMisc::RequestExit(false);
}
