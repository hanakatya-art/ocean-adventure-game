#pragma once
#include "Voyage.h"

namespace FirstSea
{
inline constexpr double YardTop[] = {13.82, 20.96, 11.31, 16.32};
inline constexpr double YardSpan[] = {6.75, 3.44, 4.67, 2.55};
inline constexpr int Mizzen = 4, Pennants = 5, EnemyPennants = 6;

// Windward's original cloth is modelled full. Work from its rest pose on
// every frame. Canvas, stitched emblems, ropes and clews use the same field.
class SailCloth
{
    int yard;
    double phase, spread, press = 0., fold = 0., flutter = 0.;
    Vec axis;

  public:
    SailCloth(const Voyage &v, int index) : yard(index), phase(v.clock * 8.1), spread(1.)
    {
        if (yard >= Pennants)
        {
            const Actor &hull = yard == Pennants ? v.ship : v.pirate;
            const Vec air = Forward(v.windAngle()) * v.wind.wind - hull.velocity.flat();
            axis = Forward(std::atan2(air.y, air.x) - hull.pose.yaw);
            spread = Ease(.08, 2.2, air.length());
            flutter = .10 + Clamp(air.length() * .005, 0., .14);
            return;
        }
        axis = Forward(-.72);
        spread = v.sailHeight(yard);
        const double angle = v.trim.apparent - v.yardAngle(yard);
        press = v.trim.apparentSpeed * (yard == Mizzen ? std::sin(angle) : std::cos(angle));
        // A nearly parallel flow makes the leeches shiver. A backed sail
        // collapses toward the mast before the wind fills it from the other side.
        fold = 1. - Ease(.05, .89, spread) * Ease(-.2, 2.45, press);
        flutter = spread * Ease(.4, 4.2, v.trim.apparentSpeed) *
                  (.035 + .19 * (1. - Ease(.12, 2.1, std::abs(press))));
    }

    Vec point(Vec p) const
    {
        if (yard >= Pennants)
        {
            const double mast = p.x < -4.5 ? -7.75 : p.x < 4. ? -1.08 : 5.56;
            const double reach = (p - Vec{mast, 0., p.z}).flat().length();
            const double wave = 5.4 * reach - phase + 1.8 * p.z;
            const double tip = spread * Clamp(reach * .38, 0., 1.);
            return Vec{mast, 0., p.z - .85 * (1. - spread) * reach + .09 * tip * std::sin(wave + .88)} +
                   axis * (reach * (.24 + .76 * spread)) + axis.left() * (tip * flutter * std::sin(wave));
        }
        if (yard == Mizzen)
        {
            // Gather perpendicular to the sloping spar. Both ends of the
            // spar remain fixed even with all sails furled.
            constexpr Vec head{-12.93, .17, 16.46}, foot{-5.87, -.51, 7.40};
            const Vec spar = foot - head;
            const double along = Clamp((p - head).dot(spar) / spar.dot(spar), 0., 1.);
            const Vec hinge = head + spar * along;
            const double d = (p - hinge).length(), gathered = Ease(.02, 1.5, d);
            const double open = Ease(0., 1., spread);
            Vec q = hinge + (p - hinge) * (.043 + .957 * open);
            q.y += gathered * (1. - open) * (.09 * std::sin(3.1 * d) + .045 * std::cos(along * 41.));
            const double loose = gathered * spread;
            q.y += loose * (.28 * Clamp(press / 4., -1., 1.) + flutter * std::sin(4. * p.x - phase));
            return q;
        }
        const Vec pivot{yard < 2 ? -1.08 : 5.56, 0., YardTop[yard]};
        const double below = pivot.z - p.z;
        const double span = (p - pivot).dot(axis.left()) / YardSpan[yard];
        // Use only span and drop for the displacement, never the normal
        // coordinate. This preserves the relief of embroidery over the cloth.
        constexpr double drop[] = {8.46, 6.02, 6.44, 4.10};
        constexpr double belly[] = {1.68, 1.15, 1.28, .77};
        const double height = Clamp(below / drop[yard], 0., 1.);
        const double bow = std::sin(Pi * height) * belly[yard] * (1. - .43 * span * span);
        const double ripple =
            std::sin(6. * span + 11. * height - phase) + .31 * std::sin(13. * span - phase * 1.74);
        const double loose = Ease(.01, .24, height) * (1. - Ease(.73, 1., height)) *
                             (.18 + .82 * Ease(.20, .75, std::abs(span)));
        const double back = Ease(-.3, -3., press) * spread * Ease(.09, .55, std::abs(span));
        const Vec drawing = p + axis * (-bow * (fold + .45 * back) + flutter * loose * ripple);
        if (spread >= 1. || below <= 0.) return drawing;

        // The two corners lift a little before the bunt. Each vertical strip
        // gathers into alternating pleats held by the robands below the yard.
        // This is the only place where the sail contracts. Sheet ends sample
        // this same field in DeckRig, without applying another pivot offset.
        const double edge = Ease(.20, 1., std::abs(span));
        const double open = Ease(0., 1., spread) * (1. - .36 * edge * (1. - spread));
        const double weight = Ease(0., .20, height);
        const double slack = .5 - .5 * std::cos(14. * Pi * span);
        const double pleat = height * 6. * Pi + .31 * std::sin(10. * span);
        const double gather = weight * (1. - open);
        Vec q = drawing;
        q.z = pivot.z - open * below - (1. - open) * height * (.245 + .128 * slack + .078 * (1. - edge));
        const double front = .22 + .13 * std::sin(pleat) + .036 * slack;
        q = q + axis * (gather * (front - (drawing - pivot).dot(axis)));
        // The upper courses flare at the foot. Bring that extra width inboard.
        q = q - axis.left() * (span * YardSpan[yard] * gather * height * (yard % 2 ? .235 : .06));
        return q;
    }
};
} // namespace FirstSea
