using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Rendering;
using Random = UnityEngine.Random;

namespace CloudWings
{
    // 山体和松树共用一个网格。三角形之间不共享顶点，以保留每个面的明暗差异。
    internal sealed class ValleyMesh
    {
        internal static readonly Vector3 Sun = new Vector3(.44f, .59f, 1f).normalized;
        readonly List<Vector3> vertices = new();
        readonly List<Color> colors = new();
        readonly List<int> indices = new();
        readonly Transform[] gates;

        ValleyMesh(Transform[] gates) => this.gates = gates;
        static float Range(float a, float b) => Random.Range(a, b);

        public static Mesh Build(Transform[] gates)
        {
            var state = Random.state;
            try
            {
                Random.InitState(80219);
                var valley = new ValleyMesh(gates);
                valley.BuildRidges();
                var mesh = new Mesh { name = "Cloud ridges", indexFormat = IndexFormat.UInt32 };
                mesh.SetVertices(valley.vertices);
                mesh.SetColors(valley.colors);
                mesh.SetTriangles(valley.indices, 0);
                mesh.UploadMeshData(true);
                return mesh;
            }
            finally { Random.state = state; }
        }

        float CenterX(float z)
        {
            Vector3 prev = Vector3.zero;
            foreach (var gate in gates)
            {
                var p = gate.position;
                if (z <= p.z) return Mathf.Lerp(prev.x, p.x, Mathf.InverseLerp(prev.z, p.z, z));
                prev = p;
            }
            return prev.x;
        }

        // 将近处岩壁的顶点推离航道中心，给各光环和机翼留出可见空间。
        Vector3 OutsideRoute(Vector3 p)
        {
            if (p.z > 432) return p;
            float center = CenterX(p.z);
            float width = 14.8f + 1.4f * Mathf.Sin(p.z * .122f)
                + Mathf.SmoothStep(0, 21f, Mathf.InverseLerp(gates[^1].position.z, 390f, p.z));
            float offset = p.x - center;
            if (Mathf.Abs(offset) < width)
                p.x = center + Mathf.Sign(offset) * Mathf.Lerp(width, Mathf.Abs(offset), .11f);
            return p;
        }

        void Face(Vector3 a, Vector3 b, Vector3 c, Color lit, Color shade)
        {
            a = OutsideRoute(a);
            b = OutsideRoute(b);
            c = OutsideRoute(c);
            var normal = Vector3.Cross(b - a, c - a).normalized;
            float diffuse = Mathf.Clamp01(Vector3.Dot(normal, Sun));
            Color color = Color.Lerp(shade, lit, Mathf.Pow(diffuse, .75f)) * Range(.88f, 1.06f);
            color.a = 1;
            int start = vertices.Count;
            vertices.Add(a); vertices.Add(b); vertices.Add(c);
            colors.Add(color); colors.Add(color); colors.Add(color);
            indices.Add(start); indices.Add(start + 1); indices.Add(start + 2);
        }

        void Pine(Vector3 root, float size)
        {
            var lit = new Color(.31f, .48f, .145f);
            var shade = new Color(.006f, .052f, .066f);
            float scale = Range(.84f, 1.18f);
            for (int k = 0; k < 3; k++)
            {
                float radius = (.235f - .047f * k) * size * scale;
                Vector3 p = root + Vector3.up * (k * .24f * size - .11f);
                Vector3 tip = p + Vector3.up * (.61f - .035f * k) * size;
                float phase = Range(0, 1);
                for (int j = 0; j < 6; j++)
                {
                    float a = j * Mathf.PI / 3 + phase;
                    float b = (j + 1) * Mathf.PI / 3 + phase;
                    Face(p + new Vector3(Mathf.Cos(a), 0, Mathf.Sin(a)) * radius, tip,
                        p + new Vector3(Mathf.Cos(b), 0, Mathf.Sin(b)) * radius, lit, shade);
                }
                shade *= 1.2f;
                lit *= 1.1f;
            }
        }

