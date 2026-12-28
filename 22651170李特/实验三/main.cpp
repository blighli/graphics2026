#include "scene.hpp"
int W,H,sm,season=0,skyMode=0;
GLuint mirror;
double tm=0,hour=17.68,angle=.405,tilt=-.047,distanceTo=12.8;
bool cycle=true,paused=false,walk=false,show=true,automatic=true,autoWeather=true,lights[]={true,true,true};
Vec eye,target={0.12,2.66,0},forwardV,rightV,upV,sun,rS,uS;
double day,wet,leaf;
bool studio=false,wireframe=false,tour=false;
int focusPart=0;
double tourTime=0;
const char* groups[]={"all","shop","vending","beacon"};
void focusModel(){
    const Vec centers[]={{-1.35,2.5,-2.2},{-2,2.1,-2.7},{-2,1.21,.51},{3.96,2.63,1.5}};
    const double ranges[]={16.,14.,10.,7.5};
    walk=false;angle=focusPart==2?.07:.35;tilt=.18;
    target=centers[focusPart];distanceTo=ranges[focusPart];
}
void model(){
    if(studio&&focusPart)glCallList(parts.at(groups[focusPart]));
    else shop();
}
void updateTour(double dt){
    tourTime=fmod(tourTime+dt,32.);
    const double hours[]={10.5,14.,17.9,22.,34.5};
    season=int(tourTime/8);
    double u=fmod(tourTime,8.)/8.,f=clamp((u-.69)/.31,0.,1.);
    f=f*f*(3.-2.*f);
    leaf=season+f;hour=fmod(hours[season]+f*(hours[season+1]-hours[season]),24.);
    skyMode=season==1?1:season==3?2:0;
    double t=tourTime*pi/16;
    angle=.35+.24*sin(t);tilt=.02+.088*cos(t);
    distanceTo=12.8+1.3*sin(2*t);
}
void axes(){
    forwardV={-sin(angle)*cos(tilt),-sin(tilt),-cos(angle)*cos(tilt)};
    rightV=norm(cross(forwardV,{0,1,0}));upV=cross(rightV,forwardV);
    if(!walk)eye=target-forwardV*distanceTo;
}
void reset(){walk=false;angle=.405;tilt=-.047;distanceTo=12.8;target={0.12,2.66,0};axes();}
void stopTour(){
    if(!tour)return;
    tour=false;automatic=autoWeather=cycle=false;
}
void key(GLFWwindow* w,int k,int,int a,int){
    if(a!=GLFW_PRESS)return;
    if(k==GLFW_KEY_F5){
        if(tour){stopTour();return;}
        studio=wireframe=paused=false;reset();tour=true;tourTime=0;
        for(auto& v:lights)v=true;
        updateTour(0);return;
    }
    if(k!=GLFW_KEY_H&&k!=GLFW_KEY_SPACE&&!(k>=GLFW_KEY_F1&&k<=GLFW_KEY_F3))stopTour();
    if(k>=GLFW_KEY_1 && k<=GLFW_KEY_4){season=k-GLFW_KEY_1;automatic=false;}
    if(k>=GLFW_KEY_F1 && k<=GLFW_KEY_F3)lights[k-GLFW_KEY_F1]^=true;
    switch(k){
        case GLFW_KEY_ESCAPE:glfwSetWindowShouldClose(w,1);break;
        case GLFW_KEY_F4:studio=!studio;wireframe=false;focusPart=0;if(studio)focusModel();else reset();break;
        case GLFW_KEY_F6:if(!studio){studio=true;focusPart=0;focusModel();}wireframe=!wireframe;break;
        case GLFW_KEY_F7:focusPart=studio?(focusPart+1)%4:1;studio=true;focusModel();break;
        case GLFW_KEY_TAB:if(studio){studio=wireframe=false;reset();}axes();walk=!walk;if(!walk)target=eye+forwardV*distanceTo;break;
        case GLFW_KEY_R:if(studio)focusModel();else reset();break;
        case GLFW_KEY_H:show=!show;break;
        case GLFW_KEY_SPACE:paused=!paused;break;
        case GLFW_KEY_T:cycle=!cycle;break;
        case GLFW_KEY_Y:automatic=!automatic;autoWeather=automatic;break;
        case GLFW_KEY_C:autoWeather=false;skyMode=(skyMode+1)%4;break;
        case GLFW_KEY_LEFT_BRACKET:case GLFW_KEY_RIGHT_BRACKET:
            cycle=false;hour=fmod(hour+(k==GLFW_KEY_LEFT_BRACKET?23:1),24.);break;
    }
}
void cursor(GLFWwindow* w,double x,double y){
    static double lx=x,ly=y;
    double dx=x-lx,dy=y-ly;lx=x;ly=y;
    if(glfwGetMouseButton(w,0)||glfwGetMouseButton(w,1))stopTour();
    if(glfwGetMouseButton(w,0)){
        angle-=dx*.005;tilt=clamp(tilt+dy*(walk?.005:-.005),-1.43,1.43);
    }
    if(!walk && glfwGetMouseButton(w,1))target=target+(upV*dy-rightV*dx)*(.001*distanceTo);
}
void update(GLFWwindow* w,double dt){
    axes();
    if(walk){
        auto held=[&](int k){return glfwGetKey(w,k)==GLFW_PRESS;};
        eye=eye+(forwardV*(held('W')-held('S'))+rightV*(held('D')-held('A'))+Vec{0.,double(held('E')-held('Q')),0.})*dt*3.;
        eye.y=clamp(eye.y,.21,18.);eye.x=clamp(eye.x,-21.,21.);eye.z=clamp(eye.z,-21.,21.);
    }
    if(tour){if(!paused){tm+=dt;updateTour(dt);}return;}
    if(!paused){
        if(automatic && int(tm/14)!=int((tm+dt)/14))season=(season+1)%4;
        tm+=dt;
        if(cycle)hour=fmod(hour+dt*.17,24.);
    }
    if(autoWeather)skyMode=season==3?2:season==1?1:0;
    double delta=season-leaf; if(delta>2)delta-=4;if(delta< -2)delta+=4;
    leaf=fmod(4.+leaf+clamp(delta,-dt*.72,dt*.72),4.);
}
GLuint active;
void use(GLuint shaderID){active=shaderID;glUseProgram(active);}
void param(const char* name,Vec v){glUniform3f(glGetUniformLocation(active,name),v.x,v.y,v.z);}
void param(const char* name,int n){glUniform1i(glGetUniformLocation(active,name),n);}
void overlay(){
    glBegin(GL_QUADS);glVertex2f(0,0);glVertex2f(1,0);glVertex2f(1,1);glVertex2f(0,1);glEnd();
}
void prepareTexture(GLuint& id){
    glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}
