#version 330 core

// ============================================================
// 后处理降噪：SVGF 风格的边缘保持 À-Trous 小波滤波（5x5 B3 核）
//
// 光线追踪结果先写入线性 HDR 缓冲，再由本着色器做多轮迭代（步长 1/2/4/8）。
// 每轮对 5x5 邻域按 B3 样条核加权平均，并用 G-buffer 引导权重阻止跨边缘模糊：
//   1. 法线权重  wn = pow(max(N0·Nq, 0), sigmaNormal)
//   2. 平面距离权重 wz = exp(-|(Pq - P0)·N0| / sigmaDepth)   （深度不连续处截断）
//   3. 反照率权重 wa = exp(-|Aq - A0| / sigmaAlbedo)         （保留网格线与纹理细节）
//   4. 亮度方差权重 wl = exp(-|Lq - L0| / (sigmaColor * sqrt(var0) + eps))
//        var0 由中心像素 3x3 邻域的亮度方差估计 —— 噪声越大，允许的颜色差异越大；
//        噪声收敛后权重自动收紧，从而保留反射与阴影的真实边界（SVGF 核心思想）。
//
// 背景天空（G-buffer alpha <= 0）不参与滤波，直接输出，避免光晕扩散到模型轮廓外。
// ============================================================

in vec2 vUv;
out vec4 FragColor;

uniform sampler2D uInput;             // 上一轮输出 / 原始 HDR 光照（纹理单元 0）
uniform sampler2D uGAlbedoRoughness;  // G-buffer RT0：rgb 反照率（纹理单元 1）
uniform sampler2D uGNormalMetallic;   // G-buffer RT1：rgb 世界法线（纹理单元 2）
uniform sampler2D uGWorldPosSpecular; // G-buffer RT2：xyz 世界位置，a <= 0 表示背景（纹理单元 3）

uniform vec2 uTexelSize;    // 1.0 / 当前渲染分辨率
uniform int uStep;          // À-Trous 步长：第 i 轮为 2^i（1, 2, 4, 8）
uniform float uSigmaColor;  // 亮度方差权重灵敏度
uniform float uSigmaNormal; // 法线权重指数
uniform float uSigmaDepth;  // 平面距离权重尺度（世界单位）
uniform float uSigmaAlbedo; // 反照率权重尺度

// 一维 B3 样条核：[1, 4, 6, 4, 1] / 16，可分离卷积得到 5x5 权重。
const float kKernel[5] = float[5](0.0625, 0.25, 0.375, 0.25, 0.0625);

float luminance(vec3 color) {
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

vec3 sampleRadiance(vec2 uv) {
    return max(texture(uInput, uv).rgb, vec3(0.0));
}

void main() {
    vec2 uv0 = vUv;
    vec3 centerColor = sampleRadiance(uv0);
    vec4 centerWorld = texture(uGWorldPosSpecular, uv0);

    // 天空背景不降噪（本身解析平滑），同时防止几何边缘向背景渗色。
    if (centerWorld.w <= 0.0) {
        FragColor = vec4(centerColor, 1.0);
        return;
    }

    vec3 P0 = centerWorld.xyz;
    vec3 N0 = normalize(texture(uGNormalMetallic, uv0).xyz);
    vec3 A0 = texture(uGAlbedoRoughness, uv0).rgb;
    float L0 = luminance(centerColor);

    // 由 3x3 邻域估计中心像素的亮度方差（只统计有效几何像素）。
    float sum = 0.0;
    float sumSq = 0.0;
    float validCount = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            vec2 uv = uv0 + vec2(float(x), float(y)) * uTexelSize;
            if (texture(uGWorldPosSpecular, uv).w <= 0.0) {
                continue;
            }
            float l = luminance(sampleRadiance(uv));
            sum += l;
            sumSq += l * l;
            validCount += 1.0;
        }
    }
    float invCount = 1.0 / max(validCount, 1.0);
    float mean = sum * invCount;
    float variance = max(sumSq * invCount - mean * mean, 0.0);
    // 方差越大（噪声越强），允许邻居亮度差越大；加一个小常数避免方差为 0 时权重过窄。
    float sigmaL = uSigmaColor * sqrt(variance) + 0.002;

    vec2 stepUV = uTexelSize * float(uStep);

    vec3 accumulated = vec3(0.0);
    float weightSum = 0.0;

    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            vec2 uv = uv0 + vec2(float(dx), float(dy)) * stepUV;
            if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0) {
                continue;
            }

            vec4 worldQ = texture(uGWorldPosSpecular, uv);
            if (worldQ.w <= 0.0) {
                continue;  // 背景不参与几何滤波
            }
            vec3 Pq = worldQ.xyz;
            vec3 Nq = normalize(texture(uGNormalMetallic, uv).xyz);
            vec3 Aq = texture(uGAlbedoRoughness, uv).rgb;
            vec3 Cq = sampleRadiance(uv);
            float Lq = luminance(Cq);

            float wKernel = kKernel[dx + 2] * kKernel[dy + 2];

            // 法线权重：曲面法线差异越大权重越小，保护折角与轮廓。
            float wNormal = pow(max(dot(N0, Nq), 0.0), uSigmaNormal);

            // 平面距离权重：把邻居投影到中心切平面上，跨越深度断层时距离骤增。
            float planeDistance = abs(dot(Pq - P0, N0));
            float wPlane = exp(-planeDistance / max(uSigmaDepth, 1e-4));

            // 反照率权重：避免把地面网格线、贴图细节糊掉。
            vec3 albedoDiff = abs(Aq - A0);
            float wAlbedo = exp(-dot(albedoDiff, vec3(0.33333)) / max(uSigmaAlbedo, 1e-4));

            // 亮度方差权重：噪声区平滑，稳定边缘（反射轮廓 / 阴影边）保留。
            float wLuma = exp(-abs(Lq - L0) / sigmaL);

            float weight = wKernel * wNormal * wPlane * wAlbedo * wLuma;
            accumulated += Cq * weight;
            weightSum += weight;
        }
    }

    vec3 result = weightSum > 1e-6 ? accumulated / weightSum : centerColor;
    FragColor = vec4(result, 1.0);
}
