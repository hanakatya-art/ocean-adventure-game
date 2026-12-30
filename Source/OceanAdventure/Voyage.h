#pragma once
#include <cmath>

// Shared by Unity, Unreal and the standalone browser build. Metres, seconds and radians.
// X east (bow), Y north (port), Z up.
namespace FirstSea
{
constexpr double Pi = 3.14159265358979323846, Rad = Pi / 180., FixedDt = 1. / 60.;
constexpr double SeaLimit = 50000., SectorWidth = 4000.;
constexpr int OuterSector = 12, ChartSize = 1024, ChartBytes = 2 * ChartSize * ChartSize, ZoneCount = 10;
static_assert((OuterSector + .5) * SectorWidth == SeaLimit);
constexpr int ShotCount = 12, ParticleCount = 256, AimCount = 48, StationCount = 9;
constexpr double UseRadius = .60, TraverseLimit = 55. * Rad, TraverseRate = 6. * Rad,
                 ElevationRate = 10. * Rad;
constexpr double MaxStep = .265, JumpSpeed = 4.38;
constexpr double GunTravel = .29, ReloadSeconds = 3.8;
constexpr double Gravity = 9.81, BallSpeed = 38., SwingSeconds = .62, PistolSeconds = 2.4,
                 RepairSeconds = 4.2;
struct Vec
{
    double x = 0, y = 0, z = 0;
    Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
    Vec operator*(double s) const { return {x * s, y * s, z * s}; }
    Vec operator/(double s) const { return *this * (1. / s); }
    double dot(Vec b) const { return x * b.x + y * b.y + z * b.z; }
    double length() const { return std::sqrt(dot(*this)); }
    Vec flat() const { return {x, y, 0}; }
    Vec left() const { return {-y, x, 0}; }
    Vec unit() const
    {
        double l = length();
        return l > 1.e-8 ? *this / l : Vec{1, 0, 0};
    }
};
struct Pose
{
    Vec p;
    double yaw = 0, pitch = 0, roll = 0;
    Vec scale{1, 1, 1};
    Vec vector(Vec v) const;
    Vec global(Vec local) const { return p + vector(local); }
    Vec local(Vec world) const;
};
struct Station
{
    Vec at;
    double facing = 0;
};
enum Place
{
    Walk = -1,
    Wheel = 0,
    Sheets = 1,
    Capstan = 2,
    FirstGun = 3,
    Patch = 9,
    Hatch,
    Pump,
    Angling,
    Locker,
    PlaceCount
};
enum Button
{
    Up = 1,
    Down = 2,
    Left = 4,
    Right = 8,
    Act = 16,
    Use = 32,
    Repair = 64,
    Run = 128,
    Release = 256,
    Restart = 512,
    EquipBlade = 1024,
    EquipPistol = 2048,
    EquipGlass = 4096,
    Strike = 8192,
    TrimAuto = 16384,
    SelectMast = 32768,
    Reef = 65536,
    Tack = 131072
};
enum Tool
{
    EmptyHands,
    Cutlass,
    Flintlock,
    Spyglass
};
enum Contact
{
    Miss,
    Sea,
    Coast,
    Us,
    Them,
    Practice
};
enum Notice
{
    Quiet,
    NeedStation,
    AnchorDown,
    AnchorUp,
    GunFired,
    Reloading,
    PirateHit,
    PirateLost,
    Grounded,
    Struck,
    Patched,
    Dry,
    Lost,
    Edge,
    Busy,
    NoWay,
    ShipContact,
    TargetHit,
    PistolFired,
    NeedHeadway,
    ComingAbout,
    NewTack,
    MissedStays,
    BracesFree,
    BracesSet,
    ShortSail,
    FullSail,
    BelowDeck,
    BackOnDeck,
    PumpDry,
    PumpClear,
    UseAbove,
    TakingWater,
    AbandonShip,
    FishOn,
    GotScale,
    GotMeal,
    FishGone,
    TooSoon,
    SuppliesFull,
    Hungry,
    BellEcho,
    CoolerFitted,
    Supplies,
    FoodEaten,
    SplashDown,
    LineReady,
    BackOnBoard,
    SwimCloser,
    ShoreReached
};
enum ParticleKind
{
    Gone,
    Chip,
    Foam,
    Smoke,
    Spark,
    Ember
};
double Clamp(double v, double low, double high);
double Ease(double a, double b, double x);
Vec Forward(double angle);
double Deck(double x, double y);
double Beam(double x);
Station Spot(int place);
Vec GunPivot(int g);
Vec PatchSpot(int zone);
Pose PatchMount(int zone);
constexpr double HoldDeck = -.72, LadderTime = 2.95;
Pose Breach(int zone);
double HoldWidth(double x);
bool InHold(Vec a, Vec b, double radius = .31);
double PumpAngle(double phase);
Pose PracticeTarget();
Pose IslandsAt(Vec world);
Vec IslandPoint(const Pose &group, Vec local);
double HammerBeat(double t);
bool Walkable(Vec p);

struct FloatAxis
{
    double value = 0, rate = 0;
};
struct Actor
{
    Pose pose{};
    Vec velocity;
    FloatAxis heave, wavePitch, waveRoll;
    double turn = 0, health = 100, flooding = 0, sink = 0, pitch = 0, roll = 0, pitchRate = 0, rollRate = 0,
           shudder = 0;
    int holes = 0, lastWound = -1, patches = 0;
    bool broken(int i) const { return (holes & (1 << i)) != 0; }
    bool destroyed = false;
    bool lost() const { return destroyed || flooding >= 1.; }
};
struct Round
{
    Vec p, velocity;
    double life = 0;
    bool hostile = false;
};
struct Particle
{
    Vec p, velocity;
    double life = 0, duration = 0, size = 0, angle = 0, tumble = 0;
    int type = Gone;
};
struct Sailor
{
    Vec foot{-2.10, 0, 2.04}, momentum;
    double facing = -2.64, gait = 0, moving = 0, work = 0, timer = 0, pushPhase = 0, effort = 0;
    double sprint = 0, vertical = 0, landing = 0, swing = 0, powder = 0, aimPitch = 0;
    bool airborne = false, bladeHit = false, scoped = false, below = false;
    double landSpeed = 0, stair = 0;
    double pistolKick = 0, pistolRate = 0;
    int cut = 0;
    bool nextCut = false;
    // Lower guard opens to Bori's right so the point clears the brim.
    double openGuard() const { return Ease(-.15, -.48, aimPitch); }
    double guardYaw() const { return -.19 - .49 * openGuard(); }
    double cutDuration() const { return cut == 1 ? .55 : cut == 2 ? .71 : SwingSeconds; }
    double cutPhase() const { return swing > 0. ? 1. - swing / cutDuration() : 0.; }
    double climb = 0, airBlend = 0, turnLean = 0, stepLift = 0, jumpBuffer = 0, actionBlend = 0;
    Tool tool = EmptyHands;
    int manned = Walk, destination = Walk, patch = -1;
};
// Outside the ship movement is integrated in world metres. Only the rig and
// the tie point of the line use ship coordinates, even when the ship rolls.
enum Passage
{
    Aboard,
    OverRail,
    Swimming,
    Climbing,
    OnLand
};
struct Lifeline
{
    Passage state = Aboard;
    Vec position, velocity, cleat, end, landing, catchAt, outward;
    double elapsed = 0, paid = 0, range = 0, pull = 0, request = 0, approach = 0;
    double stroke = 0, spray = 0, side = 0, heading = 0, headingAtExit = 0;
    bool ready = false;
};
struct Bilge
{
    double leaks[ZoneCount]{};
    double ingress = 0, discharge = 0, phase = 0, depth = 0, across = 0, along = 0, list = 0, bow = 0;
    int strokes = 0;
    double height(double x, double y) const { return HoldDeck + depth + x * along + y * across; }
};
enum Chapter
{
    FindShoal,
    ChartGate,
    ReadSeal,
    Fitted
};
enum Fishing
{
    Stowed,
    Casting,
    Waiting,
    Biting,
    Hauling,
    Landed
};
constexpr Vec GateSite{55., -1., 0.};
constexpr double SurveyRange = 42., BiteTime = 2.6, InspectTime = 4.8;
struct Expedition
{
    Chapter chapter = FindShoal;
    Fishing fishing = Stowed;
    double fishTime = 0, nextBite = 0, meal = 150., reveal = 0., survey = 0.;
    int food = 2, bites = 0, landed = 0, bells = 0;
    int capacity() const { return chapter == Fitted ? 6 : 3; }
};
struct Climate
{
    double waves = .64, wind = 6, cyclone = 0, current = .12;
};
// Angles are signed radians from the bow, positive to port. Yard angles
// describe the forward normal of the sail, measured from a squared yard.
constexpr double BraceLimit = 57. * Rad, ReefArea = .44;
struct SailTrim
{
    double main = -.26, fore = -.26, target = -.26, apparent = 0, apparentSpeed = 0, windFrom = 0;
    double efficiency = 0, heel = 0, lateral = 0, strain = 0;
    int group = 0, tack = 0;
    bool automatic = true;
    double tackTime = 0;
};
class Voyage
{
  public:
    const unsigned char *chart = nullptr;
    Actor ship, pirate;
    Sailor crew;
    Lifeline line;
    Climate wind;
    SailTrim trim;
    Bilge bilge;
    Expedition trip;
    Vec currentVelocity, waveOrigin;
    double clock = 0, spin = 0, canvas = 0, canvasGoal = 0, rudder = 0, anchor = 0, anchorGoal = 0, drive = 0;
    double reload[6]{}, aim[6]{}, elevation[6]{};
    double warning = 0, enemyReload = 0, enemyYaw = 0, enemyPitch = 0, flash = 0, enemyFlash = 0;
    int notice = Quiet, serial = 0, lastImpact = Miss, lastZone = -1;
    double messageTime = 0, lastDamage = 0, repairTime = 0, resetTime = 0, targetKick = 0;
    bool engaged = false;
    Vec lastPoint, locked, muzzle, enemyMuzzle;
    Round rounds[ShotCount]{};
    Particle pieces[ParticleCount]{};
    int weaponEvents = 0, hitEvents = 0, waterEvents = 0, enemyEvents = 0, swings = 0, pistolShots = 0,
        hammerHits = 0, practiceHits = 0;
    void reset(bool keepLog = false);
    double gateDistance() const { return (GateSite - ship.pose.p.flat()).length(); }
    bool atGate() const { return gateDistance() <= SurveyRange && anchor > .94; }
    Pose gate() const;
    Pose bell() const;
    double signal() const;
    void advance(double dt, int held, int pressed, int destination = Walk, Vec viewForward = {},
                 Vec viewEye = {});
    Station station(int place) const;
    int nearest() const;
    int wounds() const;
    bool inside() const;
    bool outside() const { return line.state != Aboard; }
    Vec ropeAt(double t) const;
    double floorAt(Vec p) const;
    double hatchOpen() const;
    double footing() const;
    Pose repairMount(int zone) const;
    Vec workSite(int zone) const;
    double speed() const { return ship.velocity.flat().length(); }
    double headway() const;
    double wakeSpeed() const { return Clamp(headway(), 0., speed()); }
    double steerage() const;
    double yardAngle(int yard) const;
    double sailHeight(int yard) const;
    double distance(Vec p, int channel = 0) const;
    double surface(Vec p, double future = 0) const;
    double windAngle() const { return spin - .52; }
    Round shot(int index) const;
    int predict(Vec *dots, int &count) const;
    Vec target() const;
    Pose carriagePose(int index, bool enemy = false) const;
    Pose gunPose(int index, bool enemy = false) const;
    Pose handTool() const;
    double kick(int index, bool enemy = false) const;

