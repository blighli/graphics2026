#include "renderer.hpp"
#include <cstdint>
#include <fstream>
#include <stdexcept>

namespace {
using namespace gl;
GLuint compile(GLenum type, const fs::path& file) {
    auto source = readText(file);
    const char* text = source.c_str();
    GLuint id = CreateShader(type);
    ShaderSource(id, 1, &text, nullptr);
    CompileShader(id);
    GLint ok = 0;
    GetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char msg[4096]{};
        GetShaderInfoLog(id, sizeof(msg), nullptr, msg);
        DeleteShader(id);
        throw std::runtime_error(file.u8string() + "\n" + msg);
    }
    return id;
}

GLuint program(const fs::path& folder, const char* vert,const char* frag) {
    GLuint vs = compile(GL_VERTEX_SHADER, folder/vert);
    GLuint fs = compile(GL_FRAGMENT_SHADER, folder/frag);
    GLuint id = CreateProgram();
    AttachShader(id, vs);
    AttachShader(id, fs);
    LinkProgram(id);
    DeleteShader(vs);
    DeleteShader(fs);
    GLint ok = 0;
    GetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char msg[4096]{};
        GetProgramInfoLog(id, sizeof(msg), nullptr, msg);
        DeleteProgram(id);
        throw std::runtime_error(std::string("Link: ") + msg);
    }
    return id;
}

void matrix(GLint loc, const Mat4& m) { UniformMatrix4fv(loc, 1, GL_FALSE, m.m); }
void vector3(GLint loc, Vec3 v) { Uniform3f(loc, v.x, v.y, v.z); }

constexpr GLenum bgra=0x80e1, color0=0x8ce0;
void texture(int slot,unsigned tex) {
    ActiveTexture(GL_TEXTURE0+slot); glBindTexture(GL_TEXTURE_2D,tex);
}
void allocate(unsigned& t,int w,int h,bool depth=false,const unsigned char* bytes=nullptr) {
    glGenTextures(1,&t); texture(0,t);
    glTexImage2D(GL_TEXTURE_2D,0,depth?GL_DEPTH_COMPONENT24:GL_RGBA8,w,h,0,
                 depth?GL_DEPTH_COMPONENT:bgra,depth?GL_FLOAT:GL_UNSIGNED_BYTE,bytes);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}
struct Frustum {
    struct Plane {Vec3 n;float d;};
    Plane planes[6];
    explicit Frustum(const Mat4& vp) {
        for(int k=0;k<6;k++) {
            auto at=[&](int i){return vp.m[4*i+3]+((k%2)?1.f:-1.f)*vp.m[4*i+k/2];};
            Vec3 n{at(0),at(1),at(2)};
            planes[k]={unit(n),at(3)/length(n)};
        }
    }
    bool visible(const Bounds& b) const {
        for(auto& p:planes) if(dot(p.n,b.center)+p.d < -b.radius) return false;
        return true;
    }
};
} // namespace
using namespace gl;

void Frame::init(int w,int h,bool shadow) {
    width=w;height=h;
    allocate(depth,w,h,true);
    if(shadow) {
        glTexParameteri(GL_TEXTURE_2D,0x884C,0x884E); // 比较深度纹理
        glTexParameteri(GL_TEXTURE_2D,0x884D,GL_LEQUAL);
    } else allocate(color,w,h);
    GenFramebuffers(1,&fbo);
    BindFramebuffer(GL_FRAMEBUFFER,fbo);
    FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth,0);
    if(shadow) {glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);}
    else FramebufferTexture2D(GL_FRAMEBUFFER,color0,GL_TEXTURE_2D,color,0);
    if(CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Off-screen framebuffer incomplete");
    BindFramebuffer(GL_FRAMEBUFFER,0);
    texture(0,0);
}
void Frame::bind() const {
    BindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,width,height);
    glClear(GL_DEPTH_BUFFER_BIT);
}
Frame::~Frame() {
    glDeleteTextures(1,&depth);glDeleteTextures(1,&color);DeleteFramebuffers(1,&fbo);
}

