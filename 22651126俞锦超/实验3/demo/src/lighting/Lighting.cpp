#include "lighting/Lighting.h"

#include "shader/Shader.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace {

glm::vec3 normalizeDirection(const glm::vec3& direction, const glm::vec3& fallback) {
    const float length = glm::length(direction);
    return length > 1e-6f ? direction / length : fallback;
}

}  // namespace

Lighting::Lighting() {
    resetDefaults();
}

void Lighting::resetDefaults() {
    mLights.clear();

    // 模型被归一化到中心 (0, 1, 0)、最大边长 2.0，三盏灯围绕它布置：
    // 1) 暖色点光源（主光）：右前上方，提供清晰的明暗过渡与高光；
    Light key;
    key.name = "暖色主光";
    key.type = LightType::Point;
    key.position = glm::vec3(3.4f, 3.5f, 1.4f);
    key.color = glm::vec3(1.00f, 0.80f, 0.58f);
    key.intensity = 30.0f;
    key.range = 18.0f;
    key.sourceRadius = 0.26f;
    mLights.push_back(key);

    // 2) 冷色平行光（补光）：左前上方，照亮主光留下的阴影侧；
    Light fill;
    fill.name = "冷色补光";
    fill.type = LightType::Directional;
    // direction 是传播方向：光线从 (-0.78, 0.36, 0.56) 方向射向场景。
    fill.direction = glm::normalize(glm::vec3(0.78f, -0.36f, -0.56f));
    fill.color = glm::vec3(0.25f, 0.48f, 1.00f);
    fill.intensity = 0.65f;
    fill.sourceRadius = 0.25f;
    mLights.push_back(fill);

    // 3) 洋红聚光灯（轮廓光）：后上方打向模型中心，在背面形成彩色轮廓。
    Light rim;
    rim.name = "洋红轮廓光";
    rim.type = LightType::Spot;
    rim.position = glm::vec3(-2.4f, 3.1f, -3.0f);
    rim.direction = glm::normalize(glm::vec3(0.0f, 1.15f, 0.0f) - rim.position);
    rim.color = glm::vec3(1.00f, 0.24f, 0.55f);
    rim.intensity = 55.0f;
    rim.range = 16.0f;
    rim.innerConeDeg = 18.0f;
    rim.outerConeDeg = 34.0f;
    rim.sourceRadius = 0.22f;
    mLights.push_back(rim);

    ambient = glm::vec3(0.025f, 0.035f, 0.055f);
    skyTop = glm::vec3(0.018f, 0.032f, 0.065f);
    skyHorizon = glm::vec3(0.075f, 0.095f, 0.155f);
    exposure = 1.0f;
}

bool Lighting::addLight(LightType type) {
    if (static_cast<int>(mLights.size()) >= kMaxLights) {
        return false;
    }

    // 用黄金角散布新光源的位置，避免多次添加后全部叠在一起。
    static const glm::vec3 kPalette[] = {
        {0.35f, 1.00f, 0.55f},
        {1.00f, 0.62f, 0.22f},
        {0.35f, 0.72f, 1.00f},
        {0.95f, 0.40f, 0.90f},
        {0.90f, 0.88f, 0.35f},
    };
    const int index = static_cast<int>(mLights.size());
    const float angle = (index + 1) * 2.39996323f;
    const glm::vec3 color = kPalette[static_cast<std::size_t>(index) % (sizeof(kPalette) / sizeof(kPalette[0]))];
    const std::string ordinal = std::to_string(index + 1);

    Light light;
    light.color = color;
    light.enabled = true;

    switch (type) {
        case LightType::Directional:
            light.name = "平行光 " + ordinal;
            light.type = LightType::Directional;
            light.direction = glm::normalize(glm::vec3(std::cos(angle), -0.55f, std::sin(angle)));
            light.intensity = 0.5f;
            light.sourceRadius = 0.25f;
            break;
        case LightType::Spot:
            light.name = "聚光灯 " + ordinal;
            light.type = LightType::Spot;
            light.position = glm::vec3(3.0f * std::cos(angle), 3.2f, 3.0f * std::sin(angle));
            light.direction = glm::normalize(glm::vec3(0.0f, 1.1f, 0.0f) - light.position);
            light.intensity = 55.0f;
            light.range = 18.0f;
            light.innerConeDeg = 16.0f;
            light.outerConeDeg = 28.0f;
            light.sourceRadius = 0.20f;
            break;
        case LightType::Point:
        default:
            light.name = "点光源 " + ordinal;
            light.type = LightType::Point;
            light.position = glm::vec3(3.2f * std::cos(angle), 2.8f + 0.25f * (index % 3), 3.2f * std::sin(angle));
            light.direction = glm::normalize(glm::vec3(0.0f, 1.1f, 0.0f) - light.position);
            light.intensity = 32.0f;
            light.range = 18.0f;
            light.sourceRadius = 0.25f;
            break;
    }

    mLights.push_back(light);
    return true;
}

void Lighting::removeLight(int index) {
    if (index < 0 || index >= static_cast<int>(mLights.size())) {
        return;
    }
    mLights.erase(mLights.begin() + index);
}

void Lighting::upload(const Shader& shader) const {
    shader.setVec3("uAmbient", ambient);
    shader.setVec3("uSkyTop", skyTop);
    shader.setVec3("uSkyHorizon", skyHorizon);
    shader.setFloat("uExposure", std::clamp(exposure, 0.05f, 8.0f));

    int uploaded = 0;
    for (const Light& light : mLights) {
        if (!light.enabled || uploaded >= kMaxLights) {
            continue;
        }
        const std::string prefix = "uLights[" + std::to_string(uploaded) + "].";

        shader.setInt((prefix + "type").c_str(), static_cast<int>(light.type));
        shader.setVec3((prefix + "position").c_str(), light.position);
        shader.setVec3((prefix + "direction").c_str(),
                       normalizeDirection(light.direction, glm::vec3(0.0f, -1.0f, 0.0f)));
        shader.setVec3((prefix + "color").c_str(), glm::max(light.color, glm::vec3(0.0f)));
        shader.setFloat((prefix + "intensity").c_str(), std::max(light.intensity, 0.0f));
        shader.setFloat((prefix + "range").c_str(), std::max(light.range, 0.01f));

        // 保证内锥角不大于外锥角，且都落在 (0, 90) 度内。
        const float outerDeg = std::clamp(light.outerConeDeg, 1.0f, 89.0f);
        float innerDeg = std::clamp(light.innerConeDeg, 0.0f, outerDeg);
        if (innerDeg >= outerDeg - 0.01f) {
            innerDeg = std::max(0.0f, outerDeg - 0.5f);  // 内外锥角至少相差 0.5°，保持平滑过渡
        }
        shader.setFloat((prefix + "innerCos").c_str(), std::cos(glm::radians(innerDeg)));
        shader.setFloat((prefix + "outerCos").c_str(), std::cos(glm::radians(outerDeg)));
        shader.setFloat((prefix + "sourceRadius").c_str(), std::clamp(light.sourceRadius, 0.0f, 2.0f));

        ++uploaded;
    }
    shader.setInt("uLightCount", uploaded);
}
