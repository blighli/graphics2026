using UnityEngine;
using UnityEngine.Rendering;

[RequireComponent(typeof(Camera))]
public class OceanLab : MonoBehaviour {
    public Shader atmosphere, surface;
    Material sky, sea;
    VolumeClouds clouds;
    RainStreaks rain;
    static readonly int RainMistIntensity=Shader.PropertyToID("_RainMistIntensity");
    static readonly int OceanSunTint=Shader.PropertyToID("_OceanSunTint");
    static readonly int OceanWaterAbsorption=Shader.PropertyToID("_OceanWaterAbsorption");
    static readonly int SunDiskChordRadius=Shader.PropertyToID("_SunDiskChordRadius");
    static readonly Color[] SunSwatches = {
        Color.white, new Color32(255,199,145,255), new Color32(255,157,180,255),
        new Color32(173,212,255,255), new Color32(189,255,230,255),
    };
    static readonly Color[] WaterSwatches = {
        Color.white, new Color32(152,255,208,255), new Color32(129,185,255,255),
        new Color32(113,241,247,255), new Color32(247,218,157,255),
    };
    readonly OceanColorPicker sunPicker=new OceanColorPicker();
    readonly OceanColorPicker waterPicker=new OceanColorPicker();
    const float DefaultSunDiameter=2.1f;
    float sunDiameter=DefaultSunDiameter;
    int paletteSource;
    VolumeClouds.Preset cloudPreset=VolumeClouds.Preset.TowerCumulus;
    float cloudTime, cloudDensity=1;
    float rainTime, rainIntensity=.72f;
    bool pauseClouds;
    bool rainStreaks=true, rainMist=true, freezeRain;
    int controlsPage=2;
    bool autoSun;
    float day = .25f, angle = 6, amplitude = .65f, time;
    float density=.16f, depth=1.05f;
    bool waterScatter=true, sand=true;
    bool rayleigh = true, mie = true, reflection = true, highlight = true, paused, hidden;
    Camera cam;

    void Start() {
        cam = GetComponent<Camera>();
        cam.clearFlags = CameraClearFlags.SolidColor;
        cam.backgroundColor = Color.black;
        cam.farClipPlane = 4000;
        cam.nearClipPlane = .1f;
        cam.fieldOfView = 62;
        sky = new Material(atmosphere);
        sea = new Material(surface);
        clouds = new VolumeClouds();
        rain = new RainStreaks();
        // Fixed camera. A vertical backdrop covers the upper hemisphere.
        CreateGrid(1,1,sky,true);
        CreateGrid(320,300,sea,false);
        string[] args=System.Environment.GetCommandLineArgs();
        if (System.Array.IndexOf(args,"-rain")>=0)
            cloudPreset=VolumeClouds.Preset.RainCloud;
        if (System.Array.IndexOf(args,"-palette")>=0)
            controlsPage=3;
        if (System.Array.IndexOf(args,"-oceanPaletteTest")>=0)
            StartCoroutine(CapturePalette());
        else if (System.Array.IndexOf(args,"-oceanRainTest")>=0)
            StartCoroutine(CaptureRain());
        else if (System.Array.IndexOf(args,"-oceanCloudTest")>=0)
            StartCoroutine(CaptureClouds());
        else if (System.Array.IndexOf(args,"-oceanTest")>=0)
            StartCoroutine(Capture());
    }

    void OnDestroy() {
        clouds?.Dispose();
        rain?.Dispose();
        sunPicker.Dispose();
        waterPicker.Dispose();
        Shader.SetGlobalFloat(RainMistIntensity,0);
    }

    System.Collections.IEnumerator CapturePalette() {
        paused=pauseClouds=hidden=true;
        cloudPreset=VolumeClouds.Preset.TowerCumulus;
        cloudTime=0;
        day=.25f;
        time=2.1f;
        var rt=new RenderTexture(1280,720,24);
        cam.targetTexture=rt;
        yield return new WaitForSecondsRealtime(1);
        foreach (var shot in new[] {
            (Color.white,Color.white,DefaultSunDiameter,"palette-neutral"),
            (Color.white,Color.white,.91f,"palette-small-sun"),
            (SunSwatches[1],Color.white,DefaultSunDiameter,"palette-warm-sun"),
            (Color.white,WaterSwatches[1],DefaultSunDiameter,"palette-jade-water"),
            (Color.white,WaterSwatches[2],DefaultSunDiameter,"palette-blue-water"),
        }) {
            sunPicker.SetColor(shot.Item1);
            waterPicker.SetColor(shot.Item2);
            sunDiameter=shot.Item3;
            yield return null;
            yield return new WaitForEndOfFrame();
            SaveFrame(rt,shot.Item4);
        }
        Application.Quit();
    }

