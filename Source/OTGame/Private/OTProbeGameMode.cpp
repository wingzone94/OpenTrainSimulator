#include "OTProbeGameMode.h"
#include "Misc/CommandLine.h"
#include "OTProbeSceneActor.h"
#include "Engine/World.h"

AOTProbeGameMode::AOTProbeGameMode()
{
	DefaultPawnClass = nullptr;
}

void AOTProbeGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (!FParse::Param(FCommandLine::Get(), TEXT("OTProbe"))) return;

	if (UWorld* World = GetWorld())
	{
		FActorSpawnParameters Params;
		World->SpawnActor<AOTProbeSceneActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
}
