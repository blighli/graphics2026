// ============================================================
// 公共光照接口（由 Shader 在编译前展开 #include 内联到片段着色器）
//
// Blinn-Phong 与光线追踪两种光照模型共用同一套多光源数据：
//   * 平行光 Directional：只有方向，无衰减；
//   * 点光源 Point：位置 + 距离衰减 + 范围窗口；
//   * 聚光灯 Spot：在点光源基础上增加内外锥角平滑过渡。
// uniform 名称与 lighting/Lighting.cpp 中的上传保持一一对应。
// ============================================================
#ifndef EXP3_LIGHTING_GLSL
#define EXP3_LIGHTING_GLSL

const int MAX_LIGHTS = 8;
const int LIGHT_DIRECTIONAL = 0;
const int LIGHT_POINT = 1;
const int LIGHT_SPOT = 2;

struct Light {
    int type;          // LIGHT_DIRECTIONAL / LIGHT_POINT / LIGHT_SPOT
    vec3 position;     // 点光源、聚光灯的世界位置
    vec3 direction;    // 平行光、聚光灯的传播方向
    vec3 color;        // 光色（线性 RGB）
    float intensity;   // 强度
    float range;       // 影响范围（点光源 / 聚光灯）
    float innerCos;    // 聚光灯内锥角余弦（越靠近中心越亮）
    float outerCos;    // 聚光灯外锥角余弦（之外完全衰减）
    float sourceRadius; // 软阴影采样时使用的光源半径
};

uniform int uLightCount;            // 实际启用的光源数量（<= MAX_LIGHTS）
uniform Light uLights[MAX_LIGHTS];
uniform vec3 uAmbient;              // 环境光
uniform vec3 uSkyTop;               // 天空顶部颜色（背景与反射）
uniform vec3 uSkyHorizon;           // 地平线颜色
uniform float uExposure;            // 曝光（色调映射前乘上）
uniform vec3 uViewPos;              // 相机世界坐标

// 距离衰减：平方反比 + 平滑的范围窗口，避免有限范围边界出现亮度突变。
float lightAttenuation(float dist, float range) {
    float d2 = dist * dist;
    float ratio = clamp(dist / max(range, 0.001), 0.0, 1.0);
    float window = clamp(1.0 - ratio * ratio * ratio * ratio, 0.0, 1.0);
    return (window * window) / (d2 + 0.35);
}

// 计算第 i 个光源在着色点 P 处的入射方向 L、辐射度 radiance 以及到光源的距离。
// 返回 false 表示该光源对 P 没有贡献（例如在聚光灯锥角之外或超出范围）。
bool evaluateLight(int i, vec3 P, out vec3 L, out vec3 radiance, out float dist) {
    L = vec3(0.0, 1.0, 0.0);
    radiance = vec3(0.0);
    dist = 0.0;

    if (uLights[i].type == LIGHT_DIRECTIONAL) {
        L = normalize(-uLights[i].direction);
        radiance = uLights[i].color * uLights[i].intensity;
        return true;
    }

    vec3 toLight = uLights[i].position - P;
    dist = length(toLight);
    if (dist < 1e-4) {
        return false;
    }
    L = toLight / dist;
    float att = lightAttenuation(dist, uLights[i].range);

    if (uLights[i].type == LIGHT_SPOT) {
        // 光线从光源射向 P 的方向是 -L；与聚光灯朝向的夹角决定锥形衰减。
        float cosAngle = dot(normalize(uLights[i].direction), -L);
        // 保证 smoothstep 的 edge0 < edge1（内外锥角相等时也不触发未定义行为）
        float innerEdge = max(uLights[i].innerCos, uLights[i].outerCos + 0.0001);
        att *= smoothstep(uLights[i].outerCos, innerEdge, cosAngle);
    }

    radiance = uLights[i].color * uLights[i].intensity * att;
    return max(radiance.r, max(radiance.g, radiance.b)) > 1e-5;
}

// 程序化天空背景：相机射线方向越朝上越接近 uSkyTop，越朝下越接近 uSkyHorizon。
vec3 skyColor(vec3 dir) {
    float t = clamp(dir.y * 0.5 + 0.5, 0.0, 1.0);
    return mix(uSkyHorizon, uSkyTop, pow(t, 0.65));
}

// ACES 近似色调映射 + 曝光，把 HDR 线性光照压缩到 [0,1]。
vec3 acesToneMap(vec3 color) {
    color *= uExposure;
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
}

// 输出到默认帧缓冲（未启用 GL_FRAMEBUFFER_SRGB，因此在这里做 sRGB 伽马编码）。
vec3 toDisplay(vec3 color) {
    return pow(acesToneMap(color), vec3(1.0 / 2.2));
}

#endif  // EXP3_LIGHTING_GLSL
