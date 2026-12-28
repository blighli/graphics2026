#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vUv;
in vec4 vTangent;
in vec4 vLightClip;

uniform sampler2D uAlbedoMap;
uniform sampler2D uNormalMap;
uniform sampler2D uRoughnessMap;
uniform sampler2D uMetallicMap;
uniform sampler2D uShadowMap;

uniform vec3 uBaseAlbedo;
uniform vec3 uEmissive;
uniform float uRoughness;
uniform float uMetallic;
uniform int uHasNormalMap;
uniform int uHasRoughnessMap;
uniform int uHasMetallicMap;

uniform vec3 uEye;
uniform vec3 uLights;
uniform int uShadowOn;
uniform int uWireframe;

out vec4 FragColor;

const float PI = 3.14159265359;

float shadow_pcf(vec4 lightClip, vec3 geomN, vec3 L) {
    if (uShadowOn == 0) return 1.0;
    vec3 proj = lightClip.xyz / max(lightClip.w, 1e-5);
    proj = proj * 0.5 + 0.5;
    if (proj.x <= 0.0 || proj.x >= 1.0 || proj.y <= 0.0 || proj.y >= 1.0 || proj.z > 1.0) {
        return 1.0;
    }
    float ndl = max(dot(geomN, L), 0.0);
    float bias = max(0.00055, 0.0024 * (1.0 - ndl));
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    float vis = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            float d = texture(uShadowMap, proj.xy + vec2(x, y) * texel).r;
            vis += (proj.z - bias <= d) ? 1.0 : 0.0;
        }
    }
    return vis / 9.0;
}

float dist_ggx(float ndh, float rough) {
    float a = rough * rough;
    float a2 = a * a;
    float denom = ndh * ndh * (a2 - 1.0) + 1.0;
    return a2 / max(PI * denom * denom, 1e-6);
}

float geom_schlick(float ndv, float rough) {
    float r = rough + 1.0;
    float k = (r * r) / 8.0;
    return ndv / max(ndv * (1.0 - k) + k, 1e-6);
}

float geom_smith(float ndv, float ndl, float rough) {
    return geom_schlick(ndv, rough) * geom_schlick(ndl, rough);
}

vec3 fresnel_schlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec3 eval_pbr_light(vec3 N, vec3 V, vec3 L, vec3 albedo, float metallic, float rough, vec3 F0, vec3 radiance) {
    float ndl = max(dot(N, L), 0.0);
    if (ndl <= 0.0) return vec3(0.0);
    float ndv = max(dot(N, V), 1e-4);
    vec3 H = normalize(V + L);
    float ndh = max(dot(N, H), 0.0);
    float hdv = max(dot(H, V), 0.0);

    float D = dist_ggx(ndh, rough);
    float G = geom_smith(ndv, ndl, rough);
    vec3  F = fresnel_schlick(hdv, F0);

    vec3 spec = (D * G * F) / max(4.0 * ndv * ndl, 1e-5);
    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    return (kD * albedo / PI + spec) * radiance * ndl;
}

float softbox_strip(float dist, float half_w, float blur) {
    return 1.0 - smoothstep(half_w, half_w + blur, abs(dist));
}

