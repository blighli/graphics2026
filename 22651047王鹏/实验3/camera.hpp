#pragma once
#include "gl_api.hpp"
#include "math.hpp"
using namespace math;
struct Camera {
    float yaw = .345f, pitch = .003f, distance = 28.8f;
    Vec3 focus{0, 6.82f, 0}, eye{}, forward{}, right{}, up{};
    float subjectX = 0;
    bool freeView = false;
    float vertical = .348f, horizontal = .56f;
    float pendingYaw = 0, pendingPitch = 0;
    void updateAxes() {
        forward = {-std::sin(yaw) * std::cos(pitch), -std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
        right = unit(cross(forward, {0, 1, 0}));
        up = cross(right, forward);
    }
    Vec3 orbitTarget() const {
        // 全景展示整条路线。拉近或从侧面看时逐渐跟随，避免腿走出画面。
        float close = (28.f - distance) / 12.f;
        float side = std::abs(std::sin(yaw)) - .36f;
        float t = std::clamp(std::max(close, side), 0.f, 1.f);
        return focus + Vec3{subjectX * t * t * (3 - 2 * t), 0, 0};
    }
    Mat4 update(int width, int height) {
        float aspect = float(width) / height;
        vertical = .348f * std::max(1.f, 1.24f / aspect);
        horizontal = vertical * aspect;
        updateAxes();
        if (!freeView)
            eye = orbitTarget() - forward * distance;
        return perspective(2 * std::atan(vertical), aspect, .12, 180) * lookAt(eye, eye + forward);
    }
    void turn(float dx, float dy) {
        if (freeView) {
            // 漫游时累计相对位移，同一帧中来回跳动的输入可以互相抵消。
            constexpr float sensitivity = .0015f;
            pendingYaw -= dx * sensitivity;
            pendingPitch = std::clamp(pendingPitch + dy * sensitivity, -1.5f - pitch, 1.5f - pitch);
            return;
        }
        yaw -= dx * .005f;
        pitch = std::clamp(pitch + dy * .005f, -1.5f, 1.5f);
        updateAxes();
    }
    void clearMouseMotion() { pendingYaw = pendingPitch = 0; }
    void applyMouseMotion(float dt) {
        // 按实际帧间隔平滑约 16 ms，保留总转角，不随鼠标报告率改变灵敏度。
        float fraction = 1.f - std::exp(-dt / .016f);
        float dx = pendingYaw * fraction, dy = pendingPitch * fraction;
        pendingYaw -= dx;
        pendingPitch -= dy;
        yaw += dx;
        pitch = std::clamp(pitch + dy, -1.5f, 1.5f);
        updateAxes();
    }
    void pan(float dx, float dy, int h) {
        focus = focus + (right * (-dx) + up * dy) * (2 * distance * vertical / std::max(1, h));
    }
    void switchMode() {
        clearMouseMotion();
        // 从漫游返回时，以原观察中心重新建立环绕轨道。
        if (freeView) {
            Vec3 target = orbitTarget();
            Vec3 offset = eye - target;
            float len = std::sqrt(dot(offset, offset));
            distance = std::clamp(len, 2.f, 64.f);
            if (len > .0001f) {
                yaw = std::atan2(offset.x, offset.z);
                pitch = std::clamp(std::asin(std::clamp(offset.y / len, -1.f, 1.f)), -1.5f, 1.5f);
            }
            // 漫游后距离和方向可能变化，补偿跟随比例变化引起的横向跳动。
            focus.x += target.x - orbitTarget().x;
        }
        freeView = !freeView;
    }
    void walk(GLFWwindow *w, float dt) {
        auto key = [w](int k) { return glfwGetKey(w, k) == GLFW_PRESS; };
        Vec3 d = forward * float(key(GLFW_KEY_W) - key(GLFW_KEY_S)) +
                 right * float(key(GLFW_KEY_D) - key(GLFW_KEY_A));
        d.y += float(key(GLFW_KEY_E) - key(GLFW_KEY_Q));
        eye = eye + unit(d) * dt * (key(GLFW_KEY_LEFT_SHIFT) ? 12.f : 5.7f);
    }
};
