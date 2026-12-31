#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include "ui.hpp"
#include <cstdio>

namespace gd=Gdiplus;
namespace {
using Col=unsigned;
constexpr Col paper=0xfffdf3d8, ink=0xff103335, amber=0xffffbf51, mint=0xff9ce7bc;
constexpr Col salt=0xffd6e1d2, faded=0xffafc4b9, lineColor=0x44fff6d9, coral=0xffff8762;
constexpr Col darkPanel=0xe4113033, lightPanel=0xfff4edd8;
struct Draw {
    gd::Bitmap target;
    gd::Graphics g;
    gd::FontFamily cn{L"Microsoft YaHei"}, en{L"Arial"}, serif{L"SimSun"};
    Draw(int w,int h,std::vector<unsigned char>& v):target(w,h,w*4,PixelFormat32bppPARGB,v.data()),g(&target) {
        g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);
        g.SetPixelOffsetMode(gd::PixelOffsetModeHighQuality);
        g.Clear(gd::Color(0u));
    }
    void rect(float x,float y,float w,float h,Col c,float r=0,float outline=0) {
        if(w<=0 || h<=0) return;
        gd::GraphicsPath p;
        if(r>0) {
            r=std::min(r,.5f*std::min(w,h));
            p.AddArc(x,y,r*2,r*2,180.f,90.f);p.AddArc(x+w-2*r,y,r*2,r*2,270.f,90.f);
            p.AddArc(x+w-2*r,y+h-2*r,r*2,r*2,0.f,90.f);p.AddArc(x,y+h-2*r,r*2,r*2,90.f,90.f);
            p.CloseFigure();
        } else p.AddRectangle(gd::RectF(x,y,w,h));
        if(outline>0) { gd::Pen pen(gd::Color(c),outline);g.DrawPath(&pen,&p); }
        else { gd::SolidBrush br{gd::Color(c)};g.FillPath(&br,&p); }
    }
    void circle(float x,float y,float r,Col c,float border=0) {
        if(border>0) { gd::Pen pen(gd::Color(c),border);g.DrawEllipse(&pen,x-r,y-r,r*2,r*2); }
        else { gd::SolidBrush br{gd::Color(c)};g.FillEllipse(&br,x-r,y-r,r*2,r*2); }
    }
    void line(float x,float y,float a,float b,float w,Col c) {
        gd::Pen pen(gd::Color(c),w);pen.SetStartCap(gd::LineCapRound);pen.SetEndCap(gd::LineCapRound);
        g.DrawLine(&pen,x,y,a,b);
    }
    void arc(float x,float y,float radius,float start,float sweep,float w,Col c) {
        gd::Pen pen(gd::Color(c),w);
        g.DrawArc(&pen,x-radius,y-radius,radius*2,radius*2,start,sweep);
    }
    // x、y 指定文本在行内的锚点和垂直中心。
    void text(const std::wstring& str,float x,float y,float px,Col c=paper,
              int align=0,bool bold=true,int face=0) {
        auto* font=face==1?&en:face==2?&serif:&cn;
        gd::Font f(font,px,bold?gd::FontStyleBold:gd::FontStyleRegular,gd::UnitPixel);
        gd::SolidBrush b{gd::Color(c)};
        gd::StringFormat fmt(gd::StringFormat::GenericTypographic());
        fmt.SetFormatFlags(gd::StringFormatFlagsNoWrap|gd::StringFormatFlagsNoClip);
        fmt.SetLineAlignment(gd::StringAlignmentCenter);
        fmt.SetAlignment(align==1?gd::StringAlignmentCenter:align==2?gd::StringAlignmentFar:gd::StringAlignmentNear);
        g.DrawString(str.c_str(),int(str.size()),&f,gd::PointF(x,y),&fmt,&b);
    }
};
} // namespace
UI::UI():rgba(width*height*4) {
    gd::GdiplusStartupInput in;
    if(gd::GdiplusStartup(&token,&in,nullptr)!=gd::Ok) throw std::runtime_error("GDI+ startup failed");
}
UI::~UI(){gd::GdiplusShutdown(token);}
std::vector<unsigned char> UI::signs() const {
    std::vector<unsigned char> pixels(512*1024*4);
    Draw d(512,1024,pixels);
    for(int i=0;i<3;i++) {
        float y=i*128.f;
        d.rect(0,y,512,128,i==0?0xff126758:i==1?0xff125778:0xff963a27);
        d.rect(6,y+6,500,116,0xfff4dda0,6,3.f);
        std::wstring s=stations[i].name;
        d.text(s.substr(0,1)+L" "+s.substr(1,1)+L" "+s.substr(2),256,y+44,65,paper,1);
        d.text(stations[i].code,256,y+97,28,paper,1,true,1);
        for(float a:{38.f,391.f}) d.line(a,y+64,a+83,y+64,4,0xffffd388);
    }
    d.rect(0,384,512,128,0xffaf251e);
    d.rect(4,388,504,120,0xffffce64,9,3.f);
    d.text(L"青 岚 邮 政",256,445,82,paper,1);
    d.rect(0,640,512,128,0xffae281b);
    d.g.ScaleTransform(4,1); d.text(L"停",64,701,101,paper,1);
    d.g.Flush(gd::FlushIntentionSync);
    return pixels;
}
Action UI::hit() const {
    for(const auto& r:hits) if(r.contains(mouseX,mouseY)) return r.action;
    return Action::None;
}

