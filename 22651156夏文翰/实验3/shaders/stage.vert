#version 330 core

layout(location = 0) in vec3 aPos;

uniform mat4 uViewProj;
uniform mat4 uLightVP;

out vec3 vWorldPos;
out vec4 vLightClip;

void main() {
    vWorldPos = aPos;
    vLightClip = uLightVP * vec4(aPos, 1.0);
    gl_Position = uViewProj * vec4(aPos, 1.0);
}
