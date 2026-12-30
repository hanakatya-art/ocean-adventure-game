using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Rendering;

namespace Windward
{
    // A single reusable mesh for visible droplets, smoke, fragments, ballistics,
    // contact shadow and precipitation. Physics and impact ages come from C++.
    sealed class VoyageEffects
    {
        const int Max = 1600;
        readonly VoyageState state;
        readonly Transform boat;
        readonly Mesh mesh;
        readonly Material bilge;
        readonly Vector4[] leaks = new Vector4[10];
        readonly List<Vector3> points = new List<Vector3>(Max * 4);
        readonly List<Vector3> uv = new List<Vector3>(Max * 4);
        readonly List<Color> colors = new List<Color>(Max * 4);
        readonly int[] indices = new int[Max * 6];

        public VoyageEffects(SeaKit kit, Transform root, Transform vessel, Transform hold)
        {
            boat = vessel;
            state = kit.State;
            var plane = hold.Find("BilgeWater").GetComponentInChildren<MeshRenderer>(true);
            bilge = kit.NewMaterial("Floodwater", "Bilge");
            bilge.SetTexture("_Ripples", kit.Textures["Ripples"]);
            plane.sharedMaterial = bilge;
            plane.shadowCastingMode = ShadowCastingMode.Off;
            mesh = kit.Keep(new Mesh { name = "Wake and debris" });
            mesh.MarkDynamic();
            var effect = SeaKit.Child("Spray and debris", root).gameObject;
            effect.layer = 4;
            effect.AddComponent<MeshFilter>().sharedMesh = mesh;
            var draw = effect.AddComponent<MeshRenderer>();
            draw.sharedMaterial = kit.NewMaterial("Spindrift", "Spindrift");
            draw.shadowCastingMode = ShadowCastingMode.Off;
            draw.receiveShadows = false;
            for (int i = 0; i < Max; ++i)
            {
                int p = 4 * i, k = 6 * i;
                indices[k] = p;
                indices[k + 1] = p + 1;
                indices[k + 2] = p + 2;
                indices[k + 3] = p;
                indices[k + 4] = p + 2;
                indices[k + 5] = p + 3;
            }
        }

        void Quad(Vector3 centre, Vector3 x, Vector3 y, Color color, float hardness = 0)
        {
            if (points.Count == 4 * Max) return;
            points.Add(centre - x - y);
            points.Add(centre + x - y);
            points.Add(centre + x + y);
            points.Add(centre - x + y);
            uv.Add(new Vector3(-1, -1, hardness));
            uv.Add(new Vector3(1, -1, hardness));
            uv.Add(new Vector3(1, 1, hardness));
            uv.Add(new Vector3(-1, 1, hardness));
            for (int j = 0; j < 4; ++j)
                colors.Add(color);
        }

        void Precipitation(Transform cam, Climate w, float t)
        {
            bool snow = w.Snow > w.Rain;
            int count = Mathf.RoundToInt(1120 * Mathf.Max(w.Snow, w.Rain));
            Vector3 eye = cam.position;
            Vector3 velocity = snow ? new Vector3(.65f, -1.65f, .43f) : new Vector3(w.Wind * .32f, -17, -2);
            Vector3 x = cam.right * (snow ? .036f : .013f);
            Vector3 y = snow ? cam.up * .036f : velocity * .027f;
            Color color = snow ? new Color(1, 1, 1, .82f) : new Color(.59f, .76f, .82f, .39f);
            Vector3 centre = eye + cam.forward * 7;
            for (int i = 0; i < count; ++i)
            {
                Vector3 p = new Vector3(i * 37.238f, i * 11.661f, i * 64.719f) + velocity *t;
                p.x = Mathf.Repeat(p.x - centre.x, 22) - 11;
                p.y = Mathf.Repeat(p.y - centre.y, 15) - 7.5f;
                p.z = Mathf.Repeat(p.z - centre.z, 22) - 11;
                if (snow) p.z += Mathf.Sin(t * 1.73f + i) * .58f;
                p += centre;
                if (p.y > .1f && (p - eye).sqrMagnitude > 2.56f) Quad(p, x, y, color);
            }
        }

