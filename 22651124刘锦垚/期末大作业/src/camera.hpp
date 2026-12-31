#pragma once
#include "scene.hpp"

struct View {
    Vec3 eye,aim;
    float fov;
};

struct Camera {
    float yaw=0,pitch=0,zoom=1;
    void reset() { yaw=pitch=0; zoom=1; }
    void orbit(float dx,float dy) {
        yaw+=.0065f*dx; pitch=std::clamp(pitch+.005f*dy,-.65f,1.28f);
    }
    void dolly(float amount) { zoom=std::clamp(zoom*std::pow(.87f,amount),.38f,2.9f); }
    View view(const Dispatch& g) const;
};
inline constexpr const wchar_t* cameraNames[]={L"跟随",L"车后",L"司机",L"鸟瞰"};
