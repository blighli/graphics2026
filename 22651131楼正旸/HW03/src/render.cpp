#include "render.hpp"
#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <sstream>

namespace {
GLuint compile(const std::string& file,GLenum type) {
    std::ifstream in(resourceRoot/"shaders"/file);
    if(!in) throw std::runtime_error("无法打开着色器 "+file);
    std::ostringstream text;
    text<<in.rdbuf();
    auto body=text.str();
    const char* src=body.c_str();
    GLuint id=glCreateShader(type);
    glShaderSource(id,1,&src,nullptr);
    glCompileShader(id);
    GLint ok=0;
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok) {
        char log[2048]{};
        glGetShaderInfoLog(id,sizeof(log),nullptr,log);
        glDeleteShader(id);
        throw std::runtime_error(file+"\n"+log);
    }
    return id;
}
constexpr int resolution=2048;
const Vec key=unit({-.73f,1,.52f});
}
Program::Program(const std::string& name) {
    id=glCreateProgram();
    for(auto stage:{GL_VERTEX_SHADER,GL_FRAGMENT_SHADER}) {
        GLuint shader=compile(name+(stage==GL_VERTEX_SHADER?".vert":".frag"),stage);
        glAttachShader(id,shader);
        glDeleteShader(shader);
    }
    glLinkProgram(id);
    GLint ok=0;
    glGetProgramiv(id,GL_LINK_STATUS,&ok);
    if(!ok) {
        char log[2048]{};
        glGetProgramInfoLog(id,sizeof(log),nullptr,log);
        glDeleteProgram(id);
        throw std::runtime_error(name+"\n"+log);
    }
}

Renderer::Renderer(const Model& mesh,bool external):count(int(mesh.triangles.size())),custom(external) {
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    glGenBuffers(1,&buffer);
    glBindBuffer(GL_ARRAY_BUFFER,buffer);
    glBufferData(GL_ARRAY_BUFFER,sizeof(Vertex)*count,mesh.triangles.data(),GL_STATIC_DRAW);
    auto attribute=[](GLuint i,int n,size_t offset) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,n,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offset));
    };
    attribute(0,3,offsetof(Vertex,position));
    attribute(1,3,offsetof(Vertex,normal));
    const size_t mat=offsetof(Vertex,material);
    attribute(2,3,mat+offsetof(Material,kd));
    attribute(3,3,mat+offsetof(Material,specular));
    attribute(4,3,mat+offsetof(Material,emission));
    attribute(5,1,mat+offsetof(Material,power));

    // 以包围球直径设定平行光的正交视锥，覆盖完整模型。
    float r=mesh.radius*1.03f;
    Matrix ortho{{1/r,0,0,0, 0,1/r,0,0, 0,0,-1/r,0, 0,0,-2,1}};
    lightVP=ortho*look(mesh.center+key*(2*r),key*(-1));
    glGenTextures(1,&shadow);
    glBindTexture(GL_TEXTURE_2D,shadow);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,resolution,resolution,0,GL_DEPTH_COMPONENT,GL_FLOAT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
    glGenFramebuffers(1,&fbo);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,shadow,0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("无法创建阴影缓冲区");

    // 模型和主光均静止，移动相机不会改变这张深度图。
    glViewport(0,0,resolution,resolution);
    glEnable(GL_DEPTH_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);
    depth.use();
    depth.set("lightVP",lightVP);
    glDrawArrays(GL_TRIANGLES,0,count);
    glBindFramebuffer(GL_FRAMEBUFFER,0);

    surface.use();
    surface.set("lightVP",lightVP);
    surface.set("keyDir",key);
    glUniform1i(surface.at("depthMap"),0);
    glUniform1f(surface.at("scale"),custom?r/8:1);
    Vec lights[]={{-1.68f,1.73f,4.48f},{1.68f,1.73f,4.48f},{-3.92f,1.73f,1.94f},
                  {3.92f,1.73f,1.94f},{2.9f,1.73f,-4.3f},{-2.9f,1.73f,-4.3f},{0,1.92f,1.1f}};
    for(int i=0;i<7;i++) {
        Vec pos=custom ? mesh.center+lights[i]*(r/4) : lights[i];
        surface.set(("lamps["+std::to_string(i)+"]").c_str(),pos);
    }
}
Renderer::~Renderer() {
    glDeleteBuffers(1,&buffer);
    glDeleteVertexArrays(1,&vao);
    glDeleteTextures(1,&shadow);
    glDeleteFramebuffers(1,&fbo);
}
void Renderer::draw(GLFWwindow* win,const Camera& camera,const Options& options) {
    int w,h;
    glfwGetFramebufferSize(win,&w,&h);
    if(!w || !h) return;
    const float aspect=float(w)/h, t=Camera::tangent(aspect);
    glBindVertexArray(vao);
    glViewport(0,0,w,h);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    sky.use();
    sky.set("forwardDir",camera.forward());
    sky.set("rightDir",camera.right());
    sky.set("upDir",camera.up());
    glUniform2f(sky.at("halfSize"),aspect*t,t);
    glDrawArrays(GL_TRIANGLES,0,3);
    glEnable(GL_DEPTH_TEST);
    glBindTexture(GL_TEXTURE_2D,shadow);
    surface.use();
    surface.set("viewProjection",camera.vp(aspect));
    surface.set("eye",camera.eye);
    surface.set("keyOn",options.key);
    surface.set("rimOn",options.rim);
    surface.set("lampsOn",options.lamps);
    surface.set("useShadow",options.shadow);
    // 线框模式先绘制带深度偏移的实心表面，挡住背后的线。
    glUniform1i(surface.at("style"),options.wire?1:0);
    if(options.wire) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.2f,1);
        glDrawArrays(GL_TRIANGLES,0,count);
        glDisable(GL_POLYGON_OFFSET_FILL);
        glUniform1i(surface.at("style"),2);
        glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
    }
    glDrawArrays(GL_TRIANGLES,0,count);
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
#ifdef __APPLE__
    if(options.ui) {
        glfwGetWindowSize(win,&w,&h);
        if(w && h) overlay.draw(w,h,options,camera.fly,custom,count/3);
    }
#endif
}
