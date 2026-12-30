#include "../Source/OceanAdventure/DeckRig.h"
#include "../Source/OceanAdventure/SailCloth.h"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace FirstSea;
namespace
{
unsigned char terrain[ChartBytes];
bool loaded = false;
Voyage fresh()
{
    Voyage v;
    v.chart = loaded ? terrain : nullptr;
    v.reset();
    return v;
}
void wait(Voyage &v, int frames, int keys = 0, Vec view = {})
{
    for (int i = 0; i < frames; ++i)
        v.advance(FixedDt, keys, 0, Walk, view);
}
void use(Voyage &v, int place)
{
    v.advance(0., 0, 0, place);
    for (int i = 0; i < 650 && (v.crew.destination != Walk || (v.crew.manned == Hatch && place != Hatch));
         ++i)
        wait(v, 1);
    if (v.crew.manned != place)
        std::printf("station %d failed, at %d headed %d msg %d zone %d\n", place, v.crew.manned,
                    v.crew.destination, v.notice, v.crew.patch);
    assert(v.crew.manned == place);
}
void crewTest()
{
    auto v = fresh();
    v.crew.foot = {-7.1, -1., Deck(-7.1, -1.)};
    auto walking = v;
    wait(walking, 12, Up);
    wait(v, 12, Up | Run);
    assert(v.crew.foot.x > walking.crew.foot.x + .3);
    double before = v.crew.foot.z;
    v.advance(.4, 0, Act);
    assert(v.crew.airborne && v.crew.foot.z > before + .85 && v.nearest() == Walk);
    v.advance(.5, 0, Act, Wheel);
    assert(!v.crew.airborne && v.crew.manned == Walk);
    assert(v.crew.foot.z == Deck(v.crew.foot.x, v.crew.foot.y));
    v.reset();
    v.advance(.2, Up, Up, Walk, {0, 1});
    assert(v.nearest() == Sheets);
    v.reset();
    v.wind = {0, 0, 0, 0};
    wait(v, 2);
    const Vec stand = PracticeTarget().p;
    v.crew.foot = {stand.x, stand.y + 1.35, Deck(stand.x, stand.y + 1.35)};
    assert(Walkable(v.crew.foot));
    v.advance(.47, 0, EquipBlade | Strike, Walk, {0, -1});
    assert(v.swings == 1 && v.practiceHits == 1 && !v.ship.holes);
    v.advance(.05, 0, EquipPistol | Strike, Walk, {0, -1, .27});
    assert(v.pistolShots == 1 && v.practiceHits == 2);
    v.advance(.15, 0, Strike, Walk, {0, -1, .27});
    assert(v.pistolShots == 1);
    v.advance(.1, 0, EquipGlass);
    assert(v.crew.scoped && DeckView(v, 0, 0, 0, 1.).fov < 12.);
    v.advance(.1, 0, Strike);
    assert(!v.crew.scoped && v.crew.tool == Spyglass);
    v.advance(.1, 0, Release);
    wait(v, 150);
    v.advance(.1, 0, EquipPistol | Strike, Walk, {0, 1, -.04});
    assert(v.pirate.health == 92 && v.engaged);
    use(v, FirstGun);
    assert(v.crew.tool == EmptyHands);
    std::puts("Sprint, jump, target, cutlass, flintlock, spyglass OK");
}
// Walk against both high bulkheads, exit from above and take the real stair lanes.
void deckSteps()
{
    auto start = [](double x, double y) {
        Voyage v = fresh();
        v.crew.foot = {x, y, Deck(x, y)};
        v.wind = {0, 0, 0, 0};
        return v;
    };
    for (int sign : {-1, 1})
    {
        const Vec along{double(sign), 0};
        const double x = sign < 0 ? -5.60 : 7.62;
        const double lane = sign < 0 ? -.92 : -.96;
        auto v = start(x - sign * .55, lane);
        wait(v, 24, Up | Run, along);
        assert(sign * (v.crew.foot.x - x) < -.10 && v.crew.foot.z < 2.48);
        const double atWall = v.crew.foot.x;
        wait(v, 10, Up | Run, along);
        assert(std::abs(v.crew.foot.x - atWall) < .01);
        if (sign < 0)
        {
            v.advance(FixedDt, Up, Act, Walk, along);
            wait(v, 62, Up, along);
            assert(v.crew.foot.x > x && !v.crew.airborne);
        }
        // A drop over the edge must take time, even if the previous frame was grounded.
        v = start(x + sign * .15, lane);
        wait(v, 6, Up, along * (-1.));
        assert(v.crew.airborne && v.crew.vertical < 0 && v.crew.foot.z > Deck(x, lane) - .16);
        wait(v, 50);
        assert(!v.crew.airborne && v.crew.foot.z == Deck(v.crew.foot.x, v.crew.foot.y));
        for (double side : {-1., 1.})
        {
            double y = sign < 0 ? 2. * side : .12 * side;
            v = start(sign < 0 ? -3.62 : 6.68, y);
            for (int i = 0; i < (sign < 0 ? 54 : 27); ++i)
            {
                auto z = v.crew.foot.z;
                wait(v, 1, Up, along);
                assert(!v.crew.airborne && std::abs(v.crew.foot.z - z) < .14);
            }
            assert(sign * (v.crew.foot.x - x) > .04 && v.crew.foot.z > 2.99);
        }
    }
    // An intentional jump may clear the lower bow, but not a tall wall.
    auto bow = start(6.48, .97);
    bow.advance(FixedDt, Up, Act, Walk, {1, 0});
    wait(bow, 55, Up, {1, 0});
    assert(bow.crew.foot.x > 7.65 && !bow.crew.airborne);
    auto cart = start(-1.72, -2.18);
    wait(cart, 16, Up, {-1, 0});
    assert(cart.crew.foot.x > -2.35 && cart.crew.foot.z < 2.2);
    auto v = start(-5.21, 1.36);
    wait(v, 16, Up, {0, 1});
    assert(v.crew.foot.y < 1.51 && v.crew.foot.z < 2.35);
    // Shortcuts must approach via the stairs too, including the first segment.
    for (int place : {Capstan, Wheel, Capstan})
    {
        v.advance(0, 0, 0, place);
        for (int n = 0; n < 610 && v.crew.manned != place; ++n)
        {
            const double before = v.crew.foot.z;
            wait(v, 1);
            assert(std::abs(v.crew.foot.z - before) < .27);
        }
        assert(v.crew.manned == place);
    }
    std::puts("Quarterdeck, forecastle, both stairways, ledges, gravity and station paths OK");
}
void rescueTest()
{
    for (int sign : {-1, 1})
    {
        auto v = fresh();
        v.anchor = v.anchorGoal = 1.;
        DeckRig rig;
        Vec away{0, double(sign)};
        wait(v, 20, Up | Run, away);
        if (sign > 0) v.advance(FixedDt, Up | Run, Act, Walk, away);
        wait(v, 34, Up | Run, away);
        assert(v.line.state == OverRail);
        wait(v, 99);
        assert(v.line.state == Swimming && v.crew.manned == Walk && v.nearest() == Walk);
        assert(v.waterEvents > 0 && !v.crew.airborne && v.canvasGoal == 0.);
        v.advance(.2, 0, EquipPistol | Strike, Wheel);
        assert(v.crew.tool == EmptyHands && v.crew.destination == Walk);
        wait(v, 145, Up | Run, away);
        assert(v.line.paid == 0 && !v.line.ready && v.line.range > 6.45);
        v.advance(.1, 0, Use);
        assert(v.line.state == Swimming && v.line.request == 0.);
        bool lowered = false, ready = false;
        for (int j = 0; j < 560 && v.line.state == Swimming; ++j)
        {
            auto &r = v.line;
            Vec target = v.ship.pose.global(r.cleat + r.outward * .32);
            const Vec dir = (target - r.position).flat().unit();
            wait(v, 1, Up, dir);
            if (r.paid > .1 && r.paid < .9) lowered = true;
            if (r.paid > .1)
            {
                rig.evaluate(v);
                const auto &loop = rig.gear[LoopNode];
                assert((loop.p - v.ropeAt(1.)).length() < .001);
                for (int i = 0; i < Ropes; ++i)
                {
                    const auto &rope = rig.gear[RopeStart + i];
                    const Vec tip = rope.global({0, 0, rope.scale.z});
                    assert((tip - v.ropeAt((i + 1.) / Ropes)).length() < .001);
                }
            }
            if (r.ready)
            {
                ready = true;
                assert(r.paid > .98 && r.range < 2.53);
                if (sign > 0) v.advance(FixedDt, 0, Use);
            }
        }
        assert(lowered && ready && v.line.state == Climbing);
        Vec landing = v.line.landing;
        wait(v, 72);
        assert(v.line.pull > .4 && v.line.pull < .5);
        rig.evaluate(v);
        assert((rig.body.p - v.crew.foot).length() < .1);
        wait(v, 114);
        assert(!v.outside() && !v.crew.airborne && (v.crew.foot - landing).length() < .02);
        wait(v, 48);
        rig.evaluate(v);
        assert(v.line.paid == 0 && rig.gear[LoopNode].scale.z == 0);
        use(v, Wheel);
    }
    std::puts("Free deck edges, jump, swim, rope geometry, manual/automatic reboarding and helm OK");
}
void meleeAndEyes()
{
    auto v = fresh();
    v.wind = {0, 0, 0, 0};
    wait(v, 2);
    const Vec target = PracticeTarget().p;
    v.crew.foot = {target.x, target.y + 1.35, Deck(target.x, target.y + 1.35)};
    const Vec dir{0, -1, 0};
    v.advance(0., 0, EquipBlade | Strike, Walk, dir);
    const double pan = -Pi / 2 - std::atan2(2.83, 4.15);
    DeckRig rig;
    for (int cut = 0; cut < 3; ++cut)
    {
        assert(v.crew.cut == cut && v.swings == cut + 1);
        double first = 0., last = 0., minPitch = 2., maxPitch = -2.;
        bool queued = false;
        for (int i = 0; i < 60 && v.swings == cut + 1 && v.crew.swing > 0.; ++i)
        {
            const Pose blade = v.handTool();
            if (v.crew.cutPhase() >= .25 && v.crew.cutPhase() <= .67)
            {
                if (!first) first = blade.yaw;
                last = blade.yaw;
                if (blade.pitch < minPitch) minPitch = blade.pitch;
                if (blade.pitch > maxPitch) maxPitch = blade.pitch;
            }
            const bool queue = cut < 2 && !queued && v.crew.cutPhase() > .53;
            queued = queued || queue;
            v.advance(FixedDt, 0, queue ? Strike : 0, Walk, dir);
        }
        if (cut == 0) assert(last - first > Pi);
        if (cut == 1) assert(first - last > Pi);
        if (cut == 2) assert(maxPitch - minPitch > 1.);
        assert(v.practiceHits == cut + 1);
    }
    assert(!v.crew.nextCut && v.crew.swing == 0.);
    v.advance(0., 0, EquipPistol, Walk, dir);
    View before = DeckView(v, EyesMode, pan, 0., 1.);
    assert(before.firstPerson && before.fov > 60 &&
           (before.focus - before.eye).flat().unit().dot(dir) > .999);
    assert(std::abs(v.ship.pose.local(before.eye).z - v.crew.foot.z - 1.41) < .05);
    v.advance(0., 0, Strike, Walk, (before.focus - before.eye).unit(), before.eye);
    assert(v.practiceHits == 4 && v.pistolShots == 1);
    wait(v, 4, 0, dir);
    auto kick = DeckView(v, EyesMode, pan, 0, 1.);
    assert(v.crew.pistolKick > .65 && kick.focus.z - before.focus.z > .42 && v.handTool().pitch > .26);
    rig.evaluate(v);
    rig.atEyeLevel(v, kick);
    assert(rig.limbs[1].scale.x == 0 && rig.limbs[PistolNode].scale.x > 0 && rig.limbs[3].scale.x > 0);
    rig.evaluate(v);
    assert(rig.limbs[1].scale.x > 0);
    v.advance(.4, 0, Strike, Walk, dir);
    assert(std::abs(v.crew.pistolKick) < .06 && v.pistolShots == 1);
    v.advance(0., 0, EquipGlass);
    assert(DeckView(v, EyesMode, pan, 0., 1.).fov < 12);
    v.advance(0., 0, Release);
    use(v, FirstGun + 1);
    const View aim = DeckView(v, EyesMode, 0., 0., 1.);
    assert(aim.firstPerson &&
           (aim.focus - aim.eye).unit().dot(Forward(v.crew.facing + v.ship.pose.yaw)) > .98);
    use(v, Hatch);
    wait(v, 184);
    View hold = DeckView(v, EyesMode, 0., 0., 1.);
    assert(v.inside() && hold.firstPerson && v.ship.pose.local(hold.eye).z < 1.2);
    // A point-blank shot cannot spawn beyond the centre mast. Harmless
    // splinters give feedback without damaging our own vessel.
    auto blocked = fresh();
    blocked.crew.foot = {-1.60, .19, Deck(-1.6, .19)};
    blocked.advance(0., 0, EquipPistol | Strike, Walk, {1, 0, 0});
    assert(blocked.ship.pose.local(blocked.muzzle).x < -1.08);
    assert(blocked.ship.health == 100 && !blocked.ship.holes && !blocked.waterEvents);
    int chips = 0;
    for (auto p : blocked.pieces)
        chips += p.type == Chip && p.life > 0.;
    assert(chips > 0);
    std::puts("Three swept blade arcs, buffered attack, pistol recoil, solid mast and eye-level camera OK");
}

void controls()
{
    for (double yaw : {0., 1.2})
    {
        auto v = fresh();
        v.ship.pose.p = {48000., -40000.};
        v.ship.pose.yaw = yaw;
        const Vec start{-7., -.92, Deck(-7., -.92)};
        const Vec ray = Forward(yaw + Pi / 2.) + Vec{0., 0., -.79};
        v.crew.foot = start;
        wait(v, 5, Up | Run, ray);
        assert(v.crew.foot.y > start.y + .29 && std::abs(v.crew.foot.x - start.x) < .001);
    }
    auto v = fresh();
    const Vec gun = v.station(FirstGun + 1).at;
    v.crew.foot = gun - Vec{0., UseRadius + .01, 0.};
    v.advance(0, 0, Use);
    assert(v.crew.destination == Walk && v.notice == NeedStation);
    v.crew.foot = gun - Vec{0., UseRadius - .01, 0.};
    v.advance(0, 0, Use);
    assert(v.crew.destination == FirstGun + 1);
    wait(v, 20);
    assert(v.crew.manned == FirstGun + 1);
    auto calm = fresh(), rough = calm, anchored = calm;
    rough.wind = anchored.wind = {3.35, 38., 1., 1.08};
    anchored.anchorGoal = anchored.anchor = 1.;
    wait(calm, 300);
    wait(rough, 300);
    wait(anchored, 300);
    assert(rough.ship.pose.p.flat().length() > calm.ship.pose.p.flat().length() + 1.);
    assert(anchored.ship.pose.p.flat().length() < .01);
    assert(std::abs(rough.ship.pose.yaw) < 1.e-7);
    std::puts("Camera-relative sprint, use radius, storm drift and anchor OK");
}

void repairs()
{
    for (int i = 0; i < ZoneCount; i++)
    {
        auto v = fresh();
        v.ship.holes = 1 << i;
        v.ship.health = 50;
        v.ship.flooding = .14;
        use(v, Patch);
        wait(v, 60);
        assert(v.repairTime > .22 && v.repairTime < .25);
        v.advance(0, 0, Release);
        assert(v.repairTime == 0 && v.ship.health == 50 && Walkable(v.crew.foot));
        use(v, Patch);
        DeckRig rig;
        for (int tick = 1; tick <= 252; ++tick)
        {
            int hits = v.hammerHits;
            wait(v, 1);
            rig.evaluate(v);
            if (v.hammerHits != hits)
            {
                Pose mount = PatchMount(i);
                assert((v.crew.foot - mount.global({-.565, 0, -.68})).length() < 1.e-6);
                assert((rig.body.global(rig.limbs[BoardNode].p) - mount.p).length() < 1.e-6);
                Vec head = rig.body.global(rig.limbs[MalletNode].global({.145, 0, .26}));
                assert((head - mount.global({-.094, -.33, .125})).length() < .006);
            }
        }
        assert(v.hammerHits == 3 && v.ship.patches == (1 << i) && !v.ship.holes && v.ship.health == 73);
        assert(rig.limbs[BoardNode].scale.x == 0 && rig.gear[MendStart + i].scale.x == 1);
        assert((v.crew.foot - PatchSpot(i)).length() < .001);
    }
    std::puts("Ten work sites, 30 nail contacts and safe returns OK");
}
void sailing()
{
    for (Vec p : {Vec{SeaLimit, 0}, Vec{-SeaLimit, 0}, Vec{0, SeaLimit}, Vec{0, -SeaLimit}})
    {
        auto v = fresh();
        v.ship.pose.p = p;
        v.ship.velocity = p * (5. / SeaLimit);
        wait(v, 1);
        assert(v.notice == Edge && v.ship.pose.p.flat().length() <= SeaLimit + .001);
    }
    auto v = fresh();
    v.ship.pose.p = {222, 0};
    v.ship.velocity = {6, 0};
    wait(v, 60);
    assert(v.ship.pose.p.x > 225 && v.notice != Edge);
    for (Vec start : {Vec{48000, -48000}, Vec{-4220, 14400}})
    {
        Pose group = IslandsAt(start);
        Vec shore = IslandPoint(group, {21, 79});
        if (loaded)
        {
            assert(v.distance(shore) < 0 && v.distance(shore, 1) > 0.);
            assert(std::abs(v.distance(shore) - group.scale.x * v.distance({21, 79})) < .001);
            assert(v.distance(group.p) > 8.);
        }
        v.ship.pose.p = group.p;
        v.wind = {3.35, 38, 1, 1.08};
        v.anchor = v.anchorGoal = 1.;
        v.ship.velocity = {};
        double before = v.surface(group.p);
        wait(v, 1);
        assert(std::abs(before - v.surface(group.p)) < .22);
    }
    v = fresh();
    use(v, Wheel);
    wait(v, 180, Left);
    assert(v.rudder == 1 && v.ship.pose.yaw == 0 && v.speed() > .01);
    v.canvas = v.canvasGoal = 1.;
    wait(v, 150);
    assert(v.ship.pose.yaw > 0 && v.ship.pose.yaw < .22);
    if (loaded)
    {
        auto coast = fresh();
        coast.canvas = coast.canvasGoal = 1.;
        for (int i = 0; i < 1300 && coast.ship.health == 100; ++i)
            wait(coast, 1);
        assert(coast.ship.health < 100 && coast.ship.holes);
    }
    std::puts("100 km chart, boundaries, swell, drift, sailing OK");
}
void holdTest()
{
    auto v = fresh();
    use(v, Hatch);
    wait(v, 105);
    assert(v.crew.manned == Hatch && v.hatchOpen() == 1.);
    wait(v, 85);
    assert(v.crew.below && v.inside() && v.crew.foot.z == HoldDeck);
    auto dry = v;
    dry.advance(0, 0, 0, Pump);
    wait(dry, 120);
    assert(dry.crew.manned == Walk && dry.bilge.depth == 0.);
    use(dry, Wheel);
    assert(!dry.crew.below && dry.hatchOpen() == 0.);
    for (int z = 0; z < ZoneCount; ++z)
    {
        auto damaged = v;
        damaged.ship.holes = 1 << z;
        damaged.ship.health = 76;
        wait(damaged, 540);
        assert(damaged.ship.flooding > .03 &&
               damaged.ship.pose.p.z < damaged.surface(damaged.ship.pose.p) + .15);
        assert(damaged.bilge.leaks[z] > 0 && damaged.bilge.depth > 0);
        assert(InHold(damaged.workSite(z), damaged.workSite(z)));
        use(damaged, Patch);
        wait(damaged, 260);
        assert(damaged.hammerHits == 3 && damaged.ship.holes == 0 && damaged.crew.below);
        const double flooded = damaged.ship.flooding;
        wait(damaged, 90);
        assert(flooded > .05 && flooded == damaged.ship.flooding);
        use(damaged, Pump);
        wait(damaged, 480);
        assert(!damaged.ship.flooding && damaged.crew.manned == Walk && damaged.bilge.strokes > 0);
    }
    auto sinking = fresh();
    sinking.ship.holes = 1 << 2;
    sinking.wind = {0., 0., 0., 0.};
    wait(sinking, 1200);
    double firstDepth = sinking.ship.pose.p.z;
    assert(firstDepth < -.18 && !sinking.ship.lost());
    wait(sinking, 1300);
    assert(sinking.ship.pose.p.z < firstDepth);
    for (int frame = 0; frame < 5200 && sinking.ship.sink < .23; ++frame)
        wait(sinking, 1);
    assert(sinking.ship.lost() && sinking.ship.sink > .22);
    int splash = 0;
    for (const auto &piece : sinking.pieces)
        if (piece.type == Foam && piece.life > 0) ++splash;
    assert(splash > 0);
    wait(sinking, 560);
    assert(sinking.ship.sink > .98);
    sinking.advance(.05, 0, Restart);
    assert(!sinking.ship.lost() && !sinking.crew.below && !sinking.ship.flooding);
    std::puts("Hatch, below-deck navigation, ten leaks, pump, sinking and recovery OK");
}
void yardTest()
{
    auto v = fresh();
    v.ship.pose.p = {500., 500.};
    v.crew.manned = Sheets;
    v.crew.foot = Spot(Sheets).at;
    v.advance(FixedDt, 0, Act);
    wait(v, 360);
    assert(v.trim.automatic && v.trim.efficiency > .85 && v.speed() > 3.);
    auto good = v;
    v.advance(FixedDt, 0, SelectMast);
    double fore = v.trim.fore;
    wait(v, 300, Left);
    assert(!v.trim.automatic && v.trim.fore == fore && v.trim.main > .7);
    assert(v.trim.efficiency < good.trim.efficiency && v.speed() < good.speed());
    DeckRig rig;
    rig.evaluate(v);
    for (int j = 0; j < 4; ++j)
    {
        assert(rig.gear[YardStart + j].yaw == rig.gear[11 + j].yaw);
        assert(rig.gear[BraceStart + 2 * j].scale.z > 5.);
    }
    v.advance(FixedDt, 0, TrimAuto | Reef);
    wait(v, 420);
    assert(v.trim.automatic && v.canvas == ReefArea && v.sailHeight(1) == 0);
    assert(v.trim.efficiency > .8);
    v.anchor = v.anchorGoal = 1;
    v.advance(FixedDt, 0, Tack);
    assert(!v.trim.tack && v.notice == NeedHeadway);
    for (double sign : {-1., 1.})
    {
        v = fresh();
        v.ship.pose.p = {500., 500.};
        v.ship.pose.yaw = v.windAngle() + Pi - sign * 74. * Rad;
        v.canvas = v.canvasGoal = 1.;
        v.crew.manned = Wheel;
        wait(v, 720);
        v.advance(FixedDt, 0, Tack);
        assert(v.trim.tack == sign);
        bool reversedMain = false;
        for (int i = 0; i < 1800; ++i)
        {
            wait(v, 1);
            if (v.trim.main * sign > 0 && v.trim.fore * sign < 0) reversedMain = true;
        }
        assert(reversedMain && !v.trim.tack);
        assert(sign * v.trim.windFrom < -67. * Rad && sign * v.trim.fore > 0 && v.headway() > 1.);
    }
    std::puts("Manual bracing, reefing and both tacks under apparent wind OK");
}
void clothTest()
{
    auto v = fresh();
    v.canvas = 1.;
    v.trim.apparentSpeed = 7.;
    v.trim.apparent = v.trim.main;
    const Vec yard{-1.08, 0., YardTop[0]}, normal = Forward(-.72);
    const Vec middle = yard + normal * 2.18 - Vec{0, 0, 4.};
    const auto drawing = SailCloth(v, 0);
    v.trim.apparent += Pi * .5;
    const auto loose = SailCloth(v, 0);
    v.clock += .3;
    const auto shiver = SailCloth(v, 0);
    assert((drawing.point(middle) - loose.point(middle)).dot(normal) > 1.2);
    assert((shiver.point(middle) - loose.point(middle)).length() > .05);
    assert((loose.point(yard) - yard).length() < 1.e-8);
    v.canvas = 0.;
    const auto furled = SailCloth(v, Mizzen);
    Vec head{-12.93, .17, 16.46}, foot{-5.87, -.51, 7.40}, corner{-12.13, .66, 6.55};
    assert((furled.point(head) - head).length() < 1.e-8 && (furled.point(foot) - foot).length() < 1.e-8);
    assert((furled.point(corner) - corner).length() > 4.);
    v.ship.velocity = {4., 0., 0.};
    Vec pole{-1.08, 0., 23.3}, tail = pole + Vec{2.2, -1.2, 0.};
    Vec apparent = Forward(v.windAngle()) * v.wind.wind - v.ship.velocity;
    assert((SailCloth(v, Pennants).point(tail) - pole).flat().unit().dot(apparent.unit()) > .99);
    // At each stage of reefing, a sheet must start on its own moving clew.
    DeckRig rig;
    constexpr Vec eyelets[] = {{-5.05, -5.24, 5.15}, {3.81, 4.92, 5.53},  {-3.43, -3.38, 14.75},
                               {2.13, 3.17, 15.12},  {2.92, -3.62, 4.67}, {9.06, 3.39, 5.05},
                               {3.89, -2.50, 12.02}, {8.01, 2.36, 12.39}};
    for (int tick = 0; tick <= 100; tick++)
    {
        v.canvas = tick * .01;
        v.trim.main = (.5 - v.canvas) * 1.9;
        v.trim.fore = -v.trim.main;
        rig.evaluate(v);
        for (int j = 0; j < 8; j++)
        {
            int k = j / 2;
            const Pose &line = rig.gear[BraceStart + 8 + j];
            const Pose &cloth = rig.gear[11 + k];
            Vec p = SailCloth(v, k).point(eyelets[j]);
            p.z *= cloth.scale.z;
            assert(line.p.z <= YardTop[k] + .03);
            assert((line.p - cloth.global(p)).length() < 1.e-6);
            if (tick == 0) assert(line.p.z > YardTop[k] - .56);
        }
    }
    std::puts("Sails fill, shiver and gather at the spars. Pennants follow apparent wind OK");
}
void firstVoyage()
{
    auto v = fresh();
    v.trip.food = 1;
    v.trip.meal = .1;
    wait(v, 24, Up | Run);
    assert(v.trip.food == 0 && v.crew.sprint == 0);
    use(v, Angling);
    wait(v, 65);
    assert(v.trip.fishing == Waiting);
    v.advance(FixedDt, 0, Act);
    assert(v.notice == TooSoon);
    for (int k = 0; k < 420 && v.trip.fishing != Biting; ++k)
        wait(v, 1);
    assert(v.trip.fishing == Biting);
    wait(v, 161);
    assert(!v.trip.food && v.trip.fishing == Waiting);
    for (int k = 0; k < 270 && v.trip.fishing != Biting; ++k)
        wait(v, 1);
    v.advance(FixedDt, 0, Act);
    wait(v, 70);
    assert(v.trip.chapter == ChartGate && v.trip.food == 1 && v.trip.landed == 1);
    DeckRig rig;
    rig.evaluate(v);
    assert(rig.limbs[RodNode].scale.x && rig.gear[FishNode].scale.x);
    // Use the actual path to the capstan. No teleport or direct velocity edits.
    use(v, Sheets);
    v.advance(FixedDt, 0, Act);
    for (int i = 0; i < 1200 && v.gateDistance() > SurveyRange; ++i)
        wait(v, 1);
    assert(v.gateDistance() <= SurveyRange && v.ship.health == 100);
    use(v, Capstan);
    wait(v, 135);
    assert(v.atGate() && v.ship.health == 100);
    v.advance(FixedDt, 0, EquipGlass);
    wait(v, 67);
    assert(v.trip.survey > 0.);
    v.advance(FixedDt, 0, Release);
    assert(v.trip.chapter == ChartGate && v.trip.survey == 0.);
    v.advance(FixedDt, 0, EquipGlass);
    int rings = v.trip.bells;
    wait(v, 310);
    assert(v.trip.chapter == ReadSeal && v.trip.bells - rings == 3 && !v.crew.scoped);
    use(v, Locker);
    wait(v, 108);
    assert(v.crew.below && v.trip.chapter == Fitted && v.trip.capacity() == 6);
    v.ship.flooding = 1.;
    v.advance(.05, 0, Restart);
    assert(v.trip.chapter == Fitted && v.trip.capacity() == 6 && v.trip.food == 2);
    v.reset();
    assert(v.trip.chapter == FindShoal && v.trip.capacity() == 3);
    std::puts("First voyage: hunger, fishing, chart, anchor, three bells, cooler and restart OK");
}
void hullMotion()
{
    auto v = fresh();
    v.wind = {0, 0, 0, 0};
    v.reset();
    v.wind = {3.35, 38., 1., 1.08};
    wait(v, 1);
    assert(std::abs(v.ship.pose.p.z) < .045 && std::abs(v.ship.pose.roll) < .01 &&
           std::abs(v.ship.pose.pitch) < .01);
    double maxHeave = 0., maxRoll = 0.;
    for (int i = 0; i < 480; ++i)
    {
        const Pose last = v.ship.pose;
        wait(v, 1);
        const Pose now = v.ship.pose;
        assert(std::abs(now.p.z - last.p.z) < .12 && std::abs(now.roll - last.roll) < .03);
        if (std::abs(now.p.z) > maxHeave) maxHeave = std::abs(now.p.z);
        if (std::abs(now.roll) > maxRoll) maxRoll = std::abs(now.roll);
    }
    assert(maxHeave > .65 && maxRoll > .065);

    // Slide into a parallel hull. The blow dissipates energy, including a
    // portion of the tangential speed. Damage is counted once, not per tick.
    auto contact = fresh();
    contact.wind = {0, 0, 0, 0};
    contact.reset();
    contact.pirate.pose.p = {0, 6.50, 0};
    contact.ship.velocity = {2.35, 3., 0};
    wait(contact, 1);
    assert(contact.ship.velocity.x > 0 && contact.ship.velocity.x < 2.2 && contact.ship.velocity.y < 0);
    assert(contact.ship.velocity.length() < 2.5 && contact.hitEvents == 2);
    wait(contact, 8);
    assert(contact.hitEvents == 2);

    // At a moving rail, walking off must not supply an automatic upward jump.
    auto edge = fresh();
    edge.wind = {0, 0, 0, 0};
    edge.reset();
    edge.ship.velocity = {3., 0., 0.};
    edge.ship.turn = .1;
    edge.crew.foot = {-1.45, Beam(-1.45) - .008, Deck(-1.45, 2.)};
    wait(edge, 1, Up, {0, 1});
    assert(edge.line.state == OverRail && edge.line.velocity.z < 0.);
    assert(edge.line.velocity.x > 2.54 && edge.line.velocity.x < 2.81);

    auto drift = fresh();
    drift.wind = {0, 0, 0, .6};
    drift.reset();
    auto &wood = drift.pieces[0];
    wood.type = Chip;
    wood.life = wood.duration = 2.;
    wood.p.z = -.04;
    wood.velocity.z = -3.;
    wait(drift, 48);
    assert(wood.p.flat().length() > .2 && std::abs(wood.p.z - .013) < .01 && std::abs(wood.velocity.z) < .04);
    std::puts("Inertial swell, glancing collision, moving rail and floating wood OK");
}
void gunnery()
{
    for (int i = 0; i < 6; i++)
    {
        auto v = fresh();
        use(v, FirstGun + i);
        wait(v, 60, Left | Up);
        DeckRig rig;
        rig.evaluate(v);
        assert(std::abs(v.aim[i] - 6. * Rad) < 1.e-7 && std::abs(v.elevation[i] - 14.3 * Rad) < 1.e-7);
        assert(rig.gear[CarriageStart + i].yaw == rig.gear[BarrelStart + i].yaw);
        for (int hand = 0; hand < 2; hand++)
        {
            double side = hand ? -1. : 1.;
            Vec grip = rig.gear[CarriageStart + i].global(GunGrip(i, side));
            Vec paw = rig.body.global(rig.limbs[2 + hand].global({.136, side * .397, .526}));
            assert((grip - paw).length() < .001);
        }
        const Vec pivot = GunPivot(i);
        const double side = i < 3 ? 1. : -1.;
        const Vec direction = rig.gear[CarriageStart + i].vector({0, side, 0});
        const double wheel = rig.gear[TruckStart + 4 * i].roll;
        v.advance(0., 0, Act);
        assert(v.kick(i) == 0.);
        wait(v, 2);
        assert(v.kick(i) > 0. && v.kick(i) < .78);
        wait(v, 7);
        rig.evaluate(v);
        const Vec axle = rig.gear[CarriageStart + i].global(pivot);
        // The breeching rope arrests the entire gun, not just the barrel.
        assert((pivot - axle).dot(direction) > .27 && std::abs(pivot.z - axle.z) < .001);
        assert((rig.gear[BarrelStart + i].global(pivot) - axle).length() < .001);
        assert((rig.gear[TruckStart + 4 * i].roll - wheel) * side > 1.2);
        assert(v.kick((i + 1) % 6) == 0.);
        for (int hand = 0; hand < 2; ++hand)
        {
            const double handSide = hand ? -1. : 1.;
            Vec handle = rig.gear[CarriageStart + i].global(GunGrip(i, handSide));
            Vec paw = rig.body.global(rig.limbs[2 + hand].global({.136, handSide * .397, .526}));
            assert((handle - paw).length() < .001);
        }
        wait(v, 60);
        assert((v.carriagePose(i).global(pivot) - pivot).length() < .001 && v.reload[i] > 0.);
    }
    auto v = fresh();
    use(v, FirstGun + 1);
    Vec dots[AimCount];
    int count = 0;
    assert(v.predict(dots, count) == Them);
    v.advance(0, 0, Act);
    wait(v, 60);
    assert(v.pirate.health == 64 && v.engaged);
    auto escaped = v;
    escaped.ship.pose.p = {500., 500.};
    wait(escaped, 1);
    assert(!escaped.engaged && escaped.warning == 0);
    auto defeated = v;
    defeated.pirate.destroyed = true;
    wait(defeated, 1);
    assert(!defeated.engaged && defeated.warning == 0);
    wait(v, 275);
    assert(v.ship.health == 76 && v.ship.holes);
    use(v, Patch);
    wait(v, 255);
    assert(v.ship.health == 99 && !v.ship.holes);
    std::puts("Carriages, hands, ballistic hit, counterattack and repair OK");
}
} // namespace
int main(int argc, char **)
{
    std::ifstream file("Content/FirstSea/Hazards.bin", std::ios::binary);
    if (file)
    {
        file.read(reinterpret_cast<char *>(terrain), ChartBytes);
        loaded = bool(file);
    }
    assert(loaded || argc > 1);
    crewTest();
    meleeAndEyes();
    controls();
    deckSteps();
    rescueTest();
    repairs();
    sailing();
    yardTest();
    clothTest();
    holdTest();
    firstVoyage();
    hullMotion();
    gunnery();
}