        public void Update(Camera camera, Climate weather, bool inside)
        {
            var s = state;
            var d = s.Data;
            points.Clear();
            uv.Clear();
            colors.Clear();
            float time = s["time"];
            Vector3 up = camera.transform.up, right = camera.transform.right;
            if (s.Location == Passage.Deck && !s.Is("lost") && !s.Is("firstPerson") && !s.Is("scoped") &&
                s.Station != 9 && s.Station != 10)
            {
                Vector3 boots = VoyageRenderer.Point(d, s.Body);
                float lift = Mathf.Max(0, boots.y - s["deck"]);
                boots.y = s["deck"] + .024f;
                Quad(boat.TransformPoint(boots), boat.right * .55f, boat.forward * .43f,
                     new Color(.029f, .013f, .007f, .67f / (1 + 2 * lift)));
            }

            if (!inside) Precipitation(camera.transform, weather, time);
            if (s["depth"] > 0)
            {
                bilge.SetVector("_Boots", new Vector4(d[s.Body], d[s.Body + 1], s["moving"], 0));
                for (int i = 0; i < leaks.Length; ++i)
                {
                    Vector3 p = VoyageRenderer.Point(d, s.Part(s.Number("leakNode") + i));
                    float rate = d[s.Leaks + i];
                    leaks[i] = new Vector4(p.x, p.z, Mathf.Clamp01(rate * 26), 0);
                    if (!inside || rate <= 0) continue;
                    for (int k = 0; k < 12; ++k)
                    {
                        float t = Mathf.Repeat(2.4f * time + k / 12f, 1);
                        Vector3 drip =
                            p + new Vector3(.033f * Mathf.Cos(k), -t * t * .81f, -Mathf.Sign(p.z) * t * .35f);
                        Quad(boat.TransformPoint(drip), right * .022f, up * .085f,
                             new Color(.43f, .81f, .94f, .69f));
                    }
                }
                bilge.SetVectorArray("_Leaks", leaks);
            }
            for (int j = 0; j < s.ShotCount; ++j)
            {
                int p = s.Shots + 7 * j;
                Vector3 at = VoyageRenderer.Point(d, p);
                Quad(at, right * .127f, up * .127f, new Color(.013f, .014f, .018f, 1), 1);
                Vector3 velocity = VoyageRenderer.Point(d, p + 3);
                Quad(at - velocity * .016f, right * .046f, velocity * .015f, new Color(.82f, .72f, .5f, .48f));
            }
            for (int j = 0; j < s.PieceCount; ++j)
            {
                int p = s.Pieces + 8 * j;
                Vector3 at = VoyageRenderer.Point(d, p);
                float size = d[p + 5], fade = Mathf.Clamp01(d[p + 6] / d[p + 7]), a = d[p + 4];
                int type = (int)d[p + 3];
                if (type == 1)
                {
                    Vector3 x = right * Mathf.Cos(a) + up * Mathf.Sin(a);
                    Vector3 y = up * Mathf.Cos(a) - right * Mathf.Sin(a);
                    Quad(at, x * (size * .54f), y * (size * .075f),
                         new Color(.28f, .105f, .033f, Mathf.Min(1, fade * 5)), -1);
                }
                else if (type == 2)
                {
                    float drop = size * (s.Location == Passage.Swim ? .47f : 1);
                    Quad(at, right * (drop * .43f), up * (drop * .66f), new Color(.73f, .91f, 1, fade * .93f),
                         .26f);
                }
                else if (type == 3)
                {
                    float r = size * (2.3f - fade * 1.7f);
                    Quad(at, right * r, up * r, new Color(.64f, .62f, .59f, fade * .88f));
                }
                else
                    Quad(at, right * size, up * (size * .44f), new Color(1, .42f, .05f, fade));
            }
            for (int i = 0; i < 2; ++i)
            {
                float flash = s[i == 0 ? "flash" : "enemyFlash"];
                if (flash <= 0) continue;
                if (i == 0 && s.Number("tool") == 2) flash *= .29f;
                Vector3 p = VoyageRenderer.Point(d, i == 0 ? s.Muzzle : s.EnemyMuzzle);
                Quad(p, right * (1.92f * flash), up * (1.92f * flash), new Color(1, .56f, .068f, .85f));
                Quad(p, right * flash, up * flash, new Color(1, .94f, .63f, 1));
            }
            int dots = s.Number("dotCount");
            for (int j = 0; j < dots; ++j)
            {
                Vector3 at = VoyageRenderer.Point(d, s.Dots + 3 * j);
                float r = j + 1 == dots ? .26f : .046f + .0017f * j;
                Quad(at, right * r, up * r, new Color(1, .69f, .24f, .91f), .86f);
            }
            mesh.Clear();
            if (points.Count == 0) return;
            mesh.SetVertices(points);
            mesh.SetUVs(0, uv);
            mesh.SetColors(colors);
            mesh.SetIndices(indices, 0, points.Count / 4 * 6, MeshTopology.Triangles, 0);
        }
    }
}
