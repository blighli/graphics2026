#include "ui.hpp"
#include "gallery.hpp"
#include "exhibit.hpp"
#include "lighting.hpp"
#include "light_test.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <iterator>
#ifdef __APPLE__
#include <mach/mach.h>
#endif
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
const fs::path root=fs::u8path(RESOURCE_ROOT);
const fs::path captures=fs::u8path(TEST_ROOT);
Lighting lighting;
struct InspectionState {
    bool clean=false,help=false,drag=false,consume=false;
    glm::vec2 grab{0};
    bool expanded=true;
    float info=1;
    int button=-1,hover=0,pressed=0;
    double clickUntil=0,lightUntil=0;
    void release(){ drag=consume=false; button=-1; hover=0; }
    void click(int id){ pressed=id; clickUntil=glfwGetTime()+.18; }
    void toggleInfo(){ expanded=!expanded; click(2); }
    float reveal() const { return glm::smoothstep(0.f,1.f,info); }
    void browse(){ if(!clean) expanded=false; }
} panel;

struct Camera {
    float yaw = 0, pitch = 0.17f, zoom = 1;
    float scale = 1;
    bool scroll = false;
    glm::vec2 paper{1};
    float paperZ=0,halfHeight=0;
    float fov(float aspect) const {
        if(!scroll) return 2*halfFov;
        // 取景同时容纳两端轴头和装裱高度，放大只改变焦距。
        return 2*std::atan(std::max(1.065f/aspect,halfHeight*1.16f)/(2.25f*zoom));
    }
    double x = 0, y = 0;
    glm::vec3 target{0};
    static constexpr float halfFov = 0.314159265f;
    float distance(float aspect) const {
        float angle = std::atan(std::tan(halfFov)*std::min(aspect, 1.f));
        // 画卷按水平视场取景，保留两端轴头。光学变焦不会越过画面。
        if (scroll) return 2.25f;
        return 1.14f/std::sin(angle)/scale/zoom;
    }
    glm::mat4 rotation() const {
        auto rx = glm::rotate(glm::mat4(1), pitch, {1,0,0});
        return glm::rotate(rx, yaw, {0,1,0});
    }
    bool front(float angle) const {
        return std::abs(pitch)<.0001f && std::abs(std::remainder(yaw+angle,glm::radians(360.f)))<.0001f;
    }
    ScrollMap map(bool full,float aspect) const {
        return {full,paper,distance(aspect)+target.z-paperZ,fov(aspect),aspect};
    }
    void pan(GLFWwindow* w, float dx, float dy) {
        int width, height, fw, fh;
        glfwGetWindowSize(w, &width, &height);
        glfwGetFramebufferSize(w, &fw, &fh);
        if (width<=0 || height<=0 || fw<=0 || fh<=0) return;
        // 光标使用逻辑点，按焦平面实际跨度换算，再转回世界坐标。
        Layout layout(fw,fh,scroll,panel.clean,panel.reveal());
        float aspect=layout.aspect;
        float span=2*(distance(aspect)-(scroll?paperZ:0))*std::tan(fov(aspect)/2);
        dx*=float(fw)/layout.vw;
        dy*=float(fh)/layout.vh;
        target += glm::transpose(glm::mat3(rotation())) *
                  glm::vec3(-dx*span*aspect/width, dy*span/height, 0);
    }
} camera;

void check(const fs::path& path, size_t triangles, size_t parts, int maps) {
    auto model = loadModel(root / "assets/models" / path);
    size_t count = 0;
    int loaded = 0;
    for (auto& [key,m] : model.parts) {
        count += m.vertices.size()/3;
        if (m.vertices.empty()) throw std::runtime_error("空材质 "+key);
        if (key.find("Silk")==0 && m.texture.filename() != "silk"+key.substr(4)+".jpg")
            throw std::runtime_error("分段绑定错误 "+key);
        if (!m.texture.empty()) {
            Image image(m.texture);
            std::cout << key << " " << m.texture.filename() << " " << image.width << "x" << image.height << " OK\n";
            ++loaded;
        }
    }
    if (count!=triangles || model.parts.size()!=parts || loaded!=maps)
        throw std::runtime_error("模型回归失败 "+path.u8string());
}

