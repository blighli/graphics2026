#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

uniform sampler2D uTexture;
uniform vec3 uSunPos;
uniform vec3 uViewPos;
uniform vec3 uBaseColor;
uniform float uSpecStrength;
uniform float uShininess;
uniform int uIsSun;
uniform int uLighting;
uniform int uUseTex;
uniform int uSelected;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uViewPos - vWorldPos);
    vec3 albedo = (uUseTex == 1) ? texture(uTexture, vTexCoord).rgb : uBaseColor;

    vec3 color;
    if (uIsSun == 1 || uLighting == 0) {
        color = albedo;
    } else {
        vec3 toSun = uSunPos - vWorldPos;
        float dist = length(toSun);
        vec3 L = toSun / max(dist, 0.0001);
        vec3 H = normalize(L + V);

        float atten = 1.30 / (1.0 + 0.0010 * dist * dist);
        float diff = max(dot(N, L), 0.0);
        float spec = (diff > 0.0)
            ? pow(max(dot(N, H), 0.0001), uShininess) * uSpecStrength
            : 0.0;

        vec3 ambient = 0.10 * albedo;
        vec3 diffuse = atten * 1.10 * diff * albedo;
        vec3 specular = atten * spec * vec3(1.0, 0.96, 0.88);
        color = ambient + diffuse + specular;
    }

    if (uSelected == 1) {
        float rim = pow(max(1.0 - max(dot(N, V), 0.0), 0.0001), 2.5);
        color += vec3(0.25, 0.85, 1.0) * rim * 0.75;
    }

    FragColor = vec4(color, 1.0);
}
