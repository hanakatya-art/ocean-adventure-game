#pragma once
#include "Voyage.h"
namespace FirstSea
{
inline constexpr const char *Limbs[] = {"Coat",     "Head",   "ArmL",    "ArmR",    "LegL",    "LegR",
                                        "Tail",     "Scarf",  "SleeveL", "SleeveR", "Cutlass", "Flintlock",
                                        "Spyglass", "Mallet", "Timber",  "Stage",   "LineL",   "LineR"};
inline constexpr const char *Machinery[] = {
    "Wheel",     "Drum",      "Windlass",  "Anchor",    "Hawser",    "Gun0",      "Gun1",     "Gun2",
    "Gun3",      "Gun4",      "Gun5",      "Sail0",     "Sail1",     "Sail2",     "Sail3",    "Sail4",
    "Carriage0", "Carriage1", "Carriage2", "Carriage3", "Carriage4", "Carriage5", "Truck0A",  "Truck0B",
    "Truck0C",   "Truck0D",   "Truck1A",   "Truck1B",   "Truck1C",   "Truck1D",   "Truck2A",  "Truck2B",
    "Truck2C",   "Truck2D",   "Truck3A",   "Truck3B",   "Truck3C",   "Truck3D",   "Truck4A",  "Truck4B",
    "Truck4C",   "Truck4D",   "Truck5A",   "Truck5B",   "Truck5C",   "Truck5D",   "Bullseye", "Mend0",
    "Mend1",     "Mend2",     "Mend3",     "Mend4",     "Mend5",     "Mend6",     "Mend7",    "Mend8",
    "Mend9"};
inline constexpr const char *RaiderParts[] = {"Gun1",    "Carriage1", "Truck1A",
                                              "Truck1B", "Truck1C",   "Truck1D"};
constexpr int LimbCount = sizeof(Limbs) / sizeof(Limbs[0]),
              GearCount = sizeof(Machinery) / sizeof(Machinery[0]),
              RaiderCount = sizeof(RaiderParts) / sizeof(RaiderParts[0]);
constexpr int BarrelStart = 5, CarriageStart = 16, TruckStart = 22, TargetNode = 46, MendStart = 47;
constexpr int SwordNode = 10, PistolNode = 11, GlassNode = 12, MalletNode = 13, BoardNode = 14,
              StageNode = 15;
static_assert(MendStart + ZoneCount == GearCount && StageNode + 3 == LimbCount);
struct DeckRig
{
    Pose body{};
    Pose limbs[LimbCount]{};
    Pose gear[GearCount]{};
    Pose raider[RaiderCount]{};
    void evaluate(const Voyage &v);

  private:
    void gunner(const Voyage &v, int gun, double reach);
    void carpenter(const Voyage &v);
    void deckhand(const Voyage &v);
    void equipped(const Voyage &v);
};
Vec GunGrip(int gun, double side);
Vec TruckCentre(int gun, int wheel);
struct View
{
    Vec eye, focus;
    double fov, minAspect;
};
View DeckView(const Voyage &v, int mode, double azimuth, double elevation, double zoom);
} // namespace FirstSea
