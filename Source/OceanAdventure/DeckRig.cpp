#include "DeckRig.h"
#include "SailCloth.h"
#include <initializer_list>

namespace FirstSea
{
namespace
{
Pose Pivot(Vec centre, double yaw = 0, double pitch = 0, double roll = 0, Vec size = {1, 1, 1})
{
    Pose q{{}, yaw, pitch, roll, size};
    q.p = centre - q.vector({centre.x * size.x, centre.y * size.y, centre.z * size.z});
    return q;
}
Vec Cross(Vec a, Vec b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
// Rotate a rigid segment from its rest orientation to the desired endpoints.
Pose Bone(Vec start, Vec end, Vec joint, Vec tip)
{
    Vec a = (end - start).unit(), b = (tip - joint).unit(), axis = Cross(a, b);
    double cosine = Clamp(a.dot(b), -1., 1.);
    auto rotate = [&](Vec basis) {
        if (cosine < -.999999)
        {
            auto ortho = Cross(a, {0, 1, 0}).unit();
            return ortho * (2. * basis.dot(ortho)) - basis;
        }
        Vec mid = Cross(axis, basis);
        return basis + mid + Cross(axis, mid) / (1. + cosine);
    };
    Vec x = rotate({1, 0, 0}), y = rotate({0, 1, 0}), z = rotate({0, 0, 1});
    Pose link{{}, std::atan2(x.y, x.x), std::asin(Clamp(x.z, -1., 1.)), std::atan2(y.z, z.z)};
    link.p = joint - link.vector(start);
    return link;
}
void Grip(Pose &upper, Pose &lower, const Pose &coat, double side, Vec target, double reach = 1.)
{
    const Vec start{0, side * .315, .877}, elbow{.028, side * .376, .73}, palm{.136, side * .397, .526};
    const double a = (elbow - start).length(), b = (palm - elbow).length();
    Vec shoulder = coat.global(start);
    Vec hand = (shoulder + (palm - start)) * (1. - reach) + target * reach;
    Vec line = (hand - shoulder).unit();
    double d = Clamp((hand - shoulder).length(), b - a + .001, a + b - .003);
    shoulder = hand - line * d;
    double along = (a * a - b * b + d * d) / (2. * d);
    Vec outward{-.16, side * .78, -1.};
    Vec bend = (outward - line * outward.dot(line)).unit();
    Vec joint = shoulder + line * along + bend * std::sqrt(Clamp(a * a - along * along, 0., a * a));
    upper = Bone(start, elbow, shoulder, joint);
    lower = Bone(elbow, palm, joint, hand);
}
void RollTrucks(Pose *wheels, const Pose &carriage, int g)
{
    const Vec pivot = GunPivot(g);
    const double travel = (carriage.global(pivot) - pivot).dot(carriage.vector({0, 1, 0}));
    for (int i = 0; i < 4; ++i)
    {
        Vec centre = TruckCentre(g, i);
        double lever = centre.x - pivot.x;
        Pose wheel{{}, carriage.yaw, 0, -(lever * carriage.yaw + travel) / .216};
        wheel.p = carriage.global(centre) - wheel.vector(centre);
        wheels[i] = wheel;
    }
}
Pose Hidden()
{
    Pose pose;
    pose.scale = {};
    return pose;
}
} // namespace
Vec GunGrip(int gun, double side)
{
    double rail = gun < 3 ? 1. : -1.;
    return GunPivot(gun) + Vec{-rail * side * .34, -rail * .83, .735 - .89};
}
Vec TruckCentre(int gun, int wheel)
{
    return GunPivot(gun) + Vec{wheel % 2 ? .36 : -.36, wheel < 2 ? -.425 : .425, .218 - .89};
}
void DeckRig::gunner(const Voyage &v, int gun, double reach)
{
    const auto &c = v.crew;
    double phase = 2. * Pi * c.pushPhase, weight = std::abs(c.effort), shove = .5 - .5 * std::cos(phase);
    double shift = c.effort * std::sin(phase), drop = weight * (.024 + .066 * shove),
           twist = c.effort * (.17 * std::cos(phase) - .04);
    double brace = reach * .108 + weight * (.031 + .116 * shove), kick = v.kick(gun),
           lift = .012 * std::sin(v.clock * 2.5) + .01 * c.work;
    body = {c.foot + Vec{0, 0, .006}, c.facing};
    body.p = body.p - body.vector({GunTravel * kick, 0, 0});
    limbs[0] = Pivot({0, 0, .49}, twist, -brace + .12 * kick, -.12 * shift);
    limbs[0].p = limbs[0].p + Vec{-.026 * weight, .075 * shift, lift - drop};
    Vec neck{0, 0, 1.057}, collar = limbs[0].global(neck) - neck;
    limbs[1] = Pivot(neck, .44 * twist - .095 * shift,
                     .27 * v.elevation[gun] - .1 * weight * shove + .17 * kick, -.14 * shift);
    limbs[1].p = limbs[1].p + collar + Vec{-.024 * weight, 0, -.028 * weight * shove};
    Vec chin = limbs[1].global({.207, 0, 1.236});
    const auto &tube = gear[BarrelStart + gun];
    auto clearance = [&](double aft, double radius) {
        Vec centre = GunPivot(gun) + Vec{0, gun < 3 ? -aft : aft, 0};
        Vec gap = body.local(tube.global(centre)) - chin;
        double distance = std::sqrt(Clamp(radius * radius - gap.z * gap.z, 0., radius * radius));
        return Clamp(distance - gap.x, 0., .18);
    };
    double retreat = Clamp(clearance(.70, .34), clearance(.50, .52), .18);
    limbs[1].p = limbs[1].p + Vec{-retreat, 0, .24 * retreat};
    for (int i = 0; i < 2; ++i)
    {
        double side = i ? -1. : 1.;
        Vec target = body.local(gear[CarriageStart + gun].global(GunGrip(gun, side)));
        Grip(limbs[8 + i], limbs[2 + i], limbs[0], side, target, reach);
        double stride = c.pushPhase - .5 * std::sin(phase) / (2. * Pi) + i * .5;
        if (stride >= 1.) stride -= 1.;
        double step = Clamp(stride / .38, 0., 1.), rise = std::sin(Pi * step),
               slide = stride - step * step * (3. - 2. * step) + .31;
        Pose &boot = limbs[4 + i];
        boot = Pivot({0, side * .135, .085}, side * .135 * weight, .16 * rise * weight, .09 * shift);
        boot.p = boot.p + Vec{-.085 * side * c.effort, .065 * side * weight + .129 * slide * c.effort,
                              .074 * rise * weight};
    }
    limbs[6] = Pivot({-.12, 0, .46}, .32 * shift + .115 * std::sin(3.74 * v.clock), -.33 * drop);
    limbs[6].p = limbs[6].p + Vec{0, .08 * shift, -drop * .76};
    limbs[7] = Pivot({-.19, 0, 1.}, .27 * std::sin(6.1 * v.clock), .23 * std::sin(7.6 * v.clock));
    limbs[7].p = limbs[7].p + collar + Vec{.011, .05 * shift, 0};
}
void DeckRig::carpenter(const Voyage &v)
{
    const auto &c = v.crew;
    const Pose mount = v.repairMount(c.patch);
    const double t = v.repairTime, hit = c.work, lift = Ease(.22, .365, t);
    const double brace = Ease(.19, .29, t) * (1. - Ease(.735, .80, t));
    const double ready = Ease(.305, .37, t) * (1. - Ease(.735, .79, t));
    const double squat = .061 * brace + .069 * hit + .081 * (1. - lift) * brace;
    const double twist = ready * (.32 * hit - .17);
    body = {c.foot, c.facing};
    limbs[0] = Pivot({0, 0, .49}, twist, -.21 * brace - .11 * hit, .089 * ready - .11 * hit);
    limbs[0].p = limbs[0].p + Vec{-.026 * hit, -.033 * hit, -squat};
    const Vec neck{0, 0, 1.057}, collar = limbs[0].global(neck) - neck;
    limbs[1] = Pivot(neck, -.18 * ready, -.25 * brace - .135 * hit, .094 * twist);
    limbs[1].p = limbs[1].p + collar - Vec{.15 * brace, 0, .032 * hit};
    limbs[6] = Pivot({-.12, 0, .46}, .18 * std::sin(11. * v.clock) + twist, -.32 * squat);
    limbs[6].p.z -= .67 * squat;
    limbs[7] = Pivot({-.19, 0, 1.}, -.34 * twist, .13 * std::sin(6. * v.clock));
    limbs[7].p = limbs[7].p + collar;
    const Vec centre = body.local(mount.p);
    Pose board{centre + Vec{-.068, .074, -.392} * (1. - lift), 0, 0, .23 * (1. - lift)};
    if (t >= .215 && t < .765) limbs[BoardNode] = board;
    Grip(limbs[8], limbs[2], limbs[0], 1., board.global({-.181, .33, .058}), brace);
    // Solve backwards from the mallet's striking face to the palm.
    const Vec contact = centre + Vec{-.094, -.33, .125} - Vec{.145, 0, .26};
    const Vec windup{.314, -.53, 1.006};
    Grip(limbs[9], limbs[3], limbs[0], -1., windup + (contact - windup) * hit, ready);
    if (ready > 0.)
        limbs[MalletNode] = {limbs[3].global({.136, -.397, .526}), .29 * (1. - hit), .65 * (1. - hit),
                             .72 * (1. - hit)};
    if (!c.below && t > .059 && t < .941) limbs[StageNode] = {};
    for (int i = 0; i < 2; ++i)
    {
        double side = i ? -1. : 1.;
        Pose &boot = limbs[4 + i];
        boot = Pivot({0, side * .135, .10}, .21 * side * brace, -.06 * side * hit);
        boot.p = boot.p + Vec{.086 * side * brace, .060 * side * brace, -.006};
        if (c.below || t <= .059 || t >= .941) continue;
        Vec knot{0., side * .655, .29};
        Vec hook = mount.global({.158, side * .81, 0});
        hook.y = (c.patch < 5 ? 1. : -1.) * Beam(hook.x);
        hook.z = Deck(hook.x, hook.y) + .20;
        Vec end = body.local(hook);
        Pose link = Bone({}, {0, 0, 1}, knot, end);
        link.scale.z = (end - knot).length();
        limbs[StageNode + 1 + i] = link;
    }
}

void DeckRig::equipped(const Voyage &v)
{
    const Sailor &c = v.crew;
    Pose tool = v.handTool();
    limbs[c.tool == Cutlass ? SwordNode : c.tool == Flintlock ? PistolNode : GlassNode] = tool;
    if (c.tool == Spyglass)
    {
        Vec right = tool.global({.051, -.051, -.071}),
            left = tool.global({c.scoped ? .217 : .476, .064, -.059});
        Grip(limbs[9], limbs[3], limbs[0], -1., right);
        Grip(limbs[8], limbs[2], limbs[0], 1., left);
        return;
    }
    Grip(limbs[9], limbs[3], limbs[0], -1., tool.p);
    if (c.tool == Cutlass && c.swing > 0.)
    {
        // Let the free arm counterbalance the hips as the blade changes side.
        const double t = c.cutPhase();
        const double weight = Ease(0., .25, t) * (1. - Ease(.675, 1., t));
        const Vec counter{-.144 * tool.yaw, .485, .815 + .122 * std::sin(t * Pi)};
        Grip(limbs[8], limbs[2], limbs[0], 1., counter, weight);
    }
    if (c.tool == Flintlock && c.powder > .33 && c.powder < 2.1)
    {
        double reload = Ease(.33, .60, c.powder) * (1. - Ease(1.74, 2.1, c.powder));
        Grip(limbs[8], limbs[2], limbs[0], 1., tool.global({.155, .11, .097}), reload);
    }
}
void DeckRig::deckhand(const Voyage &v)
{
    const auto &c = v.crew;
    double t = v.clock;
    double stride = c.moving * (1. - c.airBlend), run = c.sprint * stride;
    double swing = std::sin(c.gait) * stride, pulse = std::sin(t * 2.45);
    double jump = c.airBlend * (.54 + .46 * Ease(5., .1, std::abs(c.vertical)));
    const double slash = c.swing > 0. ? .302 * (v.handTool().yaw - c.guardYaw()) : 0.;
    const double strike = Ease(.10, .48, c.cutPhase()) * (1. - Ease(.52, .94, c.cutPhase()));
    const double recoil = c.tool == Flintlock ? c.pistolKick : 0.;
    int station = c.manned;
    bool working = station >= 0;
    double drop = .094 * c.landing + .05 * strike;
    double lean = .094 * c.actionBlend + .076 * stride + .156 * run + .13 * jump + .18 * c.landing;
    lean += .184 * strike - .152 * recoil;
    body = {c.foot, c.facing};
    const double bounce = (.042 + .031 * run) * swing * swing;
    body.p.z += .006 + bounce + c.stepLift;
    limbs[0] = Pivot({0, 0, .49}, slash - (.075 + .086 * run) * swing + .11 * c.turnLean, -lean,
                     .03 * swing + .128 * c.turnLean);
    limbs[0].p.z += .012 * pulse - drop;
    limbs[1] = Pivot({0, 0, 1.057}, .063 * swing + .064 * std::sin(t * 1.8), -.23 * lean + .024 * pulse,
                     .043 * swing);
    limbs[1].yaw += .21 * c.turnLean + .23 * slash;
    limbs[1].pitch += .048 * recoil;
    limbs[1].p = limbs[1].p +
                 Vec{lean * .46, .067 * c.turnLean, .014 * pulse - lean * lean * .26 - drop - .38 * bounce};
    for (int i = 0; i < 2; i++)
    {
        double side = i ? -1. : 1.;
        double raise = -(.62 + .49 * run) * swing * side + (.96 - .52 * side) * jump;
        double extend = 1., spread = side * jump * .41;
        if (working)
        {
            double beat = std::sin(10 * t) * side;
            double a = station == Wheel    ? 1.43 + side * std::sin(2.8 * v.rudder) * .69
                       : station == Sheets ? 1.16 + .46 * beat * c.work
                                           : .56 + .48 * beat;
            double reach = Ease(0., .23, c.timer);
            extend += reach * (station == Wheel ? .58 : station == Sheets ? .29 : .19);
            raise += reach * (a - raise);
            spread = -side * reach * (station == Wheel ? .032 : .23);
        }
        limbs[2 + i] = Pivot({0, side * .309, .89}, spread, raise, 0, {1, 1, extend});
        limbs[2 + i].p.x += lean * .42;
        limbs[2 + i].p.z -= drop;
        limbs[8 + i] = limbs[2 + i];
        double lift = (.077 + .066 * run + .146 * c.stair) * Ease(0., 1., -side * std::cos(c.gait)) * stride;
        double kick = (.61 + .26 * run) * swing * side + jump * (.77 * side - .14);
        limbs[4 + i] = Pivot({0, side * .135, .467}, 0, kick, side * .13 * jump);
        limbs[4 + i].p.z += lift - bounce + .086 * jump - (1. - jump) * .32 * (1. - std::cos(kick));
        limbs[4 + i].p.x -= .057 * run * side * std::sin(2. * c.gait);
    }
    limbs[6] = Pivot({-.12, 0, .46}, .32 * swing + .17 * std::sin(3.74 * t), .088 * pulse);
    limbs[7] = Pivot({-.19, 0, 1.}, .27 * std::sin(6.1 * t), .23 * std::sin(7.6 * t));
    limbs[7].p.x += lean * .54;
    limbs[7].p.z -= drop;
    if (c.tool != EmptyHands) equipped(v);
}
void DeckRig::rigging(const Voyage &v)
{
    auto run = [&](int n, Vec a, Vec b) {
        Pose link = Bone({}, {0, 0, 1}, a, b);
        link.scale.z = (b - a).length();
        gear[BraceStart + n] = link;
    };
    // Positions are measured on the restored Windward model before bracing.
    constexpr Vec clews[][2] = {{{-5.05, -5.24, 5.15}, {3.81, 4.92, 5.53}},
                                {{-3.43, -3.38, 14.75}, {2.13, 3.17, 15.12}},
                                {{2.92, -3.62, 4.67}, {9.06, 3.39, 5.05}},
                                {{3.89, -2.50, 12.02}, {8.01, 2.36, 12.39}}};
    const Vec original = Forward(-.72).left();
    for (int j = 0; j < 4; ++j)
    {
        const double mast = j < 2 ? -1.08 : 5.56;
        const Vec pivot{mast, 0, YardTop[j]};
        const double turn = v.yardAngle(j) + .72;
        const Pose &yard = gear[YardStart + j] = gear[11 + j] = Pivot(pivot, turn);
        const SailCloth cloth(v, j);
        for (int end = 0; end < 2; ++end)
        {
            const int n = 2 * j + end;
            const double side = end ? 1. : -1.;
            Vec tip = pivot + Vec{.29, 0, .09} + original * (side * YardSpan[j]);
            Vec pin = j < 2 ? Vec{-5.66, side * 2.82, 4.36} : Vec{-.98, side * 3.26, 2.51};
            run(n, yard.global(tip), pin);
            const Vec corner = cloth.point(clews[j][end]);
            Vec sheet = j < 2 ? Vec{-.41, side * 3.28, 2.51} : Vec{3.75, side * 3.13, 2.51};
            if (j % 2)
                sheet = gear[YardStart + j - 1].global(Vec{mast + .29, 0, YardTop[j - 1] + .09} +
                                                       original * (side * YardSpan[j - 1] * .66));
            run(8 + n, yard.global(corner), sheet);
        }
    }
    const SailCloth lateen(v, Mizzen);
    const Pose &spar = gear[15] = gear[YardStart + Mizzen] = Pivot({-7.75, 0, 0}, v.yardAngle(Mizzen));
    run(16, spar.global(lateen.point({-12.13, .66, 6.55})), {-10, .18, 4.89});
    run(17, spar.global(lateen.point({-5.87, -.51, 7.4})), {-6.97, -.5, 4.21});
    gear[GratingNode] = Pivot({2.11, 0, 2.224}, 0, -1.58 * v.hatchOpen());
}
void DeckRig::hold(const Voyage &v)
{
    const auto &c = v.crew;
    const auto &bilge = v.bilge;
    gear[HandleNode] = Pivot({-3.20, 0, .18}, 0, PumpAngle(bilge.phase));
    gear[FloodNode] =
        bilge.depth <= .0001
            ? Hidden()
            : Pose{{0, 0, HoldDeck + bilge.depth}, 0, std::atan(bilge.along), std::atan(bilge.across)};
    for (int i = 0; i < ZoneCount; ++i)
    {
        const bool fixing = c.manned == Patch && c.patch == i && v.repairTime >= .765;
        gear[LeakStart + i] = v.ship.broken(i) && !fixing ? Breach(i) : Hidden();
        gear[PlugStart + i] = (v.ship.patches & (1 << i)) || fixing ? Breach(i) : Hidden();
    }
    if (c.manned == Locker)
    {
        const double reach = Ease(0., .44, c.timer) * Ease(1.55, 1.18, c.timer);
        limbs[0] = Pivot({0, 0, .38}, .06 * reach, -.32 * reach);
        limbs[0].p.z -= .08 * reach;
        limbs[1] = Pivot({0, 0, 1.057}, 0, -.24 * reach);
        limbs[1].p = limbs[1].p + limbs[0].global({0, 0, 1.057}) - Vec{0, 0, 1.057};
        for (int i = 0; i < 2; ++i)
        {
            const double side = i ? -1. : 1.;
            Grip(limbs[8 + i], limbs[2 + i], limbs[0], side,
                 {.39, side * .17, .73 + .15 * std::sin(5.7 * c.timer + side)}, reach);
        }
        return;
    }
    if (c.manned != Hatch && c.manned != Pump) return;
    const bool pump = c.manned == Pump;
    const double weight = pump ? .5 - .5 * std::sin(2. * Pi * bilge.phase) : c.work;
    const double beat = pump ? weight : std::sin(9. * Pi * c.climb);
    const double lean = pump ? .085 + .28 * weight : .15 * weight;
    limbs[0] = Pivot({0, 0, .5}, 0, -lean, .055 * beat);
    limbs[0].p.z -= .078 * weight;
    limbs[1] = Pivot({0, 0, 1.057}, .06 * beat, pump ? -.12 * beat : -.085 * beat, -.08 * beat);
    limbs[1].p = limbs[1].p + limbs[0].global({0, 0, 1.057}) - Vec{0, 0, 1.057};
    for (int i = 0; i < 2; ++i)
    {
        double side = i ? -1. : 1.;
        const Vec hands = pump ? body.local(gear[HandleNode].global({-2.475, -.224 * side, .18}))
                               : Vec{.34, side * .294, .90 + side * beat * .244};
        Grip(limbs[8 + i], limbs[2 + i], limbs[0], side, hands, pump ? 1. : weight);
        const double reach = pump ? .26 * weight : (.44 - .43 * side * beat) * weight;
        limbs[4 + i] = Pivot({0, side * .13, .41}, 0, reach);
        limbs[4 + i].p.x += (pump ? .075 * side : .11) * weight;
        limbs[4 + i].p.z += pump ? 0. : .18 * reach;
    }
}
void DeckRig::angler(const Voyage &v)
{
    gear[LeaderNode] = gear[BobberNode] = gear[FishNode] = Hidden();
    if (v.crew.manned != Angling) return;
    const auto &trip = v.trip;
    const double t = trip.fishTime;
    const double cast = trip.fishing == Casting ? Ease(.27, .86, t) : 1.;
    const double tug = trip.fishing == Biting ? .55 + .45 * std::sin(17. * t) : 0.;
    const double pull = trip.fishing == Landed ? 1. : trip.fishing == Hauling ? Ease(0., 1., t) : 0.;
    const double effort = std::sin(Pi * pull);
    const double lift = .15 + 1.12 * (1. - cast) - .19 * tug + .72 * pull + .35 * effort;
    const double windup = trip.fishing == Casting ? std::sin(Pi * Clamp(t / .6, 0., 1.)) : 0.;
    const double lean = .14 * tug - .19 * effort - .08 * windup;
    const double bob = .024 * std::sin(v.clock * 3.) - .077 * tug;
    limbs[0] = Pivot({0, 0, .49}, -.13 * pull, -lean, -.075 * tug);
    limbs[0].p.z += bob;
    limbs[1] = Pivot({0, 0, 1.057}, -.28 * pull, -.27 * tug - .11 + .32 * effort, .10 * pull);
    limbs[1].p = limbs[1].p + limbs[0].global({0, 0, 1.057}) - Vec{0, 0, 1.057};
    for (int i = 0; i < 2; ++i)
    {
        const double side = i ? -1. : 1.;
        limbs[4 + i] = Pivot({0, .135 * side, .085}, .20 * side);
        limbs[4 + i].p =
            limbs[4 + i].p + Vec{side * (.082 + .068 * effort), side * .075, .067 * effort * (1. - side)};
    }
    Pose &rod = limbs[RodNode];
    rod = {{.32 + .5 * lean, -.19, .77 + bob + .13 * pull},
           -.16 - .54 * pull - .13 * std::sin(3. * t) * tug,
           lift + .21 * windup + .03 * std::cos(3.7 * v.clock)};
    Grip(limbs[9], limbs[3], limbs[0], -1., rod.global({-.05, -.041, -.02}));
    Grip(limbs[8], limbs[2], limbs[0], 1., rod.global({.15, .13, -.045}));
    Vec tip = body.global(rod.global({2.38, 0, -.15}));
    Vec floatAt = body.global({5.51, .21 * std::sin(v.clock * 1.7), 0});
    // Convert the moving sea height back into the boat frame at the bobber.
    const Pose &boat = v.ship.pose;
    for (int j = 0; j < 2; ++j)
    {
        Vec p = boat.global(floatAt);
        floatAt.z += (v.surface(p) - p.z + .078 - .16 * tug) / Clamp(boat.vector({0, 0, 1}).z, .6, 1.);
    }
    Vec hook = tip + Vec{0., 0., -.51};
    hook = hook + (floatAt - hook) * cast;
    hook.z += .78 * std::sin(Pi * cast);
    Vec fish = body.global({1.03, -1.16, 1.41 + .046 * std::sin(6. * t)});
    hook = hook + (fish - hook) * pull;
    hook.z += 1.16 * effort;
    Pose leader = Bone({}, {0, 0, 1}, tip, hook);
    leader.scale.z = (hook - tip).length();
    gear[LeaderNode] = leader;
    if (pull < .16)
        gear[BobberNode] = {hook, 0, .43 * tug, .08 * std::sin(v.clock * 5.)};
    else
        gear[FishNode] = {hook, .31 + .19 * std::sin(9. * t), 1.16 + .21 * std::sin(12. * t),
                          .21 * std::cos(10. * t)};
}
void DeckRig::lifesaving(const Voyage &v)
{
    const auto &r = v.line;
    const auto &c = v.crew;
    if (r.paid < .025 || v.ship.lost())
        for (int i = RopeStart; i <= TieNode; i++)
            gear[i] = Hidden();
    else
    {
        const double yaw = std::atan2(r.outward.y, r.outward.x) - Pi * .5;
        gear[TieNode] = {r.cleat - r.outward * .22, yaw};
        Vec from = v.ropeAt(0.);
        for (int i = 0; i < Ropes; i++)
        {
            const Vec to = v.ropeAt((i + 1.) / Ropes);
            Pose &link = gear[RopeStart + i];
            link = Bone({}, {0, 0, 1}, from, to);
            link.scale.z = (to - from).length();
            from = to;
        }
        gear[LoopNode] = {from, yaw, .075 * std::sin(v.clock * 2.)};
    }
    if (!v.outside()) return;
    const bool climbing = r.state == Climbing;
    if (!climbing)
    {
        // Keep the head upright in world space even when the ship rolls.
        const Pose &ship = v.ship.pose;
        const Vec up = ship.local(ship.p + Vec{0, 0, 1}), ahead = Forward(c.facing);
        body.pitch = std::asin(Clamp(up.dot(ahead), -1., 1.));
        body.roll = std::atan2(up.dot(ahead.left()), up.z);
    }
    if (r.state == OnLand) return;
    if (r.state == OverRail)
    {
        const double airborne = Ease(0., .30, r.elapsed);
        for (int i = 0; i < 2; i++)
        {
            double side = i ? -1. : 1.;
            limbs[8 + i] = limbs[2 + i] = Pivot({0, side * .312, .89}, side * .56 * airborne,
                                                .61 + 1.38 * airborne, side * .93 * airborne);
            limbs[4 + i] = Pivot({0, side * .135, .467}, 0., -.4 + .44 * side, .24 * side);
        }
        limbs[0] = Pivot({0, 0, .49}, 0, -.26 * airborne);
        limbs[1] = Pivot({0, 0, 1.057}, 0, -.31 * airborne);
        limbs[1].p.x += .145 * airborne;
        return;
    }
    const double phase = climbing ? Pi * 10. * Ease(.19, .88, r.pull) : r.stroke;
    const double grip = climbing ? Ease(.04, .29, r.pull) * (1. - Ease(.79, .98, r.pull)) : 0.;
    const double swim = climbing ? 1. - Ease(0., .29, r.pull) : Ease(0., .30, r.elapsed);
    const double weight = .22 + .78 * c.moving;
    const double paddle = swim * weight;
    const double reach = std::sin(phase);
    const double lean = .17 * grip + .56 * paddle + .09 * swim;
    const double twist = .17 * reach * (paddle + grip);
    const Vec neck{0, 0, 1.057};
    limbs[0] = Pivot({0, 0, .49}, twist, -lean, .075 * reach * paddle);
    limbs[1] = Pivot(neck, -.41 * twist, .045 * swim + .32 * grip, .056 * twist);
    const Vec collar = limbs[0].global(neck) - neck;
    limbs[1].p = limbs[1].p + collar;
    limbs[6] = Pivot({-.12, 0, .46}, .36 * reach, -.25 * swim);
    limbs[7] = Pivot({-.19, 0, 1.}, -.18 * reach, -.26 * swim);
    limbs[7].p = limbs[7].p + collar;
    for (int i = 0; i < 2; i++)
    {
        const double side = i ? -1. : 1., alternating = side * reach;
        Vec hand{.27 + .42 * paddle + .23 * alternating * weight,
                 side * (.405 + .11 * std::cos(phase) * side), .77 + .16 * side * std::cos(phase)};
        if (climbing)
        {
            // Follow alternate handholds on the same moving rope as the mesh.
            double t = 1. - Ease(.195, .83, r.pull);
            const double len = Clamp((r.end - r.cleat).length(), 1., 10.);
            Vec line = body.local(v.ropeAt(Clamp(t - (.10 + .19 * alternating) / len, 0., 1.)));
            line.z = Clamp(line.z, .72, 1.25);
            line.x = Clamp(line.x, .18, .435);
            line.y = side * .079;
            hand = hand + (line - hand) * grip;
        }
        if (!climbing)
        {
            const Vec shoulder = limbs[0].global({0, side * .315, .877});
            const Vec reachToPalm = hand - shoulder;
            hand = shoulder + reachToPalm.unit() * Clamp(reachToPalm.length(), .0, .415);
        }
        Grip(limbs[8 + i], limbs[2 + i], limbs[0], side, hand, Clamp(grip + swim, .0, 1.));
        const double kick = swim * (-.77 - .26 * weight + .33 * side * std::sin(phase * 2.)) +
                            grip * (.19 + .51 * alternating);
        limbs[4 + i] = Pivot({0, side * .135, .467}, .073 * side, kick, .14 * side * (swim + grip));
        limbs[4 + i].p.z += grip * (.123 + .094 * alternating);
    }
}

void DeckRig::evaluate(const Voyage &v)
{
    gear[0] = Pivot({-4.03, 0, Deck(-4.03, 0) + 1.02}, 0, 0, 2.8 * v.rudder);
    gear[1] = Pivot({-1.08, 1.05, 0}, 12. * v.canvas);
    gear[2] = Pivot({8.65, 0, Deck(8.65, 0) + .49}, 0, v.anchor * 15.);
    gear[3].p.z = -5.74 * v.anchor;
    gear[4] = Pivot({0, 0, 3.69}, 0, 0, 0, {1, 1, 1 + 5.74 * v.anchor / 1.19});
    for (int g = 0; g < 6; g++)
    {
        gear[BarrelStart + g] = v.gunPose(g);
        gear[CarriageStart + g] = v.carriagePose(g);
        RollTrucks(&gear[TruckStart + 4 * g], gear[CarriageStart + g], g);
    }
    for (int i = SwordNode; i < LimbCount; ++i)
        limbs[i] = Hidden();
    gear[TargetNode] = PracticeTarget();
    gear[TargetNode].pitch = .34 * std::sin(9. * v.targetKick) * v.targetKick;
    for (int i = 0; i < ZoneCount; i++)
    {
        bool fixing = v.crew.manned == Patch && v.crew.patch == i && v.repairTime >= .765;
        gear[MendStart + i] = (v.ship.patches & (1 << i)) || fixing ? PatchMount(i) : Hidden();
    }
    int station = v.crew.manned;
    if (station == Patch)
        carpenter(v);
    else if (station >= FirstGun && station < StationCount)
        gunner(v, station - FirstGun, Clamp(v.crew.timer * 5., 0., 1.));
    else
        deckhand(v);
    raider[0] = v.gunPose(1, true);
    raider[1] = v.carriagePose(1, true);
    RollTrucks(raider + 2, raider[1], 1);
    rigging(v);
    hold(v);
    angler(v);
    lifesaving(v);
}
void DeckRig::atEyeLevel(const Voyage &v, const View &view)
{
    if (!view.firstPerson) return;
    // Only cull geometry enclosing the lens. Hands, tools, boots and scenery
    // are still the same posed meshes, with the same contacts as in chase view.
    for (int i : {0, 1, 6, 7})
        limbs[i] = Hidden();
    if (v.crew.manned == Walk && !v.outside() && v.crew.tool == EmptyHands)
    {
        const Vec dir = view.focus - view.eye;
        body.yaw = std::atan2(dir.y, dir.x) - v.ship.pose.yaw;
    }
}

namespace
{
View CrewEyes(const Voyage &v, double pan, double tilt, double zoom)
{
    const Sailor &c = v.crew;
    const Pose &ship = v.ship.pose;
    const Lifeline &r = v.line;
    const bool swimming = r.state == Swimming, climbing = r.state == Climbing;
    const bool station = c.manned >= Wheel;
    const bool gun = c.manned >= FirstGun && c.manned < StationCount;
    const bool pistol = c.tool == Flintlock;
    const double kick = pistol ? c.pistolKick : 0.;
    const double heading = ship.yaw;
    double yaw = (v.outside() && !climbing ? r.headingAtExit : heading) + pan +
                 (station || climbing ? c.facing : std::atan2(2.83, 4.15));
    double pitch = -(pistol || c.scoped ? .042 : .135) - tilt;
    if (gun)
        pitch = v.elevation[c.manned - FirstGun] - .089 - tilt;
    else if (c.manned == Hatch)
        pitch = (c.below ? .51 : -.67) - tilt;
    else if (climbing)
        pitch = .59 * (1. - Ease(.68, 1., r.pull)) - tilt;
    else if (station)
        pitch = (c.manned == Wheel ? -.16 : c.manned == Sheets ? .33 : -.42) - tilt;
    // Keep the horizon level. Filter out the large foot excursion on steps
    // and use small, speed-dependent head motion without steering the player.
    const double stride = c.moving * (1. - c.airBlend) * (pistol || c.scoped ? .18 : 1.);
    const double bob = (.013 + .007 * c.sprint) * std::cos(2. * c.gait) * stride;
    const double sway = .019 * std::sin(c.gait) * stride;
    const double eyeHeight = 1.414 + bob + c.stepLift - .079 * c.landing;
    Vec eye = ship.global(c.foot + Vec{0, 0, eyeHeight});
    if (v.outside() && !climbing)
    {
        eye = r.position + Vec{0, 0, eyeHeight};
        if (swimming)
        {
            eye.z = v.surface(r.position) + .398 + .054 * std::sin(2. * r.stroke) +
                    .83 * (1. - Ease(0., .245, r.elapsed));
            pitch += .055;
        }
    }
    if (gun) eye = eye - ship.vector(Forward(c.facing) * (GunTravel * v.kick(c.manned - FirstGun)));
    if (!v.inside() && c.manned != Hatch && !c.below) eye.z = Clamp(eye.z, v.surface(eye) + .205, 1600.);
    eye = eye + Forward(yaw).left() * sway;
    yaw -= .009 * kick;
    pitch = Clamp(pitch + .064 * kick + .009 * std::sin(31. * v.clock) * v.ship.shudder, -1.39, 1.38);
    const Vec ray = Forward(yaw) * std::cos(pitch) + Vec{0, 0, std::sin(pitch)};
    double fov = c.scoped
                     ? 2. * std::atan(std::tan(24. * Rad) * zoom / 4.5) / Rad
                     : Clamp((pistol ? 66. : 73.) + (zoom - 1.) * 26. + 3. * stride * c.sprint, 54., 88.);
    return {eye, eye + ray * 12., fov, .78, true};
}
} // namespace
View DeckView(const Voyage &v, int mode, double azimuth, double elevation, double zoom)
{
    const Sailor &c = v.crew;
    const Pose &b = v.ship.pose;
    Vec centre = c.foot + Vec{.30, 0, 1.07}, offset{-4.15, -2.83, 2.23};
    double fov = 48.;
    const bool close = (mode == 0 || mode == EyesMode) && !v.ship.lost();
    if (close && mode == EyesMode && v.trip.survey <= 0.) return CrewEyes(v, azimuth, elevation, zoom);
    double minAspect = close ? .74 : mode == 8 ? .90 : mode == 6 ? .91 : mode < 3 || mode >= 7 ? 1.05 : 1.45;
    if (close && v.outside())
    {
        const auto &r = v.line;
        const double rise = Ease(.03, .5, r.elapsed);
        const double high = r.state == OverRail ? 1.07 : r.state == OnLand ? 1.1 : .92;
        Vec focus = r.position + Vec{0, 0, high};
        const double yaw = r.headingAtExit + std::atan2(2.83, 4.15) + azimuth;
        const double tilt = Clamp(.36 + elevation, -.075, 1.43);
        const double boom = zoom * (r.state == Swimming ? 3.76 : 4.85);
        Vec delta = (Forward(yaw) * (-std::cos(tilt)) + Vec{0, 0, std::sin(tilt)}) * boom;
        if (r.state == Climbing)
        {
            // At the waist a side-on view reveals each hand finding the rope.
            // Pull farther out where the bow and stern curve away.
            const double end = Ease(6., 10., std::abs(r.cleat.x));
            delta = b.vector(r.outward * (1.34 + 1.64 * end) + r.outward.left() * (4.14 - .68 * end) +
                             Vec{0, 0, .83}) *
                    zoom;
            focus = focus + b.vector(r.outward * (-.21));
        }
        Vec eye = focus + delta;
        // Keep the boom above the sea. A high view clears the gunwale when
        // the swimmer is looking out to sea with the ship at their back.
        if (r.state != Climbing)
        {
            const Vec local = b.local(eye);
            const double behind = Clamp(Beam(local.x) + .68 - std::abs(local.y), 0., 1.) *
                                  Ease(-11.8, -9.5, local.x) * Ease(12.5, 10.8, local.x);
            const Vec ray = b.local(focus);
            const double near = Ease(2.0, .15, std::abs(ray.y) - Beam(ray.x));
            eye.z += behind * (3.65 + 2.2 * near) * rise;
        }
        eye.z = Clamp(eye.z, v.surface(eye) + .94, 1500.);
        if (r.state == OnLand) eye.z = Clamp(eye.z, v.distance(eye, 1) + .48, 1500.);
        return {eye, focus, r.state == Climbing ? 53. : 57., .74};
    }
    if (close && v.trip.survey > 0.)
    {
        const Vec focus = GateSite + Vec{0, 0, 6.42};
        const Vec toGate = (GateSite - b.p.flat()).unit();
        // Sight from the outer rail, clear of the rotating foresail.
        const double distance = v.gateDistance();
        const double rail = 5.1 + 4.8 * std::abs(toGate.dot(Forward(b.yaw)));
        const Vec eye = b.p.flat() + toGate * Clamp(distance - 5.5, 0., rail) - toGate.left() * 1.65 +
                        Vec{0., 0., 6.24 + b.p.z * .24};
        const double span = (focus - eye).length();
        return {eye, focus, 2. * std::atan(6.36 / span) / Rad, .94};
    }
    if (close && c.manned == Hatch)
    {
        Vec look = {1.26, 0, c.foot.z + .76};
        Vec camera = v.inside() ? Vec{-.41, -1.57, 1.16} : Vec{-.40, -1.7, 5.78};
        return {b.global(camera), b.global(look), 62., 1.03};
    }
    if (close && c.below)
    {
        if (c.manned == Locker || (c.manned == Walk && c.destination == Walk && !c.moving &&
                                   (v.notice == CoolerFitted || v.notice == Supplies) && c.foot.x < -6.7))
        {
            return {b.global({-6.81, 1.84, 1.21}), b.global({-7.43, 0, .47}), 75., .96};
        }
        double yaw = azimuth;
        double boom = 3.28;
        if (c.manned == Patch)
        {
            const double direction = c.foot.x > 0 ? 1. : -1.;
            yaw = c.facing - direction * (c.patch < 5 ? 1. : -1.) * 1.065 + azimuth;
            boom = 2.78;
        }
        if (c.manned == Pump)
        {
            yaw = 1.41 + azimuth;
            boom = 2.19;
        }
        const Vec dir = Forward(yaw);
        // Trace the boom in ship coordinates. When backed into a wall the
        // sailor can still see and turn from eye level without removing ribs.
        const Vec pivot = c.foot.flat();
        double requested = boom * zoom, span = requested;
        if (!InHold(pivot, pivot - dir * span, .14))
        {
            double lo = 0., hi = span;
            for (int i = 0; i < 9; ++i)
            {
                const double mid = (lo + hi) * .5;
                if (InHold(pivot, pivot - dir * mid, .14))
                    lo = mid;
                else
                    hi = mid;
            }
            span = lo;
        }
        if (span < 1.20)
        {
            Vec eye = c.foot + Vec{0, 0, 1.44};
            Vec look = eye + dir + Vec{0, 0, -std::tan(Clamp(.12 + elevation, -.84, .93))};
            return {b.global(eye), b.global(look), 76., .7, true};
        }
        const double lookUp = Clamp(elevation, -.82, 1.15);
        Vec focus = c.foot + Vec{0, 0, 1.02 - .80 * lookUp};
        Vec eye = pivot - dir * span;
        eye.z = Clamp(1.22 + lookUp * .81, Clamp(v.bilge.depth + HoldDeck + .21, .02, 1.51), 1.54);
        if (c.manned == Walk) focus = focus + dir.left() * (.735 * Ease(1.3, 2.9, span));
        if (c.manned == Patch || c.manned == Pump) focus = focus + Forward(c.facing) * .44 - Vec{0, 0, .13};
        return {b.global(eye), b.global(focus), Clamp(76. + (2.8 - span) * 9., 62., 86.), .70};
    }
    if (close && (c.scoped || c.tool == Flintlock))
    {
        double yaw = b.yaw + std::atan2(2.83, 4.15) + azimuth, pitch = Clamp(-.042 - elevation, -.85, .68);
        if (c.tool == Flintlock)
        {
            pitch += .048 * c.pistolKick;
            yaw -= .008 * c.pistolKick;
        }
        Vec flat = Forward(yaw), ray = flat * std::cos(pitch) + Vec{0, 0, std::sin(pitch)};
        Vec eye = b.global(c.foot + Vec{0, 0, c.scoped ? 1.43 : 1.29});
        if (c.scoped)
        {
            Vec lens = eye + ray * .46 - flat.left() * .16;
            return {lens, lens + ray * 35., 2. * std::atan(std::tan(24. * Rad) * zoom / 4.5) / Rad, .6};
        }
        Vec shoulder = eye - flat.left() * .76 - ray * (2.11 * zoom + .058 * c.pistolKick);
        return {shoulder, shoulder + ray * 12., 48., .87};
    }
    if (close && c.manned == Angling)
    {
        double show = v.trip.fishing == Landed    ? 1.
                      : v.trip.fishing == Hauling ? Ease(.24, 1.06, v.trip.fishTime)
                                                  : 0.;
        centre = c.foot + Vec{.37 * show, 2.72 - 2.15 * show, -.61 + 1.79 * show};
        offset = Vec{-6.55, 1.32, 3.64} * (1. - show) + Vec{-.81, 3.58, .49} * show;
        fov = 57. - 11. * show;
        minAspect = 1.38;
    }
    else if (close && c.tool == Cutlass)
    {
        // Look over the sword arm; keep the camera heading aligned with the blade.
        centre = c.foot - Forward(std::atan2(2.83, 4.15) + azimuth).left() * .58 + Vec{0, 0, .96};
        offset = {-3.6, -2.455, 2.98};
    }
    else if (close && c.manned == Patch)
    {
        Pose mount = PatchMount(c.patch);
        centre = c.foot + mount.vector({.188, -.12, .87});
        offset = mount.vector({-1.38, -3.15, 1.15});
        fov = 47.;
        minAspect = 1.23;
    }
    else if (mode == 1 && !v.ship.lost())
    {
        centre = {2, 0, 3.3};
        offset = {-25, -9.9, 10.7};
        fov = 51;
    }
    else if (mode == 7 && !v.ship.lost())
    {
        int zone = c.patch >= 0 ? c.patch : v.ship.lastWound;
        Pose mount = PatchMount(zone < 0 ? 2 : zone);
        centre = mount.p + Vec{0, 0, .86};
        offset = mount.vector({-10.7, -2.42, 3.24});
        fov = 39.;
    }
    else if (mode == 2 || v.ship.lost())
    {
        centre = {0, 0, 8.85};
        offset = {15.5, -40, 6.9};
        fov = 45;
    }
    else if (close && c.manned == Wheel)
    {
        centre = c.foot + Vec{.52, 0, .98};
        offset = {-.48, -3.68, 2.06};
        fov = 54.;
    }
    else if (close && c.manned >= FirstGun && c.manned < StationCount)
    {
        int g = c.manned - FirstGun;
        double rail = g < 3 ? 1. : -1., side = (g % 3 == 0 ? 1. : -1.) * rail;
        double turn = std::atan2(std::sin(azimuth), std::cos(azimuth)),
               orbit = Clamp((std::abs(turn) + std::abs(elevation)) / 1.3, 0., 1.);
        double follow = 1. - orbit, yaw = v.aim[g] * follow;
        Vec dir = Forward(yaw + rail * Pi * .5);
        double pitch = v.gunPose(g).vector({0, rail, 0}).z;
        double mid = g % 3 == 1 ? follow : 0.;
        Vec pivot = GunPivot(g);
        Vec framing = dir.left() * (side * (.93 * follow + 1.10 * mid)) - dir * .33;
        offset = dir * (-3.48 - 1.10 * follow) + dir.left() * (side * (1.4 + .38 * mid));
        Vec boom = framing + offset;
        double scale = 1.;
        if (g % 3 == 1 && pivot.x + boom.x > 5.17) scale = (5.17 - pivot.x) / boom.x;
        if (rail * (pivot.y + boom.y * scale) < -2.36) scale = (-rail * 2.36 - pivot.y) / boom.y;
        scale = orbit + follow * scale;
        centre = pivot + framing * scale + Vec{0, 0, (.33 + 1.25 * pitch) * follow};
        offset = (offset + Vec{0, 0, 1.26 + (.23 - 2.55 * pitch) * follow}) * scale;
        fov = 51. + 38. * Clamp(.9 - scale, 0., .35);
        minAspect = 1.52;
    }
    else if (close && c.manned == Sheets)
    {
        centre = {0, 0, 8.62};
        offset = {-28.4, -16.4, 9.25};
        fov = 52.;
        minAspect = 1.14;
    }
    else if (close && c.foot.x > 5.35)
    {
        const double forecastle = Ease(5.35, 7.88, c.foot.x);
        // The higher bow changes camera height, not the direction of W.
        offset.z = offset.z * (1. - forecastle) + .86 * forecastle;
        fov += 9. * forecastle;
    }
    Vec aim = v.ship.lost() ? b.p.flat() + Vec{0, 0, 2} : b.global(centre);
    double yaw = b.yaw;
    if (mode >= 3 && mode <= 6 && !v.ship.lost())
    {
        constexpr Vec islands[] = {{21, 79, 9}, {-84, 57, 4.6}, {48, -121, 11}};
        constexpr Vec offsets[] = {{10, -95, 6}, {9, -77, 6.4}, {-50, -76, 3}, {6, -146, 479}};
        Pose group = IslandsAt(b.p);
        aim = mode == 6 ? b.p.flat() : IslandPoint(group, islands[mode - 3]);
        offset = offsets[mode - 3] * (mode == 6 ? 1. : group.scale.x);
        yaw = mode == 6 ? 0. : group.yaw;
        fov = 40.;
    }
    if (mode == 8)
    {
        aim = b.p.flat() + Vec{0, -7, 9.20};
        offset = {-48, 22.75, -6.4};
        yaw = 0.;
        fov = 35;
    }
    double angle = yaw + std::atan2(offset.y, offset.x) + azimuth;
    double tilt =
        Clamp(std::atan2(offset.z, offset.flat().length()) + elevation, mode == 8 ? -.55 : -.1, 1.48);
    Vec eye = aim + (Forward(angle) * std::cos(tilt) + Vec{0, 0, std::sin(tilt)}) * (offset.length() * zoom);
    // Keep the jolt local to the ship. A distant chart should stay steady.
    if (mode < 3 || mode == 7 || mode == 8)
    {
        const double bump = v.ship.shudder * v.ship.shudder * .105 + v.flash * .037;
        eye = eye + Forward(yaw).left() * (bump * std::sin(27. * v.clock));
        eye.z += bump * std::sin(21. * v.clock);
    }
    eye.z = Clamp(eye.z, v.surface(eye) + 1.25, 1500);
    return {eye, aim, fov, minAspect};
}
} // namespace FirstSea
