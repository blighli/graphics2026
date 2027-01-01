# ============================================================
# 实验 3：复杂三维模型显示（OpenGL 3.3 Core + Assimp + Dear ImGui）
#
# 支持两种配置入口：
#   cmake -S src -B build -G Ninja        （以 src/ 为工程根目录）
#   cmake -S .   -B build -G Ninja        （由上一级 CMakeLists.txt 转交）
# ============================================================
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.16)
    project(experiment3 LANGUAGES CXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 生成 compile_commands.json，方便 IDE 跳转与诊断。
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 可执行文件统一输出到构建目录根部（build/main）。
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# 实验根目录 = src/ 的上一级；资源（已转换好的模型、字体、贴图）放在 实验3/assets。
get_filename_component(EXP3_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

# ---- 系统依赖 ----
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(ZLIB REQUIRED)   # texture/ImageLoader.cpp 用它解码 PNG

# ---- Dear ImGui（源码随项目放在 src/lib/imgui，静态库）----
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui")
add_library(imgui STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp"
)
target_include_directories(imgui PUBLIC
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)
target_link_libraries(imgui PUBLIC
    glfw
    OpenGL::GL
    ${CMAKE_DL_LIBS}
)
target_compile_features(imgui PUBLIC cxx_std_17)

# ---- Open Asset Import Library（头文件 + 预编译共享库放在 src/lib/assimp）----
set(ASSIMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/assimp")
set(ASSIMP_LIB_DIR "${ASSIMP_DIR}/lib")
set(ASSIMP_LIBRARY "${ASSIMP_LIB_DIR}/libassimp.so.6")
if(NOT EXISTS "${ASSIMP_LIBRARY}")
    message(FATAL_ERROR "找不到随项目分发的 Assimp 共享库: ${ASSIMP_LIBRARY}")
endif()
add_library(assimp_local SHARED IMPORTED)
set_target_properties(assimp_local PROPERTIES
    IMPORTED_LOCATION "${ASSIMP_LIBRARY}"
    IMPORTED_SONAME "libassimp.so.6"
    INTERFACE_INCLUDE_DIRECTORIES "${ASSIMP_DIR}/include"
)

# ---- 源文件：按模块划分，main.cpp 只做统一装配与事件分发 ----
add_executable(main
    main.cpp

    model/AssimpImporter.cpp
    model/ModelProcessor.cpp
    model/ModelLoader.cpp
    scene/Mesh.cpp
    scene/Scene.cpp

    raytrace/Bvh.cpp
    raytrace/RayTraceScene.cpp

    interaction/OrbitCamera.cpp
    interaction/WalkCamera.cpp
    interaction/InteractionController.cpp

    lighting/Lighting.cpp

    render/Renderer.cpp
    shader/Shader.cpp

    texture/ImageLoader.cpp
    texture/Texture.cpp

    ui/UiLayer.cpp
    ui/ControlPanel.cpp
)

target_include_directories(main PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(main PRIVATE
    imgui
    assimp_local
    glfw
    OpenGL::GL
    GLEW::GLEW
    ZLIB::ZLIB
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(main PRIVATE -Wall -Wextra -Wpedantic)
endif()

# 着色器目录与资源目录在编译期写死为源码树中的绝对路径，
# 修改着色器后无需重新构建、从任意工作目录启动都能找到最新资源。
target_compile_definitions(main PRIVATE
    EXP3_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shader"
    EXP3_ASSET_DIR="${EXP3_ROOT}/assets"
)

# 运行时共享库搜索路径：可执行文件直接链接随项目分发的 libassimp.so.6，
# 它的传递依赖（libdraco/libminizip/libpugixml）也都在 src/lib/assimp/lib 中。
# --disable-new-dtags 生成 DT_RPATH，使传递依赖同样能按该路径查找。
set_target_properties(main PROPERTIES
    BUILD_RPATH "${ASSIMP_LIB_DIR}"
    INSTALL_RPATH "$ORIGIN/../src/lib/assimp/lib"
)
if(UNIX AND NOT APPLE)
    target_link_options(main PRIVATE "-Wl,--disable-new-dtags")
endif()
