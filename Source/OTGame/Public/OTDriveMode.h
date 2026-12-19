#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "OTDriveMode.generated.h"

struct FOTDrive;
class ACameraActor;
class UFont;

UCLASS()
class OTGAME_API AOTDriveMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AOTDriveMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    TSharedPtr<FOTDrive> Drive;
    UPROPERTY()
    ACameraActor* Camera = nullptr;
    UPROPERTY(Transient)
    UFont* BodyFont=nullptr;
    UPROPERTY(Transient)
    UFont* CaptionFont=nullptr;
    UPROPERTY(Transient)
    UFont* SpeedFont=nullptr;
};

UCLASS()
class OTGAME_API AOTDriveHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
