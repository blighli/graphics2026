using UnityEditor;
using UnityEngine;
using System.Collections.Generic;

namespace CloudWings.Editor
{
    // 编辑时生成静态网格。场景中的飞机、舵面和光环均可独立选择，无须外部模型。
    internal static class TrainingGeometry
    {
        public const string Folder="Assets/Flight/Geometry";
        public static Transform Node(Transform parent, string name, Vector3 local = default)
        {
            var t = new GameObject(name).transform;
            t.SetParent(parent,false);
            t.localPosition=local;
            return t;
        }

        public static Material Paint(string name, string hex, float gloss=.28f, string shader="Universal Render Pipeline/Lit")
        {
            string file=$"{Folder}/{name}.mat";
            var m=AssetDatabase.LoadAssetAtPath<Material>(file);
            if (!m)
            {
                m=new Material(Shader.Find(shader));
                AssetDatabase.CreateAsset(m,file);
            }
            if(ColorUtility.TryParseHtmlString("#"+hex,out Color col) && m.HasProperty("_BaseColor"))m.SetColor("_BaseColor",col);
            if(m.HasProperty("_Smoothness"))m.SetFloat("_Smoothness",gloss);
            EditorUtility.SetDirty(m);
            return m;
        }

        public static Transform Shape(Transform parent,string name, Mesh mesh, Material paint,Vector3 pos=default)
        {
            var obj=Node(parent,name,pos);
            obj.gameObject.AddComponent<MeshFilter>().sharedMesh=mesh;
            obj.gameObject.AddComponent<MeshRenderer>().sharedMaterial=paint;
            return obj;
        }
        public static Transform Solid(Transform parent,string name,PrimitiveType type,Material mat,Vector3 pos,Vector3 size)
        {
            var g=GameObject.CreatePrimitive(type);
            Object.DestroyImmediate(g.GetComponent<Collider>());
            g.name=name;
            g.transform.SetParent(parent,false);
            g.transform.localPosition=pos;g.transform.localScale=size;
            g.GetComponent<Renderer>().sharedMaterial=mat;
            return g.transform;
        }

        static Mesh Surface(string name,int m,int n,System.Func<int,float,Vector3> sample,bool flip=false)
        {
            var path=$"{Folder}/{name}.asset";
            var mesh=AssetDatabase.LoadAssetAtPath<Mesh>(path);
            bool fresh=!mesh;
            if(fresh)mesh=new Mesh{name=name};
            mesh.Clear();
            var verts=new Vector3[m*n];
            var faces=new List<int>(6*n*(m-1));
            for (int i=0;i<m;i++)
            for (int j=0;j<n;j++)
            {
                int a=i*n+j,b=i*n+(j+1)%n;
                verts[a]=sample(i,2*Mathf.PI*j/n);
                if(i==m-1) continue;
                if(flip) faces.AddRange(new[]{a,b,a+n, b,b+n,a+n});
                else faces.AddRange(new[]{a,a+n,b, b,a+n,b+n});
            }
            mesh.vertices=verts;
            mesh.SetTriangles(faces,0);
            mesh.RecalculateNormals(); mesh.RecalculateBounds();
            if(fresh)AssetDatabase.CreateAsset(mesh,path);
            EditorUtility.SetDirty(mesh);
            return mesh;
        }

        public static Mesh Hoop()
        {
            return Surface("MarkerLoop",97,12,(i,a)=>{
                float t=i*2*Mathf.PI/96;
                float r=FlightCourse.Radius+.295f+.295f*Mathf.Cos(a);
                return new Vector3(r*Mathf.Cos(t),r*Mathf.Sin(t),.34f*Mathf.Sin(a));
            });
        }

        public static Mesh Ridge()
        {
            return Surface("Outcrop",4,8,(i,t)=>{
                float r=i==0?1.2f : i==1?.68f : i==2?.56f : 0f;
                float y=i==0?0 : i==1?.8f : 1f;
                return new Vector3(r*Mathf.Cos(t)+.21f*y,y*(1+.06f*Mathf.Sin(t)*r),r*Mathf.Sin(t));
            });
        }

        // 每个截面给出轴向位置、截面宽度、高度和中心偏移。
        static Mesh Hull(string id,params Vector4[] frames) =>
            Surface(id,frames.Length,32,(i,a)=>{
                var p=frames[i];
                return new Vector3(p.y*Mathf.Cos(a),p.z*Mathf.Sin(a)+p.w,p.x);
            },true);

        static Mesh Foil(string id,params Vector4[] frames) =>
            Surface(id,frames.Length,20,(i,a)=>{
                var p=frames[i];
                return new Vector3(p.x,p.z*Mathf.Sin(a),p.w+p.y*Mathf.Cos(a));
            });

