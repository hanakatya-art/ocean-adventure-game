#include "SeaGameMode.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "SeaStage.h"

using namespace FirstSea;

namespace
{
struct FSeaBinding
{
    FKey Key;
    int32 Bit;
};
int Bearing(double Angle)
{
    return (450 - FMath::RoundToInt(Angle / Rad)) % 360;
}
struct FChartFrame
{
    float X, Y, Size;
    explicit FChartFrame(float W, float H)
    {
        Size = FMath::Max(80.f, FMath::Min(W - 36.f, H - 132.f));
        X = (W - Size) * .5f;
        Y = (H - Size) * .5f;
    }
};
} // namespace
struct FSeaRuntime
{
    Voyage Game;
    FirstSeaUE::FSeaStage Scene;
    FirstSeaUE::FWeather Presets[4]{}, Weather;
    View Camera{};
    double Zoom = 1., Tilt = 0., Pan = 0., Minutes = 840;
    int32 Mode = 0, Forecast = 0, ScaleIndex = 0;
    bool Ready = false, Cycle = false, Paused = false, Chart = false, Hidden = false, HasMark = false;
    Vec Mark;
    double ChartWidth() const
    {
        constexpr double Scales[] = {500., 6000., 24000., 2 * SeaLimit};
        return Scales[ScaleIndex];
    }
    Vec ChartCentre() const
    {
        const double Limit = SeaLimit - ChartWidth() * .5;
        return {Clamp(Game.ship.pose.p.x, -Limit, Limit), Clamp(Game.ship.pose.p.y, -Limit, Limit)};
    }
    void SetMode(int32 Next, bool Always = true)
    {
        if (Always || Mode != Next)
        {
            Pan = Tilt = 0.;
            Zoom = 1.;
        }
        Mode = Next;
        if (Next == 8)
        {
            Minutes = 1060;
            Cycle = false;
        }
    }
    void Input(APlayerController &PC, double Dt)
    {
        const auto Tap = [&](const FKey &Key) { return PC.WasInputKeyJustPressed(Key); };
        const auto DownNow = [&](const FKey &Key) { return PC.IsInputKeyDown(Key); };
        if (Tap(EKeys::M) && !Paused)
        {
            Chart = !Chart;
            PC.bShowMouseCursor = Chart;
            if (Chart)
                PC.SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
            else
                PC.SetInputMode(FInputModeGameOnly());
        }
        if (Tap(EKeys::P) && !Chart) Paused = !Paused;
        if (Chart)
        {
            if (Tap(EKeys::MouseScrollUp)) ScaleIndex = FMath::Max(0, ScaleIndex - 1);
            if (Tap(EKeys::MouseScrollDown)) ScaleIndex = FMath::Min(3, ScaleIndex + 1);
            if (Tap(EKeys::RightMouseButton)) HasMark = false;
            if (Tap(EKeys::LeftMouseButton))
            {
                float MX = 0, MY = 0;
                int W = 0, H = 0;
                PC.GetViewportSize(W, H);
                const FChartFrame Map{float(W), float(H)};
                if (PC.GetMousePosition(MX, MY) && MX >= Map.X && MX <= Map.X + Map.Size && MY >= Map.Y &&
                    MY <= Map.Y + Map.Size)
                {
                    Mark = ChartCentre() +
                           Vec{(MX - Map.X) / Map.Size - .5, .5 - (MY - Map.Y) / Map.Size} * ChartWidth();
                    HasMark = true;
                }
            }
            return;
        }
        if (Paused) return;
        if (Tap(EKeys::C)) SetMode(Mode >= 7 ? 0 : Mode + 1);
        if (Tap(EKeys::V)) Mode = Mode == EyesMode ? 0 : EyesMode;
        if (Tap(EKeys::B)) SetMode(Mode == 8 ? 0 : 8);
        if (Tap(EKeys::Zero)) SetMode(0);
        if (Tap(EKeys::H)) Hidden = !Hidden;
        if (Tap(EKeys::T)) Cycle = !Cycle;
        if (Tap(EKeys::N))
        {
            Minutes = (Minutes >= 1080 || Minutes < 360) ? 840 : 1320;
            Cycle = false;
        }
        if (Cycle) Minutes = std::fmod(Minutes + 12. * Dt, 1440.);
        static const FKey ForecastKeys[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
        for (int I = 0; I < 4; I++)
            if (Tap(ForecastKeys[I])) Forecast = I;
        Weather.Blend(Presets[Forecast], Dt);
        Game.wind = Weather.Physics;
        const bool CrewView = Mode == 0 || Mode == EyesMode;
        const double MinZoom = CrewView ? .66 : .47, MaxZoom = CrewView ? 1.55 : 2.35;
        if (Tap(EKeys::MouseScrollUp)) Zoom = Clamp(Zoom * .89, MinZoom, MaxZoom);
        if (Tap(EKeys::MouseScrollDown)) Zoom = Clamp(Zoom / .89, MinZoom, MaxZoom);
        if (Mode == EyesMode || DownNow(EKeys::RightMouseButton) || Game.crew.scoped ||
            Game.crew.tool == Flintlock || Game.crew.tool == Cutlass)
        {
            float DX = 0, DY = 0;
            PC.GetInputMouseDelta(DX, DY);
            double Speed = Game.crew.scoped ? .27 * Zoom : Game.crew.tool == Flintlock ? .72 : 1.;
            Pan -= DX * .006 * Speed;
            Tilt = Clamp(Tilt - DY * .0045 * Speed, -.82, 1.19);
        }
        const FSeaBinding Keys[] = {{EKeys::W, Up},
                                    {EKeys::Up, Up},
                                    {EKeys::S, Down},
                                    {EKeys::Down, Down},
                                    {EKeys::A, Left},
                                    {EKeys::Left, Left},
                                    {EKeys::D, Right},
                                    {EKeys::Right, Right},
                                    {EKeys::LeftShift, Run},
                                    {EKeys::RightShift, Run},
                                    {EKeys::SpaceBar, Act},
                                    {EKeys::Q, Release},
                                    {EKeys::R, Restart},
                                    {EKeys::E, Use},
                                    {EKeys::F, Repair},
                                    {EKeys::Z, EquipBlade},
                                    {EKeys::X, EquipPistol},
                                    {EKeys::G, EquipGlass},
                                    {EKeys::J, Game.crew.manned == Sheets ? Reef : Strike},
                                    {EKeys::Y, TrimAuto},
                                    {EKeys::K, SelectMast},
                                    {EKeys::L, Tack}};
        int Held = 0, Press = 0, Goal = Walk;
        for (const auto &Key : Keys)
        {
            if (Tap(Key.Key)) Press |= Key.Bit;
            if (DownNow(Key.Key)) Held |= Key.Bit;
        }
        if (Tap(EKeys::LeftMouseButton))
        {
            if (Game.crew.tool != EmptyHands)
                Press |= Strike;
            else if ((Game.crew.manned >= FirstGun && Game.crew.manned < StationCount) ||
                     Game.crew.manned == Angling)
                Press |= Act;
            else if (Game.crew.manned == Walk && Game.nearest() >= 0)
                Press |= Use;
        }
        if (Tap(EKeys::Five)) Goal = Wheel;
        if (Tap(EKeys::Six)) Goal = Sheets;
        if (Tap(EKeys::Seven)) Goal = Capstan;
        if (Tap(EKeys::Eight)) Goal = FirstGun + 1;
        if (Tap(EKeys::Nine)) Goal = FirstGun + 4;
        if (Tap(EKeys::O)) Goal = Hatch;
        if (Tap(EKeys::U)) Goal = Pump;
        if (Tap(EKeys::I)) Goal = Angling;
        if (Tap(EKeys::Enter)) Goal = Locker;
        if (Goal >= 0 || (Press & Repair)) SetMode(Mode == EyesMode ? EyesMode : 0);
        if (Mode != EyesMode && (Press & (EquipBlade | EquipPistol | EquipGlass))) SetMode(0, false);
        const View Look = DeckView(Game, Mode, Pan, Tilt, Zoom);
        const double Previous = Game.clock;
        Game.advance(Dt, Held, Press, Goal, (Look.focus - Look.eye).unit(), Look.eye);
        if (Game.clock < Previous)
        {
            SetMode(0);
            HasMark = false;
        }
    }
};
ASeaGameMode::ASeaGameMode()
{
    DefaultPawnClass = ASeaPilot::StaticClass();
    HUDClass = ASeaHUD::StaticClass();
}
ASeaPilot::ASeaPilot()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Scene")));
    ViewCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("VoyageCamera"));
    ViewCamera->SetupAttachment(GetRootComponent());
    ViewCamera->bUsePawnControlRotation = false;
    ViewCamera->bConstrainAspectRatio = false;
    ViewCamera->bOverrideAspectRatioAxisConstraint = true;
    ViewCamera->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
}
void ASeaPilot::BeginPlay()
{
    Super::BeginPlay();
    SetActorTransform(FTransform::Identity);
    State = MakeShared<FSeaRuntime>();
    auto &S = *State;
    S.Ready = S.Scene.Load(this, S.Game, S.Presets);
    if (!S.Ready)
    {
        UE_LOG(LogTemp, Error, TEXT("FirstSea data unavailable. Check FirstSea and GeneratedSea assets."));
        return;
    }
    S.Weather = S.Presets[0];
    if (auto *PC = Cast<APlayerController>(GetController()))
    {
        PC->SetInputMode(FInputModeGameOnly());
        PC->SetViewTarget(this);
    }
}
void ASeaPilot::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (!State || !State->Ready) return;
    auto *PC = Cast<APlayerController>(GetController());
    if (!PC) return;
    FSeaRuntime &S = *State;
    S.Input(*PC, Clamp(Seconds, 0., .5));
    if ((S.Paused || S.Chart) && S.Camera.fov > 0.) return;
    S.Camera = DeckView(S.Game, S.Mode, S.Pan, S.Tilt, S.Zoom);
    const auto &Eye = S.Camera;
    const FVector ForwardView = FirstSeaUE::Point(Eye.focus - Eye.eye);
    ViewCamera->SetWorldLocationAndRotation(FirstSeaUE::Point(Eye.eye), ForwardView.Rotation());
    int W = 0, H = 0;
    PC->GetViewportSize(W, H);
    const double Aspect = H > 0 ? double(W) / H : 16. / 9.;
    ViewCamera->SetFieldOfView(
        float(2. * std::atan(std::tan(Eye.fov * Rad * .5) * FMath::Max(Aspect, Eye.minAspect)) / Rad));
    S.Scene.Render(S.Game, Eye, S.Weather, S.Minutes, S.Mode);
}

void ASeaHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner) return;
    const auto *Pilot = Cast<ASeaPilot>(PlayerOwner->GetPawn());
    const FSeaRuntime *S = Pilot ? Pilot->GetSea() : nullptr;
    if (!S) return;
    const FLinearColor Navy(.005f, .025f, .045f, .91f), Gold(1.f, .69f, .31f), Mint(.22f, .84f, .66f),
        Red(1.f, .29f, .17f);
    const float W = float(Canvas->SizeX), H = float(Canvas->SizeY);
    auto Label = [&](const FString &Text, float X, float Y, FLinearColor Color = FLinearColor::White,
                     float Scale = 1.f) { DrawText(Text, Color, X, Y, GEngine->GetMediumFont(), Scale); };
    if (!S->Ready)
    {
        Label(TEXT("First Sea - Missing model or materials. Check the Output Log."), 20, 35, Red);
        return;
    }
    const auto &G = S->Game;
    const auto &Crew = G.crew;
    const Vec Ship = G.ship.pose.p;
    if (S->Chart)
    {
        const FChartFrame Frame(W, H);
        const double Span = S->ChartWidth();
        const auto Center = S->ChartCentre();
        auto Screen = [&](Vec P) {
            return FVector2D(Frame.X + Frame.Size * (.5 + (P.x - Center.x) / Span),
                             Frame.Y + Frame.Size * (.5 - (P.y - Center.y) / Span));
        };
        auto Inside = [&](Vec P) {
            return std::abs(P.x - Center.x) < Span * .5 && std::abs(P.y - Center.y) < Span * .5;
        };
        auto Dot = [&](Vec P, FLinearColor Color, float Size) {
            const auto At = Screen(P);
            if (Inside(P)) DrawRect(Color, float(At.X) - Size * .5f, float(At.Y) - Size * .5f, Size, Size);
        };
        DrawRect(Navy, 0, 0, W, H);
        DrawRect(FLinearColor(.014f, .057f, .087f), Frame.X, Frame.Y, Frame.Size, Frame.Size);
        const float End = Frame.Size + Frame.X, Bottom = Frame.Size + Frame.Y;
        const FLinearColor Grid(.15f, .31f, .34f, .4f);
        for (int I = 0; I <= 10; I++)
        {
            float T = Frame.Size * I * .1f;
            DrawLine(Frame.X + T, Frame.Y, Frame.X + T, Bottom, Grid);
            DrawLine(Frame.X, Frame.Y + T, End, Frame.Y + T, Grid);
        }
        if (Span <= 500.)
        {
            constexpr int N = 144;
            for (int J = 0; J < N; J++)
                for (int I = 0; I < N; I++)
                {
                    Vec P = Center + Vec{(I + .5) / N - .5, (J + .5) / N - .5} * Span;
                    const double Depth = G.distance(P);
                    if (Depth > 9) continue;
                    Dot(P, Depth > 0 ? FLinearColor(.031f, .28f, .31f) : Gold, Frame.Size / N + 1.f);
                }
        }
        else
        {
            for (int J = -OuterSector; J <= OuterSector; J++)
                for (int I = -OuterSector; I <= OuterSector; I++)
                    Dot(IslandsAt({I * SectorWidth, J * SectorWidth}).p, Gold, 3.f);
        }
        if (!G.pirate.lost() && Span < 10000.) Dot(G.pirate.pose.p, Red, 6);
        if (G.trip.chapter > FindShoal) Dot(GateSite, Mint, 7);
        Dot(Ship, Mint, 8);
        const auto At = Screen(Ship), Nose = Screen(Ship + Forward(G.ship.pose.yaw) * (Span * .025));
        DrawLine(float(At.X), float(At.Y), float(Nose.X), float(Nose.Y), Mint, 3);
        if (S->HasMark)
        {
            Dot(S->Mark, Gold, 9);
            const auto Goal = Screen(S->Mark);
            if (Inside(S->Mark)) DrawLine(float(At.X), float(At.Y), float(Goal.X), float(Goal.Y), Gold, 1);
        }
        Label(FString::Printf(TEXT("항해도    %.1f km    ·    100 km x 100 km"), Span * .001), Frame.X,
              Frame.Y - 34, Gold);
        Label(TEXT("휠 확대    클릭 목적지    우클릭 삭제    M 닫기"), Frame.X, Bottom + 14);
        Label(TEXT("N"), End - 24, Frame.Y + 6, Gold);
        return;
    }
    if (S->Paused || G.ship.sink > .96)
    {
        DrawRect(Navy, W * .5f - 152, H * .5f - 38, 304, 76);
        Label(S->Paused ? TEXT("일시정지    P 계속하기") : TEXT("침몰    R 다시 출항"), W * .5f - 112,
              H * .5f - 9, Gold, 1.18f);
        return;
    }
    if (S->Hidden) return;
    if ((Crew.tool == Flintlock || Crew.scoped) && (S->Mode == 0 || S->Mode == EyesMode))
    {
        if (Crew.scoped)
        {
            float Radius = FMath::Min(W, H) * .466f;
            for (int I = 0; I < 160; I++)
            {
                float Top = I * H / 160.f, Y = Top - H * .5f;
                float Width = W * .5f - FMath::Sqrt(FMath::Max(0.f, Radius * Radius - Y * Y));
                DrawRect(Navy, 0, Top, Width, H / 160.f + 1.f);
                DrawRect(Navy, W - Width, Top, Width, H / 160.f + 1.f);
            }
        }
        DrawLine(W * .5f - 9, H * .5f, W * .5f + 9, H * .5f, Gold, 1.5f);
        DrawLine(W * .5f, H * .5f - 9, W * .5f, H * .5f + 9, Gold, 1.5f);
    }
    DrawRect(Navy, 18, 16, 312, 104);
    Label(FString::Printf(TEXT("윈드워드호    %.0f / 100     %03d°    %.1f kn"), G.ship.health,
                          Bearing(G.ship.pose.yaw), G.speed() * 1.94384),
          32, 24, Gold);
    DrawRect(Mint, 32, 49, float(G.ship.health) * 2.83f, 4);
    Label(FString::Printf(TEXT("돛 %.0f%%    닻 %.0f%%    파손 %d    침수 %.0f%%"), G.canvas * 100,
                          G.anchor * 100, G.wounds(), G.ship.flooding * 100),
          32, 61);
    Label(FString::Printf(TEXT("%02d:%02d    바람 %.1f m/s    해류 %.1f m/s"), int(S->Minutes) / 60,
                          int(S->Minutes) % 60, G.wind.wind, G.currentVelocity.length()),
          32, 87);
    if (S->HasMark)
    {
        Vec Way = (S->Mark - Ship).flat();
        Label(FString::Printf(TEXT("목적지   %03d°    %.2f km"), Bearing(std::atan2(Way.y, Way.x)),
                              Way.length() / 1000),
              32, 134, Gold);
    }
    if (!G.ship.lost() && S->Mode == 0 && !G.engaged)
    {
        const auto &Trip = G.trip;
        FString Objective;
        if (Trip.chapter == FindShoal)
            Objective = TEXT("I 은빛고기 낚기");
        else if (Trip.chapter == ChartGate)
        {
            const auto Course = GateSite - Ship;
            if (G.atGate())
                Objective = Trip.survey > 0.
                                ? FString::Printf(TEXT("종소리   %.0f%%"), Trip.survey / InspectTime * 100.)
                                : FString(TEXT("G 종을 살펴보기"));
            else if (G.gateDistance() <= SurveyRange)
                Objective = TEXT("7 석문 앞에 정박");
            else
                Objective = FString::Printf(TEXT("물비늘 석문  %03d°  %.0f m"),
                                            Bearing(std::atan2(Course.y, Course.x)), G.gateDistance());
        }
        else
            Objective = Trip.chapter == ReadSeal ? TEXT("Enter 선창 보관함 열기") : TEXT("보냉고 설치 완료");
        DrawRect(Navy, 18, 194, 312, 35);
        Label(FString::Printf(TEXT("식량 %d / %d     %s"), Trip.food, Trip.capacity(), *Objective), 32, 202,
              Mint);
    }
    if (G.warning > 0)
        Label(FString::Printf(TEXT("해적선 포격   %.1f초"), G.warning), W * .5f - 80, 42, Red);
    else if (G.notice != Quiet)
    {
        static const TCHAR *Notes[] = {TEXT(""),
                                       TEXT("장비에 더 가까이 가세요"),
                                       TEXT("닻 내리기"),
                                       TEXT("닻 올리기"),
                                       TEXT("발사"),
                                       TEXT("재장전 중"),
                                       TEXT("해적선 명중"),
                                       TEXT("해적선 격침"),
                                       TEXT("암초 충돌"),
                                       TEXT("선체 피격"),
                                       TEXT("수리 완료"),
                                       TEXT("수리할 곳이 없습니다"),
                                       TEXT("침몰"),
                                       TEXT("해역 경계"),
                                       TEXT("사용 중"),
                                       TEXT("통로가 막혔습니다"),
                                       TEXT("해적선 충돌"),
                                       TEXT("과녁 명중"),
                                       TEXT("권총 발사"),
                                       TEXT("바람이 앞쪽에서 올 때 속도를 내세요"),
                                       TEXT("맞바람을 넘습니다"),
                                       TEXT("반대편에서 바람을 받습니다"),
                                       TEXT("풍상 전환 중단"),
                                       TEXT("돛 자동 조절"),
                                       TEXT("돛 수동 조절"),
                                       TEXT("돛 줄이기"),
                                       TEXT("돛 모두 펼치기"),
                                       TEXT("선창에 내려왔습니다"),
                                       TEXT("갑판으로 올라왔습니다"),
                                       TEXT("배수 완료"),
                                       TEXT("누수를 막으세요"),
                                       TEXT("갑판에서 사용하세요"),
                                       TEXT("침수 중 · F 수리  U 배수"),
                                       TEXT("침몰 위험 · U 펌프"),
                                       TEXT("입질이 왔어요!"),
                                       TEXT("비늘의 무늬를 해도에 옮겼습니다"),
                                       TEXT("식량 한 끼 획득"),
                                       TEXT("놓쳤어요 · 다음 입질을 기다리세요"),
                                       TEXT("찌가 잠길 때 낚아채세요"),
                                       TEXT("보관함이 가득 찼습니다"),
                                       TEXT("식량 소진 · I 낚시"),
                                       TEXT("종소리에 선창의 자물쇠가 풀렸습니다"),
                                       TEXT("보냉고 설치 완료 · 식량 여섯 끼"),
                                       TEXT("식량을 확인했습니다"),
                                       TEXT("한 끼를 먹었습니다")};
        static_assert(UE_ARRAY_COUNT(Notes) == FoodEaten + 1);
        if (G.notice >= 0 && G.notice < int(UE_ARRAY_COUNT(Notes)))
            Label(Notes[G.notice], W * .5f - 65, 42, Gold);
    }
    FString Action = TEXT("O 선창   U 배수   F 수리   Space 점프   Z 검   X 권총   G 망원경   M 해도");
    if (Crew.destination >= 0)
        Action = TEXT("이동 중   E 취소");
    else if (Crew.manned == Wheel)
        Action = TEXT("A D 조타   Space 중앙   E 놓기");
    else if (Crew.manned == Sheets)
    {
        const auto &Trim = G.trim;
        Action = TEXT("A D 방향   W S 크기   Y 자동   K 돛 선택   J 돛 줄임   L 풍상 전환   E 놓기");
        Label(FString::Printf(TEXT("%s   %s   큰돛 %+.0f°   앞돛 %+.0f°   권장 %+.0f°   효율 %.0f%%"),
                              Trim.automatic ? TEXT("자동") : TEXT("수동"),
                              Trim.group == 0   ? TEXT("두 돛")
                              : Trim.group == 1 ? TEXT("큰돛")
                                                : TEXT("앞돛"),
                              Trim.main / Rad, Trim.fore / Rad, Trim.target / Rad, 100. * Trim.efficiency),
              32, 164, Gold);
    }
    else if (Crew.manned == Capstan)
        Action = TEXT("닻 조작 중");
    else if (Crew.manned == Patch)
        Action = FString::Printf(TEXT("선체 수리   %.0f%%    E 중단"), 100. * G.repairTime);
    else if (Crew.manned == Hatch)
        Action = TEXT("사다리 이동 중");
    else if (Crew.manned == Pump)
        Action = FString::Printf(TEXT("배수 중   수심 %.0f cm   E 중단"), G.bilge.depth * 100.);
    else if (Crew.manned == Angling)
        Action = G.trip.fishing == Biting    ? TEXT("지금!   Space 낚아채기")
                 : G.trip.fishing == Landed  ? TEXT("Space 다시 던지기   E 놓기")
                 : G.trip.fishing == Hauling ? TEXT("끌어올리는 중")
                                             : TEXT("찌를 지켜보세요   E 놓기");
    else if (Crew.manned == Locker)
        Action = G.trip.chapter == ReadSeal ? TEXT("보냉고 설치 중") : TEXT("식량 확인 중");
    else if (Crew.below)
        Action = FString::Printf(TEXT("선창 수심 %.0f cm   F 수리   U 펌프   O 갑판"), G.bilge.depth * 100.);
    else if (Crew.manned >= FirstGun && Crew.manned < StationCount)
    {
        const int Index = Crew.manned - FirstGun;
        Action = FString::Printf(TEXT("A D %.1f°   W S %.1f°   Space 발사   재장전 %.1f초   E 놓기"),
                                 G.aim[Index] / Rad, G.elevation[Index] / Rad, G.reload[Index]);
    }
    else if (Crew.tool != EmptyHands)
        Action = TEXT("클릭 / J 사용   Q 넣기");
    else if (G.nearest() >= 0)
        Action = TEXT("E 장비 사용   Shift 달리기   Space 점프");
    const float LeftEdge = FMath::Max(0.f, W * .5f - 263);
    DrawRect(Navy, LeftEdge, H - 80, 526, 66);
    Label(Action, LeftEdge + 15, H - 70, Gold);
    Label(TEXT("5 조타륜   6 돛   7 닻   8 좌현포   9 우현포   F 수리   C 시점   V 1인칭"), LeftEdge + 15,
          H - 43);
}
