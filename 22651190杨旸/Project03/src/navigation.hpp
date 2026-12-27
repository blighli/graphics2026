#pragma once
#include <glm/glm.hpp>
struct Rect {
    float x,y,w,h;
    bool contains(glm::vec2 p) const {return p.x>=x && p.y>=y && p.x<=x+w && p.y<=y+h;}
    glm::vec2 at(glm::vec2 p) const {return (p-glm::vec2(x,y))/glm::vec2(w,h);}
};

// 界面坐标从左上角起，OpenGL 视口单独换算到底部原点。
struct Layout {
    float unit,w,h,aspect;
    int vx,vy,vw,vh;
    Rect bar,button;
    float info;
    Layout(int width,int height,bool scroll,bool clean,float reveal=0);
    glm::vec2 cursor(double x,double y,int ww,int wh) const;
    int arrow(glm::vec2 p) const;
};

struct ScrollMap {
    static constexpr float detail=7994.f/39974.f;
    float fraction;
    glm::vec2 size,span;
    ScrollMap(bool full,glm::vec2 surface,float planeDistance,float fov,float aspect);
    glm::vec2 center(glm::vec2 target) const;
    glm::vec2 target(glm::vec2 center) const;
    Rect window(glm::vec2 target) const;
    float matchingZoom(const ScrollMap& next) const;
};
void checkNavigation();
