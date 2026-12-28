using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.Rendering.Universal;

[InitializeOnLoad]
public static class OceanSetup {
    const string scene = "Assets/Ocean.unity";
    static OceanSetup() {
        EditorApplication.delayCall += () => {
            if (!System.IO.File.Exists(scene) && !EditorApplication.isPlayingOrWillChangePlaymode)
                Create();
        };
    }

    [MenuItem("Ocean/Open demo")]
    public static void Create() {
        if (System.IO.File.Exists(scene)) {
            if (EditorSceneManager.SaveCurrentModifiedScenesIfUserWantsTo())
                EditorSceneManager.OpenScene(scene);
            return;
        }
        if (!EditorSceneManager.SaveCurrentModifiedScenesIfUserWantsTo()) return;
        var pipeline = AssetDatabase.LoadAssetAtPath<UniversalRenderPipelineAsset>("Assets/OceanURP.asset");
        if (!pipeline) {
            var renderer = ScriptableObject.CreateInstance<UniversalRendererData>();
            AssetDatabase.CreateAsset(renderer,"Assets/OceanRenderer.asset");
            pipeline = UniversalRenderPipelineAsset.Create(renderer);
            AssetDatabase.CreateAsset(pipeline,"Assets/OceanURP.asset");
        }
        GraphicsSettings.defaultRenderPipeline = pipeline;
        QualitySettings.renderPipeline = pipeline;
        PlayerSettings.colorSpace = ColorSpace.Linear;
        var s = EditorSceneManager.NewScene(NewSceneSetup.EmptyScene);
        var go = new GameObject("Ocean Lab",typeof(Camera));
        go.tag = "MainCamera";
        var demo = go.AddComponent<OceanLab>();
        demo.atmosphere = Shader.Find("Ocean/Atmosphere");
        demo.surface = Shader.Find("Ocean/Surface");
        go.transform.position = new Vector3(0,3,0);
        EditorSceneManager.SaveScene(s,scene);
        EditorBuildSettings.scenes = new[]{new EditorBuildSettingsScene(scene,true)};
        AssetDatabase.SaveAssets();
    }
}
