// ============================================================
// 实验 3：复杂三维模型显示（OpenGL 3.3 Core + Assimp + Dear ImGui）
//
// 模块划分（src/ 下）：
//   model/        Assimp 导入 OBJ/3DS/STL + 归一化 + 法线处理（纯 CPU 数据）
//   scene/        GPU 网格上传、地面、材质、场景状态
//   raytrace/     世界空间三角形 -> BVH -> 纹理缓冲（供光线追踪着色器遍历）
//   shader/       着色器封装（GLSL #include 展开、编译、uniform 缓存）与 GLSL 源码
//   lighting/     多光源（平行光/点光源/聚光灯）参数与 uniform 上传
//   render/       G-buffer 几何通道 + Blinn-Phong / 光线追踪光照通道
//   interaction/  模型中心轨道相机（旋转/平移/缩放）与视点中心漫游相机
//   texture/      PNG 解码与 OpenGL 纹理（地面网格贴图、截图保存）
//   ui/           UiLayer（ImGui 后端封装）+ ControlPanel（按钮/滑块/光源编辑等）
//   lib/          Dear ImGui 源码 + Assimp 头文件与共享库
//
// 本文件只做统一装配：窗口与 GL 初始化、把 GLFW 事件转发给 InteractionController、
// 把 UI 命令应用到各模块、驱动主循环与截图；模块之间互不直接监听事件。
// ============================================================

#include "interaction/InteractionController.h"
#include "lighting/Lighting.h"
#include "model/ModelLoader.h"
#include "render/RenderSettings.h"
#include "render/Renderer.h"
#include "scene/Scene.h"
#include "texture/ImageLoader.h"
#include "ui/ControlPanel.h"
#include "ui/UiLayer.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace {

constexpr int kWindowWidth = 1360;
constexpr int kWindowHeight = 820;

struct Options {
    std::string screenshotPath;        // 非空时渲染若干帧后截图退出
    int frames = 3;
    int modelFormat = 0;               // 0=OBJ, 1=3DS, 2=STL
    LightingModel lightingModel = LightingModel::RayTracing;
    ViewMode viewMode = ViewMode::Orbit;
    bool showUi = true;
};

// 所有运行时对象集中在这里，保证 GL 资源在窗口销毁之前析构。
struct AppState {
    explicit AppState(GLFWwindow* w) : window(w) {}

    GLFWwindow* window = nullptr;

    // 交互与场景状态
    InteractionController interaction;
    Lighting lighting;
    Scene scene;
    ModelLoader modelLoader;
    RenderSettings settings;

    // 渲染与界面
    Renderer renderer;
    UiLayer ui;
    ControlPanel panel;

    std::string shaderDir;
    std::string assetDir;
    int selectedFormat = 0;

    std::string statusMessage;
    bool statusIsError = false;
    std::string lastRenderError;
    std::string windowTitle;

    bool screenshotRequested = false;  // F12：在下一帧末尾保存截图
    int screenshotCounter = 0;
    double pendingScroll = 0.0;         // 滚轮事件缓存，等 ImGui 更新完捕获状态后再分发

    float fps = 0.0f;
    float frameMs = 0.0f;
};

// 优先使用当前目录下的 shader/assets（例如把资源复制到运行目录时），
// 否则回退到编译期记录的源码树绝对路径。
std::string resolveDir(const std::string& local, const std::string& builtin) {
    std::error_code ec;
    if (std::filesystem::exists(local, ec)) {
        return local;
    }
    return builtin;
}

std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

// ---------------- 状态更新辅助 ----------------

void setLoadedStatus(AppState& app) {
    const ModelStats& stats = app.scene.modelStats();
    char buffer[256];
    std::snprintf(buffer, sizeof(buffer), "已加载 %s：%d 顶点 / %d 三角形（%.1f ms）",
                  stats.formatName.c_str(), static_cast<int>(stats.vertices),
                  static_cast<int>(stats.triangles), static_cast<double>(stats.loadMs));
    app.statusMessage = buffer;
    app.statusIsError = false;
}

