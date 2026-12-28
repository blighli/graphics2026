#version 330 core

in vec3 vWorldPos;

uniform vec4 uColor;
uniform float uFadeStart;
uniform float uFadeEnd;

out vec4 FragColor;

void main() {
    float alpha = uColor.a;
    if (uFadeEnd > uFadeStart) {
        alpha *= 1.0 - smoothstep(uFadeStart, uFadeEnd, length(vWorldPos.xz));
    }
    if (alpha <= 0.005) {
        discard;
    }
    FragColor = vec4(uColor.rgb, alpha);
}
