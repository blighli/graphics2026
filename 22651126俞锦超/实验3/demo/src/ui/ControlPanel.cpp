#include "ui/ControlPanel.h"

#include "interaction/InteractionController.h"
#include "lighting/Lighting.h"
#include "render/RenderSettings.h"
#include "scene/Scene.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <filesystem>
#include <string>

namespace {

constexpr float kPanelWidth = 392.0f;
constexpr float kRadToDeg = 57.2957795f;

ImVec4 accentColor() {
    return ImVec4(0.50f, 0.78f, 1.00f, 1.0f);
}

ImVec4 okColor() {
    return ImVec4(0.52f, 0.90f, 0.62f, 1.0f);
}

ImVec4 errorColor() {
    return ImVec4(1.00f, 0.48f, 0.45f, 1.0f);
}

// 带颜色强调的分节标题。
void sectionTitle(const char* text) {
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, accentColor());
    ImGui::SeparatorText(text);
    ImGui::PopStyleColor();
}

// 灰色说明文字，自动换行。
void hintText(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
}

const char* lightingModelDescription(LightingModel model) {
    if (model == LightingModel::BlinnPhong) {
        return "经典 Blinn-Phong：每个光源计算 Lambert 漫反射 + 半程向量高光，"
               "适合快速交互与观察多光源叠加效果。";
    }
    return "实时光线追踪：在 G-buffer 主命中之上发射阴影、反射、AO 二级射线，"
           "带软阴影、一次弹射反射与环境遮蔽；可调采样数与分辨率。";
}

}  // namespace

UiCommands ControlPanel::draw(const UiContext& ctx) {
    UiCommands commands;
    if (ctx.settings == nullptr || ctx.lighting == nullptr || ctx.scene == nullptr ||
        ctx.interaction == nullptr || ctx.selectedFormat == nullptr) {
        return commands;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float panelHeight = std::max(260.0f, viewport->WorkSize.y - 32.0f);
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + 16.0f, viewport->WorkPos.y + 16.0f),
                            ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(kPanelWidth, panelHeight), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.95f);

    if (!ImGui::Begin("控制面板", nullptr, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return commands;
    }

    drawHeader(ctx);

    if (ImGui::BeginTabBar("panel_tabs", ImGuiTabBarFlags_None)) {
        if (ImGui::BeginTabItem("模型与材质")) {
            drawModelTab(ctx, commands);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("光照")) {
            drawLightingTab(ctx);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("视点与系统")) {
            drawViewTab(ctx, commands);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
    return commands;
}

void ControlPanel::drawHeader(const UiContext& ctx) {
    ImGui::PushStyleColor(ImGuiCol_Text, accentColor());
    ImGui::PushFont(nullptr, 21.0f);
    ImGui::TextUnformatted("复杂三维模型显示");
    ImGui::PopFont();
    ImGui::PopStyleColor();

    ImGui::TextDisabled("实验 3 · OpenGL 3.3 · Assimp · Dear ImGui");
    ImGui::TextDisabled("FPS %.1f (%.1f ms)  ·  场景 %d x %d  ·  渲染 %d x %d",
                        static_cast<double>(ctx.fps), static_cast<double>(ctx.frameMs),
                        ctx.framebufferWidth, ctx.framebufferHeight,
                        ctx.renderWidth, ctx.renderHeight);
    ImGui::Separator();
}

// ------------------------------------------------------------------
// 标签页 1：模型与材质
// ------------------------------------------------------------------

void ControlPanel::drawModelTab(const UiContext& ctx, UiCommands& commands) {
    sectionTitle("模型文件格式");

    const auto& formats = ModelLoader::supportedFormats();
    for (int i = 0; i < static_cast<int>(formats.size()); ++i) {
        if (i > 0) {
            ImGui::SameLine();
        }
        // RadioButton 本身就是一个按钮；点击后 selectedFormat 立即更新，
        // 这里把它转换成“请求主循环加载新格式”的命令。
        if (ImGui::RadioButton(formats[static_cast<std::size_t>(i)].id.c_str(),
                               ctx.selectedFormat, i)) {
            commands.loadModelFormat = i;
        }
    }

    const int selected = std::clamp(*ctx.selectedFormat, 0, static_cast<int>(formats.size()) - 1);
    hintText(formats[static_cast<std::size_t>(selected)].description.c_str());

    if (ImGui::Button("重新加载当前模型", ImVec2(-FLT_MIN, 0.0f))) {
        commands.loadModelFormat = selected;
    }

    sectionTitle("已加载模型信息");
    const ModelStats& stats = ctx.scene->modelStats();
    const std::string fileName = std::filesystem::path(stats.sourcePath).filename().string();
    ImGui::Text("格式: %s    文件: %s", stats.formatName.c_str(), fileName.c_str());
    ImGui::Text("顶点: %d    三角形: %d", static_cast<int>(stats.vertices),
                static_cast<int>(stats.triangles));
    ImGui::TextDisabled("导入原始: %d 顶点 / %d 三角形，处理耗时 %.1f ms",
                        static_cast<int>(stats.rawVertices), static_cast<int>(stats.rawTriangles),
                        static_cast<double>(stats.loadMs));

    const glm::vec3 size = ctx.scene->modelData().boundsSize();
    ImGui::Text("包围盒: %.2f x %.2f x %.2f（最大边归一化为 2.0）",
                static_cast<double>(size.x), static_cast<double>(size.y),
                static_cast<double>(size.z));
    ImGui::TextDisabled("AABB 中心已移到 (0, 1, 0)，模型底部贴合地面 y = 0");

    if (ctx.statusMessage != nullptr && !ctx.statusMessage->empty()) {
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ctx.statusIsError ? errorColor() : okColor());
        ImGui::TextWrapped("%s", ctx.statusMessage->c_str());
        ImGui::PopStyleColor();
    }

    drawMaterialSection(ctx);
}

void ControlPanel::drawMaterialSection(const UiContext& ctx) {
    sectionTitle("模型材质");
    ModelMaterial& material = ctx.scene->modelMaterial();

    // 颜色/滑块修改会立刻写回 Scene，下一帧的 G-buffer 通道直接生效。
    ImGui::ColorEdit3("基础色", &material.baseColor.x);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("模型在直接光照下的反照率（线性 RGB，0~1）。");
    }
    ImGui::SliderFloat("粗糙度", &material.roughness, 0.04f, 1.0f, "%.2f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Blinn-Phong 中决定高光指数；光线追踪中决定 GGX 高光宽度与反射清晰度。");
    }
    ImGui::SliderFloat("金属度", &material.metallic, 0.0f, 1.0f, "%.2f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("0 = 电介质（漫反射为主），1 = 金属（漫反射减弱、高光带基础色）。");
    }
    ImGui::SliderFloat("高光强度", &material.specular, 0.0f, 1.5f, "%.2f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("同时缩放两种光照模型中的镜面反射强度。");
    }
}

