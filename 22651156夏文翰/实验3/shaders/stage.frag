#version 330 core

in vec3 vWorldPos;
in vec4 vLightClip;

uniform sampler2D uShadowMap;
uniform vec3 uEye;
uniform vec3 uLights;
uniform int uShadowOn;

out vec4 FragColor;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float noise2d(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float shadow_pcf(vec4 lightClip) {
    if (uShadowOn == 0) return 1.0;
    vec3 proj = lightClip.xyz / max(lightClip.w, 1e-5);
    proj = proj * 0.5 + 0.5;
    if (proj.x <= 0.0 || proj.x >= 1.0 || proj.y <= 0.0 || proj.y >= 1.0 || proj.z > 1.0) {
        return 1.0;
    }
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    float bias = 0.00055;
    float vis = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            float d = texture(uShadowMap, proj.xy + vec2(x, y) * texel).r;
            vis += (proj.z - bias <= d) ? 1.0 : 0.0;
        }
    }
    return vis / 9.0;
}

vec3 aces_tonemap(vec3 x) {
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
    float r = length(vWorldPos.xz);
    float fade = 1.0 - smoothstep(2.6, 6.6, r);
    if (fade <= 0.002) discard;

    // Subtle dark brushed slate tabletop surface
    float g1 = noise2d(vWorldPos.xz * 2.2);
    float g2 = noise2d(vWorldPos.xz * vec2(14.0, 3.0));
    vec3 base = vec3(0.042, 0.046, 0.056) * (0.86 + 0.18 * g1 + 0.08 * g2);

    vec3 N = vec3(0.0, 1.0, 0.0);
    vec3 V = normalize(uEye - vWorldPos);
    vec3 keyDir = normalize(vec3(-0.58, 0.78, 0.56));
    float vis = shadow_pcf(vLightClip);

    vec3 col = base * 0.24;

    // Key light contribution with soft shadow
    if (uLights.x > 0.5) {
        float ndl = max(dot(N, keyDir), 0.0);
        vec3 H = normalize(V + keyDir);
        float spec = pow(max(dot(N, H), 0.0), 28.0) * 0.045;
        col += vis * vec3(2.8, 2.52, 2.12) * (base * ndl * 0.72 + spec);
    }
    // Fill point light
    if (uLights.y > 0.5) {
        vec3 d = vec3(4.3, 2.2, 3.3) - vWorldPos;
        float dist2 = dot(d, d);
        vec3 L = normalize(d);
        float att = 1.0 / (1.0 + 0.038 * dist2);
        float ndl = max(dot(N, L), 0.0);
        col += att * vec3(1.4, 1.82, 2.50) * base * ndl * 0.65;
    }
    // Rim point light
    if (uLights.z > 0.5) {
        vec3 d = vec3(2.3, 4.5, -3.5) - vWorldPos;
        float dist2 = dot(d, d);
        vec3 L = normalize(d);
        float att = 1.0 / (1.0 + 0.038 * dist2);
        float ndl = max(dot(N, L), 0.0);
        vec3 H = normalize(V + L);
        float spec = pow(max(dot(N, H), 0.0), 22.0) * 0.04;
        col += att * vec3(2.6, 2.05, 1.30) * (base * ndl * 0.55 + spec);
    }

    // Soft ambient contact grounding under model center
    col *= 1.0 - 0.22 * exp(-r * r * 1.15);

    vec3 mapped = pow(aces_tonemap(col), vec3(1.0 / 2.2));
    FragColor = vec4(mapped, fade);
}
