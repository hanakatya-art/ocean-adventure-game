using UnityEngine;

namespace Windward
{
    public sealed partial class ShipHud
    {
        static readonly string[] Notices = {
            // Shared with the browser in the simulation's Notice order.
            "",
            "조금 더 가까이 다가가세요",
            "닻을 내립니다",
            "닻을 올립니다",
            "포탄 발사",
            "재장전 중",
            "해적선 명중",
            "해적선 격침",
            "암초와 충돌했습니다",
            "선체 피격",
            "판자를 덧대고 수리했습니다",
            "수리할 곳이 없습니다",
            "배가 침몰했습니다",
            "해역 경계에 도착했습니다",
            "장비를 사용 중입니다",
            "이동할 공간이 없습니다",
            "해적선과 충돌했습니다",
            "과녁 명중",
            "권총 발사",
            "닻을 올리고 옆바람에서 전진 속도를 내세요",
            "맞바람을 넘습니다 · 큰돛부터 전환",
            "반대편에서 바람을 받습니다",
            "뱃머리 돌리기를 멈췄습니다",
            "바람에 맞춰 돛을 돌립니다",
            "돛 방향을 고정했습니다",
            "강풍에 대비해 돛을 줄입니다",
            "돛을 모두 펼칩니다",
            "선창에 내려왔습니다",
            "갑판으로 올라왔습니다",
            "선창의 물을 다 뺐습니다",
            "물이 다시 샙니다 · F로 먼저 막으세요",
            "갑판에서 사용할 수 있습니다",
            "물이 차오릅니다 · F 수리 후 U 배수",
            "침몰 위험 · U 배수 펌프",
            "입질이 왔어요!",
            "은빛 비늘에 새겨진 암초를 해도에 옮겼습니다",
            "물고기 한 마리 · 식량 한 끼",
            "놓쳤어요 · 다음 입질을 기다리세요",
            "아직이에요 · 찌가 잠길 때 낚아채세요",
            "보관함이 가득 차 물고기를 놓아줬습니다",
            "식량 소진 · 물고기를 낚으면 다시 달릴 수 있어요",
            "종이 세 번 울리자 선창에서 자물쇠가 풀렸습니다",
            "보냉고 설치 완료 · 이제 여섯 끼를 보관할 수 있어요",
            "선창의 식량을 확인했습니다",
            "한 끼를 먹었습니다",
            "배 가까이 가면 구조줄이 내려옵니다",
            "줄을 잡을 수 있어요",
            "갑판으로 돌아왔습니다",
            "구조줄 가까이 헤엄쳐 가세요",
            "육지에 도착했습니다",
        };
        static readonly string[] Fishing = { "준비 중",        "줄 던지는 중",  "찌를 지켜보세요",
                                             "입질이 왔어요!", "끌어올리는 중", "은빛고기를 낚았습니다" };
        static readonly string[] Masts = { "두 돛", "큰돛", "앞돛" };
        static readonly string[] Arrows = { "↑", "↗", "→", "↘", "↓", "↙", "←", "↖" };

