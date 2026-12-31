#pragma once
#include "math3d.hpp"
#include <string>

// 对应 tools/build_model.py 的轮轴。每个变换以模型文件中的坐标为基准。
namespace motion {
constexpr float radius = .835f, small = .43f, crank = .32f, rod = 3.38f;
constexpr float drivers[] = {-1.20f, .62f, 2.44f}, trucks[] = {-4.28f, -3.26f, 4.08f};
constexpr Vec3 hub{drivers[1], .4f+radius, 0};

inline Mat4 transform(const std::string& group, float phase) {
    if (group.size()==7 && group.compare(0,6,"Driver")==0 && group[6]>='0' && group[6]<='2') {
        return aroundZ({drivers[group[6]-'0'], hub.y, 0}, phase);
    }
    if (group.size()==6 && group.compare(0,5,"Truck")==0 && group[5]>='0' && group[5]<='2') {
        return aroundZ({trucks[group[5]-'0'], .4f+small, 0}, phase * radius / small);
    }
    if (group.empty() || (group.back()!='A' && group.back()!='B')) return {};
    // 两侧曲柄错开四分之一周。连杆的车轮端在圆上，滑块端限于水平线。
    float angle = phase + (group.back()=='B' ? pi*.5f : 0.f);
    Vec3 pin{crank*std::cos(angle), crank*std::sin(angle), 0};
    if (group=="CouplerA" || group=="CouplerB") return translate(pin);
    if (group=="RodA" || group=="RodB")
        return translate(pin) * aroundZ(hub, std::asin(pin.y / rod));
    if (group=="SlideA" || group=="SlideB")
        return translate({pin.x + rod - std::sqrt(rod*rod-pin.y*pin.y), 0, 0});
    return {};
}
} // namespace motion
