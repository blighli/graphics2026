#include "camera.hpp"
#include "gl_api.hpp"
#include "model.hpp"
#include "path_util.hpp"
#include "renderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>

namespace fs = std::filesystem;

namespace {

struct AppState {
    gm::Camera cam;
    gm::ModelData model;
    gm::Renderer renderer;
    gm::RenderOptions opts;
    bool spin_turntable = false;
    bool left_down = false;
    bool right_down = false;
    double last_x = 0.0;
    double last_y = 0.0;
    bool title_dirty = true;
};

void reset_view_for_model(AppState &app) {
    app.cam.reset();
    // Center orbit target near vertical midpoint of normalized model (height <= 4.0)
    float mid_y = 0.5f * (app.model.bounds_min.y + app.model.bounds_max.y);
    app.cam.target = {0.0f, std::clamp(mid_y, 0.5f, 2.2f), 0.0f};
    if (app.model.has_turntable) {
        // Tuned hero angle for Vintage Brass-Horn Gramophone with generous studio framing
        app.cam.target = {0.0f, 1.98f, 0.0f};
        app.cam.yaw = 0.46f;
        app.cam.pitch = -0.21f;
        app.cam.distance = 7.55f;
        app.cam.fov_deg = 36.0f;
    }
    app.cam.eye = app.cam.position();
}

void update_window_title(GLFWwindow *win, AppState &app) {
    if (!app.title_dirty) return;
    std::ostringstream oss;
    oss << app.model.source_name << "  |  "
        << (app.cam.roam ? "ROAM (WASD/QE + Drag)" : "ORBIT (L-Drag / R-Pan / Scroll)")
        << "  |  Lights ";
    for (int i = 0; i < 3; ++i) {
        oss << (app.opts.light_on[i] ? static_cast<char>('1' + i) : '-');
    }
    oss << "  |  Shadow " << (app.opts.shadow_on ? "ON" : "OFF");
    if (app.opts.wireframe) oss << "  |  WIRE";
    if (app.model.has_turntable && app.spin_turntable) oss << "  |  SPIN";
    oss << "  |  " << app.model.triangle_count << " tris"
        << "  |  Tab Mode  H Shadow  F Wire  R Reset";
    glfwSetWindowTitle(win, oss.str().c_str());
    app.title_dirty = false;
}

bool try_load_and_upload(AppState &app, const fs::path &path, bool reset_cam) {
    gm::ModelData loaded;
    std::string err;
    if (!gm::load_model(path, loaded, err)) {
        std::cerr << "[Load Error] " << err << " (keeping previous model)\n";
        return false;
    }
    if (!app.renderer.upload_model(loaded, err)) {
        std::cerr << "[Upload Error] " << err << " (keeping previous model)\n";
        return false;
    }
    app.model = std::move(loaded);
    app.opts.turntable_angle_rad = 0.0f;
    app.spin_turntable = false;
    if (reset_cam) {
        reset_view_for_model(app);
    }
    app.title_dirty = true;
    std::cout << "Loaded " << app.model.source_name << ": "
              << app.model.raw_positions << " positions, "
              << app.model.raw_faces << " faces, "
              << app.model.triangle_count << " triangles, "
              << app.model.materials.size() << " materials\n";
    return true;
}

void on_mouse_button(GLFWwindow *w, int button, int action, int /*mods*/) {
    auto *app = static_cast<AppState *>(glfwGetWindowUserPointer(w));
    if (!app) return;
    if (button == GLFW_MOUSE_BUTTON_LEFT) app->left_down = (action == GLFW_PRESS);
    if (button == GLFW_MOUSE_BUTTON_RIGHT) app->right_down = (action == GLFW_PRESS);
    glfwGetCursorPos(w, &app->last_x, &app->last_y);
}

void on_cursor_pos(GLFWwindow *w, double x, double y) {
    auto *app = static_cast<AppState *>(glfwGetWindowUserPointer(w));
    if (!app) return;
    float dx = static_cast<float>(x - app->last_x);
    float dy = static_cast<float>(y - app->last_y);
    app->last_x = x;
    app->last_y = y;

    int win_w = 1, win_h = 1;
    glfwGetWindowSize(w, &win_w, &win_h);
    bool shift_held = (glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                       glfwGetKey(w, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS);

    if (app->cam.roam) {
        if (app->left_down) {
            app->cam.roam_look(dx, dy);
        }
    } else {
        if (app->right_down || (app->left_down && shift_held)) {
            app->cam.orbit_pan(dx, dy, win_h);
        } else if (app->left_down) {
            app->cam.orbit_drag(dx, dy);
        }
    }
}

void on_scroll(GLFWwindow *w, double /*dx*/, double dy) {
    auto *app = static_cast<AppState *>(glfwGetWindowUserPointer(w));
    if (!app) return;
    app->cam.zoom(static_cast<float>(dy));
}

void on_key(GLFWwindow *w, int key, int /*scan*/, int action, int /*mods*/) {
    auto *app = static_cast<AppState *>(glfwGetWindowUserPointer(w));
    if (!app || action != GLFW_PRESS) return;

    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(w, GLFW_TRUE);
    } else if (key == GLFW_KEY_TAB) {
        app->cam.toggle_mode();
        app->title_dirty = true;
    } else if (key >= GLFW_KEY_1 && key <= GLFW_KEY_3) {
        int idx = key - GLFW_KEY_1;
        app->opts.light_on[idx] = !app->opts.light_on[idx];
        app->title_dirty = true;
    } else if (key == GLFW_KEY_4 || key == GLFW_KEY_H) {
        app->opts.shadow_on = !app->opts.shadow_on;
        app->title_dirty = true;
    } else if (key == GLFW_KEY_F) {
        app->opts.wireframe = !app->opts.wireframe;
        app->title_dirty = true;
    } else if (key == GLFW_KEY_SPACE) {
        if (app->model.has_turntable) {
            app->spin_turntable = !app->spin_turntable;
            app->title_dirty = true;
        }
    } else if (key == GLFW_KEY_R) {
        app->opts = gm::RenderOptions{};
        app->spin_turntable = false;
        reset_view_for_model(*app);
        app->title_dirty = true;
    }
}

void on_drop(GLFWwindow *w, int count, const char **paths) {
    auto *app = static_cast<AppState *>(glfwGetWindowUserPointer(w));
    if (!app || count <= 0 || !paths || !paths[0]) return;
    fs::path p = gm::path_from_utf8_or_native(paths[0]);
    try_load_and_upload(*app, p, true);
}

void update_roam_movement(GLFWwindow *w, AppState &app, float dt) {
    if (!app.cam.roam) return;
    auto held = [&](int k) -> float { return (glfwGetKey(w, k) == GLFW_PRESS) ? 1.0f : 0.0f; };
    float fwd = held(GLFW_KEY_W) - held(GLFW_KEY_S);
    float strafe = held(GLFW_KEY_D) - held(GLFW_KEY_A);
    float up = held(GLFW_KEY_E) - held(GLFW_KEY_Q);
    bool fast = (glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                 glfwGetKey(w, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS);
    app.cam.roam_move(fwd, strafe, up, dt, fast);
}

bool run_capture_suite(GLFWwindow *win, AppState &app, const fs::path &out_dir) {
    int fb_w = 0, fb_h = 0;
    glfwGetFramebufferSize(win, &fb_w, &fb_h);
    std::string err;

    auto snap = [&](const std::string &filename) -> bool {
        app.renderer.render(app.cam, fb_w, fb_h, app.opts);
        glFinish();
        if (!app.renderer.save_ppm(out_dir / filename, fb_w, fb_h, err)) {
            std::cerr << "[Capture Error] " << err << "\n";
            return false;
        }
        GLenum gl_err = glGetError();
        if (gl_err != GL_NO_ERROR) {
            std::cerr << "[Capture Error] OpenGL error 0x" << std::hex << gl_err << std::dec << "\n";
            return false;
        }
        std::cout << "Captured " << filename << " (" << fb_w << "x" << fb_h << ")\n";
        return true;
    };

    // 1. Hero 3-light + 2048 soft shadow
    app.opts = gm::RenderOptions{};
    reset_view_for_model(app);
    if (!snap("01_hero.ppm")) return false;

    // 2. Same hero angle + wireframe overlay
    app.opts.wireframe = true;
    if (!snap("02_wireframe.ppm")) return false;
    app.opts.wireframe = false;

    // 3. Controlled lighting comparison: Key light only (Fill & Rim OFF)
    app.opts.light_on[0] = true;
    app.opts.light_on[1] = false;
    app.opts.light_on[2] = false;
    if (!snap("03_key_only.ppm")) return false;

    // 4. Controlled shadow comparison: all 3 lights ON, shadow OFF
    app.opts.light_on[0] = true;
    app.opts.light_on[1] = true;
    app.opts.light_on[2] = true;
    app.opts.shadow_on = false;
    if (!snap("04_no_shadow.ppm")) return false;
    app.opts.shadow_on = true;

    // 5. Orbit side/right-3/4 showcase: crank, tonearm, rear cast bracket, horn exterior & shadow
    reset_view_for_model(app);
    app.cam.yaw = 1.28f;
    app.cam.pitch = -0.22f;
    app.cam.distance = 7.65f;
    app.cam.target = {0.05f, 1.98f, -0.05f};
    if (!snap("05_orbit_side.ppm")) return false;

    // 6. Roam close-up: vinyl record grooves, crimson vintage label, soundbox/needle & full front brass plaque
    app.cam.roam = true;
    app.cam.eye = {0.50f, 1.84f, 2.78f};
    app.cam.yaw = 0.16f;
    app.cam.pitch = -0.42f;
    app.cam.fov_deg = 36.0f;
    if (!snap("06_roam_needle.ppm")) return false;

    // 7. Roam close-up: looking into the double-walled 10-petal brass horn mouth & rolled lip
    app.cam.roam = true;
    app.cam.eye = {1.25f, 3.05f, 2.85f};
    app.cam.yaw = 0.38f;
    app.cam.pitch = -0.06f;
    app.cam.fov_deg = 35.0f;
    if (!snap("07_roam_horn.ppm")) return false;

    // 8. Orbit -> Roam -> Orbit round-trip pixel identity verification
    reset_view_for_model(app);
    app.cam.orbit_drag(85.0f, -25.0f);
    app.cam.orbit_pan(30.0f, -15.0f, fb_h);
    if (!snap("08_toggle_before.ppm")) return false;
    app.cam.toggle_mode();
    app.cam.toggle_mode();
    if (!snap("08_toggle_after.ppm")) return false;

    return true;
}

}  // namespace

int main(int argc, char **argv) {
    bool check_mode = false;
    bool capture_mode = false;
    fs::path capture_dir = "captures";
    fs::path model_arg;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--check") {
            check_mode = true;
        } else if (arg == "--capture") {
            capture_mode = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                capture_dir = gm::path_from_utf8_or_native(argv[++i]);
            }
        } else if (model_arg.empty()) {
            model_arg = gm::path_from_utf8_or_native(arg);
        }
    }

    fs::path res_root;
    if (!gm::find_resource_root(argv[0], res_root)) {
        std::cerr << "Error: cannot locate shaders/ directory.\n";
        return 1;
    }

    fs::path model_path = model_arg.empty() ? (res_root / "assets/gramophone.obj") : model_arg;

    glfwSetErrorCallback([](int code, const char *desc) {
        std::cerr << "GLFW Error (" << code << "): " << (desc ? desc : "") << "\n";
    });
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_VISIBLE, (check_mode || capture_mode) ? GLFW_FALSE : GLFW_TRUE);

    const int init_w = capture_mode ? 1600 : (check_mode ? 640 : 1280);
    const int init_h = capture_mode ? 1000 : (check_mode ? 480 : 800);
    GLFWwindow *win = glfwCreateWindow(init_w, init_h, "Gramophone Viewer", nullptr, nullptr);
    if (!win) {
        std::cerr << "Failed to create OpenGL 3.3 Core window.\n";
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);

    std::string err;
    if (!gl_api_load(err)) {
        std::cerr << err << "\n";
        glfwDestroyWindow(win);
        glfwTerminate();
        return 1;
    }

    AppState app;
    if (!app.renderer.init(res_root, err)) {
        std::cerr << "Renderer init failed: " << err << "\n";
        glfwDestroyWindow(win);
        glfwTerminate();
        return 1;
    }

    if (!try_load_and_upload(app, model_path, true)) {
        app.renderer.shutdown();
        glfwDestroyWindow(win);
        glfwTerminate();
        return 1;
    }

    if (check_mode) {
        int fb_w = 0, fb_h = 0;
        glfwGetFramebufferSize(win, &fb_w, &fb_h);
        app.renderer.render(app.cam, fb_w, fb_h, app.opts);
        glFinish();
        GLenum gl_err = glGetError();
        int exit_code = 0;
        if (gl_err != GL_NO_ERROR) {
            std::cerr << "OpenGL error during --check: 0x" << std::hex << gl_err << std::dec << "\n";
            exit_code = 1;
        } else {
            const char *gl_ren = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
            const char *gl_ver = reinterpret_cast<const char *>(glGetString(GL_VERSION));
            std::cout << "OK | " << app.model.source_name
                      << " | " << app.model.raw_positions << " positions"
                      << " | " << app.model.raw_faces << " faces"
                      << " | " << app.model.triangle_count << " triangles"
                      << " | " << app.model.materials.size() << " materials"
                      << " | " << (gl_ren ? gl_ren : "unknown")
                      << " (" << (gl_ver ? gl_ver : "unknown") << ")\n";
        }
        app.renderer.shutdown();
        glfwDestroyWindow(win);
        glfwTerminate();
        return exit_code;
    }

    if (capture_mode) {
        bool ok = run_capture_suite(win, app, capture_dir);
        app.renderer.shutdown();
        glfwDestroyWindow(win);
        glfwTerminate();
        return ok ? 0 : 1;
    }

    glfwSetWindowUserPointer(win, &app);
    glfwSetMouseButtonCallback(win, on_mouse_button);
    glfwSetCursorPosCallback(win, on_cursor_pos);
    glfwSetScrollCallback(win, on_scroll);
    glfwSetKeyCallback(win, on_key);
    glfwSetDropCallback(win, on_drop);
    glfwGetCursorPos(win, &app.last_x, &app.last_y);

    double prev_time = glfwGetTime();
    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();
        double now = glfwGetTime();
        float dt = static_cast<float>(std::min(now - prev_time, 0.05));
        prev_time = now;

        update_roam_movement(win, app, dt);
        if (app.spin_turntable && app.model.has_turntable) {
            app.opts.turntable_angle_rad -= 0.85f * dt;  // clockwise viewed from top
        }

        int fb_w = 0, fb_h = 0;
        glfwGetFramebufferSize(win, &fb_w, &fb_h);
        if (fb_w <= 0 || fb_h <= 0) {
            glfwWaitEvents();
            continue;
        }

        update_window_title(win, app);
        app.renderer.render(app.cam, fb_w, fb_h, app.opts);
        glfwSwapBuffers(win);
    }

    app.renderer.shutdown();
    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}
