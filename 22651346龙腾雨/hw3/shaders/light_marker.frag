#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;

uniform vec3 uColor;
uniform vec3 uViewPos;
uniform bool uFlatLine;

out vec4 FragColor;

void main() {
    if (uFlatLine) {
        FragColor = vec4(uColor, 0.85);
        return;
    }

    vec3 N = normalize(vNormal);
    vec3 V = normalize(uViewPos - vWorldPos);
    float core = pow(max(dot(N, V), 0.0), 1.8);
    // Glowing core blends smoothly into the light's true RGB hue at the rim
    vec3 glow = mix(uColor * 1.15, mix(uColor, vec3(1.0), 0.72), core);
    FragColor = vec4(clamp(glow, 0.0, 1.0), 1.0);
}