void copyBuffer(GLuint tex,int type,int w,int h){
    glBindTexture(GL_TEXTURE_2D,tex);
    glCopyTexImage2D(GL_TEXTURE_2D,0,type,0,0,w,h,0);
}
void look(Vec p,Vec dir,Vec up){
    Vec q=p+dir;gluLookAt(p.x,p.y,p.z,q.x,q.y,q.z,up.x,up.y,up.z);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
}
void particles(){
    mt19937 seed(777);
    auto randunit=[&](){return seed()/4294967296.;};
    bool rain=skyMode==1,snow=skyMode==2;
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);glBegin(rain?GL_LINES:GL_QUADS);
    for(int i=0;i<(rain?2400:snow?2100:510);i++){
        double speed=(.68+randunit()*.6)*(rain?10:snow?1.8:.79),phase=randunit()*66;
        double y=10.-fmod(tm*speed+phase,10.4);
        double x=eye.x+randunit()*24-12+(rain?y*.13:sin(tm+phase)*.76),z=eye.z+randunit()*24-12;
        Vec p={x,y,z};
        if(dot(p-eye,forwardV)<1.5)continue;
        if(rain){
            glColor4d(.66,.8,1,.41);vertex(p);vertex(p+Vec{.033,.25,0});
        }else{
            if(snow)glColor4d(.97,.99,1,.89);
            else if(season==0)glColor4d(1,.67,.81,.94);
            else if(season==1)glColor4d(1,1,.36,.89);
            else if(season==2)glColor4d(1,.39,.075,.95);
            else continue;
            double r=(.012+.022*randunit())*(snow?.76:1.);
            Vec a=rightV*r,b=upV*r;
            if(!snow){a=a+upV*(sin(phase+tm)*r);b=b*(.69*cos(2*tm+phase));}
            vertex(p+a);vertex(p+b);vertex(p-a);vertex(p-b);
        }
    }
    glEnd();glDepthMask(GL_TRUE);glDisable(GL_BLEND);
}
void hud(){
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,0,H,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    auto label=[](int x,int y,string s){
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(.045,.085,.16,.78);glRecti(x-12,y-10,x+int(s.size())*10+13,y+23);
        glDisable(GL_BLEND);glColor3f(1,.98,.87);glRasterPos2i(x,y);glListBase(font);glCallLists(int(s.size()),GL_UNSIGNED_BYTE,s.data());
    };
    const char* seasons[]={"SPRING","SUMMER","AUTUMN","WINTER"};
    const char* modes[]={"CLEAR","RAIN","SNOW","CLOUDY"};
    char msg[180];snprintf(msg,sizeof msg,"SKY MART  /  03     %s   %02d:%02d   %s",seasons[season],int(hour),int(hour*60)%60,modes[skyMode]);
    if(studio)snprintf(msg,sizeof msg,"OBJ  /  %s    %d triangles   %s",groups[focusPart],focusPart?partFaces.at(groups[focusPart]):triangles,wireframe?"WIRE":"SOLID");
    label(32,H-45,msg);
    snprintf(msg,sizeof msg,"%s    LIGHTS %d%d%d   %s",tour?"TOUR":studio?"MODEL":walk?"WALK":"ORBIT",int(lights[0]),int(lights[1]),int(lights[2]),paused?"PAUSE":"LIVE");
    label(W-32-int(strlen(msg))*10,H-45,msg);
    if(studio)label(32,30,"F4 Scene   F6 Wire   F7 Group   Drag Orbit/Pan   Wheel Zoom   R Reset");
    else if(walk)label(32,30,"WASD Move   Q/E Height   Drag Look   Tab Orbit   R Reset   H Hide");
    else label(32,30,W>=1110?"1-4 Season   C Weather   [ ] Hour   T Clock   Y Year   Tab Walk   F1-3 Lights   F4 OBJ   F5 Tour   H Hide":"1-4 Season   Tab Walk   F1-3 Lights   F4 OBJ   F5 Tour   H Hide");
}
void draw(){
    axes();double a=(hour-6)*pi/12;
    day=clamp(.47+sin(a)*1.55,0.,1.);
    wet=skyMode==1?.86:skyMode==2?.42:skyMode==3?1.:0.;
    sun=norm({-.19-.55*sin(a),max(.13,abs(sin(a))),-.96});
    rS=norm(cross(Vec{0,1,0},sun));uS=cross(sun,rS);
    sm=min({W,H,1280});
    glEnable(GL_DEPTH_TEST);glViewport(0,0,sm,sm);
    glClear(GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(-10,10,-10,10,-30,30);
    look({},sun*(-1),uS);
    glColorMask(0,0,0,0);if(!studio)glCallList(garden);model();glColorMask(1,1,1,1);
    copyBuffer(shadowTex,GL_DEPTH_COMPONENT24,sm,sm);
    for(int pass=studio?1:0;pass<2;pass++){
    glViewport(0,0,W,H);glClear(GL_DEPTH_BUFFER_BIT);glDisable(GL_DEPTH_TEST);
    use(post);param("sky",1);param("weather",{day,wet,leaf});param("pixel",{1./W,1./H,tm});
    double aspect=double(W)/H,fov=walk?65:45;
    double k=tan(fov*pi/360);
    auto reflectY=[&](Vec v){return Vec{v.x,pass?v.y:-v.y,v.z};};
    param("front",reflectY(forwardV));param("side",reflectY(rightV)*(k*aspect));param("up",reflectY(upV)*k);param("sun",sun);
    if(studio){glClearColor(.22f,.29f,.39f,1);glClear(GL_COLOR_BUFFER_BIT);}else overlay();
    glMatrixMode(GL_PROJECTION);glLoadIdentity();gluPerspective(fov,aspect,.12,100);gluLookAt(eye.x,eye.y,eye.z,eye.x+forwardV.x,eye.y+forwardV.y,eye.z+forwardV.z,upV.x,upV.y,upV.z);
    if(!pass)glScaled(1,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glEnable(GL_DEPTH_TEST);use(program);
    param("weather",{day,wet,leaf});param("clockData",{tm,0,1./sm});
    param("pixel",{1./W,1./H,tm});param("reflection",2);param("eye",reflectY(eye));param("rightS",rS);param("upS",uS);param("sun",sun);
    param("light",{double(lights[0]),double(lights[1]),double(lights[2])});
    param("lamps",{2.2,2.87,1.32});param("shadow",0);
    param("mirrored",1-pass);param("store",0);if(!studio)glCallList(garden);param("store",1);model();
    if(studio&&wireframe){
        glEnable(GL_POLYGON_OFFSET_LINE);glPolygonOffset(-1,-1);
        glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
        param("store",2);model();glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
        glDisable(GL_POLYGON_OFFSET_LINE);
    }
    if(!pass){
        glDisable(GL_DEPTH_TEST);glActiveTexture(GL_TEXTURE2);
        copyBuffer(mirror,GL_RGB8,W,H);glActiveTexture(GL_TEXTURE0);
    }else if(!studio){
        param("store",0);box(0,-.05,7.39,64,.08,8.61,0x494760,5);
    }
    }
    glDisable(GL_DEPTH_TEST);
    copyBuffer(colorTex,GL_RGB8,W,H);
    glActiveTexture(GL_TEXTURE1);copyBuffer(depthTex,GL_DEPTH_COMPONENT24,W,H);glActiveTexture(GL_TEXTURE0);
    use(post);param("sky",0);param("rgb",0);param("depth",1);overlay();use(0);
    glEnable(GL_DEPTH_TEST);if(!studio)particles();glDisable(GL_DEPTH_TEST);
    if(show)hud();
}
void capture(string filename){
    vector<unsigned char> data(W*H*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,data.data());
    ofstream out(filename+".ppm",ios::binary);out<<"P6\n"<<W<<" "<<H<<"\n255\n";
    for(int y=H-1;y>=0;y--)out.write((char*)data.data()+3*y*W,3*W);
    if(!out||glGetError())throw runtime_error("frame capture failed");
}
int main(int argc,char** argv) try{
    bool preview=argc>1 && string(argv[1])=="--preview";
    bool test=preview || (argc>1 && string(argv[1])=="--test");
    wchar_t exe[32768]; GetModuleFileNameW(nullptr,exe,32768);
    assets=wstring(exe);assets.resize(assets.find_last_of(L"\\")+1);
    if(GetFileAttributesW((assets+L"market.obj").c_str())==INVALID_FILE_ATTRIBUTES)assets+=L"../";
    glfwSetErrorCallback([](int,const char* s){fprintf(stderr,"%s\n",s);});
    if(!glfwInit())return 1;
    glfwWindowHint(GLFW_VISIBLE,!test);
    auto w=glfwCreateWindow(preview?800:1280,preview?450:720,"Sky Mart | Four Seasons - OpenGL 03",nullptr,nullptr);
    if(!w)return 2;
    glfwMakeContextCurrent(w);glfwSwapInterval(1);
    printf("%s\n",glGetString(GL_RENDERER));
    initialize();program=linkShaders("garden");post=linkShaders("screen");
    prepareTexture(mirror);prepareTexture(shadowTex);prepareTexture(colorTex);prepareTexture(depthTex);
    loadMarket();landscape();
    HDC dc=wglGetCurrentDC();auto face=CreateFontA(-18,0,0,0,FW_MEDIUM,0,0,0,ANSI_CHARSET,0,0,0,0,"Consolas");
    auto old=SelectObject(dc,face);font=glGenLists(128);wglUseFontBitmapsA(dc,32,95,font+32);
    SelectObject(dc,old);DeleteObject(face);
    glfwSetWindowSizeLimits(w,800,450,GLFW_DONT_CARE,GLFW_DONT_CARE);
    glfwSetKeyCallback(w,key);glfwSetCursorPosCallback(w,cursor);
    glfwSetScrollCallback(w,[](GLFWwindow*,double,double d){stopTour();if(!walk)distanceTo=clamp(distanceTo*exp(-.12*d),1.,28.);});
    double last=glfwGetTime();
    while(!glfwWindowShouldClose(w)){
        glfwGetFramebufferSize(w,&W,&H);if(!W||!H){glfwWaitEvents();continue;}
        double now=glfwGetTime();update(w,min(.1,now-last));last=now;
        if(preview){
            show=false;
            for(int i=0;i<192;i++){
                double u=i/48.,v=u-floor(u),blend=clamp((v-.69)/.31,0.,1.);
                season=int(u);leaf=season+blend;
                skyMode=season==1?1:season==3?2:0;
                const double hours[]={10.5,14.,17.9,22.,34.5};
                hour=fmod(hours[season]+(hours[season+1]-hours[season])*blend,24.);
                tm=i/16.;angle=.405+.12*sin(u*pi*.5);
                tilt=-.047+.025*sin(u*pi);
                draw();capture("frame"+to_string(i));
            }
            break;
        }
        if(test){
            show=false;draw();capture("start");
            show=true;key(w,GLFW_KEY_F4,0,GLFW_PRESS,0);draw();capture("model");
            key(w,GLFW_KEY_F6,0,GLFW_PRESS,0);
            for(int i=1;i<=4;i++){
                key(w,GLFW_KEY_F7,0,GLFW_PRESS,0);
                draw();capture("wireframe"+to_string(i));
            }
            key(w,GLFW_KEY_F4,0,GLFW_PRESS,0);show=false;
            for(int j=0;j<3;j++){
                key(w,GLFW_KEY_F1+j,0,GLFW_PRESS,0);
                draw();capture("off"+to_string(j));
                key(w,GLFW_KEY_F1+j,0,GLFW_PRESS,0);
            }
            for(int i=0;i<4;i++){
                season=i;leaf=i;skyMode=i==1?1:i==3?2:0;
                hour=vector<double>{10.5,14,17.9,22}[i];tm=i*2.2;
                draw();capture("view"+to_string(i));
            }
            key(w,GLFW_KEY_TAB,0,GLFW_PRESS,0);eye={1,1.6,6.3};angle=.55;tilt=-.09;
            skyMode=0;hour=9;draw();capture("walk");
            show=true;key(w,GLFW_KEY_F5,0,GLFW_PRESS,0);
            for(int i=0;i<4;i++){updateTour(i?8:1);draw();capture("tour"+to_string(i));}
            break;
        }
        draw();glfwSwapBuffers(w);glfwPollEvents();
    }
    glfwDestroyWindow(w);glfwTerminate();return 0;
}catch(const exception& e){fprintf(stderr,"%s\n",e.what());return 3;}