Renderer::Renderer(const fs::path& dir,Scene& scene,UI& ui) {
    world=program(dir,"world.vert","world.frag");
    depth=program(dir,"depth.vert","depth.frag");
    sky=program(dir,"fullscreen.vert","sky.frag");
    water=program(dir,"water.vert","water.frag");
    steam=program(dir,"steam.vert","steam.frag");
    overlay=program(dir,"fullscreen.vert","ui.frag");
    GenVertexArrays(1,&vao); GenBuffers(1,&vbo); BindVertexArray(vao);
    BindBuffer(GL_ARRAY_BUFFER,vbo);
    triangles=int(scene.data.size()/3);
    BufferData(GL_ARRAY_BUFFER,std::ptrdiff_t(scene.data.size()*sizeof(Point)),scene.data.data(),GL_STATIC_DRAW);
    std::vector<Point>().swap(scene.data);
    for(int i=0;i<4;i++) EnableVertexAttribArray(i);
    VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Point),nullptr);
    VertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Point),reinterpret_cast<void*>(offsetof(Point,n)));
    VertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(Point),reinterpret_cast<void*>(offsetof(Point,color)));
    VertexAttribPointer(3,2,GL_FLOAT,GL_FALSE,sizeof(Point),reinterpret_cast<void*>(offsetof(Point,u)));
    shadow.init(2048,2048,true);
    lake.init(768,432,false);
    auto signs=ui.signs();
    allocate(signTex,512,1024,false,signs.data());
    allocate(uiTex,UI::width,UI::height);
    glEnable(GL_DEPTH_TEST);glEnable(GL_MULTISAMPLE);
}
Renderer::~Renderer() {
    DeleteBuffers(1,&vbo);DeleteVertexArrays(1,&vao);
    glDeleteTextures(1,&signTex);glDeleteTextures(1,&uiTex);
    for(unsigned prog:{world,depth,sky,water,steam,overlay}) DeleteProgram(prog);
}

void Renderer::drawGeometry(const Scene& scene,unsigned p,const Mat4& vp) {
    Frustum fr(vp);
    matrix(GetUniformLocation(p,"vp"),vp);
    int m=GetUniformLocation(p,"model");
    matrix(m,{});
    for(auto& s:scene.chunks) if(fr.visible(s.bounds)) glDrawArrays(GL_TRIANGLES,s.start,s.count);
    for(auto& actor:actors) {
        auto& s=actor.shape;
        if(!fr.visible({actor.pose.point(s.bounds.center),s.bounds.radius})) continue;
        matrix(m,actor.pose); glDrawArrays(GL_TRIANGLES,s.start,s.count);
    }
}

void Renderer::landscape(const Scene& scene,const Dispatch& g,const View& v,float aspect,
                         const Mat4& vp,bool mirror) {
    Vec3 f=unit(v.aim-v.eye),r=unit(cross(f,Y)),u=cross(r,f);
    float tangent=std::tan(radians(v.fov)*.5f);
    Vec3 eye=v.eye;
    if(mirror) {f.y*=-1;u.y*=-1;r.y*=-1;eye.y=2*sea-eye.y;}
    glDisable(GL_DEPTH_TEST);
    UseProgram(sky);
    vector3(GetUniformLocation(sky,"right"),r*tangent*aspect);
    vector3(GetUniformLocation(sky,"up"),u*tangent);
    vector3(GetUniformLocation(sky,"forward"),f);
    vector3(GetUniformLocation(sky,"sun"),sun);
    Uniform1f(GetUniformLocation(sky,"night"),g.night);
    Uniform1f(GetUniformLocation(sky,"time"),float(g.clock));
    glDrawArrays(GL_TRIANGLES,0,3);
    glEnable(GL_DEPTH_TEST);
    UseProgram(world);
    auto loc=[&](const char* name){return GetUniformLocation(world,name);};
    matrix(loc("lightVP"),sunlight); vector3(loc("sun"),sun); vector3(loc("eye"),eye);
    Uniform1i(loc("mirror"),mirror);
    Uniform1f(loc("night"),g.night);
    Mat4 train=locomotive(g),car=carriage(g);
    vector3(loc("head"),train.point({-4.40f,3.975f,0}));
    vector3(loc("heading"),dir(train,-X));
    vector3(loc("coach"),car.point({})); vector3(loc("coachDir"),dir(car,-X));
    texture(0,shadow.depth); texture(1,signTex);
    Uniform1i(loc("depthMap"),0); Uniform1i(loc("signs"),1);
    drawGeometry(scene,world,vp);
}