GLuint shader(GLenum type, const char* name) {
    std::ifstream file(root / "shaders" / name);
    if (!file) throw std::runtime_error(std::string("找不到着色器 ") + name);
    std::string source((std::istreambuf_iterator<char>(file)), {});
    auto code = source.c_str();
    GLuint id = glCreateShader(type);
    glShaderSource(id, 1, &code, nullptr);
    glCompileShader(id);
    GLint ok;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048]{};
        glGetShaderInfoLog(id, sizeof log, nullptr, log);
        glDeleteShader(id);
        throw std::runtime_error(std::string(name) + " " + log);
    }
    return id;
}

// 程序所有权集中在 display 作用域，Hall 和 MuseumUI 只借用句柄。
struct Program {
    GLuint id=glCreateProgram();
    Program(const Program&)=delete;
    Program& operator=(const Program&)=delete;
    Program(const char* vert,const char* frag) {
        try {
            auto attach=[&](GLenum type,const char* path){
                auto part=shader(type,path);
                glAttachShader(id,part);
                glDeleteShader(part);
            };
            attach(GL_VERTEX_SHADER,vert);
            attach(GL_FRAGMENT_SHADER,frag);
            glLinkProgram(id);
            GLint ok=0;
            glGetProgramiv(id,GL_LINK_STATUS,&ok);
            if(!ok) {
                char log[2048]{};
                glGetProgramInfoLog(id,sizeof log,nullptr,log);
                throw std::runtime_error(std::string(vert)+" / "+frag+" 链接失败 "+log);
            }
        } catch(...) { glDeleteProgram(id); throw; }
    }
    ~Program(){ glDeleteProgram(id); }
};

struct SampleQuery {
    GLuint id=0;
    explicit SampleQuery(bool enabled){ if(enabled) glGenQueries(1,&id); }
    SampleQuery(const SampleQuery&)=delete;
    SampleQuery& operator=(const SampleQuery&)=delete;
    ~SampleQuery(){ if(id) glDeleteQueries(1,&id); }
};

Gallery& galleryOf(GLFWwindow* w) {
    return *static_cast<Gallery*>(glfwGetWindowUserPointer(w));
}

void selectExhibit(GLFWwindow* w, int delta) {
    auto& gallery = galleryOf(w);
    panel.release();
    panel.lightUntil=0;
    gallery.step(delta);
    auto& exhibit = gallery.current();
    camera = {};
    camera.yaw = exhibit.yaw;
    camera.pitch = exhibit.pitch;
    camera.scale = exhibit.scale;
    camera.scroll = exhibit.id == 2;
    if(camera.scroll) {
        camera.paper=glm::vec2(exhibit.silkMax-exhibit.silkMin);
        camera.paperZ=(exhibit.silkMin.z+exhibit.silkMax.z)*.5f;
        camera.halfHeight=(exhibit.high.y-exhibit.low.y)*exhibit.transform[1][1]*.5f;
    }
    glfwGetCursorPos(w, &camera.x, &camera.y);
    glfwSetWindowTitle(w, gallery.title().c_str());
}

enum class Mode { Gallery, Inspection };
Mode mode=Mode::Gallery;
WalkCamera walk;
Interaction interaction;
bool showHelp=false,released=false,resuming=false;
double resumedAt=0;
int hovered() {
    auto forward=-glm::vec3(glm::transpose(walk.view())[2]);
    return interaction.detect(walk.position,forward);
}
bool shadowsEnabled=true;
bool resetTime=false;

void entrance(GLFWwindow* w) {
    int width,height;
    glfwGetFramebufferSize(w,&width,&height);
    walk.resetEntrance(height>0?float(width)/height:1.6f,interaction);
}