// 加载指定格式的模型；失败时保持旧模型并回退 selectedFormat。
bool applyModelLoad(AppState& app, int formatIndex) {
    std::string error;
    if (!app.scene.loadModel(app.assetDir, formatIndex, error)) {
        app.statusMessage = "加载失败: " + error;
        app.statusIsError = true;
        const int fallback = app.scene.currentFormat();
        if (fallback >= 0) {
            app.selectedFormat = fallback;
        }
        std::fprintf(stderr, "[model] %s\n", app.statusMessage.c_str());
        return false;
    }

    app.selectedFormat = formatIndex;
    setLoadedStatus(app);
    // 新模型的包围球已归一化到统一尺寸，这里同步重置两套相机以保持构图一致。
    app.interaction.resetAllViews(app.scene.modelCenter(), app.scene.modelRadius());
    return true;
}

void updateWindowTitle(AppState& app) {
    const auto& formats = ModelLoader::supportedFormats();
    const std::string format = formats[static_cast<std::size_t>(
        std::clamp(app.selectedFormat, 0, static_cast<int>(formats.size()) - 1))].id;
    const char* lighting = app.settings.lightingModel == LightingModel::RayTracing
                               ? "Ray Tracing"
                               : "Blinn-Phong";
    // 窗口标题栏使用英文：部分 WSLg / Wayland 窗口管理器无法正确显示中文标题。
    const char* view = app.interaction.mode() == ViewMode::Orbit ? "Orbit" : "Walk";
    std::string title = "Experiment 3 - Complex 3D Model Viewer | " + format + " | " + lighting +
                        " | " + view;
    if (!app.settings.showUi) {
        title += " | F1: Show UI";
    }
    if (title != app.windowTitle) {
        app.windowTitle = title;
        glfwSetWindowTitle(app.window, title.c_str());
    }
}

// ---------------- 截图（开发/验证用） ----------------

bool captureScreenshot(const std::string& path, int width, int height, std::string& error) {
    if (!path.empty()) {
        const std::filesystem::path parent = std::filesystem::path(path).parent_path();
        if (!parent.empty()) {
            std::error_code ec;
            std::filesystem::create_directories(parent, ec);
        }
    }

    std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // OpenGL 原点在左下角，PNG 原点在左上角，翻转行序。
    const std::size_t rowBytes = static_cast<std::size_t>(width) * 3;
    std::vector<unsigned char> flipped(pixels.size());
    for (int y = 0; y < height; ++y) {
        std::memcpy(flipped.data() + static_cast<std::size_t>(y) * rowBytes,
                    pixels.data() + static_cast<std::size_t>(height - 1 - y) * rowBytes,
                    rowBytes);
    }
    return ImageLoader::savePNG(path, width, height, 3, flipped.data(), error);
}

// ---------------- GLFW 事件回调：统一转发到 AppState ----------------
// 这些回调在 UiLayer::init 之前安装；ImGui 后端随后安装自己的回调，
// 并在内部链式调用这里安装的回调。

void cursorPosCallback(GLFWwindow* window, double x, double y) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (app != nullptr) {
        app->interaction.onCursorPos(x, y);
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (app == nullptr) {
        return;
    }
    // 在面板上按下鼠标时不启动相机拖动；松开事件始终转发，确保拖动能正常结束。
    if (action == GLFW_PRESS && app->ui.wantsMouse()) {
        return;
    }
    app->interaction.onMouseButton(button, action);
}

void scrollCallback(GLFWwindow* window, double /*xOffset*/, double yOffset) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (app != nullptr) {
        // 先缓存滚轮增量：此时 ImGui 的捕获状态还是上一帧的，
        // 主循环调用 ui.beginFrame() 后再根据最新状态决定给面板还是相机。
        app->pendingScroll += yOffset;
    }
}

