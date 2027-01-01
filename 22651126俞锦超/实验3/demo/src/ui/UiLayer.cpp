#include "ui/UiLayer.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <cstdio>

namespace {

// 深色蓝调主题：与 3D 场景的冷暖灯光呼应，控件使用圆角与柔和边框。
void applyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(14.0f, 12.0f);
    style.FramePadding = ImVec2(8.0f, 5.0f);
    style.ItemSpacing = ImVec2(8.0f, 7.0f);
    style.ItemInnerSpacing = ImVec2(6.0f, 5.0f);
    style.CellPadding = ImVec2(6.0f, 4.0f);
    style.WindowRounding = 10.0f;
    style.ChildRounding = 6.0f;
    style.FrameRounding = 5.0f;
    style.PopupRounding = 6.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 4.0f;
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.ScrollbarSize = 12.0f;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text] = ImVec4(0.90f, 0.93f, 0.97f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.56f, 0.64f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.065f, 0.09f, 0.94f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.07f, 0.085f, 0.115f, 0.90f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.085f, 0.115f, 0.97f);
    colors[ImGuiCol_Border] = ImVec4(0.24f, 0.31f, 0.42f, 0.55f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.105f, 0.125f, 0.165f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.16f, 0.20f, 0.28f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.20f, 0.27f, 0.38f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.075f, 0.095f, 0.135f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.09f, 0.12f, 0.17f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.45f, 0.75f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.35f, 0.65f, 0.95f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.55f, 0.80f, 1.00f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.15f, 0.23f, 0.34f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.22f, 0.35f, 0.52f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.26f, 0.46f, 0.72f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.13f, 0.20f, 0.31f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.18f, 0.28f, 0.43f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.22f, 0.35f, 0.54f, 1.00f);
    colors[ImGuiCol_Separator] = ImVec4(0.22f, 0.29f, 0.40f, 0.70f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.05f, 0.06f, 0.08f, 0.60f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.24f, 0.32f, 0.45f, 0.80f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.32f, 0.44f, 0.62f, 0.90f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.40f, 0.56f, 0.80f, 1.00f);
    colors[ImGuiCol_ResizeGrip] = ImVec4(0.30f, 0.45f, 0.65f, 0.35f);
}

}  // namespace

UiLayer::~UiLayer() {
    shutdown();
}

bool UiLayer::init(GLFWwindow* window, const std::string& fontPath, std::string& error) {
    if (mInitialized) {
        return true;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    // 不启用 ImGui 键盘导航：这样只有拖动滑块/弹出下拉框等活跃控件时才捕获键盘，
    // 漫游模式的 WASD 在普通点击面板后仍然立即可用。
    io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;  // 不在工作目录生成 imgui.ini
    applyTheme();

    // 加载中文字体（文泉驿微米黑，TTC 第 0 个字面）。
    // 1.92 起字形图集按需动态生成，使用完整中文字符范围也不会带来启动开销。
    ImFontConfig fontConfig;
    fontConfig.FontNo = 0;
    fontConfig.RasterizerMultiply = 1.05f;
    ImFont* font = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 16.0f, &fontConfig,
                                                io.Fonts->GetGlyphRangesChineseFull());
    if (font == nullptr) {
        std::fprintf(stderr, "[ui] 警告: 无法加载中文字体 %s，退回 ImGui 默认字体（中文可能无法显示）\n",
                     fontPath.c_str());
        io.Fonts->AddFontDefault();
    } else {
        std::printf("[ui] 已加载中文字体: %s\n", fontPath.c_str());
    }

    // install_callbacks = true：ImGui 接管鼠标/键盘/滚轮回调，
    // 并在内部链式调用此前由 main.cpp 安装的应用回调。
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true)) {
        error = "ImGui GLFW 后端初始化失败";
        ImGui::DestroyContext();
        return false;
    }
    if (!ImGui_ImplOpenGL3_Init("#version 330")) {
        error = "ImGui OpenGL3 后端初始化失败";
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        return false;
    }

    mInitialized = true;
    return true;
}

void UiLayer::shutdown() {
    if (!mInitialized) {
        return;
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    mInitialized = false;
}

void UiLayer::beginFrame() {
    if (!mInitialized) {
        return;
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UiLayer::render() {
    if (!mInitialized) {
        return;
    }
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool UiLayer::wantsMouse() const {
    return mInitialized && ImGui::GetIO().WantCaptureMouse;
}

bool UiLayer::wantsKeyboard() const {
    return mInitialized && ImGui::GetIO().WantCaptureKeyboard;
}
