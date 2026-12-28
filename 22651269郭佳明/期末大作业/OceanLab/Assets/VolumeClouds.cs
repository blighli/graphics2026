using System;
using UnityEngine;

public sealed class VolumeClouds : IDisposable
{
    public enum Preset { Clear, TowerCumulus, RainCloud }

    // The matching volume bounds and channel layout are in Tools/bake_clouds.py.
    const float AtlasInterval = 1f / 12f;

    static readonly int CloudAtlas = Shader.PropertyToID("_OceanCloudAtlas");
    static readonly int CloudEnabled = Shader.PropertyToID("_OceanCloudEnabled");
    static readonly int Overcast = Shader.PropertyToID("_OceanOvercast");
    readonly Texture3D[] volumes = new Texture3D[3];
    readonly Material material;
    readonly RenderTexture atlas;

    Preset lastPreset = Preset.Clear;
    float lastDensity;
    float lastWindTime;
    Vector3 lastSun;
    Vector3 lastSunTint;

    public VolumeClouds()
    {
        var shader = Resources.Load<Shader>("VolumeCloudAtlas");
        material = new Material(shader);
        atlas = new RenderTexture(768, 288, 0, RenderTextureFormat.ARGBHalf, RenderTextureReadWrite.Linear)
        {
            name = "Cloud radiance and opacity",
            filterMode = FilterMode.Trilinear,
            wrapMode = TextureWrapMode.Clamp,
            useMipMap = true,
            autoGenerateMips = false,
        };
        Shader.SetGlobalTexture(CloudAtlas, atlas);
        Shader.SetGlobalFloat(CloudEnabled, 0);
        Shader.SetGlobalFloat(Overcast, 0);
    }

    public void UpdateAtlas(Preset preset, float density, float windTime, Vector3 sun, Vector3 sunTint)
    {
        if (preset == Preset.Clear)
        {
            Shader.SetGlobalFloat(CloudEnabled, 0);
            Shader.SetGlobalFloat(Overcast, 0);
            lastPreset = preset;
            return;
        }

        bool changed = preset != lastPreset || !Mathf.Approximately(density, lastDensity)
                    || (sunTint - lastSunTint).sqrMagnitude > .000001f;
        bool windMoved = Mathf.Abs(windTime - lastWindTime) >= AtlasInterval;
        bool sunMoved = (sun - lastSun).sqrMagnitude >= .000012f;
        if (!changed && !windMoved && !sunMoved) return;

        material.SetTexture("_DensityVolume", GetVolume(preset));
        bool rain = preset == Preset.RainCloud;
        material.SetFloat("_RainVolume", rain ? 1 : 0);
        float drift = Mathf.Sin(windTime * .012f);
        material.SetVector("_VolumeOffset", new Vector4(drift * 920, 0, drift * -250, 0));
        material.SetFloat("_DensityMultiplier", rain ? Mathf.Lerp(.80f, 1.28f, Mathf.InverseLerp(.35f, 1.55f, density)) : density);
        Graphics.Blit(null, atlas, material, 0);
        atlas.GenerateMips();
        Shader.SetGlobalTexture(CloudAtlas, atlas);
        Shader.SetGlobalFloat(CloudEnabled, 1);
        Shader.SetGlobalFloat(Overcast, rain ? 1 : 0);
        lastPreset = preset;
        lastDensity = density;
        lastWindTime = windTime;
        lastSun = sun;
        lastSunTint = sunTint;
    }

    Texture3D GetVolume(Preset preset)
    {
        int index = (int)preset;
        if (volumes[index] != null) return volumes[index];

        bool rain = preset == Preset.RainCloud;
        int width = rain ? 112 : 224;
        int height = rain ? 48 : 96;
        int depth = rain ? 112 : 192;
        var data = Resources.Load<TextAsset>("CloudVolumes/" + preset);
        if (data == null)
            throw new InvalidOperationException("Invalid baked cloud volume for " + preset);
        var voxels = data.GetData<byte>();
        if (voxels.Length != width * height * depth)
            throw new InvalidOperationException("Incorrect cloud volume dimensions for " + preset);

        var volume = new Texture3D(width, height, depth, TextureFormat.R8, false)
        {
            name = preset.ToString(),
            filterMode = FilterMode.Bilinear,
            wrapModeU = rain ? TextureWrapMode.Repeat : TextureWrapMode.Clamp,
            wrapModeV = TextureWrapMode.Clamp,
            wrapModeW = rain ? TextureWrapMode.Repeat : TextureWrapMode.Clamp,
        };
        volume.SetPixelData(voxels, 0);
        volume.Apply(false, true);
        Resources.UnloadAsset(data);
        volumes[index] = volume;
        return volume;
    }

    public void Dispose()
    {
        Shader.SetGlobalFloat(CloudEnabled, 0);
        Shader.SetGlobalFloat(Overcast, 0);
        Shader.SetGlobalTexture(CloudAtlas, null);
        atlas.Release();
        UnityEngine.Object.Destroy(atlas);
        UnityEngine.Object.Destroy(material);
        foreach (var volume in volumes)
            if (volume != null) UnityEngine.Object.Destroy(volume);
    }
}
