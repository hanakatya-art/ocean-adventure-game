#include "Voyage.h"
#include <initializer_list>
namespace FirstSea
{
double Clamp(double x, double a, double b)
{
    return x < a ? a : x > b ? b : x;
}
double Ease(double a, double b, double x)
{
    double t = Clamp((x - a) / (b - a), 0., 1.);
    return t * t * (3. - 2. * t);
}
Vec Forward(double angle)
{
    return {std::cos(angle), std::sin(angle), 0};
}
Vec Pose::vector(Vec v) const
{
    const double co = std::cos(roll), si = std::sin(roll), cp = std::cos(pitch), sp = std::sin(pitch);
    const Vec axis = Forward(yaw);
    const double y = co * v.y - si * v.z, z = si * v.y + co * v.z;
    return axis * (cp * v.x - sp * z) + axis.left() * y + Vec{0, 0, sp * v.x + cp * z};
}
Vec Pose::local(Vec world) const
{
    const Vec d = world - p;
    return {d.dot(vector({1, 0, 0})), d.dot(vector({0, 1, 0})), d.dot(vector({0, 0, 1}))};
}
namespace
{
constexpr double GunX[] = {-2.8, 1.38, 5.52};
constexpr double H = FixedDt;
constexpr double GunReturn = .96;
constexpr double Limits[] = {-10., -5.6, -1.2, 3.2, 7.62, 11.2};
double ShiftToward(double x, double target, double step)
{
    return x + Clamp(target - x, -step, step);
}
double WrapAngle(double t)
{
    return std::atan2(std::sin(t), std::cos(t));
}
double Side(int g)
{
    return g < 3 ? 1. : -1.;
}
Vec Rotate(Vec p, double angle)
{
    const Vec f = Forward(angle);
    return f * p.x + f.left() * p.y;
}
double Sheer(double x)
{
    const double a = Clamp(-x - 3, 0, 7) / 7., b = Clamp(x - 4, 0, 7.2) / 7.2;
    return 2.04 + .98 * a * a + .85 * b * b;
}
struct Swell
{
    double x, y, a, k, w, phase;
};
constexpr Swell Waves[] = {
#define SWELL(X, Y, A, K, W, F) {X, Y, A, K, W, F},
#include "../../Content/FirstSea/Shaders/Swells.ush"
#undef SWELL
};
struct Flow
{
    Vec mean, orbital;
};
Flow WaterAt(Vec p, double time, double spin, const Climate &sea, Vec origin)
{
    Flow flow{Forward(-.98 + .22 * std::sin(p.x / 60. + p.y / 90.)) * sea.current, {}};
    // Orbital velocity at hull depth and net Stokes drift, using the actual wave phases.
    for (const auto &w : Waves)
    {
        Vec d = Rotate({w.x, w.y}, spin);
        double a = sea.waves * w.a * std::exp(-1.35 * w.k);
        flow.orbital =
            flow.orbital + d * (a * w.w * std::sin(d.dot(p - origin) * w.k - w.w * time + w.phase));
        flow.mean = flow.mean + d * (a * a * w.k * w.w);
    }
    return flow;
}
bool CrossesBox(Vec a, Vec b, double x0, double x1, double y0, double y1)
{
    double enter = 0, exit = 1;
    auto slab = [&](double start, double end, double lo, double hi) {
        const double d = end - start;
        if (std::abs(d) < 1.e-9) return start > lo && start < hi;
        const double first = ((d > 0 ? lo : hi) - start) / d, last = ((d > 0 ? hi : lo) - start) / d;
        if (first > enter) enter = first;
        if (last < exit) exit = last;
        return exit > enter;
    };
    return slab(a.x, b.x, x0, x1) && slab(a.y, b.y, y0, y1);
}
bool CanWalk(Vec a, Vec b)
{
    if (b.x < -9.52 || b.x > 8.23 || std::abs(b.y) > Beam(b.x) - .38) return false;
    if (std::abs(Deck(a.x, a.y) - Deck(b.x, b.y)) > MaxStep) return false;
    auto stair = [](Vec p) { return std::abs(std::abs(p.y) - 2.) <= .48; };
    if ((a.x < -4 || b.x < -4) && (a.x > -5.6 || b.x > -5.6) && stair(a) != stair(b)) return false;
    if ((a.x > 7.05 || b.x > 7.05) && (a.x < 7.62 || b.x < 7.62) &&
        (std::abs(a.y) < .48) != (std::abs(b.y) < .48))
        return false;
    const Vec delta = (b - a).flat();
    const double length = delta.dot(delta);
    auto disc = [&](Vec centre, double radius) {
        const Vec towards = centre - a.flat();
        const Vec d = towards - delta * (length > 0 ? Clamp(delta.dot(towards) / length, 0, 1) : 0.);
        return d.dot(d) < radius * radius;
    };
    for (double x : {-1.08, 5.56, -7.75})
        if (disc({x, 0}, x == -1.08 ? .59 : .5)) return false;
    if (CrossesBox(a, b, -4.40, -3.66, -.86, .86) || CrossesBox(a, b, -1.46, -.70, .43, 1.54) ||
        CrossesBox(a, b, 2.83, 3.88, -4., -1.54) || CrossesBox(a, b, 6.51, 7.56, 1.04, 4.))
        return false;
    for (double x : GunX)
    {
        if ((a.x < x - 1.09 && b.x < x - 1.09) || (a.x > x + 1.09 && b.x > x + 1.09)) continue;
        double y = Beam(x) - .88;
        if (disc({x, y}, 1.09) || disc({x, -y}, 1.09)) return false;
    }
    return true;
}
bool SolidTimber(Vec p)
{
    // The mast itself is solid, not the larger clearance used by the feet.
    if (p.x < -10.1 || p.x > 11.16 || p.z < -1.91) return false;
    if (std::abs(p.y) < .22)
        for (double x : {-1.08, 5.56, -7.75})
        {
            const double radius = x == -1.08 ? .205 : .164;
            const double dx = p.x - x;
            if (dx * dx + p.y * p.y < radius * radius && p.z < (x == -1.08 ? 25. : 19.)) return true;
        }
    return p.z <= 5. && std::abs(p.y) <= Beam(p.x) && p.z <= Deck(p.x, p.y);
}
bool InsideHull(Vec p)
{
    return p.x >= -10.1 && p.x <= 11.16 && std::abs(p.y) <= Beam(p.x) + .17 && p.z > -1.91 &&
           p.z < Deck(p.x, p.y) + .60;
}
} // namespace
bool Walkable(Vec p)
{
    return CanWalk(p, p);
}
double Beam(double x)
{
    return 3.29 * (1 - .29 * std::pow(Clamp(-x, 0, 10) / 10., 2.4) -
                   .991 * std::pow(Clamp(x, 0, 11.2) / 11.2, 2.65));
}
double Deck(double x, double y)
{
    const double z = Sheer(x);
    if (x <= -5.6) return z + 1.78;
    if (x >= 7.62) return z + .79;
    if (x < -3.7 && std::abs(std::abs(y) - 2.) <= .48) return z + 1.78 * (-3.7 - x) / 1.9;
    if (x > 6.77 && std::abs(y) < .48) return z + .79 * (x - 6.77) / .85;
    if (std::abs(x - 1.27) < .9 && std::abs(y) < .97) return z + .174;
    return z;
}
Vec GunPivot(int g)
{
    double x = GunX[g % 3];
    return {x, Side(g) * (Beam(x) - .88), Sheer(x) + .89};
}
Station Spot(int place)
{
    Station s{};
    switch (place)
    {
    case Wheel:
        s.at = {-4.76, 0};
        break;
    case Sheets:
        s.at = {-1.76, 1.05};
        break;
    case Capstan:
        s.at = {8.03, 0};
        break;
    default: {
        if (place < FirstGun || place >= StationCount) return s;
        int g = place - FirstGun;
        s.at = GunPivot(g);
        s.at.y -= Side(g) * 1.23;
        s.facing = Side(g) * Pi / 2;
    }
    }
    s.at.z = Deck(s.at.x, s.at.y);
    return s;
}
Station Voyage::station(int place) const
{
    if (place == Hatch)
        return crew.below ? Station{{.42, -.94, HoldDeck}, 0} : Station{{.08, 0, Deck(.08, 0)}, 0};
    if (place == Pump) return {{-2.14, 0, HoldDeck}, Pi};
    if (place == Angling) return {{2.57, 2.71, Deck(2.57, 2.71)}, Pi * .5};
    if (place == Locker) return {{-7.03, 0, HoldDeck}, Pi};
    Station s = Spot(place);
    if (place < FirstGun || place >= StationCount) return s;
    int g = place - FirstGun;
    s.facing += aim[g];
    Vec foot = GunPivot(g) - Forward(s.facing) * 1.23;
    double deckX = Clamp(foot.x, -3.68, 6.45);
    foot.y -= Side(g) * std::abs(foot.x - deckX);
    foot.x = deckX;
    foot.z = Deck(foot.x, foot.y);
    s.at = foot;
    return s;
}
Vec PatchSpot(int zone)
{
    constexpr Vec stops[] = {{-7.78, 2.04}, {-1.57, 2.57}, {.03, 2.59}, {4.16, 2.36}, {8.12, 1.13}};
    Vec p = stops[zone % 5];
    if (zone >= 5) p.y *= -1.;
    p.z = Deck(p.x, p.y);
    return p;
}
Pose PatchMount(int zone)
{
    const int i = zone % 5;
    const double x = (Limits[i] + Limits[i + 1]) * .5, side = zone < 5 ? 1. : -1.;
    const double slope = side * (Beam(x + .01) - Beam(x - .01)) / .02;
    Pose mount{{x, side * 1.016 * Beam(x), Sheer(x) - .96}, std::atan(slope) - side * Pi / 2.};
    mount.p = mount.global({-.16, 0, 0});
    return mount;
}
Pose PracticeTarget()
{
    return {{3.36, -1.98, Deck(3.36, -1.98) + 1.32}, 1.95};
}
double HammerBeat(double progress)
{
    double result = 0;
    for (double hit : {.45, .58, .71})
        result += Ease(hit - .052, hit, progress) * (1. - Ease(hit + .009, hit + .077, progress));
    return result;
}
// A 512 m local depth map and the matching meshes travel together. The
// surrounding water in every sector is deep, including every grid seam.
Pose IslandsAt(Vec world)
{
    auto tile = [](double x) {
        return int(Clamp(std::floor(x / SectorWidth + .5), -OuterSector, OuterSector));
    };
    int east = tile(world.x), north = tile(world.y);
    if (!east && !north) return {};
    unsigned state = unsigned(east + OuterSector + (north + OuterSector) * (2 * OuterSector + 1)) + 17u;
    auto sample = [&]() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return double(state >> 8) / 16777216.;
    };
    // Disperse the adjacent integer seeds before sampling the two coast offsets.
    for (int i = 0; i < 4; ++i)
        sample();
    Vec centre{east * SectorWidth + (sample() - .5) * 1730, north * SectorWidth + (sample() - .5) * 1730};
    const double scale = .78 + .57 * sample();
    return {centre, 2 * Pi * sample(), 0, 0, {scale, scale, scale}};
}
Vec IslandPoint(const Pose &group, Vec local)
{
    return group.global(local * group.scale.x);
}
double Voyage::distance(Vec p, int channel) const
{
    const double water = channel ? -8. : 15.;
    if (!chart) return water;
    const Pose group = IslandsAt(p);
    const double scale = group.scale.x;
    if (std::abs(p.x - group.p.x) > 500 || std::abs(p.y - group.p.y) > 500) return water;
    const Vec relative = Rotate(p - group.p, -group.yaw) / scale;
    const double x = relative.x * 2 + ChartSize * .5 - .5, y = relative.y * 2 + ChartSize * .5 - .5;
    if (x < 0 || y < 0 || x >= ChartSize - 1 || y >= ChartSize - 1) return water;
    const int i = int(x), j = int(y);
    const unsigned char *row = chart + 2 * (j * ChartSize + i) + channel;
    const double a = x - i, b = y - j, top = row[0] * (1. - a) + row[2] * a;
    row += 2 * ChartSize;
    const double z = top * (1. - b) + (row[0] * (1. - a) + row[2] * a) * b;
    return scale * (channel ? z * .25 - 8. : (z - 128.) * .125);
}
double Voyage::surface(Vec p, double future) const
{
    const double turn = future * wind.cyclone * .118;
    const Vec origin = turn == 0. ? waveOrigin : ship.pose.p + Rotate(waveOrigin - ship.pose.p, turn);
    Vec q = Rotate(p - origin, -spin - turn);
    double z = 0;
    for (const auto &w : Waves)
    {
        double h = std::sin((w.x * q.x + w.y * q.y) * w.k - w.w * (clock + future) + w.phase);
        z += w.a * (h + .22 * h * h - .11);
    }
    return z * wind.waves;
}
void Voyage::reset(bool keepLog)
{
    const auto chapter = keepLog ? trip.chapter : FindShoal;
    const auto *map = chart;
    const auto climate = wind;
    *this = Voyage{};
    trip.chapter = chapter;
    trip.reveal = chapter > FindShoal ? 1. : 0.;
    chart = map;
    wind = climate;
    currentVelocity = WaterAt({}, 0, 0, wind, {}).mean;
    pirate.pose.p = {1.38, 40, 0};
    pirate.pose.yaw = Pi;
    for (double &a : elevation)
        a = 4.3 * Rad;
    windForces();
    floatActor(ship);
    floatActor(pirate);
}
bool Voyage::canMove(Vec a, Vec b) const
{
    return crew.below ? InHold(a, b) : CanWalk(a, b);
}
int Voyage::nearest() const
{
    if (outside() || crew.airborne || crew.manned == Patch || crew.manned == Hatch) return Walk;
    double best = UseRadius + 1., second = best;
    int place = Walk;
    for (int i = 0; i < PlaceCount; ++i)
    {
        if (i == Patch || (i != Hatch && (i == Pump || i == Locker) != crew.below)) continue;
        Vec at = station(i).at;
        double d = (at - crew.foot).flat().length();
        if (i == Hatch)
        {
            if (crew.below)
                d = Clamp((Vec{1.73, 0} - crew.foot.flat()).length() - .40, 0., d);
            else if (std::abs(crew.foot.x - 1.27) < .84 && std::abs(crew.foot.y) < .41)
                d = std::abs(crew.foot.y);
        }
        if (d > UseRadius + 1.e-9 || !manualPath(crew.foot, at)) continue;
        if (d < best)
        {
            second = best;
            best = d;
            place = i;
        }
        else if (d < second)
            second = d;
    }
    return second - best < .08 ? Walk : place;
}
int Voyage::wounds() const
{
    int n = 0;
    for (int i = 0; i < ZoneCount; ++i)
        if (ship.broken(i)) ++n;
    return n;
}
void Voyage::notify(int n, double seconds)
{
    notice = n;
    messageTime = seconds;
    ++serial;
}

