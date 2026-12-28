#include "interaction/WalkCamera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace {
constexpr float kLookSpeed = 0.0042f;   // 弧度 / 像素
constexpr float kPitchLimit = 1.45f;    // 约 83°，防止视线翻转
constexpr float kTwoPi = 6.28318530718f;
constexpr float kBoostFactor = 2.6f;

// 活动范围：略小于 24x24 的地面，防止走出场景；高度保持在离地 0.25m 以上。
constexpr float kLimitXZ = 11.0f;
constexpr float kMinY = 0.25f;
constexpr float kMaxY = 8.0f;

void clampPosition(glm::vec3& p) {
    p.x = std::clamp(p.x, -kLimitXZ, kLimitXZ);
    p.z = std::clamp(p.z, -kLimitXZ, kLimitXZ);
    p.y = std::clamp(p.y, kMinY, kMaxY);
}
}  // namespace

WalkCamera::WalkCamera() = default;

void WalkCamera::reset(const glm::vec3& lookTarget, float radius) {
    const float safeRadius = std::max(radius, 0.1f);
    const float standDistance = safeRadius * 2.6f;
    // 站在模型正前方（+Z），高度略高于模型中心，形成自然的平视略俯视角。
    mPosition = glm::vec3(lookTarget.x, lookTarget.y + 0.42f, lookTarget.z + standDistance);
    clampPosition(mPosition);
    mYaw = 0.0f;
    // 由相机位置与目标点计算初始俯仰角，保证一进入漫游模式就正对模型。
    mPitch = std::atan2(lookTarget.y - mPosition.y, standDistance);
}

void WalkCamera::look(double deltaX, double deltaY) {
    mYaw += static_cast<float>(deltaX) * kLookSpeed;
    mPitch -= static_cast<float>(deltaY) * kLookSpeed;
    mPitch = std::clamp(mPitch, -kPitchLimit, kPitchLimit);

    if (mYaw > kTwoPi) {
        mYaw -= kTwoPi;
    } else if (mYaw < -kTwoPi) {
        mYaw += kTwoPi;
    }
}

glm::vec3 WalkCamera::forward() const {
    const float cp = std::cos(mPitch);
    return glm::vec3(std::sin(mYaw) * cp, std::sin(mPitch), -std::cos(mYaw) * cp);
}

glm::vec3 WalkCamera::right() const {
    // 水平右方向：只与 yaw 有关，俯仰时不会引入滚转，符合 FPS 手感。
    return glm::vec3(std::cos(mYaw), 0.0f, std::sin(mYaw));
}

void WalkCamera::move(float forwardInput, float rightInput, float upInput, float dt, bool boost) {
    const float speed = mMoveSpeed * (boost ? kBoostFactor : 1.0f);
    const float distance = speed * dt;
    mPosition += forward() * (forwardInput * distance);
    mPosition += right() * (rightInput * distance);
    mPosition += glm::vec3(0.0f, upInput * distance, 0.0f);
    clampPosition(mPosition);
}

void WalkCamera::dolly(float amount) {
    mPosition += forward() * amount;
    clampPosition(mPosition);
}

glm::mat4 WalkCamera::viewMatrix() const {
    return glm::lookAt(mPosition, mPosition + forward(), glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 WalkCamera::projectionMatrix(float aspect) const {
    const float safeAspect = aspect > 0.0f ? aspect : 1.0f;
    return glm::perspective(glm::radians(mFovDegrees), safeAspect, 0.05f, 120.0f);
}
