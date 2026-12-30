#include "camera.hpp"
#include "gait.hpp"
#include "hints.hpp"
#include "meadow.hpp"
#include "targets.hpp"
#include <cstdlib>
#include <memory>
#include <limits>
#ifdef __linux__
#include <unistd.h>
#endif

// WSLg 下 GLX 有时会退回 llvmpipe。只为当前进程选择可用的硬件后端。
static void preferWslGpu() {
#ifdef __linux__
    if (std::getenv("GALLIUM_DRIVER") || std::getenv("LIBGL_ALWAYS_SOFTWARE") ||
        std::getenv("MESA_LOADER_DRIVER_OVERRIDE"))
        return;
    if (access("/dev/dxg", R_OK | W_OK) || access("/usr/lib/wsl/lib/libd3d12.so", R_OK) ||
        access("/usr/lib/x86_64-linux-gnu/dri/d3d12_dri.so", R_OK))
        return;
    setenv("GALLIUM_DRIVER", "d3d12", 0);
    if (access("/usr/lib/wsl/lib/libcuda.so.1", R_OK) == 0)
        setenv("MESA_D3D12_DEFAULT_ADAPTER_NAME", "NVIDIA", 0);
#endif
}

struct App {
    GLFWwindow *window;
    Camera camera;
    walking::Gait gait;
    bool paused = false, focused = true, showHints = true;
    int dragButton = -1;
    float time = 0;
    Vec3 lights{1, 1, 1};
    double lastX = 0, lastY = 0;
    static App &get(GLFWwindow *w) { return *static_cast<App *>(glfwGetWindowUserPointer(w)); }
    void resetMouse() {
        dragButton = -1;
        camera.clearMouseMotion();
    }
    void modeChanged() {
        resetMouse();
        glfwSetWindowTitle(window, camera.freeView ? "移动城堡  ·  漫游  |  拖动鼠标转向" : "移动城堡");
    }
    void mouseButton(int button, int action) {
        if (button != GLFW_MOUSE_BUTTON_LEFT && button != GLFW_MOUSE_BUTTON_RIGHT)
            return;
        if (action == GLFW_PRESS && focused) {
            // 保持系统光标可见。每次按下都从当前位置开始，松开即可把鼠标移回窗口中间。
            glfwGetCursorPos(window, &lastX, &lastY);
            dragButton = button;
        } else if (button == dragButton) {
            dragButton = -1;
        }
    }
    void mouseMove(double x, double y) {
        if (!focused || dragButton == -1)
            return;
        float dx = float(x - lastX), dy = float(y - lastY);
        lastX = x;
        lastY = y;
        if (camera.freeView || dragButton == GLFW_MOUSE_BUTTON_LEFT) {
            camera.turn(dx, dy);
        } else {
            int height;
            glfwGetWindowSize(window, nullptr, &height);
            camera.pan(dx, dy, height);
        }
    }
    void controls() {
        glfwSetWindowUserPointer(window, this);
        focused = glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
        glfwSetKeyCallback(window, [](GLFWwindow *w, int k, int, int action, int) {
            if (action != GLFW_PRESS)
                return;
            auto &a = get(w);
            switch (k) {
            case GLFW_KEY_TAB:
                a.camera.switchMode();
                a.modeChanged();
                break;
            case GLFW_KEY_ESCAPE:
                glfwSetWindowShouldClose(w, true);
                break;
            case GLFW_KEY_SPACE:
                a.paused = !a.paused;
                break;
            case GLFW_KEY_H:
                a.showHints = !a.showHints;
                break;
            case GLFW_KEY_M:
                a.gait.enabled = !a.gait.enabled;
                break;
            case GLFW_KEY_R:
                a.camera = Camera{};
                a.gait = walking::Gait{};
                a.modeChanged();
                a.lights = {1, 1, 1};
                a.time = 0;
                break;
            case GLFW_KEY_1:
                a.lights.x = 1 - a.lights.x;
                break;
            case GLFW_KEY_2:
                a.lights.y = 1 - a.lights.y;
                break;
            case GLFW_KEY_3:
                a.lights.z = 1 - a.lights.z;
                break;
            }
        });
        glfwSetMouseButtonCallback(window, [](GLFWwindow *w, int button, int action, int) {
            get(w).mouseButton(button, action);
        });
        glfwSetCursorPosCallback(window, [](GLFWwindow *w, double x, double y) { get(w).mouseMove(x, y); });
        glfwSetScrollCallback(window, [](GLFWwindow *w, double, double delta) {
            auto &c = get(w).camera;
            if (!c.freeView)
                c.distance = std::clamp(c.distance * std::exp(float(-delta * .11)), 2.f, 64.f);
        });
        glfwSetWindowFocusCallback(window, [](GLFWwindow *w, int focused) {
            auto &a = get(w);
            a.focused = focused == GLFW_TRUE;
            a.resetMouse();
        });
    }
};