    System.Collections.IEnumerator CaptureRain() {
        paused=pauseClouds=hidden=freezeRain=true;
        cloudPreset=VolumeClouds.Preset.RainCloud;
        day=.42f;
        time=2.1f;
        var rt=new RenderTexture(1280,720,24);
        cam.targetTexture=rt;
        yield return new WaitForSecondsRealtime(1);
        foreach (var shot in new[] {
            (0f,0f,false,false,"rain-base"),
            (.72f,0f,false,true,"rain-mist"),
            (.72f,1.3f,true,true,"rain-showers"),
            (.72f,1.35f,true,true,"rain-motion"),
            (1f,1.3f,true,true,"rain-heavy"),
        }) {
            rainIntensity=shot.Item1;
            rainTime=shot.Item2;
            rainStreaks=shot.Item3;
            rainMist=shot.Item4;
            yield return null;
            yield return new WaitForEndOfFrame();
            SaveFrame(rt,shot.Item5);
        }
        Application.Quit();
    }

    System.Collections.IEnumerator CaptureClouds() {
        paused=pauseClouds=hidden=true;
        rainStreaks=rainMist=false;
        time=2.1f;
        var rt=new RenderTexture(1280,720,24);
        cam.targetTexture=rt;
        yield return new WaitForSecondsRealtime(1);
        foreach (var shot in new[] {
            (VolumeClouds.Preset.Clear,540,0f,"clouds-clear"),
            (VolumeClouds.Preset.TowerCumulus,540,0f,"clouds-cumulus"),
            (VolumeClouds.Preset.TowerCumulus,720,0f,"clouds-noon"),
            (VolumeClouds.Preset.TowerCumulus,390,0f,"clouds-sunrise"),
            (VolumeClouds.Preset.TowerCumulus,1050,0f,"clouds-sunset"),
            (VolumeClouds.Preset.RainCloud,540,0f,"clouds-overcast"),
            (VolumeClouds.Preset.RainCloud,720,0f,"clouds-rain-noon"),
            (VolumeClouds.Preset.RainCloud,390,0f,"clouds-rain-sunrise"),
            (VolumeClouds.Preset.RainCloud,1050,0f,"clouds-rain-sunset"),
            (VolumeClouds.Preset.TowerCumulus,540,12f,"clouds-drift"),
        }) {
            cloudPreset=shot.Item1;
            day=(shot.Item2-360)/720f;
            cloudTime=shot.Item3;
            yield return null;
            yield return new WaitForEndOfFrame();
            SaveFrame(rt,shot.Item4);
        }
        Application.Quit();
    }

    static void SaveFrame(RenderTexture target,string name) {
        var previous=RenderTexture.active;
        RenderTexture.active=target;
        var frame=new Texture2D(target.width,target.height,TextureFormat.RGB24,false);
        frame.ReadPixels(new Rect(0,0,target.width,target.height),0,0);
        RenderTexture.active=previous;
        System.IO.File.WriteAllBytes(System.IO.Path.Combine(Application.dataPath,"..",name+".png"),frame.EncodeToPNG());
        Destroy(frame);
    }

    System.Collections.IEnumerator Capture() {
        paused = true;
        cloudPreset=VolumeClouds.Preset.Clear;
        time = 2.1f;
        var rt = new RenderTexture(1280,720,24);
        cam.targetTexture = rt;
        yield return new WaitForSecondsRealtime(1);
        foreach (int capture in new[]{390,540,720,900,1050,721,722,723,724,-390,-720,-1050,1720}) {
            bool laterWaveFrame=capture==1720;
            int minute=laterWaveFrame?720:Mathf.Abs(capture);
            time=laterWaveFrame?3.4f:2.1f;
            day = (minute>=721 && minute<=724 ? 720 : minute)-360;
            day /= 720f;
            waterScatter=minute!=721;
            depth=minute==722?8:1.05f;
            density=minute==723?2.5f:.16f;
            reflection=sand=minute!=724;
            highlight=minute!=724 && capture>0;
            hidden = true;
            yield return null;
            yield return new WaitForEndOfFrame();
            string name=laterWaveFrame?"sun-720-later":minute==721?"no-scatter":minute==722?"deep":minute==723?"dense":minute==724?"volume":
                (capture<0?"no-glint-":"sun-")+minute;
            SaveFrame(rt,name);
        }
        Application.Quit();
    }

