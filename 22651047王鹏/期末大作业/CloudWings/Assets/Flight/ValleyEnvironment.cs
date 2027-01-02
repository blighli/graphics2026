using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Rendering;

namespace CloudWings
{
    // 两套布景共享飞行器、相机和六个光环。切换时不重载场景，也不重置控制器。
    internal sealed class ValleyEnvironment
    {
        public bool Visible => valley && valley.activeSelf;
        readonly GameObject valley;
        readonly List<GameObject> gridObjects = new();
        readonly Camera eye;
        readonly Light sun;
        readonly Mesh ridges;
        readonly Material dawn, rock, sea;
        readonly Material gridSky = RenderSettings.skybox;
        readonly Color sky = RenderSettings.ambientSkyColor, horizon = RenderSettings.ambientEquatorColor;
        readonly Color ground = RenderSettings.ambientGroundColor, fog = RenderSettings.fogColor;
        readonly float nearFog = RenderSettings.fogStartDistance, farFog = RenderSettings.fogEndDistance;
        readonly float farClip, intensity;
        readonly Color sunlight;
        readonly Quaternion direction;
        readonly List<(TrailRenderer trail, float width, float time)> trails = new();

        // 放在 Resources 下，保证独立播放器也能加载仅由运行时代码使用的着色器。
        static Material Load(string name)
        {
            var shader = Resources.Load<Shader>("Valley/" + name);
            return shader && shader.isSupported ? new Material(shader) : null;
        }

        public ValleyEnvironment(FlightCourse course)
        {
            eye = course.chase;
            farClip = eye.farClipPlane;
            sun = RenderSettings.sun;
            direction = sun.transform.rotation;
            intensity = sun.intensity;
            sunlight = sun.color;
            dawn = Load("Dawn");
            rock = Load("Hills");
            sea = Load("Clouds");
            if (!dawn || !rock || !sea)
            {
                Debug.LogWarning("[Valley] Unsupported shaders. Keeping the grid environment.");
                return;
            }

            Transform track = course.transform.Find("Track");
            Transform gates = course.gates[0].parent;
            foreach (Transform item in track)
                if (item != gates && item.gameObject.activeSelf) gridObjects.Add(item.gameObject);
            foreach (Transform item in gates)
                if (item.name == "Gate beacon" || item.name == "Beacon tip") gridObjects.Add(item.gameObject);
            foreach (var trail in course.aircraft.GetComponentsInChildren<TrailRenderer>())
                trails.Add((trail, trail.widthMultiplier, trail.time));

            valley = new GameObject("Cloud valley");
            valley.transform.SetParent(course.transform, false);
            valley.SetActive(false);
            ridges = ValleyMesh.Build(course.gates);
            Surface(valley, ridges, rock);
            var clouds = new GameObject("Cloud layer");
            clouds.transform.SetParent(valley.transform, false);
            clouds.transform.localPosition = new Vector3(0, -.8f, 182);
            clouds.transform.localScale = new Vector3(185, 1, 185);
            // 复用训练场景中的平面网格，云层由片元着色器生成。
            var plane = track.Find("Grid (2 m and 10 m)").GetComponent<MeshFilter>();
            Surface(clouds, plane.sharedMesh, sea);
        }

        static void Surface(GameObject obj, Mesh mesh, Material material)
        {
            obj.AddComponent<MeshFilter>().sharedMesh = mesh;
            var renderer = obj.AddComponent<MeshRenderer>();
            renderer.sharedMaterial = material;
            renderer.shadowCastingMode = ShadowCastingMode.Off;
            renderer.receiveShadows = false;
        }

        public void Toggle()
        {
            if (!valley) return;
            bool show = !Visible;
            valley.SetActive(show);
            foreach (var item in gridObjects) item.SetActive(!show);
            RenderSettings.skybox = show ? dawn : gridSky;
            RenderSettings.fogStartDistance = show ? 26 : nearFog;
            RenderSettings.fogEndDistance = show ? 175 : farFog;
            RenderSettings.fogColor = show ? new Color(.993f, .87f, .75f) : fog;
            RenderSettings.ambientSkyColor = show ? new Color(.75f, .856f, .981f) : sky;
            RenderSettings.ambientEquatorColor = show ? new Color(.63f, .76f, .9f) : horizon;
            RenderSettings.ambientGroundColor = show ? new Color(.48f, .57f, .71f) : ground;
            sun.transform.rotation = show ? Quaternion.LookRotation(-ValleyMesh.Sun, Vector3.up) : direction;
            sun.intensity = show ? 1.2f : intensity;
            sun.color = show ? new Color(1, .91f, .78f) : sunlight;
            eye.farClipPlane = show ? 830 : farClip;
            foreach (var (trail, width, time) in trails)
            {
                trail.widthMultiplier = show ? .066f : width;
                trail.time = show ? .78f : time;
            }
        }

        public void Release()
        {
            if (Visible && sun && eye) Toggle();
            if (valley) Object.Destroy(valley);
            if (ridges) Object.Destroy(ridges);
            if (dawn) Object.Destroy(dawn);
            if (rock) Object.Destroy(rock);
            if (sea) Object.Destroy(sea);
        }
    }
}
