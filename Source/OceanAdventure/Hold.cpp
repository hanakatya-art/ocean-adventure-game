#include "Voyage.h"

namespace FirstSea
{
double HoldWidth(double x)
{
    // Inboard face of the curved ribs at the floorboards.
    return .789 * Beam(x);
}
namespace
{
struct Obstacle
{
    double x, y, rx, ry;
};
constexpr Obstacle Furniture[] = {{-1.08, 0, .26, .26},     {5.56, 0, .21, .21},      {1.87, 0, .21, .51},
                                  {-3.24, 0, .34, .36},     {-8., 0, .44, .78},       {-5.55, 1.78, .49, .54},
                                  {-5.55, -1.78, .49, .54}, {3.24, 1.87, .51, .52},   {3.24, -1.87, .51, .52},
                                  {-1.26, 1.95, .48, .52},  {-1.26, -1.95, .45, .47}, {6.47, 0, .44, .46}};
} // namespace
bool InHold(Vec a, Vec b, double radius)
{
    a = a.flat();
    b = b.flat();
    if (b.x < -8.55 + radius || b.x > 8.18 - radius || std::abs(b.y) > HoldWidth(b.x) - radius) return false;
    // A swept test also lets the camera shorten its boom before a bulkhead.
    for (auto box : Furniture)
    {
        double from = 0., to = 1.;
        auto slab = [&](double p, double d, double half) {
            half += radius;
            if (std::abs(d) < 1.e-9) return std::abs(p) < half;
            const double near = ((d > 0 ? -half : half) - p) / d;
            const double far = ((d > 0 ? half : -half) - p) / d;
            if (near > from) from = near;
            if (far < to) to = far;
            return from < to;
        };
        if (slab(a.x - box.x, b.x - a.x, box.rx) && slab(a.y - box.y, b.y - a.y, box.ry)) return false;
    }
    return true;
}

Pose Breach(int zone)
{
    constexpr double centres[] = {-7.32, -3.46, 1.04, 4.96, 7.40};
    const double x = centres[zone % 5], side = zone < 5 ? 1. : -1.;
    const double slope = .85 * (Beam(x + .01) - Beam(x - .01)) / .02;
    return {{x, side * .85 * Beam(x), HoldDeck + .68}, std::atan2(side, -slope)};
}
Pose Voyage::repairMount(int zone) const
{
    return crew.below ? Breach(zone) : PatchMount(zone);
}
Vec Voyage::workSite(int zone) const
{
    if (!crew.below) return PatchSpot(zone);
    return Breach(zone).global({-.565, 0, -.68});
}
bool Voyage::inside() const
{
    return !ship.lost() && (crew.manned == Hatch ? crew.climb >= .56 : crew.below);
}
double Voyage::hatchOpen() const
{
    if (crew.manned != Hatch) return crew.below ? 1. : 0.;
    return Ease(0., .18, crew.climb);
}
double Voyage::footing() const
{
    if (!crew.below) return 1.;
    const double deep = bilge.height(crew.foot.x, crew.foot.y) - HoldDeck;
    return .86 - .43 * Ease(.06, 1.24, deep);
}
void Voyage::climbLadder()
{
    const double progress = Clamp((crew.timer + FixedDt) / LadderTime, 0., 1.);
    const double t = crew.climb = crew.below ? 1. - progress : progress;
    const double edge = Ease(.145, .322, t), down = Ease(.31, .84, t), clear = Ease(.825, 1., t);
    const Vec top = {.08, 0., Deck(.08, 0.)};
    const Vec ready = {1.32, 0., 2.12};
    const Vec foot = {1.16, 0., HoldDeck};
    const Vec landing = {.42, -.94, HoldDeck};
    crew.foot = top + (ready - top) * edge + (foot - ready) * down + (landing - foot) * clear;
    crew.foot.z += .24 * std::sin(Pi * edge);
    crew.facing = -Pi * clear;
    crew.work = Ease(.165, .315, t) * (1. - Ease(.83, .97, t));
    if (progress < 1. - 1.e-9) return;
    crew.below = !crew.below;
    crew.manned = Walk;
    crew.work = 0.;
    crew.timer = 0.;
    crew.momentum = {};
    notify(crew.below ? BelowDeck : BackOnDeck, 1.35);
    const int next = following;
    following = Walk;
    if (next != Walk) command(next);
}

double PumpAngle(double phase)
{
    return .036 + .47 * std::sin(2. * Pi * phase);
}
void Voyage::flooding()
{
    double total = 0., side = 0., end = 0.;
    for (int i = 0; i < ZoneCount; ++i)
    {
        double &rate = bilge.leaks[i];
        if (!ship.broken(i))
        {
            rate = 0.;
            continue;
        }
        // Orifice flow proportional to the square root of the pressure head.
        // Sample the actual waves at this breach, including pitch and heel.
        const auto hole = Breach(i);
        const Vec at = ship.pose.global(hole.p);
        const double above = Clamp(bilge.height(hole.p.x, hole.p.y) - hole.p.z, 0., 2.4);
        const double head = Clamp(surface(at) - at.z + .56 - above, .025, 2.7);
        rate = .014 * std::sqrt(head) * (1. + .48 * (1. - ship.health * .01));
        total += rate;
        side += rate * (i < 5 ? 1. : -1.);
        end += rate * hole.p.x / 8.;
    }
    // Losing the last plank is an emergency, but the crew can still plug
    // a breach. A ship founders only when it has lost buoyancy.
    const double old = ship.flooding;
    bilge.ingress = total * (ship.health <= 0. ? 1.45 : 1.);
    bilge.discharge = 0;
    if (crew.manned == Pump)
    {
        bilge.phase += FixedDt * 1.08;
        if (bilge.phase >= 1.)
        {
            bilge.phase -= 1.;
            ++bilge.strokes;
        }
        bilge.discharge = .093 * (.66 + .34 * std::cos(2. * Pi * bilge.phase));
    }
    ship.flooding = Clamp(old + (bilge.ingress - bilge.discharge) * FixedDt, 0., 1.);
    if (crew.manned == Pump && ship.flooding <= 0.)
    {
        command(Walk);
        notify(ship.holes ? PumpClear : PumpDry);
    }
    if (old < .32 && ship.flooding >= .32) notify(TakingWater);
    if (old < .76 && ship.flooding >= .76) notify(AbandonShip);
    const double fullness = ship.flooding;
    const double bias = (.026 + .165 * fullness) * Ease(0., .045, fullness) / Clamp(total, .012, .5);
    bilge.list += (-side * bias - bilge.list) * FixedDt * .84;
    bilge.bow += (-end * bias * .52 - bilge.bow) * FixedDt * .81;
    bilge.depth = fullness * (2.25 - .10 * fullness);
    // Partly filled holds develop a free surface. Its slope follows gravity
    // with a lag as the ship rolls. Limit shallow slosh at the dry edges.
    const double slope = Ease(0., .29, bilge.depth);
    bilge.across += (Clamp(-ship.pose.roll, -.17, .17) * slope - bilge.across) * FixedDt * 3.2;
    bilge.along += (Clamp(-ship.pose.pitch, -.059, .059) * slope - bilge.along) * FixedDt * 2.5;
}
} // namespace FirstSea
