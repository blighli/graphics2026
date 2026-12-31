#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#endif
#include "renderer.hpp"
#include "pick.hpp"
#include <iostream>
#include <memory>
#include <set>
#include <utility>

namespace {
// Windows 上保留中文路径。程序从 exe 旁或工作目录查找着色器与模型。
std::vector<fs::path> parameters(int argc, char** argv) {
    std::vector<fs::path> result;
#ifdef _WIN32
    (void)argv;
    auto args = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!args) throw std::runtime_error("Cannot read program arguments");
    for (int i=0; i<argc; ++i) result.emplace_back(args[i]);
    LocalFree(args);
    std::wstring path(32768, L'\0');
    DWORD n = GetModuleFileNameW(nullptr, path.data(), DWORD(path.size()));
    if (n) result[0] = path.substr(0,n);
#else
    for (int i=0; i<argc; ++i) result.emplace_back(argv[i]);
#endif
    return result;
}

fs::path resourceDir(const fs::path& executable) {
    auto dir = fs::absolute(executable).parent_path();
    for (const auto& p : {dir, fs::current_path(), dir.parent_path()})
        if (fs::exists(p/"shaders"/"scene.vert") && fs::exists(p/"assets"/"qinglan.obj")) return p;
    throw std::runtime_error("Keep assets/ and shaders/ next to the executable.");
}

struct Viewer {
    GLFWwindow* window;
    fs::path original, current;
    Renderer renderer;
    Model model;
    Camera cam;
    Display state;
    bool train = true, left = false, right = false;
    double lastX = 0, lastY = 0;
    double clickedAt = -1, clickX = 0, clickY = 0;

    Viewer(GLFWwindow* w, const fs::path& root)
        : window(w), original(root/"assets"/"qinglan.obj"), renderer(root/"shaders") {}

    float aspect() const {
        int w,h;
        glfwGetFramebufferSize(window, &w,&h);
        return (w>0 && h>0) ? float(w)/h : 1.6f;
    }
    void title() const {
        std::string name = train ? u8"青岚号 24" : current.filename().u8string();
        name += cam.fly ? u8"  |  漫游 · 左键转向  WASD 移动  QE 升降" :
                          u8"  |  环绕 · 左键旋转  右键平移  滚轮缩放";
        name += u8"  |  双击聚焦   Tab 切换   R 复位   V 网格   灯 ";
        for (int i=0; i<(train ? 4 : 3); ++i)
            name += state.lights[i] ? char('1'+i) : '-';
        if (train) name += u8"  |  F 车轮   C 驾驶室   B 车头   空格启停";
        else name += u8"  |  Home 返回机车";
        glfwSetWindowTitle(window, name.c_str());
    }

    void load(const fs::path& file) {
        // 先完整解析，再替换当前模型，拖入无效文件时保留原场景。
        Model next = loadObj(file);
        bool isTrain = fs::equivalent(file, original);
        renderer.upload(next);
        model = std::move(next);
        train = isTrain;
        current = file;
        std::set<std::string> groups;
        for (auto& b : model.batches) groups.insert(b.group);
        std::cout << file.filename().u8string() << " | positions " << model.positions
                  << " | faces " << model.faces << " | triangles " << model.vertices.size()/3
                  << " | skipped " << model.skipped << " | groups " << groups.size()
                  << " | materials " << model.materials.size() << '\n';
        command(GLFW_KEY_R);
    }

