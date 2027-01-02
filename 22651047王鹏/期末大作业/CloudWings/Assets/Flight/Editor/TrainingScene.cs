using System;
using System.IO;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.Rendering.Universal;
using UnityEditor;
using UnityEditor.SceneManagement;
using static CloudWings.Editor.TrainingGeometry;
using Random = UnityEngine.Random;

namespace CloudWings.Editor
{
    public static class TrainingScene
    {
        public const string ScenePath="Assets/Scenes/FlightTraining.unity";

        // This entry point is only for recreating the sample scene in a fresh project.
        public static void Generate()
        {
            if(!Application.isBatchMode)throw new InvalidOperationException("Use the batch command in README.");
            CheckMotion();
            if (!AssetDatabase.IsValidFolder(Folder)) AssetDatabase.CreateFolder("Assets/Flight","Geometry");
            var scene=EditorSceneManager.NewScene(NewSceneSetup.EmptyScene,NewSceneMode.Single);
            var sky=Paint("Daylight","FFFFFF",0,"CloudWings/Daylight");
            RenderSettings.skybox=sky;
            RenderSettings.fog=true;
            RenderSettings.fogMode=FogMode.Linear;
            RenderSettings.fogColor=new Color(.90f,.955f,.985f);
            RenderSettings.fogStartDistance=40;RenderSettings.fogEndDistance=151;
            RenderSettings.ambientMode=AmbientMode.Trilight;
            RenderSettings.ambientSkyColor=new Color(.61f,.69f,.79f);
            RenderSettings.ambientEquatorColor=new Color(.55f,.64f,.73f);
            RenderSettings.ambientGroundColor=new Color(.48f,.54f,.64f);
            var sun=Node(null,"Sun").gameObject.AddComponent<Light>();
            sun.type=LightType.Directional;sun.color=new Color(1,.957f,.87f);sun.intensity=.85f;
            sun.transform.rotation=Quaternion.Euler(43,43,0);sun.shadows=LightShadows.Soft;
            sun.shadowStrength=.76f;sun.shadowBias=.065f;sun.shadowNormalBias=.32f;
            sun.gameObject.AddComponent<UniversalAdditionalLightData>();
            RenderSettings.sun=sun;
            var white=Paint("Porcelain","F4F7FA");
            var ink=Paint("Navy","153852");
            var orange=Paint("Vermilion","FF622B",.28f);
            var glow=Paint("Active","FF5B16",0,"Universal Render Pipeline/Unlit");
            var muted=Paint("Standby","5191A4");
            var clear=Paint("Passed","1CBCA0",0,"Universal Render Pipeline/Unlit");
            var pillar=Paint("Marker","CFDFE7");
            var cliff=Paint("Distant","94B9CC");
            var root=Node(null,"Flight training");
            var lesson=root.gameObject.AddComponent<FlightCourse>();
            MakePlane(lesson,white,ink,orange);
            var eye=Node(root,"Main Camera",new Vector3(0,12.3f,-11));
            eye.tag="MainCamera"; eye.localRotation=Quaternion.Euler(5.65f,0,0);
            var cam=lesson.chase=eye.gameObject.AddComponent<Camera>();
            cam.nearClipPlane=.12f;cam.farClipPlane=330;cam.fieldOfView=53f;
            cam.allowMSAA=true;cam.allowHDR=true;
            cam.clearFlags=CameraClearFlags.Skybox;
            eye.gameObject.AddComponent<UniversalAdditionalCameraData>().renderPostProcessing=false;
            eye.gameObject.AddComponent<AudioListener>();

            var ground=Node(root,"Track");
            var floor=Solid(ground,"Grid (2 m and 10 m)",PrimitiveType.Plane,
                Paint("Ground","FFFFFF",0,"CloudWings/Metric grid"),new Vector3(0,0,135),new Vector3(110,1,110));
            floor.GetComponent<Renderer>().shadowCastingMode=ShadowCastingMode.Off;
            var points=new[]{
                new Vector3(0,9,36),new Vector3(11,10,88),new Vector3(27,9,140),
                new Vector3(20,8.5f,193),new Vector3(-2,10,253),new Vector3(0,9,315)};
            var hoop=Hoop();
            var arc=Node(ground,"Gates");
            lesson.gates=new Transform[points.Length];
            lesson.currentGate=glow;lesson.waitingGate=muted;lesson.clearedGate=clear;
            for(int i=0;i<points.Length;i++)
            {
                var gate=lesson.gates[i]=Shape(arc,$"Gate {i+1:00}",hoop,i==0?glow:muted,points[i]);
                for(int a=0;a<12;a++)
                {
                    float t=a*Mathf.PI/6;
                    var mark=Solid(gate,"Tick",PrimitiveType.Cube,a%3==0?ink:white,
                        new Vector3(Mathf.Cos(t)*6.49f,Mathf.Sin(t)*6.49f,0),
                        new Vector3(a%3==0?1f:.67f,a%3==0?.29f:.16f,.775f));
                    mark.localRotation=Quaternion.Euler(0,0,a*30);
                }
                for(int sign=-1;sign<=1;sign+=2)
                {
                    var foot=new Vector3(points[i].x+sign*8,0,points[i].z);
                    Solid(arc,"Gate beacon",PrimitiveType.Cylinder,ink,foot+Vector3.up*1.2f,new Vector3(.51f,1.2f,.51f));
                    Solid(arc,"Beacon tip",PrimitiveType.Cylinder,glow,foot+Vector3.up*2.7f,new Vector3(.52f,.3f,.52f));
                }
            }
            Random.InitState(326);
            var ridges=Node(ground,"Distance markers");
            var rock=Ridge();
            Vector3 pt=Vector3.zero;
            for(int i=0;i<points.Length;i++)
            {
                var next=points[i];next.y=0;
                int count=i==0?7:10;
                for(int j=0;j<count;j++)
                {
                    Vector3 center=Vector3.Lerp(pt,next,j/(float)count);
                    var dash=Solid(ground,"Guide",PrimitiveType.Cube,muted,center+Vector3.up*.017f,new Vector3(.26f,.02f,2.2f));
                    dash.localRotation=Quaternion.LookRotation(next-pt);
                    if(j%4!=1)continue;
                    foreach(int side in new[]{-1,1})
                    {
                        Vector3 pos=center+Vector3.right*(side*Random.Range(12f,16f));
                        float h=Random.Range(5.8f,12.5f);
                        Solid(ground,"Pylon",PrimitiveType.Cylinder,pillar,pos+Vector3.up*(h*.5f),new Vector3(1.55f,h*.5f,1.55f));
                        Solid(ground,"Pylon band",PrimitiveType.Cylinder,muted,pos+Vector3.up*(h-.89f),new Vector3(1.58f,.32f,1.58f));
                        Solid(ground,"Base",PrimitiveType.Cylinder,ink,pos+Vector3.up*.195f,new Vector3(2,.2f,2));
                    }
                }
                pt=next;
            }
            for(int i=-3;i<39;i++)
            foreach(int side in new[]{-1,1})
            {
                float z=i*11f;
                float x= side<0? -Random.Range(25,51) : (z>75 && z<221?26f:5)+Random.Range(35,64);
                var hill=Shape(ridges,"Outcrop",rock,i%3==0?cliff:pillar,new Vector3(x,-.5f,z));
                hill.localScale=new Vector3(Random.Range(5,12),Random.Range(6,25),Random.Range(5,11));
                hill.localRotation=Quaternion.Euler(0,Random.Range(0,360),0);
            }
            PlayerSettings.productName="云顶之翼";
            PlayerSettings.companyName="CloudWings";
            PlayerSettings.defaultScreenWidth=1440;
            PlayerSettings.defaultScreenHeight=810;
            PlayerSettings.fullScreenMode=FullScreenMode.Windowed;
            PlayerSettings.resizableWindow=true;
            PlayerSettings.runInBackground=false;
            var rp=AssetDatabase.LoadAssetAtPath<UniversalRenderPipelineAsset>("Assets/Settings/PC_RPAsset.asset");
            if(rp) {rp.msaaSampleCount=4;rp.shadowDistance=110;EditorUtility.SetDirty(rp);}
            if(!EditorSceneManager.SaveScene(scene,ScenePath))throw new IOException("Failed to save scene");
            EditorBuildSettings.scenes=new[]{new EditorBuildSettingsScene(ScenePath,true)};
            AssetDatabase.SaveAssets();
            Debug.Log("[Flight] Scene generated: "+ScenePath);
        }

        public static void CheckMotion()
        {
            const float dt=1f/120f;
            var plane=new FlightMotor();
            for(int i=0;i<120;i++)plane.Step(dt,Vector2.right,false);
            float heading=plane.Heading, max=plane.Roll;
            for(int i=0;i<42;i++)plane.Step(dt,Vector2.zero,false);
            float half=plane.Roll;
            for(int i=0;i<42;i++)plane.Step(dt,Vector2.zero,false);
            if(Mathf.Abs(max-24)>.02f || Mathf.Abs(half-12)>.02f || Mathf.Abs(plane.Roll)>.02f ||
                Mathf.Abs(plane.Heading-heading)>.001f)throw new Exception("Roll test failed");
            if(!FlightMotor.Crossed(Vector3.back,Vector3.forward, Vector3.zero,1,out bool hit) || !hit ||
               !FlightMotor.Crossed(Vector3.back,Vector3.forward, Vector3.right*3,1,out bool miss) || miss)
                throw new Exception("Gate test failed");
            Debug.Log($"[Flight] Bank {max:F2} / {half:F2} / {plane.Roll:F2}; heading {heading:F2}; hit and miss OK.");
        }
    }
}