    void CreateGrid(int nx,int ny,Material mat,bool backdrop) {
        var obj = new GameObject(mat.shader.name,typeof(MeshFilter),typeof(MeshRenderer));
        var mesh = new Mesh { indexFormat = IndexFormat.UInt32 };
        var positions = new Vector3[(nx+1)*(ny+1)];
        var indices = new int[nx*ny*6];
        int n=0;
        for(int j=0;j<=ny;j++) for(int i=0;i<=nx;i++) {
            float u=2f*i/nx-1, v=(float)j/ny;
            int a=j*(nx+1)+i, b=a+nx+1;
            // Exponential spacing puts most of the vertices near the viewer.
            float z=2*Mathf.Pow(750,v);
            positions[a]=backdrop ? new Vector3(6000*u,5500*v-1997,2000)
                                  : new Vector3(u*(z*2.7f+1),0,z);
            if(i==nx || j==ny) continue;
            indices[n++]=a; indices[n++]=b; indices[n++]=a+1;
            indices[n++]=a+1; indices[n++]=b; indices[n++]=b+1;
        }
        mesh.vertices=positions;
        mesh.triangles=indices;
        mesh.RecalculateBounds();
        obj.GetComponent<MeshFilter>().sharedMesh=mesh;
        obj.GetComponent<MeshRenderer>().sharedMaterial=mat;
    }

    void Update() {
        if(!paused) time+=Time.deltaTime;
        if(!pauseClouds) cloudTime+=Time.deltaTime;
        bool wet=cloudPreset==VolumeClouds.Preset.RainCloud;
        if(wet && !freezeRain) rainTime+=Time.deltaTime;
        Shader.SetGlobalFloat(RainMistIntensity,wet && rainMist?rainIntensity:0);
        rain.SetRain(rainTime,wet && rainStreaks?rainIntensity:0);
        if(autoSun) {
            day=Mathf.Min(1,day+Time.deltaTime/45);
            if(day>=1) autoSun=false;
        }
        // Circle on the projection plane z=1. The centre lies below the horizon.
        float halfHeight=Mathf.Tan(cam.fieldOfView*Mathf.Deg2Rad*.5f);
        float span=halfHeight*cam.aspect*.79f;
        float peak=Mathf.Min(halfHeight*.79f,span*.85f);
        float radius=(span*span+peak*peak)/(2*peak);
        float theta=(2*day-1)*Mathf.Atan2(span,radius-peak);
        var sun=new Vector3(radius*Mathf.Sin(theta),Mathf.Max(0,peak+radius*(Mathf.Cos(theta)-1)),1).normalized;
        angle=Mathf.Asin(sun.y)*Mathf.Rad2Deg;
        Shader.SetGlobalVector("_OceanSun",sun);
        Shader.SetGlobalVector("_Optics",new Vector4(rayleigh?1:0,mie?1:0,reflection?1:0,highlight?1:0));
        Color sunlight=sunPicker.ColorLinear;
        var sunTint=new Vector3(sunlight.r,sunlight.g,sunlight.b);
        Shader.SetGlobalVector(OceanSunTint,sunTint);
        Color waterTint=waterPicker.ColorLinear;
        Shader.SetGlobalVector(OceanWaterAbsorption,new Vector3(
            .242f+AdditionalWaterAbsorption(waterTint.r),
            .042f+AdditionalWaterAbsorption(waterTint.g),
            .024f+AdditionalWaterAbsorption(waterTint.b)));
        // Chord distance between unit directions at the angular radius of the sun.
        Shader.SetGlobalFloat(SunDiskChordRadius,2*Mathf.Sin(.25f*sunDiameter*Mathf.Deg2Rad));
        clouds.UpdateAtlas(cloudPreset,cloudDensity,cloudTime,sun,sunTint);
        sea.SetVector("_Motion",new Vector4(time,amplitude,0,0));
        sea.SetVector("_Water",new Vector4(waterScatter?1:0,density,depth,sand?1:0));
        transform.rotation=Quaternion.identity;
    }

    static float AdditionalWaterAbsorption(float transmission) {
        // The palette adds a per-channel transmission loss over a reference distance.
        return -Mathf.Log(Mathf.Max(.035f,transmission))/5.5f;
    }

