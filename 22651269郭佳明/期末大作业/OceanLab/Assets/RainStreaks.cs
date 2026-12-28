using System;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Rendering;

public sealed class RainStreaks : IDisposable
{
    const int DropCount = 2900;
    static readonly int RainFall = Shader.PropertyToID("_RainFall");
    readonly GameObject obj;
    readonly Mesh mesh;
    readonly Material material;
    readonly MeshRenderer renderer;

    public RainStreaks()
    {
        var shader = Resources.Load<Shader>("RainStreaks");
        material = new Material(shader);
        mesh = CreateMesh();
        obj = new GameObject("Rain streaks", typeof(MeshFilter), typeof(MeshRenderer));
        obj.GetComponent<MeshFilter>().sharedMesh = mesh;
        renderer = obj.GetComponent<MeshRenderer>();
        renderer.sharedMaterial = material;
        renderer.shadowCastingMode = ShadowCastingMode.Off;
        renderer.receiveShadows = false;
        renderer.enabled = false;
    }

    public void SetRain(float time, float intensity)
    {
        renderer.enabled = intensity > .001f;
        if (renderer.enabled) material.SetVector(RainFall, new Vector4(time, intensity, 0, 0));
    }

    static Mesh CreateMesh()
    {
        int vertexCount = DropCount * 4;
        var corners = new Vector2[vertexCount];
        var seeds = new List<Vector4>(vertexCount);
        var triangles = new int[DropCount * 6];
        var random = new System.Random(416);
        for (int drop = 0; drop < DropCount; drop++)
        {
            var seed = new Vector4((float)random.NextDouble(), (float)random.NextDouble(),
                                   (float)random.NextDouble(), (float)random.NextDouble());
            int vertex = drop * 4;
            corners[vertex] = Vector2.zero;
            corners[vertex + 1] = Vector2.right;
            corners[vertex + 2] = Vector2.one;
            corners[vertex + 3] = Vector2.up;
            for (int corner = 0; corner < 4; corner++) seeds.Add(seed);
            int index = drop * 6;
            triangles[index] = vertex;
            triangles[index + 1] = vertex + 2;
            triangles[index + 2] = vertex + 1;
            triangles[index + 3] = vertex;
            triangles[index + 4] = vertex + 3;
            triangles[index + 5] = vertex + 2;
        }

        var mesh = new Mesh { name = "Shader-animated rain quads" };
        mesh.vertices = new Vector3[vertexCount];
        mesh.uv = corners;
        mesh.SetUVs(1, seeds);
        mesh.SetTriangles(triangles, 0, false);
        // A fixed camera looks down +Z. The vertices get their world positions in the shader.
        mesh.bounds = new Bounds(new Vector3(0, 12, 32), new Vector3(228, 32, 66));
        mesh.UploadMeshData(true);
        return mesh;
    }

    public void Dispose()
    {
        UnityEngine.Object.Destroy(obj);
        UnityEngine.Object.Destroy(mesh);
        UnityEngine.Object.Destroy(material);
    }
}
