using System;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.UI;

namespace Windward
{
    // The canvas has one logical coordinate system for rendering, hit-testing
    // and chart waypoints. The Korean font is bundled for offline desktops.
    public sealed partial class ShipHud : IDisposable
    {
        static Color32 InkBlue => new Color32(7, 28, 42, 246);
        static Color32 Dim => new Color32(20, 48, 61, 235);
        static Color32 Night => new Color32(10, 27, 36, 255);
        static Color32 Ivory => new Color32(255, 247, 226, 255);
        static Color32 Sand => new Color32(255, 211, 137, 255);
        static Color32 Aqua => new Color32(121, 225, 211, 255);
        static Color32 Mist => new Color32(185, 211, 218, 255);
        static Color32 Red => new Color32(255, 139, 103, 255);
        static Color32 Edge => new Color32(225, 211, 172, 92);
        const int SkyMenu = -1, CameraMenu = -2, Resume = -3, ToggleMirror = -4, ChartPoint = -5, ClearPoint = -6,
                  EnterHold = -7, QuitGame = -8, ViewCommand = -20, StationCommand = -50;
        readonly Helm helm;
        readonly Camera cam;
        readonly VoyageRenderer stage;
        readonly Canvas canvas;
        readonly VoyageState s;
        readonly RectTransform panel;
        readonly Ink art;
        readonly Font font;
        readonly List<Text> labels = new List<Text>();
        readonly List<(Rect box, int key)> hits = new List<(Rect, int)>();
        int labelIndex;
        float width, height, pixel, middle;
        const float Depth = .25f;
        Rect chart;
        int previousNotice = -1;
        float messageUntil;

        public ShipHud(VoyageRenderer renderer, Helm controls)
        {
            stage = renderer;
            helm = controls;
            cam = renderer.Camera;
            s = renderer.State;
            font = Resources.Load<Font>("Fonts/NotoSansKR-Bold");
            if (font == null) throw new InvalidOperationException("한글 글꼴이 없습니다.");
            var root = new GameObject("Nautical instruments", typeof(RectTransform), typeof(Canvas));
            root.layer = 5;
            panel = root.GetComponent<RectTransform>();
            if (!Application.isPlaying) panel.SetParent(renderer.Root, false);
            canvas = root.GetComponent<Canvas>();
            canvas.renderMode = Application.isPlaying ? RenderMode.ScreenSpaceOverlay : RenderMode.WorldSpace;
            canvas.worldCamera = cam;
            canvas.sortingOrder = 100;
            var go = new GameObject("Instruments", typeof(RectTransform), typeof(CanvasRenderer), typeof(Ink));
            go.layer = 5;
            art = go.GetComponent<Ink>();
            Place(art.rectTransform);
            art.raycastTarget = false;
        }

        void Place(RectTransform item)
        {
            item.SetParent(panel, false);
            item.anchorMin = item.anchorMax = item.pivot = new Vector2(0, 1);
            item.anchoredPosition = Vector2.zero;
        }

        public void Dispose()
        {
            if (panel) SeaKit.Release(panel.gameObject);
        }

        void Label(string value, float x, float y, float w, float h, int size, Color color,
                   TextAnchor align = TextAnchor.MiddleLeft)
        {
            if (string.IsNullOrEmpty(value)) return;
            if (labelIndex == labels.Count)
            {
                var go = new GameObject("Label", typeof(RectTransform), typeof(CanvasRenderer), typeof(Text));
                go.layer = 5;
                var t = go.GetComponent<Text>();
                labels.Add(t);
                Place(t.rectTransform);
                t.font = font;
                t.raycastTarget = false;
                t.supportRichText = false;
                t.horizontalOverflow = HorizontalWrapMode.Overflow;
                t.verticalOverflow = VerticalWrapMode.Overflow;
                t.rectTransform.localScale = Vector3.one * .5f;
            }
            var text = labels[labelIndex++];
            text.enabled = true;
            text.rectTransform.anchoredPosition = new Vector2(x, -y);
            text.rectTransform.sizeDelta = new Vector2(w, h) * 2;
            text.fontSize = size * 2;
            text.alignment = align;
            text.color = color;
            text.text = value;
        }

        void Centre(string text, float x, float y, float w, float h, int size,
                    Color tint) => Label(text, x, y, w, h, size, tint, TextAnchor.MiddleCenter);

        void Panel(float x, float y, float w, float h, float r = 17)
        {
            art.Round(x, y + 3, w, h, r, new Color(0, .034f, .059f, .21f));
            art.Round(x, y, w, h, r, Edge);
            art.Round(x + 1, y + 1, w - 2, h - 2, r - 1, InkBlue);
        }

        void Button(float x, float y, float w, float h, string title, int code, bool primary = false)
        {
            art.Round(x, y, w, h, 10, primary ? Sand : Dim);
            Centre(title, x, y - 1, w, h, 16, primary ? Night : Ivory);
            Hit(x, y, w, h, code);
        }

        void Hit(float x, float y, float w, float h, int code) => hits.Add((new Rect(x, y, w, h), code));