namespace {
std::wstring decimal(float value,int places=1,bool sign=false) {
    wchar_t out[32];
    std::swprintf(out,32,sign ? L"%+.*f" : L"%.*f",places,double(value));
    return out;
}
void mail(Draw& d,float x,float y,float k,Col c,Col stroke) {
    d.rect(x-18*k,y-12*k,36*k,24*k,c,3*k);
    for(float s:{-1.f,1.f}) {
        d.line(x+s*17*k,y-9*k,x,y+3*k,2*k,stroke);
        d.line(x+s*16*k,y+10*k,x+s*5*k,y,1.5f*k,stroke);
    }
    d.circle(x,y+2*k,3.76f*k,stroke);
}
void gradient(Draw& d,float x,float y,float w,float h,Col a,Col b,bool horiz=false) {
    gd::LinearGradientBrush brush(gd::PointF(x,y),gd::PointF(x+(horiz?w:0),y+(horiz?0:h)),gd::Color(a),gd::Color(b));
    d.g.FillRectangle(&brush,x,y,w,h);
}
void panel(Draw& d,float x,float y,float w,float h) {
    d.rect(x,y+4,w,h,0x23000b11,19);
    d.rect(x,y,w,h,darkPanel,19);
    d.rect(x+1,y+1,w-2,h-2,0x33f4edd8,18,1);
}
void key(Draw& d,const std::wstring& s,float x,float y,float w=33,Col c=paper) {
    d.rect(x-w/2,y-13.5f,w,27,0x1ff8f8e8,6);
    d.rect(x-w/2,y-13.5f,w,27,0x8cf8f8e8,6,1);
    d.text(s,x,y,16,c,1,true,1);
}
void mark(Draw& d,float x,float y,float s) {
    for(int k=0;k<3;k++) {
        d.line(x-(35-k*4)*s,y-(7-k*7)*s,x-22*s,y-(7-k*7)*s,2.4f*s,amber);
        d.line(x+(35-k*4)*s,y-(7-k*7)*s,x+22*s,y-(7-k*7)*s,2.4f*s,amber);
    }
    mail(d,x,y,s,amber,ink);
}
void driveMap(Draw& d,const Dispatch& g) {
    panel(d,1127,615,281,164);
    d.text(L"环湖邮线",1148,639,17,paper);
    d.text(std::wstring(cameraNames[g.camera])+L"视角   C",1388,639,15,faded,2,false);
    auto xy=[](Vec3 v){return gd::PointF(1267+v.x*.762f,715+v.z*.725f);};
    auto section=[&](int k,float start,float stop,Col c,float weight) {
        std::vector<gd::PointF> pts;
        for(int i=0;i<=104;i++) pts.push_back(xy(g.rail.at(mix(start,stop,i/104.f),k).pos));
        gd::Pen pen(gd::Color(c),weight);pen.SetLineJoin(gd::LineJoinRound);
        d.g.DrawLines(&pen,pts.data(),int(pts.size()));
    };
    section(0,0,Rail::fork,0xff84b6ad,3.6f);
    for(int k=0;k<2;k++) section(k,Rail::fork,g.rail.length(),k==g.branch?amber:0xff597479,k==g.branch?3.8f:2.65f);
    for(int k=0;k<3;k++) {
        auto& a=stations[k];auto p=xy({a.x,0,a.z});
        d.circle(p.X,p.Y,6,ink);d.circle(p.X,p.Y,4.4f,k==g.destination()?amber:paper);
        d.text(a.name,p.X,p.Y+(k==2?-14.f:15.f),14,k==g.destination()?amber:salt,1);
    }
    auto p=xy(g.rail.at(g.s,g.branch).pos);
    d.circle(p.X,p.Y,9,ink); d.circle(p.X,p.Y,7,0xfffa7746);d.circle(p.X,p.Y,2.7f,paper);
}
void speedometer(Draw& d,const Dispatch& g) {
    panel(d,32,615,273,164);
    float s=g.speed/Dispatch::speedLimit;
    Col c=g.emergency?coral:g.braking?amber:g.powering?mint:paper;
    d.arc(114,704,58,145,250,7,0xff496363);
    if(s>.002f) d.arc(114,704,58,145,250*s,7,c);
    for(int j=0;j<=10;j++) {
        float a=radians(145+25.f*j);
        d.line(114+std::cos(a)*49,704+std::sin(a)*49,114+std::cos(a)*44,704+std::sin(a)*44,1.67f,faded);
    }
    d.text(decimal(g.speed*3.6f,0),114,699,48,paper,1,true,1);
    d.text(L"km/h",114,727,15,faded,1,false,1);
    d.text(g.emergency?L"紧急制动":g.braking?L"制动":g.powering?L"牵引":g.speed<.08f?L"停车":L"滑行",114,753,16,c,1);
    d.line(191,639,191,755,1,lineColor);
    d.text(L"刹停距离",248,663,16,salt,1,false);
    d.text(decimal(g.brakingDistance()),248,703,28,paper,1,true,1);
    d.text(L"米",248,738,15,faded,1,false);
}
} // namespace