// ------------------------------------------------------------------
// 标签页 2：光照（光照模型 + 多光源）
// ------------------------------------------------------------------

void ControlPanel::drawLightingTab(const UiContext& ctx) {
    drawLightingModelSection(ctx);
    drawLightsSection(ctx);
}

void ControlPanel::drawLightingModelSection(const UiContext& ctx) {
    sectionTitle("光照着色器");

    RenderSettings& settings = *ctx.settings;
    int modelIndex = static_cast<int>(settings.lightingModel);
    if (ImGui::RadioButton("Blinn-Phong 多光源", &modelIndex, 0)) {
        settings.lightingModel = LightingModel::BlinnPhong;
    }
    if (ImGui::RadioButton("光线追踪 (Ray Tracing)", &modelIndex, 1)) {
        settings.lightingModel = LightingModel::RayTracing;
    }
    hintText(lightingModelDescription(settings.lightingModel));

    ImGui::Spacing();
    ImGui::SliderFloat("曝光", &ctx.lighting->exposure, 0.30f, 3.0f, "%.2f");
    ImGui::ColorEdit3("环境光", &ctx.lighting->ambient.x);
    ImGui::SliderFloat("贴图 Mip 偏置", &settings.textureLodBias, 0.0f, 3.0f, "%.2f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("地面网格贴图的 mipmap LOD 偏置（两种光照模型共用）：\n"
                          "增大后远处像素采样更高 mip 层级，减轻网格线闪烁与摩尔纹。");
    }

    if (settings.lightingModel == LightingModel::RayTracing) {
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, accentColor());
        ImGui::TextUnformatted("光线追踪参数");
        ImGui::PopStyleColor();

        ImGui::Checkbox("阴影射线（软阴影）", &settings.rayShadows);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("向每个光源的光源表面采样点发射遮挡射线；\n"
                              "被模型遮挡的区域只保留环境光。");
        }
        ImGui::Checkbox("反射射线（一次弹射）", &settings.rayReflections);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("沿镜面反射方向求交：命中模型/地面则着色，\n"
                              "未命中则采样天空，叠加菲涅尔项。");
        }
        ImGui::Checkbox("环境遮蔽 AO 射线", &settings.rayAmbientOcclusion);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("在法线半球内余弦采样短距离遮挡射线，\n"
                              "在缝隙与模型底部形成接触阴影。");
        }

        // 采样数用“浮点滑块 + 四舍五入”呈现：整数滑块的抓取块在 1.92 中
        // 会与居中数值错位，这里统一成与实际整数范围 1~4 等价的浮点滑块。
        ImGui::BeginDisabled(!settings.rayShadows);
        float shadowSamples = static_cast<float>(settings.shadowSamples);
        if (ImGui::SliderFloat("阴影采样", &shadowSamples, 1.0f, 4.0f, "%.0f")) {
            settings.shadowSamples = std::clamp(static_cast<int>(std::lround(shadowSamples)), 1, 4);
        }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("每个光源的阴影采样数：越大软阴影越平滑，开销线性增加。");
        }

        ImGui::BeginDisabled(!settings.rayAmbientOcclusion);
        float aoSamples = static_cast<float>(settings.aoSamples);
        if (ImGui::SliderFloat("AO 采样", &aoSamples, 1.0f, 4.0f, "%.0f")) {
            settings.aoSamples = std::clamp(static_cast<int>(std::lround(aoSamples)), 1, 4);
        }
        ImGui::SliderFloat("AO 半径", &settings.aoRadius, 0.05f, 1.00f, "%.2f m");
        ImGui::EndDisabled();

        ImGui::SliderFloat("追踪分辨率", &settings.rayResolutionScale, 0.50f, 1.00f, "%.2fx");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("光线追踪通道的内部分辨率比例（结果双线性放大到窗口）。\n"
                              "降低可显著减少每帧射线数量。");
        }

        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, accentColor());
        ImGui::TextUnformatted("后处理降噪");
        ImGui::PopStyleColor();

        ImGui::Checkbox("降噪（À-Trous 小波）", &settings.rayDenoise);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("SVGF 风格的边缘保持 À-Trous 小波滤波：\n"
                              "以法线、深度、反照率与亮度方差为引导权重，\n"
                              "在线性 HDR 空间平滑阴影 / 反射 / AO 噪点并保留轮廓。");
        }
        ImGui::BeginDisabled(!settings.rayDenoise);
        float denoiseIterations = static_cast<float>(settings.denoiseIterations);
        if (ImGui::SliderFloat("降噪迭代", &denoiseIterations, 1.0f, 4.0f, "%.0f")) {
            settings.denoiseIterations = std::clamp(static_cast<int>(std::lround(denoiseIterations)), 1, 4);
        }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("À-Trous 迭代轮数：第 i 轮步长为 2^i 像素，轮数越多降噪越强、开销越大。");
        }
    }
}