// Breadth-first search over the walkable deck. Check the complete swept
// segment at stairs and along narrow passages, including the first and last links.
bool Voyage::plan(Vec goal)
{
    constexpr int W = 95, L = 31, N = W * L;
    short from[N], queue[N];
    int start = -1, finish = -1;
    auto point = [](int i) -> Vec { return {(i % W - 47) * .2, (i / W - 15) * .2, 0}; };
    double ds = .32, df = .32;
    for (int i = 0; i < N; i++)
    {
        from[i] = -1;
        Vec v = point(i);
        double a = (v - crew.foot.flat()).length(), b = (v - goal.flat()).length();
        if (a < ds && canMove(crew.foot, v))
        {
            ds = a;
            start = i;
        }
        if (b < df && canMove(goal, v))
        {
            df = b;
            finish = i;
        }
    }
    if (finish < 0) return false;
    int back = 1;
    queue[0] = short(finish);
    from[finish] = short(finish);
    for (int read = 0; read < back && (start < 0 || from[start] < 0); ++read)
    {
        int cur = queue[read];
        const Vec p = point(cur);
        for (int k : {W, -W, 1, -1, W - 1, W + 1, -W - 1, -W + 1})
        {
            int j = cur + k;
            if (j < 0 || j >= N || from[j] >= 0) continue;
            Vec n = point(j);
            if (std::abs(n.x - p.x) > .21 || !canMove(p, n)) continue;
            if (n.x != p.x && n.y != p.y && (!canMove(p, {n.x, p.y}) || !canMove(p, {p.x, n.y}))) continue;
            from[j] = short(cur);
            queue[back++] = short(j);
        }
    }
    if (start < 0 || from[start] < 0)
    {
        // Manual movement can end on the rail, a carriage, or closer to a
        // mast than the route grid allows. Join the closest reachable cell
        // with the same smaller clearance the player used to get here.
        start = -1;
        double best = crew.below ? .68 : 3.6;
        for (int i = 0; i < back; ++i)
        {
            Vec p = point(queue[i]);
            double d = (p - crew.foot.flat()).length();
            if (d < best && manualPath(crew.foot, p))
            {
                start = queue[i];
                best = d;
            }
        }
        if (start < 0) return false;
    }
    routeLength = routeIndex = 0;
    for (int i = start;; i = from[i])
    {
        if (routeLength >= 138) return false;
        route[routeLength++] = point(i);
        if (i == finish) break;
    }
    route[routeLength++] = goal.flat();
    return true;
}
void Voyage::command(int destination)
{
    if (outside() || crew.airborne || crew.manned == Hatch) return;
    if (destination == Patch && !ship.holes)
    {
        notify(Dry);
        return;
    }
    if (crew.manned == Patch)
    {
        if (destination == Patch) return;
        crew.foot = workSite(crew.patch);
    }
    following = Walk;
    if ((crew.below && ((destination >= Wheel && destination < StationCount) || destination == Angling)) ||
        (!crew.below && (destination == Pump || destination == Locker)))
    {
        following = destination;
        destination = Hatch;
    }
    trip.fishing = Stowed;
    trip.fishTime = 0;
    crew.manned = crew.destination = Walk;
    crew.tool = EmptyHands;
    crew.nextCut = false;
    crew.scoped = false;
    crew.swing = 0;
    crew.momentum = {};
    approachKeys = 0;
    crew.effort = crew.pushPhase = 0;
    crew.patch = -1;
    repairTime = 0;
    if (destination == Patch)
    {
        double best = 1.e5;
        for (int i = 0; i < ZoneCount; ++i)
            if (ship.broken(i))
            {
                double d = (workSite(i) - crew.foot).length();
                if (d < best)
                {
                    best = d;
                    crew.patch = i;
                }
            }
    }
    else if (destination < Wheel || destination >= PlaceCount)
        return;
    Vec goal = destination == Patch ? workSite(crew.patch) : station(destination).at;
    if ((goal - crew.foot).flat().length() <= UseRadius && manualPath(crew.foot, goal))
    {
        routeIndex = 0;
        routeLength = 1;
        route[0] = goal.flat();
    }
    else if (!plan(goal))
    {
        crew.patch = -1;
        notify(NoWay);
        return;
    }
    crew.destination = destination;
}
void Voyage::input(int held, int pressed, int destination, Vec viewForward, Vec viewEye)
{
    if ((pressed & Restart) && ship.lost())
    {
        reset(true);
        resetHeld = true;
        return;
    }
    if (ship.lost() || crew.manned == Hatch) return;
    if (outside())
    {
        if (line.state == Climbing) return;
        if (pressed & (Use | Act))
        {
            // Remember a grab while the free end is still dropping.
            if ((line.state == Swimming || (line.state == OnLand && (pressed & Use))) && line.range < 3.25)
                line.request = 1.35;
            else if (line.state == OnLand && (pressed & Act) && !crew.airborne)
                jump(held);
            else if (line.state == OverRail && line.elapsed < .11 && (pressed & Act) && !crew.airborne)
            {
                line.velocity.z = JumpSpeed;
                crew.airborne = true;
            }
            else
                notify(SwimCloser, 1.);
        }
        return;
    }
    if (pressed & Release)
    {
        crew.tool = EmptyHands;
        crew.scoped = false;
        crew.swing = 0;
        command(Walk);
        return;
    }
    if (pressed & (TrimAuto | SelectMast | Reef | Tack)) handleBraces(pressed);
    if (pressed & (EquipBlade | EquipPistol | EquipGlass | Strike)) wield(pressed, viewForward, viewEye);
    if (crew.airborne)
    {
        if ((pressed & Act) && crew.vertical < 0. && crew.foot.z - floorAt(crew.foot) < .62)
            crew.jumpBuffer = .13;
        return;
    }
    if (pressed & Repair)
    {
        command(Patch);
        return;
    }
    if (destination >= Wheel && destination < PlaceCount)
    {
        command(destination);
        return;
    }
    if (pressed & Use)
    {
        if (crew.manned != Walk || crew.destination != Walk)
            command(Walk);
        else if (int nearby = nearest(); nearby != Walk)
        {
            command(nearby);
            approachKeys = held & (Up | Down | Left | Right);
            taps = 0;
        }
        else
            notify(NeedStation, 1.4);
        return;
    }
    if (held & (Up | Down | Left | Right) && crew.destination != Walk) command(Walk);
    if (pressed & Act)
    {
        if (crew.manned >= FirstGun && crew.manned < StationCount) volley();
        if (crew.manned == Angling) reel();
        if (crew.manned == Wheel) rudder = 0;
        if (crew.manned == Sheets) canvasGoal = canvasGoal > .5 ? 0 : 1;
        if (crew.manned == Walk && crew.destination == Walk) jump(held);
    }
}
void Voyage::aimGun(double horizontal, double vertical)
{
    int g = crew.manned - FirstGun;
    const double initial = aim[g];
    double rate = TraverseRate * (1. - .5 * std::cos(2. * Pi * (crew.pushPhase + H * .5)));
    aim[g] = Clamp(initial + horizontal * rate * H, -TraverseLimit, TraverseLimit);
    const bool moving = aim[g] != initial;
    crew.effort = ShiftToward(crew.effort, moving ? horizontal : 0., H * 6.);
    if (moving)
    {
        crew.pushPhase += H;
        if (crew.pushPhase >= 1) crew.pushPhase -= 1.;
    }
    else if (!crew.effort)
        crew.pushPhase = 0;
    double lift = elevation[g];
    elevation[g] = Clamp(lift + vertical * ElevationRate * H, -5. * Rad, 28. * Rad);
    auto at = station(crew.manned);
    crew.foot = at.at;
    crew.facing = at.facing;
    crew.work = lift != elevation[g] ? vertical : 0.;
}
void Voyage::walk(int held, Vec viewForward)
{
    const double lon = double(!!(held & Up)) - double(!!(held & Down)),
                 lat = double(!!(held & Left)) - double(!!(held & Right));
    crew.work = 0;
    trimSails(crew.manned == Sheets ? lat : 0.);
    crew.powder = ShiftToward(crew.powder, 0., H);
    // The flintlock gives a short impulse. The wrist yields first and then
    // pulls back through the firing line before settling.
    crew.pistolRate -= H * (315. * crew.pistolKick + 20. * crew.pistolRate);
    crew.pistolKick += H * crew.pistolRate;
    if (std::abs(crew.pistolKick) + std::abs(crew.pistolRate) < .0001) crew.pistolKick = crew.pistolRate = 0.;
    // Damped compression on contact, then the knees straighten over a few frames.
    crew.landSpeed -= H * (375. * crew.landing + 28. * crew.landSpeed);
    crew.landing = Clamp(crew.landing + H * crew.landSpeed, 0., 1.);
    if (crew.landing == 0.) crew.landSpeed = 0.;
    targetKick = ShiftToward(targetKick, 0., H * 1.75);
    bool running =
        crew.manned == Walk && crew.destination == Walk && (lon || lat) && (held & Run) && !crew.scoped;
    crew.sprint = ShiftToward(crew.sprint, running && trip.food > 0 ? 1. : 0., H * 5.5);
    crew.airBlend = ShiftToward(crew.airBlend, crew.airborne ? 1. : 0., H * 9.);
    crew.turnLean *= .82;
    crew.stepLift *= .78;
    crew.stair *= .84;
    crew.jumpBuffer = ShiftToward(crew.jumpBuffer, 0., H);
    crew.actionBlend = ShiftToward(crew.actionBlend, crew.manned != Walk ? 1. : 0., H * 6.);
    anchor = ShiftToward(anchor, anchorGoal, H * .84);
    canvas = ShiftToward(canvas, canvasGoal, H * (canvasGoal < canvas ? .42 : .65));
    if (outside()) return;
    Vec prev = crew.foot;
    if (crew.manned == Walk)
    {
        Vec p = prev.flat();
        if (crew.destination != Walk)
        {
            double budget = H * 3.55 * footing() * (1. - .25 * crew.stair);
            if (routeIndex < routeLength)
                budget *= .39 + .61 * Ease(.015, .61, (route[routeLength - 1] - p).length());
            while (budget > 0 && routeIndex < routeLength)
            {
                Vec d = route[routeIndex] - p;
                double l = d.length();
                if (l <= budget)
                {
                    p = route[routeIndex++];
                    budget -= l;
                }
                else
                {
                    p = p + d * (budget / l);
                    budget = 0;
                }
            }
            if (routeIndex == routeLength)
            {
                crew.manned = crew.destination;
                crew.destination = Walk;
                crew.timer = 0;
                crew.facing =
                    crew.manned == Patch ? repairMount(crew.patch).yaw : station(crew.manned).facing;
                if (crew.manned == Hatch) crew.climb = crew.below ? 1. : 0.;
                if (crew.manned == Capstan)
                {
                    anchorGoal = 1. - anchorGoal;
                    notify(anchorGoal > .5 ? AnchorDown : AnchorUp);
                }
            }
            crew.foot = {p.x, p.y, floorAt(p)};
        }
        else
        {
            moveFreely(held, viewForward);
            if (outside()) return;
        }
        Vec d = (crew.foot - prev).flat();
        if (!crew.airborne && d.length() > .001)
        {
            const double slope = std::abs(crew.foot.z - prev.z) / d.length();
            crew.stair += .16 * Ease(.34, .90, slope);
        }
        if (crew.manned == Walk && crew.tool == EmptyHands && d.length() > .0001)
        {
            const double turn = WrapAngle(std::atan2(d.y, d.x) - crew.facing);
            crew.facing = WrapAngle(crew.facing + Clamp(turn * .32, -.25, .25));
            crew.turnLean += .18 * Clamp(turn, -1., 1.);
        }
        if (crew.swing > 0.) swingBlade();
    }
    else if (crew.manned == Wheel)
    {
        if (lat && trim.tack)
        {
            trim.tack = 0;
            notify(MissedStays);
        }
        rudder = Clamp(rudder + lat * H / 2.5, -1., 1.);
        crew.work = std::abs(lat);
    }
    else if (crew.manned == Sheets)
    {
        if (lon) canvasGoal = Clamp(canvas + lon * H * .58, 0., 1.);
        crew.work = lat || std::abs(canvasGoal - canvas) > .0001 ? 1. : 0.;
    }
    else if (crew.manned == Capstan)
    {
        crew.work = 1;
        if (anchor == anchorGoal) crew.manned = Walk;
    }
    else if (crew.manned == Patch)
        mend();
    else if (crew.manned == Hatch)
        climbLadder();
    else if (crew.manned == Pump || crew.manned == Angling || crew.manned == Locker)
        crew.work = 1.;
    else
        aimGun(lat, lon);
    crew.timer += H;
    const double stride = crew.manned == Walk ? (crew.foot - prev).flat().length() : 0.;
    crew.moving = ShiftToward(crew.moving, Clamp(stride / (H * 3.25), 0., 1.), H * 9.);
    if (!crew.airborne) crew.gait += stride * (4.55 - 1.36 * crew.sprint);
}
void Voyage::mend()
{
    const int zone = crew.patch;
    const Pose mount = repairMount(zone);
    const Vec rail = workSite(zone);
    double previous = repairTime;
    repairTime = Clamp(repairTime + H / RepairSeconds, 0., 1.);
    // Move the scaffold over the nearest open stretch of rail before lowering.
    double t = Clamp(repairTime, 0., 1. - repairTime), over = Ease(0, .117, t), lower = Ease(.108, .224, t);
    Vec work = mount.global({-.565, 0, -.68});
    Vec outside{rail.x, (zone < 5 ? 1. : -1.) * (Beam(rail.x) + .98), rail.z + .47};
    Vec top = rail + (outside - rail) * over + Vec{0, 0, .92 * std::sin(Pi * over)};
    crew.foot = crew.below ? work : top + (work - top) * lower;
    crew.work = HammerBeat(repairTime);
    for (double hit : {.45, .58, .71})
    {
        if (previous >= hit || repairTime < hit) continue;
        ++hammerHits;
        const Vec nail = ship.pose.global(mount.global({-.094, -.33, .125}));
        for (int i = 0; i < 6; ++i)
        {
            Vec d = mount.vector({-.4 - random(), random() * 1.3 - .65, .38 + 1.25 * random()});
            particle(Chip, nail, ship.velocity + ship.pose.vector(d), .046 + .052 * random(), .24);
        }
    }
    if (repairTime >= 1. - 1.e-9)
    {
        ship.holes &= ~(1 << zone);
        ship.patches |= 1 << zone;
        ship.health = Clamp(ship.health + 23, 1., 100.);
        notify(Patched);
        command(Walk);
    }
}