void switchMode(GLFWwindow* window,Mode next,bool capture=true) {
    panel.release();
    panel.help=false;
    if(next==Mode::Gallery) panel.clean=false;
    showHelp=resuming=false;
    panel.lightUntil=panel.clickUntil=0;
    mode=next;
    resetTime=true;
    bool room=mode==Mode::Gallery;
    walk.capture(window,room && capture && !released);
    glfwGetCursorPos(window,&camera.x,&camera.y);
    glfwSetWindowTitle(window,room ? "观物 · 三维数字博物馆" : galleryOf(window).title().c_str());
}

struct Pointer {
    Layout layout;
    glm::vec2 pos;
};
Pointer pointer(GLFWwindow* w,double x,double y) {
    int ww,wh,fw,fh;
    glfwGetWindowSize(w,&ww,&wh); glfwGetFramebufferSize(w,&fw,&fh);
    Layout l(std::max(fw,1),std::max(fh,1),camera.scroll,panel.clean,panel.reveal());
    return {l,l.cursor(x,y,ww,wh)};
}

void navigate(GLFWwindow* w,const Layout& l,glm::vec2 point,bool press) {
    auto& gallery=galleryOf(w);
    if(!camera.front(gallery.angle) || gallery.running()) return;
    auto m=camera.map(gallery.complete,l.aspect);
    auto frame=m.window(camera.target);
    if(press) {
        panel.browse();
        panel.drag=true;
        panel.grab=frame.contains(point) ? point-m.center(camera.target) : glm::vec2(0);
    }
    auto dest=point-panel.grab;
    // 局部模型越过画芯边界时切换到完整几何，并换算等比例焦距。
    float reach=std::min(1.f,m.span.x/m.size.x)*m.fraction*.5f;
    if(!gallery.complete && (std::abs(dest.x-.5f)+reach>m.fraction*.5f+.00001f ||
        std::abs(point.x-.5f)>m.fraction*.5f)) {
        auto grab=panel.grab;
        try {gallery.toggleScroll();}
        catch(const std::exception& e){std::cerr<<e.what()<<'\n'; panel.release();return;}
        selectExhibit(w,0);
        panel.grab=grab; panel.drag=panel.consume=true; panel.button=GLFW_MOUSE_BUTTON_LEFT;
        camera.zoom=m.matchingZoom(camera.map(true,l.aspect));
        m=camera.map(true,l.aspect);
    } else if(press && gallery.complete && frame.w>=.9999f) {
        // 全幅时没有可平移余量，点击进入约五分之一幅宽的细看尺度。
        camera.zoom=std::clamp(5.f*m.span.x/m.size.x*camera.zoom,1.f,48.f);
        panel.grab={0,0}; dest=point;
        m=camera.map(true,l.aspect);
    }
    camera.target=glm::vec3(m.target(dest),0);
}
void pressUI(GLFWwindow* w,const Pointer& p) {
    if(panel.help) {panel.consume=true;return;}
    if(panel.clean) return;
    if(camera.scroll && p.layout.button.contains(p.pos)) {
        panel.toggleInfo(); panel.consume=true;
    } else if(int delta=p.layout.arrow(p.pos)) {
        panel.click(delta);
        selectExhibit(w,delta); panel.consume=true;
    } else if(camera.scroll && p.layout.bar.contains(p.pos)) {
        panel.consume=true;
        navigate(w,p.layout,p.layout.bar.at(p.pos),true);
    }
}

