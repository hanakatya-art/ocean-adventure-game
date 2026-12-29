#include "DeckRig.h"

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
    for (int i = 0; i < 4; ++i)
    {
        Vec centre = TruckCentre(g, i);
        double lever = centre.x - GunPivot(g).x;
        Pose wheel{{}, carriage.yaw, 0, -lever * carriage.yaw / .216};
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
    body.p = body.p - body.vector({.29 * kick, 0, 0});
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
        Vec target = body.local(gear[CarriageStart + gun].global(GunGrip(gun, side))) - Vec{.32 * kick, 0, 0};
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
    double stride = c.airborne ? 0. : c.moving, run = c.sprint * stride;
    double swing = std::sin(c.gait) * stride, pulse = std::sin(t * 2.45);
    double jump = c.airborne ? Clamp((c.foot.z - v.floorAt(c.foot)) * 2., .14, 1.) : 0.;
    double slash = c.swing > 0. ? .24 * (v.handTool().yaw + .29) : 0.;
    int station = c.manned;
    bool working = station >= 0;
    double drop = .094 * c.landing;
    double lean = working ? .094 : .092 * stride + .17 * run + .13 * jump + .18 * c.landing;
    body = {c.foot, c.facing};
    body.p.z += .006 + (.046 + .042 * run) * std::abs(swing);
    limbs[0] = Pivot({0, 0, .49}, slash - (.09 + .11 * run) * swing, -lean, .034 * swing);
    limbs[0].p.z += .012 * pulse - drop;
    limbs[1] = Pivot({0, 0, 1.057}, .063 * swing + .064 * std::sin(t * 1.8), -.23 * lean + .024 * pulse,
                     .043 * swing);
    limbs[1].p = limbs[1].p + Vec{lean * .46, 0, .014 * pulse - lean * lean * .26 - drop};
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
            double reach = Clamp(c.timer * 5., 0., 1.);
            extend += reach * (station == Wheel ? .58 : station == Sheets ? .29 : .19);
            raise += reach * (a - raise);
            spread = -side * reach * (station == Wheel ? .032 : .23);
        }
        limbs[2 + i] = Pivot({0, side * .309, .89}, spread, raise, 0, {1, 1, extend});
        limbs[2 + i].p.x += lean * .42;
        limbs[2 + i].p.z -= drop;
        limbs[8 + i] = limbs[2 + i];
        double lift = (.061 + .076 * run) * Clamp(-side * std::cos(c.gait), 0., 1.) * stride;
        double kick = (.71 + .22 * run) * swing * side + jump * (.77 * side - .14);
        limbs[4 + i] = Pivot({0, side * .135, .467}, 0, kick, side * .13 * jump);
        limbs[4 + i].p.z += lift - (.046 + .042 * run) * std::abs(swing) + .067 * jump;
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
    constexpr double tops[] = {13.82, 20.96, 11.31, 16.32};
    constexpr double spans[] = {6.75, 3.44, 4.67, 2.55};
    // Positions are measured on the restored Windward model before bracing.
    constexpr Vec clews[][2] = {{{-5.05, -5.24, 5.15}, {3.81, 4.92, 5.53}},
                                {{-3.43, -3.38, 14.75}, {2.13, 3.17, 15.12}},
                                {{2.92, -3.62, 4.67}, {9.06, 3.39, 5.05}},
                                {{3.89, -2.50, 12.02}, {8.01, 2.36, 12.39}}};
    const Vec original = Forward(-.72).left();
    for (int j = 0; j < 4; ++j)
    {
        const double mast = j < 2 ? -1.08 : 5.56;
        const Vec pivot{mast, 0, tops[j]};
        const double turn = v.yardAngle(j) + .72;
        const double height = .057 + .943 * v.sailHeight(j);
        const Pose &yard = gear[YardStart + j] = Pivot(pivot, turn);
        const Pose &cloth = gear[11 + j] = Pivot(pivot, turn, 0, 0, {1, 1, height});
        for (int end = 0; end < 2; ++end)
        {
            const int n = 2 * j + end;
            const double side = end ? 1. : -1.;
            Vec tip = pivot + Vec{.29, 0, .09} + original * (side * spans[j]);
            Vec pin = j < 2 ? Vec{-5.66, side * 2.82, 4.36} : Vec{-.98, side * 3.26, 2.51};
            run(n, yard.global(tip), pin);
            Vec corner = clews[j][end];
            corner.z = tops[j] + height * (corner.z - tops[j]);
            Vec sheet = j < 2 ? Vec{-.41, side * 3.28, 2.51} : Vec{3.75, side * 3.13, 2.51};
            if (j % 2)
                sheet = gear[YardStart + j - 1].global(Vec{mast + .29, 0, tops[j - 1] + .09} +
                                                       original * (side * spans[j - 1] * .66));
            run(8 + n, cloth.global(corner), sheet);
        }
    }
    const Vec lateenHead{-12.93, .17, 16.46};
    Pose lateen = gear[YardStart + 4] = Pivot({-7.75, 0, 0}, v.yardAngle(4));
    const double scale = .13 + .87 * v.sailHeight(4);
    lateen.scale = {scale, scale, scale};
    lateen.p = gear[YardStart + 4].global(lateenHead) - lateen.vector(lateenHead * scale);
    gear[15] = lateen;
    run(16, lateen.global(Vec{-12.13, .66, 6.55} * scale), {-10, .18, 4.89});
    run(17, lateen.global(Vec{-5.87, -.51, 7.4} * scale), {-6.97, -.5, 4.21});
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
}
View DeckView(const Voyage &v, int mode, double azimuth, double elevation, double zoom)
{
    const Sailor &c = v.crew;
    const Pose &b = v.ship.pose;
    Vec centre = c.foot + Vec{.30, 0, 1.07}, offset{-4.15, -2.83, 2.23};
    double fov = 48.;
    bool close = mode == 0 && !v.ship.lost();
    double minAspect = close ? .74 : mode == 8 ? .90 : mode == 6 ? .91 : mode < 3 || mode >= 7 ? 1.05 : 1.45;
    if (close && c.manned == Hatch)
    {
        Vec look = {1.26, 0, c.foot.z + .76};
        Vec camera = v.inside() ? Vec{-.41, -1.57, 1.16} : Vec{-.40, -1.7, 5.78};
        return {b.global(camera), b.global(look), 62., 1.03};
    }
    if (close && c.below)
    {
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
        Vec flat = Forward(yaw), ray = flat * std::cos(pitch) + Vec{0, 0, std::sin(pitch)};
        Vec eye = b.global(c.foot + Vec{0, 0, c.scoped ? 1.43 : 1.29});
        if (c.scoped)
        {
            Vec lens = eye + ray * .46 - flat.left() * .16;
            return {lens, lens + ray * 35., 2. * std::atan(std::tan(24. * Rad) * zoom / 4.5) / Rad, .6};
        }
        Vec shoulder = eye - flat.left() * .76 - ray * (2.11 * zoom);
        return {shoulder, shoulder + ray * 12., 48., .87};
    }
    if (close && c.tool == Cutlass)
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
        centre = {0, 0, 10.1};
        offset = {-25., -14., 8.8};
        fov = 52.;
        minAspect = 1.14;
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
    double bump = v.ship.shudder * .13 + v.flash * .045;
    eye.z += bump * std::sin(66 * v.clock);
    eye.y += bump * std::sin(87 * v.clock);
    eye.z = Clamp(eye.z, v.surface(eye) + 1.25, 1500);
    return {eye, aim, fov, minAspect};
}
} // namespace FirstSea
