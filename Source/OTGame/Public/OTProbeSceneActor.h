#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OTProbeSceneActor.generated.h"

class ACameraActor;

UCLASS()
class OTGAME_API AOTProbeSceneActor : public AActor
{
	GENERATED_BODY()

public:
	AOTProbeSceneActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void SpawnColoredCube(const FVector& Location, const FVector& Scale, const FLinearColor& Color);
	void WriteReportAndExit();

	UPROPERTY()
	ACameraActor* ProbeCamera = nullptr;

	TArray<double> ActorTickIntervalsMs;
	double StartWallTime = 0.0;
	double LastFrameWallTime = 0.0;
	int32 ActorTicks = 0;
	bool bShot1Requested = false;
	bool bShot2Requested = false;
	bool bExitRequested = false;
	bool bPresentCaptureActive = false;
	int32 TargetFrames = 310;
	FString OutputDir;
};