namespace
{
// The visible weapon and its swept edge use the same master pose. Each cut
// has anticipation, a weighted arc through the target and a return to guard.
Pose Blade(const Sailor &c, double t)
{
    const double raise = Ease(0., .25, t), cut = Ease(.24, .67, t);
    const double active = raise * (1. - Ease(.675, 1., t));
    const double sweep = 2. * cut - 1.;
    const double through = 4. * cut * (1. - cut);
    const double sideways = c.cut == 1 ? -sweep : sweep;
    const double arc = c.cut == 2 ? 1.40 : c.cut == 1 ? 1.72 : 1.86;
    const double pitch = c.cut == 2 ? .20 + .71 * sweep : c.cut == 1 ? .21 - .55 * sweep : .18 - .13 * sweep;
    const double twist = c.cut == 2 ? -.76 : c.cut == 1 ? 1.14 : -1.26;
    const double sight = Clamp(c.aimPitch, -.65, .65);
    Pose pose{{.313, -.363 - .09 * c.openGuard(), .93 + .11 * sight},
              c.guardYaw(),
              .94 + (.64 - .21 * c.openGuard()) * sight,
              .12};
    const Vec hand{.234 + .157 * through + .056 * sideways, -.315 + .232 * sideways,
                   .889 + .071 * through + .164 * (pitch - .18)};
    pose.p = pose.p + (hand - pose.p) * active;
    pose.yaw += (sideways * arc - pose.yaw) * active;
    pose.pitch += (pitch + .34 * Clamp(c.aimPitch, -.48, .61) - pose.pitch) * active;
    pose.roll += (twist + .31 * sweep - pose.roll) * active;
    return pose;
}
} // namespace
Pose Voyage::handTool() const
{
    if (crew.tool == Cutlass) return Blade(crew, crew.cutPhase());
    if (crew.tool == Flintlock)
    {
        const double age = PistolSeconds - crew.powder, k = crew.pistolKick,
                     lower = Ease(.23, .73, age) * (1. - Ease(1.88, PistolSeconds, age)),
                     load = Ease(.64, 1.04, age) * (1. - Ease(1.46, 1.91, age));
        const double breath = std::sin(2.43 * clock);
        return {{.355 - .124 * k - .148 * lower, -.302 + .115 * lower - .031 * k,
                 .985 + .047 * k - .236 * lower + .052 * load + .006 * breath},
                -.29 * lower - .044 * k,
                crew.aimPitch * (1. - lower) + .46 * k + .89 * lower - .28 * load + .005 * breath,
                -.082 * k - .42 * lower + .17 * load};
    }
    if (!crew.scoped) return {{.297, -.32, .791}, 1.4, .12};
    return {{.425, -.158, 1.404}, 0, crew.aimPitch};
}
int Voyage::toolTrace(Vec from, Vec to, Vec &point) const
{
    const Vec delta = to - from;
    const int count = 1 + int(delta.length() / .055);
    const Pose bullseye = PracticeTarget();
    for (int i = 0; i <= count; ++i)
    {
        point = from + delta * (double(i) / count);
        const Vec local = ship.pose.local(point);
        if (SolidTimber(local)) return Us;
        const Vec p = bullseye.local(local);
        if (std::abs(p.x) <= .066 && p.y * p.y + p.z * p.z <= .445 * .445) return Practice;
        if (!pirate.lost() && InsideHull(pirate.pose.local(point))) return Them;
        if (point.z <= distance(point, 1)) return Coast;
        if (point.z <= surface(point)) return Sea;
    }
    return Miss;
}
void Voyage::toolHit(int hit, Vec point, double harm)
{
    if (hit == Miss) return;
    if (hit == Them)
    {
        damage(pirate, point, harm, false);
        if (!engaged && !pirate.lost())
        {
            engaged = true;
            enemyReload = 1.65;
        }
    }
    else if (hit == Us)
    {
        // Small arms leave splinters, not a cannon-sized leak in our hull.
        for (int i = 0; i < 6; ++i)
            particle(Chip, point, ship.velocity + Vec{random() * 2. - 1., random() * 2. - 1., random() * 1.5},
                     .024 + .056 * random(), .38);
    }
    else if (hit == Practice)
    {
        targetKick = 1.;
        ++practiceHits;
        notify(TargetHit, .87);
        for (int i = 0; i < 9; ++i)
            particle(Chip, point, ship.velocity + Vec{2. * random() - 1., 1.2 * random(), 2. * random()},
                     .05 + .091 * random(), .33);
    }
    else if (hit == Sea)
    {
        ++waterEvents;
        burst(Foam, point, {0, 0, .15}, 8);
    }
    else
        burst(Spark, point, {0, 0, .32}, 5);
}
void Voyage::beginCut()
{
    crew.cut = swings++ % 3;
    crew.swing = crew.cutDuration();
    crew.bladeHit = crew.nextCut = false;
}
void Voyage::swingBlade()
{
    const double from = crew.cutPhase();
    crew.swing = ShiftToward(crew.swing, 0., H);
    const double to = 1. - crew.swing / crew.cutDuration();
    if (!crew.bladeHit && to >= .24 && from < .67)
    {
        const Pose avatar{crew.foot, crew.facing};
        // Subdivide by tip travel. At the fastest part of a cut the tip can
        // move more than 40 cm in a single simulation tick.
        const int n = 1 + int(std::abs(Blade(crew, to).yaw - Blade(crew, from).yaw) * 1.6 / .055);
        for (int i = 1; i <= n; ++i)
        {
            const Pose hand = Blade(crew, from + (to - from) * double(i) / n);
            auto blade = [&](Vec p) { return ship.pose.global(avatar.global(hand.global(p))); };
            Vec point;
            int hit = toolTrace(blade({.13, 0, 0}), blade({1.25, 0, .085}), point);
            if (hit == Miss) continue;
            toolHit(hit, point, 3.);
            crew.bladeHit = true;
            break;
        }
    }
    if (crew.swing <= 0. && crew.nextCut) beginCut();
}
void Voyage::wield(int pressed, Vec viewForward, Vec viewEye)
{
    if (crew.below)
    {
        notify(UseAbove);
        return;
    }
    if (pressed & (EquipBlade | EquipPistol | EquipGlass))
    {
        Tool next = (pressed & EquipBlade) ? Cutlass : (pressed & EquipPistol) ? Flintlock : Spyglass;
        bool putAway = crew.tool == next;
        if (crew.manned != Walk || crew.destination != Walk) command(Walk);
        crew.nextCut = false;
        crew.tool = putAway ? EmptyHands : next;
        crew.scoped = crew.tool == Spyglass;
        crew.swing = 0;
    }
    if (crew.tool == Spyglass && (pressed & Strike)) crew.scoped = !crew.scoped;
    if (crew.tool == EmptyHands || crew.tool == Spyglass) return;
    const double span = viewForward.flat().length();
    if (span > 1.e-6)
    {
        crew.facing = WrapAngle(std::atan2(viewForward.y, viewForward.x) - ship.pose.yaw);
        crew.aimPitch = Clamp(std::atan2(viewForward.z, span), -.85, .68);
    }
    if (!(pressed & Strike)) return;
    if (crew.tool == Cutlass)
    {
        if (crew.swing <= 0.)
            beginCut();
        else if (crew.cutPhase() >= .49)
            crew.nextCut = true;
        return;
    }
    if (crew.powder > 0.)
    {
        notify(Reloading, .6);
        return;
    }
    Pose avatar{crew.foot, crew.facing}, weapon = handTool();
    Vec barrel = ship.pose.global(avatar.global(weapon.global({.5, 0, .086})));
    // When pressed against a mast the muzzle can already be on the far
    // side. Check the reach from Bori's chest before casting the free shot.
    Vec point;
    int hit = toolTrace(ship.pose.global(avatar.global({.05, -.09, 1.04})), barrel, point);
    if (hit != Miss) barrel = point;
    Vec ray = ship.pose.vector(avatar.vector(weapon.vector({1, 0, 0})));
    // Two rays remove shoulder-camera parallax on a nearby target.
    constexpr double range = 85.;
    if (span > 1.e-6)
    {
        ray = viewForward.unit();
        if (viewEye.length() > .01)
        {
            Vec aimPoint;
            toolTrace(viewEye, viewEye + ray * range, aimPoint);
            Vec toward = aimPoint - barrel;
            if (toward.dot(ray) > .02) ray = toward.unit();
        }
    }
    ++pistolShots;
    crew.powder = PistolSeconds;
    crew.pistolRate = 36.;
    muzzle = barrel;
    flash = .4;
    // A short muzzle flare followed by powder smoke. The shot has much
    // less charge than the ship's guns and inherits the vessel's motion.
    for (int i = 0; i < 11; ++i)
    {
        const Vec jet = ship.velocity + ray * (1.3 + 2.1 * random());
        const Vec scatter{random() - .5, random() - .5, random() - .5};
        if (i < 4)
            particle(Smoke, barrel + scatter * .09, jet + scatter * .8 + Vec{0, 0, .39},
                     .105 + .12 * random(), .68 + .59 * random());
        else
            particle(Ember, barrel + scatter * .036, jet + ray * 3. + scatter * 4.7, .013 + .022 * random(),
                     .085 + .125 * random());
    }
    notify(PistolFired, .65);
    if (hit == Miss) hit = toolTrace(barrel, barrel + ray * range, point);
    toolHit(hit, point, 8.);
}
double Voyage::headway() const
{
    return (ship.velocity - currentVelocity).dot(Forward(ship.pose.yaw));
}
double Voyage::steerage() const
{
    // Carry steerage through a tack while the ship still makes headway.
    if (canvas <= .01 || wind.wind < .1) return 0.;
    const double powered = Clamp(ship.velocity.dot(Forward(ship.pose.yaw)), 0., 12.);
    const double flow = Clamp(headway(), 0., powered);
    return flow * Clamp((flow - .35) / 1.15, 0., 1.) * (1. - anchor);
}
void Voyage::sail()
{
    const Vec f = Forward(ship.pose.yaw), r = f.left();
    const double v = f.dot(ship.velocity), u = r.dot(ship.velocity);
    const Flow water = WaterAt(ship.pose.p, clock, spin, wind, waveOrigin);
    currentVelocity = water.mean;
    const Vec stream = (water.mean + water.orbital) * (1. - anchor);
    windForces();
    const double inertia = trim.tack ? .026 : .27 + .19 * canvas;
    const double surge = (drive + f.dot(stream) - v) * inertia - 3.1 * anchor * v;
    const double sway = (trim.lateral + r.dot(stream) - u) * 1.4 - 4.5 * anchor * u;
    const double flow = steerage();
    double rate = rudder * (.68 + .32 * std::abs(rudder)) * Clamp(flow / 48., 0., 7.5 * Rad);
    if (trim.tack)
    {
        // The backed headsails help pay the bow off on the other side.
        rate = trim.tack * Clamp(flow * .057, 0., .168);
    }
    else if (canvas > 0 && anchor < 1. && std::abs(trim.windFrom) < 65. * Rad && wind.wind > .1)
    {
        // A backed foresail lets a drifting bow pay off instead of leaving
        // a stopped ship locked in irons. This is not rudder authority.
        const double drift = (ship.velocity - currentVelocity).flat().length();
        rate -= (trim.windFrom < 0 ? -1. : 1.) * .086 * Ease(.12, .56, drift) * canvas * (1. - anchor) *
                (1. - Ease(.45, 1.55, steerage()));
    }
    ship.turn += (rate - ship.turn) * H * (.36 + .48 * (1. - Clamp(flow / 2., 0., 1.)) + 3. * anchor);
    if (rate == 0. && std::abs(ship.turn) < .00001) ship.turn = 0.;
    ship.pose.yaw = WrapAngle(ship.pose.yaw + ship.turn * H);
    ship.velocity = ship.velocity + (f * surge + r * sway) * H;
    if (trim.tack) ship.velocity = Rotate(ship.velocity, ship.turn * H);
    if (outside() && anchor == 0.) ship.velocity = ship.velocity + (stream - ship.velocity) * (.54 * H);
    if (anchor >= 1. && ship.velocity.length() < .035) ship.velocity = {};
    ship.pose.p = ship.pose.p + ship.velocity * H;
    for (int k = 0; k < 2; ++k)
    {
        double &axis = k ? ship.pose.p.y : ship.pose.p.x;
        double &vel = k ? ship.velocity.y : ship.velocity.x;
        if (std::abs(axis) > SeaLimit)
        {
            if (boundaryTimer <= 0)
            {
                notify(Edge);
                boundaryTimer = 6.;
            }
            axis = Clamp(axis, -SeaLimit, SeaLimit);
            if (axis * vel > 0) vel *= -.34;
        }
    }
    resolveContacts();
}
void Voyage::resolveContacts()
{
    constexpr double offsets[] = {-8.3, -6., -3., 0, 3, 5.6, 7.9, 9.6},
                     radii[] = {2.2, 2.82, 3.16, 3.24, 3.15, 2.72, 1.97, .99};
    const Vec f = Forward(ship.pose.yaw), enemy = Forward(pirate.pose.yaw);
    bool closeShip = pirate.sink <= .5 && (pirate.pose.p - ship.pose.p).flat().length() < 26.;
    for (int pass = 0; pass < 3; pass++)
    {
        double depth = 0;
        Vec normal{}, arm{};
        bool vessel = false;
        for (int i = 0; i < 8; i++)
        {
            Vec p = ship.pose.p.flat() + f * offsets[i];
            double d = distance(p);
            if (radii[i] - d > depth)
            {
                Vec grad{distance(p + Vec{.45, 0}) - distance(p - Vec{.45, 0}),
                         distance(p + Vec{0, .45}) - distance(p - Vec{0, .45})};
                if (grad.length() < .01) grad = f * (offsets[i] > 0 ? -1. : 1.);
                normal = grad.unit();
                depth = radii[i] - d;
                arm = f * offsets[i] - normal * radii[i];
                vessel = false;
            }
            if (closeShip)
                for (int j = 0; j < 8; ++j)
                {
                    Vec delta = p - (pirate.pose.p.flat() + enemy * offsets[j]);
                    double gap = delta.length();
                    if (radii[i] + radii[j] - gap > depth && gap > .001)
                    {
                        normal = delta / gap;
                        depth = radii[i] + radii[j] - gap;
                        arm = f * offsets[i] - normal * radii[i];
                        vessel = true;
                    }
                }
        }
        if (depth <= 0.) break;
        ship.pose.p = ship.pose.p + normal * (depth + .012);
        double approaching = -(ship.velocity + arm.left() * ship.turn).dot(normal);
        if (approaching <= 0) continue;
        // Moment of inertia divided by mass (m^2). A glancing contact
        // both turns the hull and scrubs some speed along the surface.
        constexpr double radiusSquared = 40.;
        auto massRatio = [&](Vec axis) {
            const double lever = arm.left().dot(axis);
            return 1. / (1. + lever * lever / radiusSquared);
        };
        auto apply = [&](Vec impulse) {
            ship.velocity = ship.velocity + impulse;
            ship.turn += arm.left().dot(impulse) / radiusSquared;
        };
        const double rebound = vessel ? .21 : .13;
        const double impulse = (1. + rebound) * approaching * massRatio(normal);
        apply(normal * impulse);
        const Vec tangent = normal.left();
        const double slip = (ship.velocity + arm.left() * ship.turn).dot(tangent);
        const double friction = (vessel ? .16 : .29) * impulse;
        apply(tangent * Clamp(-slip * massRatio(tangent), -friction, friction));
        if (approaching > 1.05 && ramTimer <= 0)
        {
            Vec point = ship.pose.p.flat() + arm;
            point.z = surface(point) + 1.;
            double harm = Clamp(4 + 1.35 * approaching * approaching, 5, 68);
            if (vessel && !pirate.lost())
            {
                damage(pirate, point, harm * .79, true);
                if (!engaged)
                {
                    engaged = true;
                    enemyReload = 3.;
                }
            }
            damage(ship, point, harm, true);
            if (vessel && !ship.lost()) notify(ShipContact);
            ramTimer = 1.5;
        }
    }
}
void Voyage::floatActor(Actor &hull)
{
    auto spring = [](double &a, double &speed, double stiffness) {
        speed -= H * (stiffness * a + 3.25 * speed);
        a += speed * H;
    };
    spring(hull.roll, hull.rollRate, 24.);
    spring(hull.pitch, hull.pitchRate, 17.);
    hull.shudder = ShiftToward(hull.shudder, 0, H * 1.7);
    if (hull.lost()) hull.sink = Clamp(hull.sink + H / 6.5, 0, 1);
    Pose &pose = hull.pose;
    auto sample = [&](double x, double y) { return surface(pose.p + Rotate({x, y}, pose.yaw)); };
    const bool ours = &hull == &ship;
    // A moving hull follows the local water plane with finite acceleration.
    // Filter the three axes separately. Impacts and flooding remain additive.
    auto follow = [&](FloatAxis &axis, double target, double frequency) {
        if (clock == 0.) axis.value = target;
        const double accel = frequency * (frequency * (target - axis.value) - 1.52 * axis.rate);
        axis.rate += H * accel;
        axis.value += H * axis.rate;
        return axis.value;
    };
    const double heave = (2. * sample(0, 0) + sample(-5, 0) + sample(5, 0)) * .25;
    const double pitch = std::atan((sample(7, 0) - sample(-7, 0)) / 14.) * .92;
    const double roll = std::atan((sample(0, 2.8) - sample(0, -2.8)) / 5.6) * .75 - wind.cyclone * .067 -
                        hull.turn * .24 + (ours ? trim.heel : 0.);
    pose.p.z = follow(hull.heave, heave, 6.2) - hull.flooding * (1.42 + .55 * hull.flooding) -
               30 * hull.sink * hull.sink;
    pose.pitch = follow(hull.wavePitch, pitch, 4.7) + hull.pitch - .47 * hull.sink + (ours ? bilge.bow : 0.);
    pose.roll = follow(hull.waveRoll, roll, 4.) + hull.roll + .88 * hull.sink + (ours ? bilge.list : 0.);
    if (hull.sink > 0. && hull.sink < .85) foundering(hull);
}
void Voyage::foundering(const Actor &hull)
{
    // Splash where the gunwale actually meets the wave, then follow the
    // masts through the surface as the hull heels over. Chips keep floating.
    const Pose &pose = hull.pose;
    const Vec vertical = pose.vector({0, 0, 1});
    for (double side : {-1., 1.})
    {
        const double x = 18.8 * random() - 9.3;
        Vec p = pose.global({x, side * Beam(x), Deck(x, 0) + .16});
        const double gap = surface(p) - p.z;
        if (std::abs(gap) < 1.06)
        {
            p.z += gap;
            burst(Foam, p, pose.vector({0., side * .47, .15}), 3);
            if (random() < .22) burst(Chip, p, {0, 0, .18}, 1);
        }
        else if (gap > 1.06 && random() < .59)
        {
            const double mast = x < -4.5 ? -7.75 : x < 2. ? -1.08 : 5.56;
            p = pose.global({mast, 0, 0});
            const double height = (surface(p) - p.z) / vertical.z;
            if (height < 0 || height > (mast < -4.5 ? 14.5 : mast < 2. ? 23.4 : 17.9)) continue;
            p = p + vertical * height;
            p.z = surface(p);
            burst(Foam, p, {0, 0, -.22}, 1);
        }
    }
}

