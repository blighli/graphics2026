#include "camera.hpp"
#include "math3d.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {

int g_failures = 0;

bool approx(float a, float b, float eps = 1e-4f) {
    return std::isfinite(a) && std::isfinite(b) && std::fabs(a - b) <= eps;
}

bool approx3(gm::Vec3 a, gm::Vec3 b, float eps = 1e-4f) {
    return approx(a.x, b.x, eps) && approx(a.y, b.y, eps) && approx(a.z, b.z, eps);
}

void check(bool cond, const char *name) {
    if (!cond) {
        std::cerr << "FAIL: " << name << "\n";
        ++g_failures;
    } else {
        std::cout << "PASS: " << name << "\n";
    }
}

void test_mat4_transforms() {
    gm::Mat4 tr = gm::mat4_mul(gm::mat4_translate({2.0f, 3.0f, -1.0f}),
                               gm::mat4_rotate_y(gm::kPi * 0.5f));
    gm::Vec3 p = gm::mat4_mul_point(tr, {1.0f, 0.0f, 0.0f});
    check(approx3(p, {2.0f, 3.0f, -2.0f}), "translate_rotate_y_point");

    gm::Mat4 non_uniform = gm::mat4_scale({2.0f, 1.0f, 1.0f});
    gm::Vec3 t = gm::normalize(gm::mat4_mul_dir(non_uniform, {1.0f, 1.0f, 0.0f}));
    gm::Mat3 nmat = gm::mat4_normal_matrix(non_uniform);
    gm::Vec3 n_raw = gm::mat3_mul_vec3(nmat, gm::normalize({-1.0f, 1.0f, 0.0f}));
    gm::Vec3 n = gm::normalize(n_raw);
    check(approx(gm::dot(t, n), 0.0f, 1e-4f), "normal_matrix_orthogonality");

    gm::Mat4 ortho = gm::mat4_ortho(-3.0f, 3.0f, -3.0f, 3.0f, 1.0f, 10.0f);
    gm::Vec3 mid = gm::mat4_mul_point(ortho, {0.0f, 0.0f, -5.5f});
    check(approx3(mid, {0.0f, 0.0f, 0.0f}), "ortho_center_maps_to_origin");

    gm::Mat4 view = gm::mat4_look_at({0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f});
    gm::Vec3 origin_v = gm::mat4_mul_point(view, {0.0f, 0.0f, 0.0f});
    check(approx3(origin_v, {0.0f, 0.0f, -5.0f}), "look_at_origin_distance");
}

void test_camera_seamless_toggle() {
    gm::Camera cam;
    cam.reset();
    cam.orbit_drag(120.0f, -45.0f);
    cam.orbit_pan(65.0f, -30.0f, 800);
    cam.zoom(1.5f);

    gm::Vec3 eye0 = cam.position();
    gm::Vec3 front0 = cam.front();
    gm::Vec3 up0 = cam.up();

    cam.toggle_mode();
    check(cam.roam, "toggle_enters_roam");
    check(approx3(cam.position(), eye0), "orbit_to_roam_preserves_eye");
    check(approx3(cam.front(), front0), "orbit_to_roam_preserves_front");
    check(approx3(cam.up(), up0), "orbit_to_roam_preserves_up");

    cam.toggle_mode();
    check(!cam.roam, "toggle_returns_orbit");
    check(approx3(cam.position(), eye0), "roam_to_orbit_preserves_eye");
    check(approx3(cam.front(), front0), "roam_to_orbit_preserves_front");
}

void test_camera_pitch_clamp_and_up() {
    gm::Camera cam;
    cam.reset();
    cam.orbit_drag(0.0f, 100000.0f);
    check(cam.pitch <= 88.01f * gm::kDegToRad && cam.pitch >= -88.01f * gm::kDegToRad,
          "orbit_pitch_clamped_high");
    check(approx(gm::length(cam.right()), 1.0f), "orbit_right_unit_at_max_pitch");
    check(approx(gm::length(cam.up()), 1.0f), "orbit_up_unit_at_max_pitch");

    cam.toggle_mode();
    cam.roam_look(0.0f, -100000.0f);
    check(cam.pitch <= 88.01f * gm::kDegToRad && cam.pitch >= -88.01f * gm::kDegToRad,
          "roam_pitch_clamped_low");
    check(approx(gm::length(cam.right()), 1.0f), "roam_right_unit_at_min_pitch");
    check(approx(gm::length(cam.up()), 1.0f), "roam_up_unit_at_min_pitch");

    gm::Vec3 before = cam.position();
    cam.roam_move(1.0f, 1.0f, 0.0f, 1.0f, false);
    float dist_diag = gm::length(cam.position() - before);
    cam.eye = before;
    cam.roam_move(1.0f, 0.0f, 0.0f, 1.0f, false);
    float dist_fwd = gm::length(cam.position() - before);
    check(approx(dist_diag, dist_fwd, 1e-3f), "roam_diagonal_normalized");
}

}  // namespace

int main() {
    test_mat4_transforms();
    test_camera_seamless_toggle();
    test_camera_pitch_clamp_and_up();
    if (g_failures > 0) {
        std::cerr << g_failures << " test(s) failed\n";
        return 1;
    }
    std::cout << "All math & camera tests passed.\n";
    return 0;
}
