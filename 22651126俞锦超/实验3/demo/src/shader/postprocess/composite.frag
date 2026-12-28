#version 330 core

// ============================================================
// 后处理合成：把降噪后的线性 HDR 辐射度转换为显示颜色
//
// 曝光 → ACES 近似色调映射 → 2.2 伽马编码，与 common/lighting.glsl 的
// toDisplay() 完全一致；区别在于色调映射从光线追踪通道后移到了降噪之后，
// 使降噪在线性 HDR 空间进行（亮度的线性叠加关系不被伽马压缩破坏）。
// ============================================================

in vec2 vUv;
out vec4 FragColor;

uniform sampler2D uInput;  // 降噪后的线性 HDR 颜色（纹理单元 0）

#include "../common/lighting.glsl"

void main() {
    vec3 hdr = max(texture(uInput, vUv).rgb, vec3(0.0));
    FragColor = vec4(toDisplay(hdr), 1.0);
}
