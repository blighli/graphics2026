#pragma once
#include "math3d.hpp"
#include <vector>

// 线路以米为单位，起点在两支线的汇合处。局部 -X 是机车前进方向。
struct RailPose {
    Vec3 pos, forward;
    Vec3 left() const { return cross(Y, forward); }
    Mat4 matrix() const { return basis(pos,-forward,Y,left()); }
};

class Rail {
public:
    static constexpr float curveR=44, straight=200, lead=27;
    static constexpr float halfTurn=pi*curveR;
    static constexpr float south=lead+halfTurn;
    static constexpr float depot=south+35;
    static constexpr float fork=2*(lead+halfTurn)+straight;
    static constexpr float offset=15;
    Rail();
    float branchLength() const { return arc.back(); }
    float length() const { return fork+branchLength(); }
    float stop() const { return fork+branchLength()*.5f; }
    float wrap(double s) const;
    RailPose at(double s,int branch) const;
    RailPose vehicle(double s,int branch,float halfBase) const;
    static float forkOffset(float x);
    static float clearance(float x,float z);
private:
    static constexpr int samples=2048;
    std::vector<float> arc;
    float branchX(float meters) const;
};
