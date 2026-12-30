using System.Collections.Generic;
using UnityEngine;
using UnityEngine.UI;

namespace Windward
{
    // Design coordinates start at the upper left. A single batched canvas mesh
    // carries all the brass outlines, instrument ticks and hand-drawn icons.
    public sealed class Ink : Graphic
    {
        readonly List<UIVertex> verts = new List<UIVertex>(6000);
        readonly List<int> indices = new List<int>(18000);
        protected override void OnPopulateMesh(VertexHelper target)
        {
            target.Clear();
            target.AddUIVertexStream(verts, indices);
        }

        public void Begin()
        {
            verts.Clear();
            indices.Clear();
        }
        public void End() => SetVerticesDirty();

        void Vertex(float x, float y, Color color)
        {
            var v = UIVertex.simpleVert;
            v.position = new Vector3(x, -y, 0);
            v.color = color;
            verts.Add(v);
        }

        void Triangle(int a, int b, int c)
        {
            indices.Add(a);
            indices.Add(b);
            indices.Add(c);
        }

        public void Tri(Vector2 a, Vector2 b, Vector2 c, Color tint)
        {
            int k = verts.Count;
            Vertex(a.x, a.y, tint);
            Vertex(b.x, b.y, tint);
            Vertex(c.x, c.y, tint);
            Triangle(k, k + 1, k + 2);
        }

        public void Line(Vector2 a, Vector2 b, float w, Color tint)
        {
            int k = verts.Count;
            Vector2 d = (b - a).normalized;
            float x = -d.y * w * .5f, y = d.x * w * .5f;
            Vertex(a.x + x, a.y + y, tint);
            Vertex(b.x + x, b.y + y, tint);
            Vertex(b.x - x, b.y - y, tint);
            Vertex(a.x - x, a.y - y, tint);
            Triangle(k, k + 1, k + 2);
            Triangle(k, k + 2, k + 3);
        }

        static Vector2 Polar(float t) => new Vector2(Mathf.Cos(t), Mathf.Sin(t));

        public void Round(float x, float y, float w, float h, float radius, Color color)
        {
            if (w <= 0 || h <= 0) return;
            float r = Mathf.Clamp(radius, 0, Mathf.Min(w, h) * .5f);
            int k = verts.Count;
            Vertex(x + w * .5f, y + h * .5f, color);
            int n = r == 0 ? 0 : Mathf.Clamp(Mathf.CeilToInt(r * .63f), 3, 16);
            for (int corner = 0; corner < 4; ++corner)
            {
                float u = x + (corner == 0 || corner == 3 ? w - r : r);
                float v = y + (corner < 2 ? h - r : r);
                for (int j = 0; j <= n; ++j)
                {
                    float a = (corner + j / (float)Mathf.Max(1, n)) * (Mathf.PI * .5f);
                    Vertex(u + r * Mathf.Cos(a), v + r * Mathf.Sin(a), color);
                }
            }
            int count = 4 * (n + 1);
            for (int j = 0; j < count; ++j)
                Triangle(k, k + 1 + j, k + 1 + (j + 1) % count);
        }

        public void Circle(Vector2 centre, float r, float width, Color tint, int n = 30)
        {
            Vector2 last = new Vector2(r, 0);
            for (int j = 1; j <= n; ++j)
            {
                Vector2 p = Polar(j * 2 * Mathf.PI / n) * r;
                Line(centre + last, centre + p, width, tint);
                last = p;
            }
        }

