# Dear ImGui v1.92.9b（随项目分发的源码）

本目录为 Dear ImGui 官方仓库 <https://github.com/ocornut/imgui> 的 `v1.92.9b` 标签版本中，
本实验用到的核心文件与 GLFW / OpenGL3 后端文件副本，许可证见 `LICENSE.txt`（MIT）。

## 文件清单

- 核心：`imgui.cpp/.h`、`imgui_draw.cpp`、`imgui_tables.cpp`、`imgui_widgets.cpp`、
  `imgui_internal.h`、`imconfig.h`、`imstb_rectpack.h`、`imstb_textedit.h`、`imstb_truetype.h`
- 后端：`backends/imgui_impl_glfw.h/.cpp`、`backends/imgui_impl_opengl3.h/.cpp`、
  `backends/imgui_impl_opengl3_loader.h`

`src/CMakeLists.txt` 把这些文件编成静态库 `imgui`，由 `src/ui/UiLayer.cpp` 初始化并驱动；
OpenGL3 后端自带精简加载器，与主程序的 GLEW 互不冲突。
