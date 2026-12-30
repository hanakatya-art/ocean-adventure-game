#include "Voyage.h"

namespace FirstSea
{
namespace
{
double ApproachTrim(double angle, double target, double rate)
{
    return angle + Clamp(target - angle, -rate * FixedDt, rate * FixedDt);
}
double WrapWind(double angle)
{
    return std::atan2(std::sin(angle), std::cos(angle));
}
} // namespace

void Voyage::handleBraces(int pressed)
{
    if (crew.manned != Sheets && crew.manned != Wheel) return;
    if (pressed & Tack)
    {
        if (trim.tack)
        {
            trim.tack = 0;
            rudder = 0;
            notify(MissedStays);
            return;
        }
        // Start close-hauled, with enough way on to cross the eye of the wind.
        if (anchorGoal > 0 || steerage() < 1.45 || canvas < .2 || std::abs(trim.windFrom) > 105. * Rad ||
            wind.wind < 1.)
        {
            notify(NeedHeadway);
            return;
        }
        trim.tack = trim.windFrom < 0 ? -1 : 1;
        trim.automatic = true;
        trim.tackTime = 0.;
        notify(ComingAbout);
        return;
    }
    if (crew.manned != Sheets) return;
    if (pressed & Reef)
    {
        const bool reefed = std::abs(canvasGoal - ReefArea) < .01;
        canvasGoal = reefed ? 1. : ReefArea;
        notify(reefed ? FullSail : ShortSail);
    }
    if (pressed & TrimAuto)
    {
        trim.automatic = !trim.automatic;
        if (trim.tack) rudder = 0;
        trim.tack = 0;
        notify(trim.automatic ? BracesFree : BracesSet);
    }
    if (pressed & SelectMast) trim.group = (trim.group + 1) % 3;
}

void Voyage::trimSails(double side)
{
    if (side)
    {
        if (trim.tack) rudder = 0;
        trim.tack = 0;
        trim.automatic = false;
    }
    double main = trim.target, fore = trim.target;
    if (trim.tack)
    {
        trim.tackTime += FixedDt;
        double remaining = trim.windFrom * trim.tack;
        if (anchorGoal || steerage() < .45 || trim.tackTime > 27. || canvasGoal < .12 || wind.wind < 1. ||
            remaining > 115. * Rad)
        {
            trim.tack = 0;
            rudder = 0;
            notify(MissedStays);
        }
        else if (remaining <= -63. * Rad)
        {
            trim.tack = 0;
            rudder = 0;
            notify(NewTack);
        }
        else
        {
            rudder = ApproachTrim(rudder, double(trim.tack), .66);
            // Main yards first. Keep the fore yards aback until the bow has
            // passed through the wind, then haul the fore braces across.
            main = (remaining < 17. * Rad ? 1. : -1.) * trim.tack * BraceLimit;
            fore = (remaining < -26. * Rad ? 1. : -1.) * trim.tack * BraceLimit;
        }
    }
    const double rate = (trim.tack ? 25. : 18.) * Rad;
    if (!trim.automatic)
    {
        main = trim.group == 2 || !side ? trim.main : side * BraceLimit;
        fore = trim.group == 1 || !side ? trim.fore : side * BraceLimit;
    }
    trim.main = ApproachTrim(trim.main, main, rate);
    trim.fore = ApproachTrim(trim.fore, fore, rate);
}

void Voyage::windForces()
{
    const Vec bow = Forward(ship.pose.yaw);
    const Vec air = Forward(windAngle()) * wind.wind - ship.velocity;
    trim.apparentSpeed = air.flat().length();
    trim.apparent = std::atan2(air.dot(bow.left()), air.dot(bow));
    trim.windFrom = WrapWind(windAngle() + Pi - ship.pose.yaw);
    // A square sail develops both forward drive and leeway. The best forward
    // projection of its normal bisects the apparent flow and the bow.
    trim.target = Clamp(.5 * trim.apparent, -BraceLimit, BraceLimit);
    const double angle = std::abs(trim.windFrom) / Rad;
    const double polar =
        Ease(57., 80., angle) * (.74 + .26 * Ease(64., 102., angle) - .17 * Ease(115., 180., angle));
    const double best = Clamp(std::cos(trim.apparent - trim.target) * std::cos(trim.target), .064, 1.);
    double driveRatio = 0, shear = 0, load = 0;
    for (int i = 0; i < 4; ++i)
    {
        const double yard = yardAngle(i);
        const double area = sailHeight(i) * (i < 2 ? .61 : .39) * (i % 2 ? .32 : .68);
        const double normal = std::cos(trim.apparent - yard);
        driveRatio += area * Clamp(normal * std::cos(yard) / best, -.52, 1.);
        shear += area * normal * std::sin(yard);
        load += area * normal * normal;
    }
    trim.efficiency = canvas > .001 && wind.wind > .1 ? Clamp(driveRatio / canvas, -.52, 1.) : 0.;
    trim.strain = Clamp(load * trim.apparentSpeed * trim.apparentSpeed / 215., 0., 3.);
    // Sail area is reduced before upper yards are loaded in a gale. Excess
    // canvas produces heel, weather helm and drag instead of unlimited speed.
    const double gust = 1. + .095 * std::sin(clock * 1.6) * Ease(8., 26., wind.wind);
    const double pressure = Clamp(trim.apparentSpeed / 7., 0., 4.);
    trim.lateral = (shear * .52 + canvas * .09 * std::sin(trim.apparent)) * pressure * (1. - anchor);
    const double heel = Clamp(-.134 * shear * pressure * pressure * gust, -.31, .31);
    trim.heel = ApproachTrim(trim.heel, heel, .137);
    const double drag = 1. - .39 * Ease(.95, 2.5, trim.strain);
    double target = Clamp(wind.wind * .92, 0., 10.) * polar * driveRatio * drag;
    if (driveRatio < 0) target = -Clamp(-driveRatio * wind.wind * .21, 0., 1.18);
    drive = target * (1. - .62 * ship.flooding) * (1. - anchor);
}

double Voyage::yardAngle(int yard) const
{
    if (yard == 4) return -.55 * trim.main;
    const double lower = yard < 2 ? trim.main : trim.fore;
    return lower * (yard % 2 ? .965 - .085 * Ease(7., 20., wind.wind) : 1.);
}

double Voyage::sailHeight(int yard) const
{
    if (yard == 4) return canvas;
    // Lower courses fill first. Area-weighted sum = canvas at every setting.
    return yard % 2 ? Clamp((canvas - .68) / .32, 0., 1.) : Clamp(canvas / .68, 0., 1.);
}
} // namespace FirstSea