void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (app == nullptr) {
        return;
    }

    // 界面开关与退出始终可用，不受 ImGui 键盘捕获影响。
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_F1) {
            app->settings.showUi = !app->settings.showUi;
            return;
        }
        if (key == GLFW_KEY_ESCAPE) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            return;
        }
        if (key == GLFW_KEY_F12) {
            app->screenshotRequested = true;
            return;
        }
    }

    // 松开事件必须转发，否则按住移动键时切到面板会导致按键状态卡住。
    if (action == GLFW_RELEASE) {
        app->interaction.onKey(key, action);
        return;
    }

    // ImGui 正在编辑控件（例如拖动滑块、弹出下拉框）时不响应相机快捷键。
    if (app->ui.wantsKeyboard()) {
        return;
    }

    if (action == GLFW_PRESS) {
        switch (key) {
            case GLFW_KEY_R:
                app->interaction.resetActiveView(app->scene.modelCenter(), app->scene.modelRadius());
                std::printf("[interaction] 当前视角已重置\n");
                break;
            case GLFW_KEY_V: {
                const ViewMode next = app->interaction.mode() == ViewMode::Orbit
                                          ? ViewMode::Walk
                                          : ViewMode::Orbit;
                app->interaction.setMode(next);
                std::printf("[interaction] 视点浏览方式: %s\n",
                            next == ViewMode::Orbit ? "模型中心（轨道）" : "视点中心（漫游）");
                break;
            }
            case GLFW_KEY_1:
                app->settings.lightingModel = LightingModel::BlinnPhong;
                std::printf("[render] 光照模型: Blinn-Phong\n");
                break;
            case GLFW_KEY_2:
                app->settings.lightingModel = LightingModel::RayTracing;
                std::printf("[render] 光照模型: Ray Tracing\n");
                break;
            default:
                break;
        }
    }

    // 移动键（WASD/QE/Space/Ctrl/Shift）等交给 InteractionController 记录状态。
    app->interaction.onKey(key, action);
}

// ---------------- 命令行参数解析 ----------------

