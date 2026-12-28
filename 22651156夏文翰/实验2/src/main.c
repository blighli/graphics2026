#include "asset.h"
#include "gl_api.h"
#include "render.h"
#include "solar.h"

#include <math.h>
#include <stdbool.h>
#include <stdio.h>

typedef struct {
    SceneState scene;
    bool left_down;
    bool dragging;
    double press_x, press_y;
    double last_x, last_y;
    bool title_dirty;
} App;

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void update_title(GLFWwindow *w, App *app) {
    if (!app->title_dirty) return;
    char title[128];
    if (app->scene.selected >= 0 && app->scene.selected < BODY_COUNT) {
        const Planet *b = &app->scene.solar.bodies[app->scene.selected];
        snprintf(title, sizeof(title), "Solar System | %s (%s)", b->name_zh, b->name_en);
    } else {
        snprintf(title, sizeof(title), "Solar System | Experiment 2");
    }
    glfwSetWindowTitle(w, title);
    app->title_dirty = false;
}

static void on_mouse_button(GLFWwindow *w, int button, int action, int mods) {
    (void)mods;
    App *app = (App *)glfwGetWindowUserPointer(w);
    if (!app || button != GLFW_MOUSE_BUTTON_LEFT) return;

    double x = 0.0, y = 0.0;
    glfwGetCursorPos(w, &x, &y);

    if (action == GLFW_PRESS) {
        app->left_down = true;
        app->dragging = false;
        app->press_x = app->last_x = x;
        app->press_y = app->last_y = y;
    } else if (action == GLFW_RELEASE) {
        bool was_drag = app->dragging;
        app->left_down = false;
        app->dragging = false;
        if (!was_drag) {
            int win_w = 0, win_h = 0;
            glfwGetWindowSize(w, &win_w, &win_h);
            Mat4 view = scene_camera_view(&app->scene);
            Mat4 proj = scene_camera_proj(&app->scene, win_w, win_h);
            int hit = solar_pick(&app->scene.solar, x, y, win_w, win_h, view, proj);
            app->scene.selected = hit;
            app->title_dirty = true;
            if (hit >= 0) {
                const Planet *b = &app->scene.solar.bodies[hit];
                printf("Selected: %s (%s)\n", b->name_en, b->name_zh);
            } else {
                printf("Selection cleared\n");
            }
            fflush(stdout);
        }
    }
}

static void on_cursor_pos(GLFWwindow *w, double x, double y) {
    App *app = (App *)glfwGetWindowUserPointer(w);
    if (!app || !app->left_down) return;

    if (!app->dragging && hypot(x - app->press_x, y - app->press_y) > 5.0) {
        app->dragging = true;
    }
    if (app->dragging) {
        app->scene.cam_yaw -= (float)((x - app->last_x) * 0.32);
        app->scene.cam_pitch = clampf(app->scene.cam_pitch + (float)((y - app->last_y) * 0.32),
                                      -82.0f, 82.0f);
    }
    app->last_x = x;
    app->last_y = y;
}

static void on_scroll(GLFWwindow *w, double dx, double dy) {
    (void)dx;
    App *app = (App *)glfwGetWindowUserPointer(w);
    if (!app) return;
    app->scene.cam_dist = clampf(app->scene.cam_dist * powf(0.88f, (float)dy), 3.0f, 85.0f);
}

static void on_key(GLFWwindow *w, int key, int scan, int action, int mods) {
    (void)scan;
    (void)mods;
    App *app = (App *)glfwGetWindowUserPointer(w);
    if (!app || action != GLFW_PRESS) return;

    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(w, GLFW_TRUE);
    } else if (key == GLFW_KEY_SPACE) {
        app->scene.paused = !app->scene.paused;
    } else if (key == GLFW_KEY_L) {
        app->scene.lighting = !app->scene.lighting;
    } else if (key == GLFW_KEY_T) {
        app->scene.textures = !app->scene.textures;
    } else if (key == GLFW_KEY_G) {
        app->scene.show_grid = !app->scene.show_grid;
    } else if (key == GLFW_KEY_O) {
        app->scene.show_orbits = !app->scene.show_orbits;
    } else if (key == GLFW_KEY_R) {
        scene_reset(&app->scene);
        app->title_dirty = true;
    }
}

int main(int argc, char **argv) {
    char root_dir[512];
    if (!asset_find_root((argc > 0) ? argv[0] : "", root_dir, sizeof(root_dir))) {
        fprintf(stderr, "Cannot locate shaders/ and assets/ directories.\n");
        return 1;
    }

    if (!glfwInit()) {
        fprintf(stderr, "glfwInit failed.\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow *window = glfwCreateWindow(1200, 720, "Solar System | Experiment 2", NULL, NULL);
    if (!window) {
        fprintf(stderr, "Failed to create OpenGL 3.3 window.\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gl_api_load()) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    glEnable(GL_MULTISAMPLE);

    App app = {0};
    solar_init(&app.scene.solar);
    scene_reset(&app.scene);
    app.title_dirty = true;

    Renderer renderer;
    if (!render_init(&renderer, root_dir, &app.scene.solar)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    glfwSetWindowUserPointer(window, &app);
    glfwSetMouseButtonCallback(window, on_mouse_button);
    glfwSetCursorPosCallback(window, on_cursor_pos);
    glfwSetScrollCallback(window, on_scroll);
    glfwSetKeyCallback(window, on_key);

    double last_time = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        double dt = now - last_time;
        last_time = now;
        if (dt > 0.1) dt = 0.1;

        if (!app.scene.paused) {
            app.scene.sim_time += dt;
        }
        solar_update(&app.scene.solar, app.scene.sim_time);
        update_title(window, &app);

        int fb_w = 0, fb_h = 0, win_w = 0, win_h = 0;
        glfwGetFramebufferSize(window, &fb_w, &fb_h);
        glfwGetWindowSize(window, &win_w, &win_h);
        render_frame(&renderer, &app.scene, fb_w, fb_h, win_w, win_h);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    render_destroy(&renderer);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
