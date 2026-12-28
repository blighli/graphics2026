#pragma once

#include "interaction/OrbitCamera.h"
#include "interaction/WalkCamera.h"

#include <glm/glm.hpp>

#include <array>

// 视点浏览模式。
enum class ViewMode : int {
    Orbit = 0,  // 以模型为中心：旋转 / 平移 / 缩放
    Walk = 1,   // 以视点为中心：第一人称漫游
};

// 交互控制器：统一接收鼠标/键盘事件，按当前浏览模式分发给 OrbitCamera 或 WalkCamera。
// 事件参数沿用 GLFW 的整型编码（按键码、鼠标键、PRESS/RELEASE），
// 但相机数学类本身不依赖 GLFW；main.cpp 只负责把回调转发进来。
class InteractionController {
public:
    InteractionController();

    void setMode(ViewMode mode);
    ViewMode mode() const { return mMode; }

    // ---- 输入事件（由 main.cpp 的 GLFW 回调转发）----
    void onMouseButton(int button, int action);
    void onCursorPos(double x, double y);
    void onScroll(double yOffset);
    void onKey(int key, int action);

    // 每帧调用：根据按下的移动键更新第一人称相机位置（dt 为秒）。
    void update(float dt);

    // 视口高度变化时更新（轨道平移的像素→世界换算需要）。
    void setViewportHeight(int height) { mViewportHeight = height; }

    // ---- 视角重置 ----
    void resetActiveView(const glm::vec3& modelCenter, float modelRadius);
    void resetAllViews(const glm::vec3& modelCenter, float modelRadius);

    // ---- 当前生效相机的统一查询接口 ----
    glm::vec3 position() const;
    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspect) const;

    OrbitCamera& orbitCamera() { return mOrbit; }
    const OrbitCamera& orbitCamera() const { return mOrbit; }
    WalkCamera& walkCamera() { return mWalk; }
    const WalkCamera& walkCamera() const { return mWalk; }

private:
    enum class DragMode {
        None,
        Orbit,  // 左键：绕模型旋转
        Pan,    // 右键/中键：平移模型中心
        Look,   // 漫游模式：环视
    };

    bool isKeyDown(int key) const;
    void setKeyDown(int key, bool down);

    OrbitCamera mOrbit;
    WalkCamera mWalk;
    ViewMode mMode = ViewMode::Orbit;
    DragMode mDrag = DragMode::None;

    int mViewportHeight = 720;
    double mLastX = 0.0;
    double mLastY = 0.0;

    // GLFW 按键码范围 0..~400，这里用固定数组记录按下状态。
    static constexpr int kMaxTrackedKeys = 512;
    std::array<bool, kMaxTrackedKeys> mKeyDown{};
};
