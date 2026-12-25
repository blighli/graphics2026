#include "render.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>

namespace {
struct App {
    Model model;
    Camera camera;
    Options options;
    bool custom=false;
    std::filesystem::path pending;
    double x=0,y=0;
    void describe() const {
        std::cout<<model.positions<<" positions, "<<model.faces<<" faces, "
                 <<model.triangles.size()/3<<" triangles\n";
    }
    void preset(int index) {
        if(index==0) {
            camera.fit(model.center,model.radius);
            if(!custom) {
                camera.center={0,2.84f,0};
                camera.distance=22.95f;
                camera.pitch=-.215f;
                camera.orbit();
            }
        } else if(!custom) {
            if(index==1) camera.visit({0,2.18f,8.1f},{0,2.03f,1.1f});
            if(index==2) camera.visit({-2.37f,2.16f,.32f},{0,1.92f,.91f});
            if(index==3) camera.visit({5.85f,8.15f,8.9f},{2.44f,6.22f,.82f});
        }
    }
};
App& state(GLFWwindow* w) { return *static_cast<App*>(glfwGetWindowUserPointer(w)); }
void title(GLFWwindow* w) {
    auto& a=state(w);
    std::string text=a.custom?"OBJ Viewer":"星穹天文台";
    text+=a.camera.fly?"  ·  漫游 WASD / QE":"  ·  环绕观察";
    text+="  |  Tab 切换   R 复位   1/2/3 灯光   J 阴影   V 线框";
    glfwSetWindowTitle(w,text.c_str());
}
void onKey(GLFWwindow* win,int key,int,int action,int) {
    if(action!=GLFW_PRESS) return;
    auto& a=state(win);
    auto& o=a.options;
    switch(key) {
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(win,true); break;
        case GLFW_KEY_TAB: a.camera.switchMode(); break;
        case GLFW_KEY_1: o.key=!o.key; break;
        case GLFW_KEY_2: o.rim=!o.rim; break;
        case GLFW_KEY_3: o.lamps=!o.lamps; break;
        case GLFW_KEY_J: o.shadow=!o.shadow; break;
        case GLFW_KEY_V: o.wire=!o.wire; break;
        case GLFW_KEY_H: o.ui=!o.ui; break;
        case GLFW_KEY_O: a.pending=resourceRoot/"assets/summit.obj"; break;
        case GLFW_KEY_R: o=Options{}; a.preset(0); break;
        case GLFW_KEY_Z: a.preset(0); break;
        case GLFW_KEY_X: a.preset(1); break;
        case GLFW_KEY_C: a.preset(2); break;
        case GLFW_KEY_B: a.preset(3); break;
    }
    title(win);
}
void onMouse(GLFWwindow* win,int,int,int) {
    auto& a=state(win);
    glfwGetCursorPos(win,&a.x,&a.y);
}
void onMove(GLFWwindow* win,double x,double y) {
    auto& a=state(win);
    float dx=float(x-a.x), dy=float(y-a.y);
    a.x=x; a.y=y;
    int w,h;
    glfwGetWindowSize(win,&w,&h);
    if(w<=0 || h<=0) return;
    bool left=glfwGetMouseButton(win,GLFW_MOUSE_BUTTON_LEFT);
    if(glfwGetMouseButton(win,GLFW_MOUSE_BUTTON_RIGHT) || (left&&glfwGetKey(win,GLFW_KEY_LEFT_SHIFT)))
        a.camera.pan(dx,dy,float(w)/h,float(h));
    else if(left) a.camera.rotate(dx,dy);
}
void onScroll(GLFWwindow* win,double,double y) { state(win).camera.zoom(float(y)); }
bool update(GLFWwindow* win,float dt) {
    auto key=[win](int k){return glfwGetKey(win,k)==GLFW_PRESS?1:0;};
    int x=key(GLFW_KEY_D)-key(GLFW_KEY_A), y=key(GLFW_KEY_E)-key(GLFW_KEY_Q);
    int z=key(GLFW_KEY_W)-key(GLFW_KEY_S);
    if(!state(win).camera.fly || (!x&&!y&&!z)) return false;
    state(win).camera.move(x,y,z,dt,key(GLFW_KEY_LEFT_SHIFT));
    return true;
}
void require(bool ok,const char* message) {
    if(!ok) throw std::runtime_error(message);
}
void check(GLFWwindow* win,Renderer& renderer) {
    auto& a=state(win);
    auto& c=a.camera;
    int w,h;
    glfwGetFramebufferSize(win,&w,&h);
    require(w>0 && h>0,"窗口尺寸无效");
    auto frame=[&](){
        renderer.draw(win,c,a.options);
        std::vector<unsigned char> pixels(size_t(w)*h*4);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        require(glGetError()==GL_NO_ERROR,"OpenGL 绘制出错");
        return pixels;
    };
    frame();
    a.options.ui=false;
    auto reference=frame();
    Vec eye=c.eye,center=c.center;
    c.rotate(52,-21);
    require(length(c.center-center)<.0001f && length(c.eye-eye)>.01f*c.radius,"环绕旋转失败");
    float old=c.distance;
    c.zoom(1);
    c.pan(24,12,float(w)/h,float(h));
    require(c.distance<old && length(c.center-center)>.001f*c.radius,"缩放或平移失败");
    eye=c.eye;
    c.switchMode();
    c.rotate(-37,10);
    require(length(c.eye-eye)<.0001f,"原地转向失败");
    c.move(0,0,1,.3f,false);
    require(length(c.eye-eye)>.01f*c.radius,"前进失败");
    a.preset(0);
    if(!a.custom) {
        for(int key:{GLFW_KEY_1,GLFW_KEY_2,GLFW_KEY_3,GLFW_KEY_J,GLFW_KEY_V}) {
            onKey(win,key,0,GLFW_PRESS,0);
            auto pixels=frame();
            size_t difference=0;
            for(size_t i=0;i<pixels.size();i+=4)
                if(std::abs(int(pixels[i])-int(reference[i]))>3) ++difference;
            std::cout<<char(key)<<" changed "<<difference<<" pixels\n";
            require(difference>100,"光照或线框切换无效");
            onKey(win,key,0,GLFW_PRESS,0);
        }
        for(int i=1;i<4;i++) { a.preset(i); frame(); }
    }
    std::cout<<"OK "<<glGetString(GL_RENDERER)<<" "<<glGetString(GL_VERSION)<<"\n";
}
void reload(GLFWwindow* win,App& app,std::unique_ptr<Renderer>& renderer) {
    // 完整读取成功后再替换场景。错误的 OBJ 不会清空当前模型。
    try {
        auto path=app.pending;
        auto next=readObj(path);
        bool custom=path!=resourceRoot/"assets/summit.obj";
        renderer=std::make_unique<Renderer>(next,custom);
        app.model=std::move(next);
        app.custom=custom;
        app.options=Options{};
        app.preset(0);
        app.describe();
        title(win);
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<"\n";
        glfwSetWindowTitle(win,"载入失败，已保留原场景 | 请拖入 OBJ 文件，按 O 返回天文台");
    }
    app.pending.clear();
}

void run(GLFWwindow* win,App& app,bool test) {
    glfwSetWindowUserPointer(win,&app);
    glfwSetKeyCallback(win,onKey);
    glfwSetCursorPosCallback(win,onMove);
    glfwSetMouseButtonCallback(win,onMouse);
    glfwSetScrollCallback(win,onScroll);
    glfwSetDropCallback(win,[](GLFWwindow* w,int n,const char** paths) {
        if(n>0) state(w).pending=std::filesystem::u8path(paths[0]);
    });
    app.preset(0);
    title(win);
    auto renderer=std::make_unique<Renderer>(app.model,app.custom);
    if(test) { check(win,*renderer); return; }
    double last=glfwGetTime();
    while(!glfwWindowShouldClose(win)) {
        if(!app.pending.empty()) reload(win,app,renderer);
        double now=glfwGetTime();
        bool moving=update(win,float(std::min(.05,now-last)));
        last=now;
        renderer->draw(win,app.camera,app.options);
        glfwSwapBuffers(win);
        if(moving) glfwPollEvents();
        else glfwWaitEventsTimeout(.1);
    }
}
}
int main(int argc,char** argv) {
    auto dir=std::filesystem::absolute(argv[0]).parent_path();
    if(dir.filename()=="MacOS" &&
       dir.parent_path().filename()=="Contents")
        resourceRoot=dir.parent_path()/"Resources";
    bool test=false;
    App app;
    std::filesystem::path obj=resourceRoot/"assets/summit.obj";
    for(int i=1;i<argc;i++) {
        if(std::string(argv[i])=="--check") test=true;
        else if(!app.custom) { obj=std::filesystem::u8path(argv[i]); app.custom=true; }
        else { std::cerr<<"Usage: Summit [--check] [model.obj]\n"; return 1; }
    }
    try {
        app.model=readObj(obj);
        app.describe();
    } catch(const std::exception& e) { std::cerr<<e.what()<<"\n"; return 1; }

    glfwSetErrorCallback([](int,const char* msg){ std::cerr<<msg<<"\n"; });
    if(!glfwInit()) return 1;
#ifdef __APPLE__
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,1);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GL_TRUE);
#else
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
#endif
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES,4);
    glfwWindowHint(GLFW_VISIBLE,!test);
    GLFWwindow* win=glfwCreateWindow(test?640:1280,test?400:800,"Summit",nullptr,nullptr);
    if(!win) {glfwTerminate(); return 1;}
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    int status=0;
    try {
#ifdef _WIN32
        glewExperimental=GL_TRUE;
        require(glewInit()==GLEW_OK,"GLEW 初始化失败");
        glGetError();
#endif
        run(win,app,test);
    } catch(const std::exception& e) { std::cerr<<e.what()<<"\n"; status=1; }
    glfwDestroyWindow(win);
    glfwTerminate();
    return status;
}