void registerInput(GLFWwindow* window) {
    glfwSetWindowFocusCallback(window,[](GLFWwindow* w,int focused) {
        resetTime=true;
        if (!focused) {
            if(mode==Mode::Gallery) released=true;
            walk.capture(w,false); panel.release();
        }
        glfwGetCursorPos(w,&camera.x,&camera.y);
    });
    glfwSetCursorEnterCallback(window,[](GLFWwindow*,int entered){
        if(!entered) panel.release();
        walk.first=true;
    });
    glfwSetMouseButtonCallback(window,[](GLFWwindow* w,int button,int action,int) {
        if(showHelp || panel.help) return;
        if(mode==Mode::Gallery) {
            if(button==GLFW_MOUSE_BUTTON_LEFT && action==GLFW_PRESS && !walk.captured) {
                walk.capture(w,true);
                if(walk.captured) {
                    released=false; resuming=true; resumedAt=glfwGetTime();
                    resetTime=true;
                }
            }
            return;
        }
        if(action==GLFW_RELEASE) {
            if(panel.button==button) panel.release();
            return;
        }
        if(panel.button!=-1 || (button!=GLFW_MOUSE_BUTTON_LEFT && button!=GLFW_MOUSE_BUTTON_RIGHT)) return;
        glfwGetCursorPos(w,&camera.x,&camera.y);
        auto p=pointer(w,camera.x,camera.y);
        if(button==GLFW_MOUSE_BUTTON_LEFT) pressUI(w,p);
        else if(!panel.clean && (p.layout.arrow(p.pos) || (camera.scroll &&
                (p.layout.button.contains(p.pos) || p.layout.bar.contains(p.pos))))) panel.consume=true;
        panel.button=button;
    });
    glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
        if(showHelp || panel.help) return;
        if (mode==Mode::Gallery) { walk.mouse(x,y); return; }
        if(panel.button==-1 && !panel.clean) {
            auto p=pointer(w,x,y);
            panel.hover=camera.scroll && p.layout.button.contains(p.pos)?2:p.layout.arrow(p.pos);
        }
        if(panel.drag) {
            auto p=pointer(w,x,y);
            navigate(w,p.layout,p.layout.bar.at(p.pos),false);
        } else if(panel.consume || panel.help) {
            // 已由导航条或帮助界面处理，不传给模型。
        } else if (panel.button==(camera.scroll?GLFW_MOUSE_BUTTON_RIGHT:GLFW_MOUSE_BUTTON_LEFT)) {
            camera.yaw += float(x-camera.x)*0.008f;
            camera.pitch = std::clamp(camera.pitch + float(y-camera.y)*0.008f, -1.57f, 1.57f);
        } else if (panel.button!=-1) {
            if(camera.scroll) panel.browse();
            camera.pan(w, float(x-camera.x), float(y-camera.y));
        }
        camera.x = x;
        camera.y = y;
    });
    glfwSetScrollCallback(window, [](GLFWwindow*, double, double y) {
        if (mode==Mode::Gallery || panel.help || panel.consume) return;
        if(camera.scroll && y>0) panel.browse();
        camera.zoom = std::clamp(camera.zoom * float(std::exp(y*0.1)), 0.4f, camera.scroll ? 48.f : 2.5f);
    });
    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
        if (action != GLFW_PRESS) return;
        auto& help=mode==Mode::Gallery?showHelp:panel.help;
        if(key==GLFW_KEY_F1) {
            help=!help; panel.release(); walk.first=true; resetTime=true;
            return;
        }
        if(help) return;
        if(mode==Mode::Gallery && released && key!=GLFW_KEY_ESCAPE) return;
        if (key==GLFW_KEY_TAB || (mode==Mode::Inspection && key==GLFW_KEY_ESCAPE)) {
            switchMode(w,mode==Mode::Gallery ? Mode::Inspection : Mode::Gallery);
            return;
        }
        if (mode==Mode::Gallery) {
            if (key==GLFW_KEY_E) {
                int id=hovered();
                if (id) {
                    auto& exhibits=galleryOf(w);
                    if (id==2) exhibits.complete=false;
                    selectExhibit(w,id-exhibits.current().id);
                    switchMode(w,Mode::Inspection);
                }
                return;
            }
            if (key==GLFW_KEY_H) {
                shadowsEnabled=!shadowsEnabled;
                std::cout<<"展厅阴影 "<<(shadowsEnabled ? "开" : "关")<<std::endl;
            }
            if (key==GLFW_KEY_ESCAPE) {
                if (!released) { walk.capture(w,false); released=true; }
                else glfwSetWindowShouldClose(w,true);
            }
            if (key==GLFW_KEY_R) {
                entrance(w);
            }
            return;
        }
        if(key==GLFW_KEY_T && camera.scroll && !panel.clean) {
            panel.release(); panel.toggleInfo(); return;
        }
        if(key==GLFW_KEY_I) {
            panel.clean=!panel.clean;
            panel.help=false;
            panel.release();
            if(!camera.scroll) camera.target={0,0,0};
            return;
        }
        if(lighting.key(key) && !panel.clean) panel.lightUntil=glfwGetTime()+1.8;
        if (key == GLFW_KEY_R) {
            selectExhibit(w,0);
            if(camera.scroll && galleryOf(w).running()) galleryOf(w).pause();
        }
        if (key == GLFW_KEY_LEFT) selectExhibit(w, -1);
        if (key == GLFW_KEY_RIGHT) selectExhibit(w, 1);
        if (key == GLFW_KEY_F && galleryOf(w).current().id == 2) {
            try {
                galleryOf(w).toggleScroll();
                selectExhibit(w,0);
            } catch (const std::exception& e) { std::cerr << e.what() << '\n'; }
        }
        if (key == GLFW_KEY_A) galleryOf(w).toggle();
        if (key == GLFW_KEY_SPACE) galleryOf(w).pause();
    });
}

