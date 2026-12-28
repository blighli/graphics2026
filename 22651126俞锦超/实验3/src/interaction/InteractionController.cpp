#include "interaction/InteractionController.h"

#include <GLFW/glfw3.h>

#include <algorithm>

InteractionController::InteractionController() = default;

void InteractionController::setMode(ViewMode mode) {
    if (mMode == mode) {
        return;
    }
    // 切换模式时终止正在进行的拖动，避免鼠标按键状态串到新相机。
    mDrag = DragMode::None;
    mMode = mode;
}

bool InteractionController::isKeyDown(int key) const {
    return key >= 0 && key < kMaxTrackedKeys && mKeyDown[static_cast<std::size_t>(key)];
}

void InteractionController::setKeyDown(int key, bool down) {
    if (key >= 0 && key < kMaxTrackedKeys) {
        mKeyDown[static_cast<std::size_t>(key)] = down;
    }
}

void InteractionController::onMouseButton(int button, int action) {
    if (action == GLFW_PRESS) {
        if (mDrag != DragMode::None) {
            return;  // 已有拖动在进行，忽略另一个按键
        }
        if (mMode == ViewMode::Orbit) {
            if (button == GLFW_MOUSE_BUTTON_LEFT) {
                mDrag = DragMode::Orbit;
            } else if (button == GLFW_MOUSE_BUTTON_RIGHT || button == GLFW_MOUSE_BUTTON_MIDDLE) {
                mDrag = DragMode::Pan;
            }
        } else {
            if (button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_RIGHT) {
                mDrag = DragMode::Look;
            }
        }
        return;
    }

    if (action == GLFW_RELEASE) {
        // 只结束与当前拖动对应的按键，避免多键同时按下时误判。
        const bool releaseOrbit = (mDrag == DragMode::Orbit && button == GLFW_MOUSE_BUTTON_LEFT);
        const bool releasePan = (mDrag == DragMode::Pan &&
                                 (button == GLFW_MOUSE_BUTTON_RIGHT ||
                                  button == GLFW_MOUSE_BUTTON_MIDDLE));
        const bool releaseLook = (mDrag == DragMode::Look &&
                                  (button == GLFW_MOUSE_BUTTON_LEFT ||
                                   button == GLFW_MOUSE_BUTTON_RIGHT));
        if (releaseOrbit || releasePan || releaseLook) {
            mDrag = DragMode::None;
        }
    }
}

void InteractionController::onCursorPos(double x, double y) {
    const double dx = x - mLastX;
    const double dy = y - mLastY;
    mLastX = x;
    mLastY = y;

    switch (mDrag) {
        case DragMode::Orbit:
            mOrbit.orbit(dx, dy);
            break;
        case DragMode::Pan:
            mOrbit.pan(dx, dy, mViewportHeight);
            break;
        case DragMode::Look:
            mWalk.look(dx, dy);
            break;
        case DragMode::None:
            break;
    }
}

void InteractionController::onScroll(double yOffset) {
    if (mMode == ViewMode::Orbit) {
        mOrbit.zoom(yOffset);
    } else {
        // 漫游模式下滚轮沿视线方向前后移动，单次滚动约 0.45 米。
        mWalk.dolly(static_cast<float>(yOffset) * 0.45f);
    }
}

void InteractionController::onKey(int key, int action) {
    if (action == GLFW_RELEASE) {
        setKeyDown(key, false);
    } else {
        setKeyDown(key, true);
    }
}

void InteractionController::update(float dt) {
    if (mMode != ViewMode::Walk) {
        return;
    }
    const float safeDt = std::clamp(dt, 0.0f, 0.05f);

    // 移动轴：W/S 前后，A/D 左右，Q/Ctrl 下降，E/Space 上升。
    float forward = 0.0f;
    float right = 0.0f;
    float up = 0.0f;

    if (isKeyDown(GLFW_KEY_W)) forward += 1.0f;
    if (isKeyDown(GLFW_KEY_S)) forward -= 1.0f;
    if (isKeyDown(GLFW_KEY_D)) right += 1.0f;
    if (isKeyDown(GLFW_KEY_A)) right -= 1.0f;
    if (isKeyDown(GLFW_KEY_E) || isKeyDown(GLFW_KEY_SPACE)) up += 1.0f;
    if (isKeyDown(GLFW_KEY_Q) || isKeyDown(GLFW_KEY_LEFT_CONTROL)) up -= 1.0f;

    if (forward == 0.0f && right == 0.0f && up == 0.0f) {
        return;
    }
    const bool boost = isKeyDown(GLFW_KEY_LEFT_SHIFT) || isKeyDown(GLFW_KEY_RIGHT_SHIFT);
    mWalk.move(forward, right, up, safeDt, boost);
}

void InteractionController::resetActiveView(const glm::vec3& modelCenter, float modelRadius) {
    if (mMode == ViewMode::Orbit) {
        mOrbit.reset(modelCenter, modelRadius);
    } else {
        mWalk.reset(modelCenter, modelRadius);
    }
    mDrag = DragMode::None;
}

void InteractionController::resetAllViews(const glm::vec3& modelCenter, float modelRadius) {
    mOrbit.reset(modelCenter, modelRadius);
    mWalk.reset(modelCenter, modelRadius);
    mDrag = DragMode::None;
}

glm::vec3 InteractionController::position() const {
    return mMode == ViewMode::Orbit ? mOrbit.position() : mWalk.position();
}

glm::mat4 InteractionController::viewMatrix() const {
    return mMode == ViewMode::Orbit ? mOrbit.viewMatrix() : mWalk.viewMatrix();
}

glm::mat4 InteractionController::projectionMatrix(float aspect) const {
    return mMode == ViewMode::Orbit ? mOrbit.projectionMatrix(aspect)
                                    : mWalk.projectionMatrix(aspect);
}
