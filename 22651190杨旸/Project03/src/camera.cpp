#include "camera.hpp"
#include "gallery.hpp"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <stdexcept>

glm::mat4 WalkCamera::view() const {
    glm::vec3 forward(sin(yaw)*cos(pitch),sin(pitch),-cos(yaw)*cos(pitch));
    return glm::lookAt(position,position+forward,{0,1,0});
}

void WalkCamera::lookAt(glm::vec3 from,glm::vec3 target) {
    position=from;
    auto d=glm::normalize(target-from);
    pitch=asin(d.y);
    yaw=atan2(d.x,-d.z);
    first=true;
}

void WalkCamera::resetEntrance(float aspect,const Interaction& scene) {
    bool active=captured;
    *this=WalkCamera{};
    captured=active;
    if(aspect<=0 || aspect>=1.6f) return;
    // 在入口朝向下，由最近的包围盒角点反推距离。保留两侧留白及后墙碰撞余量。
    float tangent=std::tan(glm::radians(hallFov*.5f))*aspect*.88f;
    for(const auto& b:scene.boxes) {
        float x=std::max(std::abs(b.low.x),std::abs(b.high.x));
        float z=b.high.z+(x/tangent-(b.high.y-position.y)*std::sin(pitch))/std::cos(pitch);
        position.z=std::clamp(z,position.z,6.68f);
    }
}

void WalkCamera::capture(GLFWwindow* window,bool on) {
    captured=on && glfwGetWindowAttrib(window,GLFW_FOCUSED);
    first=true;
    glfwSetInputMode(window,GLFW_CURSOR,captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    first=true;
}

void WalkCamera::mouse(double x,double y) {
    if (!captured) return;
    if (!first) {
        yaw+=float(x-lastX)*.0023f;
        pitch=std::clamp(pitch-float(y-lastY)*.0023f,-glm::radians(85.f),glm::radians(85.f));
    }
    lastX=x; lastY=y; first=false;
}

void WalkCamera::move(glm::vec2 input,float metres) {
    if (glm::length(input)==0) return;
    // 只使用水平朝向。小步分轴碰撞允许沿展台边缘滑动。
    int steps=std::max(1,int(ceil(metres/.08f)));
    auto v=glm::normalize(input)*(metres/steps);
    float dx=v.x*cos(yaw)+v.y*sin(yaw), dz=v.x*sin(yaw)-v.y*cos(yaw);
    auto free=[](float x,float z) {
        return std::abs(std::abs(x)-standX)>=standHalf+.23f || std::abs(z)>=standHalf+.23f;
    };
    for (int i=0;i<steps;i++) {
        float x=std::clamp(position.x+dx,-5.68f,5.68f);
        if (free(x,position.z)) position.x=x;
        float z=std::clamp(position.z+dz,-6.30f,6.68f);
        if (free(position.x,z)) position.z=z;
    }
}

namespace {
void keyboardStep(WalkCamera& camera,glm::vec2 input,bool fast,float dt) {
    camera.move(input,dt*(fast ? 4.f : 2.2f));
}
}

void WalkCamera::update(GLFWwindow* w,float dt) {
    if (!captured) return;
    auto down=[&](int key){return glfwGetKey(w,key)==GLFW_PRESS;};
    glm::vec2 input(down(GLFW_KEY_D)-down(GLFW_KEY_A),down(GLFW_KEY_W)-down(GLFW_KEY_S));
    keyboardStep(*this,input,down(GLFW_KEY_LEFT_SHIFT)||down(GLFW_KEY_RIGHT_SHIFT),dt);
}

void checkWalk() {
    auto check=[](bool ok){if (!ok) throw std::runtime_error("漫游测试失败");};
    WalkCamera c;
    for(auto dir:{glm::vec2(0,1),glm::vec2(0,-1),glm::vec2(-1,0),glm::vec2(1,0)}) {
        WalkCamera normal,fast;
        keyboardStep(normal,dir,false,.1f);
        keyboardStep(fast,dir,true,.1f);
        check(std::abs(glm::distance(c.position,normal.position)-.22f)<.0001f);
        check(std::abs(glm::distance(c.position,fast.position)-.40f)<.0001f);
    }
    c.captured=true;
    c.mouse(100,100); c.mouse(100,-10000);
    check(std::abs(c.pitch-glm::radians(85.f))<.001f);
    c.move({0,1},2.2f);
    check(std::abs(c.position.z-3.4f)<.001f && c.position.y==1.6f);
    c.move({0,1},20); check(c.position.z==-6.30f);
    c.move({0,-1},20); check(c.position.z==6.68f);
    for (float sign:{-1.f,1.f}) {
        c.position={sign*standX,1.6f,4};
        c.move({0,1},12); check(c.position.z>=standHalf+.23f && c.position.z<1.16f);
        c.position={0,1.6f,0};
        c.move({sign,0},12); check(std::abs(c.position.x)<standX-standHalf);
        c.position.z=4; c.move({sign,0},12); check(c.position.x==sign*5.68f);
    }
}