        void Objectives()
        {
            int chapter = s.Number("chapter");
            if (s.Is("flood") || s.Is("wounds"))
            {
                bool aboard = s.Location == Passage.Deck;
                Panel(25, 142, 312, aboard ? 104 : 56);
                Label("침수  " + Percent(s["flood"]) + "    파손  " + s.Number("wounds") + "곳", 44, 155, 279, 30,
                      17, Red);
                if (!aboard) return;
                Button(40, 193, 131, 39, "F   판자 수리", (int)KeyCode.F, s.Is("wounds"));
                Button(181, 193, 141, 39, "U   물 빼기", (int)KeyCode.U, !s.Is("wounds"));
            }
            else if (s.Location == Passage.Deck && !s.Is("engaged") && s.Station < 3 && !s.Is("tool") &&
                     s.Number("goal") < 0 && helm.View.CrewView)
            {
                Panel(25, 142, 312, 93);
                string title = chapter == 0   ? "비늘에 새겨진 지도"
                               : chapter == 1 ? "세 번 울리는 바다"
                               : chapter == 2 ? "선창의 자물쇠"
                                              : "보냉고 설치 완료";
                Label(title, 44, 155, 187, 27, 17, Sand);
                Label($"식량  {s["food"]}/{s["capacity"]}", 227, 155, 93, 27, 15, Mist, TextAnchor.MiddleRight);
                string task = chapter == 2 ? "보관함 열기" : chapter == 3 ? "식량 낚기" : "은빛고기 낚기";
                if (chapter == 1)
                {
                    task = s.Is("below")                          ? "갑판으로"
                           : s.Is("atGate") && s.Is("anchorGoal") ? "종을 살펴보기"
                           : s["gateDistance"] <= s["gateRange"]  ? "석문 앞에 정박"
                           : s.Is("anchorGoal")                   ? "닻 올리기"
                           : s["canvasGoal"] < .1f                ? s.Station == 1 ? "돛 펼치기" : "돛줄 잡기"
                                                                  : "석문  " + Distance(s["gateDistance"]);
                }
                Button(40, 188, 282, 34, "Enter    " + task, (int)KeyCode.Return);
            }
            if (s.Location != Passage.Deck) return;
            if (s.Station == 1 || s.Station == 0)
            {
                float x = width - 329;
                Panel(x, 94, 304, 189);
                Label($"큰돛 {s["braceMain"]:0}°     앞돛 {s["braceFore"]:0}°", x + 18, 106, 210, 30, 17, Sand);
                Label(Percent(s["efficiency"]), x + 200, 106, 85, 30, 17, Aqua, TextAnchor.MiddleRight);
                Button(x + 15, 146, 132, 38, s.Is("automatic") ? "Y   자동" : "Y   수동", (int)KeyCode.Y,
                       s.Is("automatic"));
                Button(x + 156, 146, 132, 38, "K   " + Masts[s.Number("mast")], (int)KeyCode.K);
                if (s.Station == 1)
                    Button(x + 15, 191, 132, 38,
                           Mathf.Abs(s["canvasGoal"] - .44f) < .01f ? "J   전개" : "J   돛 줄임", (int)KeyCode.J);
                else
                    Button(x + 15, 191, 132, 38, "6   돛 조절", (int)KeyCode.Alpha6);
                Button(x + 156, 191, 132, 38, s.Is("tack") ? "L   취소" : "L   풍상 전환", (int)KeyCode.L);
                string wind = s.Is("tack")                    ? "맞바람을 지나는 중"
                              : s["strain"] > .98f            ? "강풍 · 돛을 줄이세요"
                              : Mathf.Abs(s["windFrom"]) < 60 ? "맞바람 · 뱃머리를 틀어주세요"
                                                              : $"겉보기 바람  {s["apparentSpeed"]:0.0} m/s";
                Centre(wind, x, 236, 304, 31, 15, Ivory);
            }
            else if (s.Is("engaged") || s.Station >= 3 && s.Station <= 8)
            {
                float hp = s["enemyHp"], x = width - 302;
                Panel(x, 95, 277, 69);
                Label(hp <= 0 ? "해적선 격침" : "검은돛 해적선", x + 19, 103, 177, 32, 17, Ivory);
                Label($"{hp:0}", x + 169, 103, 90, 32, 17, Red, TextAnchor.MiddleRight);
                art.Round(x + 19, 141, 238, 6, 3, Dim);
                art.Round(x + 19, 141, 238 * Mathf.Clamp01(hp * .01f), 6, 3, Red);
            }
            if (helm.Mark.HasValue)
            {
                var delta = helm.Mark.Value - new Vector2(s.Data[s.Ship], s.Data[s.Ship + 1]);
                Panel(25, 259, 312, 46, 12);
                Centre("목표  " + Heading(Mathf.Atan2(delta.y, delta.x)) + "     " + Distance(delta.magnitude), 25,
                       259, 312, 46, 16, Aqua);
            }
        }

