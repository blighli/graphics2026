#version 330 core

// ============================================================
// 光照模型 A：多光源 Blinn-Phong 经典光照（延迟光照通道）
//
// 输入为 G-buffer 的法线 / 位置 / 反照率 / 材质参数，逐个遍历 uLights：
//   color += radiance * (diffuse * max(N·L, 0) + specular * pow(N·H, shininess))
// 其中 H 为半程向量 normalize(L + V)。多光源直接叠加，支持平行光、
// 点光源（距离衰减）与聚光灯（锥角衰减），衰减与天空函数来自 common/lighting.glsl。
// ============================================================

in vec2 vUv;
out vec4 FragColor;

#include "../common/lighting.glsl"

uniform sampler2D uGAlbedoRoughness;  // RT0：rgb 反照率，a 粗糙度
uniform sampler2D uGNormalMetallic;   // RT1：rgb 法线，a 金属度
uniform sampler2D uGWorldPosSpecular; // RT2：xyz 世界位置，a 高光强度
uniform mat4 uInvViewProj;            // inverse(projection * view)，用于还原背景视线方向

void main() {
    // 由屏幕 UV 还原相机射线方向（取远平面一点减去相机位置）。
    vec4 farClip = uInvViewProj * vec4(vUv * 2.0 - 1.0, 1.0, 1.0);
    vec3 viewDir = normalize(farClip.xyz / farClip.w - uViewPos);

    vec4 worldSample = texture(uGWorldPosSpecular, vUv);
    if (worldSample.w <= 0.0) {
        // 没有几何体覆盖：输出渐变天空背景。
        FragColor = vec4(toDisplay(skyColor(viewDir)), 1.0);
        return;
    }

    vec3 P = worldSample.xyz;
    float specularStrength = worldSample.w;

    vec4 normalSample = texture(uGNormalMetallic, vUv);
    vec4 albedoSample = texture(uGAlbedoRoughness, vUv);

    vec3 N = normalize(normalSample.rgb);
    vec3 V = normalize(uViewPos - P);
    if (dot(N, V) < 0.0) {
        N = -N;
    }

    vec3 albedo = albedoSample.rgb;
    float roughness = clamp(albedoSample.a, 0.04, 1.0);
    float metallic = clamp(normalSample.a, 0.0, 1.0);

    // 由粗糙度映射到 Blinn-Phong 高光指数：越光滑越锐利。
    float shininess = mix(180.0, 6.0, roughness);
    // 归一化系数，使高光峰值不随指数剧烈变化。
    float specNorm = (shininess + 8.0) / (8.0 * 3.14159265);
    float specWeight = 1.0 - 0.7 * roughness;

    vec3 diffuseColor = albedo * (1.0 - 0.55 * metallic);
    vec3 specularColor = mix(vec3(0.04), albedo, metallic) * specularStrength;

    // 环境光：让背光面保留基础亮度。
    vec3 color = uAmbient * diffuseColor;

    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount) {
            break;
        }
        vec3 L;
        vec3 radiance;
        float dist;
        if (!evaluateLight(i, P, L, radiance, dist)) {
            continue;
        }

        float ndl = dot(N, L);
        if (ndl <= 0.0) {
            continue;  // 背光面不产生漫反射与高光
        }

        vec3 H = normalize(L + V);
        float ndh = max(dot(N, H), 0.0);
        float specular = pow(ndh, shininess) * specNorm * specWeight;

        color += radiance * ndl * (diffuseColor + specularColor * specular);
    }

    FragColor = vec4(toDisplay(color), 1.0);
}
