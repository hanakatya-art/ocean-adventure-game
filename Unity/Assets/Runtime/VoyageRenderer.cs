using System;
using System.Collections.Generic;
using System.IO;
using UnityEngine;
using UnityEngine.Rendering;

namespace Windward
{
    // Owns the same scene graph in Play mode and in the editor's asset preview.
    // No input polling, PlayerPrefs, or simulation time is hidden in rendering.
    public sealed class VoyageRenderer : IDisposable
    {
        public readonly Transform Root;
        public readonly VoyageState State;
        public readonly Climate[] Weather;
        public readonly Camera Camera;
        public Transform Boat { get; }
        public Transform Bori { get; }
        public Transform Rope => parts[State.Number("loopNode")];
        readonly Transform enemy, islands, gate, bell, hold, cooler;
        readonly Transform[] parts;
        readonly Transform[,] skin = new Transform[2, 10], wreck = new Transform[2, 10];
        readonly SeaKit kit;
        readonly Seascape sea;
        readonly Material sign;
        readonly VoyageEffects effects;
        Vector3 focus;
        int previousCamera = -1;
        float previousTime = -1;

        public VoyageRenderer(Transform parent, Camera camera)
        {
            Camera = camera;
            camera.clearFlags = CameraClearFlags.SolidColor;
            camera.backgroundColor = new Color(.64f, .8f, .91f);
            camera.allowHDR = false;
            camera.allowMSAA = true;
            camera.farClipPlane = 6400;
            camera.useOcclusionCulling = false;
            Root = SeaKit.Child("Windward • First Sea", parent);
            Root.gameObject.hideFlags = HideFlags.DontSave;
            try
            {
                kit = new SeaKit(Root);
                State = kit.State;
                Weather = kit.Weather;
                Boat = kit.Models["Windward"];
                enemy = kit.Models["Corsair"];
                Bori = kit.Models["Bori"];
                hold = kit.Models["Hold"];
                gate = kit.Models["TideGate"];
                bell = gate.Find("TideBell");
                var rune = gate.Find("Inlay").GetComponentInChildren<MeshRenderer>(true);
                sign = kit.Keep(new Material(rune.sharedMaterial));
                rune.sharedMaterial = sign;
                islands = SeaKit.Child("Archipelago", Root);
                kit.Models["Reefs"].SetParent(islands, false);
                foreach (var pair in kit.Layout)
                {
                    Transform t = kit.Models[pair.Key];
                    t.SetParent(islands, false);
                    t.localPosition = pair.Value;
                }
                foreach (var old in new[] { "Deckboards", "Fittings", "Rigging" })
                    Boat.Find(old).gameObject.SetActive(false);
                int limbs = State.Number("limbCount"), gear = State.Number("gearCount");
                var bodyParts = new HashSet<string>();
                for (int i = 0; i < limbs; ++i)
                    bodyParts.Add(State.Names[i]);
                foreach (string name in new[] { "Equipment", "Refit", "Angler", "Rescue" })
                {
                    Transform model = kit.Models[name];
                    while (model.childCount > 0)
                    {
                        var node = model.GetChild(0);
                        node.SetParent(bodyParts.Contains(node.name) ? Bori : Boat, false);
                    }
                }
                Bori.SetParent(Boat, false);
                hold.SetParent(Boat, false);
                cooler = hold.Find("Icebox");
                parts = new Transform[State.Names.Length];
                for (int i = 0; i < parts.Length; ++i)
                {
                    string name = State.Names[i];
                    Transform root = i < limbs ? Bori : i < limbs + gear ? Boat : enemy;
                    var found = root.Find(name);
                    if (!found && root == Boat) found = hold.Find(name);
                    if (!found) throw new InvalidDataException(root.name + " / " + name);
                    parts[i] = found;
                }
                for (int k = 0; k < 2; ++k)
                    for (int j = 0; j < 10; ++j)
                    {
                        Transform ship = k == 0 ? Boat : enemy;
                        skin[k, j] = ship.Find("Skin" + j);
                        wreck[k, j] = ship.Find("Wreck" + j);
                    }
                sea = new Seascape(kit, Root);
                effects = new VoyageEffects(kit, Root, Boat, hold);
            }
            catch
            {
                Dispose();
                throw;
            }
        }

        public void Dispose()
        {
            sea?.Dispose();
            SeaKit.Release(Root ? Root.gameObject : null);
            kit?.Dispose();
        }

        public static Vector3 Point(float[] p, int i) => new Vector3(p[i], p[i + 2], p[i + 1]);