        public bool Click(float x, float y)
        {
            Vector2 p = new Vector2(x, y) / pixel;
            for (int i = hits.Count - 1; i >= 0; --i)
            {
                var hit = hits[i];
                if (!hit.box.Contains(p)) continue;
                int code = hit.key;
                if (code >= 0)
                    helm.Command((KeyCode)code);
                else if (code == SkyMenu)
                    helm.Menu = helm.Menu == "weather" ? null : "weather";
                else if (code == CameraMenu)
                    helm.Menu = helm.Menu == "camera" ? null : "camera";
                else if (code == Resume)
                    helm.Menu = null;
                else if (code == ToggleMirror)
                    helm.Reflections = !helm.Reflections;
                else if (code == EnterHold)
                    helm.Order(13);
                else if (code == QuitGame)
                    Application.Quit();
                else if (code == ChartPoint)
                {
                    Vector2 delta = p - chart.center;
                    helm.Mark = new Vector2(delta.x, -delta.y) * (2 * s.Atlas[0] / chart.width);
                }
                else if (code == ClearPoint)
                    helm.Mark = null;
                else if (code <= StationCommand)
                    helm.Order(StationCommand - code);
                else if (code <= ViewCommand)
                {
                    helm.Look(ViewCommand - code);
                    helm.Menu = null;
                }
                return true;
            }
            return false;
        }

        public void Layout(int pixelsWide, int pixelsHigh)
        {
            if (pixelsWide <= 0 || pixelsHigh <= 0) return;
            float aspect = (float)pixelsWide / pixelsHigh;
            width = Mathf.Max(1440, 822 * aspect);
            height = width / aspect;
            pixel = pixelsWide / width;
            middle = width * .5f;
            art.rectTransform.sizeDelta = new Vector2(width, height);
            if (canvas.renderMode == RenderMode.ScreenSpaceOverlay)
            {
                // A screen-space canvas remains pixel stable even at 50 km.
                canvas.scaleFactor = pixel;
            }
            else
            {
                panel.sizeDelta = art.rectTransform.sizeDelta;
                panel.position = cam.transform.position + cam.transform.forward * Depth;
                panel.rotation = cam.transform.rotation;
                panel.localScale =
                    Vector3.one * (2 * Depth * Mathf.Tan(cam.fieldOfView * Mathf.Deg2Rad * .5f) / height);
            }
            hits.Clear();
            labelIndex = 0;
            art.Begin();
            if (helm.Menu == "map")
                Chart();
            else if (helm.Menu == "pause")
                Pause();
            else if (s.Is("lost"))
                Sinking();
            else if (!helm.Hidden)
            {
                if (s.Is("scoped") && helm.View.CrewView)
                    Scope();
                else
                {
                    Instruments();
                    if (helm.Menu == null)
                    {
                        Objectives();
                        if (helm.View.CrewView) AimMark();
                        if (helm.View.Mode == 0) Markers();
                        if (s.Location == Passage.Deck && !EyesEquipped) Dock();
                    }
                }
                if (helm.Menu == null)
                {
                    Context();
                    Alert();
                }
                else
                    Options();
            }
            art.End();
            for (int i = labelIndex; i < labels.Count; ++i)
                labels[i].enabled = false;
        }

        static string Percent(float x) => Mathf.RoundToInt(x * 100) + "%";
        static string Distance(float metres) => metres < 1000 ? $"{metres:0.0} m" : $"{metres/1000:0.00} km";
        static float Bearing(float angle) => Mathf.Repeat(90 - angle * Mathf.Rad2Deg, 360);
        static string Heading(float radians) => (Mathf.RoundToInt(Bearing(radians)) % 360).ToString("000") + "°";

        static readonly string[] Directions = { "북", "북동", "동", "남동", "남", "남서", "서", "북서" };
        static readonly string[] Weathers = { "맑음", "폭풍우", "눈", "태풍" };
        static readonly string[] Views = { "갑판",     "추적",   "범선", "종바위섬", "초승달섬",
                                           "송곳바위", "조감도", "선체", "석양",     "1인칭" };
        static readonly string[] Slots = { "조타", "돛",   "닻",     "좌현포", "우현포", "수리",
                                           "검",   "권총", "망원경", "선창",   "낚시",   "해도" };
        static readonly string[] Hotkeys = { "5", "6", "7", "8", "9", "F", "Z", "X", "G", "O", "I", "M" };
        static readonly KeyCode[] Codes = { KeyCode.Alpha5, KeyCode.Alpha6, KeyCode.Alpha7, KeyCode.Alpha8,
                                            KeyCode.Alpha9, KeyCode.F,      KeyCode.Z,      KeyCode.X,
                                            KeyCode.G,      KeyCode.O,      KeyCode.I,      KeyCode.M };
        static readonly string[] Places = { "키",           "돛줄",         "닻",           "좌현 뒤쪽 포",
                                            "좌현 중앙포",  "좌현 앞쪽 포", "우현 뒤쪽 포", "우현 중앙포",
                                            "우현 앞쪽 포", "수리",         "사다리",       "배수 펌프",
                                            "낚싯대",       "식량 보관함" };

