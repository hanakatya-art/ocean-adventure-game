using System;
using System.IO;
using UnityEditor;
using UnityEngine;

namespace Windward.Editor
{
    // Static asset previews for reviewing the actual Unity shaders and rig.
    // Does not play a scene or export a player.
    public static class Review
    {
        static string Option(string option, string fallback)
        {
            var args = Environment.GetCommandLineArgs();
            int i = Array.IndexOf(args, option);
            return i >= 0 && i + 1 < args.Length ? args[i + 1] : fallback;
        }

        [MenuItem("Windward/Inspect First Sea")]
        public static void Check()
        {
            if (EditorApplication.isPlayingOrWillChangePlaymode)
                throw new InvalidOperationException("편집 모드에서 열어 주세요.");
            Trial.ValidateScene();
            var preview = new PreviewRenderUtility();
            VoyageRenderer renderer = null;
            ShipHud hud = null;
            try
            {
                foreach (Light light in preview.lights)
                    light.enabled = false;
                renderer = new VoyageRenderer(null, preview.camera);
                preview.AddSingleGO(renderer.Root.gameObject);
                string folder = Option("-boriFrames", "Temp/FirstSea");
                string scenes = Option("-boriScenes", "deck,ship,sunset,swim,climb");
                int width = int.Parse(Option("-boriWidth", "1152"));
                int height = width * 5 / 8;
                Directory.CreateDirectory(folder);
                var s = renderer.State;
                var view = Orbit.Home;
                var helm = new Helm(renderer);
                if (Option("-boriHud", "off") == "on") hud = new ShipHud(renderer, helm);
                Climate weather = renderer.Weather[0];

                void Shot(string name, float minutes = 840, int mode = 0, double pan = 0, double tilt = 0,
                          double zoom = 1)
                {
                    if (Array.IndexOf(scenes.Split(','), name) < 0) return;
                    view = new Orbit { Mode = mode, Pan = pan, Tilt = tilt, Zoom = zoom };
                    s.Read(view);
                    preview.BeginStaticPreview(new Rect(0, 0, width, height));
                    preview.camera.aspect = (float)width / height;
                    renderer.Present(view, weather, minutes, 0, true, Option("-boriMirror", "on") == "on");
                    if (hud != null)
                    {
                        helm.View = view;
                        helm.Weather = weather;
                        helm.Minutes = minutes;
                        helm.Sky = name == "typhoon" ? 3 : name == "snow" ? 2 : name == "storm" ? 1 : 0;
                        helm.Menu = name == "map" ? "map" : name == "pause" ? "pause" : null;
                        hud.Layout(width, height);
                        Canvas.ForceUpdateCanvases();
                        // Unity excludes UI canvases from Preview cameras. Use
                        // the game camera's culling rules for this static image.
                        preview.camera.cameraType = CameraType.Game;
                    }
                    preview.Render(true);
                    Texture2D image = preview.EndStaticPreview();
                    try
                    {
                        File.WriteAllBytes(Path.Combine(folder, name + ".png"), image.EncodeToPNG());
                        Debug.Log($"Bori/preview {name} {image.width}x{image.height} {s.Location} {s.Station}");
                    }
                    finally
                    {
                        UnityEngine.Object.DestroyImmediate(image);
                    }
                }

                void Advance(double t, Keys held = 0, Keys pressed = 0, int goal = -1, double x = 0, double y = 1)
                {
                    while (t > 1e-6)
                    {
                        double dt = Math.Min(t, .5);
                        s.Step(dt, held, pressed, goal, x, y, 0, 0, 0, 0, weather, view);
                        t -= dt;
                        pressed = 0;
                        goal = -1;
                    }
                }

                Advance(.3);
                Shot("deck");
                Shot("map");
                Shot("pause");
                Shot("ship", 840, 2);
                Shot("sunset", 1060, 8);
                Shot("island", 840, 4);
                Shot("night", 130, 1);
                weather = renderer.Weather[1];
                Advance(.6);
                Shot("storm", 840, 1);
                weather = renderer.Weather[3];
                Advance(.5);
                Shot("typhoon", 840, 2);
                weather = renderer.Weather[2];
                Shot("snow", 720, 1);
                weather = renderer.Weather[0];
                s.Reset(0);
                Advance(2.0, 0, 0, 1);
                Shot("furled", 840, 2);
                Advance(2.2, 0, Keys.Action);
                Shot("open", 840, 2);
                Shot("evening", 1060, 8);
                Advance(1.2, 0, Keys.Action);
                Shot("gather", 840, 2);
                Advance(2);
                Shot("tied", 840, 2);
                if (s["canvas"] != 0) throw new InvalidOperationException("Sail did not furl");
                s.Reset(0);
                Advance(5.8, 0, 0, 10);
                Shot("hold");
                s.Reset(0);
                Advance(2.8, 0, 0, 4);
                Shot("gun");
                Advance(.1, 0, Keys.Action);
                Shot("fire");
                s.Reset(0);
                Advance(.4, Keys.Forward | Keys.Run, Keys.Forward);
                Advance(.5, Keys.Forward | Keys.Run, Keys.Action);
                Shot("jump");
                Advance(1.4);
                if (s.Location != Passage.Swim) throw new InvalidOperationException("Swim pose");
                Shot("swim", 840, 0, -1.92, -.14, 1.24);
                for (int i = 0; i < 72 && !s.Is("ropeReady"); i++)
                    Advance(.1, Keys.Back);
                Shot("line", 840, 0, -1.82, -.15, 1.2);
                Advance(1.36, 0, Keys.Use);
                if (s.Location != Passage.Climb) throw new InvalidOperationException("Lifeline pose");
                Shot("climb");
                Advance(2.4);
                if (s.Location != Passage.Deck) throw new InvalidOperationException("Deck pose");
                Shot("return");
                s.Reset(0);
                const int eyes = Orbit.Eyes;
                double ahead = Math.Atan2(2.83, 4.15);
                double x = Math.Cos(ahead), y = Math.Sin(ahead);
                Advance(.2, 0, 0, -1, x, y);
                Shot("first", 840, eyes);
                Advance(.28, 0, Keys.Sword, -1, x, y);
                Shot("blade", 840, eyes);
                Advance(.228, 0, Keys.Attack, -1, x, y);
                Shot("slash", 840, eyes);
                Shot("third", 840);
                Advance(.5, 0, 0, -1, x, y);
                Advance(.08, 0, Keys.Pistol, -1, x, y);
                Shot("flint", 840, eyes);
                Advance(.0667, 0, Keys.Attack, -1, x, y);
                Shot("kick", 840, eyes);
                Advance(.9, 0, 0, -1, x, y);
                Shot("reload", 840, eyes);
                Advance(3.2, 0, 0, 4);
                Shot("gunner", 840, eyes);
                Advance(4.2, 0, 0, 0);
                Shot("steer", 840, eyes);
                Advance(6.6, 0, 0, 10);
                Shot("cabin", 840, eyes);
                if (!s.Is("inside")) throw new InvalidOperationException("Cabin");
                var pov = new Orbit { Mode = eyes, Zoom = 1 };
                s.Read(pov);
                if (!s.Is("firstPerson") || s.Data[s.Part(1) + 6] != 0)
                    throw new InvalidOperationException("Eye view");
                s.Read(Orbit.Home);
                if (s.Data[s.Part(1) + 6] == 0) throw new InvalidOperationException("Chase view");
                foreach (var shader in Resources.LoadAll<Shader>(""))
                {
                    if (ShaderUtil.ShaderHasError(shader))
                        throw new InvalidOperationException("Shader error in " + shader.name);
                }
                Debug.Log($"Bori/preview OK. {s.Names.Length} articulated parts, " +
                          $"{renderer.Root.GetComponentsInChildren<MeshFilter>(true).Length} meshes, " +
                          $"{SystemInfo.graphicsDeviceName}");
            }
            finally
            {
                hud?.Dispose();
                renderer?.Dispose();
                preview.Cleanup();
            }
        }
    }
}
