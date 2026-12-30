using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using UnityEngine;
using UnityEngine.Rendering;

namespace Windward
{
    // FirstSea.bytes is built from the repository GLBs and maps without a glTF
    // package or network request. Static textures and materials are shared.
    internal sealed class SeaKit : IDisposable
    {
        public readonly VoyageState State;
        public readonly Climate[] Weather = new Climate[4];
        public readonly Dictionary<string, Vector3> Layout = new Dictionary<string, Vector3>();
        public readonly Dictionary<string, Texture2D> Textures = new Dictionary<string, Texture2D>();
        public readonly Dictionary<string, Transform> Models = new Dictionary<string, Transform>();
        readonly Dictionary<string, Material> surfaces = new Dictionary<string, Material>();
        readonly List<UnityEngine.Object> resources = new List<UnityEngine.Object>();
        readonly List<Cloth> canvas = new List<Cloth>();
        readonly float[] lastShape = { -1, -1 };

        public static Transform Child(string name, Transform parent)
        {
            var t = new GameObject(name).transform;
            t.SetParent(parent, false);
            return t;
        }

        public T Keep<T>(T resource)
            where T : UnityEngine.Object
        {
            resource.hideFlags = HideFlags.DontSave;
            resources.Add(resource);
            return resource;
        }

        public Material NewMaterial(string name, string resource)
        {
            var shader = Resources.Load<Shader>(resource);
            if (shader == null) throw new FileNotFoundException(resource + ".shader");
            return Keep(new Material(shader) { name = name });
        }

        public static void Release(UnityEngine.Object obj)
        {
            if (obj == null) return;
            if (Application.isPlaying)
                UnityEngine.Object.Destroy(obj);
            else
                UnityEngine.Object.DestroyImmediate(obj);
        }

        public void Dispose()
        {
            for (int i = resources.Count - 1; i >= 0; --i)
                Release(resources[i]);
            resources.Clear();
        }

        static int Count(BinaryReader reader, int max = 1024)
        {
            int size = reader.ReadInt32();
            if (size < 0 || size > max) throw new InvalidDataException("해역 자료의 크기를 확인하세요.");
            return size;
        }

        static byte[] Bytes(BinaryReader reader, int count)
        {
            var bytes = reader.ReadBytes(count);
            if (bytes.Length != count) throw new EndOfStreamException();
            return bytes;
        }

        static string Text(BinaryReader reader) => Encoding.UTF8.GetString(Bytes(reader, Count(reader)));

        static float[] Values(BinaryReader reader, int count)
        {
            var result = new float[count];
            Buffer.BlockCopy(Bytes(reader, count * 4), 0, result, 0, count * 4);
            return result;
        }

        public SeaKit(Transform scene)
        {
            var path = Path.Combine(Application.streamingAssetsPath, "FirstSea.bytes");
            using (var stream = File.OpenRead(path)) using (var r = new BinaryReader(stream))
            {
                State = new VoyageState(r);
                for (int i = 0; i < Weather.Length; ++i)
                    Weather[i] = new Climate(r);
                int islands = Count(r);
                for (int i = 0; i < islands; ++i)
                    Layout.Add(Text(r), new Vector3(r.ReadSingle(), 0, r.ReadSingle()));
                try
                {
                    int maps = Count(r);
                    for (int i = 0; i < maps; ++i)
                        ReadTexture(r);
                    int mats = Count(r);
                    for (int i = 0; i < mats; ++i)
                        ReadMaterial(r);
                    int models = Count(r);
                    for (int i = 0; i < models; ++i)
                        ReadModel(scene, r);
                    if (stream.Position != stream.Length) throw new InvalidDataException("해역 자료 형식 오류");
                }
                catch
                {
                    Dispose();
                    throw;
                }
            }
        }

        void ReadTexture(BinaryReader r)
        {
            string name = Text(r);
            bool linear = !name.EndsWith("_Color", StringComparison.Ordinal);
            var texture = Keep(new Texture2D(2, 2, TextureFormat.RGBA32, true, linear) {
                name = name, filterMode = FilterMode.Trilinear,
                wrapMode = name == "Shelf" ? TextureWrapMode.Clamp : TextureWrapMode.Repeat, anisoLevel = 4
            });
            if (!texture.LoadImage(Bytes(r, Count(r, 32 * 1024 * 1024)), true))
                throw new InvalidDataException(name);
            Textures.Add(name, texture);
        }

        void ReadMaterial(BinaryReader r)
        {
            string name = Text(r);
            string pattern = Text(r);
            var mat = NewMaterial(name, "Timber");
            mat.SetVector("_Surface", new Vector4(r.ReadSingle(), r.ReadSingle(), r.ReadSingle(), r.ReadSingle()));
            mat.SetFloat("_Varnish", r.ReadSingle());
            mat.SetFloat("_Cull", Count(r, 1) != 0 ? 0 : 2);
            mat.SetFloat("_Glass", name == "Glass" ? 1 : 0);
            mat.SetFloat("_Cutout", name == "Canopy" ? .4f : 0);
            mat.SetFloat("_Canvas", name == "Canvas" ? 1 : 0);
            if (pattern.Length != 0)
            {
                mat.SetTexture("_MainTex", Textures[pattern + "_Color"]);
                if (Textures.TryGetValue(pattern + "_Normal", out var normal))
                {
                    mat.SetTexture("_Detail", normal);
                    mat.SetTexture("_Mask", Textures[pattern + "_Surface"]);
                    mat.SetFloat("_Textured", 1);
                }
            }
            surfaces.Add(name, mat);
        }

