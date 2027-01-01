#pragma once

#include <algorithm>
#include <cmath>

// 可切换的两种光照着色器程序。
enum class LightingModel : int {
    BlinnPhong = 0,  // 经典多光源 Blinn-Phong
    RayTracing = 1,  // 光线追踪（阴影 / 反射 / AO 射线）
};

// 渲染相关的全局开关与参数，由 ImGui 面板直接修改、main.cpp 持有。
struct RenderSettings {
    LightingModel lightingModel = LightingModel::RayTracing;

    // ---- 仅光线追踪模式生效 ----
    // 光线追踪通道按比例降低内部分辨率再双线性放大，以控制软件渲染下的每帧射线数量。
    float rayResolutionScale = 0.65f;
    bool rayShadows = true;           // 阴影射线
    bool rayReflections = true;       // 反射射线
    bool rayAmbientOcclusion = true;  // 环境遮蔽射线
    int shadowSamples = 3;            // 每个光源的阴影采样数（1-4）
    int aoSamples = 3;                // AO 采样数（1-4）
    float aoRadius = 0.35f;           // AO 采样半径（世界单位）

    // 后处理降噪（SVGF 风格边缘保持 À-Trous 小波滤波）。
    bool rayDenoise = true;
    int denoiseIterations = 4;        // 迭代轮数 1-4，对应步长 1 / 2 / 4 / 8

    // 地面网格贴图的 mipmap LOD 偏置（两种光照模型共用）：越大远处越平滑、越不容易走样。
    float textureLodBias = 0.75f;

    bool showUi = true;
};

// 计算 3D 场景实际渲染分辨率：
// Blinn-Phong 始终全分辨率；光线追踪按 rayResolutionScale 缩放。
inline void computeSceneRenderSize(int framebufferWidth, int framebufferHeight,
                                   const RenderSettings& settings,
                                   int& outWidth, int& outHeight) {
    float scale = 1.0f;
    if (settings.lightingModel == LightingModel::RayTracing) {
        scale = std::clamp(settings.rayResolutionScale, 0.25f, 1.0f);
    }
    outWidth = std::max(1, static_cast<int>(std::lround(static_cast<float>(framebufferWidth) * scale)));
    outHeight = std::max(1, static_cast<int>(std::lround(static_cast<float>(framebufferHeight) * scale)));
}