void Renderer::particles(const Dispatch& g,const View& v,const Mat4& vp) {
    UseProgram(steam);
    auto loc=[&](const char* name){return GetUniformLocation(steam,name);};
    Vec3 f=unit(v.aim-v.eye),r=unit(cross(f,Y));
    matrix(loc("vp"),vp);
    vector3(loc("right"),r);vector3(loc("up"),cross(r,f));
    Uniform1f(loc("night"),g.night);
    glEnable(GL_BLEND);glDepthMask(GL_FALSE);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    int center=loc("center"),radius=loc("radius"),opacity=loc("opacity"),phase=loc("phase"),style=loc("style");
    float t=float(g.clock);
    auto puff=[&](Vec3 p,float size,float alpha,float seed,int kind) {
        vector3(center,p);Uniform1f(radius,size); Uniform1f(opacity,alpha);
        Uniform1f(phase,seed);Uniform1i(style,kind);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);
    };
    // 固定发射间隔，按列车先前的里程定位烟柱，过弯时蒸汽留在原来的位置。
    float period=.092f,frac=std::fmod(t,period);
    auto locPose=g.rail.at(g.s,g.branch);
    float fromRear=dot(unit(locPose.pos-v.eye),locPose.forward);
    float clearView=1-.845f*smooth(.45f,.85f,fromRear);
    for(int i=28;i>=0;i--) {
        float a=i*period+frac;
        float id=std::floor(t/period)-i;
        auto pose=g.rail.at(g.past(a),g.branch);
        Vec3 p=pose.pos+pose.forward*3.36f+Y*(4.62f+3.8f*a-.49f*a*a);
        p+=Vec3{1.61f+.47f*std::sin(id*1.27f),.16f*std::sin(id),.63f*std::cos(id*.68f)}*a;
        float alpha=(.695f+.23f*(g.speed/16))*(1-smooth(.12f,2.67f,a));
        puff(p,.416f+a*1.283f,alpha*clearView*smooth(.78f,3.1f,length(p-v.eye)),id*.17f+a*.39f,0);
    }
    if(g.whistle>.01f) {
        for(int side:{1,-1}) for(int i=0;i<10;i++) {
            float a=i*.051f+std::fmod(t,.051f);
            auto p=g.rail.at(g.past(a),g.branch);
            puff(p.pos+p.forward*2.84f+p.left()*(side*(1.04f+2.19f*a))+Y*(.95f+a*1.69f),
                 .31f+1.48f*a,(1-a*1.91f)*smooth(0,.3f,g.whistle),a*.8f+t,0);
        }
    }
    glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    float night=smooth(.18f,.95f,g.night);
    auto light=[&](Vec3 p,float size,float power,int kind=1) {
        puff(p+unit(v.eye-p)*.23f,size,power,0,kind);
    };
    Mat4 train=locomotive(g);
    Vec3 head=train.point({-4.681f,3.975f,0});
    if(dot(v.eye-head,dir(train,-X))>0) light(head,.64f+night*1.26f,.57f+night*.31f);
    for(int k=0;k<2;k++) {
        Vec3 p=g.rail.at(Rail::fork+16,k).pos+Z*(k==0?3.12f:-3.12f);
        light(p-X*.412f+Y*(g.branch==k?4.47f:3.79f),1.f,.86f,g.branch==k?2:3);
    }
    if(night>.004f) {
        for(auto& a:stations) for(float dx:{-18.14f,18.14f}) light({a.x+dx,4.751f,a.z+a.side*3.08f},2.44f,.71f*night);
        light({28,12.7f,-19.53f},3.55f,night);
    }
    glDisable(GL_BLEND);glDepthMask(GL_TRUE);
}

