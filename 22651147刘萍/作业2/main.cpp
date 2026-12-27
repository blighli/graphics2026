// 作业2：日地月系统。刘萍，22651147。
#define GL_SILENCE_DEPRECATION
#define NOMINMAX
#ifdef _WIN32
#include <windows.h>
#endif
#ifndef __APPLE__
#define GL_GLEXT_PROTOTYPES
#endif
#ifdef __APPLE__
#include <GLUT/glut.h>
#include <mach-o/dyld.h>
#else
#include <GL/glut.h>
#endif
#ifndef APIENTRY
#define APIENTRY
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84
#endif

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#include "stb_image.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
namespace fs=std::filesystem;
constexpr double pi=3.14159265358979323846;
struct Vec3 {
    double x=0,y=0,z=0;
    Vec3 operator+(Vec3 b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec3 operator-(Vec3 b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec3 operator*(double s)const{return {x*s,y*s,z*s};}
};
double dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
Vec3 unit(Vec3 a){const double n=std::sqrt(dot(a,a));return n>1e-12?a*(1/n):Vec3{0,1,0};}

// OpenGL 2.0 entry points are loaded explicitly on Windows; no GLEW is needed.
#define SHADER_FUNCTIONS(X) \
    X(GLuint,CreateShader,(GLenum)) \
    X(void,ShaderSource,(GLuint,GLsizei,const char* const*,const GLint*)) \
    X(void,CompileShader,(GLuint)) \
    X(void,GetShaderiv,(GLuint,GLenum,GLint*)) \
    X(void,GetShaderInfoLog,(GLuint,GLsizei,GLsizei*,char*)) \
    X(void,DeleteShader,(GLuint)) \
    X(GLuint,CreateProgram,(void)) \
    X(void,AttachShader,(GLuint,GLuint)) \
    X(void,LinkProgram,(GLuint)) \
    X(void,GetProgramiv,(GLuint,GLenum,GLint*)) \
    X(void,GetProgramInfoLog,(GLuint,GLsizei,GLsizei*,char*)) \
    X(void,DeleteProgram,(GLuint)) \
    X(void,UseProgram,(GLuint)) \
    X(GLint,GetUniformLocation,(GLuint,const char*)) \
    X(void,Uniform1i,(GLint,GLint)) \
    X(void,Uniform3f,(GLint,GLfloat,GLfloat,GLfloat))
struct ShaderFunctions {
#define DECLARE(result,name,args) result(APIENTRY* name)args=nullptr;
    SHADER_FUNCTIONS(DECLARE)
#undef DECLARE
    void load(){
#ifdef _WIN32
#define LOAD(result,name,args) name=reinterpret_cast<decltype(name)>(wglGetProcAddress("gl" #name));if(!name)throw std::runtime_error("OpenGL function missing: gl" #name);
#else
#define LOAD(result,name,args) name=::gl##name;
#endif
        SHADER_FUNCTIONS(LOAD)
#undef LOAD
    }
} shader;
GLuint program=0;
fs::path assets;
struct Uniforms {GLint map,sun,color,lighting,texture,emissive,earth;} uniforms{};
struct Vertex {float position[3],normal[3],uv[2];};
std::vector<Vertex> sphere;
struct Body {
    const char* name;
    double radius,tilt,spin;
    Vec3 color,center;
    GLuint texture=0;
};
std::array<Body,3> bodies{{
    {"SUN",1.25,0,0,{1,.62,.12},{},0},
    {"EARTH",.65,23.4,0,{.15,.42,.74},{},0},
    {"MOON",.24,6.0,0,{.60,.61,.60},{},0}
}};
struct State {
    int width=1100,height=760,selected=-1;
    bool paused=false,lighting=true,textures=true,orbits=true,dragging=false;
    double time=0,speed=1,yaw=.12,pitch=.40,distance=13.5;
    int lastX=0,lastY=0;
} state;
Vec3 target{};
bool checkRequested=false;
fs::path screenshot;
auto previousTick=std::chrono::steady_clock::now();

fs::path findAssets(const char* argv0){
    std::vector<fs::path> candidates{fs::current_path()};
#ifdef HOMEWORK2_ASSET_DIR
    candidates.emplace_back(HOMEWORK2_ASSET_DIR);
#endif
    candidates.push_back(fs::absolute(fs::path(argv0)).parent_path());
#ifdef __APPLE__
    std::uint32_t size=0;_NSGetExecutablePath(nullptr,&size);std::vector<char> path(size);
    if(_NSGetExecutablePath(path.data(),&size)==0)candidates.push_back(fs::path(path.data()).parent_path());
#elif defined(_WIN32)
    std::vector<wchar_t> path(32768);const auto size=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
    if(size>0&&size<path.size())candidates.push_back(fs::path(std::wstring(path.data(),size)).parent_path());
#endif
    // Direct compilation can also locate resources beside the absolute source path.
    candidates.push_back(fs::absolute(fs::path(__FILE__)).parent_path());
    for(const auto& folder:candidates)if(fs::exists(folder/"body.vert")&&fs::exists(folder/"body.frag")&&fs::is_directory(folder/"textures"))return folder;
    throw std::runtime_error("Cannot locate body.vert, body.frag and textures. Run from the homework2 directory.");
}
std::string readFile(const fs::path& path){
    std::ifstream file(path,std::ios::binary);
    if(!file)throw std::runtime_error("Cannot open asset: "+path.filename().string());
    return {std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
}
GLuint compileShader(GLenum type,const char* name){
    const auto source=readFile(assets/name);const char* text=source.c_str();
    const GLuint id=shader.CreateShader(type);shader.ShaderSource(id,1,&text,nullptr);shader.CompileShader(id);
    GLint ok=0;shader.GetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok){
        GLint length=0;shader.GetShaderiv(id,GL_INFO_LOG_LENGTH,&length);std::vector<char> log(static_cast<std::size_t>(std::max(length,1)));
        shader.GetShaderInfoLog(id,static_cast<GLsizei>(log.size()),nullptr,log.data());shader.DeleteShader(id);
        throw std::runtime_error(std::string(name)+": "+log.data());
    }
    return id;
}
void makeProgram(){
    shader.load();const GLuint vertex=compileShader(GL_VERTEX_SHADER,"body.vert");
    GLuint fragment=0;
    try{fragment=compileShader(GL_FRAGMENT_SHADER,"body.frag");}catch(...){shader.DeleteShader(vertex);throw;}
    program=shader.CreateProgram();shader.AttachShader(program,vertex);shader.AttachShader(program,fragment);shader.LinkProgram(program);
    shader.DeleteShader(vertex);shader.DeleteShader(fragment);
    GLint ok=0;shader.GetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok){
        GLint size=0;shader.GetProgramiv(program,GL_INFO_LOG_LENGTH,&size);std::vector<char> log(static_cast<std::size_t>(std::max(size,1)));
        shader.GetProgramInfoLog(program,static_cast<GLsizei>(log.size()),nullptr,log.data());throw std::runtime_error(std::string("Shader link error: ")+log.data());
    }
    auto location=[](const char* name){const GLint value=shader.GetUniformLocation(program,name);if(value<0)throw std::runtime_error(std::string("Uniform missing: ")+name);return value;};
    uniforms={location("surfaceMap"),location("sunPosition"),location("baseColor"),location("lightingEnabled"),location("textureEnabled"),location("emissive"),location("earth")};
}
GLuint loadTexture(const char* name){
    const auto bytes=readFile(assets/"textures"/name);int width=0,height=0,channels=0;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* rgb=stbi_load_from_memory(reinterpret_cast<const unsigned char*>(bytes.data()),static_cast<int>(bytes.size()),&width,&height,&channels,3);
    if(!rgb)throw std::runtime_error(std::string("Image decode failed: ")+name);
    GLuint id=0;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,width,height,0,GL_RGB,GL_UNSIGNED_BYTE,rgb);stbi_image_free(rgb);
    std::cout<<name<<": "<<width<<" x "<<height<<'\n';return id;
}
void makeSphere(){
    constexpr int slices=128,stacks=64;
    auto vertex=[](double u,double v){
        const double lon=(u-.5)*2*pi,lat=(.5-v)*pi;
        const float x=static_cast<float>(std::cos(lat)*std::cos(lon)),y=static_cast<float>(std::sin(lat)),z=static_cast<float>(std::cos(lat)*std::sin(lon));
        return Vertex{{x,y,z},{x,y,z},{static_cast<float>(u),static_cast<float>(1-v)}};
    };
    for(int j=0;j<stacks;j++)for(int i=0;i<slices;i++){
        const double u=i/static_cast<double>(slices),v=j/static_cast<double>(stacks),s=(i+1)/static_cast<double>(slices),t=(j+1)/static_cast<double>(stacks);
        const Vertex a=vertex(u,v),b=vertex(s,v),c=vertex(s,t),d=vertex(u,t);
        if(j>0)sphere.insert(sphere.end(),{a,b,c});
        if(j<stacks-1)sphere.insert(sphere.end(),{a,c,d});
    }
}
void updateBodies(){
    const double earthAngle=state.time*.12-.42,moonAngle=state.time*.55+1.0;
    bodies[0].center={};bodies[0].spin=state.time*.12*180/pi;
    bodies[1].center={4.5*std::cos(earthAngle),0,4.5*std::sin(earthAngle)};bodies[1].spin=state.time*.85*180/pi;
    bodies[2].center=bodies[1].center+Vec3{1.25*std::cos(moonAngle),.11*std::sin(moonAngle),1.25*std::sin(moonAngle)};
    bodies[2].spin=-moonAngle*180/pi;
    target=bodies[1].center*.32;
}
struct Camera {Vec3 eye,forward,right,up;std::array<double,16> view;double tangent;};
Camera camera(){
    const Vec3 eye=target+Vec3{state.distance*std::cos(state.pitch)*std::sin(state.yaw),state.distance*std::sin(state.pitch),state.distance*std::cos(state.pitch)*std::cos(state.yaw)};
    const Vec3 forward=unit(target-eye),right=unit(cross(forward,{0,1,0})),up=cross(right,forward),back=forward*(-1);
    return {eye,forward,right,up,{{right.x,up.x,back.x,0,right.y,up.y,back.y,0,right.z,up.z,back.z,0,-dot(right,eye),-dot(up,eye),-dot(back,eye),1}},
            std::tan(20*pi/180)*std::max(1.0,state.height/static_cast<double>(state.width))};
}
Vec3 eyePoint(const Camera& c,Vec3 p){const auto& m=c.view;return {m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12],m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13],m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]};}
Vec3 screenPoint(Vec3 point){
    const auto c=camera();const Vec3 p=eyePoint(c,point);const double aspect=state.width/static_cast<double>(state.height);
    return {(p.x/(-p.z*c.tangent*aspect)+1)*state.width*.5,(1-p.y/(-p.z*c.tangent))*state.height*.5,-p.z};
}
int pick(int x,int y){
    const auto c=camera();const double nx=2.0*x/state.width-1,ny=1-2.0*y/state.height;
    const Vec3 direction=unit(c.forward+c.right*(nx*c.tangent*state.width/state.height)+c.up*(ny*c.tangent));
    double nearest=std::numeric_limits<double>::infinity();int selected=-1;
    for(int i=0;i<3;i++){
        const Vec3 oc=c.eye-bodies[i].center;const double b=dot(oc,direction),d=b*b-dot(oc,oc)+bodies[i].radius*bodies[i].radius;
        if(d<0)continue;double t=-b-std::sqrt(d);if(t<=0)t=-b+std::sqrt(d);
        if(t>0&&t<nearest){nearest=t;selected=i;}
    }
    return selected;
}

