#pragma once

#include <glm/glm.hpp>

// 以模型为中心的轨道相机：
//   * 旋转：左键拖动，相机绕 target 做球面运动；
//   * 平移：右键/中键拖动，在相机平面内移动 target；
//   * 缩放：滚轮，沿视线方向推拉相机。
// 只负责产生视图/投影矩阵，不依赖窗口系统与输入库，便于单独测试。
class OrbitCamera {
public:
    OrbitCamera();

    // 按模型包围球重置：看向 center，并把初始距离设为刚好完整容纳模型。
    void reset(const glm::vec3& center, float radius);

    // 拖动像素增量（右/下为正）。
    void orbit(double deltaX, double deltaY);

    // 平移像素增量；viewportHeight 用于把像素换算成 world 单位。
    void pan(double deltaX, double deltaY, int viewportHeight);

    // 滚轮缩放；yOffset > 0 表示向前滚动（拉近）。
    void zoom(double yOffset);

    glm::vec3 position() const;
    glm::vec3 target() const { return mTarget; }
    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspect) const;

    float yaw() const { return mYaw; }
    float pitch() const { return mPitch; }
    float distance() const { return mDistance; }
    float fovDegrees() const { return mFovDegrees; }

private:
    glm::vec3 mTarget{0.0f, 1.0f, 0.0f};
    float mYaw = 0.55f;      // 弧度，绕 Y 轴；0 表示相机位于 +Z 方向
    float mPitch = 0.24f;    // 弧度，抬高为正
    float mDistance = 4.8f;
    float mMinDistance = 0.4f;
    float mMaxDistance = 30.0f;
    float mFovDegrees = 45.0f;
};