    void OnGUI() {
        float scale=Mathf.Min(Screen.height/720f,Screen.width/720f);
        GUI.matrix=Matrix4x4.Scale(Vector3.one*scale);
        if(hidden) { if(GUI.Button(new Rect(16,16,80,28),"Controls")) hidden=false; return; }
        GUI.backgroundColor=new Color(.08f,.16f,.24f,.96f);
        int panelHeight=controlsPage==3?468:396;
        GUILayout.BeginArea(new Rect(16,Screen.height/scale-panelHeight-12,240,panelHeight),GUI.skin.window);
        int minutes=360+Mathf.RoundToInt(day*720);
        GUILayout.Label($"  {minutes/60:00}:{minutes%60:00}    /    Sun altitude   {angle:F1}°");
        GUI.changed=false;
        day=GUILayout.HorizontalSlider(day,0,1);
        if(GUI.changed) autoSun=false;
        GUILayout.BeginHorizontal();
        if(GUILayout.Button("Sunrise")) {day=1f/24;autoSun=false;}
        if(GUILayout.Button("Noon")) {day=.5f;autoSun=false;}
        if(GUILayout.Button("Sunset")) {day=23f/24;autoSun=false;}
        GUILayout.EndHorizontal();
        if(GUILayout.Button(autoSun?"Pause sun":"Play sun path")) {
            if(!autoSun && day>=1f) day=0;
            autoSun=!autoSun;
        }
        GUILayout.Space(8);
        GUILayout.Label("Wave amplitude     "+amplitude.ToString("F2")+" ×");
        amplitude=GUILayout.HorizontalSlider(amplitude,0,1.5f);
        GUILayout.Space(8);
        controlsPage=GUILayout.Toolbar(controlsPage,new[]{"Water","Sky","Weather","Palette"});
        if(controlsPage==0) {
            GUILayout.BeginHorizontal();
            if(GUILayout.Button("Glass sea")) {depth=1.05f; density=.16f; amplitude=.65f; sand=waterScatter=true;}
            if(GUILayout.Button("Deep sea")) {depth=9; density=1; amplitude=1; sand=waterScatter=true;}
            GUILayout.EndHorizontal();
            waterScatter=GUILayout.Toggle(waterScatter,"  Water in-scattering");
            sand=GUILayout.Toggle(sand,"  Sandy bottom");
            GUILayout.Label($"Particle density    {density:F2} x");
            density=GUILayout.HorizontalSlider(density,0,3);
            GUILayout.Label($"Base depth    {depth:F1} m");
            depth=GUILayout.HorizontalSlider(depth,1,35);
        } else if(controlsPage==1) {
            rayleigh=GUILayout.Toggle(rayleigh,"  Rayleigh scattering");
            mie=GUILayout.Toggle(mie,"  Mie scattering (HG)");
            reflection=GUILayout.Toggle(reflection,"  Fresnel sky reflection");
            highlight=GUILayout.Toggle(highlight,"  GGX sun glint");
        } else if(controlsPage==2) {
            cloudPreset=(VolumeClouds.Preset)GUILayout.SelectionGrid((int)cloudPreset,
                new[]{"Clear","Cumulus tower","Rain sky"},3);
            GUILayout.Label($"Cloud density    {cloudDensity:F2} x");
            cloudDensity=GUILayout.HorizontalSlider(cloudDensity,.35f,1.55f);
            pauseClouds=GUILayout.Toggle(pauseClouds,"  Pause cloud drift");
            if(cloudPreset==VolumeClouds.Preset.RainCloud) {
                GUILayout.Label($"Rain intensity    {rainIntensity:P0}");
                rainIntensity=GUILayout.HorizontalSlider(rainIntensity,0,1);
                GUILayout.BeginHorizontal();
                rainStreaks=GUILayout.Toggle(rainStreaks," Rain streaks");
                rainMist=GUILayout.Toggle(rainMist," Sea mist");
                GUILayout.EndHorizontal();
            }
        } else {
            paletteSource=GUILayout.Toolbar(paletteSource,new[]{"Sunlight","Seawater"});
            if(paletteSource==0) {
                sunPicker.Draw(SunSwatches);
                GUILayout.Label($"Sun diameter    {sunDiameter:F1}°");
                sunDiameter=GUILayout.HorizontalSlider(sunDiameter,.5f,4f);
            } else {
                waterPicker.Draw(WaterSwatches);
            }
        }
        GUILayout.Space(12);
        if(GUILayout.Button(paused?"Resume waves":"Pause waves")) paused=!paused;
        if(GUILayout.Button("Hide controls")) hidden=true;
        GUILayout.EndArea();
    }
}