void text(double x,double y,const std::string& value,void* font=GLUT_BITMAP_HELVETICA_12){
    glRasterPos2d(x,y);for(unsigned char c:value)glutBitmapCharacter(font,c);
}
void pixelProjection(){
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,state.width,0,state.height,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
}
void drawStars(){
    struct Star{double x,y,brightness;};
    static const std::vector<Star> stars=[](){
        std::mt19937 rng(22651147);std::uniform_real_distribution<double> random(0,1);std::vector<Star> result;
        for(int i=0;i<550;i++)result.push_back({random(rng),random(rng),.16+.45*std::pow(random(rng),3)});
        return result;
    }();
    shader.UseProgram(0);pixelProjection();glDisable(GL_DEPTH_TEST);glPointSize(1.2f);
    glBegin(GL_POINTS);for(const auto& star:stars){glColor3d(star.brightness*.8,star.brightness*.9,star.brightness);glVertex2d(star.x*state.width,star.y*state.height);}glEnd();
    glEnable(GL_DEPTH_TEST);
}
void drawOrbit(Vec3 center,double radius,bool inclined=false){
    glColor3f(.13f,.21f,.28f);glBegin(GL_LINE_LOOP);
    for(int i=0;i<256;i++){
        const double a=2*pi*i/256;const Vec3 p=center+Vec3{radius*std::cos(a),inclined?.088*radius*std::sin(a):0,radius*std::sin(a)};
        glVertex3d(p.x,p.y,p.z);
    }
    glEnd();
}
void drawSunHalo(const Camera& c){
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glDepthMask(GL_FALSE);
    for(int ring=0;ring<28;ring++){
        glBegin(GL_TRIANGLE_STRIP);
        for(int i=0;i<=128;i++)for(int side=0;side<=1;side++){
            const double t=(ring+side)/28.0,r=1.23+t*.86,a=2*pi*i/128;
            glColor4d(1,.34,.035,.20*std::pow(1-t,3));
            const Vec3 p=c.right*(r*std::cos(a))+c.up*(r*std::sin(a));glVertex3d(p.x,p.y,p.z);
        }
        glEnd();
    }
    glDepthMask(GL_TRUE);glDisable(GL_BLEND);
}
void drawSphere(){
    glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_NORMAL_ARRAY);glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(3,GL_FLOAT,sizeof(Vertex),sphere[0].position);glNormalPointer(GL_FLOAT,sizeof(Vertex),sphere[0].normal);
    glTexCoordPointer(2,GL_FLOAT,sizeof(Vertex),sphere[0].uv);glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(sphere.size()));
    glDisableClientState(GL_VERTEX_ARRAY);glDisableClientState(GL_NORMAL_ARRAY);glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}