struct Scene {
    struct Part {
        std::unique_ptr<Mesh> mesh;
        Mat4 model = Mat4::identity();
    };
    std::map<std::string, Part> parts;
    Mesh field{meadow()};
    Target sunMap{true}, view{false};
    Program depth, world, sky, steam, ink;
    Hints hints;
    std::array<float, 4 * 42> puffs{};
    float lastSteamTime = -1;
    Vec3 sunDir = unit({-.78f, 1.08f, .69f});
    Mat4 lightVP = ortho(12, .1f, 55) * lookAt(Vec3{0, 5, 0} + sunDir * 28, {0, 5, 0});
    bool original;
    Scene(fs::path shaders, fs::path model, bool isKeep = true)
        : depth(shaders / "world.vert", shaders / "depth.frag"),
          world(shaders / "world.vert", shaders / "world.frag"),
          sky(shaders / "sky.vert", shaders / "sky.frag"),
          steam(shaders / "steam.vert", shaders / "steam.frag"),
          ink(shaders / "sky.vert", shaders / "ink.frag"), hints(shaders), original(isKeep) {
        auto groups = loadObj(model);
        if (!original) {
            // 其他 OBJ 以包围盒居中，按最长边统一缩放并贴地。
            float inf = std::numeric_limits<float>::infinity();
            Vec3 lo{inf, inf, inf}, hi{-inf, -inf, -inf};
            for (auto &entry : groups)
                for (auto &v : entry.second) {
                    lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
                    hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
                }
            Vec3 size = hi - lo, origin = (lo + hi) * .5f;
            origin.y = lo.y;
            float k = 11 / std::max({size.x, size.y, size.z});
            for (auto &entry : groups)
                for (auto &v : entry.second)
                    v.p = (v.p - origin) * k;
        }
        for (auto &[name, vertices] : groups)
            parts[name].mesh = std::make_unique<Mesh>(vertices);
    }
    void animate(const walking::Pose &pose, float time) {
        // 主体上的零件先在局部空间转动，再跟随甲板平移和倾斜。
        auto spin = [&](Vec3 center, float angle) {
            return pose.body * translate(center) * rotateZ(angle) * translate(center * (-1));
        };
        parts.at("keep").model = parts.at("banner").model = pose.body;
        parts.at("windmill").model = spin({2.52, 7.65, 3.75}, -.45f * time);
        parts.at("flywheel").model = spin({.21, 3.25, 3.43}, .28f * time);
        parts.at("pinion").model = spin({1.84, 3.41, 3.47}, -.28f * 16 / 9 * time);
        const char *legs[] = {"FL", "FR", "BL", "BR"};
        for (size_t i = 0; i < pose.legs.size(); ++i) {
            std::string name = legs[i];
            parts.at(name + "_upper").model = pose.legs[i].upper;
            parts.at(name + "_lower").model = pose.legs[i].lower;
            parts.at(name + "_foot").model = pose.legs[i].foot;
        }
    }
    void castle(const Program &p, float time) {
        p.set("time", time);
        for (const auto &[name, part] : parts) {
            p.set("model", part.model);
            p.set("banner", int(original && name == "banner"));
            part.mesh->draw();
        }
    }
    static void sampler(const Program &p, const char *name, GLuint tex, int unit) {
        glapi::ActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, tex);
        p.set(name, unit);
    }
    void updateSteam(const Mat4 &body, float time) {
        // 记录蒸汽产生时烟囱的位置。已经离开烟囱的蒸汽继续随风飘散。
        constexpr Vec3 stacks[] = {{1.23f, 12.77f, -1.43f}, {2.4f, 11.46f, -1.78f}, {3.35f, 9.62f, -1.55f}};
        for (int i = 0; i < 42; ++i) {
            int j = i % 3;
            float age = std::fmod((i / 3) / 14.f + time * (.205f + .019f * j) + .41f * j, 1.f);
            float *p = puffs.data() + 4 * i;
            if (lastSteamTime < 0 || time < lastSteamTime || age < p[3]) {
                Vec3 origin = transformPoint(body, stacks[j]);
                p[0] = origin.x;
                p[1] = origin.y;
                p[2] = origin.z;
            }
            p[3] = age;
        }
        lastSteamTime = time;
        glapi::Uniform4fv(steam.location("puffs"), 42, puffs.data());
    }
    void draw(App &a, int width, int height) {
        walking::Pose pose;
        if (original) {
            pose = a.gait.sample();
            animate(pose, a.time);
        }
        Camera &c = a.camera;
        c.subjectX = pose.x;
        auto vp = c.update(width, height);
        glEnable(GL_DEPTH_TEST);
        // 先生成日光深度图，动画部件在阴影和主画面中使用相同的模型矩阵。
        sunMap.begin(1536, 1536);
        depth.use();
        depth.set("vp", lightVP);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.5, 2);
        castle(depth, a.time);
        glDisable(GL_POLYGON_OFFSET_FILL);
        view.begin(width, height);
        glDisable(GL_DEPTH_TEST);
        sky.use();
        sky.set("forward", c.forward);
        sky.set("up", c.up);
        sky.set("right", c.right);
        sky.pair("lens", c.horizontal, c.vertical);
        sky.set("time", a.time);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glEnable(GL_DEPTH_TEST);
        world.use();
        world.set("vp", vp);
        world.set("eye", c.eye);
        world.set("lights", a.lights);
        world.set("sunDir", sunDir);
        world.set("lightVP", lightVP);
        world.set("body", pose.body);
        world.set("hasLegs", int(original));
        if (original) {
            const char *soles[] = {"soles[0]", "soles[1]", "soles[2]", "soles[3]"};
            for (size_t i = 0; i < pose.legs.size(); ++i)
                world.set(soles[i], pose.legs[i].sole);
        }
        sampler(world, "shadowMap", sunMap.depth, 0);
        castle(world, a.time);
        world.set("banner", 0);
        world.set("model", Mat4::identity());
        field.draw();
        if (original) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            steam.use();
            steam.set("vp", vp);
            updateSteam(pose.body, a.time);
            steam.set("up", c.up);
            steam.set("right", c.right);
            glDrawArrays(GL_TRIANGLES, 0, 6 * 42);
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);
        }
        glapi::BindFramebuffer(GL_FRAMEBUFFER, 0);
        glDisable(GL_DEPTH_TEST);
        ink.use();
        sampler(ink, "scene", view.color, 0);
        sampler(ink, "depth", view.depth, 1);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        if (a.showHints)
            hints.draw(a.window, width, height, c.freeView, a.paused, original, a.gait.enabled);
        if (auto error = glGetError())
            throw std::runtime_error("OpenGL error " + std::to_string(error));
    }
};

