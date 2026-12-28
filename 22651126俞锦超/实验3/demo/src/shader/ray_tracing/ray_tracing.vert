#version 330 core

// ============================================================
// 光线追踪光照通道 · 顶点着色器
//
// 与 Blinn-Phong 通道相同：用 gl_VertexID 生成全屏大三角形，
// 把屏幕 UV 交给片段着色器。真正的光线求交全部在片段着色器中完成。
// ============================================================

out vec2 vUv;

void main() {
    vec2 position = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    vUv = position;
    gl_Position = vec4(position * 2.0 - 1.0, 0.0, 1.0);
}
