#pragma once

#include <glm/glm.hpp>

// 以视点为中心的第一人称漫游相机：
//   * 环视：拖动鼠标改变 yaw / pitch，旋转发生在相机自身位置；
//   * 移动：WASD 前后左右、Q/E（或 Space/Ctrl）升降，Shift 加速；
//   * 滚轮：沿当前视线方向前后推拉。
// 与 OrbitCamera 一样只做纯数学运算，不依赖 GLFW/OpenGL。
class WalkCamera {
public:
    WalkCamera();

    // 按模型包围球重置：站在模型正前方，视线略向下看着模型中心。
    void reset(const glm::vec3& lookTarget, float radius);

    // 鼠标环视增量（像素，右/下为正）。
    void look(double deltaX, double deltaY);

    // 相对相机自身的移动输入（取值一般在 [-1, 1]），dt 为秒。
    void move(float forward, float right, float up, float dt, bool boost);

    // 滚轮推拉：amount > 0 沿视线前进。
    void dolly(float amount);

    glm::vec3 position() const { return mPosition; }
    glm::vec3 forward() const;
    glm::vec3 right() const;
    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspect) const;

    float yaw() const { return mYaw; }
    float pitch() const { return mPitch; }
    float fovDegrees() const { return mFovDegrees; }

private:
    glm::vec3 mPosition{0.0f, 1.55f, 4.6f};
    float mYaw = 0.0f;        // 弧度；0 表示看向 -Z
    float mPitch = -0.08f;    // 弧度；负值表示向下看
    float mFovDegrees = 60.0f;
    float mMoveSpeed = 2.8f;  // 米 / 秒
};
