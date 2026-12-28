#version 330 core

// ============================================================
// G-buffer 几何通道 · 片段着色器
//
// 输出三张离屏纹理（均为线性空间数据，不做光照计算）：
//   RT0 oAlbedoRoughness : rgb = 反照率, a = 粗糙度
//   RT1 oNormalMetallic  : rgb = 世界空间法线, a = 金属度
//   RT2 oWorldPosSpecular: xyz = 世界空间位置, a = 高光强度（>0 表示有几何体）
// 背景像素通过清屏保留 alpha = 0，光照通道据此判断是否绘制天空。
// ============================================================

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

layout(location = 0) out vec4 oAlbedoRoughness;
layout(location = 1) out vec4 oNormalMetallic;
layout(location = 2) out vec4 oWorldPosSpecular;

uniform vec3 uBaseColor;     // 材质基础色（线性空间）
uniform float uRoughness;    // 粗糙度
uniform float uMetallic;     // 金属度
uniform float uSpecular;     // 高光强度
uniform bool uUseTexture;      // 是否采样贴图（地面使用网格贴图）
uniform float uTextureLodBias; // 贴图 LOD 偏置：略向高 mip 偏移，抑制远处地面网格走样
uniform sampler2D uTexture;    // 贴图（纹理单元 0，完整 mipmap + 各向异性过滤）

void main() {
    vec3 N = normalize(vNormal);
    // 关闭背面剔除后做双面光照：背面片元的法线需要翻转，保证始终朝向观察者一侧。
    if (!gl_FrontFacing) {
        N = -N;
    }

    vec3 albedo = uBaseColor;
    if (uUseTexture) {
        // 网格贴图以 sRGB 格式上传，采样结果已被硬件转换到线性空间。
        // 带 LOD 偏置采样：远处像素自动落到更高的 mip 层级，预滤波后的网格线
        // 平滑淡出而不是产生摩尔纹 / 闪烁；显式偏置让用户可以进一步压低远处走样。
        albedo *= texture(uTexture, vTexCoord, uTextureLodBias).rgb;
    }

    oAlbedoRoughness = vec4(albedo, clamp(uRoughness, 0.04, 1.0));
    oNormalMetallic = vec4(N, clamp(uMetallic, 0.0, 1.0));
    oWorldPosSpecular = vec4(vWorldPos, max(uSpecular, 0.01));
}
