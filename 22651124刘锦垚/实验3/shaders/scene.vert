#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;

uniform mat4 uModel, uView, uProj;
uniform int uPass;             // 0 模型，1 地面，2 背景
uniform float uGround;
out vec3 worldPos;
out vec3 worldNormal;

void main() {
    if (uPass == 2) {
        vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
        gl_Position = vec4(p * 2.0 - 1.0, 1.0, 1.0);
        worldPos = worldNormal = vec3(0.0);
        return;
    }
    if (uPass == 1) {
        const vec2 corners[6] = vec2[6](
            vec2(-1,-1), vec2(-1,1), vec2(1,1),
            vec2(-1,-1), vec2(1,1), vec2(1,-1));
        vec2 p = corners[gl_VertexID] * 70.0;
        worldPos = vec3(p.x, uGround, p.y);
        worldNormal = vec3(0,1,0);
    } else {
        worldPos = (uModel * vec4(aPosition, 1.0)).xyz;
        // 所有部件只做刚体运动和统一缩放，对法线归一化即可。
        worldNormal = normalize(mat3(uModel) * aNormal);
    }
    gl_Position = uProj * uView * vec4(worldPos, 1.0);
}