        public static void MakePlane(FlightCourse flight,Material white,Material ink,Material accent)
        {
            var glass=Paint("Canopy","285069",.83f);
            var trim=Paint("Trim","9FB9C4",.6f);
            var p=flight.aircraft=Node(flight.transform,"Trainer",new Vector3(0,9,0));
            Shape(p,"Fuselage",Hull("Fuselage",new(-3.24f,0,0,.1f),new(-3.12f,.13f,.17f,.1f),
                new(-2.35f,.22f,.23f,.075f),new(-.9f,.43f,.41f,0),new(.15f,.55f,.51f,0),
                new(1.08f,.52f,.51f,0),new(1.82f,.46f,.45f,0),new(1.92f,0,0,0)),white);
            Shape(p,"Windscreen frame",Hull("Frame",new(-1.21f,0,0,.33f),new(-.7f,.34f,.30f,.4f),
                new(-.12f,.401f,.41f,.44f),new(.5f,.366f,.34f,.43f),new(.99f,0,0,.425f)),trim);
            Shape(p,"Glazing",Hull("Glazing",new(-1.08f,0,0,.38f),new(-.68f,.303f,.30f,.445f),
                new(-.2f,.358f,.433f,.46f),new(.22f,.36f,.416f,.46f),new(.53f,.31f,.33f,.455f),
                new(.97f,0,0,.434f)),glass);
            Shape(p,"Cowling",Hull("Cowling",new(1.62f,.485f,.48f,0),new(1.92f,.48f,.465f,0),
                new(2.08f,.37f,.37f,0),new(2.08f,0,0,0)),accent);
            Shape(p,"Intake",Hull("Intake",new(2.075f,.33f,.33f,0),new(2.105f,.33f,.33f,0),new(2.106f,0,0,0)),ink);
            var spinner=flight.propeller=Node(p,"Propeller",new Vector3(0,0,2.16f));
            Shape(spinner,"Spinner",Hull("Spinner",new(-.05f,.2f,.2f,0),new(.14f,.17f,.17f,0),new(.39f,0,0,0)),white);
            var blade=Foil("Blade",new(.11f,.065f,.04f,0),new(.85f,.11f,.028f,-.03f),new(1.18f,.09f,.02f,0),
                new(1.26f,0,0,.05f));
            for (int i=0;i<3;i++)
            {
                var b=Shape(spinner,"Blade",blade,ink);
                b.localRotation=Quaternion.Euler(82,0,120*i);
            }
            var inner=Foil("WingRoot",new(.14f,1.01f,.156f,.12f),new(1.24f,.9f,.121f,.025f),
                new(2.98f,.68f,.086f,-.19f));
            var band=Foil("WingStripe",new(2.98f,.68f,.086f,-.19f),new(3.31f,.63f,.078f,-.24f));
            var outer=Foil("WingOuter",new(3.31f,.63f,.078f,-.24f),new(3.97f,.564f,.07f,-.31f),
                new(4.34f,.5f,.061f,-.376f),new(4.43f,.43f,.05f,-.405f));
            var tip=Foil("WingTip",new(4.43f,.43f,.05f,-.405f),new(4.56f,.31f,.048f,-.45f),new(4.63f,0,0,-.52f));
            var tail=Foil("TailPlane",new(0,.595f,.075f,0),new(1.38f,.367f,.055f,-.23f),new(1.57f,.17f,.043f,-.29f),new(1.6f,0,0,-.3f));
            var trailMat=Paint("Vapour","E9FBFF",0,"Universal Render Pipeline/Unlit");
            foreach(int side in new[]{-1,1})
            {
                Transform wing=Node(p,side>0?"Starboard":"Port",new Vector3(0,-.17f,0));
                wing.localScale=new Vector3(side,1,1);
                wing.localRotation=Quaternion.Euler(0,0,side*3.4f);
                Shape(wing,"Main wing",inner,white);
                Shape(wing,"Recognition band",band,accent);
                Shape(wing,"Aileron",outer,white);
                Shape(wing,"Wingtip",tip,ink);
                var line=Solid(wing,"Flap seam",PrimitiveType.Cube,trim,new Vector3(1.8f,.083f,-.598f),new Vector3(2.1f,.014f,.024f));
                line.localRotation=Quaternion.Euler(0,1,-1.6f);
                var t=Shape(p,"Horizontal stabilizer",tail,white,new Vector3(0,.14f,-2.57f));
                t.localScale=new Vector3(side,1,1);
                var point=Node(wing,"Vapour",new Vector3(4.5f,0,-.69f));
                var trail=point.gameObject.AddComponent<TrailRenderer>();
                trail.sharedMaterial=trailMat; trail.time=.57f;trail.minVertexDistance=.16f;
                trail.widthMultiplier=.04f;trail.widthCurve=AnimationCurve.Linear(0,1,1,0);
                trail.shadowCastingMode=UnityEngine.Rendering.ShadowCastingMode.Off;
                trail.receiveShadows=false;
            }
            var fin=Node(p,"Tail",new Vector3(0,.15f,-2.45f));
            fin.localRotation=Quaternion.Euler(0,0,90);
            Shape(fin,"Fin",Foil("Fin",new(0,.68f,.093f,.1f),new(.77f,.41f,.064f,-.16f),new(1.13f,.301f,.048f,-.34f)),white);
            Shape(fin,"Fin cap",Foil("FinCap",new(1.13f,.301f,.048f,-.34f),new(1.32f,.26f,.044f,-.43f),new(1.39f,0,0,-.44f)),accent);
            var axis=flight.axes=Node(p,"Local axes");
            var arrow=Hull("Arrow",new(0,.14f,.14f,0),new(.4f,0,0,0));
            ColorAxis("X",Vector3.right,5.3f,Paint("AxisRed","EF4428",0,"Universal Render Pipeline/Unlit"));
            ColorAxis("Y",Vector3.up,2.6f,Paint("AxisGreen","029767",0,"Universal Render Pipeline/Unlit"));
            ColorAxis("Z",Vector3.forward,4.5f,Paint("AxisBlue","0069F8",0,"Universal Render Pipeline/Unlit"));
            void ColorAxis(string name,Vector3 dir,float length, Material paint)
            {
                var bar=Node(axis,name);
                bar.localRotation=Quaternion.FromToRotation(Vector3.forward,dir);
                Solid(bar,"Line",PrimitiveType.Cube,paint,new Vector3(0,0,length*.5f),new Vector3(.057f,.057f,length));
                Shape(bar,"Head",arrow,paint,Vector3.forward*length);
            }
            axis.gameObject.SetActive(false);
        }
    }
}
