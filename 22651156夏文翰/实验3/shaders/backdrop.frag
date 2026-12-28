#version 330 core

in vec2 vUv;
out vec4 FragColor;

uniform vec3 uLights;

void main() {
    vec2 p = vUv - vec2(0.5, 0.48);
    p.x *= 1.35;
    float r = length(p);
    float light_energy = 0.25 + 0.75 * clamp((uLights.x * 0.55 + uLights.y * 0.25 + uLights.z * 0.20), 0.0, 1.0);

    vec3 center_col = vec3(0.115, 0.125, 0.150) * light_energy;
    vec3 edge_col   = vec3(0.030, 0.034, 0.046);
    vec3 warm_halo  = vec3(0.042, 0.032, 0.020) * uLights.x * exp(-r * r * 3.2);
    vec3 col = mix(center_col, edge_col, smoothstep(0.08, 1.05, r)) + warm_halo;
    FragColor = vec4(col, 1.0);
}
