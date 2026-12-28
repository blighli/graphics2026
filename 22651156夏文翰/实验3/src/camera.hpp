#pragma once

#include "math3d.hpp"

#include <algorithm>
#include <cmath>

namespace gm {

struct Camera {
    static constexpr float kMaxPitchRad = 88.0f * kDegToRad;

    Vec3 target{0.0f, 1.72f, 0.0f};
    Vec3 eye{0.0f, 0.0f, 0.0f};
    float yaw = 0.50f;
    float pitch = -0.26f;
    float distance = 6.95f;
    float fov_deg = 36.0f;
    bool roam = false;

    void reset() {
        target = {0.0f, 1.72f, 0.0f};
        yaw = 0.50f;
        pitch = -0.26f;
        distance = 6.95f;
        fov_deg = 36.0f;
        roam = false;
        eye = position();
    }

    // Unit forward view vector in world space.
    // yaw = 0 looks along -Z from +Z; negative pitch looks slightly downward.
    Vec3 front() const {
        float cp = std::cos(pitch);
        return normalize({
            -std::sin(yaw) * cp,
            std::sin(pitch),
            -std::cos(yaw) * cp
        });
    }

    Vec3 right() const {
        return normalize(cross(front(), {0.0f, 1.0f, 0.0f}));
    }

    Vec3 up() const {
        return normalize(cross(right(), front()));
    }

    Vec3 position() const {
        return roam ? eye : (target - front() * distance);
    }

    Mat4 view_matrix() const {
        Vec3 pos = position();
        return mat4_look_at(pos, pos + front(), up());
    }

    Mat4 proj_matrix(float aspect) const {
        return mat4_perspective(fov_deg * kDegToRad, aspect, 0.03f, 120.0f);
    }

    void toggle_mode() {
        if (!roam) {
            eye = position();
            roam = true;
        } else {
            target = eye + front() * distance;
            roam = false;
        }
    }

    void orbit_drag(float dx, float dy) {
        yaw -= dx * 0.0055f;
        pitch = std::clamp(pitch - dy * 0.0055f, -kMaxPitchRad, kMaxPitchRad);
    }

    void orbit_pan(float dx, float dy, int viewport_h) {
        float h = static_cast<float>(std::max(1, viewport_h));
        float world_per_px = 2.0f * distance * std::tan(fov_deg * kDegToRad * 0.5f) / h;
        target += (-right() * dx + up() * dy) * world_per_px;
    }

    void roam_look(float dx, float dy) {
        yaw -= dx * 0.0042f;
        pitch = std::clamp(pitch - dy * 0.0042f, -kMaxPitchRad, kMaxPitchRad);
    }

    void roam_move(float fwd, float strafe, float up_move, float dt, bool fast) {
        Vec3 dir = front() * fwd + right() * strafe + Vec3{0.0f, up_move, 0.0f};
        float len = length(dir);
        if (len > 1e-6f) {
            float speed = fast ? 5.2f : 1.9f;
            eye += (dir * (1.0f / len)) * (speed * dt);
        }
    }

    void zoom(float steps) {
        if (roam) {
            fov_deg = std::clamp(fov_deg - steps * 2.2f, 18.0f, 80.0f);
        } else {
            distance = std::clamp(distance * std::exp(-steps * 0.12f), 0.65f, 32.0f);
        }
    }
};

}  // namespace gm
