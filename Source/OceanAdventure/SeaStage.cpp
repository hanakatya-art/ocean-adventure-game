#include "SeaStage.h"
#include "SailCloth.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"

namespace FirstSeaUE
{
using namespace FirstSea;
namespace
{
constexpr int32 Segments = 138, Side = Segments + 1;
enum BatchIndex
{
    BallBatch,
    TrailBatch,
    ChipBatch,
    FoamBatch,
    SmokeBatch,
    SparkBatch,
    RainBatch
};
} // namespace
void FWeather::Blend(const FWeather &Target, double Dt)
{
    const double Alpha = 1. - std::exp(-2.2 * Dt);
    auto Adjust = [&](double &A, double B) { A += (B - A) * Alpha; };
    Adjust(Physics.waves, Target.Physics.waves);
    Adjust(Physics.wind, Target.Physics.wind);
    Adjust(Physics.cyclone, Target.Physics.cyclone);
    Adjust(Physics.current, Target.Physics.current);
    Adjust(Clouds, Target.Clouds);
    Adjust(Rain, Target.Rain);
    Adjust(Snow, Target.Snow);
    Adjust(Fog, Target.Fog);
}
bool FSeaStage::Load(AActor *Owner, Voyage &Game, FWeather (&Presets)[4])
{
    auto Forecast = Json(TEXT("Weather.json"));
    auto Layout = Json(TEXT("Layout.json"));
    if (!Forecast || !Layout || !FFileHelper::LoadFileToArray(Chart, *Path(TEXT("Hazards.bin"))) ||
        Chart.Num() != ChartBytes)
        return false;
    const TCHAR *Names[] = {TEXT("Clear"), TEXT("Storm"), TEXT("Snow"), TEXT("Typhoon")};
    for (int I = 0; I < 4; I++)
    {
        auto Item = Forecast->GetObjectField(Names[I]);
        if (!Item) return false;
        auto Value = [&](const TCHAR *Key) { return Item->GetNumberField(Key); };
        Presets[I] = {
            {Value(TEXT("waves")), Value(TEXT("wind")), Value(TEXT("cyclone")), Value(TEXT("current"))},
            Value(TEXT("clouds")),
            Value(TEXT("rain")),
            Value(TEXT("snow")),
            Value(TEXT("fog"))};
    }
    Game.chart = Chart.GetData();
    Game.wind = Presets[0].Physics;
    Game.reset();
    USceneComponent *Root = Owner->GetRootComponent();
    if (!Library.Load(Owner)) return false;
    if (!Ship.Load(Owner, Root, TEXT("Windward"), Library) ||
        !Bori.Load(Owner, Ship.Root, TEXT("Bori"), Library) ||
        !Corsair.Load(Owner, Root, TEXT("Corsair"), Library))
        return false;
    for (int32 Yard = 0; Yard <= EnemyPennants; ++Yard)
    {
        auto &Model = Yard == EnemyPennants ? Corsair : Ship;
        const FString Key =
            Yard >= Pennants ? FString(TEXT("Pennants")) : FString::Printf(TEXT("Sail%d"), Yard);
        auto *Mesh = Model.Nodes.FindRef(Key);
        if (!Mesh) return false;
        for (int32 I = 0; I < Mesh->GetNumSections(); ++I)
        {
            const auto *Section = Mesh->GetProcMeshSection(I);
            if (!Section) return false;
            auto &Cloth = Sails.AddDefaulted_GetRef();
            Cloth.Mesh = Mesh;
            Cloth.Yard = Yard;
            Cloth.Section = I;
            Cloth.Rest.Reserve(Section->ProcVertexBuffer.Num());
            for (const auto &Vertex : Section->ProcVertexBuffer)
            {
                const auto &P = Vertex.Position;
                Cloth.Rest.Add(Vec{P.X, -P.Y, P.Z} * .01);
            }
            Cloth.Positions.SetNumUninitialized(Cloth.Rest.Num());
        }
    }
    // Keep the recovered 0.5 GLBs intact. The animation table determines which
    // equipment follows the crew and which stays on the hull after a repair.
    for (auto Name : {TEXT("Deckboards"), TEXT("Fittings"), TEXT("Rigging")})
    {
        auto *Part = Ship.Nodes.FindRef(Name);
        if (!Part) return false;
        Part->SetVisibility(false);
    }
    for (auto Name : {TEXT("Equipment"), TEXT("Refit"), TEXT("Angler"), TEXT("Rescue")})
    {
        FSeaModel Equipment;
        if (!Equipment.Load(Owner, Bori.Root, Name, Library)) return false;
        for (const auto &Part : Equipment.Nodes)
        {
            bool OnCrew = false;
            for (const char *Limb : Limbs)
                if (Part.Key == UTF8_TO_TCHAR(Limb))
                {
                    OnCrew = true;
                    break;
                }
            auto &Parent = OnCrew ? Bori : Ship;
            if (Parent.Nodes.Contains(Part.Key)) return false;
            if (!OnCrew &&
                !Part.Value->AttachToComponent(Ship.Root, FAttachmentTransformRules::KeepRelativeTransform))
                return false;
            Parent.Nodes.Add(Part.Key, Part.Value);
        }
    }
    if (!Hold.Load(Owner, Ship.Root, TEXT("Hold"), Library)) return false;
    for (const auto &Part : Hold.Nodes)
    {
        if (Ship.Nodes.Contains(Part.Key)) return false;
        Ship.Nodes.Add(Part.Key, Part.Value);
    }
    constexpr Vec Wick[] = {{-6.2, -1.08, 1.45}, {-2.44, 1.16, 1.42}, {2.36, 1.55, 1.43}, {5.93, 1.05, 1.45}};
    for (int I = 0; I < 4; ++I)
    {
        auto *Light = Lanterns[I] = Component<UPointLightComponent>(Owner, Hold.Root);
        Light->SetRelativeLocation(Point(Wick[I]));
        Light->SetCastShadows(false);
        Light->SetAttenuationRadius(480.f);
        Light->SetLightColor(FLinearColor(1.f, .51f, .19f));
        Light->SetIntensity(650.f);
    }
    Seal = Component<UPointLightComponent>(Owner, Hold.Root);
    Seal->SetRelativeLocation(Point({-7.23, .57, .81}));
    Seal->SetCastShadows(false);
    Seal->SetAttenuationRadius(248.f);
    Seal->SetLightColor(FLinearColor(.18f, .87f, .79f));
    if (!Gate.Load(Owner, Root, TEXT("TideGate"), Library)) return false;
    Beacon = Component<UPointLightComponent>(Owner, Gate.Root);
    Beacon->SetRelativeLocation(Point({1.8, 0, 6.5}));
    Beacon->SetCastShadows(false);
    Beacon->SetAttenuationRadius(760.f);
    Beacon->SetLightColor(FLinearColor(.2f, 1.f, .84f));
    Archipelago = Component<USceneComponent>(Owner, Root);
    const FString Keys[] = {TEXT("BellRock"), TEXT("Crescent"), TEXT("Needles"), TEXT("Reefs")};
    for (int I = 0; I < 4; I++)
    {
        if (!Islands[I].Load(Owner, Archipelago, Keys[I], Library)) return false;
        if (I < 3)
        {
            const auto &Offset = Layout->GetArrayField(Keys[I]);
            if (Offset.Num() != 2) return false;
            Islands[I].Root->SetRelativeLocation(Point({Offset[0]->AsNumber(), Offset[1]->AsNumber(), 0}));
        }
    }
    Ocean = Component<UProceduralMeshComponent>(Owner, Root);
    Ocean->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Ocean->SetCanEverAffectNavigation(false);
    Ocean->SetMaterial(0, Library.Find(TEXT("Ocean")));
    Ocean->SetCastShadow(false);
    for (int I = 0; I < Segments; I++)
        for (int J = 0; J < Segments; J++)
        {
            const int K = I * Side + J;
            Triangles.Append({K, K + 1, K + Side, K + 1, K + Side + 1, K + Side});
        }
    Points.SetNumUninitialized(Side * Side);
    UV.SetNumUninitialized(Side * Side);
    Normals.SetNumUninitialized(Side * Side);
    WaterColor.SetNumUninitialized(Side * Side);
    Tangents.SetNum(Side * Side);
    Component<USkyAtmosphereComponent>(Owner, Root);
    Sun = Component<UDirectionalLightComponent>(Owner, Root);
    Sun->SetAtmosphereSunLight(true);
    Sky = Component<USkyLightComponent>(Owner, Root);
    Sky->SetRealTimeCapture(true);
    Haze = Component<UExponentialHeightFogComponent>(Owner, Root);
    Haze->SetFogHeightFalloff(.091f);
    for (auto &Light : Flash)
    {
        Light = Component<UPointLightComponent>(Owner, Root);
        Light->SetCastShadows(false);
        Light->SetLightColor(FLinearColor(1, .41f, .125f));
        Light->SetAttenuationRadius(600.f);
    }
    const TCHAR *Surfaces[] = {TEXT("Ball"),  TEXT("Trail"), TEXT("Chip"), TEXT("Foam"),
                               TEXT("Smoke"), TEXT("Spark"), TEXT("Rain")};
    auto *Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto *Block = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Ball || !Block) return false;
    for (int I = 0; I < Batches; I++)
    {
        auto *Batch = Effects[I] = Component<UInstancedStaticMeshComponent>(Owner, Root);
        Batch->SetStaticMesh(I == ChipBatch || I == SparkBatch || I == RainBatch ? Block : Ball);
        Batch->SetMaterial(0, Library.Find(Surfaces[I]));
        Batch->SetCastShadow(I == ChipBatch);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    return true;
}

void FSeaStage::Waves(const Voyage &Game, Vec Eye)
{
    // The mesh follows the view. Sampling world coordinates keeps the swell
    // locked to the hull when a distant sector is loaded.
    constexpr double Step = .82;
    const Vec Base{std::round(Eye.x / Step) * Step, std::round(Eye.y / Step) * Step, 0};
    Ocean->SetWorldLocation(Point(Base));
    const Vec Flow = Forward(Game.windAngle()) * (Game.clock * .023);
    const bool OpenHatch = !Game.ship.lost() && Game.hatchOpen() > 0.;
    const double UpZ = Game.ship.pose.vector({0, 0, 1}).z;
    double Axis[Side];
    for (int I = 0; I < Side; I++)
    {
        double U = 2. * I / Segments - 1.;
        Axis[I] = U * Step * Segments * .5 + std::pow(U, 9) * 3250.;
    }
    for (int Y = 0; Y < Side; Y++)
        for (int X = 0; X < Side; X++)
        {
            const int I = Y * Side + X;
            Vec P{Axis[X], Axis[Y], 0};
            Vec World = P + Base;
            P.z = Game.surface(World);
            const Vec Local = Game.ship.pose.local({World.x, World.y, P.z});
            // Lower only the ocean vertices under the opening. The bilge has its own water mesh.
            if (OpenHatch && UpZ > .5 && std::abs(Local.x - 1.27) < 1.82 && std::abs(Local.y) < 1.84 &&
                Local.z < 2. && Local.z > HoldDeck - .18)
                P.z -= (Local.z - HoldDeck + .18) / UpZ;
            Points[I] = Point(P);
            UV[I] = FVector2D(World.x * .153 - Flow.x, World.y * .153 - Flow.y);
            const double Distance = Game.distance(World);
            const double Shallow = 1. - Ease(0., 15., Distance);
            const double Wake = Ease(1., 6., Game.wakeSpeed()) * Ease(7., -5., Local.x) *
                                Ease(-54., -10., Local.x) * Ease(6., 1., std::abs(Local.y));
            double White = Ease(2.8, .06, Distance) + Ease(.64, 1.32, P.z) * .61 + Wake * .72;
            White = Clamp(White * (.64 + .31 * std::sin(World.x * 4.1 + Game.clock * 2.07) *
                                             std::sin(World.y * 2.2 - Game.clock)),
                          0., 1.);
            FLinearColor Water(.006f, float(.098 + .24 * Shallow), float(.163 + .175 * Shallow));
            WaterColor[I] = (Water * (1.f - float(White)) + FLinearColor(.86f, .91f, .89f) * float(White))
                                .ToFColor(false);
        }
    for (int Y = 0; Y < Side; Y++)
        for (int X = 0; X < Side; X++)
        {
            const int I = Y * Side + X;
            const FVector East = Points[I + (X < Segments)] - Points[I - (X > 0)];
            const FVector South = Points[I - (Y > 0 ? Side : 0)] - Points[I + (Y < Segments ? Side : 0)];
            Normals[I] = FVector::CrossProduct(East, South).GetSafeNormal();
            Tangents[I] = FProcMeshTangent(East.GetSafeNormal(), true);
        }
    if (Ocean->GetNumSections() == 0)
        Ocean->CreateMeshSection(0, Points, Triangles, Normals, UV, WaterColor, Tangents, false);
    else
        Ocean->UpdateMeshSection(0, Points, Normals, UV, WaterColor, Tangents);
}
void FSeaStage::Spray(const Voyage &Game, const FWeather &Weather, Vec Eye, bool Inside)
{
    for (auto &Batch : Instances)
        Batch.Reset();
    auto Add = [&](int I, Vec P, FVector Scale, FRotator Angle = FRotator::ZeroRotator) {
        Instances[I].Emplace(Angle, Point(P), Scale);
    };
    Vec Dots[AimCount];
    int N = 0;
    Game.predict(Dots, N);
    for (int I = 0; I < N; I++)
        Add(TrailBatch, Dots[I], FVector(.069 + .006 * I));
    for (const auto &Shot : Game.rounds)
        if (Shot.life > 0.) Add(BallBatch, Shot.p, FVector(.293));
    for (const auto &Q : Game.pieces)
    {
        if (Q.life <= 0.) continue;
        double W = Q.size * Clamp(Q.life * 4. / Q.duration, .0, 1.);
        FRotator Angle(Q.angle / Rad, Q.angle * .7 / Rad, 0.);
        switch (Q.type)
        {
        case Chip:
            Add(ChipBatch, Q.p, FVector(W, .32 * W, .22 * W), Angle);
            break;
        case Foam:
            Add(FoamBatch, Q.p, FVector(W), Angle);
            break;
        case Smoke:
            Add(SmokeBatch, Q.p, FVector(.77 * W), Angle);
            break;
        default:
            Add(SparkBatch, Q.p, FVector(W, .19 * W, .23 * W), Angle);
            break;
        }
    }
    if (Inside)
    {
        for (int Zone = 0; Zone < ZoneCount; ++Zone)
        {
            const double Rate = Game.bilge.leaks[Zone];
            if (Rate <= 0.) continue;
            const Pose Hole = Breach(Zone);
            const double Level = Game.bilge.height(Hole.p.x, Hole.p.y);
            const double Height = Clamp(Hole.p.z + .055 - Level, 0., 1.1);
            const double Range = Clamp((.95 + 104. * Rate) * std::sqrt(2. * Height / Gravity), 0., 1.43);
            for (int J = 0; J < 48; ++J)
            {
                double Phase = Game.clock * 2.1 + J / 48.;
                Phase -= std::floor(Phase);
                Vec P = Hole.global(
                    {-Range * Phase, .075 * std::sin(2.4 * J + Game.clock), .055 - Height * Phase * Phase});
                if (Height < .03) P.z = Level + .063 * std::sin(J + Game.clock * 11.);
                Add(FoamBatch, Game.ship.pose.global(P), FVector(.064 + .031 * Phase));
            }
        }
    }
    const bool Snow = Weather.Snow > .32;
    const int Amount = Inside ? 0 : int(573. * Weather.Rain + 410. * Weather.Snow);
    const Vec Wind = Forward(Game.windAngle()) * Weather.Physics.wind * (Snow ? .16 : .68);
    const Vec Fall = Wind - Vec{0, 0, Snow ? 1.8 : 22.};
    auto Loop = [](double A) { return A - 32. * (std::floor(A / 32.) + .5); };
    const FRotator Tilt = Point(Fall).Rotation();
    for (int I = 0; I < Amount; I++)
    {
        Vec D{Loop(14.749 * I + Fall.x * Game.clock), Loop(4.13 * I + Fall.y * Game.clock),
              Loop(7.015 * I + Fall.z * Game.clock)};
        if (Eye.z + D.z > .0)
            Add(Snow ? FoamBatch : RainBatch, Eye + D, Snow ? FVector(.053) : FVector(.64, .012, .012), Tilt);
    }
    for (int I = 0; I < Batches; I++)
    {
        const auto &Items = Instances[I];
        auto *Batch = Effects[I];
        if (Batch->GetInstanceCount() != Items.Num())
        {
            Batch->ClearInstances();
            if (Items.Num()) Batch->AddInstances(Items, false, true);
        }
        else if (Items.Num())
            Batch->BatchUpdateInstancesTransforms(0, Items, true, true, true);
    }
    Flash[0]->SetWorldLocation(Point(Game.muzzle));
    Flash[0]->SetIntensity(float(23005. * Game.flash));
    Flash[1]->SetWorldLocation(Point(Game.enemyMuzzle));
    Flash[1]->SetIntensity(float(23005. * Game.enemyFlash));
}

void FSeaStage::SetCloth(const Voyage &Game)
{
    if (Game.clock >= LastCloth && Game.clock - LastCloth < 2. * FixedDt - 1.e-6) return;
    LastCloth = Game.clock;
    for (auto &Section : Sails)
    {
        const SailCloth Cloth(Game, Section.Yard);
        for (int32 I = 0; I < Section.Rest.Num(); ++I)
            Section.Positions[I] = Point(Cloth.point(Section.Rest[I]));
        // Keep the original UVs and material streams intact.
        Section.Mesh->UpdateMeshSection(Section.Section, Section.Positions, {}, {}, {}, {});
    }
}

void FSeaStage::Render(const Voyage &Game, const View &Camera, const FWeather &Weather, double Minutes,
                       int Mode)
{
    Library.ApplyWeather(Weather.Rain, Weather.Snow);
    Rig.evaluate(Game);
    if (Mode == EyesMode) Rig.atEyeLevel(Game, Camera);
    Ship.Place(Game.ship.pose);
    Bori.Place(Rig.body);
    Corsair.Place(Game.pirate.pose);
    const Pose Site = Game.gate();
    Gate.Root->SetHiddenInGame(Site.scale.x == 0, true);
    if (Site.scale.x > 0.)
    {
        Gate.Place(Site);
        Gate.Move("TideBell", Game.bell());
        Beacon->SetIntensity(float(3400. * Game.signal()));
    }
    Seal->SetIntensity(Game.trip.chapter == Fitted     ? 240.f
                       : Game.trip.chapter == ReadSeal ? float(145. + 50. * std::sin(Game.clock * 3.8))
                                                       : 0.f);
    if (auto *Case = Hold.Nodes.FindRef(TEXT("Icebox"))) Case->SetVisibility(Game.trip.chapter == Fitted);
    Archipelago->SetRelativeTransform(Transform(IslandsAt(Game.ship.pose.p)));
    const bool Close = Mode == 0 || Mode == EyesMode;
    const bool Inside = Close && Game.inside();
    Bori.Root->SetHiddenInGame(
        (Mode == 0 && Camera.firstPerson) || (Game.crew.scoped && Close) || Game.ship.sink > .91, true);
    Hold.Root->SetHiddenInGame(!Inside && Game.hatchOpen() <= 0., true);
    if (!Inside) SetCloth(Game);
    Ocean->SetVisibility(!Inside);
    Corsair.Root->SetHiddenInGame(Game.pirate.sink >= 1. || (Camera.eye - Game.pirate.pose.p).length() > 1950,
                                  true);
    for (int I = 0; I < LimbCount; I++)
        Bori.Move(Limbs[I], Rig.limbs[I]);
    for (int I = 0; I < GearCount; I++)
        Ship.Move(Machinery[I], Rig.gear[I]);
    for (int I = 0; I < RaiderCount; I++)
        Corsair.Move(RaiderParts[I], Rig.raider[I]);
    Ship.Damage(Game.ship.holes);
    Corsair.Damage(Game.pirate.holes);
    double Phase = (Minutes / 720. - .5) * Pi;
    Vec Direction =
        Vec{-std::cos(Phase), -.54 * std::sin(Phase) + .615 * std::cos(Phase), .9 * std::sin(Phase)}.unit();
    double Day = Ease(-.145, .21, Direction.z);
    double Sunset = Ease(.33, .008, std::abs(Direction.z));
    bool Moon = Direction.z < -.046;
    double Lightning = Weather.Rain * std::pow(Clamp(std::sin(Game.clock * .52 - .6), 0., 1.), 390.);
    Sun->SetWorldRotation(Point(Direction * (Moon ? 1. : -1.)).Rotation());
    Sun->SetLightColor(Moon ? FLinearColor(.27f, .49f, 1.f)
                            : FLinearColor(1.f, float(.936 - .52 * Sunset), float(.8 - .62 * Sunset)));
    Sun->SetIntensity(float((Moon ? .53 : 3. + .74 * Day) * (1. - .86 * Weather.Clouds) + Lightning * 5.));
    Sky->SetIntensity(float(.3 + .75 * Day + Lightning));
    Haze->SetFogDensity(float(Weather.Fog * 2.71));
    if (!Inside) Waves(Game, Camera.eye);
    Spray(Game, Weather, Camera.eye, Inside);
}
} // namespace FirstSeaUE