        void Markers()
        {
            if (s.Location != Passage.Deck || s.Is("airborne") || s.Is("below") || s.Is("tool") ||
                s.Station != -1 || s.Number("goal") >= 0)
                return;
            int nearby = s.Number("nearby");
            var centre = cam.WorldToViewportPoint(stage.Bori.position + Vector3.up);
            float unit = height / (2 * Mathf.Max(.1f, centre.z) * Mathf.Tan(.5f * cam.fieldOfView * Mathf.Deg2Rad));
            int placed = 0;
            for (int k = 0; k < s.Number("stationCount") && placed < 3; ++k)
            {
                int j = k == 0 && nearby >= 0 && nearby < 9 ? nearby : k == nearby ? 0 : k;
                Vector3 local = VoyageRenderer.Point(s.Data, s.Stations + j * 3);
                if (Vector3.Distance(local, VoyageRenderer.Point(s.Data, s.Body)) > 4.4f) continue;
                Vector3 point = cam.WorldToViewportPoint(stage.Boat.TransformPoint(local + Vector3.up * 1.32f));
                if (point.z < .15f) continue;
                float x = point.x * width, y = (1 - point.y) * height;
                if (x < 65 || x > width - 65 || y < 164 || y > height - 222 || (x < 360 && y < 271) ||
                    (Mathf.Abs(x - centre.x * width) < unit * .83f + 21 &&
                     Mathf.Abs(y - (1 - centre.y) * height) < unit * 1.1f + 21))
                    continue;
                int slot = j < 3 ? j : j < 6 ? 3 : 4;
                art.Round(x - 19, y - 19, 38, 38, 19, j == nearby ? Sand : InkBlue);
                art.Circle(new Vector2(x, y), 18.7f, 1.4f, Sand);
                art.Icon(slot, x, y, 1.03f, j == nearby ? Night : Sand);
                Hit(x - 23, y - 23, 46, 46, StationCommand - j);
                ++placed;
            }
        }

