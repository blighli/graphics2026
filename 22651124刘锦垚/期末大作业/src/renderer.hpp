#pragma once
#include "gl_api.hpp"
#include "ui.hpp"

struct Frame {
    unsigned fbo=0,depth=0,color=0;
    int width=0,height=0;
    void init(int w,int h,bool shadow);
    void bind() const;
    ~Frame();
};
class Renderer {
    unsigned world=0,depth=0,sky=0,water=0,steam=0,overlay=0;
    unsigned vao=0,vbo=0,signTex=0,uiTex=0;
    std::vector<Instance> actors;
    Mat4 sunlight;
    Vec3 sun;
    Frame shadow,lake;
    bool showUI=false;
    void drawGeometry(const Scene&,unsigned program,const Mat4& vp);
    void landscape(const Scene&,const Dispatch&,const View&,float aspect,
                   const Mat4& vp,bool mirror);
    void particles(const Dispatch&,const View&,const Mat4&);
public:
    int triangles=0;
    Renderer(const fs::path& shaderDir,Scene&,UI&);
    ~Renderer();
    Renderer(const Renderer&)=delete;
    Renderer& operator=(const Renderer&)=delete;
    void render(const Scene&,const Dispatch&,const View&,int width,int height,
                UI&,bool muted,bool repaint=true,bool hideUI=false);
};
void captureBMP(const fs::path&,int width,int height);