  private:
    double accumulator = 0, ramTimer = 0, boundaryTimer = 0, enemyRunout = 0;
    unsigned seed = 1341;
    bool resetHeld = false;
    int following = Walk;
    int taps = 0, approachKeys = 0, spare = 0, routeLength = 0, routeIndex = 0;
    Vec route[140]{};
    void step(int held, Vec viewForward);
    bool canMove(Vec a, Vec b) const;
    bool manualPath(Vec a, Vec b) const;
    bool plan(Vec destination);
    void expedition();
    void reel();
    void climbLadder();
    void flooding();
    void command(int destination);
    void input(int held, int pressed, int destination, Vec viewForward, Vec viewEye);
    void walk(int held, Vec viewForward);
    void moveFreely(int held, Vec viewForward);
    void jump(int held);
    void leaveShip(Vec step);
    void moveOutside(int held, Vec viewForward);
    void payLine();
    void board();
    void aimGun(double horizontal, double vertical);
    void mend();
    void wield(int pressed, Vec viewForward, Vec viewEye);
    void beginCut();
    void swingBlade();
    int toolTrace(Vec from, Vec to, Vec &point) const;
    void toolHit(int hit, Vec point, double harm);
    void handleBraces(int pressed);
    void trimSails(double side);
    void windForces();
    void sail();
    void resolveContacts();
    void floatActor(Actor &hull);
    void foundering(const Actor &hull);
    void damage(Actor &hull, Vec at, double amount, bool ram);
    void volley();
    void launch(Round r);
    int trace(Round &r, double dt, double future = 0) const;
    void fight();
    void particle(int type, Vec pos, Vec velocity, double size, double life);
    void burst(int type, Vec at, Vec direction, int count);
    void effects();
    void notify(int n, double seconds = 2.5);
    double random();
};
} // namespace FirstSea
