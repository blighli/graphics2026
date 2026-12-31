#version 120

#define LIGHT_COUNT 3

uniform sampler2D uTexture;
uniform int uUseTexture;
uniform vec3 uLightPosView[LIGHT_COUNT];
uniform vec3 uLightColor[LIGHT_COUNT];
uniform float uLightOn[LIGHT_COUNT];
uniform vec3 uBaseColor;
uniform vec3 uSpecColor;
uniform float uShininess;
uniform vec3 uEmissive;
uniform vec3 uTint;
uniform float uFogDensity;
uniform float uAlpha;
uniform float uPulse;
uniform float uPulseTime;

varying vec3 vViewPos;
varying vec3 vViewNormal;
varying vec2 vTexCoord;

void main(void)
{
    vec3 N = normalize(vViewNormal);
    vec3 V = normalize(-vViewPos);
    vec3 texColor = uUseTexture == 1 ? texture2D(uTexture, vTexCoord).rgb : vec3(1.0);
    vec3 base = uBaseColor * uTint * texColor;

    vec3 diffuseSum = vec3(0.0);
    vec3 specSum = vec3(0.0);

    for (int i = 0; i < LIGHT_COUNT; ++i) {
        if (uLightOn[i] < 0.5) continue;
        vec3 Lvec = uLightPosView[i] - vViewPos;
        float dist = length(Lvec);
        vec3 L = Lvec / max(dist, 0.0001);
        float atten = 1.0 / (1.0 + 0.025 * dist + 0.008 * dist * dist);

        float diff = max(dot(N, L), 0.0);
        diffuseSum += uLightColor[i] * diff * atten;

        vec3 H = normalize(L + V);
        float spec = 0.0;
        if (diff > 0.0) {
            spec = pow(max(dot(N, H), 0.0), uShininess);
        }
        specSum += uLightColor[i] * spec * atten;
    }

    /* 菲涅尔：掠射角反射增强，玻璃与晶体边缘更通透 */
    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 3.2);
    vec3 color = base * (0.34 + 0.92 * diffuseSum)
               + uSpecColor * specSum * 0.95
               + uSpecColor * fresnel * 0.55 * (uLightOn[0] + uLightOn[1] + uLightOn[2]) * 0.333
               + uEmissive * (1.0 + uPulse * sin(6.2831853 * uPulseTime));

    float alpha = clamp(uAlpha + fresnel * (1.0 - uAlpha) * 0.75, 0.0, 1.0);

    float fogDist = length(vViewPos);
    float fog = 1.0 - exp(-uFogDensity * uFogDensity * fogDist * fogDist);
    color = mix(color, vec3(0.80, 0.88, 0.93), clamp(fog, 0.0, 0.32));

    gl_FragColor = vec4(clamp(color, 0.0, 1.0), alpha);
}
