#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

uniform sampler2D uTexture;
uniform vec3 uSunPos;
uniform int uLighting;
uniform int uUseTex;

out vec4 FragColor;

void main() {
    vec4 col = (uUseTex == 1)
        ? texture(uTexture, vTexCoord)
        : vec4(0.82, 0.74, 0.58, 0.65);

    if (col.a < 0.02) {
        discard;
    }

    if (uLighting == 1) {
        vec3 L = normalize(uSunPos - vWorldPos);
        vec3 N = normalize(vNormal);
        float light = 0.28 + 0.72 * abs(dot(N, L));
        col.rgb *= light;
    }

    FragColor = col;
}
