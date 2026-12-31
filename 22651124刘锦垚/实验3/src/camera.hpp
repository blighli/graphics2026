#pragma once
#include "model.hpp"

struct Camera {
    Vec3 eye;
    float yaw = 0, pitch = 0, distance = 10, fovy = radians(33);
    bool fly = false;
    float panX = 0, panY = 0;

    Vec3 forward() const {
        return {-std::sin(yaw)*std::cos(pitch), -std::sin(pitch), -std::cos(yaw)*std::cos(pitch)};
    }
    Vec3 right() const { return {std::cos(yaw), 0, -std::sin(yaw)}; }
    Vec3 up() const { return cross(right(), forward()); }
    Vec3 offset() const { return right()*panX + up()*panY; }
    Vec3 target() const { return eye + forward()*distance - offset(); }
    Mat4 view() const { return lookAt(eye, eye+forward()); }
    Mat4 project(float aspect) const { return perspective(fovy, aspect, .018f, 180.f); }

    void aim(Vec3 pos, Vec3 point, float angle, bool walking) {
        Vec3 v = unit(point-pos);
        yaw = std::atan2(-v.x, -v.z);
        pitch = -std::asin(std::clamp(v.y, -.9999f, .9999f));
        distance = length(point-pos);
        eye = pos;
        panX = panY = 0;
        fovy = radians(angle);
        fly = walking;
    }

    void home(const Model& m, float aspect, float horizontal=-41, float elevation=14) {
        fly = false;
        yaw = radians(horizontal);
        pitch = radians(elevation);
        fovy = radians(29);
        // 将每个顶点代入视锥左右、上下四个平面，求能完整容纳模型的最小视距。
        // 将构图偏移量与旋转中心分开，近处的车头不会被透视投影挤出画面。
        Vec3 f = forward(), r = right(), u = up();
        float sy = std::tan(fovy*.5f)*.872f, sx = sy*aspect;
        float left = 0, rightmost = 0, top = 0, bottom = 0;
        for (const auto& vertex : m.vertices) {
            Vec3 p = m.world(vertex.position);
            float x = dot(p,r), y = dot(p,u), depth = dot(p,f);
            left = std::min(left, x+sx*depth);
            rightmost = std::max(rightmost, x-sx*depth);
            bottom = std::min(bottom, y+sy*depth);
            top = std::max(top, y-sy*depth);
        }
        panX = .5f*(left+rightmost);
        panY = .5f*(bottom+top);
        distance = std::max({1.f, (rightmost-left)/(2.f*sx), (top-bottom)/(2.f*sy)});
        eye = offset() - f*distance;
    }

    // 两种模式都保留相同的眼睛位置与朝向，切换时不用重建相机。
    void turn(float dx, float dy) {
        Vec3 center = target();
        yaw -= dx*.0052f;
        pitch = std::clamp(pitch + dy*.0052f, -1.54f, 1.54f);
        if (!fly) eye = center + offset() - forward()*distance;
    }
    void pan(float dx, float dy, float height) {
        float units = 2*distance*std::tan(.5f*fovy)/std::max(height, 1.f);
        panX -= dx*units;
        panY += dy*units;
        eye = eye + (right()*-dx + up()*dy)*units;
    }
    void zoom(float steps) {
        if (fly) {
            eye = eye + forward()*(steps*.17f);
        } else {
            Vec3 center = target() + offset();
            distance = std::clamp(distance*std::exp(-.125f*steps), .1f, 100.f);
            eye = center - forward()*distance;
        }
    }
    void walk(Vec3 input, float amount) {
        Vec3 direction = right()*input.x + Vec3{0,input.y,0} + forward()*input.z;
        if (length(direction) > 0) eye = eye + unit(direction)*amount;
    }
};
