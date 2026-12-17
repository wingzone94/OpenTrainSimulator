#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "OTProbeGameMode.generated.h"

UCLASS()
class OTGAME_API AOTProbeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AOTProbeGameMode();
	virtual void BeginPlay() override;
};
