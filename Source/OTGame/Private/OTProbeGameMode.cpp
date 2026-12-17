#include "OTProbeGameMode.h"
#include "OTProbeSceneActor.h"
#include "Engine/World.h"

AOTProbeGameMode::AOTProbeGameMode()
{
	DefaultPawnClass = nullptr;
}

void AOTProbeGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		FActorSpawnParameters Params;
		World->SpawnActor<AOTProbeSceneActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
}