    void command(int key) {
        if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, GLFW_TRUE);
        if (key == GLFW_KEY_TAB) cam.fly = !cam.fly;
        if (key == GLFW_KEY_R) { state = {}; cam.home(model, aspect()); }
        if (key == GLFW_KEY_V) state.wire = !state.wire;
        if (key == GLFW_KEY_K) state.occlusion = !state.occlusion;
        if (key >= GLFW_KEY_1 && key <= (train ? GLFW_KEY_4 : GLFW_KEY_3)) {
            auto& light = state.lights[key - GLFW_KEY_1];
            light = !light;
        }
        if (key == GLFW_KEY_HOME && !train) load(original);
        if (train) {
            if (key == GLFW_KEY_SPACE) state.playing = !state.playing;
            if (key == GLFW_KEY_G) cam.home(model, aspect(), 52, 12);
            if (key == GLFW_KEY_C)
                cam.aim(model.world({4.453f,3.48f,.052f}), model.world({2.95f,3.17f,0}), 65, true);
            if (key == GLFW_KEY_F)
                cam.aim(model.world({-1.76f,1.835f,6.21f}), model.world({-.99f,1.33f,.95f}), 33, false);
            if (key == GLFW_KEY_B)
                cam.aim(model.world({-8.089f,3.966f,2.972f}), model.world({-3.853f,2.979f,0}), 42, false);
        }
        title();
    }

    void click() {
        double time = glfwGetTime();
        if (time-clickedAt<.37 && std::hypot(lastX-clickX,lastY-clickY)<5) {
            int w,h;
            glfwGetWindowSize(window,&w,&h);
            if (w>0 && h>0 && focusAt(cam,model,train,state.phase,
                    float(2*lastX/w-1), float(1-2*lastY/h), aspect())) title();
            clickedAt = -1;
        } else {
            clickedAt=time;
            clickX=lastX; clickY=lastY;
        }
    }
    void pointer(double x, double y) {
        float dx = float(x-lastX), dy = float(y-lastY);
        lastX=x; lastY=y;
        if (left) cam.turn(dx,dy);
        if (right && !cam.fly) {
            int w,h;
            glfwGetWindowSize(window,&w,&h);
            cam.pan(dx,dy,float(h));
        }
    }
    bool update(float dt) {
        if (state.playing) state.phase += dt*1.76f;
        if (!cam.fly) return state.playing;
        auto down = [&](int key){ return glfwGetKey(window,key) == GLFW_PRESS ? 1.f : 0.f; };
        Vec3 input{down(GLFW_KEY_D)-down(GLFW_KEY_A), down(GLFW_KEY_E)-down(GLFW_KEY_Q),
                   down(GLFW_KEY_W)-down(GLFW_KEY_S)};
        float speed = down(GLFW_KEY_LEFT_SHIFT) ? 5.4f : 1.55f;
        cam.walk(input,dt*speed);
        return state.playing || length(input)>0;
    }
    static Viewer& self(GLFWwindow* w) { return *static_cast<Viewer*>(glfwGetWindowUserPointer(w)); }
    void callbacks() {
        glfwSetWindowUserPointer(window, this);
        glfwSetKeyCallback(window, [](GLFWwindow* w,int key,int,int action,int) {
            if (action == GLFW_PRESS) {
                try { self(w).command(key); }
                catch (const std::exception& e) { glfwSetWindowTitle(w,e.what()); }
            }
        });
        glfwSetScrollCallback(window, [](GLFWwindow* w,double,double dy) { self(w).cam.zoom(float(dy)); });
        glfwSetCursorPosCallback(window, [](GLFWwindow* w,double x,double y) { self(w).pointer(x,y); });
        glfwSetMouseButtonCallback(window, [](GLFWwindow* w,int button,int action,int) {
            auto& app = self(w);
            if (button == GLFW_MOUSE_BUTTON_LEFT) app.left = action==GLFW_PRESS;
            if (button == GLFW_MOUSE_BUTTON_RIGHT) app.right = action==GLFW_PRESS;
            glfwGetCursorPos(w,&app.lastX,&app.lastY);
            if (app.left && button == GLFW_MOUSE_BUTTON_LEFT) app.click();
        });
        glfwSetWindowFocusCallback(window, [](GLFWwindow* w,int focused){
            if (!focused) self(w).left = self(w).right = false;
        });
        glfwSetDropCallback(window, [](GLFWwindow* w,int count,const char** paths){
            if (count<1) return;
            try { self(w).load(fs::u8path(paths[0])); }
            catch (const std::exception& e) {
                std::cerr << e.what() << '\n';
                glfwSetWindowTitle(w, u8"无法读取该 OBJ，已保留原模型。按 R 复位。");
            }
        });
    }
    void loop() {
        callbacks();
        double last = glfwGetTime();
        while (!glfwWindowShouldClose(window)) {
            int w,h;
            glfwGetFramebufferSize(window,&w,&h);
            if (w<=0 || h<=0) { glfwWaitEvents(); last=glfwGetTime(); continue; }
            double now=glfwGetTime();
            bool active = update(float(std::min(.05, now-last)));
            last=now;
            renderer.draw(model,cam,state,train,w,h);
            glfwSwapBuffers(window);
            // 静止时不连续重绘，输入或窗口变化会唤醒事件循环。
            if (active) glfwPollEvents();
            else { glfwWaitEvents(); last=glfwGetTime(); }
        }
    }

    void shots(const fs::path& directory) {
        fs::create_directories(directory);
        int w,h;
        glfwGetFramebufferSize(window,&w,&h);
        auto shot = [&](const char* name) {
            renderer.draw(model,cam,state,train,w,h);
            captureBMP(directory/(std::string(name)+".bmp"),w,h);
            GLenum err = glGetError();
            if (err!=GL_NO_ERROR) throw std::runtime_error("OpenGL error " + std::to_string(err));
            std::cout << "  " << name << " " << w << "x" << h << '\n';
        };
        shot("overview");
        if (!train) return;
        command(GLFW_KEY_2); command(GLFW_KEY_3); command(GLFW_KEY_4); shot("key");
        command(GLFW_KEY_2); shot("fill");
        command(GLFW_KEY_3); shot("rim");
        command(GLFW_KEY_1); command(GLFW_KEY_2); command(GLFW_KEY_3); shot("ambient");
        command(GLFW_KEY_R); command(GLFW_KEY_B); shot("front");
        command(GLFW_KEY_F); shot("gear");
        state.phase += pi*.5f; shot("gear90");
        command(GLFW_KEY_V); shot("wire");
        command(GLFW_KEY_R); command(GLFW_KEY_C); shot("cab");
        command(GLFW_KEY_4); shot("cab_dark");
        command(GLFW_KEY_R); command(GLFW_KEY_G); shot("rear");
        command(GLFW_KEY_R);
        if (!focusAt(cam,model,true,state.phase,0,0,aspect()))
            throw std::runtime_error("Center pick missed the locomotive");
        shot("detail");
        command(GLFW_KEY_R); command(GLFW_KEY_C);
        cam.walk({0,0,-1}, 1.78f); shot("door");
    }
};

