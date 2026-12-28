#pragma once

#include <glm/glm.hpp>

#include <string>
#include <vector>

class Shader;

// 单帧最多上传的光源数量，与 common/lighting.glsl 中 MAX_LIGHTS 保持一致。
constexpr int kMaxLights = 8;

enum class LightType : int {
    Directional = 0,  // 平行光：只有方向
    Point = 1,        // 点光源：位置 + 距离衰减
    Spot = 2,         // 聚光灯：位置 + 方向 + 内外锥角
};

// 一个光源的全部可调参数。UI 直接编辑这些字段，Lighting::upload 负责上传。
struct Light {
    std::string name;
    bool enabled = true;
    LightType type = LightType::Point;

    glm::vec3 position{3.0f, 3.5f, 3.0f};    // 点光源 / 聚光灯的位置
    glm::vec3 direction{0.0f, -1.0f, 0.0f}; // 平行光 / 聚光灯的传播方向
    glm::vec3 color{1.0f, 0.95f, 0.88f};    // 光色（线性 RGB）
    float intensity = 30.0f;                // 强度
    float range = 18.0f;                    // 影响范围（点光源 / 聚光灯）
    float innerConeDeg = 20.0f;             // 聚光灯内锥角（度）
    float outerConeDeg = 34.0f;             // 聚光灯外锥角（度）
    float sourceRadius = 0.24f;             // 光线追踪软阴影的光源采样半径
};

// 光照模块：保存多光源列表、环境光与天空/曝光参数，并统一上传为 uniform。
// Blinn-Phong 与光线追踪两个着色器共用同一套光源数据；
// 模块本身不关心场景网格，也不直接调用绘制。
class Lighting {
public:
    Lighting();

    // 恢复默认的三灯布光：暖色点光主光 + 冷色平行光补光 + 洋红聚光轮廓光。
    void resetDefaults();

    // 添加一个光源；超过 kMaxLights 时返回 false。
    bool addLight(LightType type);
    void removeLight(int index);

    std::vector<Light>& lights() { return mLights; }
    const std::vector<Light>& lights() const { return mLights; }

    // 只上传 enabled 的光源（压缩到连续下标），并写入 uLightCount。
    // 同时上传 uAmbient / uSkyTop / uSkyHorizon / uExposure。
    void upload(const Shader& shader) const;

    glm::vec3 ambient{0.025f, 0.035f, 0.055f};
    glm::vec3 skyTop{0.018f, 0.032f, 0.065f};
    glm::vec3 skyHorizon{0.075f, 0.095f, 0.155f};
    float exposure = 1.0f;

private:
    std::vector<Light> mLights;
};
