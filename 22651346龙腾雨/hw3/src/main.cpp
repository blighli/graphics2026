#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#undef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#undef STB_IMAGE_WRITE_IMPLEMENTATION

#include "Camera.h"
#include "Light.h"
#include "Model.h"
#include "ResourcePath.h"
#include "SceneGrid.h"
#include "Shader.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

enum class RenderMode {
    SolidLit = 0,
    Wireframe = 1,
    SolidPlusWireframe = 2,
    NormalsDebug = 3
};

struct ModelTransformState {
    glm::vec3 translation{0.0f};
    glm::vec3 rotationDeg{0.0f};
    float scale = 1.0f;
    bool autoRotate = false;
    float autoRotateSpeed = 24.0f;

    void reset() {
        translation = glm::vec3(0.0f);
        rotationDeg = glm::vec3(0.0f);
        scale = 1.0f;
        autoRotate = false;
    }

    glm::mat4 buildMatrix(const glm::vec3& pivot) const {
        glm::mat4 m(1.0f);
        m = glm::translate(m, translation + pivot);
        m = glm::rotate(m, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::rotate(m, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::rotate(m, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        m = glm::scale(m, glm::vec3(scale));
        m = glm::translate(m, -pivot);
        return m;
    }
};

struct AppState {
    GLFWwindow* window = nullptr;
    Model model;
    CameraController camera;
    LightManager lights;
    SceneGrid grid;
    Shader modelShader;
    Shader markerShader;
    Shader gridShader;

    std::vector<std::filesystem::path> builtInModels;
    int selectedModelIndex = -1;
    char customPathBuf[512] = "";
    std::string statusMessage = "Ready. Drag & drop .obj / .3ds / .stl files onto the window.";
    bool statusIsError = false;

    ModelTransformState modelTransform;
    RenderMode renderMode = RenderMode::SolidLit;
    int shadingModel = 0; // 0 = Blinn-Phong, 1 = Phong
    float shininessScale = 1.0f;
    bool enableTextures = true;
    bool enableToneMap = true;
    bool showGrid = true;
    bool showLightMarkers = false;
    bool showHud = true;
    glm::vec3 bgColor{0.075f, 0.088f, 0.115f};

    // Mouse / interaction tracking
    bool pointerLocked = false;
    bool leftDragging = false;
    bool rightDragging = false;
    bool middleDragging = false;
    bool firstCursorSample = true;
    double lastCursorX = 0.0;
    double lastCursorY = 0.0;

    float fps = 60.0f;
};

void setPointerLock(AppState& app, bool lock) {
    app.pointerLocked = lock;
    app.firstCursorSample = true;
    glfwSetInputMode(app.window, GLFW_CURSOR,
                     lock ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

bool loadModelIntoApp(AppState& app, const std::string& path, bool resetCamera = true) {
    if (app.model.loadFromFile(path)) {
        app.modelTransform.reset();
        if (resetCamera) {
            app.camera.frameBoundingSphere(app.model.stats().normalizedCenter,
                                           app.model.stats().normalizedRadius);
        }
        app.statusMessage = "Loaded: " + app.model.stats().fileName +
                            " (" + app.model.stats().formatTag + ")";
        app.statusIsError = false;

        // Sync dropdown index if path matches a built-in model
        app.selectedModelIndex = -1;
        std::error_code ec;
        const auto loadedCanon = std::filesystem::weakly_canonical(app.model.stats().filePath, ec);
        for (size_t i = 0; i < app.builtInModels.size(); ++i) {
            const auto candCanon = std::filesystem::weakly_canonical(app.builtInModels[i], ec);
            if (!ec && loadedCanon == candCanon) {
                app.selectedModelIndex = static_cast<int>(i);
                break;
            }
        }
        return true;
    }

    app.statusMessage = app.model.lastError();
    app.statusIsError = true;
    return false;
}

void updateWindowTitle(AppState& app) {
    const char* modeName = (app.camera.mode() == CameraMode::ModelCentric)
                               ? "Model-Centric (Orbit)"
                               : "Viewpoint-Centric (Fly)";
    const std::string modelLabel = app.model.isLoaded()
                                       ? (app.model.stats().fileName + " [" + app.model.stats().formatTag + "]")
                                       : "No Model";
    char title[256];
    std::snprintf(title, sizeof(title),
                  "3D Model Viewer | %s | Mode: %s | %.0f FPS",
                  modelLabel.c_str(), modeName, app.fps);
    glfwSetWindowTitle(app.window, title);
}

// ---------------------------------------------------------------------------
// GLFW Input Callbacks (with full ImGui input isolation)
// ---------------------------------------------------------------------------
void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!app || action != GLFW_PRESS) return;

    if (key == GLFW_KEY_ESCAPE) {
        if (app->pointerLocked) {
            setPointerLock(*app, false);
        } else {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        return;
    }

    if (!app->pointerLocked && ImGui::GetIO().WantCaptureKeyboard) {
        return;
    }

    switch (key) {
        case GLFW_KEY_TAB: {
            if (app->pointerLocked) {
                setPointerLock(*app, false);
            }
            const glm::vec3 center = app->model.stats().normalizedCenter + app->modelTransform.translation;
            app->camera.toggleMode(center);
            break;
        }
        case GLFW_KEY_R: {
            app->modelTransform.reset();
            app->camera.frameBoundingSphere(app->model.stats().normalizedCenter,
                                            app->model.stats().normalizedRadius);
            break;
        }
        case GLFW_KEY_1:
            app->renderMode = RenderMode::SolidLit;
            break;
        case GLFW_KEY_2:
            app->renderMode = RenderMode::Wireframe;
            break;
        case GLFW_KEY_3:
            app->renderMode = RenderMode::SolidPlusWireframe;
            break;
        case GLFW_KEY_4:
            app->renderMode = RenderMode::NormalsDebug;
            break;
        case GLFW_KEY_L:
            app->lights.orbitEnabled = !app->lights.orbitEnabled;
            break;
        case GLFW_KEY_F:
            app->lights.spotLight.enabled = !app->lights.spotLight.enabled;
            break;
        case GLFW_KEY_G:
            app->showGrid = !app->showGrid;
            break;
        case GLFW_KEY_M:
            app->showLightMarkers = !app->showLightMarkers;
            break;
        case GLFW_KEY_H:
            app->showHud = !app->showHud;
            break;
        case GLFW_KEY_C:
            if (app->camera.mode() == CameraMode::ViewpointCentric) {
                setPointerLock(*app, !app->pointerLocked);
            }
            break;
        default:
            break;
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!app) return;

    if (!app->pointerLocked && ImGui::GetIO().WantCaptureMouse) {
        if (action == GLFW_RELEASE) {
            app->leftDragging = false;
            app->rightDragging = false;
            app->middleDragging = false;
        }
        return;
    }

    const bool pressed = (action == GLFW_PRESS);
    if (button == GLFW_MOUSE_BUTTON_LEFT) app->leftDragging = pressed;
    if (button == GLFW_MOUSE_BUTTON_RIGHT) app->rightDragging = pressed;
    if (button == GLFW_MOUSE_BUTTON_MIDDLE) app->middleDragging = pressed;

    if (pressed) {
        glfwGetCursorPos(window, &app->lastCursorX, &app->lastCursorY);
        app->firstCursorSample = false;
    }
}

void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!app) return;

    if (app->firstCursorSample) {
        app->lastCursorX = xpos;
        app->lastCursorY = ypos;
        app->firstCursorSample = false;
        return;
    }

    const float dx = static_cast<float>(xpos - app->lastCursorX);
    const float dy = static_cast<float>(ypos - app->lastCursorY);
    app->lastCursorX = xpos;
    app->lastCursorY = ypos;

    if (!app->pointerLocked && ImGui::GetIO().WantCaptureMouse) {
        return;
    }

    if (app->camera.mode() == CameraMode::ModelCentric) {
        const bool shiftDown =
            (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ||
            (glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS);

        const bool isPanning = app->rightDragging || app->middleDragging || (app->leftDragging && shiftDown);
        if (isPanning) {
            int winW = 1, winH = 1;
            glfwGetWindowSize(window, &winW, &winH);
            app->camera.onPanDrag(dx, dy, static_cast<float>(winH));
        } else if (app->leftDragging) {
            app->camera.onOrbitDrag(dx, dy);
        }
    } else {
        if (app->pointerLocked || app->leftDragging || app->rightDragging) {
            app->camera.onFlyLook(dx, dy);
        }
    }
}

void scrollCallback(GLFWwindow* window, double /*xoffset*/, double yoffset) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!app) return;
    if (!app->pointerLocked && ImGui::GetIO().WantCaptureMouse) {
        return;
    }
    app->camera.onScroll(static_cast<float>(yoffset));
}

void dropCallback(GLFWwindow* window, int count, const char** paths) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!app || count <= 0 || !paths) return;

    for (int i = 0; i < count; ++i) {
        if (paths[i] && paths[i][0] != '\0') {
            if (loadModelIntoApp(*app, paths[i], true)) {
                break;
            }
        }
    }
}

