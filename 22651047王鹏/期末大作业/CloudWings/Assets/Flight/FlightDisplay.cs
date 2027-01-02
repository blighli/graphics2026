using UnityEngine;
using Phase = CloudWings.FlightCourse.Phase;

namespace CloudWings
{
    public sealed class FlightDisplay : MonoBehaviour
    {
        FlightCourse course;
        GUIStyle style;
        Font font;
        static readonly Color Ink = new Color32(17, 48, 68, 255);
        static readonly Color Blue = new Color32(0, 100, 144, 255);
        static readonly Color Orange = new Color32(244, 85, 29, 255);
        static readonly Color Paper = new Color32(251, 253, 255, 235);

        void Start()
        {
            course = GetComponent<FlightCourse>();
            font = Font.CreateDynamicFontFromOSFont(new [] {"Microsoft YaHei UI","Microsoft YaHei","SimHei","PingFang SC","Noto Sans CJK SC","Arial"}, 32);
        }

        void Text(float x,float y,float w,float h,string text,int size,Color c,
                  TextAnchor align=TextAnchor.MiddleLeft,bool bold=false)
        {
            style.fontSize=size;
            style.fontStyle=bold ? FontStyle.Bold : FontStyle.Normal;
            style.normal.textColor=c;
            style.alignment=align;
            GUI.Label(new Rect(x,y,w,h),text,style);
        }
        static void Box(float x,float y,float w,float h,Color c,float radius=0)
        {
            GUI.DrawTexture(new Rect(x,y,w,h),Texture2D.whiteTexture,ScaleMode.StretchToFill,true,0,c,0,radius);
        }
        static void Line(Vector2 a,Vector2 b,float t,Color col)
        {
            Matrix4x4 saved=GUI.matrix;
            var diff=b-a;
            GUIUtility.RotateAroundPivot(Mathf.Atan2(diff.y,diff.x)*Mathf.Rad2Deg,a);
            Box(a.x,a.y-t*.5f,diff.magnitude,t,col,t*.5f);
            GUI.matrix=saved;
        }
        bool Button(float x,float y,float w,string title,bool primary)
        {
            var r = new Rect(x,y,w,46);
            bool hover = r.Contains(Event.current.mousePosition);
            Box(x,y,w,46,primary ? (hover ? Blue : Ink) : (hover ? Color.white : Paper),12);
            Text(x,y,w,46,title,17,primary ? Color.white : Ink,TextAnchor.MiddleCenter,true);
            return GUI.Button(r,GUIContent.none,GUIStyle.none);
        }

        void OnGUI()
        {
            if (!course || !course.ShowHud) return;
            style ??= new GUIStyle(GUIStyle.none){font=font,wordWrap=false,richText=false};
            float scale=Mathf.Min(Screen.width/1280f,Screen.height/720f);
            if (scale <= 0) return;
            var original=GUI.matrix;
            GUI.matrix=Matrix4x4.Scale(new Vector3(scale,scale,1));
            float w=Screen.width/scale,h=Screen.height/scale,m=w*.5f;
            var p=course.Plane;
            var state=course.State;
            int total=course.gates.Length;
            var clock=System.TimeSpan.FromSeconds(course.Elapsed);
            string time=$"{clock.Minutes:00}:{clock.Seconds:00}.{clock.Milliseconds/10:00}";
            if (course.InValley)
            {
                Box(20,14,210,70,Paper,14);
                Box(m-118,14,236,56,Paper,14);
                Box(w-187,14,167,70,Paper,14);
            }
            Line(new Vector2(34,43),new Vector2(59,52),7,Ink);
            Line(new Vector2(59,52),new Vector2(80,30),7,Ink);
            Line(new Vector2(55,34),new Vector2(62,36),6,Orange);
            Text(94,20,215,38,"云顶之翼",26,Ink,TextAnchor.MiddleLeft,true);
            Text(95,55,250,20,course.InValley ? "云海山谷   /   M 切换" : "网格航道   /   M 切换",13,Ink);
            Text(w-245,20,210,22,"航线用时",14,Ink,TextAnchor.MiddleRight);
            Text(w-245,40,212,36,time,27,Ink,TextAnchor.MiddleRight,true);
            Text(m-145,21,290,26,$"光环    {course.Passed:00}  /  {total:00}",16,Ink,TextAnchor.MiddleCenter,true);
            for(int i=0;i<total;i++)
                Box(m-total*16+i*32+2,54,28,5,i<course.Passed ? Blue : i==course.Passed ? Orange : new Color(.09f,.23f,.3f,.25f),2);

            if(state==Phase.Flying)
            {
                string mode=course.Automatic ? "自动演示" : "手动飞行";
                bool recent=course.Elapsed-course.LastGate<0.9f;
                string info=recent ? "穿环成功" : $"{mode}    {Mathf.CeilToInt(Vector3.Distance(course.Target,p.Position))} m";
                Box(m-84,76,168,32,Paper,16);
                Text(m-84,76,168,32,info,15,recent?Blue:Ink,TextAnchor.MiddleCenter,true);
            }

            Box(32,h-96,203,68,Paper,14);
            Text(49,h-88,125,22,"空速   km/h",13,Blue);
            Text(48,h-68,130,36,state==Phase.Ready ? "0" : (p.Speed*3.6f).ToString("0"),27,Ink,TextAnchor.MiddleLeft,true);
            Text(109,h-68,110,32,$"高度  {p.Position.y:0.0} m",14,Ink,TextAnchor.MiddleRight);
            Box(w-235,h-96,203,68,Paper,14);
            Text(w-217,h-88,100,22,"机翼倾角",13,Blue);
            Text(w-219,h-68,108,36,$"{p.Roll:+0.0;-0.0;0.0}°",25,Ink,TextAnchor.MiddleLeft,true);
            Vector2 center=new Vector2(w-85,h-62);
            Line(center-new Vector2(34,0),center+new Vector2(34,0),2,new Color(.57f,.7f,.77f));
            Vector2 dir = new Vector2(Mathf.Cos(p.Roll*Mathf.Deg2Rad),Mathf.Sin(p.Roll*Mathf.Deg2Rad));
            Line(center-dir*29,center+dir*29,4,Ink);
            Box(center.x-5,center.y-5,10,10,Orange,5);
            if(state != Phase.Flying)
            {
                if(state == Phase.Ready)
                {
                    if(Button(m-262,h-129,168,"空格    开始飞行",true))course.ToggleFlight();
                    if(Button(m-84,h-129,168,"F    自动演示",false))course.ToggleDemo();
                    if(Button(m+94,h-129,168,course.InValley ? "M    切回网格" : "M    切至云海",false))course.ToggleScenery();
                }
                else
                {
                    string title=state==Phase.Paused ? "已暂停" : state==Phase.Finished ? "航线完成    "+time : "偏离航线";
                    Box(m-187,h*.32f-45,374,114,Paper,16);
                    Text(m-184,h*.32f-37,368,42,title,24,Ink,TextAnchor.MiddleCenter,true);
                    if(Button(m-97,h*.32f+10,194,state==Phase.Paused ? "空格    继续" : "空格    再飞一次",true))course.ToggleFlight();
                }
            }
            string help=state==Phase.Ready
                ? "A D  转向      W S  抬头 / 低头      Shift  加速      C  视角      V  坐标轴"
                : "空格  暂停 / 继续    F  自动    M  场景    C  视角    V  坐标轴    H  界面    R  重置";
            Box(m-296,h-66,592,35,Paper,10);
            Text(m-295,h-66,590,35,help,15,Ink,TextAnchor.MiddleCenter);
            GUI.matrix=original;
        }
    }
}
