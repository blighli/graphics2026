#version 330 core

layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aTexCoord;

uniform vec2 uScreen;
uniform vec4 uRect;
uniform vec4 uUvRect;

out vec2 vTexCoord;

void main() {
    vec2 px = uRect.xy + aPos * uRect.zw;
    vec2 ndc = vec2((px.x / uScreen.x) * 2.0 - 1.0, 1.0 - (px.y / uScreen.y) * 2.0);
    vTexCoord = vec2(mix(uUvRect.x, uUvRect.z, aTexCoord.x),
                     mix(uUvRect.w, uUvRect.y, aTexCoord.y));
    gl_Position = vec4(ndc, 0.0, 1.0);
}
