#version 120

varying vec3 eyePosition;
varying vec3 eyeNormal;
varying vec2 texCoord;

uniform sampler2D surfaceMap;
uniform vec3 sunPosition;
uniform vec3 baseColor;
uniform bool lightingEnabled;
uniform bool textureEnabled;
uniform bool emissive;
uniform bool earth;

void main()
{
    vec3 N = normalize(eyeNormal);
    vec3 V = normalize(-eyePosition);
    vec3 sampled = textureEnabled ? texture2D(surfaceMap, texCoord).rgb : baseColor;
    vec3 base = pow(sampled, vec3(2.2));
    vec3 result;

    if (emissive) {
        // The Sun is self-lit; it is not illuminated by the point light at its center.
        float limb = 0.78 + 0.22 * max(dot(N, V), 0.0);
        result = base * limb * 1.5;
    } else if (!lightingEnabled) {
        result = base;
    } else {
        vec3 L = normalize(sunPosition - eyePosition);
        vec3 H = normalize(L + V);
        float diffuse = max(dot(N, L), 0.0);
        float shininess = earth ? 64.0 : 20.0;
        float specular = diffuse > 0.0 ? pow(max(dot(N, H), 0.0), shininess) : 0.0;
        float gloss = earth ? 0.28 : 0.045;
        if (earth && textureEnabled) {
            // Approximate ocean-only highlights from the blue-dominant diffuse map.
            gloss *= smoothstep(0.015, 0.15, sampled.b - max(sampled.r, sampled.g));
        }
        result = base * (0.025 + 1.25 * diffuse) + vec3(gloss * specular);
        if (earth) {
            float rim = pow(1.0 - max(dot(N, V), 0.0), 4.0);
            result += vec3(0.015, 0.065, 0.13) * rim * (0.1 + diffuse);
        }
    }

    // Exponential tone mapping followed by approximate display gamma correction.
    result = vec3(1.0) - exp(-result * 1.4);
    gl_FragColor = vec4(pow(max(result, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
}
