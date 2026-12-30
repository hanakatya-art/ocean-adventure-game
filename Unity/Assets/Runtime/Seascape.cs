using System;
using UnityEngine;
using UnityEngine.Rendering;

namespace Windward
{
    internal sealed class Seascape : IDisposable
    {
        const int WaterLayer = 4;
        readonly VoyageState state;
        readonly Transform surface, sky;
        readonly Light key;
        readonly Material water;
        readonly Camera mirror;
        readonly RenderTexture reflection;

        public Seascape(SeaKit kit, Transform root)
        {
            state = kit.State;
            water = kit.NewMaterial("First Sea", "Soundings");
            water.SetTexture("_Ripples", kit.Textures["Ripples"]);
            water.SetTexture("_Shelf", kit.Textures["Shelf"]);
            surface = Surface(root, "Waves", kit.Keep(Grid()), water);
            sky = Surface(root, "Horizon", Resources.GetBuiltinResource<Mesh>("Cube.fbx"),
                          kit.NewMaterial("Horizon", "TradeWinds"));
            sky.localScale = Vector3.one * 5600;
            key = SeaKit.Child("Sun and moon", root).gameObject.AddComponent<Light>();
            key.type = LightType.Directional;
            key.shadows = LightShadows.Soft;
            key.shadowStrength = .79f;
            key.shadowBias = .045f;
            key.shadowNormalBias = .26f;
            key.shadowNearPlane = .24f;
            key.renderMode = LightRenderMode.ForcePixel;

            mirror = SeaKit.Child("Planar water reflection", root).gameObject.AddComponent<Camera>();
            mirror.enabled = false;
            reflection = kit.Keep(new RenderTexture(640, 360, 24, RenderTextureFormat.ARGB32) {
                name = "Reflected hull", wrapMode = TextureWrapMode.Clamp, filterMode = FilterMode.Bilinear,
                useMipMap = false
            });
            water.SetTexture("_Mirror", reflection);
        }

        static Transform Surface(Transform root, string name, Mesh mesh, Material material)
        {
            var t = SeaKit.Child(name, root);
            t.gameObject.layer = WaterLayer;
            t.gameObject.AddComponent<MeshFilter>().sharedMesh = mesh;
            var r = t.gameObject.AddComponent<MeshRenderer>();
            r.sharedMaterial = material;
            r.shadowCastingMode = ShadowCastingMode.Off;
            r.receiveShadows = false;
            r.reflectionProbeUsage = ReflectionProbeUsage.Off;
            return t;
        }

        // A continuous grid with a dense central portion follows the camera.
        // Sample displacements in absolute coordinates, even near ±50 km.
        static Mesh Grid()
        {
            const int n = 256;
            var xy = new float[n + 1];
            for (int i = 0; i <= n; ++i)
            {
                float u = 2f * i / n - 1;
                xy[i] = 24 * u + 116 * u * u * u + 5250 * Mathf.Sign(u) * Mathf.Pow(Mathf.Abs(u), 15);
            }
            var vertices = new Vector3[(n + 1) * (n + 1)];
            var order = new int[n * n * 6];
            for (int j = 0; j <= n; ++j)
                for (int i = 0; i <= n; ++i)
                {
                    int a = j * (n + 1) + i, b = a + n + 1, k = (j * n + i) * 6;
                    vertices[a] = new Vector3(xy[i], 0, xy[j]);
                    if (i == n || j == n) continue;
                    order[k] = a;
                    order[k + 1] = b;
                    order[k + 2] = a + 1;
                    order[k + 3] = a + 1;
                    order[k + 4] = b;
                    order[k + 5] = b + 1;
                }
            var mesh = new Mesh { name = "Windward swell grid", indexFormat = IndexFormat.UInt32 };
            mesh.vertices = vertices;
            mesh.triangles = order;
            mesh.bounds = new Bounds(Vector3.zero, new Vector3(10800, 32, 10800));
            mesh.UploadMeshData(true);
            return mesh;
        }

        static float Smooth(float a, float b, float x)
        {
            return Mathf.SmoothStep(0, 1, Mathf.InverseLerp(a, b, x));
        }