void ControlPanel::drawLightsSection(const UiContext& ctx) {
    Lighting& lighting = *ctx.lighting;
    std::vector<Light>& lights = lighting.lights();

    sectionTitle("多光源设置");

    int enabledCount = 0;
    int removeIndex = -1;

    for (int i = 0; i < static_cast<int>(lights.size()); ++i) {
        Light& light = lights[static_cast<std::size_t>(i)];
        if (light.enabled) {
            ++enabledCount;
        }

        ImGui::PushID(i);
        const std::string title = light.name + (light.enabled ? "" : "（已关闭）");
        const ImGuiTreeNodeFlags flags = (i == 0) ? ImGuiTreeNodeFlags_DefaultOpen : 0;
        if (ImGui::CollapsingHeader(title.c_str(), flags)) {
            ImGui::Checkbox("启用", &light.enabled);
            ImGui::SameLine();
            if (ImGui::SmallButton("移除")) {
                removeIndex = i;
            }

            int typeIndex = static_cast<int>(light.type);
            const char* typeNames[] = {"平行光", "点光源", "聚光灯"};
            if (ImGui::Combo("类型", &typeIndex, typeNames, 3)) {
                light.type = static_cast<LightType>(typeIndex);
            }
            ImGui::ColorEdit3("颜色", &light.color.x);
            ImGui::SliderFloat("强度", &light.intensity, 0.0f, 100.0f, "%.1f");

            if (light.type == LightType::Directional) {
                ImGui::SliderFloat3("传播方向", &light.direction.x, -1.0f, 1.0f, "%.2f");
                ImGui::SliderFloat("光源半径", &light.sourceRadius, 0.0f, 1.0f, "%.2f");
            } else {
                ImGui::SliderFloat3("位置", &light.position.x, -6.0f, 6.0f, "%.2f");
                if (light.type == LightType::Spot) {
                    ImGui::SliderFloat3("传播方向", &light.direction.x, -1.0f, 1.0f, "%.2f");
                    ImGui::SliderFloat("内锥角", &light.innerConeDeg, 1.0f, 60.0f, "%.0f°");
                    ImGui::SliderFloat("外锥角", &light.outerConeDeg, 2.0f, 85.0f, "%.0f°");
                }
                ImGui::SliderFloat("范围", &light.range, 1.0f, 40.0f, "%.1f");
                ImGui::SliderFloat("光源半径", &light.sourceRadius, 0.0f, 1.0f, "%.2f");
            }
        }
        ImGui::PopID();
    }

    if (removeIndex >= 0) {
        if (lights[static_cast<std::size_t>(removeIndex)].enabled) {
            --enabledCount;
        }
        lighting.removeLight(removeIndex);
    }

    ImGui::Spacing();
    const bool full = static_cast<int>(lights.size()) >= kMaxLights;
    ImGui::BeginDisabled(full);
    if (ImGui::Button("+ 点光源")) {
        lighting.addLight(LightType::Point);
    }
    ImGui::SameLine();
    if (ImGui::Button("+ 聚光灯")) {
        lighting.addLight(LightType::Spot);
    }
    ImGui::SameLine();
    if (ImGui::Button("+ 平行光")) {
        lighting.addLight(LightType::Directional);
    }
    ImGui::EndDisabled();

    if (ImGui::Button("恢复默认三灯布光", ImVec2(-FLT_MIN, 0.0f))) {
        lighting.resetDefaults();
    }

    ImGui::TextDisabled("光源 %d 个，已启用 %d 个（上限 %d）",
                        static_cast<int>(lights.size()), enabledCount, kMaxLights);
    hintText("默认布光：暖色点光主光 + 冷色平行光补光 + 洋红聚光轮廓光。"
             "切换、增删或调整任意光源会实时反映到两种光照模型中。");
}

