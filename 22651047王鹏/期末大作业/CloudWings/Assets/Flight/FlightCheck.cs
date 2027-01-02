using UnityEngine;
using System;
using System.Collections;
using System.IO;

namespace CloudWings
{
    // 独立播放器带 -verifyFlight 参数时，运行实际镜头和计分流程，记录关键画面。
    public sealed class FlightCheck : MonoBehaviour
    {
#if !UNITY_EDITOR
        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
        static void Install()
        {
            if (Array.IndexOf(Environment.GetCommandLineArgs(), "-verifyFlight") < 0) return;
            var course=FindFirstObjectByType<FlightCourse>();
            if (course) course.gameObject.AddComponent<FlightCheck>();
            else Application.Quit(2);
        }
#endif
        bool framesValid = true;

        // 后台播放器可能没有可读的窗口缓冲区。单独渲染同一台相机，保留无界面的课堂插图。
        void Capture(string name)
        {
            var cam = GetComponent<FlightCourse>().chase;
            var oldTarget = cam.targetTexture;
            var oldActive = RenderTexture.active;
            const int width = 1600, height = 900;
            var target = RenderTexture.GetTemporary(width, height, 24, RenderTextureFormat.ARGB32, RenderTextureReadWrite.sRGB, 4);
            var image = new Texture2D(width, height, TextureFormat.RGB24, false);
            try
            {
                cam.targetTexture = target;
                cam.Render();
                RenderTexture.active = target;
                image.ReadPixels(new Rect(0, 0, width, height), 0, 0);
                image.Apply();
                float min = 1, max = 0;
                for (int y = 8; y < height; y += 16)
                for (int x = 8; x < width; x += 16)
                {
                    float value = image.GetPixel(x, y).grayscale;
                    min = Mathf.Min(min, value);
                    max = Mathf.Max(max, value);
                }
                if (max - min < .08f) throw new InvalidDataException("Blank image: " + name);
                string path = Path.Combine(Application.temporaryCachePath, "CloudWings-" + name + ".png");
                File.WriteAllBytes(path, image.EncodeToPNG());
                Debug.Log("[FlightCheck] " + path);
            }
            catch (Exception ex)
            {
                framesValid = false;
                Debug.LogException(ex);
            }
            finally
            {
                cam.targetTexture = oldTarget;
                RenderTexture.active = oldActive;
                RenderTexture.ReleaseTemporary(target);
                Destroy(image);
            }
        }

        bool CheckSwitch(FlightCourse course)
        {
            var plane = course.Plane;
            var position = plane.Position;
            var attitude = plane.Attitude;
            var state = course.State;
            float time = course.Elapsed;
            int count = course.Passed;
            bool old = course.InValley;
            course.ToggleScenery();
            return old != course.InValley && course.Plane == plane && plane.Position == position
                && plane.Attitude == attitude && course.State == state && course.Passed == count
                && course.Elapsed == time && course.gates[0].gameObject.activeInHierarchy;
        }

        IEnumerator Start()
        {
            var course = GetComponent<FlightCourse>();
            QualitySettings.vSyncCount = 0;
            Application.runInBackground = true;
            Application.targetFrameRate = -1;
            Time.captureFramerate = 30;
            var end = new WaitForEndOfFrame();
            for (int i = 0; i < 8; i++) yield return end;

            bool ok = true;
            float gridTime = 0;
            for (int pass = 0; pass < 2; pass++)
            {
                course.ResetRun();
                if (pass == 1) ok &= CheckSwitch(course);
                bool valley = pass == 1;
                ok &= course.InValley == valley;
                string mode = valley ? "valley" : "grid";
                yield return end;
                Capture(mode + "-start");
                course.ToggleDemo();
                bool bankSeen = false;
                for (int i = 0; i < 900; i++)
                {
                    yield return end;
                    if (i == 93) Capture(mode + "-turn");
                    if (i == 110 && !valley)
                    {
                        // 飞行中切换，暂停后再切回。测试同一位置、同一朝向的两种布景。
                        Capture("grid-pair");
                        ok &= CheckSwitch(course);
                        course.ToggleFlight();
                        float pausedAt = course.Elapsed;
                        yield return end;
                        Capture("valley-pair");
                        ok &= course.State == FlightCourse.Phase.Paused && course.Elapsed == pausedAt;
                        ok &= CheckSwitch(course);
                        course.ToggleFlight();
                        Debug.Log("[FlightCheck] Switch and pause: " + ok);
                    }
                    if (!valley && i == 142) { course.ToggleView(); course.axes.gameObject.SetActive(true); }
                    if (!valley && i == 155) Capture("axes");
                    if (!valley && i == 160) { course.ToggleView(); course.axes.gameObject.SetActive(false); }
                    if (!bankSeen && course.Plane.Roll < -20f)
                    {
                        bankSeen = true;
                        Capture(mode + "-bank");
                    }
                    if (course.State != FlightCourse.Phase.Flying) break;
                }
                Capture(mode + "-end");
                ok &= bankSeen && course.State == FlightCourse.Phase.Finished && course.Passed == course.gates.Length;
                if (!valley) gridTime = course.Elapsed;
                else ok &= Mathf.Abs(gridTime - course.Elapsed) < .001f;
                Debug.Log($"[FlightCheck] {mode}: {course.State} {course.Passed}/{course.gates.Length} {course.Elapsed:F2} s");
            }
            ok &= framesValid;
            Debug.Log("[FlightCheck] " + (ok ? "PASS" : "FAIL"));
            Application.Quit(ok ? 0 : 1);
        }
    }
}