        void Illuminate(Climate weather, float minutes, bool inside)
        {
            float arc = (minutes / 720 - .5f) * Mathf.PI;
            float c = Mathf.Cos(arc), s = Mathf.Sin(arc);
            var sun = new Vector3(-c, .9f * s, -.54f * s + .615f * c).normalized;
            float day = Smooth(-.16f, .22f, sun.y);
            float time = state["time"];
            float flash = ((time + 2.2f) % 11.4f - 4.2f) * 7;
            float lightning = weather.Rain * .54f * Mathf.Exp(-flash * flash);
            float twilight = (1 - Smooth(.032f, .295f, Mathf.Abs(sun.y))) * (1 - Smooth(.1f, .86f, weather.Clouds));
            var dir = day > .48f ? sun : -sun;
            dir.y = Mathf.Max(.082f, dir.y);
            dir.Normalize();
            Color tint = Color.Lerp(new Color(1, .925f, .813f), new Color(1, .487f, .175f), twilight);
            tint = Color.Lerp(new Color(.31f, .51f, .93f), tint, Smooth(-.126f, .048f, sun.y));
            float intensity = Mathf.Lerp(.27f, 1.26f, day) * (1 - .89f * weather.Clouds) + lightning * 2;
            key.transform.rotation = Quaternion.LookRotation(-dir);
            key.color = tint;
            key.intensity = intensity;
            Shader.SetGlobalVector("_SeaSun", new Vector4(sun.x, sun.y, sun.z, day));
            Shader.SetGlobalVector("_SeaWeather",
                                   new Vector4(weather.Clouds, weather.Rain, weather.Snow, weather.Cyclone));
            Shader.SetGlobalVector("_SeaAir", new Vector4(time, weather.Fog, lightning, weather.Waves));
            Shader.SetGlobalVector("_SeaKey", new Vector4(dir.x, dir.y, dir.z, intensity));
            Shader.SetGlobalVector("_SeaBeam", new Vector4(tint.r, tint.g, tint.b, twilight));
            Shader.SetGlobalVector("_SeaCabin",
                                   new Vector4(inside ? 1 : 0, state["depth"], state["signal"], state["hatch"]));
        }

        public void Render(Camera camera, Transform boat, Transform bori, Climate weather, float minutes,
                           bool inside, bool reflections)
        {
            var d = state.Data;
            Vector3 eye = camera.transform.position;
            sky.position = eye;
            surface.position = new Vector3(Mathf.Floor(eye.x), 0, Mathf.Floor(eye.z));
            Illuminate(weather, minutes, inside);
            int ship = state.Ship, enemy = state.Enemy, island = state.Islands;
            Shader.SetGlobalVector("_SeaHull", new Vector4(d[ship], d[ship + 1], d[ship + 3], state["wake"]));
            Shader.SetGlobalMatrix("_SeaToHull", boat.worldToLocalMatrix);
            water.SetVector("_Raid", new Vector4(d[enemy], d[enemy + 1], d[enemy + 3], 0));
            water.SetVector("_Founder", new Vector4(state["sink"], state["enemySink"], 0, 0));
            water.SetVector("_Swimmer",
                            new Vector4(bori.position.x, bori.position.z,
                                        state.Location == Passage.Swim ? .36f + .58f * state["moving"] : 0, 0));
            float angle = d[island + 3], scale = d[island + 6];
            water.SetVector("_Region", new Vector4(d[island], d[island + 1], Mathf.Cos(angle) / scale,
                                                   Mathf.Sin(angle) / scale));
            water.SetVector("_WaveBase", new Vector4(d[state.Origin], d[state.Origin + 1], Mathf.Cos(state["spin"]),
                                                     Mathf.Sin(state["spin"])));
            bool reflect = reflections && !inside && eye.y > .1f && eye.y < 85;
            water.SetFloat("_Mirroring", reflect ? 1 : 0);
            if (reflect) DrawMirror(camera);
        }

        void DrawMirror(Camera camera)
        {
            mirror.CopyFrom(camera);
            mirror.enabled = false;
            mirror.cullingMask = camera.cullingMask & ~(1 << WaterLayer) & ~(1 << 5);
            mirror.clearFlags = CameraClearFlags.SolidColor;
            mirror.backgroundColor = Color.clear;
            mirror.targetTexture = reflection;
            mirror.allowMSAA = false;
            mirror.useOcclusionCulling = false;
            Matrix4x4 reflect = Matrix4x4.Scale(new Vector3(1, -1, 1));
            mirror.transform.position = reflect.MultiplyPoint(camera.transform.position);
            mirror.worldToCameraMatrix = camera.worldToCameraMatrix * reflect;
            Vector3 origin = mirror.worldToCameraMatrix.MultiplyPoint(new Vector3(0, -.12f, 0));
            Vector3 up = mirror.worldToCameraMatrix.MultiplyVector(Vector3.up);
            Vector4 plane = new Vector4(up.x, up.y, up.z, -Vector3.Dot(up, origin));
            mirror.projectionMatrix = camera.CalculateObliqueMatrix(plane);
            Matrix4x4 proj = GL.GetGPUProjectionMatrix(mirror.projectionMatrix, true);
            water.SetMatrix("_MirrorVP", proj * mirror.worldToCameraMatrix);
            bool invert = GL.invertCulling;
            try
            {
                GL.invertCulling = !invert;
                mirror.Render();
            }
            finally
            {
                GL.invertCulling = invert;
            }
        }

        public void Dispose()
        {
            if (mirror) mirror.targetTexture = null;
            if (reflection) reflection.Release();
        }
    }
}
