#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

enum class CameraMode {
    ModelCentric = 0,     // Orbit / Pan / Zoom around target anchor
    ViewpointCentric = 1  // First-person 6-DOF look-around & scene fly-through
};

class CameraController {
public:
    static constexpr glm::vec3 WORLD_UP{0.0f, 1.0f, 0.0f};

    CameraController() {
        frameBoundingSphere(glm::vec3(0.0f, 1.0f, 0.0f), 1.5f);
    }

    CameraMode mode() const { return m_mode; }
    const glm::vec3& position() const { return m_position; }
    const glm::vec3& target() const { return m_target; }
    const glm::vec3& front() const { return m_front; }
    const glm::vec3& right() const { return m_right; }
    const glm::vec3& up() const { return m_up; }

    float distance() const { return m_distance; }
    float fov() const { return m_fov; }
    void setFov(float degrees) { m_fov = std::clamp(degrees, 20.0f, 95.0f); }

    float flySpeed() const { return m_flySpeed; }
    void setFlySpeed(float speed) { m_flySpeed = std::clamp(speed, 0.25f, 25.0f); }

    bool scrollAdjustsFovInFly = false;

    glm::mat4 viewMatrix() const {
        if (m_mode == CameraMode::ModelCentric) {
            return glm::lookAt(m_position, m_target, WORLD_UP);
        }
        return glm::lookAt(m_position, m_position + m_front, WORLD_UP);
    }

    glm::mat4 projectionMatrix(float aspectRatio) const {
        const float safeAspect = (aspectRatio > 0.01f) ? aspectRatio : 1.0f;
        return glm::perspective(glm::radians(m_fov), safeAspect, 0.05f, 200.0f);
    }

    // Automatically frame a model's bounding sphere from an appealing 3/4 viewpoint.
    void frameBoundingSphere(const glm::vec3& center, float radius) {
        const float safeRadius = std::max(radius, 0.35f);
        const float halfFovRad = glm::radians(m_fov * 0.5f);
        const float idealDist = (safeRadius / std::sin(halfFovRad)) * 1.18f;

        m_target = center;
        m_distance = std::clamp(idealDist, 1.0f, 35.0f);
        m_orbitYaw = 42.0f;
        m_orbitPitch = 19.0f;
        updateFromOrbit();

        // Sync fly parameters so even if currently in Fly mode, reset lands smoothly here.
        syncFlyFromCurrentPose();
    }

    // Focus the Model-Centric orbit anchor onto a specific point without snapping mode.
    void focusOn(const glm::vec3& center, float radius) {
        if (m_mode == CameraMode::ModelCentric) {
            frameBoundingSphere(center, radius);
        } else {
            glm::vec3 toCenter = center - m_position;
            if (glm::length(toCenter) > 1e-4f) {
                m_front = glm::normalize(toCenter);
                syncFlyFromCurrentPose();
                updateFromFly();
            }
        }
    }

    // Seamlessly switch between Model-Centric and Viewpoint-Centric modes with ZERO jump.
    void setMode(CameraMode newMode, const glm::vec3& referenceCenter) {
        if (newMode == m_mode) return;

        if (newMode == CameraMode::ViewpointCentric) {
            // Preserve exact current camera world position & gaze direction
            syncFlyFromCurrentPose();
            m_mode = CameraMode::ViewpointCentric;
            updateFromFly();
        } else {
            // Project model center onto current gaze ray to choose a natural orbit pivot
            // along the exact current line of sight -> zero camera teleport!
            const float proj = glm::dot(referenceCenter - m_position, m_front);
            if (proj > 0.35f) {
                m_distance = std::clamp(proj, 0.45f, 35.0f);
            } else {
                m_distance = std::clamp(glm::length(referenceCenter - m_position), 1.5f, 25.0f);
            }
            m_target = m_position + m_front * m_distance;

            const glm::vec3 offsetDir = glm::normalize(m_position - m_target);
            m_orbitPitch = std::clamp(glm::degrees(std::asin(std::clamp(offsetDir.y, -1.0f, 1.0f))),
                                      -89.0f, 89.0f);
            m_orbitYaw = glm::degrees(std::atan2(offsetDir.z, offsetDir.x));
            m_mode = CameraMode::ModelCentric;
            updateFromOrbit();
        }
    }

    void toggleMode(const glm::vec3& referenceCenter) {
        setMode(m_mode == CameraMode::ModelCentric ? CameraMode::ViewpointCentric
                                                   : CameraMode::ModelCentric,
                referenceCenter);
    }

    // --- Model-Centric interactions ---
    void onOrbitDrag(float dx, float dy) {
        if (m_mode != CameraMode::ModelCentric) return;
        constexpr float sensitivity = 0.32f;
        m_orbitYaw += dx * sensitivity;
        m_orbitPitch = std::clamp(m_orbitPitch + dy * sensitivity, -89.0f, 89.0f);
        updateFromOrbit();
    }

