#pragma once
#include "camera.hpp"
#include <cstdint>

enum class Action { None,Manual,Demo,Resume,Home,Retry,Help,Switch,Auto,Mute,Pause };
struct Region {
    float x,y,width,height;
    Action action;
    bool contains(float a,float b) const {return a>=x && a<x+width && b>=y && b<y+height;}
};

class UI {
    std::uintptr_t token=0;
    std::vector<Region> hits;
public:
    static constexpr int width=1440,height=810;
    std::vector<unsigned char> rgba;
    float mouseX=-1,mouseY=-1;
    UI();
    ~UI();
    UI(const UI&)=delete;
    UI& operator=(const UI&)=delete;
    std::vector<unsigned char> signs() const;
    bool paint(const Dispatch&,bool muted);
    Action hit() const;
};
