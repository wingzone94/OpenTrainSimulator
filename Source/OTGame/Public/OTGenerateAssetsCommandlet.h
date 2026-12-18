#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "OTGenerateAssetsCommandlet.generated.h"

UCLASS()
class OTGAME_API UOTGenerateAssetsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UOTGenerateAssetsCommandlet();
	virtual int32 Main(const FString& Params) override;
};