        static void Set(Transform t, bool on)
        {
            if (t.gameObject.activeSelf != on) t.gameObject.SetActive(on);
        }

        static void Apply(Transform t, float[] p, int i)
        {
            bool active = p[i + 6] > 0;
            Set(t, active);
            if (!active) return;
            const float deg = Mathf.Rad2Deg;
            Quaternion rotation = Quaternion.AngleAxis(-p[i + 3] * deg, Vector3.up) *
                                  Quaternion.AngleAxis(p[i + 4] * deg, Vector3.forward) *
                                  Quaternion.AngleAxis(-p[i + 5] * deg, Vector3.right);
            t.SetLocalPositionAndRotation(Point(p, i), rotation);
            t.localScale = Point(p, i + 6);
        }

        void Damage(int k, int holes)
        {
            for (int j = 0; j < 10; ++j)
            {
                bool broken = (holes & (1 << j)) != 0;
                Set(skin[k, j], !broken);
                Set(wreck[k, j], broken);
            }
        }

        void Follow(float dt, int mode, bool instant)
        {
            var s = State;
            var d = s.Data;
            bool close = (mode == 0 || mode == Orbit.Eyes) && !s.Is("lost");
            bool inside = close && s.Is("inside");
            bool precise = close && (s.Is("firstPerson") || s.Number("tool") == 2 || s.Is("scoped") ||
                                     inside || s.Station == 10);
            int cut = mode + (inside ? 16 : 0) + (s.Is("firstPerson") ? 32 : 0) + (s.Is("scoped") ? 64 : 0) +
                      (s.Is("lost") ? 128 : 0);
            Vector3 eye = Point(d, s.Eye);
            Vector3 target = Point(d, s.Focus);
            float aspect = Mathf.Max(1, s["minAspect"] / Camera.aspect);
            float tangent = Mathf.Tan(s["fov"] * .5f * Mathf.Deg2Rad) * aspect;
            float limit = Mathf.Min(1.11f, tangent);
            Camera.fieldOfView = Mathf.Atan(limit) * 2 * Mathf.Rad2Deg;
            Camera.nearClipPlane = s.Is("firstPerson") ? .038f : inside ? .052f : close ? .092f : .16f;
            if (!precise) eye = target + (eye - target) * (tangent / limit);
            float weight = instant || precise || cut != previousCamera || s["time"] < previousTime
                               ? 1
                               : 1 - Mathf.Exp(-dt * (close ? 17 : 10));
            var cam = Camera.transform;
            eye = Vector3.Lerp(cam.position, eye, weight);
            if (!precise && s.Location == Passage.Deck) eye.y = Mathf.Max(1.75f, eye.y);
            focus = Vector3.Lerp(focus, target, weight);
            cam.SetPositionAndRotation(eye, Quaternion.LookRotation(focus - eye, Vector3.up));
            previousCamera = cut;
            previousTime = s["time"];
        }

        public void Present(Orbit view, Climate weather, float minutes, float dt, bool instant = false,
                            bool reflections = true)
        {
            VoyageState s = State;
            float[] d = s.Data;
            Apply(Boat, d, s.Ship);
            Apply(enemy, d, s.Enemy);
            Apply(Bori, d, s.Body);
            Apply(islands, d, s.Islands);
            Apply(gate, d, s.Gate);
            Apply(bell, d, s.Bell);
            for (int i = 0; i < parts.Length; ++i)
                Apply(parts[i], d, s.Part(i));
            Damage(0, s.Number("holes"));
            Damage(1, s.Number("enemyHoles"));
            bool inside = view.CrewView && s.Is("inside");
            Set(Bori, s["sink"] < .9f && !(view.CrewView && s.Is("scoped")) &&
                          !(view.Mode == 0 && s.Is("firstPerson")));
            Set(enemy, s["enemySink"] < 1 && Vector3.Distance(Point(d, s.Eye), enemy.position) < 1800);
            Set(hold, inside || (s.Is("hatch") && !s.Is("lost")));
            Set(cooler, s.Is("cooler"));
            kit.SetCloth(!inside, !inside && enemy.gameObject.activeSelf);
            sign.SetColor("_Glow", new Color(.03f, .85f, .72f) * (.4f + 3 * s["signal"]));
            Follow(dt, view.Mode, instant);
            effects.Update(Camera, weather, inside);
            sea.Render(Camera, Boat, Bori, weather, minutes, inside, reflections && view.Mode != 6);
        }
    }
}