#include "render_test.inl"
#include "stage6_test.inl"
#include "verification.inl"

void display(GLFWwindow* window,const std::string& option) {
    const bool measure=option=="--lights",preview=option=="--gallery-test",benchmark=option=="--benchmark";
    const bool uiTest=option=="--ui-test",inspectTest=option=="--inspection-test",stage=option=="--stage6a";
    const bool once=option=="--smoke" || measure || inspectTest;
    Verification verify(option);
    double loadStart=glfwGetTime();
    GLint limit;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE,&limit);
    std::cout << "GL_MAX_TEXTURE_SIZE=" << limit << '\n';
    if(stage || verify.enabled() || (!once && !benchmark && !preview && !uiTest)) {
        glfwFocusWindow(window);
        for(int retry=0;retry<12 && !glfwGetWindowAttrib(window,GLFW_FOCUSED);retry++)
            glfwWaitEventsTimeout(.05);
        std::cout<<"GLFW focused="<<glfwGetWindowAttrib(window,GLFW_FOCUSED)<<std::endl;
    }
    Gallery gallery;
    glfwSetWindowUserPointer(window, &gallery);
    selectExhibit(window, 0);
    switchMode(window,once ? Mode::Inspection : Mode::Gallery,!preview && !benchmark && !uiTest);
    if(!once && !preview && !benchmark && !uiTest && !walk.captured) released=true;
    glfwSwapInterval(benchmark || verify.profile ? 0 : 1);
    Program roomShader("gallery.vert","gallery.frag"), modelShader("model.vert","model.frag");
    Hall hall(roomShader.id);
    GLuint program=modelShader.id;
    glUseProgram(program);
    auto loc = [&](const char* name) { return glGetUniformLocation(program, name); };
    glEnable(GL_DEPTH_TEST);
    if (!once) {
        Program depthProgram("shadow.vert","shadow.frag");
        hall.setup(gallery,depthProgram.id,interaction);
        entrance(window);
    }
    Program uiShader("ui.vert","ui.frag");
    MuseumUI ui(uiShader.id);
    glDisable(GL_FRAMEBUFFER_SRGB); // 片段着色器已编码 sRGB
    glClearColor(0.135f, 0.145f, 0.16f, 1);
    registerInput(window);
    if(verify.enabled()) {
        glFinish();
        std::cout<<"startup_assets_ms="<<1000*(glfwGetTime()-loadStart)<<" swapInterval="<<(verify.profile?0:1);
        Verification::memory();
    }
    checkModes(window,gallery,preview,uiTest);
    if(benchmark) {benchmarkHall(window,gallery,hall);return;}
    SampleQuery samplesQuery(once);
    const GLuint query=samplesQuery.id;
    int frame = 0;
    double previous = glfwGetTime();
    ui.start(uiTest ? 0 : previous);
    while (!glfwWindowShouldClose(window)) {
        if(verify.enabled()) verify.before(window,gallery,ui);
        if(stage) stageFrame(window,frame,ui);
        double now = glfwGetTime();
        double dt=resetTime ? 0. : std::min(.1,now-previous);
        resetTime=false;
        previous = now;
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (!width || !height || (!once && !preview && !uiTest && !stage && !verify.enabled() &&
            (!glfwGetWindowAttrib(window,GLFW_FOCUSED) || glfwGetWindowAttrib(window,GLFW_ICONIFIED)))) {
            if (once || preview || uiTest || stage || verify.enabled()) throw std::runtime_error("无可用帧缓冲");
            glfwWaitEvents();
            previous = glfwGetTime();
            continue;
        }
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // 包围球归一化后，按较窄视角留出边距，兼容 Retina 和竖屏窗口。
        float aspect = float(width)/height;
        if (mode==Mode::Gallery) {
            if(uiTest) {
                uiPose(frame==8 ? 0 : frame);
                if(frame==7 || frame==8) {
                    auto key=glfwSetKeyCallback(window,nullptr);
                    glfwSetKeyCallback(window,key);
                    key(window,GLFW_KEY_F1,0,GLFW_PRESS,0);
                    if(frame==8) {
                        glfwSetWindowSize(window,820,680);
                        glfwPollEvents();
                        glfwGetFramebufferSize(window,&width,&height);
                        glViewport(0,0,width,height);
                        aspect=float(width)/height;
                        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                    }
                }
            } else if (preview) {
                previewPose(frame>=5 ? frame-4 : frame);
                if (frame==5) {
                    auto key=glfwSetKeyCallback(window,nullptr);
                    glfwSetKeyCallback(window,key);
                    key(window,GLFW_KEY_H,0,GLFW_PRESS,0);
                    if (shadowsEnabled) throw std::runtime_error("阴影切换失败");
                }
            }
            else if(!showHelp && !released) walk.update(window,float(dt));
            hall.render(gallery,walk,aspect,preview || uiTest || verify.stress,shadowsEnabled);
            double wait=-1;
            if(!preview) {
                interaction.target=released || showHelp ? 0 : hovered();
                ui.held=released;
                if(resuming) { ui.start(resumedAt-5.6); resuming=false; }
                ui.help=showHelp;
                if(uiTest) {
                    double time=frame==0 ? 1. : 8.+frame;
                    if(frame==8) ui.start(time-1);
                    ui.draw(width,height,time,interaction.target);
                    // 不重复混合第一帧；清屏重绘后采样淡入完成的稳定状态。
                    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                    hall.render(gallery,walk,aspect,true,shadowsEnabled);
                    ui.draw(width,height,time+.3,interaction.target);
                    const char* names[]={"01_entrance","02_bell_interaction","03_jar_interaction",
                        "04_scroll_interaction","05_bell_plaque","06_jar_plaque","07_scroll_plaque",
                        "08_help","09_resized"};
                    saveFrame(captures/"ui"/(std::string(names[frame])+".tga"),width,height);
                    if(glGetError()!=GL_NO_ERROR || !glIsEnabled(GL_DEPTH_TEST) || glIsEnabled(GL_BLEND))
                        throw std::runtime_error("UI 绘制状态异常");
                    std::cout<<names[frame]<<" "<<width<<"x"<<height<<" target="<<interaction.target<<'\n';
                } else wait=ui.draw(width,height,now,interaction.target);
            }
            if (preview) {
                const char* names[]={"entrance","bell","jar","scroll","side","bell_off","jar_off"};
                saveFrame(captures/"gallery"/(std::string(names[frame])+".tga"),width,height);
                if (glGetError()!=GL_NO_ERROR) throw std::runtime_error("展厅绘制错误");
                std::cout<<names[frame]<<" OK\n";
            }
            if(verify.enabled()) { if(verify.after(window,width,height)) break; continue; }
            if(stage) {
                if(stageCapture(window,frame,width,height)) break;
                continue;
            }
            glfwSwapBuffers(window);
            if(uiTest) {
                if(++frame==9) break;
                glfwPollEvents();
                continue;
            }
            if (preview && ++frame==7) break;
            // 静止时由鼠标或键盘事件唤醒，避免空闲时持续绘制高分辨率画面。
            bool moving=false;
            for (int key:{GLFW_KEY_W,GLFW_KEY_A,GLFW_KEY_S,GLFW_KEY_D})
                moving |= glfwGetKey(window,key)==GLFW_PRESS;
            if (preview || wait==0 || (walk.captured && moving && !showHelp)) glfwPollEvents();
            else {
                if(wait>0) glfwWaitEventsTimeout(wait);
                else glfwWaitEvents();
                previous=glfwGetTime();
            }
            continue;
        }
        if(inspectTest) inspectionFrame(window,frame,width,height);
        float goal=panel.expanded?1.f:0.f;
        bool animate=camera.scroll && !panel.clean && !panel.help && !once;
        if(animate) panel.info=std::clamp(panel.info+(panel.expanded?1.f:-1.f)*float(dt)*4,0.f,1.f);
        else if(!panel.help) panel.info=goal;
        Layout layout(width,height,camera.scroll,panel.clean,panel.reveal());
        ui.background(layout,camera.scroll,panel.clean);
        glViewport(layout.vx,layout.vy,layout.vw,layout.vh);
        glEnable(GL_SCISSOR_TEST);
        glScissor(layout.vx,layout.vy,layout.vw,layout.vh);
        aspect=layout.aspect;
        glUseProgram(program);
        if(!panel.help) gallery.advance(dt);
        bool front=camera.front(gallery.angle) && !gallery.running();
        Rect visible{};
        if(camera.scroll && front) {
            auto map=camera.map(gallery.complete,aspect);
            auto pos=map.target(map.center(camera.target));
            camera.target.x=pos.x; camera.target.y=pos.y;
            visible=map.window(pos);
        }
        float distance = camera.distance(aspect);
        // 透视投影仅覆盖展示视口。观察矩阵围绕目标转动，模型矩阵独立处理自转。
        auto projection = glm::perspective(camera.fov(aspect), aspect, 0.05f,
                                           distance + glm::length(camera.target) + 3);
        auto view = glm::translate(glm::mat4(1), {0,0,-distance}) * camera.rotation();
        view = glm::translate(view, -camera.target);
        glm::vec3 eye = glm::inverse(view)[3];
        auto matrix = glm::rotate(glm::mat4(1), gallery.angle, {0,1,0})
                      * gallery.current().transform;
        lighting.upload(program,gallery.current());
        glUniform3fv(loc("eye"), 1, glm::value_ptr(eye));
        glUniformMatrix4fv(loc("view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(loc("model"), 1, GL_FALSE, glm::value_ptr(matrix));
        glUniformMatrix4fv(loc("projection"), 1, GL_FALSE, glm::value_ptr(projection));
        if (once) glBeginQuery(GL_SAMPLES_PASSED, query);
        gallery.current().draw(program, once || verify.stress);
        if (once) {
            glEndQuery(GL_SAMPLES_PASSED);
            GLuint samples = 0;
            glGetQueryObjectuiv(query, GL_QUERY_RESULT, &samples);
            // 可选导出原始帧，便于检查扫描纹理方向和画卷衔接。
            if (std::getenv("PROJECT03_CAPTURE") && (frame<=2 || frame==6)) {
                saveFrame(captures/"smoke"/("frame"+std::to_string(frame)+".tga"),width,height);
            }
            if (!samples || glGetError() != GL_NO_ERROR)
                throw std::runtime_error("绘制失败 " + gallery.title());
            std::cout << gallery.current().id << " samples=" << samples
                      << " distance=" << distance << '\n';
        }
        if (measure && (frame<=2 || frame==6))
            testLights(program,gallery.current(),width,height);
        glDisable(GL_SCISSOR_TEST);
        glViewport(0,0,width,height);
        ui.hover=panel.hover;
        ui.flash=std::clamp(float((panel.clickUntil-now)/.18),0.f,1.f);
        ui.pressed=ui.flash>0?panel.pressed:0;
        ui.notice=std::clamp(float((panel.lightUntil-now)/.38),0.f,1.f);
        ui.expanded=panel.expanded;
        if(ui.notice>0) ui.status=lighting.status();
        ui.inspect(layout,gallery.current().id,gallery.complete,panel.clean,panel.help,front,visible);
        if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("鉴赏界面绘制失败");
        if(verify.enabled()) { if(verify.after(window,width,height)) break; continue; }
        if(stage) {
            if(stageCapture(window,frame,width,height)) break;
            continue;
        }
        if(inspectTest) {
            const char* names[]={"01_bell_inspection","02_jar_inspection","03_scroll_detail",
                "04_scroll_complete","05_scroll_zoom","06_scroll_navigation","07_bell_clean",
                "08_scroll_clean","09_inspection_help","10_resized"};
            saveFrame(captures/"inspection"/(std::string(names[frame])+".tga"),width,height);
            std::cout<<names[frame]<<" "<<width<<"x"<<height<<" range="<<visible.x
                     <<".."<<visible.x+visible.w<<" zoom="<<camera.zoom<<'\n';
            glfwSwapBuffers(window);
            if(++frame==10) break;
            glfwPollEvents();
            continue;
        }
        glfwSwapBuffers(window);
        if (once) {
            // 先看局部，往返切换两次，再双向循环三件展品。
            if (++frame == 17) break;
            if (frame>=2 && frame<=5) {
                gallery.toggleScroll();
                selectExhibit(window,0);
            } else selectExhibit(window, frame<=10 ? 1 : -1);
            glfwPollEvents();
        } else if (!panel.help && (gallery.running() || (!panel.clean &&
                   ((camera.scroll && panel.info!=goal) || ui.flash>0 || ui.notice>0)))) {
            glfwPollEvents();
        } else {
            glfwWaitEvents();
            previous = glfwGetTime(); // 静止等待时间不计入旋转
        }
    }
    glfwSetWindowUserPointer(window, nullptr);
    glUseProgram(0);
}
}