void drawInterface(){
    shader.UseProgram(0);glDisable(GL_DEPTH_TEST);pixelProjection();
    const double top=state.height;
    glColor3f(.50f,.65f,.74f);text(27,top-30,"HOMEWORK 2  /  LIGHTING & TEXTURE MAPPING");
    glColor3f(.94f,.97f,1);text(27,top-58,"Sun / Earth / Moon",GLUT_BITMAP_HELVETICA_18);
    const std::array<std::string,4> labels{{state.lighting?"L  LIGHT: ON":"L  LIGHT: OFF",state.textures?"T  MAP: ON":"T  MAP: OFF",state.paused?"SPACE  PLAY":"SPACE  PAUSE","R  RESET"}};
    for(int i=0;i<4;i++){
        const double x=27+i*133;const bool enabled=i==0?state.lighting:i==1?state.textures:i==2?!state.paused:false;
        glColor3f(enabled?.09f:.055f,enabled?.28f:.12f,enabled?.29f:.18f);
        glBegin(GL_QUADS);glVertex2d(x,top-108);glVertex2d(x+123,top-108);glVertex2d(x+123,top-80);glVertex2d(x,top-80);glEnd();
        glColor3f(.85f,.94f,.95f);text(x+11,top-98,labels[i]);
    }
    glColor3f(.48f,.85f,.80f);text(27,top-137,state.selected<0?"Click a sphere to show its name":"SELECTED: "+std::string(bodies[state.selected].name));
    if(state.selected>=0){
        const auto& b=bodies[state.selected];const Vec3 point=screenPoint(b.center);const auto c=camera();
        if(point.z>b.radius){
            const double radius=state.height*b.radius/(2*c.tangent*std::sqrt(point.z*point.z-b.radius*b.radius))+6;
            glColor3f(.37f,.94f,.87f);glBegin(GL_LINE_LOOP);
            for(int i=0;i<128;i++){const double a=2*pi*i/128;glVertex2d(point.x+radius*std::cos(a),state.height-point.y+radius*std::sin(a));}glEnd();
            text(std::clamp(point.x-22.0,12.0,std::max(12.0,state.width-80.0)),
                 std::clamp(state.height-point.y+radius+12,85.0,std::max(85.0,state.height-165.0)),b.name,GLUT_BITMAP_HELVETICA_18);
        }
    }
    glColor3f(.62f,.72f,.80f);text(27,73,"Left click: select   Right drag: orbit   Scroll / +/-: zoom");
    text(27,49,"Space: pause   L: sunlight   T: textures   O: orbits   R: reset   Esc: exit");
    glColor3f(.39f,.53f,.63f);text(27,25,"Liu Ping  /  22651147    |    Illustrative sizes and orbital speeds");
    glEnable(GL_DEPTH_TEST);
}
void render(){
    updateBodies();glViewport(0,0,state.width,state.height);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);drawStars();
    const auto c=camera();const double nearPlane=.1,halfHeight=nearPlane*c.tangent,aspect=state.width/static_cast<double>(state.height);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glFrustum(-halfHeight*aspect,halfHeight*aspect,-halfHeight,halfHeight,nearPlane,100);
    glMatrixMode(GL_MODELVIEW);glLoadMatrixd(c.view.data());
    if(state.orbits){drawOrbit({},4.5);drawOrbit(bodies[1].center,1.25,true);}
    drawSunHalo(c);shader.UseProgram(program);
    const Vec3 sun=eyePoint(c,{});shader.Uniform3f(uniforms.sun,static_cast<float>(sun.x),static_cast<float>(sun.y),static_cast<float>(sun.z));
    shader.Uniform1i(uniforms.map,0);shader.Uniform1i(uniforms.lighting,state.lighting);shader.Uniform1i(uniforms.texture,state.textures);
    for(int i=0;i<3;i++){
        const auto& b=bodies[i];shader.Uniform1i(uniforms.emissive,i==0);shader.Uniform1i(uniforms.earth,i==1);
        shader.Uniform3f(uniforms.color,static_cast<float>(b.color.x),static_cast<float>(b.color.y),static_cast<float>(b.color.z));glBindTexture(GL_TEXTURE_2D,b.texture);
        glPushMatrix();glTranslated(b.center.x,b.center.y,b.center.z);glRotated(b.tilt,0,0,1);glRotated(b.spin,0,1,0);glScaled(b.radius,b.radius,b.radius);drawSphere();glPopMatrix();
    }
    drawInterface();
}
void setTitle(){
    const std::string title="22651147 Liu Ping - Homework 2 - "+std::string(state.selected<0?"Sun / Earth / Moon":bodies[state.selected].name);glutSetWindowTitle(title.c_str());
}
void reset(){state=State{};previousTick=std::chrono::steady_clock::now();updateBodies();setTitle();glutPostRedisplay();}
void cleanup(){
    for(auto& b:bodies)if(b.texture){glDeleteTextures(1,&b.texture);b.texture=0;}
    if(program){shader.UseProgram(0);shader.DeleteProgram(program);program=0;}
}
void keyboard(unsigned char key,int,int){
    switch(key){
        case 27:cleanup();glutDestroyWindow(glutGetWindow());std::exit(0);
        case ' ':state.paused=!state.paused;break;
        case 'l':case 'L':state.lighting=!state.lighting;break;
        case 't':case 'T':state.textures=!state.textures;break;
        case 'o':case 'O':state.orbits=!state.orbits;break;
        case 'r':case 'R':{const int width=state.width,height=state.height;reset();state.width=width;state.height=height;break;}
        case '+':case '=':state.distance=std::max(6.0,state.distance/1.1);break;
        case '-':case '_':state.distance=std::min(32.0,state.distance*1.1);break;
        default:break;
    }
    glutPostRedisplay();
}
void mouse(int button,int action,int x,int y){
    if(action==GLUT_DOWN&&(button==3||button==4)){keyboard(button==3?'+':'-',x,y);return;}
    if(button==GLUT_RIGHT_BUTTON){state.dragging=action==GLUT_DOWN;state.lastX=x;state.lastY=y;return;}
    if(button==GLUT_LEFT_BUTTON&&action==GLUT_DOWN){
        if(y>=80&&y<=108)for(int i=0;i<4;i++)if(x>=27+i*133&&x<=150+i*133){keyboard(std::array<unsigned char,4>{{'l','t',' ','r'}}[i],x,y);return;}
        updateBodies();state.selected=pick(x,y);setTitle();glutPostRedisplay();
    }
}
void motion(int x,int y){
    if(!state.dragging)return;state.yaw-=(x-state.lastX)*.006;
    state.pitch=std::clamp(state.pitch+(y-state.lastY)*.006,-1.35,1.35);state.lastX=x;state.lastY=y;glutPostRedisplay();
}
void reshape(int width,int height){state.width=std::max(width,1);state.height=std::max(height,1);glutPostRedisplay();}
void advance(double dt){if(!state.paused)state.time+=std::clamp(dt,0.0,.25)*state.speed;}
void timer(int){
    const auto now=std::chrono::steady_clock::now();advance(std::chrono::duration<double>(now-previousTick).count());previousTick=now;
    if(!state.paused)glutPostRedisplay();glutTimerFunc(16,timer,0);
}