        void Context()
        {
            bool outside = s.Location != Passage.Deck;
            string msg = null, primary = null, secondary = null;
            var code = KeyCode.Space;
            int place = s.Station;
            if (outside)
            {
                float a = s.Is("paid") ? s["ropeBearing"] : s["shipBearing"];
                Vector3 forward = cam.transform.forward;
                int n = (Mathf.RoundToInt((Mathf.Atan2(forward.z, forward.x) - a) * 4 / Mathf.PI) + 8) % 8;
                string range = s.Is("paid") ? "구조줄  " + Distance(s["ropeDistance"])
                                            : "윈드워드호  " + Distance(s["shipRange"]);
                msg = Arrows[n] + "   " + range;
                if (s.Location == Passage.Jump)
                    msg = "바다로 뛰어드는 중";
                else if (s.Location == Passage.Climb)
                    msg = "줄을 타고 올라가는 중    " + Percent(s["boarding"]);
                else if (s.Is("ropeReady"))
                {
                    primary = "E   줄 잡기";
                    code = KeyCode.E;
                }
                else if (s.Location == Passage.Land)
                    msg = "섬 탐험    " + msg;
                else if (s["paid"] > .01f && s["paid"] < .99f)
                    msg += "   " + Percent(s["paid"]);
                else
                    msg = "수영    " + msg;
            }
            else if (s.Is("survey"))
            {
                msg = "종을 살펴보는 중   " + Percent(s["survey"]);
                code = KeyCode.Q;
                primary = "Q   중단";
            }
            else if (s.Number("goal") >= 0)
            {
                msg = Places[s.Number("goal")] + " 쪽으로 이동 중";
                secondary = "E   멈추기";
            }
            else if (place >= 0)
            {
                secondary = "E   놓기";
                switch (place)
                {
                case 0:
                    msg = s.Is("anchor")    ? "닻을 먼저 올리세요"
                          : !s.Is("canvas") ? "돛을 펼치세요"
                                            : $"A D   조타   {s["rudder"]*35:0}°     선회   {s["turn"]:0.0}°/초";
                    primary = "Space   키 중앙";
                    break;
                case 1:
                    msg = "W S   돛 크기     A D   방향     " + Percent(s["canvas"]);
                    primary = s["canvasGoal"] > .5f ? "Space   접기" : "Space   펼치기";
                    break;
                case 2:
                    msg = s.Is("anchorGoal") ? "닻 내리는 중" : "닻 올리는 중";
                    break;
                case 9:
                    msg = (s["progress"] < .36f   ? "판자를 대는 중"
                           : s["progress"] < .76f ? "못을 박는 중"
                                                  : "작업 마무리") +
                          "    " + Percent(s["progress"]);
                    break;
                case 10:
                    msg = s.Is("below") ? "갑판으로" : "선창으로";
                    secondary = null;
                    break;
                case 11:
                    msg = "펌프 작동 중    침수 " + Percent(s["flood"]);
                    break;
                case 12:
                    msg = Fishing[s.Number("fishing")];
                    if (s.Number("fishing") == 3) primary = "Space   낚아채기";
                    if (s.Number("fishing") == 5) primary = "Space   다시 던지기";
                    break;
                case 13:
                    msg = s.Number("chapter") == 2 ? "보냉고 설치 중" : $"식량  {s["food"]}/{s["capacity"]}끼";
                    break;
                default:
                    msg = $"{Places[place]}    A D   좌우  {s["aim"]:0.0}°    W S   높이  {s["elevation"]:0.0}°";
                    primary = s["reload"] > 0 ? $"장전   {s["reload"]:0.0}초" : "Space   발사";
                    break;
                }
            }
            else if (s.Is("tool"))
            {
                if (s.Number("tool") == 1 && s.Is("swing"))
                    msg = s.Number("cut") == 0   ? "가로 베기"
                          : s.Number("cut") == 1 ? "되받아 베기"
                                                 : "올려 베기";
                code = KeyCode.J;
                primary = s.Number("tool") == 1   ? "J   휘두르기"
                          : s.Number("tool") == 2 ? (s.Is("powder") ? $"장전  {s["powder"]:0.0}초" : "J   발사")
                          : s.Is("scoped")        ? "J   내리기"
                                                  : "J   살펴보기";
                secondary = "Q   넣기";
            }
            else if (s.Number("nearby") >= 0)
            {
                code = KeyCode.E;
                primary = "E   " + Places[s.Number("nearby")];
            }
            else if (s.Is("below"))
            {
                code = KeyCode.Return;
                primary = "보관함";
            }
            float bottom = height - (outside || s.Is("scoped") || EyesEquipped ? 28 : 111);
            float centre = EyesEquipped ? 190 : middle;
            if (primary != null || secondary != null)
            {
                float left = centre - ((primary == null ? 0 : 198) + (secondary == null ? 0 : 131)) * .5f;
                if (primary != null)
                {
                    Button(left, bottom - 47, 190, 47, primary, primary == "보관함" ? EnterHold : (int)code, true);
                    left += 198;
                }
                if (secondary != null)
                    Button(left, bottom - 47, 131, 47, secondary, (int)(s.Is("tool") ? KeyCode.Q : KeyCode.E));
                bottom -= 57;
            }
            if (msg == null) return;
            float w = Mathf.Clamp(msg.Length * 15 + 50, 228, 685);
            Panel(centre - w * .5f, bottom - 46, w, 46, 19);
            Centre(msg, centre - w * .5f, bottom - 46, w, 46, 17, Ivory);
        }

        void Alert()
        {
            if (s.Number("serial") != previousNotice)
            {
                previousNotice = s.Number("serial");
                messageUntil = s["time"] + 1.7f;
            }
            int id = s.Number("notice");
            string notice = s.Is("warning") ? $"해적선 포격 임박    {s["warning"]:0.0}초"
                                            : (s["time"] < messageUntil && id < Notices.Length ? Notices[id] : "");
            if (notice.Length == 0) return;
            float w = Mathf.Clamp(notice.Length * 16 + 50, 181, 682);
            Panel(middle - w * .5f, 111, w, 45, 18);
            Centre(notice, middle - w * .5f, 110, w, 45, 17, s.Is("warning") ? Red : Sand);
        }
    }
}
