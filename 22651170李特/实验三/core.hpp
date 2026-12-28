#define NOMINMAX
#include <windows.h>
#include <GLFW/glfw3.h>
#include <GL/glext.h>
#include <sstream>
#include <map>
#include <GL/glu.h>
#include <algorithm>
#include <cmath>

#include <fstream>
#include <random>
#include <stdexcept>
#include <vector>
using namespace std;

constexpr double pi=3.141592653589793;
struct Vec { double x,y,z; };
Vec operator+(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec operator-(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec operator*(Vec a,double k){return {a.x*k,a.y*k,a.z*k};}

#define GL_PROCS(X) \
 X(CreateShader,CREATESHADER) X(ShaderSource,SHADERSOURCE) \
 X(CompileShader,COMPILESHADER) X(GetShaderiv,GETSHADERIV) \
 X(GetShaderInfoLog,GETSHADERINFOLOG) X(CreateProgram,CREATEPROGRAM) \
 X(AttachShader,ATTACHSHADER) X(LinkProgram,LINKPROGRAM) \
 X(GetProgramiv,GETPROGRAMIV) X(GetProgramInfoLog,GETPROGRAMINFOLOG) \
 X(UseProgram,USEPROGRAM) X(GetUniformLocation,GETUNIFORMLOCATION) \
 X(Uniform1i,UNIFORM1I) X(Uniform3f,UNIFORM3F) X(ActiveTexture,ACTIVETEXTURE) X(DeleteShader,DELETESHADER)
#define DECL(name,type) PFNGL##type##PROC gl##name;
GL_PROCS(DECL)
GLuint program,post,font,shadowTex,colorTex,depthTex;
wstring assets;
string readAsset(string file){
    wstring path=assets+wstring(file.begin(),file.end());
    FILE* f=_wfopen(path.c_str(),L"rb");
    if(!f) throw runtime_error(file);
    fseek(f,0,SEEK_END);
    string data(ftell(f),0);
    rewind(f);
    auto n=fread(data.data(),1,data.size(),f);
    fclose(f);
    if(n!=data.size()) throw runtime_error(file);
    return data;
}
GLuint shader(GLenum type,const char* file){
    string text=readAsset(file);
    if(text.empty()) throw runtime_error(file);
    const char* src=text.c_str();
    GLuint id=glCreateShader(type);
    glShaderSource(id,1,&src,nullptr);
    glCompileShader(id);
    GLint ok;
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char log[2048]={}; glGetShaderInfoLog(id,sizeof log,nullptr,log);
        throw runtime_error(string(file)+log);
    }
    return id;
}
void initialize(){
#define LOAD(name,type) gl##name=(PFNGL##type##PROC)glfwGetProcAddress("gl" #name); if(!gl##name) throw runtime_error(#name);
    GL_PROCS(LOAD)
}
GLuint linkShaders(string name){
    GLuint program=glCreateProgram();
    for(auto s:{shader(GL_VERTEX_SHADER,(name+".vert").c_str()),shader(GL_FRAGMENT_SHADER,(name+".frag").c_str())}){
        glAttachShader(program,s); glDeleteShader(s);
    }
    glLinkProgram(program);
    GLint ok; glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok){
        char log[2048]={}; glGetProgramInfoLog(program,sizeof log,nullptr,log);
        throw runtime_error(log);
    }
    return program;
}
