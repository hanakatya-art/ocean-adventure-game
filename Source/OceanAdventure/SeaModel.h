#pragma once
#include "GameFramework/Actor.h"
#include "CoreMinimal.h"
#include "Voyage.h"
#include "Components/SceneComponent.h"

class AActor;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class FJsonObject;

namespace FirstSeaUE
{
inline FVector Point(FirstSea::Vec Position)
{
    return FVector(Position.x, -Position.y, Position.z) * 100.;
}
inline FTransform Transform(const FirstSea::Pose &P)
{
    const FRotator Angle(P.pitch / FirstSea::Rad, -P.yaw / FirstSea::Rad, P.roll / FirstSea::Rad);
    return FTransform(Angle, Point(P.p), FVector(P.scale.x, P.scale.y, P.scale.z));
}
template <class T> T *Component(AActor *Owner, USceneComponent *Parent)
{
    auto *C = NewObject<T>(Owner);
    C->SetMobility(EComponentMobility::Movable);
    C->SetupAttachment(Parent);
    C->RegisterComponent();
    return C;
}
FString Path(const FString &Relative);
TSharedPtr<FJsonObject> Json(const FString &Relative);

struct FSurfaceLibrary
{
    struct FFinish
    {
        TWeakObjectPtr<UMaterialInstanceDynamic> Instance;
        float Roughness, Rain, Coat;
    };
    TArray<FFinish> Finishes;
    double LastRain = -1.;
    void ApplyWeather(double Rain, double Snow);
    TMap<FString, UMaterialInterface *> Materials;
    bool Load(AActor *Owner);
    UMaterialInterface *Find(const FString &Name) const;
};

struct FSeaModel
{
    USceneComponent *Root = nullptr;
    TMap<FString, UProceduralMeshComponent *> Nodes;
    bool Load(AActor *Owner, USceneComponent *Parent, const FString &Name, const FSurfaceLibrary &Library);
    void Place(const FirstSea::Pose &Pose);
    void Move(const char *Part, const FirstSea::Pose &Pose);
    void Damage(int32 Broken);

  private:
    int32 Holes = -1;
};
} // namespace FirstSeaUE
