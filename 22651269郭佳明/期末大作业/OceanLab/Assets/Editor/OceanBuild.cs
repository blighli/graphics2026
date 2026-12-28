using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEngine;

public static class OceanBuild {
    public static void Windows() {
        OceanSetup.Create();
        PlayerSettings.fullScreenMode = FullScreenMode.Windowed;
        PlayerSettings.defaultScreenWidth = 1280;
        PlayerSettings.defaultScreenHeight = 720;
        PlayerSettings.resizableWindow = true;
        PlayerSettings.runInBackground = true;
        var report = BuildPipeline.BuildPlayer(new[]{"Assets/Ocean.unity"},
            "../OceanDemo/OceanDemo.exe", BuildTarget.StandaloneWindows64, BuildOptions.None);
        if (report.summary.result != BuildResult.Succeeded)
            throw new System.Exception("Ocean build failed");
    }
}
