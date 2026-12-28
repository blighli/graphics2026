#pragma once

#include <string>

class Scene;
class InteractionController;
class Lighting;
struct RenderSettings;

// 每帧把应用各模块的可编辑状态交给控制面板。
// 面板只通过指针直接修改这些状态，不拥有它们；需要 main.cpp 执行的命令
// （切换模型、重置视角、退出）通过 UiCommands 返回，由主循环统一处理。
struct UiContext {
    RenderSettings* settings = nullptr;
    Lighting* lighting = nullptr;
    Scene* scene = nullptr;
    InteractionController* interaction = nullptr;
    int* selectedFormat = nullptr;        // 当前选中的模型格式索引（0=OBJ, 1=3DS, 2=STL）

    const std::string* statusMessage = nullptr;  // 最近一次模型加载结果
    bool statusIsError = false;

    float fps = 0.0f;
    float frameMs = 0.0f;
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    int renderWidth = 0;
    int renderHeight = 0;
};

// 控制面板在一帧内产生的操作请求。
struct UiCommands {
    int loadModelFormat = -1;     // >= 0 表示请求加载该格式索引的模型
    bool resetActiveView = false; // 重置当前浏览模式的视角
    bool resetAllViews = false;   // 重置所有视角
    bool quitRequested = false;   // 请求退出程序
};

// Dear ImGui 控制面板：模型格式、材质、光照模型（Blinn-Phong / 光线追踪）、
// 多光源编辑、光线追踪参数、视点浏览方式切换与快捷键提示。
// 所有控件按标签页组织，修改即时生效。
class ControlPanel {
public:
    // 绘制整块面板并返回本帧的操作请求。必须在 UiLayer::beginFrame() 之后调用。
    UiCommands draw(const UiContext& ctx);

private:
    void drawHeader(const UiContext& ctx);
    void drawModelTab(const UiContext& ctx, UiCommands& commands);
    void drawLightingTab(const UiContext& ctx);
    void drawViewTab(const UiContext& ctx, UiCommands& commands);
    void drawMaterialSection(const UiContext& ctx);
    void drawLightingModelSection(const UiContext& ctx);
    void drawLightsSection(const UiContext& ctx);
    void drawViewSection(const UiContext& ctx, UiCommands& commands);
    void drawFooter(const UiContext& ctx, UiCommands& commands);
};
