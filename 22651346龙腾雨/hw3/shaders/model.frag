#version 330 core

#define MAX_POINT_LIGHTS 4

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
    bool hasDiffuseMap;
    bool hasSpecularMap;
    bool hasNormalMap;
};

struct DirLight {
    bool enabled;
    vec3 direction;
    vec3 color;
    float intensity;
};

struct PointLight {
    bool enabled;
    vec3 position;
    vec3 color;
    float intensity;
    float constant;
    float linear;
    float quadratic;
};

struct SpotLight {
    bool enabled;
    vec3 position;
    vec3 direction;
    vec3 color;
    float intensity;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
};

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoords;
in vec3 vTangent;

uniform Material uMaterial;
uniform sampler2D uDiffuseMap;
uniform sampler2D uSpecularMap;
uniform sampler2D uNormalMap;

uniform DirLight uDirLight;
uniform PointLight uPointLights[MAX_POINT_LIGHTS];
uniform SpotLight uSpotLight;

uniform vec3 uViewPos;
uniform float uShininessScale;
uniform float uAmbientStrength;
uniform int uShadingModel;      // 0 = Blinn-Phong, 1 = Phong
uniform int uDebugView;         // 0 = Lit, 1 = Normals
uniform bool uWireframeOverlay; // true during solid+wireframe overlay pass
uniform vec3 uWireframeColor;
uniform bool uToneMap;

out vec4 FragColor;

float computeSpecFactor(vec3 N, vec3 L, vec3 V, float shininess) {
    if (uShadingModel == 0) {
        // Blinn-Phong half-vector
        vec3 H = normalize(L + V);
        return pow(max(dot(N, H), 0.0), shininess);
    } else {
        // Classic Phong reflection vector
        vec3 R = reflect(-L, N);
        return pow(max(dot(V, R), 0.0), shininess * 0.5);
    }
}

vec3 calcDirLight(DirLight light, vec3 N, vec3 V, vec3 albedo, vec3 specColor, float shininess) {
    if (!light.enabled || light.intensity <= 0.0) return vec3(0.0);

    vec3 L = normalize(-light.direction);
    float diff = max(dot(N, L), 0.0);
    float spec = (diff > 0.0) ? computeSpecFactor(N, L, V, shininess) : 0.0;

    vec3 radiance = light.color * light.intensity;
    vec3 diffuseTerm = radiance * diff * albedo;
    vec3 specularTerm = radiance * spec * specColor;
    return diffuseTerm + specularTerm;
}

vec3 calcPointLight(PointLight light, vec3 N, vec3 fragPos, vec3 V, vec3 albedo, vec3 specColor, float shininess) {
    if (!light.enabled || light.intensity <= 0.0) return vec3(0.0);

    vec3 toLight = light.position - fragPos;
    float dist = length(toLight);
    vec3 L = toLight / max(dist, 0.0001);

    float diff = max(dot(N, L), 0.0);
    float spec = (diff > 0.0) ? computeSpecFactor(N, L, V, shininess) : 0.0;

    float attenuation = 1.0 / max(light.constant + light.linear * dist + light.quadratic * dist * dist, 0.0001);
    vec3 radiance = light.color * light.intensity * attenuation;

    vec3 diffuseTerm = radiance * diff * albedo;
    vec3 specularTerm = radiance * spec * specColor;
    return diffuseTerm + specularTerm;
}

vec3 calcSpotLight(SpotLight light, vec3 N, vec3 fragPos, vec3 V, vec3 albedo, vec3 specColor, float shininess) {
    if (!light.enabled || light.intensity <= 0.0) return vec3(0.0);

    vec3 toLight = light.position - fragPos;
    float dist = length(toLight);
    vec3 L = toLight / max(dist, 0.0001);

    float theta = dot(L, normalize(-light.direction));
    float epsilon = max(light.cutOff - light.outerCutOff, 0.0001);
    float coneFactor = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    if (coneFactor <= 0.0) return vec3(0.0);

    float diff = max(dot(N, L), 0.0);
    float spec = (diff > 0.0) ? computeSpecFactor(N, L, V, shininess) : 0.0;

    float attenuation = 1.0 / max(light.constant + light.linear * dist + light.quadratic * dist * dist, 0.0001);
    vec3 radiance = light.color * light.intensity * attenuation * coneFactor;

    vec3 diffuseTerm = radiance * diff * albedo;
    vec3 specularTerm = radiance * spec * specColor;
    return diffuseTerm + specularTerm;
}

vec3 acesToneMap(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    if (uWireframeOverlay) {
        FragColor = vec4(uWireframeColor, 1.0);
        return;
    }

    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) {
        N = -N;
    }

    // Optional tangent-space normal map perturbation
    if (uMaterial.hasNormalMap) {
        vec3 T = normalize(vTangent - dot(vTangent, N) * N);
        vec3 B = cross(N, T);
        mat3 TBN = mat3(T, B, N);
        vec3 mapN = texture(uNormalMap, vTexCoords).xyz * 2.0 - 1.0;
        N = normalize(TBN * mapN);
    }

    // Debug view: World-space Normal Visualization
    if (uDebugView == 1) {
        FragColor = vec4(N * 0.5 + 0.5, 1.0);
        return;
    }

    // Resolve linear albedo & specular reflectance with graceful textureless fallback
    vec3 albedo = uMaterial.hasDiffuseMap
        ? texture(uDiffuseMap, vTexCoords).rgb
        : pow(max(uMaterial.diffuse, vec3(0.0)), vec3(2.2));

    vec3 specColor = uMaterial.hasSpecularMap
        ? texture(uSpecularMap, vTexCoords).rgb
        : uMaterial.specular;

    float shininess = clamp(uMaterial.shininess * uShininessScale, 2.0, 512.0);
    vec3 V = normalize(uViewPos - vWorldPos);

    // Subtle hemisphere ambient so unlit undersides preserve 3D form
    float hemiMix = N.y * 0.5 + 0.5;
    vec3 hemiTint = mix(vec3(0.06, 0.07, 0.10), vec3(0.18, 0.21, 0.28), hemiMix);
    vec3 color = albedo * hemiTint * uAmbientStrength;

    // 1. Directional Light
    color += calcDirLight(uDirLight, N, V, albedo, specColor, shininess);

    // 2. Point Lights (up to 4)
    for (int i = 0; i < MAX_POINT_LIGHTS; ++i) {
        color += calcPointLight(uPointLights[i], N, vWorldPos, V, albedo, specColor, shininess);
    }

    // 3. Spot Light
    color += calcSpotLight(uSpotLight, N, vWorldPos, V, albedo, specColor, shininess);

    // Filmic tone mapping + sRGB gamma correction
    if (uToneMap) {
        color = acesToneMap(color);
    } else {
        color = clamp(color, 0.0, 1.0);
    }
    color = pow(color, vec3(1.0 / 2.2));

    FragColor = vec4(color, 1.0);
}