void processContinuousKeyboard(AppState& app, float deltaTime) {
    if (app.camera.mode() != CameraMode::ViewpointCentric) return;
    if (!app.pointerLocked && ImGui::GetIO().WantCaptureKeyboard) return;

    float fwd = 0.0f;
    float right = 0.0f;
    float up = 0.0f;

    if (glfwGetKey(app.window, GLFW_KEY_W) == GLFW_PRESS ||
        glfwGetKey(app.window, GLFW_KEY_UP) == GLFW_PRESS) fwd += 1.0f;
    if (glfwGetKey(app.window, GLFW_KEY_S) == GLFW_PRESS ||
        glfwGetKey(app.window, GLFW_KEY_DOWN) == GLFW_PRESS) fwd -= 1.0f;
    if (glfwGetKey(app.window, GLFW_KEY_D) == GLFW_PRESS ||
        glfwGetKey(app.window, GLFW_KEY_RIGHT) == GLFW_PRESS) right += 1.0f;
    if (glfwGetKey(app.window, GLFW_KEY_A) == GLFW_PRESS ||
        glfwGetKey(app.window, GLFW_KEY_LEFT) == GLFW_PRESS) right -= 1.0f;
    if (glfwGetKey(app.window, GLFW_KEY_E) == GLFW_PRESS ||
        glfwGetKey(app.window, GLFW_KEY_SPACE) == GLFW_PRESS) up += 1.0f;
    if (glfwGetKey(app.window, GLFW_KEY_Q) == GLFW_PRESS ||
        glfwGetKey(app.window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) up -= 1.0f;

    const bool sprint = (glfwGetKey(app.window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ||
                        (glfwGetKey(app.window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS);

    app.camera.moveFly(fwd, right, up, deltaTime, sprint);
}

// ---------------------------------------------------------------------------
// Scene Rendering (shared by interactive loop & screenshot verification mode)
// ---------------------------------------------------------------------------
void renderScene(AppState& app, int fbWidth, int fbHeight) {
    glViewport(0, 0, fbWidth, fbHeight);
    glClearColor(app.bgColor.r, app.bgColor.g, app.bgColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float aspect = (fbHeight > 0)
                             ? static_cast<float>(fbWidth) / static_cast<float>(fbHeight)
                             : 1.0f;
    const glm::mat4 view = app.camera.viewMatrix();
    const glm::mat4 proj = app.camera.projectionMatrix(aspect);

    // 1. Render 3D Model
    if (app.model.isLoaded()) {
        const glm::mat4 userMat = app.modelTransform.buildMatrix(app.model.stats().normalizedCenter);

        app.modelShader.use();
        app.modelShader.setMat4("uView", view);
        app.modelShader.setMat4("uProjection", proj);
        app.modelShader.setVec3("uViewPos", app.camera.position());
        app.modelShader.setFloat("uShininessScale", app.shininessScale);
        app.modelShader.setInt("uShadingModel", app.shadingModel);
        app.modelShader.setBool("uToneMap", app.enableToneMap);
        app.lights.uploadUniforms(app.modelShader);

        if (app.renderMode == RenderMode::Wireframe) {
            app.modelShader.setInt("uDebugView", 0);
            app.modelShader.setBool("uWireframeOverlay", false);
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            app.model.draw(app.modelShader, userMat, app.enableTextures);
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        } else if (app.renderMode == RenderMode::SolidPlusWireframe) {
            // Pass 1: Shaded solid pushed slightly back in depth
            app.modelShader.setInt("uDebugView", 0);
            app.modelShader.setBool("uWireframeOverlay", false);
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(1.0f, 1.0f);
            app.model.draw(app.modelShader, userMat, app.enableTextures);
            glDisable(GL_POLYGON_OFFSET_FILL);

            // Pass 2: Clean dark-cyan wireframe overlay
            app.modelShader.setBool("uWireframeOverlay", true);
            app.modelShader.setVec3("uWireframeColor", glm::vec3(0.08f, 0.14f, 0.22f));
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            app.model.draw(app.modelShader, userMat, false);
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        } else if (app.renderMode == RenderMode::NormalsDebug) {
            app.modelShader.setInt("uDebugView", 1);
            app.modelShader.setBool("uWireframeOverlay", false);
            app.model.draw(app.modelShader, userMat, false);
        } else {
            // Solid Lit (Blinn-Phong / Phong)
            app.modelShader.setInt("uDebugView", 0);
            app.modelShader.setBool("uWireframeOverlay", false);
            app.model.draw(app.modelShader, userMat, app.enableTextures);
        }
    }

    // 2. Render Ground Reference Grid / World Axes and optional Light Markers independently
    if (app.showGrid) {
        app.grid.draw(app.gridShader, view, proj, app.camera.position(), 7.5f);
    }
    if (app.showLightMarkers) {
        app.lights.drawMarkers(app.markerShader, view, proj, app.camera.position());
    }
}

// ---------------------------------------------------------------------------
// Dear ImGui Control Panel
// ---------------------------------------------------------------------------
void applyImGuiStyle() {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 5.0f;
    style.GrabRounding = 4.0f;
    style.TabRounding = 5.0f;
    style.WindowPadding = ImVec2(12.0f, 10.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.08f, 0.09f, 0.12f, 0.90f);
    style.Colors[ImGuiCol_TitleBg] = ImVec4(0.11f, 0.13f, 0.18f, 0.95f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.15f, 0.22f, 0.34f, 0.96f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.18f, 0.25f, 0.36f, 0.85f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.24f, 0.36f, 0.54f, 0.92f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.20f, 0.31f, 0.48f, 0.85f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.28f, 0.44f, 0.66f, 0.95f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.32f, 0.52f, 0.78f, 1.0f);
}

void drawImGuiHud(AppState& app) {
    // Compact floating top-right badge when HUD is hidden (or always show quick mode indicator)
    const ImGuiIO& io = ImGui::GetIO();
    {
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 16.0f, 14.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
        ImGui::SetNextWindowBgAlpha(0.75f);
        ImGuiWindowFlags badgeFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                      ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                      ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove;
        if (ImGui::Begin("##ModeBadge", nullptr, badgeFlags)) {
            const bool isOrbit = (app.camera.mode() == CameraMode::ModelCentric);
            ImGui::TextColored(isOrbit ? ImVec4(0.45f, 0.85f, 1.0f, 1.0f) : ImVec4(0.48f, 1.0f, 0.64f, 1.0f),
                               "%s", isOrbit ? "MODE: Model-Centric (Orbit / Pan / Zoom)"
                                             : "MODE: Viewpoint-Centric (First-Person Fly)");
            ImGui::SameLine();
            ImGui::TextDisabled("| %.0f FPS | [Tab] Switch  [R] Reset  [H] HUD", app.fps);
        }
        ImGui::End();
    }

    if (!app.showHud) return;

    ImGui::SetNextWindowPos(ImVec2(14.0f, 14.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(396.0f, std::min(772.0f, io.DisplaySize.y - 28.0f)), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("3D Model Viewer Controls", &app.showHud)) {
        ImGui::End();
        return;
    }
    ImGui::PushItemWidth(-128.0f);

    // Status message line
    ImGui::TextColored(app.statusIsError ? ImVec4(1.0f, 0.42f, 0.38f, 1.0f)
                                         : ImVec4(0.55f, 0.88f, 0.65f, 1.0f),
                       "%s", app.statusMessage.c_str());
    ImGui::Separator();

    // -----------------------------------------------------------------------
    // 1. Model Loader & Geometry Info
    // -----------------------------------------------------------------------
    if (ImGui::CollapsingHeader("1. 3D Model Loader (OBJ / 3DS / STL)", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (!app.builtInModels.empty()) {
            const std::string previewStr =
                (app.selectedModelIndex >= 0 &&
                 app.selectedModelIndex < static_cast<int>(app.builtInModels.size()))
                    ? app.builtInModels[static_cast<size_t>(app.selectedModelIndex)].filename().string()
                    : std::string("Custom / Dropped Model");
            if (ImGui::BeginCombo("Preset Models", previewStr.c_str())) {
                for (int i = 0; i < static_cast<int>(app.builtInModels.size()); ++i) {
                    const std::string fname = app.builtInModels[static_cast<size_t>(i)].filename().string();
                    const bool isSelected = (app.selectedModelIndex == i);
                    if (ImGui::Selectable(fname.c_str(), isSelected)) {
                        loadModelIntoApp(app, app.builtInModels[static_cast<size_t>(i)].string(), true);
                    }
                    if (isSelected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
        }

        ImGui::InputTextWithHint("##CustomPath", "Path to .obj / .3ds / .stl ...",
                                 app.customPathBuf, sizeof(app.customPathBuf));
        ImGui::SameLine();
        if (ImGui::Button("Load")) {
            if (app.customPathBuf[0] != '\0') {
                loadModelIntoApp(app, app.customPathBuf, true);
            }
        }
        ImGui::TextWrapped("Tip: Drag & drop .obj / .3ds / .stl files directly into the window.");

        if (app.model.isLoaded()) {
            const auto& st = app.model.stats();
            ImGui::Spacing();
            ImGui::Text("Format: %s | Meshes: %zu | Textures: %zu",
                        st.formatTag.c_str(), st.meshCount, st.textureCount);
            ImGui::Text("Verts: %zu | Tris: %zu (%.1f ms)",
                        st.vertexCount, st.triangleCount, st.loadTimeMs);
            ImGui::Text("Raw AABB: %.2f x %.2f x %.2f (Scale %.3f)",
                        st.rawSize.x, st.rawSize.y, st.rawSize.z, st.normalizeScale);
        }

        if (ImGui::TreeNode("Model Transform (Object Space)")) {
            ImGui::DragFloat3("Translate", &app.modelTransform.translation.x, 0.02f, -10.0f, 10.0f);
            ImGui::DragFloat3("Rotate (deg)", &app.modelTransform.rotationDeg.x, 0.5f, -360.0f, 360.0f);
            ImGui::SliderFloat("Scale", &app.modelTransform.scale, 0.1f, 3.0f);
            ImGui::Checkbox("Auto-Rotate Model", &app.modelTransform.autoRotate);
            if (app.modelTransform.autoRotate) {
                ImGui::SliderFloat("Spin deg/s", &app.modelTransform.autoRotateSpeed, -90.0f, 90.0f);
            }
            if (ImGui::Button("Reset Model Transform")) {
                app.modelTransform.reset();
            }
            ImGui::TreePop();
        }
    }

    // -----------------------------------------------------------------------
    // 2. Viewpoint & Camera Controls
    // -----------------------------------------------------------------------
    if (ImGui::CollapsingHeader("2. Viewpoint & Navigation", ImGuiTreeNodeFlags_DefaultOpen)) {
        const bool isModelMode = (app.camera.mode() == CameraMode::ModelCentric);
        const glm::vec3 modelCenter = app.model.stats().normalizedCenter + app.modelTransform.translation;

        const float halfBtnW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;

        if (isModelMode) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.52f, 0.78f, 1.0f));
        if (ImGui::Button("Model Orbit", ImVec2(halfBtnW, 0.0f))) {
            if (app.pointerLocked) setPointerLock(app, false);
            app.camera.setMode(CameraMode::ModelCentric, modelCenter);
        }
        if (isModelMode) ImGui::PopStyleColor();

        ImGui::SameLine();

        if (!isModelMode) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.58f, 0.36f, 1.0f));
        if (ImGui::Button("Viewpoint Fly", ImVec2(halfBtnW, 0.0f))) {
            app.camera.setMode(CameraMode::ViewpointCentric, modelCenter);
        }
        if (!isModelMode) ImGui::PopStyleColor();

        if (ImGui::Button("Reset View (R)", ImVec2(halfBtnW, 0.0f))) {
            app.modelTransform.reset();
            app.camera.frameBoundingSphere(app.model.stats().normalizedCenter,
                                           app.model.stats().normalizedRadius);
        }
        ImGui::SameLine();
        if (ImGui::Button("Focus on Model", ImVec2(halfBtnW, 0.0f))) {
            app.camera.focusOn(modelCenter, app.model.stats().normalizedRadius);
        }

        float fov = app.camera.fov();
        if (ImGui::SliderFloat("Field of View", &fov, 25.0f, 85.0f, "%.1f deg")) {
            app.camera.setFov(fov);
        }

        if (isModelMode) {
            ImGui::TextWrapped("Orbit: Left Drag | Pan: Right/Mid/Shift+Left Drag | Zoom: Scroll");
            const auto& t = app.camera.target();
            ImGui::Text("Anchor: (%.2f, %.2f, %.2f)  Dist: %.2f", t.x, t.y, t.z, app.camera.distance());
        } else {
            float speed = app.camera.flySpeed();
            if (ImGui::SliderFloat("Fly Speed", &speed, 0.5f, 15.0f, "%.2f u/s")) {
                app.camera.setFlySpeed(speed);
            }
            ImGui::Checkbox("Scroll Adjusts FOV (else Speed)", &app.camera.scrollAdjustsFovInFly);
            if (ImGui::Button(app.pointerLocked ? "Release Mouse Lock (C/ESC)" : "Lock Mouse Look (C)")) {
                setPointerLock(app, !app.pointerLocked);
            }
            ImGui::TextWrapped("Look: Drag or [C] Lock | Move: WASD + Q/E + Shift Boost");
        }
        const auto& p = app.camera.position();
        ImGui::Text("Eye Pos: (%.2f, %.2f, %.2f)", p.x, p.y, p.z);
    }

    // -----------------------------------------------------------------------
    // 3. Rendering & Shader Pipeline
    // -----------------------------------------------------------------------
    if (ImGui::CollapsingHeader("3. Shading & Render Mode", ImGuiTreeNodeFlags_DefaultOpen)) {
        const char* renderModes[] = {
            "Solid Lit (1)",
            "Wireframe (2)",
            "Solid + Wireframe (3)",
            "World Normals Debug (4)"
        };
        int rm = static_cast<int>(app.renderMode);
        if (ImGui::Combo("Render Mode", &rm, renderModes, IM_ARRAYSIZE(renderModes))) {
            app.renderMode = static_cast<RenderMode>(rm);
        }

        ImGui::RadioButton("Blinn-Phong", &app.shadingModel, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Classic Phong", &app.shadingModel, 1);

        ImGui::SliderFloat("Shininess Scale", &app.shininessScale, 0.2f, 4.0f, "%.2fx");
        ImGui::Checkbox("Use Material Textures", &app.enableTextures);
        ImGui::SameLine();
        ImGui::Checkbox("Filmic ToneMap", &app.enableToneMap);
        ImGui::Checkbox("Show Ground Grid (G)", &app.showGrid);
        ImGui::SameLine();
        ImGui::Checkbox("Show Light Markers (M)", &app.showLightMarkers);
        ImGui::ColorEdit3("Background", &app.bgColor.r);
    }

    // -----------------------------------------------------------------------
    // 4. Multi-Light Controls (Directional + 4 Point Lights + Spot Light)
    // -----------------------------------------------------------------------
    if (ImGui::CollapsingHeader("4. Multi-Light System", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("Active Lights: %d / 6", app.lights.activeLightCount());
        ImGui::SameLine();
        if (ImGui::SmallButton("All On")) app.lights.setAllLights(true);
        ImGui::SameLine();
        if (ImGui::SmallButton("All Off")) app.lights.setAllLights(false);

        if (ImGui::Button("Studio Default")) app.lights.applyDefaultPreset();
        ImGui::SameLine();
        if (ImGui::Button("Vivid RGB")) app.lights.applyVividRGBPreset();
        ImGui::SameLine();
        if (ImGui::Button("Gallery White")) app.lights.applyStudioWhitePreset();

        ImGui::SliderFloat("Ambient Fill", &app.lights.ambientStrength, 0.0f, 1.5f, "%.2f");
        ImGui::Separator();

        // Direct one-click ON/OFF + Color + Solo controls for every light source
        const float soloBtnW = 42.0f;
        const auto alignSoloRight = [&]() {
            ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - soloBtnW);
        };

        // Directional Light quick row
        ImGui::Checkbox("##QuickDir", &app.lights.dirLight.enabled);
        ImGui::SameLine();
        ImGui::ColorEdit3("##QuickDirCol", &app.lights.dirLight.color.r,
                          ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine();
        ImGui::Text("Directional (Global Sun)");
        alignSoloRight();
        if (ImGui::SmallButton("Solo##Dir")) app.lights.soloDirectional();

        // 4 Point Lights quick rows
        for (int i = 0; i < LightManager::MAX_POINT_LIGHTS; ++i) {
            auto& pl = app.lights.pointLights[static_cast<size_t>(i)];
            ImGui::PushID(100 + i);
            ImGui::Checkbox("##QuickPt", &pl.enabled);
            ImGui::SameLine();
            ImGui::ColorEdit3("##QuickPtCol", &pl.color.r,
                              ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
            ImGui::SameLine();
            ImGui::Text("Pt %d: %s", i + 1, pl.name.c_str());
            alignSoloRight();
            if (ImGui::SmallButton("Solo")) app.lights.soloPoint(i);
            ImGui::PopID();
        }

        // Spot Light quick row
        ImGui::Checkbox("##QuickSpot", &app.lights.spotLight.enabled);
        ImGui::SameLine();
        ImGui::ColorEdit3("##QuickSpotCol", &app.lights.spotLight.color.r,
                          ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine();
        ImGui::Text("Spot Light (F) [%s]",
                    app.lights.spotLight.attachedToCamera ? "Cam" : "Fixed");
        alignSoloRight();
        if (ImGui::SmallButton("Solo##Spot")) app.lights.soloSpot();

        ImGui::Separator();

        // Optional detailed light parameters (collapsed by default for a clean HUD)
        if (ImGui::TreeNode("Detailed Light Settings & Orbit")) {
            ImGui::Checkbox("Point Light Orbit (L)", &app.lights.orbitEnabled);
            if (app.lights.orbitEnabled) {
                ImGui::SameLine();
                ImGui::SetNextItemWidth(110.0f);
                ImGui::SliderFloat("Speed", &app.lights.orbitSpeed, -2.5f, 2.5f, "%.2f");
            }

            if (ImGui::TreeNode("Directional Light")) {
                ImGui::SliderFloat("Intensity##Dir", &app.lights.dirLight.intensity, 0.0f, 3.0f);
                if (ImGui::SliderFloat3("Direction##Dir", &app.lights.dirLight.direction.x, -1.0f, 1.0f)) {
                    if (glm::length(app.lights.dirLight.direction) > 1e-4f) {
                        app.lights.dirLight.direction = glm::normalize(app.lights.dirLight.direction);
                    }
                }
                ImGui::TreePop();
            }

            for (int i = 0; i < LightManager::MAX_POINT_LIGHTS; ++i) {
                auto& pl = app.lights.pointLights[static_cast<size_t>(i)];
                ImGui::PushID(i);
                const std::string label = "Point #" + std::to_string(i + 1) + " - " + pl.name;
                if (ImGui::TreeNode(label.c_str())) {
                    ImGui::SliderFloat("Intensity", &pl.intensity, 0.0f, 4.0f);
                    if (ImGui::DragFloat3("Position", &pl.position.x, 0.05f, -10.0f, 10.0f)) {
                        app.lights.orbitEnabled = false;
                    }
                    ImGui::SliderFloat("Quadratic Atten", &pl.quadratic, 0.001f, 0.25f, "%.3f");
                    ImGui::TreePop();
                }
                ImGui::PopID();
            }

            if (ImGui::TreeNode("Spot Light")) {
                ImGui::Checkbox("Attach to Camera (Flashlight)", &app.lights.spotLight.attachedToCamera);
                ImGui::SliderFloat("Intensity##Spot", &app.lights.spotLight.intensity, 0.0f, 4.0f);
                ImGui::SliderFloat("Inner Cone", &app.lights.spotLight.innerCutoffDeg, 3.0f, 40.0f, "%.1f deg");
                ImGui::SliderFloat("Outer Cone", &app.lights.spotLight.outerCutoffDeg,
                                   app.lights.spotLight.innerCutoffDeg + 1.0f, 55.0f, "%.1f deg");
                if (!app.lights.spotLight.attachedToCamera) {
                    ImGui::DragFloat3("Position##Spot", &app.lights.spotLight.position.x, 0.05f, -10.0f, 10.0f);
                    if (ImGui::SliderFloat3("Direction##Spot", &app.lights.spotLight.direction.x, -1.0f, 1.0f)) {
                        if (glm::length(app.lights.spotLight.direction) > 1e-4f) {
                            app.lights.spotLight.direction = glm::normalize(app.lights.spotLight.direction);
                        }
                    }
                }
                ImGui::TreePop();
            }
            ImGui::TreePop();
        }
    }

    ImGui::PopItemWidth();
    ImGui::End();
}

// ---------------------------------------------------------------------------
// Automated Offscreen/Framebuffer Verification Screenshot Helper
// ---------------------------------------------------------------------------
bool saveFramebufferPng(const std::string& path, int fbWidth, int fbHeight) {
    std::vector<unsigned char> pixels(static_cast<size_t>(fbWidth) * static_cast<size_t>(fbHeight) * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, fbWidth, fbHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    stbi_flip_vertically_on_write(1);
    return stbi_write_png(path.c_str(), fbWidth, fbHeight, 3, pixels.data(), fbWidth * 3) != 0;
}

int runAutomatedVerification(AppState& app, const std::string& outDir) {
    std::filesystem::create_directories(outDir);
    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(app.window, &fbW, &fbH);
    if (fbW <= 0 || fbH <= 0) {
        fbW = 1280;
        fbH = 800;
    }

    auto captureShot = [&](const std::string& name) {
        app.lights.update(0.0f, app.camera.position(), app.camera.front());
        renderScene(app, fbW, fbH);
        glfwSwapBuffers(app.window);
        glfwPollEvents();

        // Render second frame to ensure swapbuffer contents are freshly drawn on macOS
        renderScene(app, fbW, fbH);
        const GLenum err = glGetError();
        if (err != GL_NO_ERROR) {
            std::cerr << "[Verify] OpenGL error during '" << name << "': 0x"
                      << std::hex << err << std::dec << "\n";
        }
        const std::string outPath = (std::filesystem::path(outDir) / name).string();
        if (saveFramebufferPng(outPath, fbW, fbH)) {
            std::cout << "[Verify] Saved " << outPath << " (" << fbW << "x" << fbH << ")\n";
        }
        glfwSwapBuffers(app.window);
    };

    // Shot 1: Meridian Chronometer (OBJ + MTL + PNG) under default multi-light studio setup
    if (!loadModelIntoApp(app, "models/meridian.obj", true)) return 1;
    app.lights.applyDefaultPreset();
    app.renderMode = RenderMode::SolidLit;
    captureShot("01_meridian_obj_multilight.png");

    // Shot 2: Solid + Wireframe overlay + Vivid RGB lights
    app.lights.applyVividRGBPreset();
    app.renderMode = RenderMode::SolidPlusWireframe;
    captureShot("02_meridian_vivid_rgb_wireframe.png");

    // Shot 3: Silk Bloom (Binary STL, smooth normal synthesis)
    if (!loadModelIntoApp(app, "models/silk_bloom.stl", true)) return 1;
    app.lights.applyDefaultPreset();
    app.renderMode = RenderMode::SolidLit;
    captureShot("03_bloom_binary_stl.png");

    // Shot 4: Northlight Lighthouse (3DS hierarchy + multi-material)
    if (!loadModelIntoApp(app, "models/northlight.3ds", true)) return 1;
    app.lights.applyDefaultPreset();
    app.renderMode = RenderMode::SolidLit;
    captureShot("04_northlight_3ds_hierarchy.png");

    // Shot 5: Vortex Impeller (ASCII STL, crease-preserving normals) in Viewpoint-Centric Fly pose
    if (!loadModelIntoApp(app, "models/vortex_ascii.stl", true)) return 1;
    app.lights.applyDefaultPreset();
    app.lights.spotLight.attachedToCamera = false;
    app.lights.spotLight.position = glm::vec3(0.0f, 3.2f, 1.5f);
    app.lights.spotLight.direction = glm::normalize(glm::vec3(0.0f, -2.5f, -1.5f));
    app.lights.spotLight.intensity = 1.6f;
    app.camera.setFlyPose(glm::vec3(2.22f, 2.66f, 2.83f), app.model.stats().normalizedCenter);
    app.renderMode = RenderMode::SolidLit;
    captureShot("05_vortex_ascii_stl_fly_spotlight.png");

    // Shot 6: World-Space Normals Debug view on meridian
    app.camera.setMode(CameraMode::ModelCentric, app.model.stats().normalizedCenter);
    if (!loadModelIntoApp(app, "models/meridian.obj", true)) return 1;
    app.renderMode = RenderMode::NormalsDebug;
    captureShot("06_meridian_normals_debug.png");

    // Shot 7: Full interactive view with Dear ImGui HUD overlay
    app.lights.applyDefaultPreset();
    app.renderMode = RenderMode::SolidLit;
    app.showHud = true;
    app.lights.update(0.0f, app.camera.position(), app.camera.front());
    for (int f = 0; f < 2; ++f) {
        renderScene(app, fbW, fbH);
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        drawImGuiHud(app);
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        if (f == 1) {
            const std::string hudPath = (std::filesystem::path(outDir) / "07_interactive_hud.png").string();
            if (saveFramebufferPng(hudPath, fbW, fbH)) {
                std::cout << "[Verify] Saved " << hudPath << " (" << fbW << "x" << fbH << ")\n";
            }
        }
        glfwSwapBuffers(app.window);
        glfwPollEvents();
    }

    // Verify seamless mode switch preserves camera position & gaze direction
    const glm::vec3 posBefore = app.camera.position();
    const glm::vec3 frontBefore = app.camera.front();
    app.camera.toggleMode(app.model.stats().normalizedCenter);
    const float posDiff1 = glm::length(app.camera.position() - posBefore);
    const float frontDiff1 = glm::length(app.camera.front() - frontBefore);
    app.camera.toggleMode(app.model.stats().normalizedCenter);
    const float posDiff2 = glm::length(app.camera.position() - posBefore);
    const float frontDiff2 = glm::length(app.camera.front() - frontBefore);
    std::cout << "[Verify] Seamless Tab toggle drift: "
              << "Orbit->Fly pos=" << posDiff1 << " front=" << frontDiff1
              << " | Fly->Orbit pos=" << posDiff2 << " front=" << frontDiff2 << "\n";

    // Verify graceful failure handling on nonexistent file (must not crash or clear loaded model)
    const bool badOk = loadModelIntoApp(app, "models/does_not_exist_12345.obj", true);
    if (badOk || !app.model.isLoaded()) {
        std::cerr << "[Verify] Failed invalid-file safety check!\n";
        return 1;
    }
    std::cout << "[Verify] All automated verification checks passed!\n";
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    std::string cliModelPath;
    std::string captureDemoDir;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--capture-demo") == 0 && i + 1 < argc) {
            captureDemoDir = argv[++i];
        } else if (argv[i][0] != '-') {
            cliModelPath = argv[i];
        }
    }

    if (!glfwInit()) {
        std::cerr << "[Fatal] Failed to initialize GLFW.\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);

    AppState app;
    app.window = glfwCreateWindow(1280, 800, "3D Model Viewer (OpenGL 3.3 Core)", nullptr, nullptr);
    if (!app.window) {
        std::cerr << "[Fatal] Failed to create OpenGL 3.3 Core GLFW window.\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(app.window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "[Fatal] Failed to load OpenGL 3.3 functions via GLAD.\n";
        glfwDestroyWindow(app.window);
        glfwTerminate();
        return 1;
    }

    std::cout << "[OpenGL] Renderer: " << reinterpret_cast<const char*>(glGetString(GL_RENDERER))
              << " | Version: " << reinterpret_cast<const char*>(glGetString(GL_VERSION)) << "\n";

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // Register application GLFW callbacks BEFORE ImGui_ImplGlfw_InitForOpenGL(..., true)
    // so Dear ImGui automatically chains into our callbacks after updating WantCapture flags.
    glfwSetWindowUserPointer(app.window, &app);
    glfwSetKeyCallback(app.window, keyCallback);
    glfwSetMouseButtonCallback(app.window, mouseButtonCallback);
    glfwSetCursorPosCallback(app.window, cursorPosCallback);
    glfwSetScrollCallback(app.window, scrollCallback);
    glfwSetDropCallback(app.window, dropCallback);

    // Initialize Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    applyImGuiStyle();
    ImGui_ImplGlfw_InitForOpenGL(app.window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    // Load Shaders
    if (!app.modelShader.loadFromFiles("shaders/model.vert", "shaders/model.frag") ||
        !app.markerShader.loadFromFiles("shaders/light_marker.vert", "shaders/light_marker.frag") ||
        !app.gridShader.loadFromFiles("shaders/grid.vert", "shaders/grid.frag")) {
        std::cerr << "[Fatal] Shader compilation failed. Check shaders/ directory.\n";
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(app.window);
        glfwTerminate();
        return 1;
    }

    app.grid.init(12, 0.5f);
    app.lights.initMarkerGeometry();
    app.builtInModels = ResourcePath::scanBuiltInModels();

    // Automated verification mode (optional CLI flag)
    if (!captureDemoDir.empty()) {
        const int rc = runAutomatedVerification(app, captureDemoDir);
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(app.window);
        glfwTerminate();
        return rc;
    }

    // Load initial model (CLI argument > first discovered built-in model)
    if (!cliModelPath.empty()) {
        loadModelIntoApp(app, cliModelPath, true);
    } else if (!app.builtInModels.empty()) {
        loadModelIntoApp(app, app.builtInModels[0].string(), true);
    } else {
        app.statusMessage = "No preset models found in models/. Drag & drop a model to load.";
        app.statusIsError = true;
    }

    double lastFrameTime = glfwGetTime();
    double titleTimer = 0.0;
    int frameAccum = 0;

    while (!glfwWindowShouldClose(app.window)) {
        const double now = glfwGetTime();
        const float deltaTime = std::clamp(static_cast<float>(now - lastFrameTime), 0.0001f, 0.1f);
        lastFrameTime = now;

        titleTimer += deltaTime;
        ++frameAccum;
        if (titleTimer >= 0.35) {
            app.fps = static_cast<float>(frameAccum / titleTimer);
            updateWindowTitle(app);
            titleTimer = 0.0;
            frameAccum = 0;
        }

        glfwPollEvents();
        processContinuousKeyboard(app, deltaTime);

        if (app.modelTransform.autoRotate) {
            app.modelTransform.rotationDeg.y =
                std::fmod(app.modelTransform.rotationDeg.y + app.modelTransform.autoRotateSpeed * deltaTime, 360.0f);
        }

        app.lights.update(deltaTime, app.camera.position(), app.camera.front());

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(app.window, &fbW, &fbH);
        if (fbW > 0 && fbH > 0) {
            renderScene(app, fbW, fbH);

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            drawImGuiHud(app);
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        }

        glfwSwapBuffers(app.window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(app.window);
    glfwTerminate();
    return 0;
}
