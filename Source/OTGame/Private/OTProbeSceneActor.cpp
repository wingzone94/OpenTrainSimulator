#include "OTProbeSceneActor.h"
#include "Drive/PresentTracker.h"

#include "Camera/CameraActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicRHI.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "RenderCore.h"
#include "RenderingThread.h"
#include "UnrealClient.h"

#include <algorithm>
#include <cmath>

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

	bPresentCaptureActive = ot::present::StartCapture();
	StartWallTime = FPlatformTime::Seconds();
	LastFrameWallTime = StartWallTime;

	UE_LOG(LogTemp, Display, TEXT("OTProbe: Started. GPU=%s RHI=%s TargetFrames=%d PresentCapture=%d Out=%s"),
		*GRHIAdapterName,
		GDynamicRHI ? GDynamicRHI->GetName() : TEXT("None"),
		TargetFrames,
		bPresentCaptureActive ? 1 : 0,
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

	if (ActorTicks > 0)
	{
		ActorTickIntervalsMs.Add(IntervalMs);
	}
	++ActorTicks;

	const double GtMs = FPlatformTime::ToMilliseconds(GGameThreadTime);
	const double RtMs = FPlatformTime::ToMilliseconds(GRenderThreadTime);
	const double GpuMs = GDynamicRHI ? FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()) : 0.0;
	ot::present::UpdateContext(0.0, GtMs, RtMs, GpuMs);

	// Move camera smoothly across frames so 2 screenshots clearly show camera motion
	if (ProbeCamera)
	{
		const float Alpha = FMath::Clamp(static_cast<float>(ActorTicks) / static_cast<float>(TargetFrames), 0.0f, 1.0f);
		const float CamY = FMath::Lerp(-160.0f, 160.0f, Alpha);
		const float CamZ = 80.0f + 40.0f * FMath::Sin(Alpha * PI);
		const FVector CamLoc(0.0f, CamY, CamZ);
		const FVector LookAt(500.0f, 0.0f, 10.0f);
		ProbeCamera->SetActorLocationAndRotation(CamLoc, (LookAt - CamLoc).Rotation());
	}

	if (!bShot1Requested && ActorTicks == 30)
	{
		bShot1Requested = true;
		const FString Shot1 = FPaths::Combine(OutputDir, TEXT("shot1_frame30.png"));
		FScreenshotRequest::RequestScreenshot(Shot1, false, false);
		UE_LOG(LogTemp, Display, TEXT("OTProbe: Requested screenshot 1 at tick %d -> %s"), ActorTicks, *Shot1);
	}
	else if (!bShot2Requested && ActorTicks == 240)
	{
		bShot2Requested = true;
		const FString Shot2 = FPaths::Combine(OutputDir, TEXT("shot2_frame240.png"));
		FScreenshotRequest::RequestScreenshot(Shot2, false, false);
		UE_LOG(LogTemp, Display, TEXT("OTProbe: Requested screenshot 2 at tick %d -> %s"), ActorTicks, *Shot2);
	}
	else if (ActorTicks >= TargetFrames)
	{
		const uint64 PresentsSoFar = ot::present::PresentedCount();
		if (!bPresentCaptureActive || PresentsSoFar >= static_cast<uint64>(TargetFrames) || ActorTicks >= TargetFrames + 90)
		{
			WriteReportAndExit();
		}
	}
}

