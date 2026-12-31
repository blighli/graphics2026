#include "game.hpp"
#include <iostream>
#include <chrono>

namespace {
Game& app(GLFWwindow* w){return *static_cast<Game*>(glfwGetWindowUserPointer(w));}
bool gameplay(const Dispatch& g) {return g.mode==Mode::Driving || g.mode==Mode::Unloading;}
}
Game::Game(GLFWwindow* window,UI& ui,const Rail& rail):window(window),ui(ui),g(rail) {
    g.title();bind();
}
void Game::screenMode() {
    fullscreen=!fullscreen;
    if(fullscreen) {
        glfwGetWindowPos(window,&x,&y);glfwGetWindowSize(window,&w,&h);
        auto* monitor=glfwGetPrimaryMonitor();
        const auto* mode=glfwGetVideoMode(monitor);
        glfwSetWindowMonitor(window,monitor,0,0,mode->width,mode->height,mode->refreshRate);
    } else glfwSetWindowMonitor(window,nullptr,x,y,w,h,GLFW_DONT_CARE);
}
void Game::act(Action a) {
    changed=true;
    switch(a) {
    case Action::Manual: g.start(false);camera.reset();break;
    case Action::Demo: g.start(true);camera.reset();break;
    case Action::Home: g.title();camera.reset();break;
    case Action::Help: g.help=!g.help;break;
    case Action::Resume: g.pause=false;g.help=false;break;
    case Action::Pause: if(gameplay(g)) g.pause=!g.pause;break;
    case Action::Retry:
        if(g.mode==Mode::Driving || g.mode==Mode::Failed){g.retry();camera.reset();}
        break;
    case Action::Switch: if(g.mode==Mode::Driving) g.setSwitch();break;
    case Action::Auto: g.toggleAuto();break;
    case Action::Mute:
        muted=!muted;
        if(gameplay(g)) g.message(muted?L"音效已关闭":L"音效已开启");
        break;
    default: break;
    }
}
void Game::key(int k) {
    changed=true;
    if(k==GLFW_KEY_F11) {screenMode();return;}
    if(k==GLFW_KEY_F12) {capture=true;return;}
    if(k==GLFW_KEY_M) {act(Action::Mute);return;}
    if(k==GLFW_KEY_H || k==GLFW_KEY_F1) {act(Action::Help);return;}
    if(g.help) {if(k==GLFW_KEY_ESCAPE || k==GLFW_KEY_ENTER) act(Action::Help);return;}
    if(k==GLFW_KEY_ESCAPE) {
        if(g.mode==Mode::Title) glfwSetWindowShouldClose(window,GLFW_TRUE);
        else if(gameplay(g)) act(Action::Pause);
        else act(Action::Home);
        return;
    }
    if(k==GLFW_KEY_TAB) {act(Action::Home);return;}
    if(k==GLFW_KEY_P) {act(Action::Pause);return;}
    if(g.pause) {if(k==GLFW_KEY_ENTER)act(Action::Resume);return;}
    if(k==GLFW_KEY_A) {
        if(g.mode==Mode::Title || g.mode==Mode::Finished) act(Action::Demo);
        else act(Action::Auto);
        return;
    }
    if(k==GLFW_KEY_ENTER || k==GLFW_KEY_KP_ENTER) {
        if(g.mode==Mode::Failed) act(Action::Retry);
        else if(g.mode==Mode::Title || g.mode==Mode::Finished) act(Action::Manual);
        return;
    }
    if(k==GLFW_KEY_R) {act(Action::Retry);return;}
    if(!gameplay(g)) return;
    if(k==GLFW_KEY_Q) act(Action::Switch);
    if(k==GLFW_KEY_Z) g.horn();
    if(k==GLFW_KEY_T) g.light();
    if(k==GLFW_KEY_V) g.hud=!g.hud;
    if(k==GLFW_KEY_C || (k>=GLFW_KEY_1 && k<=GLFW_KEY_4)) {
        g.camera=k==GLFW_KEY_C?(g.camera+1)%4:k-GLFW_KEY_1;
        camera.reset();g.message(cameraNames[g.camera],1.f);
    }
}
void Game::pointer(double a,double b) {
    int width,height;glfwGetWindowSize(window,&width,&height);
    if(!width || !height) return;
    ui.mouseX=float(a*UI::width/width);ui.mouseY=float(b*UI::height/height);
    if(dragging && !g.pause && !g.help) camera.orbit(ui.mouseX-lastX,ui.mouseY-lastY);
    lastX=ui.mouseX;lastY=ui.mouseY;
    changed=true;
}
void Game::mouse(int b,int a) {
    if(b==GLFW_MOUSE_BUTTON_LEFT && a==GLFW_RELEASE) dragging=false;
    if(a!=GLFW_PRESS) return;
    if(b==GLFW_MOUSE_BUTTON_RIGHT) {camera.reset();return;}
    if(b!=GLFW_MOUSE_BUTTON_LEFT) return;
    Action action=ui.hit();
    if(action!=Action::None) act(action);
    else if(!g.help && !g.pause && g.mode==Mode::Driving) dragging=true;
}
void Game::bind() {
    glfwSetWindowUserPointer(window,this);
    glfwSetKeyCallback(window,[](GLFWwindow* w,int k,int,int action,int){
        if(action==GLFW_PRESS) app(w).key(k);
    });
    glfwSetMouseButtonCallback(window,[](GLFWwindow* w,int b,int a,int){app(w).mouse(b,a);});
    glfwSetCursorPosCallback(window,[](GLFWwindow* w,double x,double y){app(w).pointer(x,y);});
    glfwSetScrollCallback(window,[](GLFWwindow* w,double,double amount){
        auto& a=app(w);
        if(a.g.mode==Mode::Driving && !a.g.help && !a.g.pause) a.camera.dolly(float(amount));
    });
    glfwSetWindowFocusCallback(window,[](GLFWwindow* w,int focused){
        auto& a=app(w);
        if(!focused && gameplay(a.g) && !a.g.help) {
            a.g.pause=true;a.changed=true;a.dragging=false;
        }
    });
}
void Game::play(const Scene& scene,Renderer& renderer,bool demo,const fs::path& root) {
    SoundDevice sound;
    if(!sound.available()) muted=true;
    if(demo) act(Action::Demo);
    auto* hand=glfwCreateStandardCursor(GLFW_HAND_CURSOR);
    double mx,my;glfwGetCursorPos(window,&mx,&my);pointer(mx,my);
    double last=glfwGetTime(),overlay=-1,accum=0;
    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        int width,height;
        glfwGetFramebufferSize(window,&width,&height);
        if(!width || !height || glfwGetWindowAttrib(window,GLFW_ICONIFIED)) {
            glfwWaitEventsTimeout(.12);last=glfwGetTime();continue;
        }
        double now=glfwGetTime();
        accum+=std::clamp(now-last,0.,.20);
        last=now;
        auto down=[&](int k){return glfwGetKey(window,k)==GLFW_PRESS;};
        Controls input{down(GLFW_KEY_W)||down(GLFW_KEY_UP),down(GLFW_KEY_S)||down(GLFW_KEY_DOWN),down(GLFW_KEY_SPACE)};
        auto before=g.mode;
        while(accum>=Dispatch::dt) {g.step(input);accum-=Dispatch::dt;}
        sound.update(g,muted);
        bool paint=changed || before!=g.mode || (now-overlay>=1./30.);
        if(paint) {overlay=now;changed=false;}
        renderer.render(scene,g,camera.view(g),width,height,ui,muted,paint);
        if(capture) {
            capture=false;
            try {
                auto now=std::chrono::system_clock::now().time_since_epoch();
                auto id=std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
                fs::create_directories(root/"shots");
                captureBMP(root/"shots"/("Qinglan_"+std::to_string(id)+".bmp"),width,height);
                g.message(L"截图已保存到程序旁的 shots 文件夹");
            } catch(const std::exception&) {g.message(L"截图失败，请确认程序所在目录可写");}
        }
        glfwSetCursor(window,ui.hit()!=Action::None?hand:nullptr);
        glfwSwapBuffers(window);
        if(g.pause || g.help || g.mode==Mode::Failed) glfwWaitEventsTimeout(.035);
    }
    glfwSetCursor(window,nullptr);if(hand) glfwDestroyCursor(hand);
}

