#version 330 core

// ============================================================
// 后处理通道公共顶点着色器（降噪 / 合成共用）
//
// 用 gl_VertexID 生成覆盖全屏的大三角形，输出 [0,1] 的屏幕 UV。
// ============================================================

out vec2 vUv;

void main() {
    vec2 position = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    vUv = position;
    gl_Position = vec4(position * 2.0 - 1.0, 0.0, 1.0);
}
