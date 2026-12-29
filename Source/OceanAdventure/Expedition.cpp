#include "Voyage.h"
namespace FirstSea
{
void Voyage::reel()
{
    if (trip.fishing == Biting)
    {
        // Count the catch on landing, so leaving the rail during the
        // animation cannot duplicate the fish.
        trip.fishing = Hauling;
        trip.fishTime = 0;
    }
    else if (trip.fishing == Landed)
    {
        trip.fishing = Stowed;
        trip.fishTime = 0;
    }
    else if (trip.fishing == Waiting)
    {
        trip.fishTime = 0;
        notify(TooSoon, 1.25);
    }
}

Pose Voyage::gate() const
{
    // The base is embedded in the existing eastern reef. The site does
    // not repeat with the other 624 copies of the starter archipelago.
    Pose site{GateSite + Vec{0, 0, -9.1 * (1. - Ease(0., 1., trip.reveal))}, Pi};
    if (trip.chapter == FindShoal || gateDistance() > 1350.) site.scale = {};
    return site;
}

double Voyage::signal() const
{
    if (trip.survey <= 0.) return trip.chapter >= ReadSeal ? .54 : 0.;
    const double t = trip.survey;
    double pulse = 0.;
    for (int k = 0; k < 3; ++k)
    {
        const double beat = t - .48 - 1.33 * k;
        pulse += Ease(-.18, .0, beat) * (1. - Ease(.045, 1.03, beat));
    }
    return pulse;
}

Pose Voyage::bell() const
{
    const double sway = trip.survey > 0 ? .34 * std::sin(2. * Pi * trip.survey / 1.33) *
                                              Ease(InspectTime, InspectTime - .7, trip.survey)
                                        : .022 * std::sin(clock * 1.6);
    const Vec pivot{0., 0., 8.1};
    Pose q{{}, 0, 0, sway};
    q.p = pivot - q.vector(pivot);
    return q;
}

void Voyage::expedition()
{
    trip.meal -= FixedDt;
    if (trip.meal <= 0)
    {
        trip.meal += 150.;
        if (trip.food > 0)
        {
            --trip.food;
            notify(trip.food ? FoodEaten : Hungry);
        }
    }
    if (crew.manned == Angling)
    {
        trip.fishTime += FixedDt;
        if (trip.fishing == Stowed)
        {
            trip.fishing = Casting;
            trip.fishTime = 0;
        }
        else if (trip.fishing == Casting && trip.fishTime >= 1.)
        {
            trip.fishing = Waiting;
            trip.fishTime = 0;
            trip.nextBite = 1.25 + random() * 1.68 + Clamp(speed() - .7, 0., 4.2);
        }
        else if (trip.fishing == Waiting && trip.fishTime >= trip.nextBite)
        {
            trip.fishing = Biting;
            trip.fishTime = 0;
            ++trip.bites;
            notify(FishOn, 1.25);
        }
        else if (trip.fishing == Biting && trip.fishTime >= BiteTime)
        {
            trip.fishing = Waiting;
            trip.fishTime = 0;
            trip.nextBite = 1.31 + random() * 1.6;
            notify(FishGone, 1.26);
        }
        else if (trip.fishing == Hauling && trip.fishTime >= 1.03)
        {
            trip.fishing = Landed;
            trip.fishTime = 0;
            ++trip.landed;
            const bool space = trip.food < trip.capacity();
            if (space) ++trip.food;
            if (trip.chapter == FindShoal)
            {
                trip.chapter = ChartGate;
                notify(GotScale, 3.);
            }
            else
                notify(space ? GotMeal : SuppliesFull);
        }
    }
    if (trip.chapter > FindShoal) trip.reveal = Clamp(trip.reveal + FixedDt / 3., 0., 1.);
    if (trip.chapter == ChartGate && trip.reveal >= .999 && crew.scoped && atGate())
    {
        const double before = trip.survey;
        trip.survey += FixedDt;
        for (int k = 0; k < 3; ++k)
        {
            const double beat = .48 + 1.33 * k;
            if (before < beat && trip.survey >= beat) ++trip.bells;
        }
        if (trip.survey >= InspectTime)
        {
            trip.chapter = ReadSeal;
            trip.survey = 0.;
            crew.scoped = false;
            crew.tool = EmptyHands;
            notify(BellEcho, 3.);
        }
    }
    else
        trip.survey = 0.;
    if (crew.manned == Locker && crew.timer >= 1.55)
    {
        if (trip.chapter == ReadSeal)
        {
            trip.chapter = Fitted;
            notify(CoolerFitted, 4.);
        }
        else
            notify(Supplies, 1.5);
        command(Walk);
    }
}
} // namespace FirstSea