int main(int argc, char** argv) try {
    std::string mode = argc > 1 ? argv[1] : "";
    if (mode=="--navigation-test") {checkNavigation(); return 0;}
    if (mode=="--interaction-test") { checkInteraction(); return 0; }
    if (mode=="--walk-test") { checkWalk(); return 0; }
    if (mode == "--test") {
        check("BronzeBell/BMBronzeBoBell02.obj",399044,1,1);
        check("Jiangshan/Jiangshan.obj",5284,6,2);
        check("Jiangshan/Complete.obj",17598,14,10);
        check("YuanJar/YuanJar.obj",67223,1,1);
        return 0;
    }
    glfwSetErrorCallback([](int, const char* msg) { std::cerr << msg << '\n'; });
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);
    auto window = glfwCreateWindow(1280, 800, "Project03 — 观物·三维数字博物馆", nullptr, nullptr);
    if (!window) throw std::runtime_error("窗口创建失败");
    glfwMakeContextCurrent(window);
    if (!gladLoadGL(glfwGetProcAddress)) throw std::runtime_error("GLAD 初始化失败");
    std::cout << glGetString(GL_VERSION) << '\n';
    std::cout<<"Renderer "<<glGetString(GL_RENDERER)<<" vendor "<<glGetString(GL_VENDOR)
             <<" resources="<<root.u8string()<<std::endl;
    display(window,mode);
    if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("退出时检测到 OpenGL 错误");
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    glfwTerminate();
    return 1;
}