bool parseOptions(int argc, char** argv, Options& options) {
    const auto& formats = ModelLoader::supportedFormats();
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--screenshot" && i + 1 < argc) {
            options.screenshotPath = argv[++i];
        } else if (arg == "--frames" && i + 1 < argc) {
            options.frames = std::max(1, std::atoi(argv[++i]));
        } else if (arg == "--model" && i + 1 < argc) {
            const std::string value = toLower(argv[++i]);
            bool matched = false;
            for (int f = 0; f < static_cast<int>(formats.size()); ++f) {
                if (value == toLower(formats[static_cast<std::size_t>(f)].id)) {
                    options.modelFormat = f;
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                // 接受纯数字 0 / 1 / 2；"xyz" 这类非数字字符串不能经 atoi 变成 0。
                const bool digitsOnly = !value.empty() &&
                                        std::all_of(value.begin(), value.end(), [](unsigned char c) {
                                            return std::isdigit(c) != 0;
                                        });
                const int index = digitsOnly ? std::atoi(value.c_str()) : -1;
                if (index < 0 || index >= static_cast<int>(formats.size())) {
                    std::fprintf(stderr, "无效的 --model 参数: %s（可选 obj / 3ds / stl 或 0 / 1 / 2）\n",
                                 value.c_str());
                    return false;
                }
                options.modelFormat = index;
            }
        } else if (arg == "--lighting" && i + 1 < argc) {
            const std::string value = toLower(argv[++i]);
            if (value == "blinn" || value == "blinn-phong" || value == "bp" || value == "0") {
                options.lightingModel = LightingModel::BlinnPhong;
            } else if (value == "ray" || value == "raytracing" || value == "ray-tracing" ||
                       value == "rt" || value == "1") {
                options.lightingModel = LightingModel::RayTracing;
            } else {
                std::fprintf(stderr, "无效的 --lighting 参数: %s（可选 blinn / ray）\n", value.c_str());
                return false;
            }
        } else if (arg == "--view" && i + 1 < argc) {
            const std::string value = toLower(argv[++i]);
            if (value == "orbit" || value == "0") {
                options.viewMode = ViewMode::Orbit;
            } else if (value == "walk" || value == "1") {
                options.viewMode = ViewMode::Walk;
            } else {
                std::fprintf(stderr, "无效的 --view 参数: %s（可选 orbit / walk）\n", value.c_str());
                return false;
            }
        } else if (arg == "--no-ui") {
            options.showUi = false;
        } else if (arg == "--ui") {
            options.showUi = true;
        } else if (arg == "--help" || arg == "-h") {
            std::printf(
                "用法: %s [选项]\n"
                "  --model <obj|3ds|stl>       启动时加载的模型格式（默认 obj）\n"
                "  --lighting <blinn|ray>      启动时的光照模型（默认 ray）\n"
                "  --view <orbit|walk>         启动时的视点浏览方式（默认 orbit）\n"
                "  --no-ui                     启动时隐藏 ImGui 控制面板（F1 可恢复）\n"
                "  --screenshot <out.png>      渲染若干帧后保存截图并退出\n"
                "  --frames <N>                截图前渲染的帧数（默认 3）\n"
                "  --help                      显示本帮助\n",
                argv[0]);
            std::exit(0);
        } else {
            std::fprintf(stderr, "未知参数: %s（使用 --help 查看用法）\n", arg.c_str());
            return false;
        }
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    Options options;
    if (!parseOptions(argc, argv, options)) {
        return 1;
    }

    if (!glfwInit()) {
        std::fprintf(stderr, "GLFW 初始化失败\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    // 不开启默认帧缓冲 MSAA：G-buffer 为单采样，且降分辨率光线追踪结果需要
    // 用 glBlitFramebuffer 放大到默认帧缓冲（采样数不同时 OpenGL 禁止缩放拷贝）。
    glfwWindowHint(GLFW_SAMPLES, 0);

    GLFWwindow* window = glfwCreateWindow(kWindowWidth, kWindowHeight,
                                          "Experiment 3 - Complex 3D Model Viewer", nullptr, nullptr);
    if (window == nullptr) {
        std::fprintf(stderr, "创建窗口失败（需要 OpenGL 3.3 Core）\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(options.screenshotPath.empty() ? 1 : 0);

    glewExperimental = GL_TRUE;
    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK) {
        // WSLg 通过 EGL 提供 OpenGL，没有 GLX display，GLEW 会返回
        // GLEW_ERROR_NO_GLX_DISPLAY；但核心 GL 函数指针已经加载完成。
        const bool usableWithoutGlx =
            glewStatus == GLEW_ERROR_NO_GLX_DISPLAY &&
            glGenVertexArrays != nullptr && glCreateShader != nullptr;
        if (!usableWithoutGlx) {
            std::fprintf(stderr, "GLEW 初始化失败: %s\n", glewGetErrorString(glewStatus));
            glfwDestroyWindow(window);
            glfwTerminate();
            return 1;
        }
        std::fprintf(stderr, "警告: 当前环境无 GLX display（WSLg/EGL），GLEW 继续以核心函数运行\n");
    }
    // GLEW 在 core profile 下可能留下一个无效枚举错误，先清掉。
    while (glGetError() != GL_NO_ERROR) {
    }

    std::printf("OpenGL: %s\n", glGetString(GL_VERSION));
    std::printf("Renderer: %s\n", glGetString(GL_RENDERER));

    int exitCode = 0;
    {
        AppState app(window);
        glfwSetWindowUserPointer(window, &app);

        app.shaderDir = resolveDir("shader", EXP3_SHADER_DIR);
        app.assetDir = resolveDir("assets", EXP3_ASSET_DIR);
        app.settings.lightingModel = options.lightingModel;
        app.settings.showUi = options.showUi;

        std::string error;
        bool ready = true;
        if (!app.scene.init(app.assetDir, error)) {
            std::fprintf(stderr, "场景初始化失败: %s\n", error.c_str());
            ready = false;
        }
        if (ready && !app.renderer.init(app.shaderDir, error)) {
            std::fprintf(stderr, "渲染器初始化失败: %s\n", error.c_str());
            ready = false;
        }

        // 先安装应用回调，再初始化 ImGui（ImGui 后端会链式调用这些回调）。
        glfwSetCursorPosCallback(window, cursorPosCallback);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        glfwSetScrollCallback(window, scrollCallback);
        glfwSetKeyCallback(window, keyCallback);

        if (ready && !app.ui.init(window, app.assetDir + "/fonts/wqy-microhei.ttc", error)) {
            std::fprintf(stderr, "UI 初始化失败: %s\n", error.c_str());
            ready = false;
        }

        if (!ready) {
            exitCode = 1;
        } else {
            // 跟踪初始光标位置，避免第一次拖动出现大跳变。
            double initialX = 0.0;
            double initialY = 0.0;
            glfwGetCursorPos(window, &initialX, &initialY);
            app.interaction.onCursorPos(initialX, initialY);

            app.selectedFormat = 0;
            setLoadedStatus(app);
            if (options.modelFormat != 0) {
                applyModelLoad(app, options.modelFormat);
            }
            app.interaction.setMode(options.viewMode);
            app.interaction.resetAllViews(app.scene.modelCenter(), app.scene.modelRadius());
            updateWindowTitle(app);

            std::printf("[app] 模型目录: %s\n", app.assetDir.c_str());
            std::printf("[app] 着色器目录: %s\n", app.shaderDir.c_str());
            std::printf("[app] 操作: 左键旋转 / 右键平移 / 滚轮缩放；V 切换漫游；R 重置；1/2 切光照；F1 面板\n");

            double lastTime = glfwGetTime();
            int frameIndex = 0;
            bool screenshotSaved = false;

            while (!glfwWindowShouldClose(window)) {
                const double now = glfwGetTime();
                const float dt = static_cast<float>(std::clamp(now - lastTime, 0.0, 0.1));
                lastTime = now;

                // 指数滑动平均统计帧时间（每帧刷新，面板显示更及时）。
                if (dt > 0.0001f) {
                    const float instantMs = dt * 1000.0f;
                    app.frameMs = app.frameMs <= 0.0f ? instantMs
                                                       : app.frameMs * 0.85f + instantMs * 0.15f;
                    app.fps = app.frameMs > 0.0f ? 1000.0f / app.frameMs : 0.0f;
                }

                glfwPollEvents();

                int framebufferWidth = 0;
                int framebufferHeight = 0;
                glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
                if (framebufferWidth <= 0 || framebufferHeight <= 0) {
                    glfwWaitEventsTimeout(0.05);
                    continue;
                }
                app.interaction.setViewportHeight(framebufferHeight);
                app.interaction.update(dt);

                // ---- 1. 构建 ImGui 界面并收集命令（隐藏面板时仍推进空帧）----
                app.ui.beginFrame();

                // beginFrame() 已根据最新鼠标位置计算 WantCaptureMouse：
                // 指针在面板上时滚轮交给 ImGui 滚动面板，否则用于相机缩放 / 前后移动。
                if (app.pendingScroll != 0.0) {
                    if (!app.ui.wantsMouse()) {
                        app.interaction.onScroll(app.pendingScroll);
                    }
                    app.pendingScroll = 0.0;
                }

                UiCommands commands;
                if (app.settings.showUi) {
                    int renderWidth = 0;
                    int renderHeight = 0;
                    computeSceneRenderSize(framebufferWidth, framebufferHeight, app.settings,
                                           renderWidth, renderHeight);

                    UiContext context;
                    context.settings = &app.settings;
                    context.lighting = &app.lighting;
                    context.scene = &app.scene;
                    context.interaction = &app.interaction;
                    context.selectedFormat = &app.selectedFormat;
                    context.statusMessage = &app.statusMessage;
                    context.statusIsError = app.statusIsError;
                    context.fps = app.fps;
                    context.frameMs = app.frameMs;
                    context.framebufferWidth = framebufferWidth;
                    context.framebufferHeight = framebufferHeight;
                    context.renderWidth = renderWidth;
                    context.renderHeight = renderHeight;
                    commands = app.panel.draw(context);
                }

                // ---- 2. 统一处理面板产生的命令 ----
                if (commands.quitRequested) {
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                }
                if (commands.loadModelFormat >= 0) {
                    applyModelLoad(app, commands.loadModelFormat);
                }
                if (commands.resetActiveView) {
                    app.interaction.resetActiveView(app.scene.modelCenter(), app.scene.modelRadius());
                }
                if (commands.resetAllViews) {
                    app.interaction.resetAllViews(app.scene.modelCenter(), app.scene.modelRadius());
                }
                updateWindowTitle(app);

                // ---- 3. 3D 渲染 ----
                int renderWidth = 0;
                int renderHeight = 0;
                computeSceneRenderSize(framebufferWidth, framebufferHeight, app.settings,
                                       renderWidth, renderHeight);

                std::string renderError;
                const bool renderReady = app.renderer.resize(renderWidth, renderHeight, renderError);
                if (!renderReady && renderError != app.lastRenderError) {
                    app.lastRenderError = renderError;
                    std::fprintf(stderr, "[render] %s\n", renderError.c_str());
                }

                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                glViewport(0, 0, framebufferWidth, framebufferHeight);
                glDisable(GL_SCISSOR_TEST);
                glDisable(GL_FRAMEBUFFER_SRGB);
                glClearColor(0.020f, 0.030f, 0.050f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

                if (renderReady) {
                    const glm::mat4 view = app.interaction.viewMatrix();
                    const glm::mat4 projection = app.interaction.projectionMatrix(
                        static_cast<float>(renderWidth) / static_cast<float>(renderHeight));
                    app.renderer.drawScene(app.scene, app.lighting, app.settings, view, projection,
                                           app.interaction.position(), framebufferWidth,
                                           framebufferHeight);
                }

                // ---- 4. 在 3D 画面之上绘制 ImGui（无面板时绘制数据为空）----
                app.ui.render();

                // ---- 5. 截图：F12 即时保存；命令行 --screenshot 到帧数后保存并退出 ----
                if (app.screenshotRequested) {
                    app.screenshotRequested = false;
                    ++app.screenshotCounter;
                    char name[64];
                    std::snprintf(name, sizeof(name), "screenshot_%03d.png", app.screenshotCounter);
                    std::string captureError;
                    if (captureScreenshot(name, framebufferWidth, framebufferHeight, captureError)) {
                        std::printf("[screenshot] F12 已保存: %s\n", name);
                    } else {
                        std::fprintf(stderr, "截图失败: %s\n", captureError.c_str());
                    }
                }

                ++frameIndex;
                if (!options.screenshotPath.empty() && frameIndex >= options.frames) {
                    std::string captureError;
                    if (captureScreenshot(options.screenshotPath, framebufferWidth, framebufferHeight,
                                          captureError)) {
                        std::printf("[screenshot] 已保存: %s\n", options.screenshotPath.c_str());
                        screenshotSaved = true;
                    } else {
                        std::fprintf(stderr, "截图失败: %s\n", captureError.c_str());
                    }
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                }

                glfwSwapBuffers(window);
            }

            if (!options.screenshotPath.empty() && !screenshotSaved) {
                std::fprintf(stderr, "截图未生成\n");
                exitCode = 1;
            }
        }
        // AppState 在此析构：UiLayer、Renderer、Scene 的 GL 资源先于窗口释放。
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