void AOTProbeSceneActor::WriteReportAndExit()
{
	bExitRequested = true;
	FlushRenderingCommands();
	FPlatformProcess::Sleep(0.15f);

	ot::present::CaptureStats PresentStats;
	const std::vector<ot::present::PresentSample> Presents = ot::present::StopAndDrain(PresentStats);

	const double TotalSec = FMath::Max(0.001, FPlatformTime::Seconds() - StartWallTime);
	const double TickAvgFps = static_cast<double>(ActorTicks) / TotalSec;

	TArray<double> SortedTicks = ActorTickIntervalsMs;
	SortedTicks.Sort();
	double TickP95Ms = 0.0;
	double TickP99Ms = 0.0;
	double TickMaxMs = 0.0;
	if (SortedTicks.Num() > 0)
	{
		const int32 Idx95 = FMath::Clamp(FMath::CeilToInt(0.95 * SortedTicks.Num()) - 1, 0, SortedTicks.Num() - 1);
		const int32 Idx99 = FMath::Clamp(FMath::CeilToInt(0.99 * SortedTicks.Num()) - 1, 0, SortedTicks.Num() - 1);
		TickP95Ms = SortedTicks[Idx95];
		TickP99Ms = SortedTicks[Idx99];
		TickMaxMs = SortedTicks.Last();
	}

	FString TickCsv = TEXT("frame,interval_ms\n");
	for (int32 i = 0; i < ActorTickIntervalsMs.Num(); ++i)
	{
		TickCsv += FString::Printf(TEXT("%d,%.3f\n"), i + 1, ActorTickIntervalsMs[i]);
	}
	FFileHelper::SaveStringToFile(TickCsv, *FPaths::Combine(OutputDir, TEXT("frames.csv")));

	// Real hardware presentation trace (strictly separate from Actor Tick CSV)
	double PresentAvgFps = 0.0;
	double PresentLow1PctFps = 0.0;
	double PresentP95Ms = 0.0;
	double PresentP99Ms = 0.0;
	double PresentMaxMs = 0.0;
	if (Presents.size() >= 2)
	{
		std::vector<uint64_t> IntervalsNs;
		IntervalsNs.reserve(Presents.size() - 1);
		uint64_t TotalNs = 0;
		for (size_t i = 1; i < Presents.size(); ++i)
		{
			const uint64_t Diff = Presents[i].presentNs - Presents[i - 1].presentNs;
			IntervalsNs.push_back(Diff);
			TotalNs += Diff;
		}
		std::sort(IntervalsNs.begin(), IntervalsNs.end());
		const size_t Count = IntervalsNs.size();
		const size_t SlowCount = std::max<size_t>(1, static_cast<size_t>(std::ceil(static_cast<double>(Count) / 100.0)));
		uint64_t SlowSumNs = 0;
		for (size_t i = Count - SlowCount; i < Count; ++i)
		{
			SlowSumNs += IntervalsNs[i];
		}
		if (TotalNs > 0)
		{
			PresentAvgFps = static_cast<double>(Count) * 1e9 / static_cast<double>(TotalNs);
		}
		if (SlowSumNs > 0)
		{
			PresentLow1PctFps = static_cast<double>(SlowCount) * 1e9 / static_cast<double>(SlowSumNs);
		}
		const size_t Idx95 = std::min(Count - 1, static_cast<size_t>(std::ceil(0.95 * static_cast<double>(Count))) - 1);
		const size_t Idx99 = std::min(Count - 1, static_cast<size_t>(std::ceil(0.99 * static_cast<double>(Count))) - 1);
		PresentP95Ms = static_cast<double>(IntervalsNs[Idx95]) / 1e6;
		PresentP99Ms = static_cast<double>(IntervalsNs[Idx99]) / 1e6;
		PresentMaxMs = static_cast<double>(IntervalsNs.back()) / 1e6;
	}

	FString PresentCsv = TEXT("present_id,present_ns,path_m,drawable_id,gt_ms,rt_ms,gpu_ms,hw_ts\n");
	for (const auto& S : Presents)
	{
		PresentCsv += FString::Printf(TEXT("%llu,%llu,%.4f,%llu,%.3f,%.3f,%.3f,%d\n"),
			static_cast<unsigned long long>(S.presentId),
			static_cast<unsigned long long>(S.presentNs),
			S.pathM,
			static_cast<unsigned long long>(S.drawableId),
			S.gameThreadMs,
			S.renderThreadMs,
			S.gpuFrameMs,
			S.hasHardwareTimestamp ? 1 : 0);
	}
	FFileHelper::SaveStringToFile(PresentCsv, *FPaths::Combine(OutputDir, TEXT("presents.csv")));

	const FString Summary = FString::Printf(
		TEXT("gpu=%s\nrhi=%s\nframes=%d\nactor_ticks=%d\nelapsed_s=%.3f\navg_fps=%.2f\np95_ms=%.3f\np99_ms=%.3f\nmax_ms=%.3f\n")
		TEXT("presented_frames=%llu\npresent_source=%s\npresent_avg_fps=%.3f\npresent_low_1pct_fps=%.3f\npresent_p95_ms=%.3f\npresent_p99_ms=%.3f\npresent_max_ms=%.3f\n")
		TEXT("present_hw_timestamps=%llu\npresent_cb_timestamps=%llu\npresent_dropped=%llu\nunpresented_drawables=%llu\ndrawable_width=%u\ndrawable_height=%u\n"),
		*GRHIAdapterName,
		GDynamicRHI ? GDynamicRHI->GetName() : TEXT("None"),
		ActorTicks,
		ActorTicks,
		TotalSec,
		TickAvgFps,
		TickP95Ms,
		TickP99Ms,
		TickMaxMs,
		static_cast<unsigned long long>(Presents.size()),
		UTF8_TO_TCHAR(PresentStats.source.c_str()),
		PresentAvgFps,
		PresentLow1PctFps,
		PresentP95Ms,
		PresentP99Ms,
		PresentMaxMs,
		static_cast<unsigned long long>(PresentStats.hwTimestampCount),
		static_cast<unsigned long long>(PresentStats.callbackTimestampCount),
		static_cast<unsigned long long>(PresentStats.droppedCount),
		static_cast<unsigned long long>(PresentStats.unpresentedCount),
		PresentStats.lastDrawableWidth,
		PresentStats.lastDrawableHeight);
	FFileHelper::SaveStringToFile(Summary, *FPaths::Combine(OutputDir, TEXT("summary.txt")));

	UE_LOG(LogTemp, Display, TEXT("OTProbe: Completed %d actor ticks, %llu real presents (%s, avg=%.2f fps, p95=%.2f ms). Requesting clean exit."),
		ActorTicks,
		static_cast<unsigned long long>(Presents.size()),
		UTF8_TO_TCHAR(PresentStats.source.c_str()),
		PresentAvgFps,
		PresentP95Ms);

	FGenericPlatformMisc::RequestExit(false);
}