fs::path resources(char *exe) {
    std::error_code ec;
    auto path = fs::read_symlink("/proc/self/exe", ec);
    if (ec)
        path = fs::absolute(exe);
    for (const auto &dir : {path.parent_path(), fs::current_path(), fs::path(KEEP_SOURCE_DIR)})
        if (fs::exists(dir / "shaders/world.vert"))
            return dir;
    throw std::runtime_error("Missing shaders directory");
}
void run(GLFWwindow *window, int argc, char **argv) {
    glapi::load();
    auto root = resources(argv[0]);
    App a{};
    a.window = window;
    a.controls();
    Scene scene(root / "shaders", argc > 1 ? fs::path(argv[1]) : root / "assets/keep.obj", argc == 1);
    std::cout << "OpenGL " << glGetString(GL_VERSION) << ", " << glGetString(GL_RENDERER) << std::endl;
    double last = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        double now = glfwGetTime();
        float dt = float(std::min(now - last, .12));
        last = now;
        if (w <= 0 || h <= 0) {
            glfwWaitEvents();
            last = glfwGetTime();
            continue;
        }
        if (!a.paused) {
            a.time += dt;
            if (scene.original)
                a.gait.advance(dt);
        }
        if (a.camera.freeView && a.focused) {
            a.camera.applyMouseMotion(dt);
            a.camera.walk(window, dt);
        }
        scene.draw(a, w, h);
        glfwSwapBuffers(window);
        if (a.paused && !a.camera.freeView) {
            glfwWaitEvents();
            // 等待输入期间的时间不计入下一帧位移。
            last = glfwGetTime();
        } else
            glfwPollEvents();
    }
}
int main(int argc, char **argv) {
    preferWslGpu();
    glfwSetErrorCallback([](int, const char *s) { std::cerr << s << '\n'; });
    if (!glfwInit())
        return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow *window = glfwCreateWindow(1280, 800, "移动城堡", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    int status = 0;
    try {
        run(window, argc, argv);
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        status = 1;
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return status;
}
