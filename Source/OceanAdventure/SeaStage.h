#pragma once
#include "ProceduralMeshComponent.h"
#include "SeaModel.h"
#include "DeckRig.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;

namespace FirstSeaUE
{
struct FWeather
{
    FirstSea::Climate Physics;
    double Clouds = 0, Rain = 0, Snow = 0, Fog = 0;
    void Blend(const FWeather &Target, double Dt);
};
struct FSeaStage
{
    bool Load(AActor *Owner, FirstSea::Voyage &Game, FWeather (&Presets)[4]);
    void Render(const FirstSea::Voyage &Game, const FirstSea::View &View, const FWeather &Weather,
                double Minutes, int Mode);

  private:
    TArray<uint8> Chart;
    FSurfaceLibrary Library;
    FSeaModel Ship, Corsair, Bori, Hold, Gate, Islands[4];
    UPointLightComponent *Beacon = nullptr;
    UPointLightComponent *Lanterns[4]{};
    USceneComponent *Archipelago = nullptr;
    FirstSea::DeckRig Rig;
    UProceduralMeshComponent *Ocean = nullptr;
    UDirectionalLightComponent *Sun = nullptr;
    USkyLightComponent *Sky = nullptr;
    UExponentialHeightFogComponent *Haze = nullptr;
    UPointLightComponent *Flash[2]{};
    TArray<FVector> Points, Normals;
    TArray<FVector2D> UV;
    TArray<FColor> WaterColor;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Triangles;
    static constexpr int32 Batches = 7;
    UInstancedStaticMeshComponent *Effects[Batches]{};
    TArray<FTransform> Instances[Batches];
    void Waves(const FirstSea::Voyage &Game, FirstSea::Vec Eye);
    void Spray(const FirstSea::Voyage &Game, const FWeather &Weather, FirstSea::Vec Eye, bool Inside);
};
} // namespace FirstSeaUE