        void Instruments()
        {
            var d = s.Data;
            Panel(25, 24, 312, 108);
            var centre = new Vector2(66, 64);
            art.Circle(centre, 25, 1.4f, Sand, 44);
            art.Icon(12, 66, 64, 1.56f, Sand);
            Label("윈드워드호", 106, 38, 155, 30, 21, Ivory);
            Label($"{s["hp"]:0}", 260, 38, 55, 30, 21, Aqua, TextAnchor.MiddleRight);
            art.Round(106, 76, 209, 6, 3, Dim);
            art.Round(106, 76, 209 * Mathf.Clamp01(s["hp"] / 100), 6, 3, s["hp"] < 40 ? Red : Aqua);
            Label($"{s["speed"]*1.94384f:0.0} kn", 47, 92, 89, 29, 16, Ivory);
            Label("돛  " + Percent(s["canvas"]), 146, 92, 95, 29, 16, Mist);
            Label(s["anchor"] == 1   ? "정박"
                  : s["anchor"] == 0 ? "닻 올림"
                                     : "닻 작동",
                  220, 92, 94, 29, 16, Sand, TextAnchor.MiddleRight);

            float yaw = d[s.Ship + 3], bearing = Bearing(yaw);
            float x = middle - 165;
            Panel(x, 24, 330, 74);
            for (int j = -8; j <= 8; ++j)
            {
                float deg = Mathf.Round(bearing / 5) * 5 + j * 5;
                float u = middle + (deg - bearing) * 3.49f;
                int m = Mathf.RoundToInt(deg / 5);
                art.Line(new Vector2(u, 36), new Vector2(u, m % 3 == 0 ? 48 : 42), m % 3 == 0 ? 2 : 1, Mist);
            }
            art.Tri(new Vector2(middle - 6, 29), new Vector2(middle + 6, 29), new Vector2(middle, 40), Sand);
            string direction = Directions[Mathf.RoundToInt(bearing / 45) % 8];
            Centre(direction + "  " + Heading(yaw), middle - 52, 52, 104, 34, 20, Ivory);
            Centre($"바람 {helm.Weather.Wind:0} m/s", x + 12, 54, 100, 32, 15, Aqua);
            Centre("조류 " + Heading(Mathf.Atan2(d[s.Current + 1], d[s.Current])), middle + 52, 54, 103, 32, 15,
                   Mist);

            float right = width - 349;
            Panel(right, 24, 171, 55);
            art.Icon(13, right + 26, 51, 1.14f, Sand);
            int t = (int)helm.Minutes;
            Centre($"{Weathers[helm.Sky]}  {t/60:00}:{t%60:00}", right + 42, 24, 116, 54, 17, Ivory);
            Hit(right, 24, 171, 55, SkyMenu);
            Panel(width - 168, 24, 143, 55);
            art.Icon(14, width - 139, 51, 1.02f, Sand);
            Centre(Views[helm.View.Mode], width - 125, 24, 93, 54, 17, Ivory);
            Hit(width - 168, 24, 143, 55, CameraMenu);
        }

        bool EyesEquipped => helm.View.Mode == Orbit.Eyes && s.Is("tool") && !s.Is("scoped");

        void Dock()
        {
            int station = s.Number("goal") < 0 ? s.Station : s.Number("goal");
            int on = station < 3     ? station
                     : station < 6   ? 3
                     : station < 9   ? 4
                     : station == 9  ? 5
                     : station == 10 ? 9
                     : station == 12 ? 10
                                     : -1;
            if (s.Is("tool")) on = 5 + s.Number("tool");
            for (int group = 0; group < 3; ++group)
            {
                int start = group == 0 ? 0 : group == 1 ? 6 : 9, count = group == 0 ? 6 : 3;
                float w = group == 0 ? 117 : 101;
                float left = group == 0 ? middle - w * 3 - 6 : group == 1 ? 25 : width - 37 - w * 3;
                float y = height - 97;
                Panel(left, y, count * w + 12, 73);
                for (int j = 0; j < count; ++j)
                {
                    int slot = start + j;
                    float x = left + 6 + j * w;
                    bool selected = slot == on;
                    Color color = selected ? Night : (slot == 5 && s.Is("wounds")) ? Red : Sand;
                    if (selected)
                        art.Round(x, y + 6, w, 61, 12, Sand);
                    else if (j > 0 && slot - 1 != on)
                        art.Round(x, y + 17, 1, 39, 0, Edge);
                    art.Icon(slot, x + w * .5f - 16, y + 25, 1.05f, color);
                    art.Round(x + w * .5f + 4, y + 15, 23, 22, 5, selected ? Ivory : Dim);
                    Centre(Hotkeys[slot], x + w * .5f + 4, y + 14, 23, 22, 14, selected ? Night : Mist);
                    string label = slot == 9 && s.Is("below") ? "갑판" : Slots[slot];
                    Centre(label, x, y + 37, w, 27, 16, selected ? Night : Ivory);
                    Hit(x, y + 4, w, 65, (int)Codes[slot]);
                }
            }
        }
    }
}