void Renderer::render(const Scene& scene,const Dispatch& g,const View& v,int w,int h,
                      UI& ui,bool muted,bool repaint,bool hideUI) {
    if(w<=0 || h<=0) return;
    float aspect=float(w)/h;
    Mat4 vp=perspective(radians(v.fov),aspect,.14f,765.f)*lookAt(v.eye,v.aim);
    actors=scene.instances(g);
    BindVertexArray(vao);
    float sunset=1-std::abs(g.night*2-1);
    sun=unit({-.644f,.953f-.715f*sunset,.62f});
    Vec3 center=g.rail.at(g.s,g.branch).pos;
    sunlight=ortho(48,1,213)*lookAt(center+sun*107,center);
    texture(0,0);
    shadow.bind();
    glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.6f,2.3f);
    UseProgram(depth);drawGeometry(scene,depth,sunlight);
    glDisable(GL_POLYGON_OFFSET_FILL);
    // 湖面镜像视图与主视图共用一张光源深度图。
    lake.bind();
    Mat4 mirror=basis({0,2*sea,0},X,-Y,Z);
    landscape(scene,g,v,aspect,vp*mirror,true);
    BindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,w,h);
    glClear(GL_DEPTH_BUFFER_BIT);
    landscape(scene,g,v,aspect,vp,false);
    UseProgram(water);
    texture(0,lake.color);
    matrix(GetUniformLocation(water,"vp"),vp);
    vector3(GetUniformLocation(water,"eye"),v.eye);
    vector3(GetUniformLocation(water,"sun"),sun);
    Uniform1f(GetUniformLocation(water,"time"),float(g.clock));
    Uniform1f(GetUniformLocation(water,"night"),g.night);
    Uniform2f(GetUniformLocation(water,"resolution"),float(w),float(h));
    Uniform1i(GetUniformLocation(water,"reflection"),0);
    glDrawArrays(GL_TRIANGLES,0,3);
    particles(g,v,vp);
    if(hideUI) return;
    texture(0,uiTex);
    if(repaint) {
        showUI=ui.paint(g,muted);
        if(showUI) glTexSubImage2D(GL_TEXTURE_2D,0,0,0,UI::width,UI::height,bgra,GL_UNSIGNED_BYTE,ui.rgba.data());
    }
    if(showUI) {
        glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        UseProgram(overlay);glDrawArrays(GL_TRIANGLES,0,3);
        glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
    }
}

// 直接保存后缓冲。BMP 的正高度和 OpenGL 一样从底行开始，行尾对齐至 4 字节。
void captureBMP(const fs::path& path, int w, int h) {
    int stride = (3*w+3)&~3;
    std::vector<unsigned char> pixels(size_t(stride)*h);
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    for (int y=0; y<h; ++y)
        for (int x=0; x<w; ++x)
            std::swap(pixels[y*stride+x*3], pixels[y*stride+x*3+2]);
    std::ofstream file(path, std::ios::binary);
    auto le = [&](uint32_t v, int bytes=4) {
        for (int i=0; i<bytes; ++i) file.put(char(v>>(8*i)));
    };
    file << "BM";
    le(uint32_t(pixels.size()+54)); le(0); le(54); le(40); le(w); le(h);
    le(1,2); le(24,2); le(0); le(uint32_t(pixels.size()));
    le(2835); le(2835); le(0); le(0);
    file.write(reinterpret_cast<const char*>(pixels.data()), std::streamsize(pixels.size()));
    if (!file) throw std::runtime_error("Cannot write " + path.u8string());
}