        void ReadModel(Transform scene, BinaryReader r)
        {
            string model = Text(r);
            Transform root = Child(model, scene);
            Models.Add(model, root);
            int nodes = Count(r);
            for (int i = 0; i < nodes; ++i)
            {
                string name = Text(r);
                var node = Child(name, root);
                node.gameObject.SetActive(Count(r, 1) != 0);
                int yard = -1;
                if (name == "Pennants") yard = model == "Corsair" ? 6 : 5;
                if (model == "Windward" && name.StartsWith("Sail", StringComparison.Ordinal) && name.Length == 5)
                    yard = name[4] - '0';
                int primitives = Count(r);
                for (int k = 0; k < primitives; ++k)
                    ReadMesh(r, node, yard);
            }
        }

        void ReadMesh(BinaryReader r, Transform node, int yard)
        {
            string surface = Text(r);
            int count = Count(r, 1000000), indices = Count(r, 3000000), flags = Count(r, 3);
            var position = Values(r, count * 3);
            var normal = Values(r, count * 3);
            var tint = Values(r, count * 3);
            var uv = (flags & 1) != 0 ? Values(r, count * 2) : null;
            var tangent = (flags & 2) != 0 ? Values(r, count * 4) : null;
            var mesh = Keep(new Mesh { name = node.name + "." + surface });
            if (count > 65535) mesh.indexFormat = IndexFormat.UInt32;
            var vertices = new Vector3[count];
            var normals = new Vector3[count];
            var colors = new Color[count];
            var coords = uv != null ? new Vector2[count] : null;
            var tangents = tangent != null ? new Vector4[count] : null;
            for (int i = 0; i < count; ++i)
            {
                // glTF (east, up, south) to Unity (east, up, north).
                // Reflection reverses winding. Flipping UV V cancels the
                // reflection's tangent parity, so the original W is retained.
                int a = i * 3, b = i * 4;
                vertices[i] = new Vector3(position[a], position[a + 1], -position[a + 2]);
                normals[i] = new Vector3(normal[a], normal[a + 1], -normal[a + 2]);
                colors[i] = new Color(tint[a], tint[a + 1], tint[a + 2], 1);
                if (uv != null) coords[i] = new Vector2(uv[i * 2], 1 - uv[i * 2 + 1]);
                if (tangent != null)
                    tangents[i] = new Vector4(tangent[b], tangent[b + 1], -tangent[b + 2], tangent[b + 3]);
            }
            var order = new int[indices];
            Buffer.BlockCopy(Bytes(r, indices * 4), 0, order, 0, indices * 4);
            for (int i = 0; i < indices; i += 3)
            {
                int second = order[i + 1];
                order[i + 1] = order[i + 2];
                order[i + 2] = second;
            }
            if (yard >= 0) mesh.MarkDynamic();
            mesh.vertices = vertices;
            mesh.normals = normals;
            mesh.colors = colors;
            if (uv != null) mesh.uv = coords;
            if (tangent != null) mesh.tangents = tangents;
            mesh.triangles = order;
            if (yard >= 0)
                canvas.Add(new Cloth(mesh, yard, vertices, position, surface == "Canvas"));
            else
                mesh.UploadMeshData(true);
            var part = Child(surface, node).gameObject;
            part.AddComponent<MeshFilter>().sharedMesh = mesh;
            var renderer = part.AddComponent<MeshRenderer>();
            renderer.sharedMaterial = surfaces[surface];
            if (surface == "Canvas") renderer.shadowCastingMode = ShadowCastingMode.TwoSided;
            renderer.lightProbeUsage = LightProbeUsage.Off;
            renderer.reflectionProbeUsage = ReflectionProbeUsage.Off;
        }

        public void SetCloth(bool hero, bool enemy)
        {
            float time = State["time"];
            bool Refresh(int i, bool visible)
            {
                if (!visible || (time >= lastShape[i] && time - lastShape[i] < 1f / 30 - .00001f)) return false;
                lastShape[i] = time;
                return true;
            }
            bool first = Refresh(0, hero), second = Refresh(1, enemy);
            foreach (var sail in canvas)
                if (sail.Yard == 6 ? second : first) sail.Update(State);
        }

        sealed class Cloth
        {
            public readonly int Yard;
            readonly Mesh mesh;
            readonly float[] rest, result;
            readonly Vector3[] vertices;
            readonly bool fabric;

            public Cloth(Mesh mesh, int yard, Vector3[] vertices, float[] rest, bool fabric)
            {
                this.mesh = mesh;
                Yard = yard;
                this.vertices = vertices;
                this.rest = rest;
                this.fabric = fabric;
                result = new float[rest.Length];
            }

            public void Update(VoyageState state)
            {
                state.Shape(Yard, rest, result);
                for (int i = 0; i < vertices.Length; ++i)
                    vertices[i] = new Vector3(result[3 * i], result[3 * i + 1], -result[3 * i + 2]);
                mesh.vertices = vertices;
                mesh.RecalculateBounds();
                if (fabric) mesh.RecalculateNormals();
            }
        }
    }
}