// ------------------------------------------------------------------
// 标签页 3：视点浏览与系统
// ------------------------------------------------------------------

void ControlPanel::drawViewTab(const UiContext& ctx, UiCommands& commands) {
    drawViewSection(ctx, commands);
    drawFooter(ctx, commands);
}

void ControlPanel::drawViewSection(const UiContext& ctx, UiCommands& commands) {
    sectionTitle("视点浏览方式");

    InteractionController& interaction = *ctx.interaction;
    int modeIndex = static_cast<int>(interaction.mode());
    if (ImGui::RadioButton("模型中心 · 轨道浏览", &modeIndex, 0)) {
        interaction.setMode(ViewMode::Orbit);
    }
    if (ImGui::RadioButton("视点中心 · 场景漫游", &modeIndex, 1)) {
        interaction.setMode(ViewMode::Walk);
    }

    ImGui::Spacing();
    if (interaction.mode() == ViewMode::Orbit) {
        hintText("以模型为中心：\n"
                 "  · 左键拖动：绕模型旋转\n"
                 "  · 右键 / 中键拖动：平移模型中心\n"
                 "  · 滚轮：拉近 / 推远（缩放）");
        const OrbitCamera& camera = interaction.orbitCamera();
        ImGui::Text("偏航 %.1f°  俯仰 %.1f°  距离 %.2f",
                    static_cast<double>(camera.yaw() * kRadToDeg),
                    static_cast<double>(camera.pitch() * kRadToDeg),
                    static_cast<double>(camera.distance()));
    } else {
        hintText("以视点为中心：\n"
                 "  · W / A / S / D：前 / 左 / 后 / 右移动\n"
                 "  · Q / E（或 Ctrl / 空格）：下降 / 上升\n"
                 "  · 按住 Shift：加速   拖动鼠标：环视\n"
                 "  · 滚轮：沿视线方向前后推拉");
        const glm::vec3 position = interaction.walkCamera().position();
        ImGui::Text("视点位置 (%.2f, %.2f, %.2f)",
                    static_cast<double>(position.x), static_cast<double>(position.y),
                    static_cast<double>(position.z));
    }

    ImGui::Spacing();
    if (ImGui::Button("重置当前视角", ImVec2(170.0f, 0.0f))) {
        commands.resetActiveView = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("重置全部视角", ImVec2(170.0f, 0.0f))) {
        commands.resetAllViews = true;
    }
}

void ControlPanel::drawFooter(const UiContext& ctx, UiCommands& commands) {
    sectionTitle("界面与程序");

    if (ImGui::Button("隐藏面板 (F1)", ImVec2(170.0f, 0.0f))) {
        ctx.settings->showUi = false;
    }
    ImGui::SameLine();
    if (ImGui::Button("退出程序 (Esc)", ImVec2(170.0f, 0.0f))) {
        commands.quitRequested = true;
    }

    ImGui::Spacing();
    hintText("快捷键：F1 显示/隐藏面板，V 切换视点浏览方式，R 重置当前视角，"
             "1 / 2 切换 Blinn-Phong / 光线追踪，F12 保存截图，Esc 退出。");
    hintText("面板被隐藏后按 F1 可重新显示；鼠标悬停在面板上时不会触发相机操作。");
}
