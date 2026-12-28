#version 330 core

// ============================================================
// G-buffer 几何通道 · 顶点着色器
//
// Blinn-Phong 与光线追踪两种光照模型共用这一遍几何光栅化：
// 把世界空间位置、世界空间法线、UV 交给片段着色器写入多目标纹理。
// ============================================================

layout(location = 0) in vec3 aPos;       // 模型空间位置
layout(location = 1) in vec3 aNormal;    // 模型空间法线
layout(location = 2) in vec2 aTexCoord;  // 纹理坐标

uniform mat4 uModel;         // 模型矩阵
uniform mat4 uView;          // 观察矩阵
uniform mat4 uProjection;    // 投影矩阵
uniform mat3 uNormalMatrix;  // 法线矩阵 = transpose(inverse(mat3(uModel)))

out vec3 vWorldPos;
out vec3 vNormal;
out vec2 vTexCoord;

void main() {
    vec4 worldPosition = uModel * vec4(aPos, 1.0);
    vWorldPos = worldPosition.xyz;
    vNormal = normalize(uNormalMatrix * aNormal);
    vTexCoord = aTexCoord;
    gl_Position = uProjection * uView * worldPosition;
}
