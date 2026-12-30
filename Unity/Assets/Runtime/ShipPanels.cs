using UnityEngine;

namespace Windward
{
    public sealed partial class ShipHud
    {
        void Options()
        {
            float x = width - 349;
            if (helm.Menu == "camera")
            {
                Panel(x, 90, 324, 361);
                for (int i = 0; i < Views.Length; ++i)
                    Button(x + 16 + 149 * (i % 2), 107 + 55 * (i / 2), 141, 47,
                           i == Orbit.Eyes ? "V   1인칭" : Views[i], ViewCommand - i, i == helm.View.Mode);
                Button(x + 16, 382, 290, 47, "닫기", Resume);
            }
            else
            {
                Panel(x, 90, 324, 195);
                for (int i = 0; i < 4; ++i)
                    Button(x + 16 + 149 * (i % 2), 107 + 55 * (i / 2), 141, 47, (i + 1) + "   " + Weathers[i],
                           (int)KeyCode.Alpha1 + i, helm.Sky == i);
                Button(x + 16, 217, 141, 47, "N   낮과 밤", (int)KeyCode.N);
                Button(x + 165, 217, 141, 47, helm.Cycle ? "T   시간 고정" : "T   시간 흐름", (int)KeyCode.T,
                       helm.Cycle);
            }
        }

        void AimMark()
        {
            bool pistol = s.Number("tool") == 2;
            if (!pistol && helm.View.Mode != Orbit.Eyes) return;
            Vector2 at = new Vector2(middle, height * .5f);
            art.Circle(at, 2.4f, 1.8f, Night, 16);
            art.Round(at.x - 2, at.y - 2, 4, 4, 2, Ivory);
            if (!pistol) return;
            float gap = 6.7f + 5 * Mathf.Max(0, s["pistolKick"]);
            art.Circle(at, gap, 2.6f, Night, 32);
            art.Circle(at, gap, 1.3f, Ivory, 32);
            for (int i = 0; i < 4; i++)
            {
                var dir = i == 0 ? Vector2.right : i == 1 ? Vector2.left : i == 2 ? Vector2.up : Vector2.down;
                var a = at + dir * (gap + 2);
                art.Line(a, a + dir * 6, 3.3f, Night);
                art.Line(a, a + dir * 6, 1.6f, Ivory);
            }
        }

        void Scope()
        {
            var centre = new Vector2(middle, height * .5f);
            float radius = height * .456f;
            var outer = Vector2.right;
            Color dark = new Color(.012f, .019f, .026f, .965f);
            for (int j = 1; j <= 96; j++)
            {
                float angle = j * Mathf.PI / 48;
                var next = new Vector2(Mathf.Cos(angle), Mathf.Sin(angle));
                art.Tri(centre + outer * radius, centre + outer * width, centre + next * radius, dark);
                art.Tri(centre + outer * width, centre + next * width, centre + next * radius, dark);
                outer = next;
            }
            art.Circle(centre, radius, 3, Sand, 96);
            for (int j = -4; j <= 4; j++)
            {
                Vector2 a = centre + Vector2.right * (j * 21);
                art.Line(a - Vector2.up * 4, a + Vector2.up * 4, 1.4f, Night);
            }
            art.Line(centre - Vector2.right * 108, centre + Vector2.right * 108, 1.3f, Night);
            Centre("망원경", 0, 41, width, 42, 22, Ivory);
        }

        void Pause()
        {
            art.Round(0, 0, width, height, 0, new Color(.01f, .033f, .045f, .52f));
            float top = height * .5f - 231;
            Panel(middle - 212, top, 424, 462, 23);
            art.Icon(12, middle, top + 48, 1.82f, Sand);
            Centre("보리의 항해  ·  1.0 알파", middle - 180, top + 76, 360, 44, 25, Ivory);
            Button(middle - 176, top + 134, 352, 50, helm.Reflections ? "수면 반사    켜짐" : "수면 반사    꺼짐",
                   ToggleMirror);
            Button(middle - 176, top + 195, 352, 50, helm.Audio ? "F2   효과음    켜짐" : "F2   효과음    꺼짐",
                   (int)KeyCode.F2);
            Button(middle - 176, top + 256, 352, 50, Screen.fullScreen ? "F11   창 모드" : "F11   전체 화면",
                   (int)KeyCode.F11);
            Button(middle - 176, top + 317, 352, 50, "게임 종료", QuitGame);
            Button(middle - 176, top + 378, 352, 52, "항해 계속하기", Resume, true);
        }

