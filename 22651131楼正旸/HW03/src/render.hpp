#pragma once
#ifdef _WIN32
#include <GL/glew.h>
#endif
#include <GLFW/glfw3.h>
#include "model.hpp"
#include <string>

// 默认从源码目录读取，也允许在可执行文件旁打包资源。
inline std::filesystem::path resourceRoot=RESOURCE_DIR;

struct Options {
    bool key=true,rim=true,lamps=true,shadow=true,wire=false,ui=true;
};
struct Program {
    GLuint id=0;
    explicit Program(const std::string& name);
    Program(const Program&)=delete;
    Program& operator=(const Program&)=delete;
    ~Program() { glDeleteProgram(id); }
    void use() const { glUseProgram(id); }
    GLint at(const char* k) const { return glGetUniformLocation(id,k); }
    void set(const char* k,Vec v) const { glUniform3f(at(k),v.x,v.y,v.z); }
    void set(const char* k,const Matrix& m) const { glUniformMatrix4fv(at(k),1,GL_FALSE,m.m); }
    void set(const char* k,bool b) const { glUniform1i(at(k),b); }
};
#ifdef __APPLE__
struct Overlay {
    Program label{"label"};
    GLuint texture=0;
    std::string cached;
    Overlay() { glGenTextures(1,&texture); }
    ~Overlay() { glDeleteTextures(1,&texture); }
    void draw(int w,int h,const Options&,bool fly,bool custom,int triangles);
};
#endif
struct Renderer {
    Program surface{"model"}, sky{"sky"}, depth{"depth"};
    GLuint vao=0, buffer=0, fbo=0, shadow=0;
    Matrix lightVP;
    int count=0;
    bool custom;
#ifdef __APPLE__
    Overlay overlay;
#endif
    Renderer(const Model&,bool external);
    ~Renderer();
    void draw(GLFWwindow*,const Camera&,const Options&);
};
