cmake_minimum_required(VERSION 3.16)
project(ModelViewer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    # Needed if GLFW is built from source on macOS; harmless when using system GLFW.
    enable_language(OBJC)
endif()

include(FetchContent)

# ---------------------------------------------------------------------------
# 1. OpenGL
# ---------------------------------------------------------------------------
find_package(OpenGL REQUIRED)

# ---------------------------------------------------------------------------
# 2. GLFW (prefer system / Homebrew, fallback to third_party/glfw or FetchContent)
# ---------------------------------------------------------------------------
find_package(glfw3 3.3 CONFIG QUIET)
if(glfw3_FOUND)
    message(STATUS "[ModelViewer] Using system GLFW3")
    set(MODELVIEWER_GLFW_TARGET glfw)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw/CMakeLists.txt")
    message(STATUS "[ModelViewer] Using vendored third_party/glfw")
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw" EXCLUDE_FROM_ALL)
    set(MODELVIEWER_GLFW_TARGET glfw)
else()
    message(STATUS "[ModelViewer] GLFW3 not found locally; fetching GLFW 3.4 via FetchContent")
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG        3.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glfw)
    set(MODELVIEWER_GLFW_TARGET glfw)
endif()

# ---------------------------------------------------------------------------
# 3. Assimp (prefer system / Homebrew, fallback to third_party/assimp or FetchContent)
# ---------------------------------------------------------------------------
find_package(assimp CONFIG QUIET)
if(assimp_FOUND)
    message(STATUS "[ModelViewer] Using system Assimp")
    set(MODELVIEWER_ASSIMP_TARGET assimp::assimp)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/assimp/CMakeLists.txt")
    message(STATUS "[ModelViewer] Using vendored third_party/assimp")
    set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_3DS_IMPORTER ON CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_STL_IMPORTER ON CACHE BOOL "" FORCE)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/third_party/assimp" EXCLUDE_FROM_ALL)
    set(MODELVIEWER_ASSIMP_TARGET assimp::assimp)
else()
    message(STATUS "[ModelViewer] Assimp not found locally; fetching Assimp via FetchContent")
    set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_3DS_IMPORTER ON CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_STL_IMPORTER ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        assimp
        GIT_REPOSITORY https://github.com/assimp/assimp.git
        GIT_TAG        v5.4.3
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(assimp)
    set(MODELVIEWER_ASSIMP_TARGET assimp::assimp)
endif()

# ---------------------------------------------------------------------------
# 4. Vendored GLAD (OpenGL 3.3 Core)
# ---------------------------------------------------------------------------
add_library(glad STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/src/glad.c"
)
target_include_directories(glad SYSTEM PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/include"
)

# ---------------------------------------------------------------------------
# 5. Vendored GLM (Header-only)
# ---------------------------------------------------------------------------
add_library(glm_headers INTERFACE)
target_include_directories(glm_headers SYSTEM INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm"
)

# ---------------------------------------------------------------------------
# 6. Vendored stb (Header-only)
# ---------------------------------------------------------------------------
add_library(stb_headers INTERFACE)
target_include_directories(stb_headers SYSTEM INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb"
)

# ---------------------------------------------------------------------------
# 7. Vendored Dear ImGui (Core + GLFW + OpenGL3)
# ---------------------------------------------------------------------------
add_library(imgui STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/imgui.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/imgui_draw.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/imgui_tables.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/imgui_widgets.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_glfw.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_opengl3.cpp"
)
target_include_directories(imgui SYSTEM PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/backends"
)
target_link_libraries(imgui PUBLIC
    ${MODELVIEWER_GLFW_TARGET}
)
if(APPLE)
    target_compile_definitions(imgui PRIVATE GL_SILENCE_DEPRECATION)
endif()

# ---------------------------------------------------------------------------
# 8. Main Application Target
# ---------------------------------------------------------------------------
add_executable(ModelViewer
    "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp"
)

target_include_directories(ModelViewer PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(ModelViewer PRIVATE
    glad
    ${MODELVIEWER_GLFW_TARGET}
    ${MODELVIEWER_ASSIMP_TARGET}
    glm_headers
    stb_headers
    imgui
    OpenGL::GL
)

if(APPLE)
    target_compile_definitions(ModelViewer PRIVATE GL_SILENCE_DEPRECATION)
    target_link_libraries(ModelViewer PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
endif()

if(MSVC)
    target_compile_options(ModelViewer PRIVATE /W4 /utf-8)
    target_compile_definitions(ModelViewer PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
    target_compile_options(ModelViewer PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# 9. Automatically copy shaders/ and models/ to the runtime output directory
# ---------------------------------------------------------------------------
add_custom_target(sync_viewer_assets ALL
    DEPENDS ModelViewer
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:ModelViewer>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/models"
        "$<TARGET_FILE_DIR:ModelViewer>/models"
    COMMENT "Copying shaders/ and models/ to output directory..."
)