        void Sinking()
        {
            float top = height - 148;
            Panel(middle - 216, top, 432, 124);
            Centre("윈드워드호가 침몰하고 있습니다", middle - 202, top + 9, 404, 43, 19, Ivory);
            Button(middle - 188, top + 58, 376, 48, "R   구조 요청", (int)KeyCode.R, true);
        }

        void Chart()
        {
            float side = Mathf.Min(736, height - 112);
            float left = middle - (side + 378) * .5f;
            float top = (height - side) * .5f;
            chart = new Rect(left, top, side, side);
            art.Round(0, 0, width, height, 0, new Color(.013f, .025f, .063f, .64f));
            Panel(left - 16, top - 16, side + 407, side + 32, 22);
            art.Round(left, top, side, side, 11, new Color32(18, 61, 73, 255));
            float scale = side / (s.Atlas[0] * 2);
            for (int k = 1; k < 25; ++k)
            {
                float v = k * side / 25;
                Color line = k % 5 == 0 ? new Color32(119, 196, 191, 84) : new Color32(114, 191, 194, 33);
                art.Round(left + v, top, 1, side, 0, line);
                art.Round(left, top + v, side, 1, 0, line);
            }
            for (int i = 2; i < s.Atlas.Length; i += 4)
            {
                float r = Mathf.Clamp(s.Atlas[i + 3], .9f, 2.3f);
                float x = middle - 189 + s.Atlas[i] * scale, y = height * .5f - s.Atlas[i + 1] * scale;
                art.Round(x - r, y - r, r * 2, r * 2, r, new Color32(104, 176, 151, 221));
            }
            float degrees = s.Data[s.Ship + 3];
            var ship = new Vector2(s.Data[s.Ship], s.Data[s.Ship + 1]);
            var pos = chart.center + Vector2.Scale(ship, new Vector2(scale, -scale));
            var dir = new Vector2(Mathf.Cos(degrees), -Mathf.Sin(degrees));
            Vector2 lat = new Vector2(-dir.y, dir.x);
            if (helm.Mark.HasValue)
            {
                Vector2 point = chart.center + Vector2.Scale(helm.Mark.Value, new Vector2(scale, -scale));
                art.Line(pos, point, 1.3f, Sand);
                art.Circle(point, 9, 2, Sand);
                art.Round(point.x - 3, point.y - 3, 6, 6, 3, Sand);
            }
            art.Circle(pos, 15, 1.5f, Aqua);
            art.Tri(pos + dir * 13, pos - dir * 8 + lat * 7, pos - dir * 8 - lat * 7, Ivory);
            Hit(left, top, side, side, ChartPoint);
            float x0 = chart.xMax + 36;
            Label("바람의 군도", x0, top + 12, 306, 45, 31, Ivory);
            Label("100 × 100 km    ·    북쪽 ↑", x0, top + 69, 312, 32, 17, Aqua);
            art.Round(x0, top + 120, 307, 1, 0, Edge);
            Label("윈드워드호", x0, top + 148, 308, 31, 21, Sand);
            Label($"동서  {ship.x/1000:0.00} km      남북  {ship.y/1000:0.00} km", x0, top + 190, 335, 31, 16,
                  Mist);
            Label($"선수  {Heading(degrees)}      속도  {s["speed"]*1.94384f:0.0} kn", x0, top + 225, 318, 32, 16,
                  Mist);
            Label("항해 목표", x0, top + 309, 318, 32, 21, Sand);
            if (helm.Mark.HasValue)
            {
                Vector2 delta = helm.Mark.Value - ship;
                Label(Heading(Mathf.Atan2(delta.y, delta.x)) + "      " + Distance(delta.magnitude), x0, top + 352,
                      312, 34, 19, Ivory);
                Button(x0, top + 411, 307, 49, "목표 지우기", ClearPoint);
            }
            else
                Label("해도를 눌러 목적지 표시", x0, top + 352, 312, 34, 18, Mist);
            if (s.Number("chapter") == 1)
                Label("물비늘 석문    " + Distance(s["gateDistance"]), x0, top + 500, 312, 34, 18, Aqua);
            Button(x0, top + side - 67, 307, 53, "M    해도 닫기", Resume, true);
        }
    }
}