        void Hill(float x, float z, float radius, float height, bool near, bool wooded)
        {
            int count = near ? 18 : 11;
            float rx = radius * Range(.85f, 1.28f);
            float rz = radius * Range(.8f, 1.17f);
            var peak = new Vector3(x + Range(-.17f, .17f) * radius, height, z + Range(-.34f, .34f) * radius);
            float[] level = { -9, height * .235f, height * .51f, height * .72f, height * .865f, height * .985f };
            float[] width = wooded ? new[] { 1.44f, 1f, .845f, .776f, .669f, .545f }
                : new[] { 1.56f, 1.25f, .98f, .675f, .44f, .13f };
            var ring = new Vector3[level.Length, count];
            float phase = Range(0, 2);
            var sunRock = new Color(.49f, .361f, .272f);
            var darkRock = new Color(.013f, .080f, .142f);
            if (Range(0, 1) < .44f)
            {
                sunRock = new Color(.446f, .372f, .31f);
                darkRock = new Color(.033f, .065f, .126f);
            }
            float variation = Range(.68f, 1.1f);
            sunRock *= variation;
            darkRock *= variation;
            for (int j = 0; j < count; j++)
            {
                float a = j * Mathf.PI * 2 / count + phase;
                float taper = Range(.81f, 1.166f), tilt = Range(-1, 1);
                for (int k = 0; k < level.Length; k++)
                {
                    float w = width[k] * taper * Range(.93f, 1.074f);
                    float roughness = k == 5 && wooded ? .022f : .076f;
                    float h = level[k] + roughness * height * (Range(-1, 1) + tilt) * .72f;
                    var point = new Vector3(x + Mathf.Cos(a) * rx * w, h, z + Mathf.Sin(a) * rz * w);
                    ring[k, j] = point + (peak - new Vector3(x, height, z)) * (k * .2f);
                }
            }
            var sunGrass = new Color(.887f, .78f, .187f);
            var darkGrass = new Color(.026f, .189f, .129f);
            for (int j = 0; j < count; j++)
            {
                int next = (j + 1) % count;
                for (int i = 0; i < level.Length - 1; i++)
                {
                    Color lit = sunRock, shade = darkRock;
                    if (i == 4 && wooded) { lit = sunGrass; shade = darkGrass; }
                    if (i >= 3 && !wooded && height > 56 && (i == 4 || Range(0, 1) < .31f))
                    {
                        float snow = height > 82 ? 1f : .62f;
                        lit = Color.Lerp(sunRock, new Color(1, .95f, .827f), snow);
                        shade = Color.Lerp(darkRock, new Color(.429f, .66f, .867f), snow);
                    }
                    Face(ring[i, j], ring[i + 1, j], ring[i + 1, next], lit, shade);
                    Face(ring[i, j], ring[i + 1, next], ring[i, next], lit, shade);
                }
                Face(ring[5, j], peak, ring[5, next], wooded ? sunGrass : sunRock, wooded ? darkGrass : darkRock);
                if (!wooded) continue;
                if (Range(0, 1) < .79f) Pine(Vector3.Lerp(ring[5, j], peak, Range(0, .8f)) - Vector3.up * .09f, Range(1.24f, 3.94f));
                if (Range(0, 1) < .47f) Pine(ring[4, j] - Vector3.up * .12f, Range(.78f, 2.23f));
            }
        }

        void BuildRidges()
        {
            for (int side = -1; side <= 1; side += 2)
            {
                for (int j = -1; j < 18; j++)
                {
                    float z = j * 23 + Range(-5, 5);
                    float x = CenterX(z) + side * Range(21, 41);
                    float h = Range(3, 17);
                    Hill(x, z, Range(4.6f, 8.1f), h, true, true);
                    if (j % 2 == 0)
                        Hill(x + side * Range(9, 19), z + Range(-4, 5), Range(5, 9), h * Range(1.15f, 1.43f), true, true);
                }
                for (int j = 0; j < 13; j++)
                {
                    float z = j * 37 + Range(-7, 7);
                    Hill(CenterX(z) + side * Range(60, 107), z, Range(12, 22), Range(18, 38), true, false);
                }
                for (int j = 0; j < 10; j++)
                {
                    float z = j * 54 + Range(-11, 11);
                    Hill(side * Range(141, 212), z, Range(34, 53), Range(39, 97), false, false);
                }
            }
            for (int i = -6; i <= 6; i++) Hill(i * 40, 465 + Range(-20, 33), Range(27, 50), Range(26, 75), false, false);
            for (int i = -6; i <= 6; i++) Hill(i * 52, 548 + Range(-32, 33), Range(50, 109), Range(32, 113), false, false);
        }
    }
}
