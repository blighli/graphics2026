#version 330 core

// ============================================================
// Blinn-Phong 光照通道 · 顶点着色器
//
// 用一个覆盖全屏的大三角形（gl_VertexID 0/1/2，无需顶点缓冲）执行逐像素光照。
// 输出 vUv 在屏幕空间线性插值到 [0,1]，片段着色器用它采样 G-buffer。
// ============================================================

out vec2 vUv;

void main() {
    // 顶点依次为 (0,0) (2,0) (0,2)，透视无关的 2D 三角形覆盖整个裁剪空间。
    vec2 position = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    vUv = position;
    gl_Position = vec4(position * 2.0 - 1.0, 0.0, 1.0);
}