void append32(std::vector<std::uint8_t>& out,std::uint32_t n) {
    for(int shift:{24,16,8,0})out.push_back(static_cast<std::uint8_t>(n>>shift));
}
void pngChunk(std::vector<std::uint8_t>& out,const char* kind,const std::vector<std::uint8_t>& data) {
    append32(out,static_cast<std::uint32_t>(data.size()));const auto start=out.size();
    out.insert(out.end(),kind,kind+4);out.insert(out.end(),data.begin(),data.end());
    std::uint32_t crc=0xffffffffu;
    for(std::size_t i=start;i<out.size();i++) {
        crc^=out[i];for(int bit=0;bit<8;bit++)crc=(crc>>1)^((crc&1)?0xedb88320u:0u);
    }
    append32(out,crc^0xffffffffu);
}
std::vector<std::uint8_t> pixels() {
    std::vector<std::uint8_t> rgb(static_cast<std::size_t>(state.width)*state.height*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);glFinish();
    glReadPixels(0,0,state.width,state.height,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());return rgb;
}
void savePNG(const fs::path& path,const std::vector<std::uint8_t>& rgb) {
    std::vector<std::uint8_t> raw;
    for(int y=state.height-1;y>=0;y--) {
        raw.push_back(0);const auto start=rgb.begin()+static_cast<std::ptrdiff_t>(y)*state.width*3;
        raw.insert(raw.end(),start,start+state.width*3);
    }
    std::vector<std::uint8_t> zlib{0x78,0x01};
    for(std::size_t i=0;i<raw.size();) {
        const std::size_t size=std::min<std::size_t>(65535,raw.size()-i);
        zlib.push_back(i+size==raw.size()?1:0);
        for(const auto n:{static_cast<std::uint16_t>(size),static_cast<std::uint16_t>(~size)}) {
            zlib.push_back(static_cast<std::uint8_t>(n));zlib.push_back(static_cast<std::uint8_t>(n>>8));
        }
        zlib.insert(zlib.end(),raw.begin()+static_cast<std::ptrdiff_t>(i),raw.begin()+static_cast<std::ptrdiff_t>(i+size));i+=size;
    }
    std::uint32_t a=1,b=0;for(auto value:raw){a=(a+value)%65521;b=(b+a)%65521;}append32(zlib,(b<<16)|a);
    std::vector<std::uint8_t> png{137,80,78,71,13,10,26,10},header;
    append32(header,static_cast<std::uint32_t>(state.width));append32(header,static_cast<std::uint32_t>(state.height));
    header.insert(header.end(),{8,2,0,0,0});pngChunk(png,"IHDR",header);pngChunk(png,"IDAT",zlib);pngChunk(png,"IEND",{});
    std::ofstream file(path,std::ios::binary);file.write(reinterpret_cast<const char*>(png.data()),static_cast<std::streamsize>(png.size()));
    if(!file)throw std::runtime_error("Cannot save screenshot: "+path.filename().string());
}
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void check(){
    require(sphere.size()/3==16128,"Sphere mesh triangle count is incorrect");
    for(const auto& v:sphere){
        const Vec3 n{v.normal[0],v.normal[1],v.normal[2]};require(std::abs(dot(n,n)-1)<1e-5,"Sphere normal is invalid");
        require(v.uv[0]>=0&&v.uv[0]<=1&&v.uv[1]>=0&&v.uv[1]<=1,"Sphere UV is invalid");
    }
    state.paused=true;render();
    for(int i=0;i<3;i++){
        const auto p=screenPoint(bodies[i].center);
        mouse(GLUT_LEFT_BUTTON,GLUT_DOWN,static_cast<int>(std::round(p.x)),static_cast<int>(std::round(p.y)));
        require(state.selected==i,"Ray picking returned the wrong body");
    }
    mouse(GLUT_LEFT_BUTTON,GLUT_DOWN,1,state.height-1);require(state.selected==-1,"Empty click did not clear selection");
    // Compare only the central region of Earth, excluding the changing HUD labels.
    auto earthSignature=[](){
        const auto image=pixels();const auto p=screenPoint(bodies[1].center);const auto c=camera();
        const double radius=.70*state.height*bodies[1].radius/(2*c.tangent*p.z);
        std::uint64_t hash=1469598103934665603ull;int visible=0;
        for(int y=0;y<state.height;y++)for(int x=0;x<state.width;x++){
            const double dx=x-p.x,dy=y-(state.height-p.y);
            if(dx*dx+dy*dy>radius*radius)continue;
            const auto offset=(static_cast<std::size_t>(y)*state.width+x)*3;
            for(int k=0;k<3;k++){hash^=image[offset+k];hash*=1099511628211ull;}
            if(image[offset]>40||image[offset+1]>40||image[offset+2]>40)visible++;
        }
        require(visible>300,"Earth is not visible");return hash;
    };
    render();const auto lit=earthSignature();keyboard('l',0,0);render();
    require(earthSignature()!=lit,"Lighting toggle had no effect on Earth pixels");keyboard('l',0,0);
    keyboard('t',0,0);render();require(earthSignature()!=lit,"Texture toggle had no effect on Earth pixels");keyboard('t',0,0);
    const double distance=state.distance;mouse(3,GLUT_DOWN,0,0);require(state.distance<distance,"Zoom failed");
    const double yaw=state.yaw;mouse(GLUT_RIGHT_BUTTON,GLUT_DOWN,500,350);motion(560,365);mouse(GLUT_RIGHT_BUTTON,GLUT_UP,560,365);
    require(state.yaw!=yaw&&!state.dragging,"Orbit camera drag failed");
    keyboard('r',0,0);require(state.time==0&&state.lighting&&state.textures&&state.selected==-1,"Reset failed");
    state.paused=true;advance(.1);require(state.time==0,"Paused animation advanced");keyboard(' ',0,0);advance(.1);require(state.time>0,"Animation did not advance");
    updateBodies();require(std::abs(std::sqrt(dot(bodies[1].center,bodies[1].center))-4.5)<1e-8,"Earth orbit radius changed");
    const Vec3 relative=bodies[2].center-bodies[1].center;require(std::abs(std::hypot(relative.x,relative.z)-1.25)<1e-8,"Moon did not follow Earth");
    for(int step=0;step<=240;step++){
        state.time=step*.5;updateBodies();const auto view=camera();
        for(const auto& body:bodies){
            const auto p=screenPoint(body.center);
            require(p.z>body.radius,"Body is behind the camera");
            const double radius=state.height*body.radius/(2*view.tangent*std::sqrt(p.z*p.z-body.radius*body.radius));
            require(p.x>radius+5&&p.x<state.width-radius-5&&p.y>radius+5&&p.y<state.height-radius-5,"An orbit leaves the default view");
        }
    }
    keyboard('r',0,0);state.paused=true;
    // Overlapping projections must select the nearer surface, not the first body.
    const auto c=camera();bodies[0].center=target;bodies[1].center=target-c.forward*2;bodies[2].center=target+c.right*20;
    require(pick(state.width/2,state.height/2)==1,"Nearest-surface picking failed");
    keyboard('r',0,0);state.paused=true;render();
    require(glGetError()==GL_NO_ERROR,"OpenGL error after interaction checks");
    if(!screenshot.empty()){
        const auto p=screenPoint(bodies[1].center);mouse(GLUT_LEFT_BUTTON,GLUT_DOWN,static_cast<int>(std::round(p.x)),static_cast<int>(std::round(p.y)));
        render();savePNG(screenshot,pixels());
    }
    std::cout<<"PASS: sphere/UV, shaders, three image textures, Sun/Earth/Moon picking, nearest intersection, lighting/texture pixel comparison, orbit camera, zoom, pause/resume, reset, hierarchical orbits, 120-second view coverage; OpenGL error = 0.\n";
}
void display(){
    render();
    if(checkRequested){
        try{check();cleanup();glutDestroyWindow(glutGetWindow());std::exit(0);}
        catch(const std::exception& error){std::cerr<<"CHECK FAILED: "<<error.what()<<'\n';cleanup();std::exit(1);}
    }
    glutSwapBuffers();
}
} // namespace

