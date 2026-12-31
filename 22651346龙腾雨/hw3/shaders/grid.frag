#version 330 core

in vec3 vWorldPos;
in vec3 vColor;

uniform vec3 uCameraPos;
uniform float uFadeRadius;
uniform float uAlphaScale;

out vec4 FragColor;

void main() {
    // Smooth radial fade from world origin so the reference grid blends cleanly into the studio horizon
    float distFromOrigin = length(vWorldPos.xz);
    float originFade = 1.0 - smoothstep(uFadeRadius * 0.45, uFadeRadius, distFromOrigin);
    float camDist = length(vWorldPos - uCameraPos);
    float camFade = 1.0 - smoothstep(22.0, 46.0, camDist);
    float alpha = clamp(originFade * camFade * uAlphaScale, 0.0, 1.0);
    if (alpha < 0.005) discard;
    FragColor = vec4(vColor, alpha);
}
