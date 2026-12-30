#include "Voyage.h"
#include <initializer_list>

namespace FirstSea
{
namespace
{
constexpr double Dt = FixedDt;
double angleGap(double a, double b)
{
    return std::atan2(std::sin(a - b), std::cos(a - b));
}
Vec intent(int held, Vec forward)
{
    const Vec v = forward * (double(!!(held & Up)) - double(!!(held & Down))) +
                  forward.left() * (double(!!(held & Left)) - double(!!(held & Right)));
    return v.length() > .01 ? v.unit() : Vec{};
}
// Keep solid, visible spars. Remove the oversized navigation clearance
// around them. Project the remaining motion onto the tangent when sliding.
void aroundPost(Vec &next, Vec &momentum, Vec centre, double radius)
{
    Vec d = next - centre;
    if (d.dot(d) >= radius * radius) return;
    const Vec normal = d.unit();
    next = centre + normal * radius;
    const double into = momentum.dot(normal);
    if (into < 0.) momentum = momentum - normal * into;
}
bool onDeck(Vec p)
{
    return p.x >= -9.99 && p.x <= 11.15 && std::abs(p.y) <= Beam(p.x);
}
} // namespace
// Upper surface in ship coordinates. A carriage has a vertical side, not
// a steep invisible ramp. Rotate its footprint with the trucks.
double Voyage::floorAt(Vec p) const
{
    if (crew.below) return HoldDeck;
    double floor = Deck(p.x, p.y);
    if (std::abs(p.y) < .75) return floor;
    for (int g = 0; g < 6; ++g)
    {
        const Vec pivot = GunPivot(g);
        if (std::abs(p.x - pivot.x) > 1.24 || std::abs(p.y - pivot.y) > 1.24) continue;
        const Vec d = carriagePose(g).local(p) - pivot;
        if (std::abs(d.x) < .45 && std::abs(d.y) < .79) floor = pivot.z > floor ? pivot.z : floor;
    }
    return floor;
}
bool Voyage::manualPath(Vec a, Vec b) const
{
    if (crew.below) return InHold(a, b, .22);
    const Vec step = (b - a).flat();
    for (double x : {-1.08, 5.56, -7.75})
    {
        const Vec d = Vec{x, 0} - a.flat();
        const double t = Clamp(d.dot(step) / (step.dot(step) + 1.e-9), 0., 1.);
        if ((d - step * t).length() < .34) return false;
    }
    // The nearest station or a pathfinding grid cell can be across a
    // bulkhead. Check the entire approach even when the endpoints are level.
    const int steps = 1 + int(step.length() / .075);
    double floor = floorAt(a);
    for (int i = 1; i <= steps; ++i)
    {
        const Vec p = a.flat() + step * (double(i) / steps);
        const double next = floorAt(p);
        if (!onDeck(p) || std::abs(next - floor) > MaxStep) return false;
        floor = next;
    }
    return true;
}

void Voyage::jump(int held)
{
    crew.vertical = crew.below ? 1.65 : JumpSpeed;
    crew.landing = crew.landSpeed = crew.jumpBuffer = 0;
    crew.airborne = true;
    if (!(held & (Up | Down | Left | Right))) crew.momentum = crew.momentum * .055;
}

void Voyage::moveFreely(int held, Vec viewForward)
{
    auto &c = crew;
    const Vec bow = Forward(ship.pose.yaw), ray = viewForward.flat();
    const double span = ray.length();
    const Vec forward = span > 1.e-6 ? Vec{ray.dot(bow) / span, ray.dot(bow.left()) / span} : Vec{1., 0.};
    const Vec direction = intent(held, forward);
    const double stairs = Ease(.22, .85, c.stair);
    const double pace = c.scoped ? 1.65 : (3.25 + 3.35 * c.sprint) * footing() * (1. - .30 * stairs);
    const bool requested = direction.dot(direction) > .1;
    const double reversing = Ease(.0, 4., -direction.dot(c.momentum));
    const double response =
        c.airborne ? (requested ? .092 : .021) : (requested ? .60 - .39 * reversing : .32);
    c.momentum = c.momentum + (direction * pace - c.momentum) * response;
    if (!requested && c.momentum.length() < .012) c.momentum = {};
    const Vec prev = c.foot;
    Vec p = prev.flat() + c.momentum * Dt;
    if (c.below)
    {
        // Furniture and the visible sides of the hold still enclose the cabin.
        if (!InHold(prev, p, .22))
        {
            const Vec a{p.x, prev.y}, b{prev.x, p.y};
            if (InHold(prev, a, .22))
            {
                p = a;
                c.momentum.y = 0;
            }
            else if (InHold(prev, b, .22))
            {
                p = b;
                c.momentum.x = 0;
            }
            else
            {
                p = prev.flat();
                c.momentum = {};
            }
        }
    }
    else
    {
        aroundPost(p, c.momentum, {-1.08, 0}, .405);
        aroundPost(p, c.momentum, {5.56, 0}, .365);
        aroundPost(p, c.momentum, {-7.75, 0}, .352);
        // Resolve the horizontal contact BEFORE setting foot height. Probe a
        // boot width ahead for ledges, not for the continuous stair slope.
        // A jump clears a lip only once the soles are actually above it.
        const double limit = prev.z + (c.airborne ? .002 : MaxStep);
        auto clear = [&](Vec at) {
            if (!onDeck(at)) return true;
            const double base = floorAt(at);
            if (base > limit) return false;
            auto lip = [&](Vec probe) {
                if (!onDeck(probe)) return false;
                const double top = floorAt(probe);
                return top > limit && top - base > MaxStep;
            };
            if (std::abs(at.x - prev.x) > .00001 && lip(at + Vec{at.x > prev.x ? .178 : -.178, 0}))
                return false;
            if (std::abs(at.y - prev.y) > .00001 && lip(at + Vec{0, at.y > prev.y ? .142 : -.142}))
                return false;
            return true;
        };
        if (!clear(p))
        {
            // Preserve tangential momentum so an oblique approach slides
            // along the wall and onto either set of stairs.
            const Vec along{p.x, prev.y}, across{prev.x, p.y};
            const bool canX = clear(along), canY = clear(across);
            if (canX && (!canY || std::abs(c.momentum.x) > std::abs(c.momentum.y)))
            {
                p = along;
                c.momentum.y = 0.;
            }
            else if (canY)
            {
                p = across;
                c.momentum.x = 0.;
            }
            else
            {
                p = prev.flat();
                c.momentum = {};
            }
        }
        if (!onDeck(p))
        {
            leaveShip(p);
            return;
        }
    }
    if (c.tool != EmptyHands && span > 1.e-6)
    {
        c.facing = std::atan2(forward.y, forward.x);
        c.aimPitch = Clamp(std::atan2(viewForward.z, span), -.85, .68);
    }
    const double floor = floorAt(p);
    c.foot = {p.x, p.y, floor};
    if (c.airborne || prev.z - floor > MaxStep)
    {
        constexpr double fall = Gravity;
        c.airborne = true;
        const double height = prev.z + Dt * (c.vertical - .5 * fall * Dt);
        c.vertical -= fall * Dt;
        if (height > floor)
            c.foot.z = height;
        else
        {
            c.landSpeed = Clamp(-c.vertical * 8.5, 4., 46.);
            c.airborne = false;
            c.vertical = 0.;
            if (c.jumpBuffer > 0.) jump(held);
        }
    }
    // Keep head and boots continuous at steps without adding lag to input.
    if (!c.airborne && std::abs(floor - prev.z) > .12 && std::abs(floor - prev.z) <= MaxStep)
        c.stepLift = Clamp(c.stepLift + prev.z - floor, -.24, .24);
}
void Voyage::leaveShip(Vec step)
{
    auto &c = crew;
    const Pose &hull = ship.pose;
    line = {};
    line.state = OverRail;
    line.position = hull.global({step.x, step.y, c.foot.z});
    // Carry the local velocity at this rail into free flight, including
    // yaw, heave and the vertical motion of a rolling or pitching deck.
    const Vec run = hull.vector(c.momentum);
    const Vec rotation = (line.position - hull.p).left() * ship.turn;
    const double rise = ship.heave.rate + step.x * (ship.wavePitch.rate + ship.pitchRate) +
                        step.y * (ship.waveRoll.rate + ship.rollRate);
    line.velocity = ship.velocity + rotation + run + Vec{0, 0, rise + (c.airborne ? c.vertical : 0.)};
    line.heading = run.length() > .1 ? std::atan2(run.y, run.x) : hull.yaw + c.facing;
    line.headingAtExit = hull.yaw;
    line.range = 100.;
    c.tool = EmptyHands;
    c.nextCut = false;
    c.scoped = false;
    c.swing = c.work = c.actionBlend = c.stepLift = c.jumpBuffer = 0.;
    c.destination = c.manned = following = Walk;
    c.momentum = {};
    trip.fishing = Stowed;
    // Unattended single-player vessel: ease the sheets and let her coast.
    // Keep the anchor, existing damage, current and wave motion intact.
    canvasGoal = 0.;
    trim.tack = 0;
    rudder = 0.;
}

// The boat chooses a free stretch of rail near the swimmer, not the centre
// of the ship. As long as this line is within reach it stays at that cleat.
void Voyage::payLine()
{
    auto &r = line;
    const Vec local = ship.pose.local(r.position);
    auto tipDistance = [&](Vec at, Vec out) { return (local - at - out * .32).flat().length(); };
    if (r.state != Climbing)
    {
        double best = r.side ? tipDistance(r.cleat, r.outward) : 1.e9;
        Vec candidate = r.cleat, normal = r.outward, landing = r.landing;
        auto offer = [&](Vec at, Vec out, Vec target) {
            double d = tipDistance(at, out);
            if (d >= best) return;
            best = d;
            candidate = at;
            normal = out;
            landing = target;
        };
        for (double side : {-1., 1.})
        {
            for (double x : {-8.71, -6.47, -4.68, -1.55, .04, 2.65, 4.16, 6.36, 8.10, 9.64})
            {
                const double beam = Beam(x);
                offer({x, side * (beam + .12), Deck(x, side * beam) + .84}, {0, side, 0},
                      {x, side * Clamp(beam - .89, .22, 3.)});
            }
            offer({-10.04, side * .98, Deck(-10., 0.) + .84}, {-1., 0, 0}, {-8.94, side * .98});
            offer({10.97, side * .13, Deck(10.97, 0) + .84}, {1., 0, 0}, {9.54, side * .41});
        }
        const double previous = tipDistance(r.cleat, r.outward);
        if (!r.side || r.paid <= 0. || best + 1.12 < previous)
        {
            if (r.paid > 0. && (candidate - r.cleat).length() > .05)
            {
                // Haul the old line up before lowering at another point.
                r.paid = Clamp(r.paid - 3.25 * Dt, 0., 1.);
                r.ready = false;
                r.range = previous;
                return;
            }
            r.cleat = candidate;
            r.outward = normal;
            r.side = candidate.y < 0. ? -1. : 1.;
            landing.z = Deck(landing.x, landing.y);
            r.landing = landing;
        }
        r.range = tipDistance(r.cleat, r.outward);
        const bool lower =
            (r.state == Swimming || r.state == OnLand) && r.range < (r.paid > 0. ? 6.45 : 5.85);
        r.paid = Clamp(r.paid + Dt * (lower ? 1.22 : -1.46), 0., 1.);
        bool ready = lower && r.paid >= .99 && r.range < 2.52;
        if (ready && !r.ready) notify(LineReady, 1.3);
        r.ready = ready;
    }
    const Vec high = ship.pose.global(r.cleat);
    // The free end hangs vertically in world space, next to the hull. Wave
    // height at the knot, rather than mean sea level, controls its immersion.
    Vec lower = high + ship.pose.vector(r.outward * .26);
    lower.z = Clamp(surface(lower) + .075, high.z - 7.6, high.z - .4);
    Vec end = ship.pose.local(lower);
    r.end = end + r.outward * Clamp(.29 - (end - r.cleat).dot(r.outward), 0., 2.6);
}
Vec Voyage::ropeAt(double t) const
{
    const double length = Ease(0., 1., line.paid);
    const double d = t * length;
    const double ripple = std::sin(Pi * d) * (1. - .8 * Ease(.04, .32, line.pull));
    return line.cleat + (line.end - line.cleat) * d +
           line.outward * (ripple * (.054 + .028 * std::sin(clock * 3.41))) +
           line.outward.left() * (ripple * .056 * std::sin(3.6 * clock - 2.78 * d));
}
void Voyage::board()
{
    auto &r = line;
    r.pull = Clamp(r.pull + Dt / 2.85, 0., 1.);
    const double grab = Ease(0., .23, r.pull), climb = Ease(.195, .83, r.pull),
                 vault = Ease(.765, 1., r.pull);
    const Vec grip = ropeAt(1. - climb);
    const Vec feet = grip + r.outward * (.35 + .09 * std::sin(12. * Pi * r.pull)) +
                     Vec{0, 0, -.87 + .91 * climb + .032 * std::sin(15. * Pi * r.pull)};
    const Vec rise = r.catchAt + (feet - r.catchAt) * grab;
    crew.foot = rise + (r.landing - rise) * vault + Vec{0, 0, .51 * std::sin(Pi * vault)};
    crew.facing += angleGap(std::atan2(-r.outward.y, -r.outward.x), crew.facing) * .22;
    r.position = ship.pose.global(crew.foot);
    crew.moving = 0.;
    if (r.pull < 1.) return;
    r.state = Aboard;
    r.velocity = {};
    r.ready = false;
    r.request = r.pull = 0.;
    crew.landSpeed = 34.;
    crew.foot = r.landing;
    crew.momentum = {};
    crew.airborne = false;
    crew.vertical = crew.sprint = crew.turnLean = crew.stepLift = 0.;
    notify(BackOnBoard, 1.65);
}

void Voyage::moveOutside(int held, Vec viewForward)
{
    auto &r = line;
    const Pose &boat = ship.pose;
    r.elapsed += Dt;
    r.request = Clamp(r.request - Dt, 0., 1.35);
    if (r.state == Climbing)
    {
        payLine();
        board();
        return;
    }
    const Vec look =
        viewForward.flat().length() > .001 ? viewForward.flat().unit() : Forward(r.headingAtExit);
    const Vec direction = intent(held, look);
    const double move = direction.length();
    const Vec prev = r.position;
    crew.timer += Dt;
    if (move > .01)
    {
        const double turn = angleGap(std::atan2(direction.y, direction.x), r.heading);
        r.heading += Clamp(turn * .18, -.21, .21);
        crew.turnLean += .18 * Clamp(turn, -1., 1.);
    }
    if (r.state == OverRail)
    {
        if (move > .01)
            r.velocity = r.velocity + (direction * 4.5 + ship.velocity - r.velocity.flat()) * .025;
        r.velocity.z -= Gravity * Dt;
    }
    else if (r.state == OnLand)
    {
        const Vec target = direction * (3.25 + 3.35 * crew.sprint);
        r.velocity = r.velocity + (target - r.velocity.flat()) * (crew.airborne ? .10 : .33);
        crew.vertical -= Gravity * Dt;
        r.velocity.z = crew.vertical;
    }
    else
    {
        const Vec target = direction * (2.52 + 1.72 * crew.sprint) + currentVelocity;
        r.velocity = r.velocity + (target - r.velocity.flat()) * .091;
        r.velocity.z = 0.;
    }
    r.position = r.position + r.velocity * Dt;
    if (r.state != OverRail)
    {
        // Slide around the visible hull, including its ends. Do not inherit
        // the ship's translation or spin while actually in the water.
        Vec local = boat.local(r.position);
        double beam = Beam(local.x) + .47;
        if (local.x > -10.48 && local.x < 11.64 && std::abs(local.y) < beam)
        {
            const double sideDepth = beam - std::abs(local.y);
            if (local.x + 10.48 < sideDepth)
                local.x = -10.48;
            else if (11.64 - local.x < sideDepth)
                local.x = 11.64;
            else
                local.y = local.y < 0. ? -beam : beam;
            Vec pushed = boat.global(local);
            r.position.x = pushed.x;
            r.position.y = pushed.y;
        }
    }
    const double water = surface(r.position);
    const double land = distance(r.position, 1);
    const bool beach = land > water - (r.state == OnLand ? .69 : .36) && distance(r.position) < .48;
    if (beach && (r.state != OverRail || r.position.z <= land))
    {
        if (r.state != OnLand)
        {
            r.state = OnLand;
            r.elapsed = 0.;
            crew.vertical = 0.;
            crew.airborne = false;
            notify(ShoreReached, 1.85);
        }
        if (r.position.z <= land || (!crew.airborne && r.position.z < land + .37))
        {
            if (crew.airborne) crew.landSpeed = Clamp(-crew.vertical * 8.5, 4., 46.);
            crew.vertical = r.velocity.z = 0.;
            crew.airborne = false;
            r.position.z = land;
        }
        else
            crew.airborne = true;
        crew.gait += (r.position - prev).flat().length() * (4.55 - 1.36 * crew.sprint);
    }
    else if (r.state == OnLand || (r.state == OverRail && r.position.z <= water - .05))
    {
        if (r.state == OnLand && r.position.z > water + .23)
        {
            r.state = OverRail;
            r.elapsed = .14;
        }
        else
        {
            r.state = Swimming;
            r.elapsed = 0.;
            const double impact = Ease(1.6, 8.2, -r.velocity.z);
            r.velocity = r.velocity.flat() * (.58 - .19 * impact);
            crew.airborne = false;
            crew.vertical = 0;
            ++waterEvents;
            burst(Foam, {r.position.x, r.position.y, water},
                  r.velocity.flat() * .09 + Vec{0, 0, .25 + .8 * impact}, 9 + int(19 * impact));
            notify(SplashDown, 1.2);
        }
    }
    crew.moving += ((move > .01 ? 1. : 0.) - crew.moving) * .18;
    if (r.state == Swimming)
    {
        r.stroke += Dt * (2.45 + crew.moving * (3.74 + crew.sprint * 1.62));
        r.position.z = water - .84 * Ease(0., .166, r.elapsed) -
                       .23 * Ease(.06, .20, r.elapsed) * (1. - Ease(.20, .54, r.elapsed)) +
                       .049 * std::sin(2. * r.stroke);
        r.spray -= Dt;
        if (r.spray <= 0. && crew.moving > .12)
        {
            Vec hand = Forward(r.heading).left() * (std::sin(r.stroke) > .0 ? .41 : -.41);
            burst(Foam, Vec{r.position.x, r.position.y, water} + hand, {0, 0, .26}, 2);
            r.spray = .17;
        }
    }
    crew.foot = boat.local(r.position);
    crew.facing = angleGap(r.heading, boat.yaw);
    payLine();
    const Vec toward = (boat.global(ropeAt(1.)) - r.position).flat();
    r.approach = r.ready && r.range < 1.40 && direction.dot(toward.unit()) > .32 ? r.approach + Dt : 0.;
    if (r.ready && (r.request > 0. || r.approach > .41))
    {
        r.state = Climbing;
        r.catchAt = crew.foot;
        r.elapsed = r.pull = 0.;
        crew.airborne = false;
        crew.vertical = 0;
        r.velocity = {};
        board();
    }
}
} // namespace FirstSea
