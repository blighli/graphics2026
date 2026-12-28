#pragma once

#include <string>

struct GLFWwindow;

// Dear ImGui 的生命周期与后端封装：
//   * 创建上下文、配置暗色主题、加载中文字体；
//   * 初始化 GLFW + OpenGL3 后端（自动接管并链式调用已安装的 GLFW 回调）；
//   * 提供 beginFrame()/render() 与输入捕获查询 wantsMouse()/wantsKeyboard()。
// 面板里的具体控件放在 ui/ControlPanel，保持“后端”与“界面内容”分离。
class UiLayer {
public:
    UiLayer() = default;
    ~UiLayer();

    UiLayer(const UiLayer&) = delete;
    UiLayer& operator=(const UiLayer&) = delete;

    // 必须在安装好应用自己的 GLFW 回调之后再调用：
    // ImGui 后端会安装自己的回调，并在其中调用之前保存的用户回调。
    bool init(GLFWwindow* window, const std::string& fontPath, std::string& error);
    void shutdown();

    void beginFrame();
    void render();

    // 鼠标/键盘是否正被 ImGui 控件占用（main.cpp 据此屏蔽相机输入）。
    bool wantsMouse() const;
    bool wantsKeyboard() const;

    bool initialized() const { return mInitialized; }

private:
    bool mInitialized = false;
};
