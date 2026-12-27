#pragma once
#include <glm/glm.hpp>
struct GLFWwindow;
struct Interaction;
struct WalkCamera {
    glm::vec3 position{0,1.6f,5.6f};
    float yaw=0, pitch=-.025f;
    bool captured=false, first=true;
    double lastX=0,lastY=0;
    glm::mat4 view() const;
    void resetEntrance(float aspect,const Interaction&);
    void capture(GLFWwindow*,bool);
    void mouse(double,double);
    void move(glm::vec2 input,float metres);
    void update(GLFWwindow*,float dt);
    void lookAt(glm::vec3 from,glm::vec3 target);
};
void checkWalk();