void Game::check(const Scene& scene,Renderer& renderer) {
    auto test=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    int width,height;glfwGetFramebufferSize(window,&width,&height);
    auto draw=[&](){
        renderer.render(scene,g,camera.view(g),width,height,ui,muted);
        test(glGetError()==GL_NO_ERROR,"OpenGL validation failed");
    };
    draw();
    auto click=[&](float x,float y){pointer(x*width/UI::width,y*height/UI::height);mouse(GLFW_MOUSE_BUTTON_LEFT,GLFW_PRESS);mouse(GLFW_MOUSE_BUTTON_LEFT,GLFW_RELEASE);};
    click(245,507);test(g.mode==Mode::Driving && !g.autoDrive,"manual start");
    draw();click(1300,97);test(g.branch==0,"mouse turnout");
    key(GLFW_KEY_P);draw();test(g.pause,"pause");
    click(660,435);draw();test(g.pause && g.help,"manual page");
    key(GLFW_KEY_ESCAPE);draw();click(680,351);test(!g.pause && !g.help,"resume");
    for(int i=0;i<4;i++) {key(GLFW_KEY_1+i);test(g.camera==i,"camera");draw();}
    key(GLFW_KEY_V);draw();test(ui.hit()==Action::None,"HUD input");
    key(GLFW_KEY_M);test(muted,"mute");
    key(GLFW_KEY_T);test(g.nightTarget>.5f,"sunset");
    key(GLFW_KEY_TAB);draw();click(241,584);
    test(g.autoDrive && g.mode==Mode::Driving,"demo");
    key(GLFW_KEY_Z);
    test(g.whistle>1,"whistle");
    double begin=glfwGetTime();
    int frames=0;
    for(;frames<230 && g.mode!=Mode::Finished;frames++) {
        for(int i=0;i<60;i++) g.step({});
        draw();
        glfwPollEvents();
    }
    glFinish();
    test(g.mode==Mode::Finished && g.total()>=285,"end screen");
    std::cerr<<"PASS: keyboard, pointer, menus, 4 cameras, switch, display, end screen. "
             <<frames<<" frames, "<<frames/(glfwGetTime()-begin)<<" fps at "<<width<<"x"<<height<<" (uncapped)\n";
}
