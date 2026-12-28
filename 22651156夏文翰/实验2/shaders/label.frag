#version 330 core

in vec2 vTexCoord;

uniform sampler2D uTexture;
uniform vec4 uColor;
uniform int uUseTex;

out vec4 FragColor;

void main() {
    if (uUseTex == 1) {
        vec4 t = texture(uTexture, vTexCoord);
        if (t.a < 0.01) discard;
        FragColor = t * uColor;
    } else {
        FragColor = uColor;
    }
}