    void onPanDrag(float dx, float dy, float viewportHeight) {
        if (m_mode != CameraMode::ModelCentric) return;
        const float safeH = std::max(viewportHeight, 100.0f);
        const float worldHeightAtTarget = 2.0f * m_distance * std::tan(glm::radians(m_fov * 0.5f));
        const float unitsPerPixel = worldHeightAtTarget / safeH;

        m_target += (-m_right * dx + m_up * dy) * unitsPerPixel;
        updateFromOrbit();
    }

    void onScroll(float yoffset) {
        if (m_mode == CameraMode::ModelCentric) {
            const float factor = std::exp(-yoffset * 0.12f);
            m_distance = std::clamp(m_distance * factor, 0.35f, 45.0f);
            updateFromOrbit();
        } else {
            if (scrollAdjustsFovInFly) {
                setFov(m_fov - yoffset * 2.0f);
            } else {
                setFlySpeed(m_flySpeed * std::exp(yoffset * 0.12f));
            }
        }
    }

    // --- Viewpoint-Centric (First-Person Fly) interactions ---
    void onFlyLook(float dx, float dy) {
        if (m_mode != CameraMode::ViewpointCentric) return;
        constexpr float sensitivity = 0.20f;
        m_flyYaw += dx * sensitivity;
        m_flyPitch = std::clamp(m_flyPitch - dy * sensitivity, -89.0f, 89.0f);
        updateFromFly();
    }

    void moveFly(float forwardAxis, float rightAxis, float upAxis, float deltaTime, bool sprint) {
        if (m_mode != CameraMode::ViewpointCentric) return;
        const float speed = m_flySpeed * (sprint ? 2.5f : 1.0f);
        glm::vec3 displacement(0.0f);
        displacement += m_front * forwardAxis;
        displacement += m_right * rightAxis;
        displacement += WORLD_UP * upAxis;
        if (glm::length(displacement) > 1e-5f) {
            m_position += glm::normalize(displacement) * (speed * deltaTime);
        }
    }

    // Utility setters for deterministic demo/screenshot positioning
    void setOrbitAngles(float yawDeg, float pitchDeg, float distanceVal) {
        m_mode = CameraMode::ModelCentric;
        m_orbitYaw = yawDeg;
        m_orbitPitch = std::clamp(pitchDeg, -89.0f, 89.0f);
        m_distance = std::clamp(distanceVal, 0.35f, 45.0f);
        updateFromOrbit();
        syncFlyFromCurrentPose();
    }

    void setFlyPose(const glm::vec3& pos, const glm::vec3& lookAtPoint) {
        m_mode = CameraMode::ViewpointCentric;
        m_position = pos;
        glm::vec3 dir = lookAtPoint - pos;
        m_front = (glm::length(dir) > 1e-5f) ? glm::normalize(dir) : glm::vec3(0.0f, 0.0f, -1.0f);
        syncFlyFromCurrentPose();
        updateFromFly();
    }

private:
    CameraMode m_mode = CameraMode::ModelCentric;

    // Shared spatial basis
    glm::vec3 m_position{0.0f, 2.0f, 4.0f};
    glm::vec3 m_target{0.0f, 1.0f, 0.0f};
    glm::vec3 m_front{0.0f, 0.0f, -1.0f};
    glm::vec3 m_right{1.0f, 0.0f, 0.0f};
    glm::vec3 m_up{0.0f, 1.0f, 0.0f};

    // Model-Centric (Orbit) state
    float m_orbitYaw = 42.0f;
    float m_orbitPitch = 19.0f;
    float m_distance = 4.2f;

    // Viewpoint-Centric (Fly) state
    float m_flyYaw = -138.0f;
    float m_flyPitch = -19.0f;
    float m_flySpeed = 3.2f;

    float m_fov = 45.0f;

    void updateFromOrbit() {
        const float yawRad = glm::radians(m_orbitYaw);
        const float pitchRad = glm::radians(m_orbitPitch);
        const glm::vec3 offset(
            std::cos(pitchRad) * std::cos(yawRad),
            std::sin(pitchRad),
            std::cos(pitchRad) * std::sin(yawRad)
        );
        m_position = m_target + offset * m_distance;
        m_front = glm::normalize(m_target - m_position);
        m_right = glm::normalize(glm::cross(m_front, WORLD_UP));
        m_up = glm::normalize(glm::cross(m_right, m_front));
    }

    void updateFromFly() {
        const float yawRad = glm::radians(m_flyYaw);
        const float pitchRad = glm::radians(m_flyPitch);
        m_front = glm::normalize(glm::vec3(
            std::cos(pitchRad) * std::cos(yawRad),
            std::sin(pitchRad),
            std::cos(pitchRad) * std::sin(yawRad)
        ));
        m_right = glm::normalize(glm::cross(m_front, WORLD_UP));
        m_up = glm::normalize(glm::cross(m_right, m_front));
    }

    void syncFlyFromCurrentPose() {
        m_flyPitch = std::clamp(glm::degrees(std::asin(std::clamp(m_front.y, -1.0f, 1.0f))),
                                -89.0f, 89.0f);
        m_flyYaw = glm::degrees(std::atan2(m_front.z, m_front.x));
    }
};
