#include "lighting.hpp"
#include "exhibit.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {
struct Light {
    glm::vec3 position, color;
    float power;
    glm::vec3 axis{0,-1,0};
    glm::vec2 degrees{0};
    glm::vec2 falloff{.14f,.075f};
};
using Rig = std::array<Light,4>;

Rig layout(const Exhibit& e) {
    if (e.type!="silk") {
        bool bell = e.type=="bronze";
        return {{
            {bell ? glm::vec3(-2.85,1.85,2.65) : glm::vec3(-2.25,2.15,3.1),
             {1,.955,.90},bell ? 2.45f : 2.15f},
            {{2.65,.45,2.6},{.89,.95,1},bell ? .97f : 1.04f},
            {{2.45,1.25,-1.65},{.91,.96,1},bell ? 1.62f : 1.42f},
            {{0,3.25,.65},{1,.98,.94},bell ? 1.05f : .92f,
             glm::normalize(glm::vec3(0,-3.25,-.65)),{10,23}}
        }};
    }
    // 以未旋转的展品半宽、半高确定世界空间光锥，旋转时灯位保持固定。
    glm::vec3 half = glm::abs(glm::mat3(e.transform)*((e.high-e.low)*.5f));
    float w=half.x, h=half.y;
    Rig rig{};
    for (int i=0;i<4;i++) {
        bool wide=i==3;
        float x=(i==0 ? -.70f : i==1 ? .70f : 0.f)*w;
        float y=.34f*w+.48f*h;
        float z=(wide ? 2.15f : 1.32f)*w+.6f*h;
        glm::vec3 offset(0,y,z);
        float d=glm::length(offset);
        float inner=wide ? 1.05f*w : .105f*w+.25f*h;
        float outer=wide ? 1.45f*w+.5f*h : .505f*w+.16f*h;
        rig[i]={{x,y,z-half.z},{1,.993f,.98f},wide ? .47f : (i==2 ? .82f : .89f),
                -offset/d,glm::degrees(glm::atan(glm::vec2(inner,outer)/d)),
                {.12f/d,.18f/(d*d)}};
    }
    return rig;
}
}

bool Lighting::key(int key) {
    constexpr std::array<bool,4> solo{true,false,false,false};
    if (key>=GLFW_KEY_1 && key<=GLFW_KEY_4) {
        auto& on=enabled[key-GLFW_KEY_1];
        on=!on;
    } else if (key==GLFW_KEY_0) enabled.fill(false);
    else if (key==GLFW_KEY_L) { enabled.fill(true); level=10; }
    else if (key==GLFW_KEY_B) {
        if (enabled==solo) enabled.fill(true);
        else enabled=solo;
    } else if (key==GLFW_KEY_LEFT_BRACKET) level=std::max(2,level-1);
    else if (key==GLFW_KEY_RIGHT_BRACKET) level=std::min(20,level+1);
    else return false;
    for (int i=0;i<4;i++) std::cout << i+1 << (enabled[i] ? " 开  " : " 关  ");
    std::cout << "直接光 " << level*10 << "%" << std::endl;
    return true;
}

std::u32string Lighting::status() const {
    std::u32string text;
    for(int i=0;i<4;i++) {
        text+=char32_t(U'1'+i);
        text+=enabled[i]?U" 开    ":U" 关    ";
    }
    text+=U"直接光 ";
    for(char c:std::to_string(level*10)) text+=c;
    return text+U"%";
}

void Lighting::upload(unsigned program,const Exhibit& e,bool verify) const {
    auto rig=layout(e);
    for (int i=0;i<4;i++) {
        auto prefix="lights["+std::to_string(i)+"].";
        auto loc=[&](const char* field){return glGetUniformLocation(program,(prefix+field).c_str());};
        const auto& l=rig[i];
        float power=enabled[i] ? l.power*level*.1f : 0.f;
        auto cone=glm::cos(glm::radians(l.degrees));
        glUniform3fv(loc("position"),1,glm::value_ptr(l.position));
        glUniform3fv(loc("tint"),1,glm::value_ptr(l.color));
        glUniform3fv(loc("axis"),1,glm::value_ptr(l.axis));
        glUniform2fv(loc("cone"),1,glm::value_ptr(cone));
        glUniform2fv(loc("falloff"),1,glm::value_ptr(l.falloff));
        glUniform1f(loc("power"),power);
        if (verify) {
            glm::vec3 p;
            float actual;
            glGetUniformfv(program,loc("position"),glm::value_ptr(p));
            glGetUniformfv(program,loc("power"),&actual);
            if (p!=l.position || actual!=power) throw std::runtime_error("灯光 uniform 不符");
            if (enabled==std::array<bool,4>{true,true,true,true})
                std::cout<<"Lamp "<<i+1<<" "<<p.x<<" "<<p.y<<" "<<p.z<<" power "<<actual
                         <<" cone "<<l.degrees.x<<" "<<l.degrees.y<<" attenuation "
                         <<l.falloff.x<<" "<<l.falloff.y<<'\n';
        }
    }
}
