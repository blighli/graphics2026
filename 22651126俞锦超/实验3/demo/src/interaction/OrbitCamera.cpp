#include "interaction/OrbitCamera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace {
constexpr float kOrbitSpeed = 0.006f;   // 弧度 / 像素
constexpr float kPitchMin = 0.06f;      // 约 3.4°，避免相机钻到地面以下
constexpr float kPitchMax = 1.45f;      // 约 83°
constexpr float kTwoPi = 6.28318530718f;

// 平移范围限制：避免把模型拖出视野后找不回来。
constexpr float kTargetLimitXZ = 10.0f;
constexpr float kTargetMinY = 0.0f;
constexpr float kTargetMaxY = 6.0f;
}  // namespace

OrbitCamera::OrbitCamera() = default;

void OrbitCamera::reset(const glm::vec3& center, float radius) {
    const float safeRadius = std::max(radius, 0.1f);
    mTarget = center;
    mYaw = 0.55f;    // 偏向模型右前方约 31°，能同时看到正面与侧面明暗
    mPitch = 0.24f;  // 约 14°，略高于模型中心
    // 用包围球估算能完整容纳模型的观察距离：r / sin(fov/2) 再留 15% 余量。
    const float halfFov = glm::radians(mFovDegrees * 0.5f);
    mDistance = safeRadius / std::sin(halfFov) * 1.15f;
    mMinDistance = std::max(0.25f, safeRadius * 0.35f);
    mMaxDistance = std::max(14.0f, safeRadius * 14.0f);
}

void OrbitCamera::orbit(double deltaX, double deltaY) {
    mYaw -= static_cast<float>(deltaX) * kOrbitSpeed;
    mPitch += static_cast<float>(deltaY) * kOrbitSpeed;
    mPitch = std::clamp(mPitch, kPitchMin, kPitchMax);

    // 保持 yaw 在 [-2pi, 2pi] 内，避免长时间拖动导致数值过大。
    if (mYaw > kTwoPi) {
        mYaw -= kTwoPi;
    } else if (mYaw < -kTwoPi) {
        mYaw += kTwoPi;
    }
}

void OrbitCamera::pan(double deltaX, double deltaY, int viewportHeight) {
    if (viewportHeight <= 0) {
        return;
    }
    // 在 target 所在深度处，1 像素对应的世界长度。
    const float worldPerPixel = 2.0f * mDistance *
                                std::tan(glm::radians(mFovDegrees * 0.5f)) /
                                static_cast<float>(viewportHeight);

    const glm::vec3 forward = glm::normalize(mTarget - position());
    const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
    const glm::vec3 up = glm::cross(right, forward);

    // 拖动鼠标向右：内容跟着向右移动 => 相机与 target 向左移动。
    // 拖动鼠标向下：内容跟着向下移动 => target 向上移动。
    mTarget -= right * static_cast<float>(deltaX) * worldPerPixel;
    mTarget += up * static_cast<float>(deltaY) * worldPerPixel;
    mTarget.x = std::clamp(mTarget.x, -kTargetLimitXZ, kTargetLimitXZ);
    mTarget.z = std::clamp(mTarget.z, -kTargetLimitXZ, kTargetLimitXZ);
    mTarget.y = std::clamp(mTarget.y, kTargetMinY, kTargetMaxY);
}

void OrbitCamera::zoom(double yOffset) {
    // 指数缩放：每次滚动按固定比例改变距离，速度感更均匀。
    mDistance *= static_cast<float>(std::pow(0.88, yOffset));
    mDistance = std::clamp(mDistance, mMinDistance, mMaxDistance);
}

glm::vec3 OrbitCamera::position() const {
    const float cp = std::cos(mPitch);
    const glm::vec3 offset(
        std::sin(mYaw) * cp,
        std::sin(mPitch),
        std::cos(mYaw) * cp);
    return mTarget + offset * mDistance;
}

glm::mat4 OrbitCamera::viewMatrix() const {
    return glm::lookAt(position(), mTarget, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 OrbitCamera::projectionMatrix(float aspect) const {
    const float safeAspect = aspect > 0.0f ? aspect : 1.0f;
    return glm::perspective(glm::radians(mFovDegrees), safeAspect, 0.05f, 120.0f);
}
