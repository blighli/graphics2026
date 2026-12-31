#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include "game.hpp"
#include <iostream>
#include <fstream>
#include <memory>
#include <chrono>

namespace {
std::vector<fs::path> parameters() {
    std::vector<fs::path> result;
    int argc=0;
    auto args=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(!args) throw std::runtime_error("Cannot read command line");
    for(int i=0;i<argc;i++) result.emplace_back(args[i]);
    LocalFree(args);
    std::wstring path(32768,L'\0');
    DWORD n=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));
    if(n && !result.empty()) result[0]=path.substr(0,n);
    return result;
}
void shots(const fs::path& dir,Renderer& renderer,const Scene& scene,const Rail& rail,
           UI& ui,int w,int h) {
    fs::create_directories(dir);
    Dispatch game(rail);game.title();
    Camera camera;
    auto shot=[&](const char* name,View view=View{},bool clean=false) {
        if(!view.fov) view=camera.view(game);
        renderer.render(scene,game,view,w,h,ui,false,true,clean);
        auto err=glGetError();
        if(err!=GL_NO_ERROR) throw std::runtime_error("GL error "+std::to_string(err)+" at "+name);
        captureBMP(dir/(std::string(name)+".bmp"),w,h);
        glfwPollEvents();
    };
    auto advance=[&](float seconds) {for(int i=0;i<int(seconds/Dispatch::dt+.5f);i++) game.step({});};
    auto until=[&](auto done) {
        for(int i=0;i<120*150 && !done();i++) game.step({});
        if(!done()) throw std::runtime_error("Demo did not reach its target");
    };
    advance(1.5f);shot("title");shot("cover",{},true);
    game.start(false);shot("start");
    game.start(true);advance(9);
    shot("bridge");shot("panorama",{{-45,9,76},{-11,1.28f,44},39},true);
    shot("wheels",{{-17,1.6f,49.1f},{-16,1.57f,44},40},true);
    game.camera=2;shot("driver");game.camera=3;shot("map");game.camera=0;
    until([&]{return game.switchDistance()<=48;});
    shot("fork");game.camera=2;shot("signal");game.camera=0;
    until([&]{return game.switchDistance()<=13;});
    shot("points",{{-89,9,-44},{-60,1,-44},45},true);
    shot("route");
    until([&]{return game.remaining()<=15;});
    shot("brake");
    until([&]{return game.mode==Mode::Unloading;});
    advance(1.56f);shot("letter");shot("delivery",{},true);
    advance(9.6f);shot("sunset");
    until([&]{return game.leg==1 && game.remaining()<=24;});
    shot("depot",{{40,8.19f,62},{70,2.45f,44},45},true);
    until([&]{return game.leg==2;});
    advance(10.42f);shot("night");
    shot("evening",{{-58,6,70},{-36,1.68f,44},38},true);
    until([&]{return game.remaining()<=6;});
    shot("maple",{{7,9,-38},{-10,2,-60},47},true);
    until([&]{return game.mode==Mode::Finished;});
    shot("finish");
    game.start(false);
    for(int i=0;i<120*90 && game.mode==Mode::Driving;i++) game.step({true,false,false});
    if(game.mode!=Mode::Failed) throw std::runtime_error("Expected wrong route");
    shot("wrong");
    game.retry();game.help=true;shot("help");
}
int run(const std::vector<fs::path>& args) {
    bool demo=args.size()>1 && args[1]=="--demo";
    bool hidden=args.size()>1 && !demo;
    const auto root=args[0].parent_path();
    if(!glfwInit()) throw std::runtime_error("GLFW initialization failed");
    struct Stop {~Stop(){glfwTerminate();}} stop;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES,4);
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    int sx=0,sy=0,sw=1600,sh=900;
    glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(),&sx,&sy,&sw,&sh);
    int w=hidden?1600:16*std::max(45,std::min({90,(sw-40)/16,(sh-80)/9})),h=w*9/16;
    using Window=std::unique_ptr<GLFWwindow,decltype(&glfwDestroyWindow)>;
    Window window(glfwCreateWindow(w,h,u8"青岚邮路  |  QINGLAN POST",nullptr,nullptr),glfwDestroyWindow);
    if(!window) throw std::runtime_error("Requires OpenGL 3.3. Please check the graphics driver.");
    glfwSetWindowAspectRatio(window.get(),16,9);
    glfwSetWindowSizeLimits(window.get(),720,405,GLFW_DONT_CARE,GLFW_DONT_CARE);
    if(!hidden) glfwSetWindowPos(window.get(),sx+(sw-w)/2,sy+(sh-h)/2);
    glfwMakeContextCurrent(window.get());
    glfwSwapInterval(hidden?0:1);
    gl::load();
    glfwGetFramebufferSize(window.get(),&w,&h);
    Rail rail;
    UI ui;
    Scene scene(root/"assets",rail);
    Renderer renderer(root/"shaders",scene,ui);
    std::cerr<<"GPU "<<glGetString(GL_RENDERER)<<" GL "<<glGetString(GL_VERSION)
             <<"\nMesh "<<renderer.triangles<<" triangles, "<<scene.chunks.size()<<" chunks, "
             <<scene.engine.size()<<" engine sections\n";
    if(!hidden) {
        Game game(window.get(),ui,rail);
        glfwShowWindow(window.get());game.play(scene,renderer,demo,root);
    } else if(args.size()==3 && args[1]=="--shots") shots(args[2],renderer,scene,rail,ui,w,h);
    else if(args.size()==2 && args[1]=="--check") {
        Game game(window.get(),ui,rail);game.check(scene,renderer);
    } else throw std::runtime_error("Usage: mailrail [--demo | --shots DIR | --check]");
    return 0;
}
} // namespace
int main() {
    try {return run(parameters());}
    catch(const std::exception& e){
        std::cerr<<"Error: "<<e.what()<<'\n';
        if(parameters().size()==1) MessageBoxA(nullptr,e.what(),"Qinglan Post",MB_OK|MB_ICONERROR);
        return 1;
    }
}