void Voyage::damage(Actor &hull, Vec at, double amount, bool ram)
{
    if (hull.lost()) return;
    Vec local = hull.pose.local(at);
    int section = 0;
    while (section < 4 && local.x >= Limits[section + 1])
        ++section;
    const int zone = section + (local.y < 0 ? 5 : 0);
    double previous = hull.health;
    hull.health = Clamp(previous - std::round(amount), 0., 100.);
    if (&hull == &pirate && hull.health <= 0.) hull.destroyed = true;
    if (!ram || amount >= 7. || hull.health <= 0.)
    {
        hull.holes |= 1 << zone;
        hull.patches &= ~(1 << zone);
        hull.lastWound = zone;
    }
    const double sign = local.y >= 0 ? 1. : -1.;
    hull.pitchRate -= Clamp(local.x * .0025 * amount, -.94, .94);
    hull.rollRate -= sign * Clamp(amount * .034, .18, 1.42);
    hull.shudder = Clamp(amount / 32., .15, 1.);
    Vec out = hull.pose.vector({Clamp(local.x * .05, -.6, .6), sign, .13});
    lastPoint = at;
    lastDamage = previous - hull.health;
    lastZone = zone;
    lastImpact = &hull == &ship ? Us : Them;
    ++hitEvents;
    burst(Chip, at, out, ram ? 32 : 24);
    burst(Foam, at, out, 20);
    if (!ram)
    {
        burst(Spark, at, out, 12);
        burst(Smoke, at, out, 8);
    }
    if (hull.lost())
    {
        burst(Chip, hull.pose.p + Vec{0, 0, 2.3}, out, 52);
        burst(Foam, hull.pose.p + Vec{0, 0, .8}, out, 55);
    }
    if (&hull == &ship)
    {
        // Ramming already applied a contact impulse in resolveContacts().
        if (!ram) ship.velocity = ship.velocity - out.flat() * .73;
        notify(ship.lost() ? Lost : (ram ? Grounded : Struck), 3.1);
    }
    else
        notify(pirate.lost() ? PirateLost : PirateHit, 2.6);
}
double Voyage::kick(int index, bool enemy) const
{
    // Use the gun's own timer, even after the player steps away or switches
    // guns. Initial momentum dies against the breeching, then the crew hauls
    // the carriage back into battery on a much slower curve.
    const double elapsed = enemy ? GunReturn - enemyRunout : ReloadSeconds - reload[index];
    if (elapsed >= GunReturn) return 0.;
    const double stop = Clamp(1. - elapsed / .155, 0., 1.);
    return (1. - stop * stop * stop) * (1. - Ease(.19, GunReturn, elapsed));
}
Pose Voyage::carriagePose(int index, bool enemy) const
{
    const Vec pivot = GunPivot(index);
    Pose part{{}, enemy ? enemyYaw : aim[index]};
    part.p = pivot - part.vector(pivot + Vec{0, Side(index) * GunTravel * kick(index, enemy), 0});
    return part;
}
Pose Voyage::gunPose(int index, bool enemy) const
{
    Vec pivot = GunPivot(index);
    Pose part = carriagePose(index, enemy);
    const Vec axle = part.global(pivot);
    double lift = enemy ? enemyPitch : elevation[index];
    if (!enemy)
    {
        Vec horizontal = ship.pose.vector(Forward(part.yaw + Side(index) * Pi / 2));
        lift -= .81 * std::asin(Clamp(horizontal.z, -1, 1));
    }
    part.roll = lift * Side(index);
    part.p = axle - part.vector(pivot);
    return part;
}
Round Voyage::shot(int index) const
{
    const Pose barrel = gunPose(index);
    const Vec unit{0, Side(index), 0};
    Vec d = ship.pose.vector(barrel.vector(unit));
    Vec at = ship.pose.global(barrel.global(GunPivot(index) + unit * 1.41));
    return {at, d * BallSpeed + ship.velocity, 5., false};
}
void Voyage::launch(Round r)
{
    for (auto &q : rounds)
        if (q.life <= 0)
        {
            q = r;
            if (r.hostile)
            {
                enemyMuzzle = q.p;
                enemyFlash = 1;
                enemyRunout = GunReturn;
                ++enemyEvents;
            }
            else
            {
                muzzle = q.p;
                flash = 1;
                ++weaponEvents;
            }
            Vec f = q.velocity / BallSpeed;
            burst(Smoke, q.p, f, 15);
            burst(Ember, q.p, f, 15);
            return;
        }
}
void Voyage::volley()
{
    int g = crew.manned - FirstGun;
    if (reload[g] > 0)
    {
        notify(Reloading, .73);
        return;
    }
    Round r = shot(g);
    launch(r);
    reload[g] = ReloadSeconds;
    ship.rollRate += .18 * Side(g);
    ship.velocity = ship.velocity - r.velocity.flat() * (.105 / BallSpeed);
    notify(GunFired, 1.1);
    if (!pirate.lost() && !engaged && (ship.pose.p - pirate.pose.p).flat().length() < 112)
    {
        engaged = true;
        enemyReload = 1.65;
    }
}
int Voyage::trace(Round &r, double dt, double future) const
{
    int n = 1 + int(dt * r.velocity.length() / .24);
    double d = dt / n;
    const Actor &hull = r.hostile ? ship : pirate;
    for (int i = 0; i < n; ++i)
    {
        r.p = r.p + r.velocity * d - Vec{0, 0, .5 * Gravity * d * d};
        r.velocity.z -= Gravity * d;
        r.life -= d;
        if (hull.sink < .5 && InsideHull(hull.pose.local(r.p))) return r.hostile ? Us : Them;
        if (r.p.z <= distance(r.p, 1)) return Coast;
        if (r.p.z <= surface(r.p, future + d * (i + 1))) return Sea;
    }
    return Miss;
}
int Voyage::predict(Vec *dots, int &count) const
{
    count = 0;
    if (crew.manned < FirstGun || crew.manned >= StationCount) return Miss;
    Round r = shot(crew.manned - FirstGun);
    dots[count++] = r.p;
    int hit = Miss;
    while (count < AimCount && hit == Miss)
    {
        hit = trace(r, .09, (count - 1) * .09);
        dots[count++] = r.p;
    }
    return hit;
}
Vec Voyage::target() const
{
    return warning > 0 ? locked : ship.pose.p.flat() + Vec{0, 0, 1.26};
}
void Voyage::fight()
{
    for (auto &q : rounds)
    {
        if (q.life <= 0) continue;
        int result = trace(q, H);
        if (result == Miss) continue;
        q.life = 0;
        if (result == Us)
            damage(ship, q.p, 24., false);
        else if (result == Them)
            damage(pirate, q.p, 36., false);
        else
        {
            lastImpact = result;
            lastPoint = q.p;
            if (result == Sea)
            {
                burst(Foam, q.p, {0, 0, 1}, 40);
                ++waterEvents;
            }
            else
                burst(Spark, q.p, {0, 0, 1.}, 18);
        }
    }
    // Keep the threat until the player has clearly sailed beyond firing
    // range. Dropping the lock restores non-combat actions in the journal.
    if (engaged && (pirate.lost() || ship.lost() || (ship.pose.p - pirate.pose.p).flat().length() > 136.))
        engaged = false;
    if (!engaged)
    {
        warning = 0;
        return;
    }
    enemyReload = ShiftToward(enemyReload, 0, H);
    Vec base = pirate.pose.global(GunPivot(1));
    Vec difference = target() - base;
    double range = difference.flat().length();
    Vec local = pirate.pose.local(target()) - GunPivot(1);
    if (range < 3.5 || range > 108 || local.y <= 0 || std::abs(local.x) > local.y * 1.48)
    {
        warning = 0;
        enemyReload = 1.3;
        return;
    }
    if (warning <= 0 && enemyReload <= 0)
    {
        locked = target();
        warning = 2.3;
    }
    double time = (range - 1.41) / BallSpeed;
    Vec desired;
    for (int i = 0; i < 4; i++)
    {
        desired = difference + Vec{0, 0, .5 * Gravity * time * time};
        time = (desired.length() - 1.41) / BallSpeed;
    }
    Vec d = desired.unit(), relative = pirate.pose.local(pirate.pose.p + d);
    enemyYaw = std::atan2(-relative.x, relative.y);
    enemyPitch = std::asin(Clamp(relative.z, -1, 1));
    if (warning > 0)
    {
        warning = ShiftToward(warning, 0, H);
        if (warning <= 0)
        {
            launch({base + d * 1.41, d * BallSpeed, 5., true});
            enemyReload = 7.25;
            pirate.rollRate += .18;
        }
    }
}
double Voyage::random()
{
    seed = seed * 1664525u + 1013904223u;
    return double(seed >> 8) / 16777216.;
}
void Voyage::particle(int type, Vec p, Vec v, double size, double life)
{
    pieces[spare] = {p, v, life, life, size, random() * 2 * Pi, (random() - .5) * 23., type};
    spare = (spare + 1) % ParticleCount;
}
void Voyage::burst(int type, Vec p, Vec d, int count)
{
    for (int i = 0; i < count; i++)
    {
        double a = random() * 2 * Pi, k = random();
        Vec scatter = Forward(a) * (1. + 4. * random()),
            v = scatter + d * (1. + 3. * k) + Vec{0, 0, 1. + 6. * random()};
        switch (type)
        {
        case Chip:
            particle(type, p + scatter * .076, v, .095 + .55 * k, 2. + 2.3 * k);
            break;
        case Foam:
            particle(type, p + scatter * .13, v, .043 + .14 * k, .63 + .92 * k);
            break;
        case Smoke:
            particle(type, p + scatter * .045, scatter * .36 + d * 1.2 + Vec{0, 0, 1.55 * k}, .23 + .56 * k,
                     1.2 + .83 * random());
            break;
        default:
            particle(type, p + scatter * .03, v * 1.36, .05 + .165 * k, .18 + .35 * k);
            break;
        }
    }
}
void Voyage::effects()
{
    flash = ShiftToward(flash, 0, H * 4.8);
    enemyFlash = ShiftToward(enemyFlash, 0, H * 4.8);
    enemyRunout = ShiftToward(enemyRunout, 0., H);
    for (auto &q : pieces)
    {
        if (q.life <= 0.) continue;
        q.life -= H;
        q.angle += H * q.tumble;
        if (q.type == Smoke)
            q.velocity = q.velocity +
                         (Forward(windAngle()) * (wind.wind * .21) + Vec{0, 0, 1.2} - q.velocity) * (1.5 * H);
        else
        {
            const double depth = surface(q.p) - q.p.z;
            if (q.type == Chip && depth > -.035)
            {
                // Drag on entry, then a damped buoyant return. Small pieces
                // drift with the surface current instead of bouncing forever.
                q.velocity = q.velocity + (currentVelocity - q.velocity.flat()) * (6.4 * H);
                q.velocity.z += H * (155. * (depth + .013) - 16. * q.velocity.z);
                q.tumble *= .89;
            }
            else
            {
                q.velocity.z -= Gravity * H;
                if (depth > 0. && q.duration - q.life > .22) q.life = 0;
            }
        }
        q.p = q.p + q.velocity * H;
    }
}
void Voyage::step(int held, Vec viewForward)
{
    clock += H;
    const double rotation = wind.cyclone * H * .118;
    // Anchor a change of wave direction at the vessel, even 50 km from the origin.
    if (rotation != 0.) waveOrigin = ship.pose.p.flat() + Rotate(waveOrigin - ship.pose.p, rotation);
    spin = WrapAngle(spin + rotation);
    ramTimer = ShiftToward(ramTimer, 0, H);
    boundaryTimer = ShiftToward(boundaryTimer, 0, H);
    messageTime = ShiftToward(messageTime, 0, H);
    if (messageTime <= 0) notice = Quiet;
    for (double &t : reload)
        t = ShiftToward(t, 0, H);
    if (!(held & Restart))
    {
        resetTime = 0;
        resetHeld = false;
    }
    else if (!resetHeld)
    {
        resetTime += H;
        if (resetTime >= 1.25 - 1.e-9)
        {
            reset(true);
            resetHeld = true;
            return;
        }
    }
    if (!ship.lost())
    {
        walk(held, viewForward);
        if (notice == NeedStation && (crew.manned != Walk || crew.destination != Walk || nearest() != Walk))
        {
            notice = Quiet;
            messageTime = 0;
        }
        sail();
        flooding();
        if (!ship.lost()) expedition();
    }
    fight();
    if (ship.lost())
    {
        if (outside())
        {
            line = {};
            crew = {};
        }
        ship.velocity = {};
        ship.turn = 0;
        if (crew.manned == Patch) crew.foot = workSite(crew.patch);
        crew.destination = crew.manned = Walk;
        trip.fishing = Stowed;
        trip.survey = 0;
        crew.tool = EmptyHands;
        crew.scoped = false;
        crew.patch = -1;
        repairTime = 0.;
        crew.pushPhase = crew.effort = 0.;
        if (notice != Lost) notify(Lost, 600);
    }
    floatActor(ship);
    floatActor(pirate);
    if (!ship.lost() && outside()) moveOutside(held, viewForward);
    if (!outside() && line.paid > 0.) line.paid = ShiftToward(line.paid, 0., 1.35 * H);
    effects();
}
void Voyage::advance(double dt, int held, int pressed, int destination, Vec viewForward, Vec viewEye)
{
    approachKeys &= held & ~pressed;
    input(held & ~approachKeys, pressed, destination, viewForward, viewEye);
    taps |= pressed & (Up | Down | Left | Right) & ~approachKeys;
    accumulator += Clamp(dt, 0., .5);
    while (accumulator >= H - 1.e-9)
    {
        accumulator -= H;
        step((held & ~approachKeys) | taps, viewForward);
        taps = 0;
    }
}
} // namespace FirstSea