bool UI::paint(const Dispatch& g,bool muted) {
    hits.clear();
    bool title=g.mode==Mode::Title, paused=g.pause, help=g.help;
    bool drive=g.mode==Mode::Driving, unloading=g.mode==Mode::Unloading;
    if(!paused && !help && (drive||unloading) && !g.hud) return false;
    Draw d(width,height,rgba);
    auto button=[&](float x,float y,float w,const wchar_t* label,const wchar_t* hot,Action action,bool primary=false) {
        Region r{x,y,w,62,action}; hits.push_back(r);
        bool over=r.contains(mouseX,mouseY);
        Col fg=primary?ink:paper;
        d.rect(x,y,w,62,primary?(over?0xffffd683:amber):(over?0xf0446863:0xbc153438),13);
        if(!primary) d.rect(x+.8f,y+.8f,w-1.6f,60.4f,0x7fe9edd9,13,1.6f);
        d.text(label,x+25,y+30,23,fg);
        float k=std::wstring(hot).size()>2?67.f:34.f;
        d.rect(x+w-21-k,y+16,k,30,primary?0x26112925:0x25fffff4,6);
        d.text(hot,x+w-21-k*.5f,y+31,16,fg,1,true,1);
    };
    auto hint=[&](const std::wstring& text,Col c,float width=350) {
        d.rect(720-width/2,688,width,54,0xea112f32,27);
        d.text(text,720,714,20,c,1);
    };
    if(help) {
        d.rect(0,0,width,height,0x9b092329);
        panel(d,287,63,866,684);
        mark(d,369,126,1.28f);
        d.text(L"行车手册",444,125,38);
        d.text(L"青岚邮路     /     24 号邮车",1106,125,19,amber,2);
        d.line(330,175,1110,175,1,lineColor);
        d.text(L"投递顺序     白帆港    →    青岚站    →    红枫镇",334,212,23,amber);
        d.text(L"出发后按 Q 选对支线。距道岔 11 米时锁定，第二段无需选道。",334,258,20);
        d.text(L"到站前按提示制动。在中心前后 4 米内停稳，车门会自动打开。",334,294,20);
        d.text(L"每站满分 100，每偏离 1 米扣 10 分，每次重试再扣 5 分，最多扣 25 分。",334,330,18,salt,0,false);
        d.line(330,368,1110,368,1,lineColor);
        auto pair=[&](float x,float y,const wchar_t* hot,const wchar_t* label) {
            key(d,hot,x+37,y,74);
            d.text(label,x+96,y,18,paper,0,false);
        };
        pair(334,408,L"W / S",L"牵引 / 常用制动");
        pair(334,453,L"Space",L"紧急制动");
        pair(334,498,L"Q / A",L"切换道岔 / 自动驾驶");
        pair(334,543,L"R",L"重试当前路段");
        pair(334,588,L"Z / M",L"鸣笛 / 静音");
        pair(742,408,L"C / 1–4",L"切换视角");
        pair(742,453,L"T / V",L"光照 / 隐藏仪表");
        pair(742,498,L"Esc / P",L"暂停或继续");
        pair(742,543,L"H / F1",L"打开或关闭手册");
        pair(742,588,L"F11/12",L"切换全屏 / 截图");
        d.text(L"按住鼠标左键拖动视角，滚轮缩放，右键复位。",334,674,17,salt,0,false);
        button(879,643,225,L"返回",L"H",Action::Help,true);
    } else if(paused) {
        d.rect(0,0,width,height,0x82071e24);
        panel(d,480,148,480,514);
        mark(d,720,209,1.19f);d.text(L"已暂停",720,273,42,paper,1);
        button(539,331,362,L"继续行驶",L"Esc",Action::Resume,true);
        button(539,407,362,L"行车手册",L"H",Action::Help);
        button(539,483,362,L"返回首页",L"Tab",Action::Home);
        d.text(L"按 M 切换音效，按 F11 切换全屏",720,607,16,faded,1,false);
    } else if(title) {
        gradient(d,0,0,950,height,0xff052122,0x00052224,true);
        gradient(d,0,0,662,height,0xc508292b,0x000e2627,true);
        gradient(d,0,639,width,171,0x00051d21,0x96051e20);
        mark(d,142,155,1.23f);
        d.text(L"Q I N G L A N    P O S T",209,156,21,amber,0,true,1);
        d.text(L"青岚邮路",96,271,106,0x4d071b18);
        d.text(L"青岚邮路",94,266,106,paper);
        d.line(105,355,154,355,4,amber);
        d.text(L"驾驶 24 号蒸汽邮车，沿湖送出三封信。",105,403,23,0xfffbf0d7,0,false);
        button(104,475,334,L"开始驾驶",L"Enter",Action::Manual,true);
        button(104,554,334,L"自动演示",L"A",Action::Demo);
        key(d,L"H",122,728); d.text(L"行车手册",153,727,18,salt);
        hits.push_back({98,700,140,55,Action::Help});
        key(d,L"M",282,728); d.text(muted?L"已静音":L"音效开",313,727,18,salt);
        hits.push_back({260,700,135,55,Action::Mute});
        d.text(L"环 湖 线     /     0 2 4",1361,734,18,paper,2);
        float t=std::fmod(float(g.clock),18.f);
        float fade=std::max(smooth(17.57f,18.f,t),1-smooth(0,.41f,t));
        if(fade>0) d.rect(0,0,width,height,(Col(fade*255)<<24)|0x0b2729);
    } else if(g.mode==Mode::Failed) {
        d.rect(0,0,width,height,0x83091f25);
        panel(d,422,177,596,456);
        bool wrong=g.failure==Failure::WrongRoute;
        d.text(std::wstring(L"第 ")+std::to_wstring(g.leg+1)+L" 段    /    "+stations[g.destination()].name,720,235,20,amber,1);
        d.text(wrong?L"驶入了另一条支线":L"错过了停靠区",720,306,43,paper,1);
        d.text(wrong?L"请在道岔锁定前按 Q，选中目的地。":L"留意刹停距离，必要时按空格紧急制动。",720,378,21,salt,1,false);
        d.text(L"重试会保留前面各站的得分。",720,418,18,faded,1,false);
        button(466,493,241,L"重试本段",L"R",Action::Retry,true);
        button(733,493,241,L"自动驾驶",L"A",Action::Auto);
    } else if(g.mode==Mode::Finished) {
        d.rect(0,0,width,height,0x69081720);
        panel(d,398,78,644,654);
        mark(d,720,134,1.19f);
        d.text(L"三封邮件已送达",720,199,43,paper,1);
        d.text(std::to_wstring(g.total()),684,280,67,amber,1,true,1);
        d.text(L"/ 300",758,293,26,salt,0,false,1);
        d.text(std::wstring(g.usedAuto?L"使用过自动驾驶":L"全程手动驾驶")+L"     ·     行车 "+decimal(g.elapsed)+L" 秒",720,345,18,salt,1,false);
        d.line(456,382,984,382,1,lineColor);
        for(int i=0;i<3;i++) {
            float y=428+i*55.f;
            mail(d,477,y,.71f,mint,ink);
            d.text(stations[mailStops[i]].name,514,y,21);
            d.text(L"停车偏差   "+decimal(g.errors[i],2,true)+L" 米",741,y,18,salt,1,false);
            d.text(std::to_wstring(g.scores[i])+L" 分",970,y,22,amber,2);
        }
        d.line(456,580,984,580,1,lineColor);
        button(456,619,249,L"再次驾驶",L"Enter",Action::Manual,true);
        button(735,619,249,L"返回首页",L"Tab",Action::Home);
    } else if(unloading) {
        float t=g.delivery;
        panel(d,420,642,600,126);
        mail(d,484,699,1.14f,t>2.4f?mint:amber,ink);
        d.text(std::wstring(stations[g.destination()].name)+(t>2.4f?L"   邮件已送达":L"   正在投递"),537,682,26);
        d.text(L"停车偏差   "+decimal(g.errors[g.leg],2,true)+L" 米",537,721,18,salt,0,false);
        d.text(L"+"+std::to_wstring(g.scores[g.leg]),975,699,47,amber,2,true,1);
        d.rect(455,749,530,4,0x5586a9a1,2);d.rect(455,749,530*t/Dispatch::duration,4,mint,2);
    } else {
        float left=g.remaining(),margin=left-g.brakingDistance();
        bool fork=g.forkLeg() && g.switchDistance()>-22;
        panel(d,32,31,333,101);
        d.rect(52,50,65,63,0xff245252,13);
        mail(d,84.5f,74,.87f,amber,ink);
        d.text(std::to_wstring(g.leg+1)+L" / 3",84,100,14,salt,1,true,1);
        d.text(L"下一站",138,58,16,salt,0,false);
        d.text(stations[g.destination()].name,136,93,30,paper);
        d.text(left>=0?L"距站":L"越过",341,58,16,salt,2,false);
        d.text(decimal(std::abs(left),std::abs(left)<100?1:0)+L" m",342,93,24,amber,2);
        float h=fork?118:76;
        panel(d,1113,31,295,h);
        if(fork) {
            bool correct=g.desired()==g.branch;
            Col lampColor=correct?mint:coral;
            d.text(g.canSwitch()?L"切换道岔":L"道岔锁定",1136,58,17,salt,0,false);
            if(g.canSwitch()) key(d,L"Q",1242,59,32);
            d.text(stations[g.branch+1].name,1384,59,23,lampColor,2);
            d.line(1136,83,1384,83,1,lineColor);
            d.circle(1144,113,5.1f,lampColor);
            std::wstring sub=g.canSwitch()?decimal(g.switchDistance()-Dispatch::lockAhead,0)+L" m 后锁定":L"已锁定";
            d.text(correct?L"方向正确":L"方向有误",1160,113,17,lampColor);
            d.text(sub,1384,113,16,paper,2,false);
            hits.push_back({1113,31,295,h,Action::Switch});
        } else {
            d.circle(1144,69,5.1f,mint);
            d.text(L"本站直达",1161,68,20);
            d.text(L"无需切换",1383,69,17,salt,2,false);
        }
        float i=552;
        d.rect(i,31,336,48,darkPanel,24);
        key(d,L"A",i+32,55,29);d.text(g.autoDrive?L"自动驾驶":L"手动驾驶",i+58,54,17,g.autoDrive?amber:paper);
        key(d,L"H",i+175,55,29);d.text(L"手册",i+200,54,17);
        key(d,L"P",i+267,55,29);d.text(L"暂停",i+292,54,17);
        hits.push_back({i,31,153,48,Action::Auto});
        hits.push_back({i+153,31,96,48,Action::Help});
        hits.push_back({i+249,31,87,48,Action::Pause});
        driveMap(d,g);speedometer(d,g);
        if(g.toast>0) {
            d.rect(462,100,516,51,0xed153639,26);
            d.text(g.notice,720,125,20,amber,1);
        }
        if(left<90.f) {
            panel(d,418,625,604,154);
            bool zone=std::abs(left)<=Dispatch::tolerance,stopping=g.speed<.08f;
            bool brake=margin<.14f*g.speed+1.18f, late=margin< -3.5f;
            std::wstring msg;
            Col c=paper;
            if(zone && stopping) {msg=L"已到站，保持停车";c=mint;}
            else if(zone && g.speed<3) {msg=L"按住 S 停稳";c=mint;}
            else if(late && g.speed>2) {msg=L"按住空格紧急制动";c=coral;}
            else if(brake && !stopping) {msg=L"按住 S 制动";c=amber;}
            else if(stopping) msg=L"轻按 W 向前靠站";
            else if(margin<g.speed*1.7f+6) {msg=L"准备制动";c=amber;}
            else msg=L"驶向停车区";
            d.text(g.autoDrive?L"自动进站":msg,449,660,22,g.autoDrive?amber:c);
            d.text((left<0?L"已过中心  ":L"距中心  ")+decimal(std::abs(left))+L" m",989,661,19,paper,2);
            // 标尺以站台中心为零，橙点是车位，白竖线是立即制动后的预测停车位。
            float k=254/std::max(14.f,std::max(std::abs(left),std::abs(margin))+2);
            d.rect(453,703,534,6,0xff77938f,3);
            d.rect(720-4*k,697,8*k,18,0xff5acb98,5);
            d.line(720,689,720,722,2,ink);
            d.line(720-k*margin,692,720-k*margin,720,4,paper);
            d.circle(720-k*left,706,10,ink);d.circle(720-k*left,706,7.5f,amber);
            d.circle(455,745,5,amber);d.text(L"当前车位",470,744,16,salt,0,false);
            d.line(610,739,610,751,3,paper);d.text(L"预测停车位",624,744,16,salt,0,false);
            d.rect(819,739,19,11,mint,2);d.text(L"停靠区  ±4 m",849,744,16,salt,0,false);
        } else if(g.canSwitch() && g.branch!=g.desired() && g.switchDistance()<126) {
            hint(std::wstring(L"按 Q 将道岔切向")+stations[g.destination()].name,coral,386);
        } else if(!g.autoDrive && g.speed<.08f) {
            if(g.canSwitch() && g.branch!=g.desired()) hint(L"按住 W 发车    ·    按 Q 切换道岔",amber,408);
            else hint(L"按住 W 发车",amber,223);
        } else if(g.autoDrive) {
            hint(L"按 W 或 S 接管驾驶",paper,293);
        } else hint(L"W  牵引     S  制动     空格  急刹",paper,403);
        if(muted) {
            d.rect(1318,45+h,89,32,darkPanel,16);
            d.text(L"已静音",1362,60+h,15,paper,1);
        }
    }
    return true;
}
