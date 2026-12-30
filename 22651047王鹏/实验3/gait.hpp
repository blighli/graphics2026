#pragma once
#include "math.hpp"

namespace walking {
using namespace math;

// 摆动只发生在 XY 平面，三根转轴都平行于 Z，保留模型原有的前后错位。
struct Leg {
    Mat4 upper, lower, foot;
    Vec3 sole;

    static Mat4 align(Vec3 a, Vec3 b, Vec3 newA, Vec3 newB) {
        Vec3 u = b - a, v = newB - newA;
        float angle = std::atan2(cross(u, v).z, u.x * v.x + u.y * v.y);
        return translate(newA) * rotateZ(angle) * translate(a * -1);
    }

    void solve(float side, float end, const Mat4 &body, float stepX, float lift) {
        const Vec3 hip{side * 2.7f, 3.95f, end * 1.65f};
        const Vec3 knee{side * 4.47f, 2.4f, end * 2.52f};
        const Vec3 ankle{side * 4.04f, .58f, end * 2.85f};
        Vec3 a = transformPoint(body, hip), c = ankle + Vec3{stepX, lift, 0};

        // 髋、踝分别作圆心，两段杆的投影长度作半径。取向外弯的交点作膝。
        auto length2 = [](Vec3 v) { return v.x * v.x + v.y * v.y; };
        float l1 = length2(knee - hip), l2 = length2(ankle - knee);
        Vec3 axis{c.x - a.x, c.y - a.y, 0};
        float d = std::sqrt(length2(axis));
        float along = (l1 - l2 + d * d) / (2 * d);
        float outward = std::sqrt(std::max(0.f, l1 - along * along));
        Vec3 b = a + axis * (along / d) + Vec3{-axis.y, axis.x, 0} * (side * outward / d);
        b.z = knee.z;
        upper = align(hip, knee, a, b);
        lower = align(knee, ankle, b, c);
        foot = translate({stepX, lift, 0});
        sole = {c.x, lift, c.z};
    }
};

struct Pose {
    float x = 0;
    Mat4 body = Mat4::identity();
    std::array<Leg, 4> legs{}; // FL、FR、BL、BR
};

struct Gait {
    // 一程 11 拍，端点停留 2 拍。第一拍匀加速，最后一拍匀减速。
    static constexpr int travel = 11, halfCycle = travel + 2;
    static constexpr float step = .88f;
    static constexpr double secondsPerBeat = .8;
    double beat = travel * .5;
    bool enabled = true;

    static float position(float t) {
        float phase = std::fmod(t + 2 * halfCycle, 2.f * halfCycle);
        float dir = phase < halfCycle ? 1.f : -1.f;
        float u = std::clamp(phase - (dir < 0 ? halfCycle : 0), 0.f, float(travel));
        float start = std::max(1 - u, 0.f), end = std::max(u - (travel - 1), 0.f);
        return dir * step * (u - travel * .5f + .5f * (start * start - end * end));
    }

    void advance(float dt) {
        double next = beat + dt / secondsPerBeat;
        if (!enabled) {
            // 收步时让摆动中的脚落地，不在空中悬停。
            double center = std::floor(beat + .5);
            if (std::abs(beat - center) >= .44)
                return;
            next = std::min(next, center + .5);
        }
        beat = std::fmod(next, 2. * halfCycle);
    }

    Pose sample() const {
        int k = int(std::floor(beat + .5));
        float phase = float(beat - k);
        float from = position(k - 1), to = position(k + 1);
        float strength = std::sqrt(std::abs(to - from) / (2 * step));
        float pair = k % 2 == 0 ? 1.f : -1.f;
        float wave = .5f + .5f * std::cos(2 * pi * phase);
        float rise = strength * wave;
        Pose pose;
        pose.x = position(float(beat));
        pose.body = translate({pose.x, 3.95f + .095f * rise, 0}) *
                    rotateZ(pair * .013f * rise) * translate({0, -3.95f, 0});
        for (int i = 0; i < 4; ++i) {
            float side = (i % 2 == 0) ? -1.f : 1.f, end = i < 2 ? 1.f : -1.f;
            // 对角交替。支撑脚锁在上一拍的落点，摆动脚先抬起再向下一落点迈进。
            float x = position(k), lift = 0;
            if (side * end == pair) {
                float u = std::clamp((phase + .4f + end * .04f) / .8f, 0.f, 1.f);
                float ease = u * u * u * (10 + u * (-15 + 6 * u));
                float arc = 4 * u * (1 - u);
                x = from + (to - from) * ease;
                lift = .56f * strength * arc * arc;
            }
            pose.legs[i].solve(side, end, pose.body, x, lift);
        }
        return pose;
    }
};
} // namespace walking