vec3 aces_tonemap(vec3 x) {
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
    if (uWireframe == 1) {
        FragColor = vec4(0.68, 0.87, 0.96, 1.0);
        return;
    }

    vec3 tex_srgb = texture(uAlbedoMap, vUv).rgb * uBaseAlbedo;
    vec3 albedo = pow(max(tex_srgb, vec3(0.0)), vec3(2.2));

    float rough = uRoughness;
    if (uHasRoughnessMap == 1) {
        rough = clamp(texture(uRoughnessMap, vUv).r, 0.07, 0.98);
    } else {
        rough = clamp(rough, 0.07, 0.98);
    }
    float metallic = uMetallic;
    if (uHasMetallicMap == 1) {
        metallic = clamp(texture(uMetallicMap, vUv).r, 0.0, 1.0);
    } else {
        metallic = clamp(metallic, 0.0, 1.0);
    }

    vec3 V = normalize(uEye - vWorldPos);
    vec3 Ng = normalize(vNormal);
    if (dot(Ng, V) < 0.0) {
        Ng = -Ng;
    }

    vec3 N = Ng;
    if (uHasNormalMap == 1) {
        vec3 T = vTangent.xyz - Ng * dot(Ng, vTangent.xyz);
        float tlen = length(T);
        if (tlen > 1e-5) {
            T /= tlen;
            vec3 B = cross(Ng, T) * vTangent.w;
            vec3 nm = texture(uNormalMap, vUv).xyz * 2.0 - 1.0;
            nm.xy *= 0.95;
            N = normalize(T * nm.x + B * nm.y + Ng * nm.z);
        }
    }

    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    vec3 color = vec3(0.0);

    // 1. Key Light (warm studio directional light + 2048 PCF shadow)
    vec3 keyDir = normalize(vec3(-0.58, 0.78, 0.56));
    if (uLights.x > 0.5) {
        float vis = shadow_pcf(vLightClip, Ng, keyDir);
        vec3 keyRad = vec3(3.15, 2.82, 2.38) * vis;
        color += eval_pbr_light(N, V, keyDir, albedo, metallic, rough, F0, keyRad);
    }

    // 2. Fill Light (cool right-front point light with quadratic attenuation)
    if (uLights.y > 0.5) {
        vec3 delta = vec3(4.3, 2.2, 3.3) - vWorldPos;
        float d2 = dot(delta, delta);
        vec3 L = delta * inversesqrt(max(d2, 1e-6));
        float att = 1.0 / (1.0 + 0.038 * d2);
        vec3 fillRad = vec3(1.85, 2.35, 3.15) * att;
        color += eval_pbr_light(N, V, L, albedo, metallic, rough, F0, fillRad);
    }

    // 3. Rim Light (warm-gold rear-right point light carving out horn silhouette)
    if (uLights.z > 0.5) {
        vec3 delta = vec3(2.3, 4.5, -3.5) - vWorldPos;
        float d2 = dot(delta, delta);
        vec3 L = delta * inversesqrt(max(d2, 1e-6));
        float att = 1.0 / (1.0 + 0.038 * d2);
        vec3 rimRad = vec3(3.35, 2.60, 1.55) * att;
        color += eval_pbr_light(N, V, L, albedo, metallic, rough, F0, rimRad);
    }

    // Analytic studio hemisphere & softbox reflection approximation (non-raytraced).
    float light_factor = clamp(0.12 + 0.44 * uLights.x + 0.24 * uLights.y + 0.20 * uLights.z, 0.12, 1.0);
    float ndv = max(dot(N, V), 0.0);
    vec3 F_env = F0 + (max(vec3(1.0 - rough), F0) - F0) * pow(1.0 - ndv, 5.0);
    vec3 kD_env = (vec3(1.0) - F_env) * (1.0 - metallic);

    vec3 hemi_diff = mix(vec3(0.032, 0.028, 0.026), vec3(0.125, 0.132, 0.148), 0.5 + 0.5 * N.y);
    color += kD_env * albedo * hemi_diff * light_factor;

    // Specular studio softbox bands along reflection vector (gives brass & chrome realistic studio gleam)
    vec3 R = reflect(-V, N);
    float blur = 0.08 + rough * 0.52;
    float s_key  = softbox_strip(R.x * 0.62 - R.y * 0.65 - R.z * 0.44 + 0.48, 0.16, blur) * uLights.x;
    float s_fill = softbox_strip(R.x * 0.72 + R.z * 0.55 - 0.58, 0.18, blur) * uLights.y;
    float s_rim  = softbox_strip(R.y * 0.70 - R.z * 0.68 - 0.42, 0.16, blur) * uLights.z;
    float env_horizon = 0.10 + 0.18 * smoothstep(-0.25, 0.55, R.y);
    vec3 env_spec = vec3(env_horizon) * light_factor
                  + vec3(0.75, 0.67, 0.54) * s_key
                  + vec3(0.38, 0.50, 0.68) * s_fill
                  + vec3(0.68, 0.52, 0.30) * s_rim;
    color += F_env * env_spec * (1.0 - rough * 0.58) * (0.35 + 0.65 * metallic);

    color += uEmissive;

    vec3 mapped = pow(aces_tonemap(color), vec3(1.0 / 2.2));
    FragColor = vec4(mapped, 1.0);
}