        public void Icon(int kind, float x, float y, float scale, Color color)
        {
            var centre = new Vector2(x, y);
            Vector2 At(float u, float v) => centre + new Vector2(u * scale, v * scale);
            void Stroke(float a, float b, float c, float d, float w = 1.8f) =>
                Line(At(a, b), At(c, d), w * scale, color);
            void Ring(float a, float b, float r) => Circle(At(a, b), r * scale, 1.65f * scale, color, 20);
            switch (kind)
            {
            case 0: // wheel
                Ring(0, 0, 7);
                Ring(0, 0, 2.2f);
                for (int j = 0; j < 8; ++j)
                {
                    var dir = Polar(j * Mathf.PI * .25f) * scale;
                    Line(centre + dir * 2, centre + dir * 11, 1.6f * scale, color);
                }
                break;
            case 1: // square sail
                Stroke(0, -11, 0, 10);
                Stroke(-8, -7, 8, -7);
                Stroke(-9, 8, 9, 8);
                Stroke(-6, -6, -9, 4);
                Stroke(-9, 4, 8, 4);
                Stroke(5, -6, 8, 4);
                break;
            case 2:
                Ring(0, -7, 2.7f);
                Stroke(0, -4, 0, 10);
                Stroke(-6, -1, 6, -1);
                Stroke(-9, 3, -6, 7);
                Stroke(-6, 7, 0, 10);
                Stroke(0, 10, 6, 7);
                Stroke(6, 7, 9, 3);
                Stroke(-9, 3, -5, 4);
                Stroke(9, 3, 5, 4);
                break;
            case 3:
            case 4:
                float q = kind == 3 ? 1 : -1;
                Stroke(-10 * q, -8, 9 * q, -1);
                Stroke(-10 * q, -4, 7 * q, 4);
                Stroke(9 * q, -1, 7 * q, 4);
                Stroke(-9 * q, -10, -11 * q, -3);
                Ring(-4 * q, 6, 3);
                Ring(5 * q, 7, 2.5f);
                Stroke(-4 * q, 2, -4 * q, -1);
                break;
            case 5:
                Stroke(-8, 9, 4, -6, 3);
                Stroke(-2, -8, 9, 1, 4);
                Stroke(1, -9, 9, -2, 4);
                break;
            case 6: // cutlass
                Stroke(-9, 10, -4, 4, 2.6f);
                Stroke(-8, 1, -1, 8);
                Stroke(-6, 3, 9, -10);
                Stroke(-2, 6, 6, -3);
                Stroke(6, -3, 9, -10);
                break;
            case 7:
                Stroke(-9, -4, 10, -5, 3);
                Stroke(-7, -2, -10, 8, 4);
                Stroke(-6, -1, 6, -2);
                Stroke(-5, -5, -5, -9);
                Ring(-2, 1, 2);
                break;
            case 8: // telescope
                Stroke(-10, 7, 9, -2);
                Stroke(-10, 3, 6, -8);
                Stroke(5, -10, 10, 0, 3);
                Stroke(0, -6, 4, 3);
                Stroke(-10, 1, -7, 9);
                break;
            case 9: // ladder
                Stroke(-3, -10, -9, 10);
                Stroke(9, -10, 3, 10);
                for (int j = 0; j < 4; j++)
                    Stroke(-4 - 1.5f * j, -7 + 5 * j, 8 - 1.5f * j, -7 + 5 * j);
                break;
            case 10: // fish
                Stroke(-10, 0, -3, -5);
                Stroke(-3, -5, 6, 0);
                Stroke(6, 0, -3, 5);
                Stroke(-3, 5, -10, 0);
                Stroke(5, 0, 10, -5);
                Stroke(5, 0, 10, 5);
                Stroke(10, -5, 10, 5);
                Ring(-5, 0, .5f);
                break;
            case 11: // chart
                Stroke(-9, -7, -9, 10);
                Stroke(-3, -10, -3, 7);
                Stroke(3, -7, 3, 10);
                Stroke(9, -10, 9, 7);
                for (int j = 0; j < 2; j++)
                {
                    int v = j * 17 - 7;
                    Stroke(-9, v, -3, v - 3);
                    Stroke(-3, v - 3, 3, v);
                    Stroke(3, v, 9, v - 3);
                }
                break;
            case 12: // ship
                Stroke(-11, 4, 11, 4);
                Stroke(-10, 4, -5, 9);
                Stroke(-5, 9, 6, 9);
                Stroke(6, 9, 10, 4);
                Stroke(0, -11, 0, 4);
                Tri(At(-9, 1), At(-2, 1), At(-2, -9), color);
                Tri(At(2, -7), At(9, 1), At(2, 1), color);
                break;
            case 13: // sun
                Ring(0, 0, 5);
                for (int j = 0; j < 8; j++)
                {
                    var d = Polar(j * Mathf.PI * .25f) * scale;
                    Line(centre + d * 7, centre + d * 10, 1.6f * scale, color);
                }
                break;
            case 14: // viewpoint
                Stroke(-11, 0, -4, -6);
                Stroke(-4, -6, 4, -6);
                Stroke(4, -6, 11, 0);
                Stroke(-11, 0, -4, 6);
                Stroke(-4, 6, 4, 6);
                Stroke(4, 6, 11, 0);
                Ring(0, 0, 3);
                break;
            }
        }
    }
}
