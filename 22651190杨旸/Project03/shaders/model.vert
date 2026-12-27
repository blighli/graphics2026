#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 uv;
uniform mat4 model, view, projection;
out vec3 P, N;
out vec2 texCoord;
void main() {
    P = vec3(model * vec4(position, 1));
    N = mat3(model) * normal; // 模型仅做等比缩放
    texCoord = uv;
    gl_Position = projection * view * vec4(P, 1);
}
