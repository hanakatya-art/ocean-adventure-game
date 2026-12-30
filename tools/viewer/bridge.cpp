#include "DeckRig.h"
#include "SailCloth.h"
using namespace FirstSea;
#if defined(__wasm__)
#define LINK(name) extern "C" __attribute__((export_name(#name)))
#elif defined(_WIN32)
#define LINK(name) extern "C" __declspec(dllexport)
#else
#define LINK(name) extern "C" __attribute__((visibility("default")))
#endif
namespace
{
unsigned char chart[ChartBytes];
Voyage world;
DeckRig rig;
float values[8192];
constexpr int ClothVertices = 4096;
float clothPositions[ClothVertices * 3];
int offset;
const char *labels[192];
int labelCount;
void field(const char *label, double value)
{
    labels[labelCount++] = label;
    values[offset++] = float(value);
}
void put(double x)
{
    values[offset++] = float(x);
}
void put(Vec v)
{
    put(v.x);
    put(v.y);
    put(v.z);
}
void put(Pose p)
{
    put(p.p);
    put(p.yaw);
    put(p.pitch);
    put(p.roll);
    put(p.scale);
}
} // namespace
LINK(clothPtr) float *clothPtr()
{
    return clothPositions;
}
LINK(clothSize) int clothSize()
{
    return ClothVertices * 3;
}
LINK(deform) void deform(int yard, int length)
{
    if (yard < 0 || yard > EnemyPennants || length > ClothVertices * 3 || length % 3) return;
    const SailCloth cloth(world, yard);
    for (int i = 0; i < length; i += 3)
    {
        float *a = clothPositions + i;
        const auto p = cloth.point({a[0], -a[2], a[1]});
        a[0] = float(p.x);
        a[1] = float(p.z);
        a[2] = float(-p.y);
    }
}
LINK(chartPtr) unsigned char *chartPtr()
{
    return chart;
}
LINK(start) void start()
{
    world.chart = chart;
    world.reset();
}
LINK(restoreLog) void restoreLog(int chapter)
{
    if (chapter >= FindShoal && chapter <= Fitted)
    {
        world.trip.chapter = Chapter(chapter);
        world.trip.reveal = chapter == FindShoal ? 0. : 1.;
    }
}
LINK(advance)
void advance(double dt, int held, int taps, int goal, double x, double y, double z, double a, double b,
             double c, double waves, double wind, double cyclone, double current)
{
    world.wind = {waves, wind, cyclone, current};
    world.advance(dt, held, taps, goal, {x, y, z}, {a, b, c});
}
LINK(atlas) const float *atlas()
{
    offset = 0;
    put(SeaLimit);
    put(SectorWidth);
    for (int j = -OuterSector; j <= OuterSector; j++)
        for (int i = -OuterSector; i <= OuterSector; i++)
        {
            auto q = IslandsAt({i * SectorWidth, j * SectorWidth});
            put(q.p.x);
            put(q.p.y);
            put(q.yaw);
            put(q.scale.x);
        }
    return values;
}
LINK(part) const char *part(int i)
{
    if (i < 0) return nullptr;
    if (i < LimbCount) return Limbs[i];
    i -= LimbCount;
    if (i < GearCount) return Machinery[i];
    i -= GearCount;
    return i < RaiderCount ? RaiderParts[i] : nullptr;
}
LINK(buffer) float *buffer()
{
    return values;
}
LINK(label) const char *label(int i)
{
    return i >= 0 && i < labelCount ? labels[i] : nullptr;
}
LINK(frame) int frame(int mode, double pan, double tilt, double zoom)
{
    rig.evaluate(world);
    View camera = DeckView(world, mode, pan, tilt, zoom);
    if (mode == EyesMode) rig.atEyeLevel(world, camera);
    offset = labelCount = 0;
    const auto &s = world.ship;
    const auto &e = world.pirate;
    const auto &c = world.crew;
    int gun = c.manned >= FirstGun && c.manned < StationCount ? c.manned - FirstGun : -1;
    Vec dots[AimCount];
    int count = 0, impact = world.predict(dots, count);
#define FIELD(k, x) field(#k, x)
    FIELD(limbCount, LimbCount);
    FIELD(gearCount, GearCount);
    FIELD(raiderCount, RaiderCount);
    FIELD(stationCount, StationCount);
    FIELD(time, world.clock);
    FIELD(spin, world.spin);
    FIELD(windAngle, world.windAngle());
    FIELD(speed, world.speed());
    FIELD(wake, world.wakeSpeed());
    FIELD(hp, s.health);
    FIELD(flood, s.flooding);
    FIELD(holes, s.holes);
    FIELD(patches, s.patches);
    FIELD(wounds, world.wounds());
    FIELD(lost, s.lost());
    FIELD(sink, s.sink);
    FIELD(enemyHp, e.health);
    FIELD(enemyHoles, e.holes);
    FIELD(enemySink, e.sink);
    FIELD(engaged, world.engaged);
    FIELD(warning, world.warning);
    FIELD(canvas, world.canvas);
    FIELD(canvasGoal, world.canvasGoal);
    FIELD(rudder, world.rudder);
    FIELD(braceMain, world.trim.main / Rad);
    FIELD(braceFore, world.trim.fore / Rad);
    FIELD(braceTarget, world.trim.target / Rad);
    FIELD(apparent, world.trim.apparent / Rad);
    FIELD(apparentSpeed, world.trim.apparentSpeed);
    FIELD(windFrom, world.trim.windFrom / Rad);
    FIELD(efficiency, world.trim.efficiency);
    FIELD(heel, world.trim.heel / Rad);
    FIELD(strain, world.trim.strain);
    FIELD(mast, world.trim.group);
    FIELD(automatic, world.trim.automatic);
    FIELD(tack, world.trim.tack);
    FIELD(turn, s.turn / Rad);
    FIELD(shock, s.shudder);
    FIELD(damage, world.lastDamage);
    FIELD(steerage, world.steerage());
    FIELD(anchor, world.anchor);
    FIELD(anchorGoal, world.anchorGoal);
    FIELD(nearby, world.nearest());
    FIELD(station, c.manned);
    FIELD(goal, c.destination);
    FIELD(tool, c.tool);
    FIELD(scoped, c.scoped);
    FIELD(airborne, c.airborne);
    FIELD(passage, world.line.state);
    FIELD(paid, world.line.paid);
    FIELD(boarding, world.line.pull);
    FIELD(ropeReady, world.line.ready);
    FIELD(ropeDistance, world.line.range);
    FIELD(shipBearing, std::atan2(s.pose.p.y - world.line.position.y, s.pose.p.x - world.line.position.x));
    FIELD(shipRange, (s.pose.p - world.line.position).flat().length());
    const Vec rescue = s.pose.global(world.ropeAt(1.)) - world.line.position;
    FIELD(ropeBearing, std::atan2(rescue.y, rescue.x));
    FIELD(loopNode, LimbCount + LoopNode);
    FIELD(sprint, c.sprint);
    FIELD(moving, c.moving);
    FIELD(deck, world.floorAt(rig.body.p));
    FIELD(below, c.below);
    FIELD(inside, world.inside());
    FIELD(firstPerson, camera.firstPerson);
    FIELD(hatch, world.hatchOpen());
    FIELD(climb, c.climb);
    FIELD(ingress, world.bilge.ingress);
    FIELD(discharge, world.bilge.discharge);
    FIELD(depth, world.bilge.depth);
    FIELD(strokes, world.bilge.strokes);
    FIELD(chapter, world.trip.chapter);
    FIELD(food, world.trip.food);
    FIELD(capacity, world.trip.capacity());
    FIELD(meal, world.trip.meal);
    FIELD(cooler, world.trip.chapter == Fitted);
    FIELD(fishing, world.trip.fishing);
    FIELD(fishTime, world.trip.fishTime);
    FIELD(biteTime, BiteTime);
    FIELD(bites, world.trip.bites);
    FIELD(landed, world.trip.landed);
    FIELD(bells, world.trip.bells);
    FIELD(signal, world.signal());
    FIELD(survey, world.trip.survey / InspectTime);
    FIELD(gateRange, SurveyRange);
    FIELD(gateDistance, world.gateDistance());
    FIELD(atGate, world.atGate());
    FIELD(floatNode, LimbCount + BobberNode);
    FIELD(leakNode, LimbCount + LeakStart);
    FIELD(floodNode, LimbCount + FloodNode);
    FIELD(swing, c.swing);
    FIELD(powder, c.powder);
    FIELD(effort, c.effort);
    FIELD(patch, c.patch);
    FIELD(progress, world.repairTime);
    FIELD(resetTime, world.resetTime);
    FIELD(notice, world.notice);
    FIELD(serial, world.serial);
    FIELD(flash, world.flash);
    FIELD(enemyFlash, world.enemyFlash);
    FIELD(aim, gun < 0 ? 0 : world.aim[gun] / Rad);
    FIELD(elevation, gun < 0 ? 0 : world.elevation[gun] / Rad);
    FIELD(reload, gun < 0 ? 0 : world.reload[gun]);
    FIELD(impact, impact);
    FIELD(dotCount, count);
    FIELD(fov, camera.fov);
    FIELD(minAspect, camera.minAspect);
    FIELD(volleys, world.weaponEvents);
    FIELD(enemyShots, world.enemyEvents);
    FIELD(hits, world.hitEvents);
    FIELD(splashes, world.waterEvents);
    FIELD(swings, world.swings);
    FIELD(cut, c.cut);
    FIELD(cutPhase, c.cutPhase());
    FIELD(pistolKick, c.tool == Flintlock ? c.pistolKick : 0.);
    FIELD(landing, c.landing);
    FIELD(pistolShots, world.pistolShots);
    FIELD(hammerHits, world.hammerHits);
    FIELD(practiceHits, world.practiceHits);
#undef FIELD
    put(s.pose);
    put(e.pose);
    put(rig.body);
    put(IslandsAt(s.pose.p));
    put(world.gate());
    put(world.bell());
    put(world.waveOrigin);
    put(world.currentVelocity);
    for (double leak : world.bilge.leaks)
        put(leak);
    for (const auto &q : rig.limbs)
        put(q);
    for (const auto &q : rig.gear)
        put(q);
    for (const auto &q : rig.raider)
        put(q);
    put(camera.eye);
    put(camera.focus);
    put(world.muzzle);
    put(world.enemyMuzzle);
    for (int i = 0; i < StationCount; i++)
        put(world.station(i).at);
    for (int i = 0; i < count; i++)
        put(dots[i]);
    int n = offset;
    put(0.);
    for (const auto &shot : world.rounds)
        if (shot.life > 0.)
        {
            ++values[n];
            put(shot.p);
            put(shot.velocity);
            put(shot.hostile);
        }
    n = offset;
    put(0.);
    for (const auto &q : world.pieces)
        if (q.life > 0.)
        {
            ++values[n];
            put(q.p);
            put(q.type);
            put(q.angle);
            put(q.size);
            put(q.life);
            put(q.duration);
        }
    return offset;
}
