#pragma once
#include "renderer.hpp"
#include "sound.hpp"

class Game {
    GLFWwindow* window;
    UI& ui;
    int x=0,y=0,w=1280,h=720;
    bool dragging=false,fullscreen=false,changed=true,capture=false;
    float lastX=0,lastY=0;
    void screenMode();
    void bind();
    void pointer(double x,double y);
public:
    bool muted=false;
    Dispatch g;
    Camera camera;
    Game(GLFWwindow* window,UI& ui,const Rail& rail);
    void act(Action a);
    void key(int code);
    void mouse(int button,int action);
    void play(const Scene& scene,Renderer& renderer,bool demo,const fs::path& root);
    void check(const Scene& scene,Renderer& renderer);
};