int run(const std::vector<fs::path>& args) {
    fs::path assets = resourceDir(args.at(0)), shots, other;
    for (size_t i=1; i<args.size(); ++i) {
        if (args[i]=="--shots" && i+1<args.size()) shots=args[++i];
        else other=args[i];
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_VISIBLE, shots.empty() ? GLFW_TRUE : GLFW_FALSE);
    int width=1280, height=800;
    if (!shots.empty()) { width=1600; height=1000; }
    else if (auto* mon=glfwGetPrimaryMonitor()) {
        int x,y,w,h;
        glfwGetMonitorWorkarea(mon,&x,&y,&w,&h);
        width=std::min({width, int(w*.91), int(h*1.36)});
        height=width*5/8;
    }
    std::unique_ptr<GLFWwindow, decltype(&glfwDestroyWindow)> window(
        glfwCreateWindow(width,height,"Qinglan 24",nullptr,nullptr),glfwDestroyWindow);
    if (!window) throw std::runtime_error("Cannot create an OpenGL 3.3 Core window");
    glfwMakeContextCurrent(window.get());
    gl::load();
    glfwSwapInterval(1);
    std::cout << "OpenGL " << glGetString(GL_VERSION) << " | " << glGetString(GL_RENDERER) << '\n';
    Viewer app(window.get(),assets);
    app.load(other.empty() ? app.original : other);
    if (shots.empty()) app.loop();
    else app.shots(shots);
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    glfwSetErrorCallback([](int, const char* msg){ std::cerr << "GLFW: " << msg << '\n'; });
    int code=1;
    try {
        if (!glfwInit()) throw std::runtime_error("GLFW initialization failed");
        code=run(parameters(argc,argv));
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
#ifdef _WIN32
        if (argc==1) MessageBoxW(nullptr,fs::u8path(e.what()).c_str(),L"Qinglan 24",MB_ICONERROR);
#endif
    }
    glfwTerminate();
    return code;
}