int main(int argc,char** argv){
    try{
        for(int i=1;i<argc;i++){
            const std::string argument=argv[i];
            if(argument=="--check")checkRequested=true;
            else if(argument=="--screenshot"&&i+1<argc)screenshot=fs::u8path(argv[++i]);
            else if(argument=="--assets"&&i+1<argc)assets=fs::u8path(argv[++i]);
            else{std::cout<<"Usage: homework2 [--assets directory] [--check [--screenshot output.png]]\n";return 1;}
        }
        if(!screenshot.empty()&&!checkRequested)throw std::runtime_error("Use --check with --screenshot.");
        if(assets.empty())assets=findAssets(argv[0]);
        int glutArgc=1;char* glutArgv[]={argv[0],nullptr};glutInit(&glutArgc,glutArgv);
        glutInitDisplayMode(GLUT_RGB|GLUT_DOUBLE|GLUT_DEPTH|GLUT_MULTISAMPLE);glutInitWindowSize(state.width,state.height);glutInitWindowPosition(100,80);
        glutCreateWindow("22651147 Liu Ping - Homework 2 - Sun / Earth / Moon");
        glClearColor(.012f,.022f,.044f,1);glEnable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);
        std::cout<<"22651147 Liu Ping | Homework 2\nOpenGL: "<<glGetString(GL_VERSION)<<"\nRenderer: "<<glGetString(GL_RENDERER)<<'\n';
        makeProgram();makeSphere();
        bodies[0].texture=loadTexture("sun.bmp");bodies[1].texture=loadTexture("earth.jpg");bodies[2].texture=loadTexture("moon.jpg");
        updateBodies();glutDisplayFunc(display);glutReshapeFunc(reshape);glutKeyboardFunc(keyboard);glutMouseFunc(mouse);glutMotionFunc(motion);glutTimerFunc(16,timer,0);
        glutMainLoop();
    }catch(const std::exception& error){std::cerr<<"Homework 2: "<<error.what()<<'\n';return 1;}
    return 0;
}
