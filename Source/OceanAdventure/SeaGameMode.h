#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "SeaGameMode.generated.h"

struct FSeaRuntime;
class UCameraComponent;

UCLASS()
class OCEANADVENTURE_API ASeaGameMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    ASeaGameMode();
};

UCLASS()
class OCEANADVENTURE_API ASeaPilot : public APawn
{
    GENERATED_BODY()
  public:
    ASeaPilot();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    const FSeaRuntime *GetSea() const { return State.Get(); }

  private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> ViewCamera;
    TSharedPtr<FSeaRuntime> State;
};

UCLASS()
class OCEANADVENTURE_API ASeaHUD : public AHUD
{
    GENERATED_BODY()
  public:
    virtual void DrawHUD() override;
};
